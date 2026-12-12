/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_sps_range_extension_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266SpsRangeExtensionParserTest : public ::testing::Test {
 public:
  H266SpsRangeExtensionParserTest() {}
  ~H266SpsRangeExtensionParserTest() override {}
};

TEST_F(H266SpsRangeExtensionParserTest, TestSpsRangeExtension) {
  // spec-built sps_range_extension() (no encoder at hand writes one)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x58
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sps_range_extension =
      H266SpsRangeExtensionParser::ParseSpsRangeExtension(buffer,
                                                          arraysize(buffer), 1);
  // fuzzer::conv: end

  EXPECT_TRUE(sps_range_extension != nullptr);

  EXPECT_EQ(0, sps_range_extension->sps_extended_precision_flag);
  EXPECT_EQ(
      1, sps_range_extension->sps_ts_residual_coding_rice_present_in_sh_flag);
  EXPECT_EQ(0, sps_range_extension->sps_rrc_rice_extension_flag);
  EXPECT_EQ(1,
            sps_range_extension->sps_persistent_rice_adaptation_enabled_flag);
  EXPECT_EQ(1, sps_range_extension->sps_reverse_last_sig_coeff_enabled_flag);
}

}  // namespace h266nal
