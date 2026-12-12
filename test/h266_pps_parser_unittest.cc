/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_pps_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266PpsParserTest : public ::testing::Test {
 public:
  H266PpsParserTest() {}
  ~H266PpsParserTest() override {}
};

TEST_F(H266PpsParserTest, TestSamplePps) {
  // PPS NAL unit payload from media/vvc.400.8bit.uvg266.266 (uvg266, no
  // partition) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x2c, 0x40, 0x48, 0x89, 0x80, 0x58,
      0x98, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto pps = H266PpsParser::ParsePps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(pps != nullptr);

  EXPECT_EQ(0, pps->pps_pic_parameter_set_id);
  EXPECT_EQ(0, pps->pps_seq_parameter_set_id);
  EXPECT_EQ(0, pps->pps_mixed_nalu_types_in_pic_flag);
  EXPECT_EQ(176, pps->pps_pic_width_in_luma_samples);
  EXPECT_EQ(144, pps->pps_pic_height_in_luma_samples);
  EXPECT_EQ(0, pps->pps_conformance_window_flag);
  EXPECT_EQ(0, pps->pps_scaling_window_explicit_signalling_flag);
  EXPECT_EQ(0, pps->pps_output_flag_present_flag);
  EXPECT_EQ(1, pps->pps_no_pic_partition_flag);
  EXPECT_EQ(0, pps->pps_subpic_id_mapping_present_flag);
  EXPECT_EQ(0, pps->pps_cabac_init_present_flag);
  EXPECT_THAT(pps->pps_num_ref_idx_default_active_minus1,
              ::testing::ElementsAreArray({0, 0}));
  EXPECT_EQ(0, pps->pps_rpl1_idx_present_flag);
  EXPECT_EQ(0, pps->pps_weighted_pred_flag);
  EXPECT_EQ(0, pps->pps_weighted_bipred_flag);
  EXPECT_EQ(0, pps->pps_ref_wraparound_enabled_flag);
  EXPECT_EQ(11, pps->pps_init_qp_minus26);
  EXPECT_EQ(0, pps->pps_cu_qp_delta_enabled_flag);
  EXPECT_EQ(0, pps->pps_chroma_tool_offsets_present_flag);
  EXPECT_EQ(1, pps->pps_deblocking_filter_control_present_flag);
  EXPECT_EQ(0, pps->pps_deblocking_filter_override_enabled_flag);
  EXPECT_EQ(0, pps->pps_deblocking_filter_disabled_flag);
  EXPECT_EQ(0, pps->pps_luma_beta_offset_div2);
  EXPECT_EQ(0, pps->pps_luma_tc_offset_div2);
  EXPECT_EQ(0, pps->pps_picture_header_extension_present_flag);
  EXPECT_EQ(0, pps->pps_slice_header_extension_present_flag);
  EXPECT_EQ(0, pps->pps_extension_flag);
}

TEST_F(H266PpsParserTest, TestSamplePpsTiles) {
  // PPS NAL unit payload from media/vvc.tiles.vvenc.266 (vvenc, 5x3 tiles, one
  // rectangular slice) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x2c, 0x40, 0x48, 0x80, 0x55, 0x5a,
      0x48, 0x30, 0x04
      // clang-format on
  };
  // fuzzer::conv: begin
  auto pps = H266PpsParser::ParsePps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(pps != nullptr);

  EXPECT_EQ(0, pps->pps_pic_parameter_set_id);
  EXPECT_EQ(0, pps->pps_seq_parameter_set_id);
  EXPECT_EQ(0, pps->pps_mixed_nalu_types_in_pic_flag);
  EXPECT_EQ(176, pps->pps_pic_width_in_luma_samples);
  EXPECT_EQ(144, pps->pps_pic_height_in_luma_samples);
  EXPECT_EQ(0, pps->pps_conformance_window_flag);
  EXPECT_EQ(0, pps->pps_scaling_window_explicit_signalling_flag);
  EXPECT_EQ(0, pps->pps_output_flag_present_flag);
  EXPECT_EQ(0, pps->pps_no_pic_partition_flag);
  EXPECT_EQ(0, pps->pps_subpic_id_mapping_present_flag);
  EXPECT_EQ(0, pps->pps_log2_ctu_size_minus5);
  EXPECT_EQ(1, pps->pps_num_exp_tile_columns_minus1);
  EXPECT_EQ(0, pps->pps_num_exp_tile_rows_minus1);
  EXPECT_THAT(pps->pps_tile_column_width_minus1,
              ::testing::ElementsAreArray({1, 0}));
  EXPECT_THAT(pps->pps_tile_row_height_minus1,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(1, pps->pps_loop_filter_across_tiles_enabled_flag);
  EXPECT_EQ(1, pps->pps_rect_slice_flag);
  EXPECT_EQ(0, pps->pps_single_slice_per_subpic_flag);
  EXPECT_EQ(0, pps->pps_num_slices_in_pic_minus1);
  EXPECT_EQ(0, pps->pps_slice_width_in_tiles_minus1.size());
  EXPECT_EQ(0, pps->pps_slice_height_in_tiles_minus1.size());
  EXPECT_EQ(0, pps->pps_num_exp_slices_in_tile.size());
  EXPECT_EQ(0, pps->pps_exp_slice_height_in_ctus_minus1.size());
  EXPECT_EQ(0, pps->pps_tile_idx_delta_val.size());
  EXPECT_EQ(0, pps->pps_cabac_init_present_flag);
  EXPECT_THAT(pps->pps_num_ref_idx_default_active_minus1,
              ::testing::ElementsAreArray({1, 1}));
  EXPECT_EQ(0, pps->pps_rpl1_idx_present_flag);
  EXPECT_EQ(0, pps->pps_weighted_pred_flag);
  EXPECT_EQ(0, pps->pps_weighted_bipred_flag);
  EXPECT_EQ(0, pps->pps_ref_wraparound_enabled_flag);
  EXPECT_EQ(0, pps->pps_init_qp_minus26);
  EXPECT_EQ(1, pps->pps_cu_qp_delta_enabled_flag);
  EXPECT_EQ(0, pps->pps_chroma_tool_offsets_present_flag);
  EXPECT_EQ(0, pps->pps_deblocking_filter_control_present_flag);
  EXPECT_EQ(0, pps->pps_rpl_info_in_ph_flag);
  EXPECT_EQ(0, pps->pps_sao_info_in_ph_flag);
  EXPECT_EQ(0, pps->pps_alf_info_in_ph_flag);
  EXPECT_EQ(0, pps->pps_qp_delta_info_in_ph_flag);
  EXPECT_EQ(0, pps->pps_picture_header_extension_present_flag);
  EXPECT_EQ(0, pps->pps_slice_header_extension_present_flag);
  EXPECT_EQ(0, pps->pps_extension_flag);
}

