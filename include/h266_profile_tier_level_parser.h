/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_general_constraints_info_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a profile_tier_level() (Section 7.3.3.1) from an H266
// NALU.
class H266ProfileTierLevelParser {
 public:
  // The parsed state of the profile_tier_level().
  struct ProfileTierLevelState {
    ProfileTierLevelState() = default;
    ~ProfileTierLevelState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ProfileTierLevelState(const ProfileTierLevelState&) = delete;
    ProfileTierLevelState(ProfileTierLevelState&&) = delete;
    ProfileTierLevelState& operator=(const ProfileTierLevelState&) = delete;
    ProfileTierLevelState& operator=(ProfileTierLevelState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t profileTierPresentFlag = 0;
    uint32_t MaxNumSubLayersMinus1 = 0;

    // contents
    uint32_t general_profile_idc = 0;
    uint32_t general_tier_flag = 0;
    uint32_t general_level_idc = 0;
    uint32_t ptl_frame_only_constraint_flag = 0;
    uint32_t ptl_multilayer_enabled_flag = 0;
    std::unique_ptr<
        struct H266GeneralConstraintsInfoParser::GeneralConstraintsInfoState>
        general_constraints_info;
    std::vector<uint32_t> ptl_sublayer_level_present_flag;
    std::vector<uint32_t> sublayer_level_idc;
    uint32_t ptl_num_sub_profiles = 0;
    std::vector<uint32_t> general_sub_profile_idc;
  };

  // Unpack RBSP and parse profile_tier_level state from the supplied buffer.
  static std::unique_ptr<ProfileTierLevelState> ParseProfileTierLevel(
      const uint8_t* data, size_t length, uint32_t profileTierPresentFlag,
      uint32_t MaxNumSubLayersMinus1) noexcept;
  static std::unique_ptr<ProfileTierLevelState> ParseProfileTierLevel(
      BitBuffer* bit_buffer, uint32_t profileTierPresentFlag,
      uint32_t MaxNumSubLayersMinus1) noexcept;
};

}  // namespace h266nal
