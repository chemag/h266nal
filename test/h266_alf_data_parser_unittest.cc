/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_alf_data_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266AlfDataParserTest : public ::testing::Test {
 public:
  H266AlfDataParserTest() {}
  ~H266AlfDataParserTest() override {}
};

TEST_F(H266AlfDataParserTest, TestSampleAlfData) {
  // alf_data() from the APS of media/vvc.alf.ccalf.vvenc.266 (luma, chroma, and
  // CC-ALF Cr filters) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xc1, 0x01, 0xa0, 0xd8, 0x00, 0x06, 0x80, 0x43,
      0xd8, 0xe3, 0x1c, 0x48, 0x48, 0x20, 0x1c, 0x8a,
      0x35, 0x55, 0x58, 0x84, 0x28, 0x87, 0x24, 0xcf,
      0xff, 0x92, 0xc7, 0xc7, 0x10, 0x2a, 0x18, 0x8c,
      0xdf, 0xa8
      // clang-format on
  };
  // fuzzer::conv: begin
  auto alf_data = H266AlfDataParser::ParseAlfData(buffer, arraysize(buffer), 1);
  // fuzzer::conv: end

  EXPECT_TRUE(alf_data != nullptr);

  EXPECT_EQ(1, alf_data->alf_luma_filter_signal_flag);
  EXPECT_EQ(1, alf_data->alf_chroma_filter_signal_flag);
  EXPECT_EQ(0, alf_data->alf_cc_cb_filter_signal_flag);
  EXPECT_EQ(0, alf_data->alf_cc_cr_filter_signal_flag);
  EXPECT_EQ(0, alf_data->alf_luma_clip_flag);
  EXPECT_EQ(3, alf_data->alf_luma_num_filters_signalled_minus1);
  EXPECT_THAT(
      alf_data->alf_luma_coeff_delta_idx,
      ::testing::ElementsAreArray({0, 0, 1, 2, 2, 0, 0, 3, 1, 2, 0, 0, 0,
                                   0, 0, 0, 0, 1, 2, 2, 0, 0, 0, 1, 0}));
  EXPECT_EQ(4, alf_data->alf_luma_coeff_abs.size());
  EXPECT_THAT(
      alf_data->alf_luma_coeff_abs[0],
      ::testing::ElementsAreArray({6, 2, 6, 5, 2, 8, 8, 15, 13, 0, 9, 2}));
  EXPECT_THAT(
      alf_data->alf_luma_coeff_abs[1],
      ::testing::ElementsAreArray({0, 1, 1, 1, 2, 3, 1, 4, 3, 2, 3, 5}));
  EXPECT_THAT(
      alf_data->alf_luma_coeff_abs[2],
      ::testing::ElementsAreArray({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}));
  EXPECT_THAT(
      alf_data->alf_luma_coeff_abs[3],
      ::testing::ElementsAreArray({0, 3, 2, 6, 0, 13, 1, 20, 11, 0, 11, 0}));
  EXPECT_EQ(4, alf_data->alf_luma_coeff_sign.size());
  EXPECT_THAT(alf_data->alf_luma_coeff_sign[0],
              ::testing::ElementsAreArray({1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0}));
  EXPECT_THAT(alf_data->alf_luma_coeff_sign[1],
              ::testing::ElementsAreArray({1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0}));
  EXPECT_EQ(0, alf_data->alf_luma_coeff_sign[2].size());
  EXPECT_THAT(alf_data->alf_luma_coeff_sign[3],
              ::testing::ElementsAreArray({1, 0, 1, 0, 0, 0, 0, 1}));
  EXPECT_EQ(0, alf_data->alf_chroma_clip_flag);
  EXPECT_EQ(0, alf_data->alf_chroma_num_alt_filters_minus1);
  EXPECT_EQ(1, alf_data->alf_chroma_coeff_abs.size());
  EXPECT_THAT(alf_data->alf_chroma_coeff_abs[0],
              ::testing::ElementsAreArray({0, 0, 0, 0, 0, 1}));
  EXPECT_EQ(1, alf_data->alf_chroma_coeff_sign.size());
  EXPECT_THAT(alf_data->alf_chroma_coeff_sign[0],
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(1, alf_data->alf_chroma_clip_idx.size());
  EXPECT_EQ(0, alf_data->alf_chroma_clip_idx[0].size());
}

}  // namespace h266nal
