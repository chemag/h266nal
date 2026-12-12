/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_configuration_box_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266ConfigurationBoxParserTest : public ::testing::Test {
 public:
  H266ConfigurationBoxParserTest() {}
  ~H266ConfigurationBoxParserTest() override {}
};

TEST_F(H266ConfigurationBoxParserTest, TestSampleConfigurationBox) {
  // vvcC payload of media/vvc.ra.uvg266.266 muxed into MP4 by ffmpeg
  // (media/vvc.ra.uvg266.vvcc)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      // offset: 0
      // FullBox: version = 0, flags = 0
      0x00, 0x00, 0x00, 0x00,
      // offset: 4
      // bit(5) reserved = '11111'b;
      // unsigned int(2) LengthSizeMinusOne; // 3
      // unsigned int(1) ptl_present_flag; // 1
      0xff,
      // unsigned int(9) ols_idx; // 0
      // unsigned int(3) num_sublayers; // 2
      // unsigned int(2) constant_frame_rate; // 1
      // unsigned int(2) chroma_format_idc; // 1
      0x00, 0x25,
      // unsigned int(3) bit_depth_minus8; // 0
      // bit(5) reserved = '11111'b;
      0x1f,
      // offset: 8
      // VvcPTLRecord(2)
      // bit(2) reserved = 0;
      // unsigned int(6) num_bytes_constraint_info; // 1
      0x01,
      // unsigned int(7) general_profile_idc; // 1 (Main 10)
      // unsigned int(1) general_tier_flag; // 0
      0x02,
      // unsigned int(8) general_level_idc; // 86 (5.2)
      0x56,
      // unsigned int(1) ptl_frame_only_constraint_flag; // 0
      // unsigned int(1) ptl_multilayer_enabled_flag; // 0
      // unsigned int(6) general_constraint_info; // 0 (gci_present_flag = 0)
      0x00,
      // unsigned int(1) ptl_sublayer_level_present_flag[0]; // 0
      // bit(7) ptl_reserved_zero_bit = 0;
      0x00,
      // unsigned int(8) ptl_num_sub_profiles; // 1
      0x01,
      // unsigned int(32) general_sub_profile_idc[0]; // 0
      0x00, 0x00, 0x00, 0x00,
      // offset: 18
      // unsigned int(16) max_picture_width; // 176
      0x00, 0xb0,
      // unsigned int(16) max_picture_height; // 144
      0x00, 0x90,
      // unsigned int(16) avg_frame_rate; // 0
      0x00, 0x00,
      // offset: 24
      // unsigned int(8) num_of_arrays; // 2
      0x02,
      // unsigned int(1) array_completeness; // 1
      // bit(2) reserved = 0;
      // unsigned int(5) NAL_unit_type; // 15 (SPS)
      0x8f,
      // unsigned int(16) num_nalus; // 1
      0x00, 0x01,
      // unsigned int(16) nal_unit_length; // 37
      0x00, 0x25,
      // offset: 30
      // SPS
      0x00, 0x79, 0x00, 0x2b, 0x02, 0x56, 0x00, 0x00,
      0x03, 0x01, 0x00, 0x00, 0x03, 0x00, 0x00, 0x03,
      0x00, 0x58, 0x80, 0x91, 0x38, 0x80, 0x20, 0x46,
      0xd8, 0x21, 0x36, 0x28, 0x85, 0x43, 0x04, 0x00,
      0x68, 0x10, 0x40, 0x00, 0x10,
      // offset: 67
      // unsigned int(1) array_completeness; // 1
      // bit(2) reserved = 0;
      // unsigned int(5) NAL_unit_type; // 16 (PPS)
      0x90,
      // unsigned int(16) num_nalus; // 1
      0x00, 0x01,
      // unsigned int(16) nal_unit_length; // 12
      0x00, 0x0c,
      // offset: 72
      // PPS
      0x00, 0x81, 0x00, 0x00, 0x2c, 0x40, 0x48, 0x89,
      0x80, 0x58, 0x98, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto configuration_box = H266ConfigurationBoxParser::ParseConfigurationBox(
      buffer, arraysize(buffer), &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  ASSERT_TRUE(configuration_box != nullptr);

  EXPECT_EQ(0, configuration_box->version);
  EXPECT_EQ(0, configuration_box->flags);
  EXPECT_EQ(0b11111, configuration_box->reserved1);
  EXPECT_EQ(3, configuration_box->LengthSizeMinusOne);
  EXPECT_EQ(1, configuration_box->ptl_present_flag);
  EXPECT_EQ(0, configuration_box->ols_idx);
  EXPECT_EQ(2, configuration_box->num_sublayers);
  EXPECT_EQ(1, configuration_box->constant_frame_rate);
  EXPECT_EQ(1, configuration_box->chroma_format_idc);
  EXPECT_EQ(0, configuration_box->bit_depth_minus8);
  EXPECT_EQ(0b11111, configuration_box->reserved2);

  EXPECT_EQ(0, configuration_box->reserved3);
  EXPECT_EQ(1, configuration_box->num_bytes_constraint_info);
  EXPECT_EQ(1, configuration_box->general_profile_idc);
  EXPECT_EQ(0, configuration_box->general_tier_flag);
  EXPECT_EQ(86, configuration_box->general_level_idc);
  EXPECT_EQ(0, configuration_box->ptl_frame_only_constraint_flag);
  EXPECT_EQ(0, configuration_box->ptl_multilayer_enabled_flag);
  EXPECT_THAT(configuration_box->general_constraint_info,
              ::testing::ElementsAreArray({0}));
  ASSERT_TRUE(configuration_box->general_constraints_info != nullptr);
  EXPECT_EQ(0, configuration_box->general_constraints_info->gci_present_flag);
  EXPECT_THAT(configuration_box->ptl_sublayer_level_present_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(0, configuration_box->ptl_reserved_zero_bits);
  EXPECT_EQ(1, configuration_box->ptl_num_sub_profiles);
  EXPECT_THAT(configuration_box->general_sub_profile_idc,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(176, configuration_box->max_picture_width);
  EXPECT_EQ(144, configuration_box->max_picture_height);
  EXPECT_EQ(0, configuration_box->avg_frame_rate);

  EXPECT_EQ(2, configuration_box->num_of_arrays);
  EXPECT_THAT(configuration_box->array_completeness,
              ::testing::ElementsAreArray({1, 1}));
  EXPECT_THAT(configuration_box->reserved4,
              ::testing::ElementsAreArray({0, 0}));
  EXPECT_THAT(configuration_box->NAL_unit_type,
              ::testing::ElementsAreArray({SPS_NUT, PPS_NUT}));
  EXPECT_THAT(configuration_box->num_nalus,
              ::testing::ElementsAreArray({1, 1}));
  ASSERT_EQ(2, configuration_box->nal_unit_length.size());
  EXPECT_THAT(configuration_box->nal_unit_length[0],
              ::testing::ElementsAreArray({37}));
  EXPECT_THAT(configuration_box->nal_unit_length[1],
              ::testing::ElementsAreArray({12}));

  // SPS
  ASSERT_EQ(2, configuration_box->nal_unit.size());
  ASSERT_EQ(1, configuration_box->nal_unit[0].size());
  auto& nal_unit0 = configuration_box->nal_unit[0].front();
  ASSERT_TRUE(nal_unit0 != nullptr);
  EXPECT_EQ(SPS_NUT, nal_unit0->nal_unit_header->nal_unit_type);
  auto& sps = nal_unit0->nal_unit_payload->sps;
  ASSERT_TRUE(sps != nullptr);
  EXPECT_EQ(0, sps->sps_seq_parameter_set_id);
  EXPECT_EQ(1, sps->sps_max_sublayers_minus1);
  EXPECT_EQ(1, sps->sps_chroma_format_idc);
  EXPECT_EQ(176, sps->sps_pic_width_max_in_luma_samples);
  EXPECT_EQ(144, sps->sps_pic_height_max_in_luma_samples);
  EXPECT_EQ(0, sps->sps_bitdepth_minus8);
  // the record repeats the PTL of the SPS
  ASSERT_TRUE(sps->profile_tier_level != nullptr);
  EXPECT_EQ(configuration_box->general_profile_idc,
            sps->profile_tier_level->general_profile_idc);
  EXPECT_EQ(configuration_box->general_level_idc,
            sps->profile_tier_level->general_level_idc);

  // PPS
  ASSERT_EQ(1, configuration_box->nal_unit[1].size());
  auto& nal_unit1 = configuration_box->nal_unit[1].front();
  ASSERT_TRUE(nal_unit1 != nullptr);
  EXPECT_EQ(PPS_NUT, nal_unit1->nal_unit_header->nal_unit_type);
  auto& pps = nal_unit1->nal_unit_payload->pps;
  ASSERT_TRUE(pps != nullptr);
  EXPECT_EQ(0, pps->pps_pic_parameter_set_id);
  EXPECT_EQ(0, pps->pps_seq_parameter_set_id);
  EXPECT_EQ(176, pps->pps_pic_width_in_luma_samples);
  EXPECT_EQ(144, pps->pps_pic_height_in_luma_samples);

  // the parameter sets are now in the bitstream parser state
  EXPECT_TRUE(bitstream_parser_state.GetSps(0) != nullptr);
  EXPECT_EQ(1, bitstream_parser_state.pps.count(0));
}

TEST_F(H266ConfigurationBoxParserTest, TestSampleConfigurationBoxVvenc) {
  // vvcC payload of media/vvc.420.8bit.vvenc.266 muxed into MP4 by ffmpeg
  // (media/vvc.420.8bit.vvenc.vvcc): 6 sublayers, frame-only constraint
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x65, 0x1f,
      0x01, 0x02, 0x20, 0x80, 0x00, 0x00, 0x00, 0xb0,
      0x00, 0x90, 0x00, 0x00, 0x02, 0x8f, 0x00, 0x01,
      0x00, 0xee, 0x00, 0x79, 0x00, 0xab, 0x02, 0x20,
      0x80, 0x00, 0x00, 0x80, 0x58, 0x80, 0x91, 0x2a,
      0x00, 0x73, 0x7f, 0xfa, 0xc2, 0x13, 0x65, 0x63,
      0x04, 0x08, 0x27, 0x00, 0x13, 0x10, 0x10, 0x41,
      0x04, 0x20, 0x61, 0x08, 0x42, 0xc4, 0x42, 0x16,
      0x48, 0x42, 0xd4, 0x21, 0x7a, 0x3d, 0x5a, 0x92,
      0xf2, 0x49, 0xa9, 0x2c, 0x91, 0x16, 0xa2, 0x2f,
      0x11, 0x26, 0xa2, 0x24, 0x52, 0x44, 0x49, 0x92,
      0x22, 0x4d, 0x46, 0x58, 0x88, 0x42, 0xc9, 0x08,
      0x5a, 0x84, 0x2f, 0x08, 0x49, 0xa8, 0x42, 0x45,
      0x24, 0x21, 0x26, 0x48, 0x42, 0x5d, 0x49, 0x08,
      0x48, 0x48, 0x88, 0x42, 0x45, 0x11, 0x08, 0x49,
      0x88, 0x84, 0x25, 0xd4, 0x44, 0x21, 0x22, 0x8c,
      0x84, 0x24, 0xc6, 0x42, 0x12, 0xea, 0x32, 0x10,
      0xa0, 0x41, 0x61, 0x08, 0x20, 0x31, 0x10, 0x81,
      0x92, 0x20, 0xd4, 0x80, 0x4c, 0xc1, 0x04, 0x10,
      0x58, 0x40, 0x08, 0x2c, 0x40, 0x20, 0x21, 0x02,
      0x01, 0x01, 0x50, 0x81, 0x00, 0x80, 0xd2, 0x10,
      0x20, 0x10, 0x16, 0x20, 0x40, 0x20, 0x22, 0x08,
      0x04, 0x05, 0x90, 0x40, 0x20, 0x24, 0x20, 0x10,
      0x32, 0x02, 0x02, 0x21, 0x01, 0x01, 0x64, 0x20,
      0x20, 0x24, 0x40, 0x40, 0xd0, 0x20, 0x24, 0x81,
      0x03, 0x82, 0x06, 0x20, 0x10, 0xb2, 0x04, 0x08,
      0x84, 0x08, 0x16, 0x42, 0x04, 0x09, 0x10, 0x20,
      0xd0, 0x40, 0x92, 0x08, 0x38, 0x41, 0x90, 0x22,
      0xd0, 0x82, 0x48, 0x43, 0x88, 0x68, 0x4b, 0x91,
      0xca, 0x81, 0x05, 0x84, 0x00, 0x82, 0xc4, 0x02,
      0x02, 0x10, 0x20, 0x10, 0x15, 0x08, 0x10, 0x08,
      0x10, 0xcc, 0x11, 0x9c, 0x50, 0x00, 0x00, 0x03,
      0x00, 0x10, 0x00, 0x00, 0x03, 0x01, 0xe1, 0x88,
      0x90, 0x00, 0x01, 0x00, 0x0b, 0x00, 0x81, 0x00,
      0x00, 0x2c, 0x40, 0x48, 0x88, 0x90, 0x0c, 0x82
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto configuration_box = H266ConfigurationBoxParser::ParseConfigurationBox(
      buffer, arraysize(buffer), &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  ASSERT_TRUE(configuration_box != nullptr);

  EXPECT_EQ(3, configuration_box->LengthSizeMinusOne);
  EXPECT_EQ(1, configuration_box->ptl_present_flag);
  EXPECT_EQ(6, configuration_box->num_sublayers);
  EXPECT_EQ(1, configuration_box->chroma_format_idc);
  EXPECT_EQ(0, configuration_box->bit_depth_minus8);
  EXPECT_EQ(1, configuration_box->general_profile_idc);
  EXPECT_EQ(32, configuration_box->general_level_idc);
  EXPECT_EQ(1, configuration_box->ptl_frame_only_constraint_flag);
  EXPECT_THAT(configuration_box->ptl_sublayer_level_present_flag,
              ::testing::ElementsAreArray({0, 0, 0, 0, 0}));
  EXPECT_EQ(0, configuration_box->ptl_num_sub_profiles);
  EXPECT_EQ(176, configuration_box->max_picture_width);
  EXPECT_EQ(144, configuration_box->max_picture_height);
  EXPECT_THAT(configuration_box->NAL_unit_type,
              ::testing::ElementsAreArray({SPS_NUT, PPS_NUT}));
  EXPECT_THAT(configuration_box->nal_unit_length[0],
              ::testing::ElementsAreArray({238}));
  EXPECT_THAT(configuration_box->nal_unit_length[1],
              ::testing::ElementsAreArray({11}));
  ASSERT_TRUE(configuration_box->nal_unit[0][0] != nullptr);
  auto& sps = configuration_box->nal_unit[0][0]->nal_unit_payload->sps;
  ASSERT_TRUE(sps != nullptr);
  EXPECT_EQ(5, sps->sps_max_sublayers_minus1);
  ASSERT_TRUE(configuration_box->nal_unit[1][0] != nullptr);
  EXPECT_TRUE(configuration_box->nal_unit[1][0]->nal_unit_payload->pps !=
              nullptr);
}

TEST_F(H266ConfigurationBoxParserTest, TestConfigurationBoxNoPtlDci) {
  // no VvcPTLRecord, and an array of DCI NAL units, which has no num_nalus
  // (the DCI NAL unit is the one in media/vvc.idr.dci.vvenc.266)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      // FullBox: version = 0, flags = 0
      0x00, 0x00, 0x00, 0x00,
      // bit(5) reserved = '11111'b;
      // unsigned int(2) LengthSizeMinusOne; // 3
      // unsigned int(1) ptl_present_flag; // 0
      0xfe,
      // unsigned int(8) num_of_arrays; // 1
      0x01,
      // unsigned int(1) array_completeness; // 1
      // bit(2) reserved = 0;
      // unsigned int(5) NAL_unit_type; // 13 (DCI)
      0x8d,
      // unsigned int(16) nal_unit_length; // 8
      0x00, 0x08,
      // DCI
      0x00, 0x69, 0x00, 0x02, 0x20, 0x80, 0x00, 0x40
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto configuration_box = H266ConfigurationBoxParser::ParseConfigurationBox(
      buffer, arraysize(buffer), &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  ASSERT_TRUE(configuration_box != nullptr);

  EXPECT_EQ(3, configuration_box->LengthSizeMinusOne);
  EXPECT_EQ(0, configuration_box->ptl_present_flag);
  EXPECT_EQ(0, configuration_box->num_sublayers);
  EXPECT_EQ(0, configuration_box->max_picture_width);
  EXPECT_EQ(1, configuration_box->num_of_arrays);
  EXPECT_THAT(configuration_box->NAL_unit_type,
              ::testing::ElementsAreArray({DCI_NUT}));
  // inferred
  EXPECT_THAT(configuration_box->num_nalus, ::testing::ElementsAreArray({1}));
  EXPECT_THAT(configuration_box->nal_unit_length[0],
              ::testing::ElementsAreArray({8}));
  ASSERT_TRUE(configuration_box->nal_unit[0][0] != nullptr);
  auto& dci = configuration_box->nal_unit[0][0]->nal_unit_payload->dci;
  ASSERT_TRUE(dci != nullptr);
  EXPECT_EQ(0, dci->dci_num_ptls_minus1);
}

TEST_F(H266ConfigurationBoxParserTest, TestConfigurationBoxSublayers) {
  // a VvcPTLRecord with 3 sublayers, a sublayer level, and 2 sub-profiles
  // (spec-built: no available muxer writes these)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      // FullBox: version = 0, flags = 0
      0x00, 0x00, 0x00, 0x00,
      // bit(5) reserved = '11111'b;
      // unsigned int(2) LengthSizeMinusOne; // 1
      // unsigned int(1) ptl_present_flag; // 1
      0xfb,
      // unsigned int(9) ols_idx; // 1
      // unsigned int(3) num_sublayers; // 3
      // unsigned int(2) constant_frame_rate; // 0
      // unsigned int(2) chroma_format_idc; // 3
      0x00, 0xb3,
      // unsigned int(3) bit_depth_minus8; // 2
      // bit(5) reserved = '11111'b;
      0x5f,
      // VvcPTLRecord(3)
      // bit(2) reserved = 0;
      // unsigned int(6) num_bytes_constraint_info; // 1
      0x01,
      // unsigned int(7) general_profile_idc; // 17
      // unsigned int(1) general_tier_flag; // 1
      0x23,
      // unsigned int(8) general_level_idc; // 67 (4.1)
      0x43,
      // unsigned int(1) ptl_frame_only_constraint_flag; // 1
      // unsigned int(1) ptl_multilayer_enabled_flag; // 1
      // unsigned int(6) general_constraint_info; // 0 (gci_present_flag = 0)
      0xc0,
      // unsigned int(1) ptl_sublayer_level_present_flag[1]; // 1
      // unsigned int(1) ptl_sublayer_level_present_flag[0]; // 0
      // bit(6) ptl_reserved_zero_bit = 0;
      0x80,
      // unsigned int(8) sublayer_level_idc[1]; // 51 (3.0)
      0x33,
      // unsigned int(8) ptl_num_sub_profiles; // 2
      0x02,
      // unsigned int(32) general_sub_profile_idc[0..1];
      0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0,
      // unsigned int(16) max_picture_width; // 1920
      0x07, 0x80,
      // unsigned int(16) max_picture_height; // 1080
      0x04, 0x38,
      // unsigned int(16) avg_frame_rate; // 7680 (30 fps)
      0x1e, 0x00,
      // unsigned int(8) num_of_arrays; // 0
      0x00
      // clang-format on
  };
  // fuzzer::conv: begin
  H266BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto configuration_box = H266ConfigurationBoxParser::ParseConfigurationBox(
      buffer, arraysize(buffer), &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  ASSERT_TRUE(configuration_box != nullptr);

  EXPECT_EQ(1, configuration_box->LengthSizeMinusOne);
  EXPECT_EQ(1, configuration_box->ptl_present_flag);
  EXPECT_EQ(1, configuration_box->ols_idx);
  EXPECT_EQ(3, configuration_box->num_sublayers);
  EXPECT_EQ(0, configuration_box->constant_frame_rate);
  EXPECT_EQ(3, configuration_box->chroma_format_idc);
  EXPECT_EQ(2, configuration_box->bit_depth_minus8);
  EXPECT_EQ(1, configuration_box->num_bytes_constraint_info);
  EXPECT_EQ(17, configuration_box->general_profile_idc);
  EXPECT_EQ(1, configuration_box->general_tier_flag);
  EXPECT_EQ(67, configuration_box->general_level_idc);
  EXPECT_EQ(1, configuration_box->ptl_frame_only_constraint_flag);
  EXPECT_EQ(1, configuration_box->ptl_multilayer_enabled_flag);
  ASSERT_TRUE(configuration_box->general_constraints_info != nullptr);
  EXPECT_EQ(0, configuration_box->general_constraints_info->gci_present_flag);
  // indexed by i: the first flag in the record is the one of the highest
  // sublayer
  EXPECT_THAT(configuration_box->ptl_sublayer_level_present_flag,
              ::testing::ElementsAreArray({0, 1}));
  EXPECT_EQ(0, configuration_box->ptl_reserved_zero_bits);
  EXPECT_THAT(configuration_box->sublayer_level_idc,
              ::testing::ElementsAreArray({0, 51}));
  EXPECT_EQ(2, configuration_box->ptl_num_sub_profiles);
  EXPECT_THAT(configuration_box->general_sub_profile_idc,
              ::testing::ElementsAreArray({0x12345678u, 0x9abcdef0u}));
  EXPECT_EQ(1920, configuration_box->max_picture_width);
  EXPECT_EQ(1080, configuration_box->max_picture_height);
  EXPECT_EQ(7680, configuration_box->avg_frame_rate);
  EXPECT_EQ(0, configuration_box->num_of_arrays);
}

TEST_F(H266ConfigurationBoxParserTest, TestConfigurationBoxInvalid) {
  H266BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;

  // unsupported FullBox version
  const uint8_t bad_version[] = {0x01, 0x00, 0x00, 0x00, 0xfe, 0x00};
  EXPECT_TRUE(H266ConfigurationBoxParser::ParseConfigurationBox(
                  bad_version, arraysize(bad_version), &bitstream_parser_state,
                  parsing_options) == nullptr);

  // the leading reserved bits are not '11111'b
  const uint8_t bad_reserved1[] = {0x00, 0x00, 0x00, 0x00, 0x7e, 0x00};
  EXPECT_TRUE(H266ConfigurationBoxParser::ParseConfigurationBox(
                  bad_reserved1, arraysize(bad_reserved1),
                  &bitstream_parser_state, parsing_options) == nullptr);

  // a non-zero ptl_reserved_zero_bit (2 sublayers)
  const uint8_t bad_ptl_reserved[] = {0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x25,
                                      0x1f, 0x01, 0x02, 0x56, 0x00, 0x01, 0x00,
                                      0x00, 0xb0, 0x00, 0x90, 0x00, 0x00, 0x00};
  EXPECT_TRUE(H266ConfigurationBoxParser::ParseConfigurationBox(
                  bad_ptl_reserved, arraysize(bad_ptl_reserved),
                  &bitstream_parser_state, parsing_options) == nullptr);

  // num_bytes_constraint_info = 0 (it must hold the 2 PTL flags)
  const uint8_t bad_num_bytes[] = {0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x15,
                                   0x1f, 0x00, 0x02, 0x56, 0x00, 0x00, 0xb0,
                                   0x00, 0x90, 0x00, 0x00, 0x00};
  EXPECT_TRUE(H266ConfigurationBoxParser::ParseConfigurationBox(
                  bad_num_bytes, arraysize(bad_num_bytes),
                  &bitstream_parser_state, parsing_options) == nullptr);

  // truncated: a NAL unit longer than the rest of the box
  const uint8_t truncated[] = {0x00, 0x00, 0x00, 0x00, 0xfe, 0x01,
                               0x8d, 0x00, 0x08, 0x00, 0x69, 0x00};
  EXPECT_TRUE(H266ConfigurationBoxParser::ParseConfigurationBox(
                  truncated, arraysize(truncated), &bitstream_parser_state,
                  parsing_options) == nullptr);

  // the valid version of the one above
  const uint8_t valid[] = {0x00, 0x00, 0x00, 0x00, 0xfe, 0x01,
                           0x8d, 0x00, 0x03, 0x00, 0x69, 0x00};
  EXPECT_TRUE(H266ConfigurationBoxParser::ParseConfigurationBox(
                  valid, arraysize(valid), &bitstream_parser_state,
                  parsing_options) != nullptr);
}

}  // namespace h266nal
