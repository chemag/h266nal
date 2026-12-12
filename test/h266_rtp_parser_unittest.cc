/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_rtp_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

class H266RtpParserTest : public ::testing::Test {
 public:
  H266RtpParserTest() {}
  ~H266RtpParserTest() override {}
};

TEST_F(H266RtpParserTest, TestSampleSingle) {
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
  auto rtp = H266RtpParser::ParseRtp(buffer, arraysize(buffer),
                                     &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(rtp != nullptr);

  EXPECT_EQ(SPS_NUT, rtp->nal_unit_header->nal_unit_type);
  EXPECT_TRUE(rtp->rtp_single != nullptr);
  EXPECT_TRUE(rtp->rtp_ap == nullptr);
  EXPECT_TRUE(rtp->rtp_fu == nullptr);
}

TEST_F(H266RtpParserTest, TestSampleAp) {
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
  auto rtp = H266RtpParser::ParseRtp(buffer, arraysize(buffer),
                                     &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(rtp != nullptr);

  EXPECT_EQ(AP, rtp->nal_unit_header->nal_unit_type);
  ASSERT_TRUE(rtp->rtp_ap != nullptr);
  EXPECT_EQ(2, rtp->rtp_ap->nal_unit_payloads.size());
}

TEST_F(H266RtpParserTest, TestSampleApEscaped) {
  // aggregation packet with the SPS and the PPS NAL units of
  // media/vvc.ra.uvg266.266. The SPS has 3 emulation prevention bytes, and
  // the 16-bit NALU sizes count them, so the packet must not be unescaped
  // as a whole before the aggregation units are split: that would read the
  // second NALU size 3 bytes too late.
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      // payload header (type 28: AP)
      0x00, 0xe1,
      // NALU size: 37
      0x00, 0x25,
      // SPS
      0x00, 0x79, 0x00, 0x2b, 0x02, 0x56, 0x00, 0x00,
      0x03, 0x01, 0x00, 0x00, 0x03, 0x00, 0x00, 0x03,
      0x00, 0x58, 0x80, 0x91, 0x38, 0x80, 0x20, 0x46,
      0xd8, 0x21, 0x36, 0x28, 0x85, 0x43, 0x04, 0x00,
      0x68, 0x10, 0x40, 0x00, 0x10,
      // NALU size: 12
      0x00, 0x0c,
      // PPS
      0x00, 0x81, 0x00, 0x00, 0x2c, 0x40, 0x48, 0x89,
      0x80, 0x58, 0x98, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  auto rtp = H266RtpParser::ParseRtp(buffer, arraysize(buffer),
                                     &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(rtp != nullptr);

  EXPECT_EQ(AP, rtp->nal_unit_header->nal_unit_type);
  ASSERT_TRUE(rtp->rtp_ap != nullptr);
  EXPECT_THAT(rtp->rtp_ap->nal_unit_sizes,
              ::testing::ElementsAreArray({37, 12}));
  ASSERT_EQ(2, rtp->rtp_ap->nal_unit_headers.size());
  EXPECT_EQ(SPS_NUT, rtp->rtp_ap->nal_unit_headers[0]->nal_unit_type);
  EXPECT_EQ(PPS_NUT, rtp->rtp_ap->nal_unit_headers[1]->nal_unit_type);
  ASSERT_EQ(2, rtp->rtp_ap->nal_unit_payloads.size());
  ASSERT_TRUE(rtp->rtp_ap->nal_unit_payloads[0]->sps != nullptr);
  EXPECT_EQ(176, rtp->rtp_ap->nal_unit_payloads[0]
                     ->sps->sps_pic_width_max_in_luma_samples);
  EXPECT_EQ(1,
            rtp->rtp_ap->nal_unit_payloads[0]->sps->sps_max_sublayers_minus1);
  ASSERT_TRUE(rtp->rtp_ap->nal_unit_payloads[1]->pps != nullptr);
  EXPECT_EQ(
      144,
      rtp->rtp_ap->nal_unit_payloads[1]->pps->pps_pic_height_in_luma_samples);
}

TEST_F(H266RtpParserTest, TestSampleFu) {
  // first fragmentation unit of the first P slice NAL unit of
  // media/vvc.400.8bit.uvg266.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0xe9, 0x80, 0x9d, 0x12, 0x42, 0x39, 0xc3,
      0xcb, 0x80, 0xea, 0x65, 0x68, 0x1d, 0x43, 0xc5,
      0x41, 0x80, 0xab, 0x31, 0xe1, 0x99, 0xee, 0x39,
      0x10, 0xc1, 0xa3, 0x30, 0x35, 0x40, 0x97, 0x78,
      0xda, 0xfb, 0x96, 0x9d, 0x21, 0xed, 0x3e, 0x22,
      0x13, 0x83, 0xfe
      // clang-format on
  };
  // fuzzer::conv: begin
  const uint8_t sps_buffer[] = {
      // clang-format off
      0x00, 0x23, 0x02, 0x56, 0x00, 0x00, 0x03, 0x01,
      0x00, 0x00, 0x03, 0x00, 0x00, 0x03, 0x00, 0x58,
      0x80, 0x91, 0x38, 0x80, 0x20, 0x46, 0xf0, 0x00,
      0xd0, 0x20, 0x80, 0x01
      // clang-format on
  };
  const uint8_t pps_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x2c, 0x40, 0x48, 0x89, 0x80, 0x58,
      0x98, 0x80
      // clang-format on
  };
  H266BitstreamParserState bitstream_parser_state;
  auto sps = H266SpsParser::ParseSps(sps_buffer, sizeof(sps_buffer));
  auto pps = H266PpsParser::ParsePps(pps_buffer, sizeof(pps_buffer));
  if (sps != nullptr) {
    bitstream_parser_state.sps[sps->sps_seq_parameter_set_id] = sps;
  }
  if (pps != nullptr) {
    bitstream_parser_state.pps[pps->pps_pic_parameter_set_id] = pps;
  }
  auto rtp = H266RtpParser::ParseRtp(buffer, arraysize(buffer),
                                     &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(rtp != nullptr);

  EXPECT_EQ(FU, rtp->nal_unit_header->nal_unit_type);
  ASSERT_TRUE(rtp->rtp_fu != nullptr);
  EXPECT_EQ(0, rtp->rtp_fu->fu_type);
}

}  // namespace h266nal
