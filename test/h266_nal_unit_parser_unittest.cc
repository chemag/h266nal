/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_nal_unit_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

class H266NalUnitParserTest : public ::testing::Test {
 public:
  H266NalUnitParserTest() {}
  ~H266NalUnitParserTest() override {}
};

TEST_F(H266NalUnitParserTest, TestSampleSps) {
  // SPS NAL unit from media/vvc.400.8bit.uvg266.266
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
  auto nal_unit = H266NalUnitParser::ParseNalUnit(buffer, arraysize(buffer),
                                                  &bitstream_parser_state);
  // fuzzer::conv: end

  EXPECT_TRUE(nal_unit != nullptr);

  EXPECT_EQ(SPS_NUT, nal_unit->nal_unit_header->nal_unit_type);
  // the parsed length counts the RBSP bytes (without the emulation
  // prevention bytes)
  EXPECT_EQ(27, nal_unit->parsed_length);
  EXPECT_TRUE(nal_unit->nal_unit_payload->IsPayloadParsed(SPS_NUT));
  ASSERT_TRUE(nal_unit->nal_unit_payload->sps != nullptr);
  EXPECT_EQ(0, nal_unit->nal_unit_payload->sps->sps_chroma_format_idc);
}

TEST_F(H266NalUnitParserTest, TestSampleSlice) {
  // the first P slice NAL unit of media/vvc.400.8bit.uvg266.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x01, 0x9d, 0x12, 0x42, 0x39, 0xc3, 0xcb,
      0x80, 0xea, 0x65, 0x68, 0x1d, 0x43, 0xc5, 0x41,
      0x80, 0xab, 0x31, 0xe1, 0x99, 0xee, 0x39, 0x10,
      0xc1, 0xa3, 0x30, 0x35, 0x40, 0x97, 0x78, 0xda,
      0xfb, 0x96, 0x9d, 0x21, 0xed, 0x3e, 0x22, 0x13,
      0x83, 0xfe, 0x26, 0xa6, 0x18, 0xc7, 0x51, 0xef,
      0x68, 0xff, 0x6c, 0x98, 0x4f, 0x97, 0xc0, 0xbb,
      0x1f, 0x5e, 0x11, 0x35, 0x8d, 0x6b, 0x1e, 0x38,
      0x52, 0xed, 0x9f, 0x1e, 0xcb, 0xf3, 0x4c, 0x1a,
      0x8f, 0x23, 0x67, 0x0f, 0x2f, 0x42, 0xe0, 0x97,
      0xd0, 0x36, 0x1d, 0xc4, 0x5f, 0x3e, 0xa7, 0xd6,
      0x1a, 0x8b, 0x4f, 0x5c, 0x48, 0xc5, 0x80, 0x76,
      0xc0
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
  auto nal_unit = H266NalUnitParser::ParseNalUnit(buffer, arraysize(buffer),
                                                  &bitstream_parser_state);
  // fuzzer::conv: end

  EXPECT_TRUE(nal_unit != nullptr);

  EXPECT_EQ(TRAIL_NUT, nal_unit->nal_unit_header->nal_unit_type);
  EXPECT_TRUE(nal_unit->nal_unit_payload->IsPayloadParsed(TRAIL_NUT));
  auto& slice_header = nal_unit->nal_unit_payload->slice_layer->slice_header;
  EXPECT_EQ(1, slice_header->sh_picture_header_in_slice_header_flag);
  EXPECT_EQ(SliceType_P, slice_header->sh_slice_type);
  // the picture header of the slice is now the current one
  EXPECT_EQ(slice_header->picture_header,
            bitstream_parser_state.picture_header);
}

TEST_F(H266NalUnitParserTest, TestSliceWithoutParameterSets) {
  // a slice NAL unit with no SPS or PPS: the NAL unit is kept, its
  // payload is not parsed
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x01, 0x9d, 0x12, 0x42, 0x39, 0xc3, 0xcb,
      0x80, 0xea, 0x65, 0x68
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  auto nal_unit = H266NalUnitParser::ParseNalUnit(buffer, arraysize(buffer),
                                                  &bitstream_parser_state);
  // fuzzer::conv: end

  EXPECT_TRUE(nal_unit != nullptr);

  EXPECT_EQ(TRAIL_NUT, nal_unit->nal_unit_header->nal_unit_type);
  EXPECT_FALSE(nal_unit->nal_unit_payload->IsPayloadParsed(TRAIL_NUT));
}

}  // namespace h266nal
