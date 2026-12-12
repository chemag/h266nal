/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_aud_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266AudParserTest : public ::testing::Test {
 public:
  H266AudParserTest() {}
  ~H266AudParserTest() override {}
};

TEST_F(H266AudParserTest, TestSampleAud) {
  // AUD NAL unit payload from media/vvc.aud.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x88
      // clang-format on
  };
  // fuzzer::conv: begin
  auto aud = H266AudParser::ParseAud(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(aud != nullptr);

  EXPECT_EQ(1, aud->aud_irap_or_gdr_flag);
  EXPECT_EQ(0, aud->aud_pic_type);
}

}  // namespace h266nal
