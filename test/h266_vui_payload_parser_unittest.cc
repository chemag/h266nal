/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_vui_payload_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266VuiPayloadParserTest : public ::testing::Test {
 public:
  H266VuiPayloadParserTest() {}
  ~H266VuiPayloadParserTest() override {}
};

TEST_F(H266VuiPayloadParserTest, TestSampleVuiPayload) {
  // vui_payload(6) from the SPS of media/vvc.hdr10.vvenc.266 (BT.2020 PQ)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xbc, 0x05, 0x09, 0x10, 0x09, 0x5c
      // clang-format on
  };
  // fuzzer::conv: begin
  auto vui_payload =
      H266VuiPayloadParser::ParseVuiPayload(buffer, arraysize(buffer), 6);
  // fuzzer::conv: end

  EXPECT_TRUE(vui_payload != nullptr);

  // vui_parameters
  EXPECT_EQ(1, vui_payload->vui_parameters->vui_progressive_source_flag);
  EXPECT_EQ(0, vui_payload->vui_parameters->vui_interlaced_source_flag);
  EXPECT_EQ(1, vui_payload->vui_parameters->vui_non_packed_constraint_flag);
  EXPECT_EQ(1, vui_payload->vui_parameters->vui_non_projected_constraint_flag);
  EXPECT_EQ(1, vui_payload->vui_parameters->vui_aspect_ratio_info_present_flag);
  EXPECT_EQ(1, vui_payload->vui_parameters->vui_aspect_ratio_constant_flag);
  EXPECT_EQ(1, vui_payload->vui_parameters->vui_aspect_ratio_idc);
  EXPECT_EQ(0, vui_payload->vui_parameters->vui_overscan_info_present_flag);
  EXPECT_EQ(1,
            vui_payload->vui_parameters->vui_colour_description_present_flag);
  EXPECT_EQ(9, vui_payload->vui_parameters->vui_colour_primaries);
  EXPECT_EQ(16, vui_payload->vui_parameters->vui_transfer_characteristics);
  EXPECT_EQ(9, vui_payload->vui_parameters->vui_matrix_coeffs);
  EXPECT_EQ(0, vui_payload->vui_parameters->vui_full_range_flag);
  EXPECT_EQ(1, vui_payload->vui_parameters->vui_chroma_loc_info_present_flag);
  EXPECT_EQ(2, vui_payload->vui_parameters->vui_chroma_sample_loc_type_frame);
}

TEST_F(H266VuiPayloadParserTest, TestVuiPayloadExtension) {
  // spec-built vui_payload(2): a minimal vui_parameters() (8 bits),
  // 3 bits of vui_reserved_payload_extension_data, then
  // vui_payload_bit_equal_to_one and 4 zero bits
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0xb0
      // clang-format on
  };
  // fuzzer::conv: begin
  auto vui_payload =
      H266VuiPayloadParser::ParseVuiPayload(buffer, arraysize(buffer), 2);
  // fuzzer::conv: end

  EXPECT_TRUE(vui_payload != nullptr);

  EXPECT_EQ(0, vui_payload->vui_parameters->vui_progressive_source_flag);
  EXPECT_EQ(3, vui_payload->vui_reserved_payload_extension_data_length);
}

}  // namespace h266nal
