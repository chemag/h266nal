/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_sublayer_hrd_parameters_parser.h"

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

// Unpack RBSP and parse sublayer_hrd_parameters state from the supplied buffer.
std::unique_ptr<H266SublayerHrdParametersParser::SublayerHrdParametersState>
H266SublayerHrdParametersParser::ParseSublayerHrdParameters(
    const uint8_t* data, size_t length, uint32_t subLayerId,
    uint32_t hrd_cpb_cnt_minus1,
    uint32_t general_du_hrd_params_present_flag) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseSublayerHrdParameters(&bit_buffer, subLayerId, hrd_cpb_cnt_minus1,
                                    general_du_hrd_params_present_flag);
}

std::unique_ptr<H266SublayerHrdParametersParser::SublayerHrdParametersState>
H266SublayerHrdParametersParser::ParseSublayerHrdParameters(
    BitBuffer* bit_buffer, uint32_t subLayerId, uint32_t hrd_cpb_cnt_minus1,
    uint32_t general_du_hrd_params_present_flag) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;

  // H266 sublayer_hrd_parameters() parser.
  // Section 7.3.5.3 ("Sublayer HRD parameters syntax") of the H.266
  // standard for a complete description.
  auto sublayer_hrd_parameters = std::make_unique<SublayerHrdParametersState>();

  // store input values
  sublayer_hrd_parameters->subLayerId = subLayerId;
  sublayer_hrd_parameters->hrd_cpb_cnt_minus1 = hrd_cpb_cnt_minus1;
  sublayer_hrd_parameters->general_du_hrd_params_present_flag =
      general_du_hrd_params_present_flag;
  for (uint32_t j = 0; j <= sublayer_hrd_parameters->hrd_cpb_cnt_minus1; j++) {
    // bit_rate_value_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
      return nullptr;
    }
    sublayer_hrd_parameters->bit_rate_value_minus1.push_back(golomb_tmp);

    // cpb_size_value_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
      return nullptr;
    }
    sublayer_hrd_parameters->cpb_size_value_minus1.push_back(golomb_tmp);
    if (sublayer_hrd_parameters->general_du_hrd_params_present_flag) {
      // cpb_size_du_value_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      sublayer_hrd_parameters->cpb_size_du_value_minus1.push_back(golomb_tmp);

      // bit_rate_du_value_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      sublayer_hrd_parameters->bit_rate_du_value_minus1.push_back(golomb_tmp);
    }

    // cbr_flag  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    sublayer_hrd_parameters->cbr_flag.push_back(bits_tmp);
  }

  return sublayer_hrd_parameters;
}

#ifdef FDUMP_DEFINE
void H266SublayerHrdParametersParser::SublayerHrdParametersState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "sublayer_hrd_parameters {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "bit_rate_value_minus1 {");
  for (const uint32_t& v : bit_rate_value_minus1) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "cpb_size_value_minus1 {");
  for (const uint32_t& v : cpb_size_value_minus1) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "cpb_size_du_value_minus1 {");
  for (const uint32_t& v : cpb_size_du_value_minus1) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "bit_rate_du_value_minus1 {");
  for (const uint32_t& v : bit_rate_du_value_minus1) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "cbr_flag {");
  for (const uint32_t& v : cbr_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
