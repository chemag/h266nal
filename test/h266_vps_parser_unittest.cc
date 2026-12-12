/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_vps_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266VpsParserTest : public ::testing::Test {
 public:
  H266VpsParserTest() {}
  ~H266VpsParserTest() override {}
};

TEST_F(H266VpsParserTest, TestVpsTwoLayers) {
  // spec-built video_parameter_set_rbsp() for two layers, the second one
  // depending on the first (no encoder at hand writes a VPS)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x10, 0x40, 0x00, 0x48, 0x03, 0x22, 0x33, 0xc0,
      0x00, 0x22, 0x40, 0xc0, 0x00, 0x95, 0xc0, 0x2c,
      0x20, 0x12, 0x15, 0x90
      // clang-format on
  };
  // fuzzer::conv: begin
  auto vps = H266VpsParser::ParseVps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(vps != nullptr);

  EXPECT_EQ(1, vps->vps_video_parameter_set_id);
  EXPECT_EQ(1, vps->vps_max_layers_minus1);
  EXPECT_EQ(0, vps->vps_max_sublayers_minus1);
  EXPECT_EQ(1, vps->vps_default_ptl_dpb_hrd_max_tid_flag);
  EXPECT_EQ(0, vps->vps_all_independent_layers_flag);
  EXPECT_THAT(vps->vps_layer_id, ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(vps->vps_independent_layer_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(vps->vps_max_tid_ref_present_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(2, vps->vps_direct_ref_layer_flag.size());
  EXPECT_EQ(0, vps->vps_direct_ref_layer_flag[0].size());
  EXPECT_THAT(vps->vps_direct_ref_layer_flag[1],
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0, vps->vps_each_layer_is_an_ols_flag);
  EXPECT_EQ(0, vps->vps_ols_mode_idc);
  EXPECT_EQ(1, vps->vps_num_ptls_minus1);
  EXPECT_THAT(vps->vps_pt_present_flag, ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0, vps->vps_ptl_max_tid.size());
  EXPECT_EQ(2, vps->profile_tier_level.size());
  EXPECT_EQ(17, vps->profile_tier_level[0]->general_profile_idc);
  EXPECT_EQ(51, vps->profile_tier_level[0]->general_level_idc);
  EXPECT_EQ(1, vps->profile_tier_level[0]->ptl_multilayer_enabled_flag);
  EXPECT_EQ(64, vps->profile_tier_level[1]->general_level_idc);
  EXPECT_EQ(0, vps->vps_ols_ptl_idx.size());
  EXPECT_EQ(0, vps->vps_num_dpb_params_minus1);
  EXPECT_EQ(1, vps->dpb_parameters.size());
  EXPECT_THAT(vps->dpb_parameters[0]->dpb_max_dec_pic_buffering_minus1,
              ::testing::ElementsAreArray({4}));
  EXPECT_THAT(vps->vps_ols_dpb_pic_width, ::testing::ElementsAreArray({352}));
  EXPECT_THAT(vps->vps_ols_dpb_pic_height, ::testing::ElementsAreArray({288}));
  EXPECT_THAT(vps->vps_ols_dpb_chroma_format, ::testing::ElementsAreArray({1}));
  EXPECT_THAT(vps->vps_ols_dpb_bitdepth_minus8,
              ::testing::ElementsAreArray({2}));
  EXPECT_EQ(0, vps->vps_timing_hrd_params_present_flag);
  EXPECT_EQ(0, vps->vps_extension_flag);
  // derived values
  EXPECT_EQ(2, vps->TotalNumOlss);
  EXPECT_THAT(vps->NumLayersInOls, ::testing::ElementsAreArray({1, 2}));
  EXPECT_EQ(1, vps->NumMultiLayerOlss);
  EXPECT_EQ(1, vps->VpsNumDpbParams);
}

}  // namespace h266nal
