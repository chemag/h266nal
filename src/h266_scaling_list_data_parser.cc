/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_scaling_list_data_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace {
// Section 6.5.2: the up-right diagonal scan order of an 8x8 block,
// DiagScanOrder[ 3 ][ 3 ][ i ] (x in the low 4 bits, y in the high 4 bits)
void diag_scan_8x8(uint32_t i, uint32_t* x, uint32_t* y) {
  uint32_t n = 0;
  for (int32_t d = 0; d < 15; d++) {
    for (int32_t yy = d, xx = 0; yy >= 0; yy--, xx++) {
      if (xx < 8 && yy < 8) {
        if (n == i) {
          *x = static_cast<uint32_t>(xx);
          *y = static_cast<uint32_t>(yy);
          return;
        }
        n++;
      }
    }
  }
  *x = 0;
  *y = 0;
}
}  // namespace

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse scaling_list_data state from the supplied buffer.
std::unique_ptr<H266ScalingListDataParser::ScalingListDataState>
H266ScalingListDataParser::ParseScalingListData(
    const uint8_t* data, size_t length,
    uint32_t aps_chroma_present_flag) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseScalingListData(&bit_buffer, aps_chroma_present_flag);
}

std::unique_ptr<H266ScalingListDataParser::ScalingListDataState>
H266ScalingListDataParser::ParseScalingListData(
    BitBuffer* bit_buffer, uint32_t aps_chroma_present_flag) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;
  int32_t sgolomb_tmp;

  // H266 scaling_list_data() parser.
  // Section 7.3.2.20 ("Scaling list data syntax") of the H.266
  // standard for a complete description.
  auto scaling_list_data = std::make_unique<ScalingListDataState>();

  // store input values
  scaling_list_data->aps_chroma_present_flag = aps_chroma_present_flag;
  // scaling_list_copy_mode_flag[], scaling_list_pred_mode_flag[],
  // scaling_list_pred_id_delta[], and scaling_list_dc_coef[] keep the coded
  // order. scaling_list_delta_coef[][] has one row per id (28 rows).
  for (uint32_t id = 0; id < 28; id++) {
    scaling_list_data->scaling_list_delta_coef.emplace_back();
    const uint32_t matrixSize = id < 2 ? 2 : (id < 8 ? 4 : 8);
    if (scaling_list_data->aps_chroma_present_flag || id % 3 == 2 || id == 27) {
      uint32_t scaling_list_pred_mode_flag_value = 0;

      // scaling_list_copy_mode_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      scaling_list_data->scaling_list_copy_mode_flag.push_back(bits_tmp);
      if (!scaling_list_data->scaling_list_copy_mode_flag.back()) {
        // scaling_list_pred_mode_flag  u(1)
        if (!bit_buffer->ReadBits(1, bits_tmp)) {
          return nullptr;
        }
        scaling_list_data->scaling_list_pred_mode_flag.push_back(bits_tmp);
        scaling_list_pred_mode_flag_value =
            scaling_list_data->scaling_list_pred_mode_flag.back();
      }
      if ((scaling_list_data->scaling_list_copy_mode_flag.back() ||
           scaling_list_pred_mode_flag_value) &&
          id != 0 && id != 2 && id != 8) {
        // scaling_list_pred_id_delta  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        if (golomb_tmp > id) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid scaling_list_pred_id_delta: %" PRIu32
                  " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                  golomb_tmp, 0, static_cast<uint32_t>(id));
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        scaling_list_data->scaling_list_pred_id_delta.push_back(golomb_tmp);
      }
      if (!scaling_list_data->scaling_list_copy_mode_flag.back()) {
        if (id > 13) {
          // scaling_list_dc_coef  se(v)
          if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
            return nullptr;
          }
          if (sgolomb_tmp < -128 || sgolomb_tmp > 127) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid scaling_list_dc_coef: %" PRId32
                    " not in range [%" PRId32 ", %" PRId32 "]\n",
                    sgolomb_tmp, -128, 127);
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          scaling_list_data->scaling_list_dc_coef.push_back(sgolomb_tmp);
        }
        for (uint32_t i = 0; i < matrixSize * matrixSize; i++) {
          uint32_t x = 0;
          uint32_t y = 0;
          diag_scan_8x8(i, &x, &y);
          if (!(id > 25 && x >= 4 && y >= 4)) {
            // scaling_list_delta_coef  se(v)
            if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
              return nullptr;
            }
            if (sgolomb_tmp < -128 || sgolomb_tmp > 127) {
#ifdef FPRINT_ERRORS
              fprintf(stderr,
                      "invalid scaling_list_delta_coef: %" PRId32
                      " not in range [%" PRId32 ", %" PRId32 "]\n",
                      sgolomb_tmp, -128, 127);
#endif  // FPRINT_ERRORS
              return nullptr;
            }
            scaling_list_data->scaling_list_delta_coef.back().push_back(
                sgolomb_tmp);
          }
        }
      }
    }
  }

  return scaling_list_data;
}

#ifdef FDUMP_DEFINE
void H266ScalingListDataParser::ScalingListDataState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "scaling_list_data {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "scaling_list_copy_mode_flag {");
  for (const uint32_t& v : scaling_list_copy_mode_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "scaling_list_pred_mode_flag {");
  for (const uint32_t& v : scaling_list_pred_mode_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "scaling_list_pred_id_delta {");
  for (const uint32_t& v : scaling_list_pred_id_delta) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "scaling_list_dc_coef {");
  for (const int32_t& v : scaling_list_dc_coef) {
    fprintf(outfp, " %i", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "scaling_list_delta_coef {");
  for (const std::vector<int32_t>& vv : scaling_list_delta_coef) {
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
