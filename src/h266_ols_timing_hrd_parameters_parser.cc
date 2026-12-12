/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_ols_timing_hrd_parameters_parser.h"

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

// Unpack RBSP and parse ols_timing_hrd_parameters state from the supplied
// buffer.
std::unique_ptr<H266OlsTimingHrdParametersParser::OlsTimingHrdParametersState>
H266OlsTimingHrdParametersParser::ParseOlsTimingHrdParameters(
    const uint8_t* data, size_t length, uint32_t firstSubLayer,
    uint32_t MaxSubLayersVal, uint32_t general_nal_hrd_params_present_flag,
    uint32_t general_vcl_hrd_params_present_flag,
    uint32_t general_du_hrd_params_present_flag,
    uint32_t hrd_cpb_cnt_minus1) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseOlsTimingHrdParameters(
      &bit_buffer, firstSubLayer, MaxSubLayersVal,
      general_nal_hrd_params_present_flag, general_vcl_hrd_params_present_flag,
      general_du_hrd_params_present_flag, hrd_cpb_cnt_minus1);
}

std::unique_ptr<H266OlsTimingHrdParametersParser::OlsTimingHrdParametersState>
H266OlsTimingHrdParametersParser::ParseOlsTimingHrdParameters(
    BitBuffer* bit_buffer, uint32_t firstSubLayer, uint32_t MaxSubLayersVal,
    uint32_t general_nal_hrd_params_present_flag,
    uint32_t general_vcl_hrd_params_present_flag,
    uint32_t general_du_hrd_params_present_flag,
    uint32_t hrd_cpb_cnt_minus1) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;

  // H266 ols_timing_hrd_parameters() parser.
  // Section 7.3.5.2 ("OLS timing and HRD parameters syntax") of the H.266
  // standard for a complete description.
  auto ols_timing_hrd_parameters =
      std::make_unique<OlsTimingHrdParametersState>();

  // store input values
  ols_timing_hrd_parameters->firstSubLayer = firstSubLayer;
  ols_timing_hrd_parameters->MaxSubLayersVal = MaxSubLayersVal;
  ols_timing_hrd_parameters->general_nal_hrd_params_present_flag =
      general_nal_hrd_params_present_flag;
  ols_timing_hrd_parameters->general_vcl_hrd_params_present_flag =
      general_vcl_hrd_params_present_flag;
  ols_timing_hrd_parameters->general_du_hrd_params_present_flag =
      general_du_hrd_params_present_flag;
  ols_timing_hrd_parameters->hrd_cpb_cnt_minus1 = hrd_cpb_cnt_minus1;
  // The vectors keep the coded order: entry 0 is sublayer firstSubLayer.
  // sublayer_hrd_parameters has, for each sublayer, the NAL HRD parameters
  // (when general_nal_hrd_params_present_flag is 1) followed by the VCL HRD
  // parameters (when general_vcl_hrd_params_present_flag is 1).
  for (uint32_t i = ols_timing_hrd_parameters->firstSubLayer;
       i <= ols_timing_hrd_parameters->MaxSubLayersVal; i++) {
    // fixed_pic_rate_general_flag  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    ols_timing_hrd_parameters->fixed_pic_rate_general_flag.push_back(bits_tmp);

    // fixed_pic_rate_within_cvs_flag is inferred to be 1 when
    // fixed_pic_rate_general_flag is 1 (Section 7.4.6.2)
    uint32_t fixed_pic_rate_within_cvs_flag_value = 1;
    if (!ols_timing_hrd_parameters->fixed_pic_rate_general_flag.back()) {
      // fixed_pic_rate_within_cvs_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      ols_timing_hrd_parameters->fixed_pic_rate_within_cvs_flag.push_back(
          bits_tmp);
      fixed_pic_rate_within_cvs_flag_value =
          ols_timing_hrd_parameters->fixed_pic_rate_within_cvs_flag.back();
    }
    if (fixed_pic_rate_within_cvs_flag_value) {
      // elemental_duration_in_tc_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      if (golomb_tmp > 2047) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid elemental_duration_in_tc_minus1: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                golomb_tmp, 0, 2047);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      ols_timing_hrd_parameters->elemental_duration_in_tc_minus1.push_back(
          golomb_tmp);
    } else if ((ols_timing_hrd_parameters
                    ->general_nal_hrd_params_present_flag ||
                ols_timing_hrd_parameters
                    ->general_vcl_hrd_params_present_flag) &&
               ols_timing_hrd_parameters->hrd_cpb_cnt_minus1 == 0) {
      // low_delay_hrd_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      ols_timing_hrd_parameters->low_delay_hrd_flag.push_back(bits_tmp);
    }
    if (ols_timing_hrd_parameters->general_nal_hrd_params_present_flag) {
      // sublayer_hrd_parameters()
      {
        auto sublayer_hrd_parameters_tmp =
            H266SublayerHrdParametersParser::ParseSublayerHrdParameters(
                bit_buffer, i, ols_timing_hrd_parameters->hrd_cpb_cnt_minus1,
                ols_timing_hrd_parameters->general_du_hrd_params_present_flag);
        if (sublayer_hrd_parameters_tmp == nullptr) {
          return nullptr;
        }
        ols_timing_hrd_parameters->sublayer_hrd_parameters.push_back(
            std::move(sublayer_hrd_parameters_tmp));
      }
    }
    if (ols_timing_hrd_parameters->general_vcl_hrd_params_present_flag) {
      // sublayer_hrd_parameters()
      {
        auto sublayer_hrd_parameters_tmp =
            H266SublayerHrdParametersParser::ParseSublayerHrdParameters(
                bit_buffer, i, ols_timing_hrd_parameters->hrd_cpb_cnt_minus1,
                ols_timing_hrd_parameters->general_du_hrd_params_present_flag);
        if (sublayer_hrd_parameters_tmp == nullptr) {
          return nullptr;
        }
        ols_timing_hrd_parameters->sublayer_hrd_parameters.push_back(
            std::move(sublayer_hrd_parameters_tmp));
      }
    }
  }

  return ols_timing_hrd_parameters;
}

#ifdef FDUMP_DEFINE
void H266OlsTimingHrdParametersParser::OlsTimingHrdParametersState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "ols_timing_hrd_parameters {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "fixed_pic_rate_general_flag {");
  for (const uint32_t& v : fixed_pic_rate_general_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "fixed_pic_rate_within_cvs_flag {");
  for (const uint32_t& v : fixed_pic_rate_within_cvs_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "elemental_duration_in_tc_minus1 {");
  for (const uint32_t& v : elemental_duration_in_tc_minus1) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "low_delay_hrd_flag {");
  for (const uint32_t& v : low_delay_hrd_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  for (const auto& v : sublayer_hrd_parameters) {
    fdump_indent_level(outfp, indent_level);
    v->fdump(outfp, indent_level);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
