/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_general_timing_hrd_parameters_parser.h"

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

// Unpack RBSP and parse general_timing_hrd_parameters state from the supplied
// buffer.
std::unique_ptr<
    H266GeneralTimingHrdParametersParser::GeneralTimingHrdParametersState>
H266GeneralTimingHrdParametersParser::ParseGeneralTimingHrdParameters(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseGeneralTimingHrdParameters(&bit_buffer);
}

std::unique_ptr<
    H266GeneralTimingHrdParametersParser::GeneralTimingHrdParametersState>
H266GeneralTimingHrdParametersParser::ParseGeneralTimingHrdParameters(
    BitBuffer* bit_buffer) noexcept {
  // H266 general_timing_hrd_parameters() parser.
  // Section 7.3.5.1 ("General timing and HRD parameters syntax") of the H.266
  // standard for a complete description.
  auto general_timing_hrd_parameters =
      std::make_unique<GeneralTimingHrdParametersState>();

  // num_units_in_tick  u(32)
  if (!bit_buffer->ReadBits(32,
                            general_timing_hrd_parameters->num_units_in_tick)) {
    return nullptr;
  }

  // time_scale  u(32)
  if (!bit_buffer->ReadBits(32, general_timing_hrd_parameters->time_scale)) {
    return nullptr;
  }

  // general_nal_hrd_params_present_flag  u(1)
  if (!bit_buffer->ReadBits(
          1,
          general_timing_hrd_parameters->general_nal_hrd_params_present_flag)) {
    return nullptr;
  }

  // general_vcl_hrd_params_present_flag  u(1)
  if (!bit_buffer->ReadBits(
          1,
          general_timing_hrd_parameters->general_vcl_hrd_params_present_flag)) {
    return nullptr;
  }
  if (general_timing_hrd_parameters->general_nal_hrd_params_present_flag ||
      general_timing_hrd_parameters->general_vcl_hrd_params_present_flag) {
    // general_same_pic_timing_in_all_ols_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              general_timing_hrd_parameters
                                  ->general_same_pic_timing_in_all_ols_flag)) {
      return nullptr;
    }

    // general_du_hrd_params_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, general_timing_hrd_parameters
                                     ->general_du_hrd_params_present_flag)) {
      return nullptr;
    }
    if (general_timing_hrd_parameters->general_du_hrd_params_present_flag) {
      // tick_divisor_minus2  u(8)
      if (!bit_buffer->ReadBits(
              8, general_timing_hrd_parameters->tick_divisor_minus2)) {
        return nullptr;
      }
    }

    // bit_rate_scale  u(4)
    if (!bit_buffer->ReadBits(4,
                              general_timing_hrd_parameters->bit_rate_scale)) {
      return nullptr;
    }

    // cpb_size_scale  u(4)
    if (!bit_buffer->ReadBits(4,
                              general_timing_hrd_parameters->cpb_size_scale)) {
      return nullptr;
    }
    if (general_timing_hrd_parameters->general_du_hrd_params_present_flag) {
      // cpb_size_du_scale  u(4)
      if (!bit_buffer->ReadBits(
              4, general_timing_hrd_parameters->cpb_size_du_scale)) {
        return nullptr;
      }
    }

    // hrd_cpb_cnt_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            general_timing_hrd_parameters->hrd_cpb_cnt_minus1)) {
      return nullptr;
    }
    if (general_timing_hrd_parameters->hrd_cpb_cnt_minus1 > 31) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid hrd_cpb_cnt_minus1: %" PRIu32 " not in range [%" PRIu32
              ", %" PRIu32 "]\n",
              general_timing_hrd_parameters->hrd_cpb_cnt_minus1, 0, 31);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  return general_timing_hrd_parameters;
}

#ifdef FDUMP_DEFINE
void H266GeneralTimingHrdParametersParser::GeneralTimingHrdParametersState::
    fdump(FILE* outfp, int indent_level) const {
  fprintf(outfp, "general_timing_hrd_parameters {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "num_units_in_tick: %u", num_units_in_tick);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "time_scale: %u", time_scale);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "general_nal_hrd_params_present_flag: %u",
          general_nal_hrd_params_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "general_vcl_hrd_params_present_flag: %u",
          general_vcl_hrd_params_present_flag);
  if (general_nal_hrd_params_present_flag ||
      general_vcl_hrd_params_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_same_pic_timing_in_all_ols_flag: %u",
            general_same_pic_timing_in_all_ols_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_du_hrd_params_present_flag: %u",
            general_du_hrd_params_present_flag);
    if (general_du_hrd_params_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "tick_divisor_minus2: %u", tick_divisor_minus2);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "bit_rate_scale: %u", bit_rate_scale);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "cpb_size_scale: %u", cpb_size_scale);
    if (general_du_hrd_params_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "cpb_size_du_scale: %u", cpb_size_du_scale);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "hrd_cpb_cnt_minus1: %u", hrd_cpb_cnt_minus1);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
