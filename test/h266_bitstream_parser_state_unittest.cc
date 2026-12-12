/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_bitstream_parser_state.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_aps_parser.h"
#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266BitstreamParserStateTest : public ::testing::Test {
 public:
  H266BitstreamParserStateTest() {}
  ~H266BitstreamParserStateTest() override {}
};

TEST_F(H266BitstreamParserStateTest, TestApsMaps) {
  // ALF APS NAL unit payload from media/vvc.intra.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x07, 0xe1, 0x1c, 0xeb, 0x39, 0xc3, 0x22, 0xc9,
      0x08, 0xa0, 0x8c, 0x22, 0x5c, 0x30, 0x14, 0x08,
      0x7f, 0xe9, 0x92, 0xb9, 0x4f, 0x22, 0x5a, 0x0e,
      0xc2, 0x44
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.SetAps(
      H266ApsParser::ParseAps(buffer, arraysize(buffer)));
  // fuzzer::conv: end

  auto aps = bitstream_parser_state.GetAps(ALF_APS, 7);
  ASSERT_TRUE(aps != nullptr);
  EXPECT_EQ(ALF_APS, aps->aps_params_type);
  // APSs of different types have separate id spaces
  EXPECT_EQ(7, aps->aps_adaptation_parameter_set_id);
  EXPECT_TRUE(bitstream_parser_state.GetAps(SCALING_APS, 7) == nullptr);
  EXPECT_TRUE(bitstream_parser_state.GetAps(ALF_APS, 0) == nullptr);
  EXPECT_TRUE(bitstream_parser_state.GetSps(0) == nullptr);
  EXPECT_TRUE(bitstream_parser_state.GetPps(0) == nullptr);
  EXPECT_TRUE(bitstream_parser_state.GetVps(0) == nullptr);
}

}  // namespace h266nal
