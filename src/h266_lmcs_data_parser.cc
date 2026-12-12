/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_lmcs_data_parser.h"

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

// Unpack RBSP and parse lmcs_data state from the supplied buffer.
std::unique_ptr<H266LmcsDataParser::LmcsDataState>
H266LmcsDataParser::ParseLmcsData(const uint8_t* data, size_t length,
                                  uint32_t aps_chroma_present_flag) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseLmcsData(&bit_buffer, aps_chroma_present_flag);
}

std::unique_ptr<H266LmcsDataParser::LmcsDataState>
H266LmcsDataParser::ParseLmcsData(BitBuffer* bit_buffer,
                                  uint32_t aps_chroma_present_flag) noexcept {
  uint32_t bits_tmp;

  // H266 lmcs_data() parser.
  // Section 7.3.2.19 ("Luma mapping with chroma scaling data syntax") of the
  // H.266 standard for a complete description.
  auto lmcs_data = std::make_unique<LmcsDataState>();

  // store input values
  lmcs_data->aps_chroma_present_flag = aps_chroma_present_flag;

  // lmcs_min_bin_idx  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(lmcs_data->lmcs_min_bin_idx)) {
    return nullptr;
  }
  if (lmcs_data->lmcs_min_bin_idx > 15) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid lmcs_min_bin_idx: %" PRIu32 " not in range [%" PRIu32
            ", %" PRIu32 "]\n",
            lmcs_data->lmcs_min_bin_idx, 0, 15);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // lmcs_delta_max_bin_idx  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(lmcs_data->lmcs_delta_max_bin_idx)) {
    return nullptr;
  }
  if (lmcs_data->lmcs_delta_max_bin_idx > 15) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid lmcs_delta_max_bin_idx: %" PRIu32 " not in range [%" PRIu32
            ", %" PRIu32 "]\n",
            lmcs_data->lmcs_delta_max_bin_idx, 0, 15);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // Section 7.4.3.19: LmcsMaxBinIdx (Equation 85), which "shall be greater
  // than or equal to lmcs_min_bin_idx"
  lmcs_data->LmcsMaxBinIdx = 15 - lmcs_data->lmcs_delta_max_bin_idx;
  if (lmcs_data->LmcsMaxBinIdx < lmcs_data->lmcs_min_bin_idx) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "error: invalid LmcsMaxBinIdx: %" PRIu32
            " < lmcs_min_bin_idx: %" PRIu32 "\n",
            lmcs_data->LmcsMaxBinIdx, lmcs_data->lmcs_min_bin_idx);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // lmcs_delta_cw_prec_minus1  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          lmcs_data->lmcs_delta_cw_prec_minus1)) {
    return nullptr;
  }
  if (lmcs_data->lmcs_delta_cw_prec_minus1 > 14) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid lmcs_delta_cw_prec_minus1: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            lmcs_data->lmcs_delta_cw_prec_minus1, 0, 14);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // lmcs_delta_abs_cw[] has the bins from lmcs_min_bin_idx to LmcsMaxBinIdx;
  // lmcs_delta_sign_cw_flag[] keeps the coded order
  for (uint32_t i = lmcs_data->lmcs_min_bin_idx; i <= lmcs_data->LmcsMaxBinIdx;
       i++) {
    // lmcs_delta_abs_cw  u($lmcs_delta_cw_prec_minus1 + 1)
    if (!bit_buffer->ReadBits(lmcs_data->lmcs_delta_cw_prec_minus1 + 1,
                              bits_tmp)) {
      return nullptr;
    }
    lmcs_data->lmcs_delta_abs_cw.push_back(bits_tmp);
    if (lmcs_data->lmcs_delta_abs_cw.back() > 0) {
      // lmcs_delta_sign_cw_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      lmcs_data->lmcs_delta_sign_cw_flag.push_back(bits_tmp);
    }
  }
  if (lmcs_data->aps_chroma_present_flag) {
    // lmcs_delta_abs_crs  u(3)
    if (!bit_buffer->ReadBits(3, lmcs_data->lmcs_delta_abs_crs)) {
      return nullptr;
    }
    if (lmcs_data->lmcs_delta_abs_crs > 0) {
      // lmcs_delta_sign_crs_flag  u(1)
      if (!bit_buffer->ReadBits(1, lmcs_data->lmcs_delta_sign_crs_flag)) {
        return nullptr;
      }
    }
  }

  return lmcs_data;
}

#ifdef FDUMP_DEFINE
void H266LmcsDataParser::LmcsDataState::fdump(FILE* outfp,
                                              int indent_level) const {
  fprintf(outfp, "lmcs_data {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "lmcs_min_bin_idx: %u", lmcs_min_bin_idx);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "lmcs_delta_max_bin_idx: %u", lmcs_delta_max_bin_idx);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "lmcs_delta_cw_prec_minus1: %u", lmcs_delta_cw_prec_minus1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "lmcs_delta_abs_cw {");
  for (const uint32_t& v : lmcs_delta_abs_cw) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "lmcs_delta_sign_cw_flag {");
  for (const uint32_t& v : lmcs_delta_sign_cw_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");
  if (aps_chroma_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "lmcs_delta_abs_crs: %u", lmcs_delta_abs_crs);
    if (lmcs_delta_abs_crs > 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "lmcs_delta_sign_crs_flag: %u", lmcs_delta_sign_crs_flag);
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
