/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_slice_layer_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

class H266SliceLayerParserTest : public ::testing::Test {
 public:
  H266SliceLayerParserTest() {}
  ~H266SliceLayerParserTest() override {}
};

TEST_F(H266SliceLayerParserTest, TestSampleSliceLayerP) {
  // slice NAL unit payload (the slice header plus a few bytes of
  // slice data) from media/vvc.400.8bit.uvg266.266 (uvg266, a P slice,
  // nal_unit_type 0) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x9d, 0x12, 0x42, 0x39, 0xc3, 0xcb, 0x80, 0xea,
      0x65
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
  auto slice_layer = H266SliceLayerParser::ParseSliceLayer(
      buffer, arraysize(buffer), 0, &bitstream_parser_state);
  // fuzzer::conv: end

  EXPECT_TRUE(slice_layer != nullptr);

  // slice_header
  EXPECT_EQ(1,
            slice_layer->slice_header->sh_picture_header_in_slice_header_flag);
  // picture_header
  EXPECT_EQ(0,
            slice_layer->slice_header->picture_header->ph_gdr_or_irap_pic_flag);
  EXPECT_EQ(0, slice_layer->slice_header->picture_header->ph_non_ref_pic_flag);
  EXPECT_EQ(
      1,
      slice_layer->slice_header->picture_header->ph_inter_slice_allowed_flag);
  EXPECT_EQ(
      1,
      slice_layer->slice_header->picture_header->ph_intra_slice_allowed_flag);
  EXPECT_EQ(0,
            slice_layer->slice_header->picture_header->ph_pic_parameter_set_id);
  EXPECT_EQ(8, slice_layer->slice_header->picture_header->ph_pic_order_cnt_lsb);
  EXPECT_EQ(0, slice_layer->slice_header->picture_header->ph_extra_bit.size());
  EXPECT_EQ(
      1,
      slice_layer->slice_header->picture_header->ph_temporal_mvp_enabled_flag);
  EXPECT_EQ(0, slice_layer->slice_header->picture_header->ph_mvd_l1_zero_flag);
  EXPECT_EQ(0, slice_layer->slice_header->sh_extra_bit.size());
  EXPECT_EQ(1, slice_layer->slice_header->sh_slice_type);
  // ref_pic_lists
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->rpl_sps_flag.size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->rpl_idx.size());
  // ref_pic_list_struct
  EXPECT_EQ(1, slice_layer->slice_header->ref_pic_lists->ref_pic_list_struct[0]
                   ->num_ref_entries);
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->ref_pic_list_struct[0]
                   ->inter_layer_ref_pic_flag.size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->ref_pic_list_struct[0]
                   ->st_ref_pic_flag.size());
  EXPECT_THAT(slice_layer->slice_header->ref_pic_lists->ref_pic_list_struct[0]
                  ->abs_delta_poc_st,
              ::testing::ElementsAreArray({7}));
  EXPECT_THAT(slice_layer->slice_header->ref_pic_lists->ref_pic_list_struct[0]
                  ->strp_entry_sign_flag,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->ref_pic_list_struct[0]
                   ->rpls_poc_lsb_lt.size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->ref_pic_list_struct[0]
                   ->ilrp_idx.size());
  EXPECT_EQ(2, slice_layer->slice_header->ref_pic_lists->poc_lsb_lt.size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->poc_lsb_lt[0].size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->poc_lsb_lt[1].size());
  EXPECT_EQ(2, slice_layer->slice_header->ref_pic_lists
                   ->delta_poc_msb_cycle_present_flag.size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists
                   ->delta_poc_msb_cycle_present_flag[0]
                   .size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists
                   ->delta_poc_msb_cycle_present_flag[1]
                   .size());
  EXPECT_EQ(
      2,
      slice_layer->slice_header->ref_pic_lists->delta_poc_msb_cycle_lt.size());
  EXPECT_EQ(0,
            slice_layer->slice_header->ref_pic_lists->delta_poc_msb_cycle_lt[0]
                .size());
  EXPECT_EQ(0,
            slice_layer->slice_header->ref_pic_lists->delta_poc_msb_cycle_lt[1]
                .size());
  EXPECT_EQ(0, slice_layer->slice_header->sh_qp_delta);
  EXPECT_EQ(6, slice_layer->slice_header->sh_entry_offset_len_minus1);
  EXPECT_THAT(slice_layer->slice_header->sh_entry_point_offset_minus1,
              ::testing::ElementsAreArray({7, 75}));
}

