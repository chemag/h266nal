/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_rtp_ap_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

class H266RtpApParserTest : public ::testing::Test {
 public:
  H266RtpApParserTest() {}
  ~H266RtpApParserTest() override {}
};

TEST_F(H266RtpApParserTest, TestSampleAp) {
  // aggregation packet with the SPS and the PPS NAL units of
  // media/vvc.400.8bit.uvg266.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0xe1, 0x00, 0x1e, 0x00, 0x79, 0x00, 0x23,
      0x02, 0x56, 0x00, 0x00, 0x03, 0x01, 0x00, 0x00,
      0x03, 0x00, 0x00, 0x03, 0x00, 0x58, 0x80, 0x91,
      0x38, 0x80, 0x20, 0x46, 0xf0, 0x00, 0xd0, 0x20,
      0x80, 0x01, 0x00, 0x0c, 0x00, 0x81, 0x00, 0x00,
      0x2c, 0x40, 0x48, 0x89, 0x80, 0x58, 0x98, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  auto rtp_ap = H266RtpApParser::ParseRtpAp(buffer, arraysize(buffer),
                                            &bitstream_parser_state);
  // fuzzer::conv: end

  EXPECT_TRUE(rtp_ap != nullptr);

  EXPECT_EQ(AP, rtp_ap->header->nal_unit_type);
  EXPECT_THAT(rtp_ap->nal_unit_sizes, ::testing::ElementsAreArray({30, 12}));
  EXPECT_EQ(2, rtp_ap->nal_unit_headers.size());
  EXPECT_EQ(SPS_NUT, rtp_ap->nal_unit_headers[0]->nal_unit_type);
  EXPECT_EQ(PPS_NUT, rtp_ap->nal_unit_headers[1]->nal_unit_type);
  EXPECT_EQ(2, rtp_ap->nal_unit_payloads.size());
  ASSERT_TRUE(rtp_ap->nal_unit_payloads[0]->sps != nullptr);
  EXPECT_EQ(
      176,
      rtp_ap->nal_unit_payloads[0]->sps->sps_pic_width_max_in_luma_samples);
  ASSERT_TRUE(rtp_ap->nal_unit_payloads[1]->pps != nullptr);
  EXPECT_EQ(0, rtp_ap->nal_unit_payloads[1]->pps->pps_pic_parameter_set_id);
}

}  // namespace h266nal
