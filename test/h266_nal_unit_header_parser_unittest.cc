/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_nal_unit_header_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266NalUnitHeaderParserTest : public ::testing::Test {
 public:
  H266NalUnitHeaderParserTest() {}
  ~H266NalUnitHeaderParserTest() override {}
};

TEST_F(H266NalUnitHeaderParserTest, TestSampleNalUnitHeader) {
  // SPS NAL unit header from media/vvc.intra.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x79
      // clang-format on
  };
  // fuzzer::conv: begin
  auto nal_unit_header =
      H266NalUnitHeaderParser::ParseNalUnitHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(nal_unit_header != nullptr);

  EXPECT_EQ(0, nal_unit_header->forbidden_zero_bit);
  EXPECT_EQ(0, nal_unit_header->nuh_reserved_zero_bit);
  EXPECT_EQ(0, nal_unit_header->nuh_layer_id);
  EXPECT_EQ(15, nal_unit_header->nal_unit_type);
  EXPECT_EQ(1, nal_unit_header->nuh_temporal_id_plus1);
}

TEST_F(H266NalUnitHeaderParserTest, TestSampleNalUnitHeaderTemporalId) {
  // RADL NAL unit header (TemporalId 3) from media/vvc.tiles.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x14
      // clang-format on
  };
  // fuzzer::conv: begin
  auto nal_unit_header =
      H266NalUnitHeaderParser::ParseNalUnitHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(nal_unit_header != nullptr);

  EXPECT_EQ(0, nal_unit_header->forbidden_zero_bit);
  EXPECT_EQ(0, nal_unit_header->nuh_reserved_zero_bit);
  EXPECT_EQ(0, nal_unit_header->nuh_layer_id);
  EXPECT_EQ(2, nal_unit_header->nal_unit_type);
  EXPECT_EQ(4, nal_unit_header->nuh_temporal_id_plus1);

  NalUnitType nal_unit_type;
  EXPECT_TRUE(H266NalUnitHeaderParser::GetNalUnitType(buffer, sizeof(buffer),
                                                      nal_unit_type));
  EXPECT_EQ(RADL_NUT, nal_unit_type);
}

TEST_F(H266NalUnitHeaderParserTest, TestInvalidTemporalId) {
  // nuh_temporal_id_plus1 equal to 0 is not allowed
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x78
      // clang-format on
  };
  // fuzzer::conv: begin
  auto nal_unit_header =
      H266NalUnitHeaderParser::ParseNalUnitHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(nal_unit_header == nullptr);
}

}  // namespace h266nal
