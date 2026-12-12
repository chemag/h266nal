/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_rtp_single_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

class H266RtpSingleParserTest : public ::testing::Test {
 public:
  H266RtpSingleParserTest() {}
  ~H266RtpSingleParserTest() override {}
};

TEST_F(H266RtpSingleParserTest, TestSampleSps) {
  // single NAL unit packet: the SPS NAL unit of media/vvc.400.8bit.uvg266.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x79, 0x00, 0x23, 0x02, 0x56, 0x00, 0x00,
      0x03, 0x01, 0x00, 0x00, 0x03, 0x00, 0x00, 0x03,
      0x00, 0x58, 0x80, 0x91, 0x38, 0x80, 0x20, 0x46,
      0xf0, 0x00, 0xd0, 0x20, 0x80, 0x01
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  auto rtp_single = H266RtpSingleParser::ParseRtpSingle(
      buffer, arraysize(buffer), &bitstream_parser_state);
  // fuzzer::conv: end

  EXPECT_TRUE(rtp_single != nullptr);

  EXPECT_EQ(SPS_NUT, rtp_single->nal_unit_header->nal_unit_type);
  EXPECT_EQ(0, rtp_single->nal_unit_header->nuh_layer_id);
  EXPECT_EQ(1, rtp_single->nal_unit_header->nuh_temporal_id_plus1);
  auto& sps = rtp_single->nal_unit_payload->sps;
  ASSERT_TRUE(sps != nullptr);
  EXPECT_EQ(0, sps->sps_chroma_format_idc);
  EXPECT_EQ(176, sps->sps_pic_width_max_in_luma_samples);
  EXPECT_EQ(144, sps->sps_pic_height_max_in_luma_samples);
  // the SPS is now in the bitstream parser state
  EXPECT_TRUE(bitstream_parser_state.GetSps(0) != nullptr);
}

}  // namespace h266nal
