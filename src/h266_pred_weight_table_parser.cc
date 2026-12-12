/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_pred_weight_table_parser.h"

#include <stdio.h>

#include <algorithm>
#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse pred_weight_table state from the supplied buffer.
std::unique_ptr<H266PredWeightTableParser::PredWeightTableState>
H266PredWeightTableParser::ParsePredWeightTable(
    const uint8_t* data, size_t length, uint32_t sps_chroma_format_idc,
    uint32_t pps_weighted_bipred_flag, uint32_t pps_wp_info_in_ph_flag,
    uint32_t num_ref_entries_l0, uint32_t num_ref_entries_l1,
    uint32_t NumRefIdxActive_l0, uint32_t NumRefIdxActive_l1) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParsePredWeightTable(&bit_buffer, sps_chroma_format_idc,
                              pps_weighted_bipred_flag, pps_wp_info_in_ph_flag,
                              num_ref_entries_l0, num_ref_entries_l1,
                              NumRefIdxActive_l0, NumRefIdxActive_l1);
}

std::unique_ptr<H266PredWeightTableParser::PredWeightTableState>
H266PredWeightTableParser::ParsePredWeightTable(
    BitBuffer* bit_buffer, uint32_t sps_chroma_format_idc,
    uint32_t pps_weighted_bipred_flag, uint32_t pps_wp_info_in_ph_flag,
    uint32_t num_ref_entries_l0, uint32_t num_ref_entries_l1,
    uint32_t NumRefIdxActive_l0, uint32_t NumRefIdxActive_l1) noexcept {
  uint32_t bits_tmp;
  int32_t sgolomb_tmp;

  // H266 pred_weight_table() parser.
  // Section 7.3.8 ("Weighted prediction parameters syntax") of the H.266
  // standard for a complete description.
  auto pred_weight_table = std::make_unique<PredWeightTableState>();

  // store input values
  pred_weight_table->sps_chroma_format_idc = sps_chroma_format_idc;
  pred_weight_table->pps_weighted_bipred_flag = pps_weighted_bipred_flag;
  pred_weight_table->pps_wp_info_in_ph_flag = pps_wp_info_in_ph_flag;
  pred_weight_table->num_ref_entries_l0 = num_ref_entries_l0;
  pred_weight_table->num_ref_entries_l1 = num_ref_entries_l1;
  pred_weight_table->NumRefIdxActive_l0 = NumRefIdxActive_l0;
  pred_weight_table->NumRefIdxActive_l1 = NumRefIdxActive_l1;
  // num_ref_entries_l0 and num_ref_entries_l1 are
  // num_ref_entries[ i ][ RplsIdx[ i ] ]. NumRefIdxActive_l0 and
  // NumRefIdxActive_l1 are NumRefIdxActive[ i ] (only used when
  // pps_wp_info_in_ph_flag is 0). The weight vectors keep the coded order:
  // delta_luma_weight_l0[] and luma_offset_l0[] have the entries with
  // luma_weight_l0_flag[ i ] equal to 1, and delta_chroma_weight_l0[][] and
  // delta_chroma_offset_l0[][] have one row per entry (empty when
  // chroma_weight_l0_flag[ i ] is 0).

  // luma_log2_weight_denom  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          pred_weight_table->luma_log2_weight_denom)) {
    return nullptr;
  }
  if (pred_weight_table->luma_log2_weight_denom > 7) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid luma_log2_weight_denom: %" PRIu32 " not in range [%" PRIu32
            ", %" PRIu32 "]\n",
            pred_weight_table->luma_log2_weight_denom, 0, 7);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  if (pred_weight_table->sps_chroma_format_idc != 0) {
    // delta_chroma_log2_weight_denom  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(
            pred_weight_table->delta_chroma_log2_weight_denom)) {
      return nullptr;
    }
    if (pred_weight_table->delta_chroma_log2_weight_denom <
            (-static_cast<int32_t>(
                pred_weight_table->luma_log2_weight_denom)) ||
        pred_weight_table->delta_chroma_log2_weight_denom >
            (7 -
             static_cast<int32_t>(pred_weight_table->luma_log2_weight_denom))) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid delta_chroma_log2_weight_denom: %" PRId32
              " not in range [%" PRId32 ", %" PRId32 "]\n",
              pred_weight_table->delta_chroma_log2_weight_denom,
              static_cast<int32_t>(-static_cast<int32_t>(
                  pred_weight_table->luma_log2_weight_denom)),
              static_cast<int32_t>(
                  7 - static_cast<int32_t>(
                          pred_weight_table->luma_log2_weight_denom)));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  if (pred_weight_table->pps_wp_info_in_ph_flag) {
    // num_l0_weights  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(pred_weight_table->num_l0_weights)) {
      return nullptr;
    }
    if (pred_weight_table->num_l0_weights >
        (std::min(15u, pred_weight_table->num_ref_entries_l0))) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid num_l0_weights: %" PRIu32 " not in range [%" PRIu32
              ", %" PRIu32 "]\n",
              pred_weight_table->num_l0_weights, 0,
              static_cast<uint32_t>(
                  std::min(15u, pred_weight_table->num_ref_entries_l0)));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // Equation 143
  pred_weight_table->NumWeightsL0 = pred_weight_table->pps_wp_info_in_ph_flag
                                        ? pred_weight_table->num_l0_weights
                                        : pred_weight_table->NumRefIdxActive_l0;
  for (uint32_t i = 0; i < pred_weight_table->NumWeightsL0; i++) {
    // luma_weight_l0_flag  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    pred_weight_table->luma_weight_l0_flag.push_back(bits_tmp);
  }
  if (pred_weight_table->sps_chroma_format_idc != 0) {
    for (uint32_t i = 0; i < pred_weight_table->NumWeightsL0; i++) {
      // chroma_weight_l0_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      pred_weight_table->chroma_weight_l0_flag.push_back(bits_tmp);
    }
  }
  for (uint32_t i = 0; i < pred_weight_table->NumWeightsL0; i++) {
    pred_weight_table->delta_chroma_weight_l0.emplace_back();
    pred_weight_table->delta_chroma_offset_l0.emplace_back();
    if (pred_weight_table->luma_weight_l0_flag[i]) {
      // delta_luma_weight_l0  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
        return nullptr;
      }
      if (sgolomb_tmp < -128 || sgolomb_tmp > 127) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid delta_luma_weight_l0: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                sgolomb_tmp, -128, 127);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      pred_weight_table->delta_luma_weight_l0.push_back(sgolomb_tmp);

      // luma_offset_l0  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
        return nullptr;
      }
      if (sgolomb_tmp < -128 || sgolomb_tmp > 127) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid luma_offset_l0: %" PRId32 " not in range [%" PRId32
                ", %" PRId32 "]\n",
                sgolomb_tmp, -128, 127);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      pred_weight_table->luma_offset_l0.push_back(sgolomb_tmp);
    }
    if (pred_weight_table->sps_chroma_format_idc != 0 &&
        pred_weight_table->chroma_weight_l0_flag[i]) {
      for (uint32_t j = 0; j < 2; j++) {
        // delta_chroma_weight_l0  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
          return nullptr;
        }
        if (sgolomb_tmp < -128 || sgolomb_tmp > 127) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid delta_chroma_weight_l0: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  sgolomb_tmp, -128, 127);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        pred_weight_table->delta_chroma_weight_l0.back().push_back(sgolomb_tmp);

        // delta_chroma_offset_l0  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
          return nullptr;
        }
        if (sgolomb_tmp < (-4 * 128) || sgolomb_tmp > (4 * 127)) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid delta_chroma_offset_l0: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  sgolomb_tmp, static_cast<int32_t>(-4 * 128),
                  static_cast<int32_t>(4 * 127));
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        pred_weight_table->delta_chroma_offset_l0.back().push_back(sgolomb_tmp);
      }
    }
  }
  if (pred_weight_table->pps_weighted_bipred_flag &&
      pred_weight_table->pps_wp_info_in_ph_flag &&
      pred_weight_table->num_ref_entries_l1 > 0) {
    // num_l1_weights  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(pred_weight_table->num_l1_weights)) {
      return nullptr;
    }
    if (pred_weight_table->num_l1_weights >
        (std::min(15u, pred_weight_table->num_ref_entries_l1))) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid num_l1_weights: %" PRIu32 " not in range [%" PRIu32
              ", %" PRIu32 "]\n",
              pred_weight_table->num_l1_weights, 0,
              static_cast<uint32_t>(
                  std::min(15u, pred_weight_table->num_ref_entries_l1)));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // Equation 145
  if (!pred_weight_table->pps_weighted_bipred_flag ||
      (pred_weight_table->pps_wp_info_in_ph_flag &&
       pred_weight_table->num_ref_entries_l1 == 0)) {
    pred_weight_table->NumWeightsL1 = 0;
  } else if (pred_weight_table->pps_wp_info_in_ph_flag) {
    pred_weight_table->NumWeightsL1 = pred_weight_table->num_l1_weights;
  } else {
    pred_weight_table->NumWeightsL1 = pred_weight_table->NumRefIdxActive_l1;
  }
  for (uint32_t i = 0; i < pred_weight_table->NumWeightsL1; i++) {
    // luma_weight_l1_flag  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    pred_weight_table->luma_weight_l1_flag.push_back(bits_tmp);
  }
  if (pred_weight_table->sps_chroma_format_idc != 0) {
    for (uint32_t i = 0; i < pred_weight_table->NumWeightsL1; i++) {
      // chroma_weight_l1_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      pred_weight_table->chroma_weight_l1_flag.push_back(bits_tmp);
    }
  }
  for (uint32_t i = 0; i < pred_weight_table->NumWeightsL1; i++) {
    pred_weight_table->delta_chroma_weight_l1.emplace_back();
    pred_weight_table->delta_chroma_offset_l1.emplace_back();
    if (pred_weight_table->luma_weight_l1_flag[i]) {
      // delta_luma_weight_l1  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
        return nullptr;
      }
      if (sgolomb_tmp < -128 || sgolomb_tmp > 127) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid delta_luma_weight_l1: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                sgolomb_tmp, -128, 127);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      pred_weight_table->delta_luma_weight_l1.push_back(sgolomb_tmp);

      // luma_offset_l1  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
        return nullptr;
      }
      if (sgolomb_tmp < -128 || sgolomb_tmp > 127) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid luma_offset_l1: %" PRId32 " not in range [%" PRId32
                ", %" PRId32 "]\n",
                sgolomb_tmp, -128, 127);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      pred_weight_table->luma_offset_l1.push_back(sgolomb_tmp);
    }
    if (pred_weight_table->sps_chroma_format_idc != 0 &&
        pred_weight_table->chroma_weight_l1_flag[i]) {
      for (uint32_t j = 0; j < 2; j++) {
        // delta_chroma_weight_l1  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
          return nullptr;
        }
        if (sgolomb_tmp < -128 || sgolomb_tmp > 127) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid delta_chroma_weight_l1: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  sgolomb_tmp, -128, 127);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        pred_weight_table->delta_chroma_weight_l1.back().push_back(sgolomb_tmp);

        // delta_chroma_offset_l1  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
          return nullptr;
        }
        if (sgolomb_tmp < (-4 * 128) || sgolomb_tmp > (4 * 127)) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid delta_chroma_offset_l1: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  sgolomb_tmp, static_cast<int32_t>(-4 * 128),
                  static_cast<int32_t>(4 * 127));
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        pred_weight_table->delta_chroma_offset_l1.back().push_back(sgolomb_tmp);
      }
    }
  }

  return pred_weight_table;
}

