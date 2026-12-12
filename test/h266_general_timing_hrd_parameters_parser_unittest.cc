/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_general_timing_hrd_parameters_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266GeneralTimingHrdParametersParserTest : public ::testing::Test {
 public:
  H266GeneralTimingHrdParametersParserTest() {}
  ~H266GeneralTimingHrdParametersParserTest() override {}
};

TEST_F(H266GeneralTimingHrdParametersParserTest,
       TestSampleGeneralTimingHrdParameters) {
  // general_timing_hrd_parameters() from the SPS of media/vvc.hrd.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x1e,
      0xe0, 0x18
      // clang-format on
  };
  // fuzzer::conv: begin
  auto general_timing_hrd_parameters =
      H266GeneralTimingHrdParametersParser::ParseGeneralTimingHrdParameters(
          buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(general_timing_hrd_parameters != nullptr);

  EXPECT_EQ(1, general_timing_hrd_parameters->num_units_in_tick);
  EXPECT_EQ(30, general_timing_hrd_parameters->time_scale);
  EXPECT_EQ(1,
            general_timing_hrd_parameters->general_nal_hrd_params_present_flag);
  EXPECT_EQ(1,
            general_timing_hrd_parameters->general_vcl_hrd_params_present_flag);
  EXPECT_EQ(
      1,
      general_timing_hrd_parameters->general_same_pic_timing_in_all_ols_flag);
  EXPECT_EQ(0,
            general_timing_hrd_parameters->general_du_hrd_params_present_flag);
  EXPECT_EQ(0, general_timing_hrd_parameters->bit_rate_scale);
  EXPECT_EQ(1, general_timing_hrd_parameters->cpb_size_scale);
  EXPECT_EQ(0, general_timing_hrd_parameters->hrd_cpb_cnt_minus1);
}

}  // namespace h266nal
