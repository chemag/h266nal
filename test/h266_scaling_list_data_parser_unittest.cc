/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_scaling_list_data_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266ScalingListDataParserTest : public ::testing::Test {
 public:
  H266ScalingListDataParserTest() {}
  ~H266ScalingListDataParserTest() override {}
};

TEST_F(H266ScalingListDataParserTest, TestScalingListData) {
  // spec-built scaling_list_data() with aps_chroma_present_flag 0 (no
  // encoder at hand writes explicit scaling lists): ids 2 and 27 coded,
  // the others copied
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x02, 0x1f, 0xff, 0xff, 0xff, 0x80, 0x83, 0xff,
      0xff, 0xff, 0xff, 0xff, 0xfc
      // clang-format on
  };
  // fuzzer::conv: begin
  auto scaling_list_data = H266ScalingListDataParser::ParseScalingListData(
      buffer, arraysize(buffer), 0);
  // fuzzer::conv: end

  EXPECT_TRUE(scaling_list_data != nullptr);

  EXPECT_THAT(scaling_list_data->scaling_list_copy_mode_flag,
              ::testing::ElementsAreArray({0, 1, 1, 1, 1, 1, 1, 1, 1, 0}));
  EXPECT_THAT(scaling_list_data->scaling_list_pred_mode_flag,
              ::testing::ElementsAreArray({0, 0}));
  EXPECT_THAT(scaling_list_data->scaling_list_pred_id_delta,
              ::testing::ElementsAreArray({0, 0, 0, 0, 0, 0, 0}));
  EXPECT_THAT(scaling_list_data->scaling_list_dc_coef,
              ::testing::ElementsAreArray({16}));
  EXPECT_EQ(28, scaling_list_data->scaling_list_delta_coef.size());
  EXPECT_THAT(scaling_list_data->scaling_list_delta_coef[2],
              ::testing::ElementsAreArray(
                  {8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}));
  EXPECT_EQ(0, scaling_list_data->scaling_list_delta_coef[5].size());
  // id 27 skips the coefficients with x >= 4 and y >= 4
  EXPECT_EQ(48, scaling_list_data->scaling_list_delta_coef[27].size());
}

}  // namespace h266nal