#ifdef FDUMP_DEFINE
void H266PredWeightTableParser::PredWeightTableState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "pred_weight_table {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "luma_log2_weight_denom: %u", luma_log2_weight_denom);
  if (sps_chroma_format_idc != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "delta_chroma_log2_weight_denom: %i",
            delta_chroma_log2_weight_denom);
  }
  if (pps_wp_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "num_l0_weights: %u", num_l0_weights);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "luma_weight_l0_flag {");
  for (const uint32_t& v : luma_weight_l0_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");
  if (sps_chroma_format_idc != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "chroma_weight_l0_flag {");
    for (const uint32_t& v : chroma_weight_l0_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_luma_weight_l0 {");
  for (const int32_t& v : delta_luma_weight_l0) {
    fprintf(outfp, " %i", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "luma_offset_l0 {");
  for (const int32_t& v : luma_offset_l0) {
    fprintf(outfp, " %i", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_chroma_weight_l0 {");
  for (const std::vector<int32_t>& vv : delta_chroma_weight_l0) {
    fprintf(outfp, " {");
    for (const int32_t& v : vv) {
      fprintf(outfp, " %i", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_chroma_offset_l0 {");
  for (const std::vector<int32_t>& vv : delta_chroma_offset_l0) {
    fprintf(outfp, " {");
    for (const int32_t& v : vv) {
      fprintf(outfp, " %i", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");
  if (pps_weighted_bipred_flag && pps_wp_info_in_ph_flag &&
      num_ref_entries_l1 > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "num_l1_weights: %u", num_l1_weights);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "luma_weight_l1_flag {");
  for (const uint32_t& v : luma_weight_l1_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");
  if (sps_chroma_format_idc != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "chroma_weight_l1_flag {");
    for (const uint32_t& v : chroma_weight_l1_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_luma_weight_l1 {");
  for (const int32_t& v : delta_luma_weight_l1) {
    fprintf(outfp, " %i", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "luma_offset_l1 {");
  for (const int32_t& v : luma_offset_l1) {
    fprintf(outfp, " %i", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_chroma_weight_l1 {");
  for (const std::vector<int32_t>& vv : delta_chroma_weight_l1) {
    fprintf(outfp, " {");
    for (const int32_t& v : vv) {
      fprintf(outfp, " %i", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_chroma_offset_l1 {");
  for (const std::vector<int32_t>& vv : delta_chroma_offset_l1) {
    fprintf(outfp, " {");
    for (const int32_t& v : vv) {
      fprintf(outfp, " %i", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