TEST_F(H266PpsParserTest, TestSamplePpsTilesUniform) {
  // PPS NAL unit payload from media/vvc.tiles.uvg266.266 (uvg266, 3x2 tiles)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x30, 0x40, 0x40, 0x81, 0x6b, 0xec,
      0xc0, 0x2c, 0x4c, 0x04
      // clang-format on
  };
  // fuzzer::conv: begin
  auto pps = H266PpsParser::ParsePps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(pps != nullptr);

  EXPECT_EQ(0, pps->pps_pic_parameter_set_id);
  EXPECT_EQ(0, pps->pps_seq_parameter_set_id);
  EXPECT_EQ(0, pps->pps_mixed_nalu_types_in_pic_flag);
  EXPECT_EQ(192, pps->pps_pic_width_in_luma_samples);
  EXPECT_EQ(128, pps->pps_pic_height_in_luma_samples);
  EXPECT_EQ(0, pps->pps_conformance_window_flag);
  EXPECT_EQ(0, pps->pps_scaling_window_explicit_signalling_flag);
  EXPECT_EQ(0, pps->pps_output_flag_present_flag);
  EXPECT_EQ(0, pps->pps_no_pic_partition_flag);
  EXPECT_EQ(0, pps->pps_subpic_id_mapping_present_flag);
  EXPECT_EQ(1, pps->pps_log2_ctu_size_minus5);
  EXPECT_EQ(2, pps->pps_num_exp_tile_columns_minus1);
  EXPECT_EQ(1, pps->pps_num_exp_tile_rows_minus1);
  EXPECT_THAT(pps->pps_tile_column_width_minus1,
              ::testing::ElementsAreArray({0, 0, 0}));
  EXPECT_THAT(pps->pps_tile_row_height_minus1,
              ::testing::ElementsAreArray({0, 0}));
  EXPECT_EQ(0, pps->pps_loop_filter_across_tiles_enabled_flag);
  EXPECT_EQ(1, pps->pps_rect_slice_flag);
  EXPECT_EQ(1, pps->pps_single_slice_per_subpic_flag);
  EXPECT_EQ(0, pps->pps_loop_filter_across_slices_enabled_flag);
  EXPECT_EQ(0, pps->pps_cabac_init_present_flag);
  EXPECT_THAT(pps->pps_num_ref_idx_default_active_minus1,
              ::testing::ElementsAreArray({0, 0}));
  EXPECT_EQ(0, pps->pps_rpl1_idx_present_flag);
  EXPECT_EQ(0, pps->pps_weighted_pred_flag);
  EXPECT_EQ(0, pps->pps_weighted_bipred_flag);
  EXPECT_EQ(0, pps->pps_ref_wraparound_enabled_flag);
  EXPECT_EQ(11, pps->pps_init_qp_minus26);
  EXPECT_EQ(0, pps->pps_cu_qp_delta_enabled_flag);
  EXPECT_EQ(0, pps->pps_chroma_tool_offsets_present_flag);
  EXPECT_EQ(1, pps->pps_deblocking_filter_control_present_flag);
  EXPECT_EQ(0, pps->pps_deblocking_filter_override_enabled_flag);
  EXPECT_EQ(0, pps->pps_deblocking_filter_disabled_flag);
  EXPECT_EQ(0, pps->pps_luma_beta_offset_div2);
  EXPECT_EQ(0, pps->pps_luma_tc_offset_div2);
  EXPECT_EQ(0, pps->pps_rpl_info_in_ph_flag);
  EXPECT_EQ(0, pps->pps_sao_info_in_ph_flag);
  EXPECT_EQ(0, pps->pps_alf_info_in_ph_flag);
  EXPECT_EQ(0, pps->pps_qp_delta_info_in_ph_flag);
  EXPECT_EQ(0, pps->pps_picture_header_extension_present_flag);
  EXPECT_EQ(0, pps->pps_slice_header_extension_present_flag);
  EXPECT_EQ(0, pps->pps_extension_flag);
}

}  // namespace h266nal
