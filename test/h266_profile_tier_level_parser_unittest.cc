/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_profile_tier_level_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266ProfileTierLevelParserTest : public ::testing::Test {
 public:
  H266ProfileTierLevelParserTest() {}
  ~H266ProfileTierLevelParserTest() override {}
};

TEST_F(H266ProfileTierLevelParserTest, TestSampleProfileTierLevel) {
  // profile_tier_level(1, 0) from the SPS of media/vvc.intra.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x02, 0x20, 0x80, 0x00
      // clang-format on
  };
  // fuzzer::conv: begin
  auto profile_tier_level = H266ProfileTierLevelParser::ParseProfileTierLevel(
      buffer, arraysize(buffer), 1, 0);
  // fuzzer::conv: end

  EXPECT_TRUE(profile_tier_level != nullptr);

  EXPECT_EQ(1, profile_tier_level->general_profile_idc);
  EXPECT_EQ(0, profile_tier_level->general_tier_flag);
  EXPECT_EQ(32, profile_tier_level->general_level_idc);
  EXPECT_EQ(1, profile_tier_level->ptl_frame_only_constraint_flag);
  EXPECT_EQ(0, profile_tier_level->ptl_multilayer_enabled_flag);
  // general_constraints_info
  EXPECT_EQ(0, profile_tier_level->general_constraints_info->gci_present_flag);
  EXPECT_EQ(0, profile_tier_level->ptl_sublayer_level_present_flag.size());
  EXPECT_EQ(0, profile_tier_level->sublayer_level_idc.size());
  EXPECT_EQ(0, profile_tier_level->ptl_num_sub_profiles);
  EXPECT_EQ(0, profile_tier_level->general_sub_profile_idc.size());
}

TEST_F(H266ProfileTierLevelParserTest, TestSampleProfileTierLevelSublayers) {
  // profile_tier_level(1, 5) from the SPS of media/vvc.420.8bit.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x02, 0x20, 0x80, 0x00, 0x00
      // clang-format on
  };
  // fuzzer::conv: begin
  auto profile_tier_level = H266ProfileTierLevelParser::ParseProfileTierLevel(
      buffer, arraysize(buffer), 1, 5);
  // fuzzer::conv: end

  EXPECT_TRUE(profile_tier_level != nullptr);

  EXPECT_EQ(1, profile_tier_level->general_profile_idc);
  EXPECT_EQ(0, profile_tier_level->general_tier_flag);
  EXPECT_EQ(32, profile_tier_level->general_level_idc);
  EXPECT_EQ(1, profile_tier_level->ptl_frame_only_constraint_flag);
  EXPECT_EQ(0, profile_tier_level->ptl_multilayer_enabled_flag);
  // general_constraints_info
  EXPECT_EQ(0, profile_tier_level->general_constraints_info->gci_present_flag);
  EXPECT_THAT(profile_tier_level->ptl_sublayer_level_present_flag,
              ::testing::ElementsAreArray({0, 0, 0, 0, 0}));
  EXPECT_EQ(0, profile_tier_level->sublayer_level_idc.size());
  EXPECT_EQ(0, profile_tier_level->ptl_num_sub_profiles);
  EXPECT_EQ(0, profile_tier_level->general_sub_profile_idc.size());
}

}  // namespace h266nal
