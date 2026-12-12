/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_lmcs_data_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266LmcsDataParserTest : public ::testing::Test {
 public:
  H266LmcsDataParserTest() {}
  ~H266LmcsDataParserTest() override {}
};

TEST_F(H266LmcsDataParserTest, TestSampleLmcsData) {
  // lmcs_data() from the APS of media/vvc.lmcs.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x48, 0x92, 0x93, 0x9d, 0x4b, 0x42, 0x16, 0xb4,
      0x21, 0x4a, 0x60
      // clang-format on
  };
  // fuzzer::conv: begin
  auto lmcs_data =
      H266LmcsDataParser::ParseLmcsData(buffer, arraysize(buffer), 1);
  // fuzzer::conv: end

  EXPECT_TRUE(lmcs_data != nullptr);

  EXPECT_EQ(1, lmcs_data->lmcs_min_bin_idx);
  EXPECT_EQ(1, lmcs_data->lmcs_delta_max_bin_idx);
  EXPECT_EQ(3, lmcs_data->lmcs_delta_cw_prec_minus1);
  EXPECT_THAT(lmcs_data->lmcs_delta_abs_cw,
              ::testing::ElementsAreArray(
                  {9, 9, 7, 7, 10, 11, 8, 8, 11, 11, 8, 8, 10, 10}));
  EXPECT_THAT(
      lmcs_data->lmcs_delta_sign_cw_flag,
      ::testing::ElementsAreArray({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}));
  EXPECT_EQ(6, lmcs_data->lmcs_delta_abs_crs);
  EXPECT_EQ(0, lmcs_data->lmcs_delta_sign_crs_flag);
}

}  // namespace h266nal
