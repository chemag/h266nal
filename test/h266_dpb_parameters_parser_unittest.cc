/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_dpb_parameters_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266DpbParametersParserTest : public ::testing::Test {
 public:
  H266DpbParametersParserTest() {}
  ~H266DpbParametersParserTest() override {}
};

TEST_F(H266DpbParametersParserTest, TestSampleDpbParameters) {
  // dpb_parameters(5, 0) from the SPS of media/vvc.420.8bit.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x39, 0xa0
      // clang-format on
  };
  // fuzzer::conv: begin
  auto dpb_parameters = H266DpbParametersParser::ParseDpbParameters(
      buffer, arraysize(buffer), 5, 0);
  // fuzzer::conv: end

  EXPECT_TRUE(dpb_parameters != nullptr);

  EXPECT_THAT(dpb_parameters->dpb_max_dec_pic_buffering_minus1,
              ::testing::ElementsAreArray({6}));
  EXPECT_THAT(dpb_parameters->dpb_max_num_reorder_pics,
              ::testing::ElementsAreArray({5}));
  EXPECT_THAT(dpb_parameters->dpb_max_latency_increase_plus1,
              ::testing::ElementsAreArray({0}));
}

TEST_F(H266DpbParametersParserTest, TestDpbParametersSublayerInfo) {
  // spec-built dpb_parameters(2, 1)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x59, 0x14, 0xcc, 0x40
      // clang-format on
  };
  // fuzzer::conv: begin
  auto dpb_parameters = H266DpbParametersParser::ParseDpbParameters(
      buffer, arraysize(buffer), 2, 1);
  // fuzzer::conv: end

  EXPECT_TRUE(dpb_parameters != nullptr);

  EXPECT_THAT(dpb_parameters->dpb_max_dec_pic_buffering_minus1,
              ::testing::ElementsAreArray({1, 3, 5}));
  EXPECT_THAT(dpb_parameters->dpb_max_num_reorder_pics,
              ::testing::ElementsAreArray({0, 1, 2}));
  EXPECT_THAT(dpb_parameters->dpb_max_latency_increase_plus1,
              ::testing::ElementsAreArray({0, 0, 7}));
}

}  // namespace h266nal
