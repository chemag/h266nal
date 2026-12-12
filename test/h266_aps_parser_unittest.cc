/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_aps_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266ApsParserTest : public ::testing::Test {
 public:
  H266ApsParserTest() {}
  ~H266ApsParserTest() override {}
};

TEST_F(H266ApsParserTest, TestSampleApsAlf) {
  // ALF APS NAL unit payload from media/vvc.intra.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x07, 0xe1, 0x1c, 0xeb, 0x39, 0xc3, 0x22, 0xc9,
      0x08, 0xa0, 0x8c, 0x22, 0x5c, 0x30, 0x14, 0x08,
      0x7f, 0xe9, 0x92, 0xb9, 0x4f, 0x22, 0x5a, 0x0e,
      0xc2, 0x44
      // clang-format on
  };
  // fuzzer::conv: begin
  auto aps = H266ApsParser::ParseAps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(aps != nullptr);

  EXPECT_EQ(0, aps->aps_params_type);
  EXPECT_EQ(7, aps->aps_adaptation_parameter_set_id);
  EXPECT_EQ(1, aps->aps_chroma_present_flag);
  // alf_data
  EXPECT_EQ(1, aps->alf_data->alf_luma_filter_signal_flag);
  EXPECT_EQ(1, aps->alf_data->alf_chroma_filter_signal_flag);
  EXPECT_EQ(0, aps->alf_data->alf_cc_cb_filter_signal_flag);
  EXPECT_EQ(0, aps->alf_data->alf_cc_cr_filter_signal_flag);
  EXPECT_EQ(0, aps->alf_data->alf_luma_clip_flag);
  EXPECT_EQ(1, aps->alf_data->alf_luma_num_filters_signalled_minus1);
  EXPECT_THAT(
      aps->alf_data->alf_luma_coeff_delta_idx,
      ::testing::ElementsAreArray({0, 0, 1, 1, 1, 0, 0, 1, 1, 1, 0, 1, 0,
                                   1, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1, 1}));
  EXPECT_EQ(2, aps->alf_data->alf_luma_coeff_abs.size());
  EXPECT_THAT(
      aps->alf_data->alf_luma_coeff_abs[0],
      ::testing::ElementsAreArray({24, 4, 3, 16, 0, 34, 7, 4, 0, 23, 9, 15}));
  EXPECT_THAT(
      aps->alf_data->alf_luma_coeff_abs[1],
      ::testing::ElementsAreArray({0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0}));
  EXPECT_EQ(2, aps->alf_data->alf_luma_coeff_sign.size());
  EXPECT_THAT(aps->alf_data->alf_luma_coeff_sign[0],
              ::testing::ElementsAreArray({0, 1, 1, 0, 0, 1, 1, 0, 0, 1}));
  EXPECT_THAT(aps->alf_data->alf_luma_coeff_sign[1],
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(0, aps->alf_data->alf_chroma_clip_flag);
  EXPECT_EQ(1, aps->alf_data->alf_chroma_num_alt_filters_minus1);
  EXPECT_EQ(2, aps->alf_data->alf_chroma_coeff_abs.size());
  EXPECT_THAT(aps->alf_data->alf_chroma_coeff_abs[0],
              ::testing::ElementsAreArray({1, 2, 4, 2, 0, 3}));
  EXPECT_THAT(aps->alf_data->alf_chroma_coeff_abs[1],
              ::testing::ElementsAreArray({0, 4, 1, 13, 0, 17}));
  EXPECT_EQ(2, aps->alf_data->alf_chroma_coeff_sign.size());
  EXPECT_THAT(aps->alf_data->alf_chroma_coeff_sign[0],
              ::testing::ElementsAreArray({1, 1, 0, 1, 0}));
  EXPECT_THAT(aps->alf_data->alf_chroma_coeff_sign[1],
              ::testing::ElementsAreArray({1, 0, 1, 0}));
  EXPECT_EQ(2, aps->alf_data->alf_chroma_clip_idx.size());
  EXPECT_EQ(0, aps->alf_data->alf_chroma_clip_idx[0].size());
  EXPECT_EQ(0, aps->alf_data->alf_chroma_clip_idx[1].size());
  EXPECT_EQ(0, aps->aps_extension_flag);
}

TEST_F(H266ApsParserTest, TestSampleApsLmcs) {
  // LMCS APS NAL unit payload from media/vvc.lmcs.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x20, 0xa4, 0x49, 0x49, 0xce, 0xa5, 0xa1, 0x0b,
      0x5a, 0x10, 0xa5, 0x31
      // clang-format on
  };
  // fuzzer::conv: begin
  auto aps = H266ApsParser::ParseAps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(aps != nullptr);

  EXPECT_EQ(1, aps->aps_params_type);
  EXPECT_EQ(0, aps->aps_adaptation_parameter_set_id);
  EXPECT_EQ(1, aps->aps_chroma_present_flag);
  // lmcs_data
  EXPECT_EQ(1, aps->lmcs_data->lmcs_min_bin_idx);
  EXPECT_EQ(1, aps->lmcs_data->lmcs_delta_max_bin_idx);
  EXPECT_EQ(3, aps->lmcs_data->lmcs_delta_cw_prec_minus1);
  EXPECT_THAT(aps->lmcs_data->lmcs_delta_abs_cw,
              ::testing::ElementsAreArray(
                  {9, 9, 7, 7, 10, 11, 8, 8, 11, 11, 8, 8, 10, 10}));
  EXPECT_THAT(
      aps->lmcs_data->lmcs_delta_sign_cw_flag,
      ::testing::ElementsAreArray({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}));
  EXPECT_EQ(6, aps->lmcs_data->lmcs_delta_abs_crs);
  EXPECT_EQ(0, aps->lmcs_data->lmcs_delta_sign_crs_flag);
  EXPECT_EQ(0, aps->aps_extension_flag);
}

}  // namespace h266nal
