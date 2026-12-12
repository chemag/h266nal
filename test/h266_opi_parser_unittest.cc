/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_opi_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266OpiParserTest : public ::testing::Test {
 public:
  H266OpiParserTest() {}
  ~H266OpiParserTest() override {}
};

TEST_F(H266OpiParserTest, TestOpi) {
  // spec-built operating_point_information_rbsp() (no encoder at hand
  // writes an OPI NAL unit)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xdb, 0x40
      // clang-format on
  };
  // fuzzer::conv: begin
  auto opi = H266OpiParser::ParseOpi(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(opi != nullptr);

  EXPECT_EQ(1, opi->opi_ols_info_present_flag);
  EXPECT_EQ(1, opi->opi_htid_info_present_flag);
  EXPECT_EQ(2, opi->opi_ols_idx);
  EXPECT_EQ(3, opi->opi_htid_plus1);
  EXPECT_EQ(0, opi->opi_extension_flag);
  EXPECT_EQ(0, opi->opi_extension_data_flag.size());
}

}  // namespace h266nal