TEST_F(H266SliceLayerParserTest, TestSampleSliceLayerB) {
  // slice NAL unit payload (the slice header plus a few bytes of
  // slice data) from media/vvc.lowdelay.vvenc.266 (vvenc, a B slice,
  // nal_unit_type 0) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x94, 0x05, 0xd5, 0x00, 0x4d, 0xe0, 0x7d, 0x0d
      // clang-format on
  };
  // fuzzer::conv: begin
  const uint8_t sps_buffer[] = {
      // clang-format off
      0x00, 0x0b, 0x02, 0x20, 0x80, 0x00, 0x80, 0x58,
      0x80, 0x91, 0x1a, 0x80, 0x2f, 0xff, 0xd6, 0x10,
      0x9b, 0x2b, 0x18, 0x20, 0x41, 0x38, 0x21, 0xa2,
      0xe2, 0x22, 0x22, 0x25, 0xf1, 0x11, 0x12, 0xea,
      0x22, 0x22, 0x5d, 0xc4, 0x44, 0x4b, 0x92, 0x22,
      0x22, 0x5c, 0xb1, 0x11, 0x12, 0xe6, 0x88, 0x88,
      0x97, 0x3c, 0x44, 0x45, 0x6f, 0xc9, 0xf9, 0x7f,
      0xcb, 0xfa, 0x97, 0xf7, 0x2f, 0xe4, 0x97, 0xf2,
      0xcb, 0xf9, 0xa5, 0xfc, 0xf2, 0xfe, 0x22, 0x5f,
      0x51, 0x12, 0xfb, 0x88, 0x97, 0xc9, 0x11, 0x2f,
      0x96, 0x22, 0x5f, 0x34, 0x44, 0xbe, 0x78, 0x8a,
      0x19, 0x82, 0x31, 0xe2, 0x80, 0x00, 0x00, 0x03,
      0x00, 0x80, 0x00, 0x00, 0x0f, 0x18, 0x80
      // clang-format on
  };
  const uint8_t pps_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x2c, 0x40, 0x48, 0x88, 0x42, 0x06,
      0x08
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
  auto slice_layer = H266SliceLayerParser::ParseSliceLayer(
      buffer, arraysize(buffer), 0, &bitstream_parser_state);
  // fuzzer::conv: end

  EXPECT_TRUE(slice_layer != nullptr);

  // slice_header
  EXPECT_EQ(1,
            slice_layer->slice_header->sh_picture_header_in_slice_header_flag);
  // picture_header
  EXPECT_EQ(0,
            slice_layer->slice_header->picture_header->ph_gdr_or_irap_pic_flag);
  EXPECT_EQ(0, slice_layer->slice_header->picture_header->ph_non_ref_pic_flag);
  EXPECT_EQ(
      1,
      slice_layer->slice_header->picture_header->ph_inter_slice_allowed_flag);
  EXPECT_EQ(
      0,
      slice_layer->slice_header->picture_header->ph_intra_slice_allowed_flag);
  EXPECT_EQ(0,
            slice_layer->slice_header->picture_header->ph_pic_parameter_set_id);
  EXPECT_EQ(1, slice_layer->slice_header->picture_header->ph_pic_order_cnt_lsb);
  EXPECT_EQ(0, slice_layer->slice_header->picture_header->ph_extra_bit.size());
  EXPECT_EQ(0, slice_layer->slice_header->picture_header
                   ->ph_partition_constraints_override_flag);
  EXPECT_EQ(0, slice_layer->slice_header->picture_header
                   ->ph_cu_qp_delta_subdiv_inter_slice);
  EXPECT_EQ(
      1,
      slice_layer->slice_header->picture_header->ph_temporal_mvp_enabled_flag);
  EXPECT_EQ(1, slice_layer->slice_header->picture_header->ph_mvd_l1_zero_flag);
  EXPECT_EQ(0,
            slice_layer->slice_header->picture_header->ph_dmvr_disabled_flag);
  EXPECT_EQ(0, slice_layer->slice_header->sh_extra_bit.size());
  EXPECT_EQ(0, slice_layer->slice_header->sh_slice_type);
  EXPECT_EQ(0, slice_layer->slice_header->sh_alf_enabled_flag);
  // ref_pic_lists
  EXPECT_THAT(slice_layer->slice_header->ref_pic_lists->rpl_sps_flag,
              ::testing::ElementsAreArray({1}));
  EXPECT_THAT(slice_layer->slice_header->ref_pic_lists->rpl_idx,
              ::testing::ElementsAreArray({8}));
  EXPECT_EQ(2, slice_layer->slice_header->ref_pic_lists->poc_lsb_lt.size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->poc_lsb_lt[0].size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists->poc_lsb_lt[1].size());
  EXPECT_EQ(2, slice_layer->slice_header->ref_pic_lists
                   ->delta_poc_msb_cycle_present_flag.size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists
                   ->delta_poc_msb_cycle_present_flag[0]
                   .size());
  EXPECT_EQ(0, slice_layer->slice_header->ref_pic_lists
                   ->delta_poc_msb_cycle_present_flag[1]
                   .size());
  EXPECT_EQ(
      2,
      slice_layer->slice_header->ref_pic_lists->delta_poc_msb_cycle_lt.size());
  EXPECT_EQ(0,
            slice_layer->slice_header->ref_pic_lists->delta_poc_msb_cycle_lt[0]
                .size());
  EXPECT_EQ(0,
            slice_layer->slice_header->ref_pic_lists->delta_poc_msb_cycle_lt[1]
                .size());
  EXPECT_EQ(0, slice_layer->slice_header->sh_collocated_from_l0_flag);
  EXPECT_EQ(19, slice_layer->slice_header->sh_qp_delta);
  EXPECT_EQ(1, slice_layer->slice_header->sh_sao_luma_used_flag);
  EXPECT_EQ(1, slice_layer->slice_header->sh_sao_chroma_used_flag);
  EXPECT_EQ(1, slice_layer->slice_header->sh_sign_data_hiding_used_flag);
}

}  // namespace h266nal
