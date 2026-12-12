/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_profile_tier_level_parser.h"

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

// Unpack RBSP and parse profile_tier_level state from the supplied buffer.
std::unique_ptr<H266ProfileTierLevelParser::ProfileTierLevelState>
H266ProfileTierLevelParser::ParseProfileTierLevel(
    const uint8_t* data, size_t length, uint32_t profileTierPresentFlag,
    uint32_t MaxNumSubLayersMinus1) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseProfileTierLevel(&bit_buffer, profileTierPresentFlag,
                               MaxNumSubLayersMinus1);
}

std::unique_ptr<H266ProfileTierLevelParser::ProfileTierLevelState>
H266ProfileTierLevelParser::ParseProfileTierLevel(
    BitBuffer* bit_buffer, uint32_t profileTierPresentFlag,
    uint32_t MaxNumSubLayersMinus1) noexcept {
  uint32_t bits_tmp;

  // H266 profile_tier_level() parser.
  // Section 7.3.3.1 ("General profile, tier, and level syntax") of the H.266
  // standard for a complete description.
  auto profile_tier_level = std::make_unique<ProfileTierLevelState>();

  // store input values
  profile_tier_level->profileTierPresentFlag = profileTierPresentFlag;
  profile_tier_level->MaxNumSubLayersMinus1 = MaxNumSubLayersMinus1;
  if (profile_tier_level->profileTierPresentFlag) {
    // general_profile_idc  u(7)
    if (!bit_buffer->ReadBits(7, profile_tier_level->general_profile_idc)) {
      return nullptr;
    }

    // general_tier_flag  u(1)
    if (!bit_buffer->ReadBits(1, profile_tier_level->general_tier_flag)) {
      return nullptr;
    }
  }

  // general_level_idc  u(8)
  if (!bit_buffer->ReadBits(8, profile_tier_level->general_level_idc)) {
    return nullptr;
  }

  // ptl_frame_only_constraint_flag  u(1)
  if (!bit_buffer->ReadBits(
          1, profile_tier_level->ptl_frame_only_constraint_flag)) {
    return nullptr;
  }

  // ptl_multilayer_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            profile_tier_level->ptl_multilayer_enabled_flag)) {
    return nullptr;
  }
  if (profile_tier_level->profileTierPresentFlag) {
    // general_constraints_info()
    profile_tier_level->general_constraints_info =
        H266GeneralConstraintsInfoParser::ParseGeneralConstraintsInfo(
            bit_buffer);
    if (profile_tier_level->general_constraints_info == nullptr) {
      return nullptr;
    }
  }

  // The sublayer loops run from i = MaxNumSubLayersMinus1 - 1 down to 0. The
  // vectors keep the coded order: entry k is sublayer
  // MaxNumSubLayersMinus1 - 1 - k.
  for (uint32_t k = 0; k < profile_tier_level->MaxNumSubLayersMinus1; k++) {
    // ptl_sublayer_level_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    profile_tier_level->ptl_sublayer_level_present_flag.push_back(bits_tmp);
  }
  while (!byte_aligned(bit_buffer)) {
    // ptl_reserved_zero_bit  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
  }
  for (uint32_t k = 0; k < profile_tier_level->MaxNumSubLayersMinus1; k++) {
    if (profile_tier_level->ptl_sublayer_level_present_flag[k]) {
      // sublayer_level_idc  u(8)
      if (!bit_buffer->ReadBits(8, bits_tmp)) {
        return nullptr;
      }
      profile_tier_level->sublayer_level_idc.push_back(bits_tmp);
    }
  }
  if (profile_tier_level->profileTierPresentFlag) {
    // ptl_num_sub_profiles  u(8)
    if (!bit_buffer->ReadBits(8, profile_tier_level->ptl_num_sub_profiles)) {
      return nullptr;
    }
    for (uint32_t i = 0; i < profile_tier_level->ptl_num_sub_profiles; i++) {
      // general_sub_profile_idc  u(32)
      if (!bit_buffer->ReadBits(32, bits_tmp)) {
        return nullptr;
      }
      profile_tier_level->general_sub_profile_idc.push_back(bits_tmp);
    }
  }

  return profile_tier_level;
}

#ifdef FDUMP_DEFINE
void H266ProfileTierLevelParser::ProfileTierLevelState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "profile_tier_level {");
  indent_level = indent_level_incr(indent_level);
  if (profileTierPresentFlag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_profile_idc: %u", general_profile_idc);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_tier_flag: %u", general_tier_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "general_level_idc: %u", general_level_idc);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ptl_frame_only_constraint_flag: %u",
          ptl_frame_only_constraint_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ptl_multilayer_enabled_flag: %u",
          ptl_multilayer_enabled_flag);
  if (profileTierPresentFlag) {
    if (general_constraints_info) {
      fdump_indent_level(outfp, indent_level);
      general_constraints_info->fdump(outfp, indent_level);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ptl_sublayer_level_present_flag {");
  for (const uint32_t& v : ptl_sublayer_level_present_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sublayer_level_idc {");
  for (const uint32_t& v : sublayer_level_idc) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");
  if (profileTierPresentFlag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ptl_num_sub_profiles: %u", ptl_num_sub_profiles);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_sub_profile_idc {");
    for (const uint32_t& v : general_sub_profile_idc) {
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
