/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_dci_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266DciParserTest : public ::testing::Test {
 public:
  H266DciParserTest() {}
  ~H266DciParserTest() override {}
};

TEST_F(H266DciParserTest, TestSampleDci) {
  // DCI NAL unit payload from media/vvc.idr.dci.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x02, 0x20, 0x80, 0x00, 0x40
      // clang-format on
  };
  // fuzzer::conv: begin
  auto dci = H266DciParser::ParseDci(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(dci != nullptr);

  EXPECT_EQ(0, dci->dci_reserved_zero_4bits);
  EXPECT_EQ(0, dci->dci_num_ptls_minus1);
  // profile_tier_level
  EXPECT_EQ(1, dci->profile_tier_level[0]->general_profile_idc);
  EXPECT_EQ(0, dci->profile_tier_level[0]->general_tier_flag);
  EXPECT_EQ(32, dci->profile_tier_level[0]->general_level_idc);
  EXPECT_EQ(1, dci->profile_tier_level[0]->ptl_frame_only_constraint_flag);
  EXPECT_EQ(0, dci->profile_tier_level[0]->ptl_multilayer_enabled_flag);
  // general_constraints_info
  EXPECT_EQ(
      0,
      dci->profile_tier_level[0]->general_constraints_info->gci_present_flag);
  EXPECT_EQ(0,
            dci->profile_tier_level[0]->ptl_sublayer_level_present_flag.size());
  EXPECT_EQ(0, dci->profile_tier_level[0]->sublayer_level_idc.size());
  EXPECT_EQ(0, dci->profile_tier_level[0]->ptl_num_sub_profiles);
  EXPECT_EQ(0, dci->profile_tier_level[0]->general_sub_profile_idc.size());
  EXPECT_EQ(0, dci->dci_extension_flag);
}

}  // namespace h266nal
