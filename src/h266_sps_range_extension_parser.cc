/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_sps_range_extension_parser.h"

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

// Unpack RBSP and parse sps_range_extension state from the supplied buffer.
std::unique_ptr<H266SpsRangeExtensionParser::SpsRangeExtensionState>
H266SpsRangeExtensionParser::ParseSpsRangeExtension(
    const uint8_t* data, size_t length,
    uint32_t sps_transform_skip_enabled_flag) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseSpsRangeExtension(&bit_buffer, sps_transform_skip_enabled_flag);
}

std::unique_ptr<H266SpsRangeExtensionParser::SpsRangeExtensionState>
H266SpsRangeExtensionParser::ParseSpsRangeExtension(
    BitBuffer* bit_buffer, uint32_t sps_transform_skip_enabled_flag) noexcept {
  // H266 sps_range_extension() parser.
  // Section 7.3.2.22 ("Sequence parameter set range extension syntax") of the
  // H.266 standard for a complete description.
  auto sps_range_extension = std::make_unique<SpsRangeExtensionState>();

  // store input values
  sps_range_extension->sps_transform_skip_enabled_flag =
      sps_transform_skip_enabled_flag;

  // sps_extended_precision_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            sps_range_extension->sps_extended_precision_flag)) {
    return nullptr;
  }
  if (sps_range_extension->sps_transform_skip_enabled_flag) {
    // sps_ts_residual_coding_rice_present_in_sh_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, sps_range_extension
                   ->sps_ts_residual_coding_rice_present_in_sh_flag)) {
      return nullptr;
    }
  }

  // sps_rrc_rice_extension_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            sps_range_extension->sps_rrc_rice_extension_flag)) {
    return nullptr;
  }

  // sps_persistent_rice_adaptation_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(
          1,
          sps_range_extension->sps_persistent_rice_adaptation_enabled_flag)) {
    return nullptr;
  }

  // sps_reverse_last_sig_coeff_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(
          1, sps_range_extension->sps_reverse_last_sig_coeff_enabled_flag)) {
    return nullptr;
  }

  return sps_range_extension;
}

#ifdef FDUMP_DEFINE
void H266SpsRangeExtensionParser::SpsRangeExtensionState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "sps_range_extension {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_extended_precision_flag: %u",
          sps_extended_precision_flag);
  if (sps_transform_skip_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_ts_residual_coding_rice_present_in_sh_flag: %u",
            sps_ts_residual_coding_rice_present_in_sh_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_rrc_rice_extension_flag: %u",
          sps_rrc_rice_extension_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_persistent_rice_adaptation_enabled_flag: %u",
          sps_persistent_rice_adaptation_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_reverse_last_sig_coeff_enabled_flag: %u",
          sps_reverse_last_sig_coeff_enabled_flag);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
