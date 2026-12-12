/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_sublayer_hrd_parameters_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266SublayerHrdParametersParserTest : public ::testing::Test {
 public:
  H266SublayerHrdParametersParserTest() {}
  ~H266SublayerHrdParametersParserTest() override {}
};

TEST_F(H266SublayerHrdParametersParserTest, TestSampleSublayerHrdParameters) {
  // sublayer_hrd_parameters(5) from the SPS of media/vvc.hrd.vvenc.266
  // (hrd_cpb_cnt_minus1 0, general_du_hrd_params_present_flag 0)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x30, 0xd0, 0x00, 0x0b, 0x71, 0xb0
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sublayer_hrd_parameters =
      H266SublayerHrdParametersParser::ParseSublayerHrdParameters(
          buffer, arraysize(buffer), 5, 0, 0);
  // fuzzer::conv: end

  EXPECT_TRUE(sublayer_hrd_parameters != nullptr);

  EXPECT_THAT(sublayer_hrd_parameters->bit_rate_value_minus1,
              ::testing::ElementsAreArray({1561}));
  EXPECT_THAT(sublayer_hrd_parameters->cpb_size_value_minus1,
              ::testing::ElementsAreArray({46874}));
  EXPECT_EQ(0, sublayer_hrd_parameters->cpb_size_du_value_minus1.size());
  EXPECT_EQ(0, sublayer_hrd_parameters->bit_rate_du_value_minus1.size());
  EXPECT_THAT(sublayer_hrd_parameters->cbr_flag,
              ::testing::ElementsAreArray({0}));
}

}  // namespace h266nal
