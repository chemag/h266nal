/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_aps_parser.h"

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

// Unpack RBSP and parse aps state from the supplied buffer.
std::shared_ptr<H266ApsParser::ApsState> H266ApsParser::ParseAps(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseAps(&bit_buffer);
}

std::shared_ptr<H266ApsParser::ApsState> H266ApsParser::ParseAps(
    BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;

  // H266 adaptation_parameter_set_rbsp() parser.
  // Section 7.3.2.6 ("Adaptation parameter set RBSP syntax") of the H.266
  // standard for a complete description.
  auto aps = std::make_shared<ApsState>();

  // aps_params_type  u(3)
  if (!bit_buffer->ReadBits(3, aps->aps_params_type)) {
    return nullptr;
  }

  // aps_adaptation_parameter_set_id  u(5)
  if (!bit_buffer->ReadBits(5, aps->aps_adaptation_parameter_set_id)) {
    return nullptr;
  }

  // Section 7.4.3.6: "When aps_params_type is equal to ALF_APS or
  // SCALING_APS, the value of aps_adaptation_parameter_set_id shall be in the
  // range of 0 to 7, inclusive. When aps_params_type is equal to LMCS_APS,
  // the value of aps_adaptation_parameter_set_id shall be in the range of 0
  // to 3, inclusive."
  if (aps->aps_adaptation_parameter_set_id >
      (aps->aps_params_type == LMCS_APS ? 3u : 7u)) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid aps_adaptation_parameter_set_id: %" PRIu32
            " (aps_params_type: %" PRIu32 ")\n",
            aps->aps_adaptation_parameter_set_id, aps->aps_params_type);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // aps_chroma_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, aps->aps_chroma_present_flag)) {
    return nullptr;
  }
  if (aps->aps_params_type == ALF_APS) {
    // alf_data()
    aps->alf_data = H266AlfDataParser::ParseAlfData(
        bit_buffer, aps->aps_chroma_present_flag);
    if (aps->alf_data == nullptr) {
      return nullptr;
    }
  } else if (aps->aps_params_type == LMCS_APS) {
    // lmcs_data()
    aps->lmcs_data = H266LmcsDataParser::ParseLmcsData(
        bit_buffer, aps->aps_chroma_present_flag);
    if (aps->lmcs_data == nullptr) {
      return nullptr;
    }
  } else if (aps->aps_params_type == SCALING_APS) {
    // scaling_list_data()
    aps->scaling_list_data = H266ScalingListDataParser::ParseScalingListData(
        bit_buffer, aps->aps_chroma_present_flag);
    if (aps->scaling_list_data == nullptr) {
      return nullptr;
    }
  } else {
    // Table 6: the other values of aps_params_type are reserved
    report_unimplemented("reserved aps_params_type", "aps()");
    return nullptr;
  }

  // aps_extension_flag  u(1)
  if (!bit_buffer->ReadBits(1, aps->aps_extension_flag)) {
    return nullptr;
  }
  if (aps->aps_extension_flag) {
    while (more_rbsp_data(bit_buffer)) {
      // aps_extension_data_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      aps->aps_extension_data_flag.push_back(bits_tmp);
    }
  }
  rbsp_trailing_bits(bit_buffer);

  return aps;
}

#ifdef FDUMP_DEFINE
void H266ApsParser::ApsState::fdump(FILE* outfp, int indent_level) const {
  fprintf(outfp, "aps {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "aps_params_type: %u", aps_params_type);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "aps_adaptation_parameter_set_id: %u",
          aps_adaptation_parameter_set_id);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "aps_chroma_present_flag: %u", aps_chroma_present_flag);
  if (aps_params_type == ALF_APS) {
    if (alf_data) {
      fdump_indent_level(outfp, indent_level);
      alf_data->fdump(outfp, indent_level);
    }
  } else if (aps_params_type == LMCS_APS) {
    if (lmcs_data) {
      fdump_indent_level(outfp, indent_level);
      lmcs_data->fdump(outfp, indent_level);
    }
  } else if (aps_params_type == SCALING_APS) {
    if (scaling_list_data) {
      fdump_indent_level(outfp, indent_level);
      scaling_list_data->fdump(outfp, indent_level);
    }
  } else {
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "aps_extension_flag: %u", aps_extension_flag);
  if (aps_extension_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "aps_extension_data_flag {");
    for (const uint32_t& v : aps_extension_data_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
