/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_dpb_parameters_parser.h"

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

// Unpack RBSP and parse dpb_parameters state from the supplied buffer.
std::unique_ptr<H266DpbParametersParser::DpbParametersState>
H266DpbParametersParser::ParseDpbParameters(
    const uint8_t* data, size_t length, uint32_t MaxSubLayersMinus1,
    uint32_t subLayerInfoFlag) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseDpbParameters(&bit_buffer, MaxSubLayersMinus1, subLayerInfoFlag);
}

std::unique_ptr<H266DpbParametersParser::DpbParametersState>
H266DpbParametersParser::ParseDpbParameters(
    BitBuffer* bit_buffer, uint32_t MaxSubLayersMinus1,
    uint32_t subLayerInfoFlag) noexcept {
  uint32_t golomb_tmp;

  // H266 dpb_parameters() parser.
  // Section 7.3.4 ("DPB parameters syntax") of the H.266
  // standard for a complete description.
  auto dpb_parameters = std::make_unique<DpbParametersState>();

  // store input values
  dpb_parameters->MaxSubLayersMinus1 = MaxSubLayersMinus1;
  dpb_parameters->subLayerInfoFlag = subLayerInfoFlag;
  // The vectors keep the coded order: entry 0 is sublayer
  // (subLayerInfoFlag ? 0 : MaxSubLayersMinus1).
  for (uint32_t i = (dpb_parameters->subLayerInfoFlag
                         ? 0
                         : dpb_parameters->MaxSubLayersMinus1);
       i <= dpb_parameters->MaxSubLayersMinus1; i++) {
    // dpb_max_dec_pic_buffering_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
      return nullptr;
    }
    dpb_parameters->dpb_max_dec_pic_buffering_minus1.push_back(golomb_tmp);

    // dpb_max_num_reorder_pics  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
      return nullptr;
    }
    dpb_parameters->dpb_max_num_reorder_pics.push_back(golomb_tmp);

    // dpb_max_latency_increase_plus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
      return nullptr;
    }
    dpb_parameters->dpb_max_latency_increase_plus1.push_back(golomb_tmp);
  }

  return dpb_parameters;
}

#ifdef FDUMP_DEFINE
void H266DpbParametersParser::DpbParametersState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "dpb_parameters {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dpb_max_dec_pic_buffering_minus1 {");
  for (const uint32_t& v : dpb_max_dec_pic_buffering_minus1) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dpb_max_num_reorder_pics {");
  for (const uint32_t& v : dpb_max_num_reorder_pics) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dpb_max_latency_increase_plus1 {");
  for (const uint32_t& v : dpb_max_latency_increase_plus1) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
