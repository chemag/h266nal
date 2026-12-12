/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_ols_timing_hrd_parameters_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266OlsTimingHrdParametersParserTest : public ::testing::Test {
 public:
  H266OlsTimingHrdParametersParserTest() {}
  ~H266OlsTimingHrdParametersParserTest() override {}
};

TEST_F(H266OlsTimingHrdParametersParserTest, TestSampleOlsTimingHrdParameters) {
  // ols_timing_hrd_parameters(5, 5) from the SPS of media/vvc.hrd.vvenc.266
  // (NAL and VCL HRD parameters, hrd_cpb_cnt_minus1 0)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xc0, 0x0c, 0x34, 0x00, 0x02, 0xdc, 0x6c, 0x00,
      0x61, 0xa0, 0x00, 0x16, 0xe3, 0x60
      // clang-format on
  };
  // fuzzer::conv: begin
  auto ols_timing_hrd_parameters =
      H266OlsTimingHrdParametersParser::ParseOlsTimingHrdParameters(
          buffer, arraysize(buffer), 5, 5, 1, 1, 0, 0);
  // fuzzer::conv: end

  EXPECT_TRUE(ols_timing_hrd_parameters != nullptr);

  EXPECT_THAT(ols_timing_hrd_parameters->fixed_pic_rate_general_flag,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0,
            ols_timing_hrd_parameters->fixed_pic_rate_within_cvs_flag.size());
  EXPECT_THAT(ols_timing_hrd_parameters->elemental_duration_in_tc_minus1,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(0, ols_timing_hrd_parameters->low_delay_hrd_flag.size());
  // sublayer_hrd_parameters
  EXPECT_THAT(ols_timing_hrd_parameters->sublayer_hrd_parameters[0]
                  ->bit_rate_value_minus1,
              ::testing::ElementsAreArray({1561}));
  EXPECT_THAT(ols_timing_hrd_parameters->sublayer_hrd_parameters[0]
                  ->cpb_size_value_minus1,
              ::testing::ElementsAreArray({46874}));
  EXPECT_EQ(0, ols_timing_hrd_parameters->sublayer_hrd_parameters[0]
                   ->cpb_size_du_value_minus1.size());
  EXPECT_EQ(0, ols_timing_hrd_parameters->sublayer_hrd_parameters[0]
                   ->bit_rate_du_value_minus1.size());
  EXPECT_THAT(ols_timing_hrd_parameters->sublayer_hrd_parameters[0]->cbr_flag,
              ::testing::ElementsAreArray({0}));
  // sublayer_hrd_parameters
  EXPECT_THAT(ols_timing_hrd_parameters->sublayer_hrd_parameters[1]
                  ->bit_rate_value_minus1,
              ::testing::ElementsAreArray({1561}));
  EXPECT_THAT(ols_timing_hrd_parameters->sublayer_hrd_parameters[1]
                  ->cpb_size_value_minus1,
              ::testing::ElementsAreArray({46874}));
  EXPECT_EQ(0, ols_timing_hrd_parameters->sublayer_hrd_parameters[1]
                   ->cpb_size_du_value_minus1.size());
  EXPECT_EQ(0, ols_timing_hrd_parameters->sublayer_hrd_parameters[1]
                   ->bit_rate_du_value_minus1.size());
  EXPECT_THAT(ols_timing_hrd_parameters->sublayer_hrd_parameters[1]->cbr_flag,
              ::testing::ElementsAreArray({0}));
}

}  // namespace h266nal
