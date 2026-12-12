/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_ref_pic_list_struct_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse ref_pic_list_struct state from the supplied buffer.
std::unique_ptr<H266RefPicListStructParser::RefPicListStructState>
H266RefPicListStructParser::ParseRefPicListStruct(
    const uint8_t* data, size_t length, uint32_t listIdx, uint32_t rplsIdx,
    uint32_t sps_num_ref_pic_lists, uint32_t sps_long_term_ref_pics_flag,
    uint32_t sps_inter_layer_prediction_enabled_flag,
    uint32_t sps_weighted_pred_flag, uint32_t sps_weighted_bipred_flag,
    uint32_t sps_log2_max_pic_order_cnt_lsb_minus4) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseRefPicListStruct(
      &bit_buffer, listIdx, rplsIdx, sps_num_ref_pic_lists,
      sps_long_term_ref_pics_flag, sps_inter_layer_prediction_enabled_flag,
      sps_weighted_pred_flag, sps_weighted_bipred_flag,
      sps_log2_max_pic_order_cnt_lsb_minus4);
}

std::unique_ptr<H266RefPicListStructParser::RefPicListStructState>
H266RefPicListStructParser::ParseRefPicListStruct(
    BitBuffer* bit_buffer, uint32_t listIdx, uint32_t rplsIdx,
    uint32_t sps_num_ref_pic_lists, uint32_t sps_long_term_ref_pics_flag,
    uint32_t sps_inter_layer_prediction_enabled_flag,
    uint32_t sps_weighted_pred_flag, uint32_t sps_weighted_bipred_flag,
    uint32_t sps_log2_max_pic_order_cnt_lsb_minus4) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;

  // H266 ref_pic_list_struct() parser.
  // Section 7.3.10 ("Reference picture list structure syntax") of the H.266
  // standard for a complete description.
  auto ref_pic_list_struct = std::make_unique<RefPicListStructState>();

  // store input values
  ref_pic_list_struct->listIdx = listIdx;
  ref_pic_list_struct->rplsIdx = rplsIdx;
  ref_pic_list_struct->sps_num_ref_pic_lists = sps_num_ref_pic_lists;
  ref_pic_list_struct->sps_long_term_ref_pics_flag =
      sps_long_term_ref_pics_flag;
  ref_pic_list_struct->sps_inter_layer_prediction_enabled_flag =
      sps_inter_layer_prediction_enabled_flag;
  ref_pic_list_struct->sps_weighted_pred_flag = sps_weighted_pred_flag;
  ref_pic_list_struct->sps_weighted_bipred_flag = sps_weighted_bipred_flag;
  ref_pic_list_struct->sps_log2_max_pic_order_cnt_lsb_minus4 =
      sps_log2_max_pic_order_cnt_lsb_minus4;

  // num_ref_entries  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          ref_pic_list_struct->num_ref_entries)) {
    return nullptr;
  }
  if (ref_pic_list_struct->num_ref_entries >
      (h266limits::MAX_NUM_REF_ENTRIES)) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid num_ref_entries: %" PRIu32 " not in range [%" PRIu32
            ", %" PRIu32 "]\n",
            ref_pic_list_struct->num_ref_entries, 0,
            static_cast<uint32_t>(h266limits::MAX_NUM_REF_ENTRIES));
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // ltrp_in_header_flag is inferred to be 1 for the RPL in a picture or slice
  // header (rplsIdx equal to sps_num_ref_pic_lists, Section 7.4.11)
  if (ref_pic_list_struct->sps_long_term_ref_pics_flag &&
      ref_pic_list_struct->rplsIdx ==
          ref_pic_list_struct->sps_num_ref_pic_lists) {
    ref_pic_list_struct->ltrp_in_header_flag = 1;
  }
  if (ref_pic_list_struct->sps_long_term_ref_pics_flag &&
      ref_pic_list_struct->rplsIdx <
          ref_pic_list_struct->sps_num_ref_pic_lists &&
      ref_pic_list_struct->num_ref_entries > 0) {
    // ltrp_in_header_flag  u(1)
    if (!bit_buffer->ReadBits(1, ref_pic_list_struct->ltrp_in_header_flag)) {
      return nullptr;
    }
  }

  // inter_layer_ref_pic_flag[], st_ref_pic_flag[], abs_delta_poc_st[],
  // strp_entry_sign_flag[], rpls_poc_lsb_lt[], and ilrp_idx[] keep the coded
  // order. The InterLayerRefPicFlag[], StRefPicFlag[], and AbsDeltaPocSt[]
  // derived values have every entry, with the inferred values.
  for (uint32_t i = 0; i < ref_pic_list_struct->num_ref_entries; i++) {
    uint32_t inter_layer_ref_pic_flag_value = 0;
    uint32_t st_ref_pic_flag_value = 1;
    int32_t abs_delta_poc_st_value = 0;
    if (ref_pic_list_struct->sps_inter_layer_prediction_enabled_flag) {
      // inter_layer_ref_pic_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      ref_pic_list_struct->inter_layer_ref_pic_flag.push_back(bits_tmp);
      inter_layer_ref_pic_flag_value =
          ref_pic_list_struct->inter_layer_ref_pic_flag.back();
    }
    if (!inter_layer_ref_pic_flag_value) {
      if (ref_pic_list_struct->sps_long_term_ref_pics_flag) {
        // st_ref_pic_flag  u(1)
        if (!bit_buffer->ReadBits(1, bits_tmp)) {
          return nullptr;
        }
        ref_pic_list_struct->st_ref_pic_flag.push_back(bits_tmp);
        st_ref_pic_flag_value = ref_pic_list_struct->st_ref_pic_flag.back();
      }
      if (st_ref_pic_flag_value) {
        // abs_delta_poc_st  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        if (golomb_tmp > 32767) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid abs_delta_poc_st: %" PRIu32 " not in range [%" PRIu32
                  ", %" PRIu32 "]\n",
                  golomb_tmp, 0, 32767);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        ref_pic_list_struct->abs_delta_poc_st.push_back(golomb_tmp);

        // Equation 150
        abs_delta_poc_st_value =
            static_cast<int32_t>(ref_pic_list_struct->abs_delta_poc_st.back());
        if (!((ref_pic_list_struct->sps_weighted_pred_flag ||
               ref_pic_list_struct->sps_weighted_bipred_flag) &&
              i != 0)) {
          abs_delta_poc_st_value += 1;
        }
        if (abs_delta_poc_st_value > 0) {
          // strp_entry_sign_flag  u(1)
          if (!bit_buffer->ReadBits(1, bits_tmp)) {
            return nullptr;
          }
          ref_pic_list_struct->strp_entry_sign_flag.push_back(bits_tmp);
        }
      } else if (!ref_pic_list_struct->ltrp_in_header_flag) {
        // rpls_poc_lsb_lt  u($sps_log2_max_pic_order_cnt_lsb_minus4 + 4)
        if (!bit_buffer->ReadBits(
                ref_pic_list_struct->sps_log2_max_pic_order_cnt_lsb_minus4 + 4,
                bits_tmp)) {
          return nullptr;
        }
        ref_pic_list_struct->rpls_poc_lsb_lt.push_back(bits_tmp);
      }

      // Equation 149
      if (!st_ref_pic_flag_value) {
        ref_pic_list_struct->NumLtrpEntries++;
      }
    } else {
      // ilrp_idx  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      if (golomb_tmp > (h266limits::VPS_MAX_LAYERS)) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid ilrp_idx: %" PRIu32 " not in range [%" PRIu32
                ", %" PRIu32 "]\n",
                golomb_tmp, 0,
                static_cast<uint32_t>(h266limits::VPS_MAX_LAYERS));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      ref_pic_list_struct->ilrp_idx.push_back(golomb_tmp);
    }
    ref_pic_list_struct->InterLayerRefPicFlag.push_back(
        inter_layer_ref_pic_flag_value);
    ref_pic_list_struct->StRefPicFlag.push_back(st_ref_pic_flag_value);
    ref_pic_list_struct->AbsDeltaPocSt.push_back(abs_delta_poc_st_value);
  }

  return ref_pic_list_struct;
}

#ifdef FDUMP_DEFINE
void H266RefPicListStructParser::RefPicListStructState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "ref_pic_list_struct {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "num_ref_entries: %u", num_ref_entries);
  if (sps_long_term_ref_pics_flag && rplsIdx < sps_num_ref_pic_lists &&
      num_ref_entries > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ltrp_in_header_flag: %u", ltrp_in_header_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "inter_layer_ref_pic_flag {");
  for (const uint32_t& v : inter_layer_ref_pic_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "st_ref_pic_flag {");
  for (const uint32_t& v : st_ref_pic_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "abs_delta_poc_st {");
  for (const uint32_t& v : abs_delta_poc_st) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "strp_entry_sign_flag {");
  for (const uint32_t& v : strp_entry_sign_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "rpls_poc_lsb_lt {");
  for (const uint32_t& v : rpls_poc_lsb_lt) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ilrp_idx {");
  for (const uint32_t& v : ilrp_idx) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
