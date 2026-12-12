/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_sps_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266SpsParserTest : public ::testing::Test {
 public:
  H266SpsParserTest() {}
  ~H266SpsParserTest() override {}
};

TEST_F(H266SpsParserTest, TestSampleSpsMonochrome) {
  // SPS NAL unit payload from media/vvc.400.8bit.uvg266.266 (uvg266, 4:0:0)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x23, 0x02, 0x56, 0x00, 0x00, 0x03, 0x01,
      0x00, 0x00, 0x03, 0x00, 0x00, 0x03, 0x00, 0x58,
      0x80, 0x91, 0x38, 0x80, 0x20, 0x46, 0xf0, 0x00,
      0xd0, 0x20, 0x80, 0x01
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sps = H266SpsParser::ParseSps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sps != nullptr);

  EXPECT_EQ(0, sps->sps_seq_parameter_set_id);
  EXPECT_EQ(0, sps->sps_video_parameter_set_id);
  EXPECT_EQ(1, sps->sps_max_sublayers_minus1);
  EXPECT_EQ(0, sps->sps_chroma_format_idc);
  EXPECT_EQ(1, sps->sps_log2_ctu_size_minus5);
  EXPECT_EQ(1, sps->sps_ptl_dpb_hrd_params_present_flag);
  // profile_tier_level
  EXPECT_EQ(1, sps->profile_tier_level->general_profile_idc);
  EXPECT_EQ(0, sps->profile_tier_level->general_tier_flag);
  EXPECT_EQ(86, sps->profile_tier_level->general_level_idc);
  EXPECT_EQ(0, sps->profile_tier_level->ptl_frame_only_constraint_flag);
  EXPECT_EQ(0, sps->profile_tier_level->ptl_multilayer_enabled_flag);
  // general_constraints_info
  EXPECT_EQ(
      0, sps->profile_tier_level->general_constraints_info->gci_present_flag);
  EXPECT_THAT(sps->profile_tier_level->ptl_sublayer_level_present_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(0, sps->profile_tier_level->sublayer_level_idc.size());
  EXPECT_EQ(1, sps->profile_tier_level->ptl_num_sub_profiles);
  EXPECT_THAT(sps->profile_tier_level->general_sub_profile_idc,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(0, sps->sps_gdr_enabled_flag);
  EXPECT_EQ(0, sps->sps_ref_pic_resampling_enabled_flag);
  EXPECT_EQ(176, sps->sps_pic_width_max_in_luma_samples);
  EXPECT_EQ(144, sps->sps_pic_height_max_in_luma_samples);
  EXPECT_EQ(0, sps->sps_conformance_window_flag);
  EXPECT_EQ(0, sps->sps_subpic_info_present_flag);
  EXPECT_EQ(0, sps->sps_bitdepth_minus8);
  EXPECT_EQ(1, sps->sps_entropy_coding_sync_enabled_flag);
  EXPECT_EQ(1, sps->sps_entry_point_offsets_present_flag);
  EXPECT_EQ(1, sps->sps_log2_max_pic_order_cnt_lsb_minus4);
  EXPECT_EQ(0, sps->sps_poc_msb_cycle_flag);
  EXPECT_EQ(0, sps->sps_num_extra_ph_bytes);
  EXPECT_EQ(0, sps->sps_extra_ph_bit_present_flag.size());
  EXPECT_EQ(0, sps->sps_num_extra_sh_bytes);
  EXPECT_EQ(0, sps->sps_extra_sh_bit_present_flag.size());
  EXPECT_EQ(0, sps->sps_sublayer_dpb_params_flag);
  // dpb_parameters
  EXPECT_THAT(sps->dpb_parameters->dpb_max_dec_pic_buffering_minus1,
              ::testing::ElementsAreArray({7}));
  EXPECT_THAT(sps->dpb_parameters->dpb_max_num_reorder_pics,
              ::testing::ElementsAreArray({7}));
  EXPECT_THAT(sps->dpb_parameters->dpb_max_latency_increase_plus1,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(0, sps->sps_log2_min_luma_coding_block_size_minus2);
  EXPECT_EQ(0, sps->sps_partition_constraints_override_enabled_flag);
  EXPECT_EQ(0, sps->sps_log2_diff_min_qt_min_cb_intra_slice_luma);
  EXPECT_EQ(0, sps->sps_max_mtt_hierarchy_depth_intra_slice_luma);
  EXPECT_EQ(0, sps->sps_log2_diff_min_qt_min_cb_inter_slice);
  EXPECT_EQ(0, sps->sps_max_mtt_hierarchy_depth_inter_slice);
  EXPECT_EQ(0, sps->sps_max_luma_transform_size_64_flag);
  EXPECT_EQ(0, sps->sps_transform_skip_enabled_flag);
  EXPECT_EQ(0, sps->sps_mts_enabled_flag);
  EXPECT_EQ(0, sps->sps_lfnst_enabled_flag);
  EXPECT_EQ(0, sps->sps_sao_enabled_flag);
  EXPECT_EQ(0, sps->sps_alf_enabled_flag);
  EXPECT_EQ(0, sps->sps_lmcs_enabled_flag);
  EXPECT_EQ(0, sps->sps_weighted_pred_flag);
  EXPECT_EQ(0, sps->sps_weighted_bipred_flag);
  EXPECT_EQ(0, sps->sps_long_term_ref_pics_flag);
  EXPECT_EQ(0, sps->sps_idr_rpl_present_flag);
  EXPECT_EQ(0, sps->sps_rpl1_same_as_rpl0_flag);
  EXPECT_THAT(sps->sps_num_ref_pic_lists, ::testing::ElementsAreArray({0, 0}));
  EXPECT_EQ(0, sps->sps_ref_wraparound_enabled_flag);
  EXPECT_EQ(1, sps->sps_temporal_mvp_enabled_flag);
  EXPECT_EQ(0, sps->sps_sbtmvp_enabled_flag);
  EXPECT_EQ(0, sps->sps_amvr_enabled_flag);
  EXPECT_EQ(0, sps->sps_bdof_enabled_flag);
  EXPECT_EQ(0, sps->sps_smvd_enabled_flag);
  EXPECT_EQ(0, sps->sps_dmvr_enabled_flag);
  EXPECT_EQ(0, sps->sps_mmvd_enabled_flag);
  EXPECT_EQ(0, sps->sps_six_minus_max_num_merge_cand);
  EXPECT_EQ(0, sps->sps_sbt_enabled_flag);
  EXPECT_EQ(0, sps->sps_affine_enabled_flag);
  EXPECT_EQ(0, sps->sps_bcw_enabled_flag);
  EXPECT_EQ(0, sps->sps_ciip_enabled_flag);
  EXPECT_EQ(0, sps->sps_gpm_enabled_flag);
  EXPECT_EQ(0, sps->sps_log2_parallel_merge_level_minus2);
  EXPECT_EQ(0, sps->sps_isp_enabled_flag);
  EXPECT_EQ(0, sps->sps_mrl_enabled_flag);
  EXPECT_EQ(0, sps->sps_mip_enabled_flag);
  EXPECT_EQ(0, sps->sps_palette_enabled_flag);
  EXPECT_EQ(0, sps->sps_ibc_enabled_flag);
  EXPECT_EQ(0, sps->sps_ladf_enabled_flag);
  EXPECT_EQ(0, sps->sps_explicit_scaling_list_enabled_flag);
  EXPECT_EQ(0, sps->sps_dep_quant_enabled_flag);
  EXPECT_EQ(0, sps->sps_sign_data_hiding_enabled_flag);
  EXPECT_EQ(0, sps->sps_virtual_boundaries_enabled_flag);
  EXPECT_EQ(0, sps->sps_timing_hrd_params_present_flag);
  EXPECT_EQ(0, sps->sps_field_seq_flag);
  EXPECT_EQ(0, sps->sps_vui_parameters_present_flag);
  EXPECT_EQ(0, sps->sps_extension_flag);
  // derived values
  int width = -1;
  int height = -1;
  EXPECT_EQ(0, sps->getResolution(&width, &height));
  EXPECT_EQ(176, width);
  EXPECT_EQ(144, height);
}

TEST_F(H266SpsParserTest, TestSampleSpsIntra) {
  // SPS NAL unit payload from media/vvc.intra.vvenc.266 (vvenc, all intra)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x0b, 0x02, 0x20, 0x80, 0x00, 0x80, 0x58,
      0x80, 0x91, 0x1a, 0x80, 0xff, 0xfd, 0x61, 0x09,
      0xb2, 0xb1, 0x82, 0x04, 0x13, 0x82, 0xa8, 0x66,
      0x08, 0xc7, 0x8a, 0x00, 0x00, 0x03, 0x00, 0x02,
      0x00, 0x00, 0x03, 0x00, 0x3c, 0x62
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sps = H266SpsParser::ParseSps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sps != nullptr);

  EXPECT_EQ(0, sps->sps_seq_parameter_set_id);
  EXPECT_EQ(0, sps->sps_video_parameter_set_id);
  EXPECT_EQ(0, sps->sps_max_sublayers_minus1);
  EXPECT_EQ(1, sps->sps_chroma_format_idc);
  EXPECT_EQ(1, sps->sps_log2_ctu_size_minus5);
  EXPECT_EQ(1, sps->sps_ptl_dpb_hrd_params_present_flag);
  // profile_tier_level
  EXPECT_EQ(1, sps->profile_tier_level->general_profile_idc);
  EXPECT_EQ(0, sps->profile_tier_level->general_tier_flag);
  EXPECT_EQ(32, sps->profile_tier_level->general_level_idc);
  EXPECT_EQ(1, sps->profile_tier_level->ptl_frame_only_constraint_flag);
  EXPECT_EQ(0, sps->profile_tier_level->ptl_multilayer_enabled_flag);
  // general_constraints_info
  EXPECT_EQ(
      0, sps->profile_tier_level->general_constraints_info->gci_present_flag);
  EXPECT_EQ(0, sps->profile_tier_level->ptl_sublayer_level_present_flag.size());
  EXPECT_EQ(0, sps->profile_tier_level->sublayer_level_idc.size());
  EXPECT_EQ(0, sps->profile_tier_level->ptl_num_sub_profiles);
  EXPECT_EQ(0, sps->profile_tier_level->general_sub_profile_idc.size());
  EXPECT_EQ(1, sps->sps_gdr_enabled_flag);
  EXPECT_EQ(0, sps->sps_ref_pic_resampling_enabled_flag);
  EXPECT_EQ(176, sps->sps_pic_width_max_in_luma_samples);
  EXPECT_EQ(144, sps->sps_pic_height_max_in_luma_samples);
  EXPECT_EQ(0, sps->sps_conformance_window_flag);
  EXPECT_EQ(0, sps->sps_subpic_info_present_flag);
  EXPECT_EQ(2, sps->sps_bitdepth_minus8);
  EXPECT_EQ(0, sps->sps_entropy_coding_sync_enabled_flag);
  EXPECT_EQ(1, sps->sps_entry_point_offsets_present_flag);
  EXPECT_EQ(4, sps->sps_log2_max_pic_order_cnt_lsb_minus4);
  EXPECT_EQ(0, sps->sps_poc_msb_cycle_flag);
  EXPECT_EQ(0, sps->sps_num_extra_ph_bytes);
  EXPECT_EQ(0, sps->sps_extra_ph_bit_present_flag.size());
  EXPECT_EQ(0, sps->sps_num_extra_sh_bytes);
  EXPECT_EQ(0, sps->sps_extra_sh_bit_present_flag.size());
  // dpb_parameters
  EXPECT_THAT(sps->dpb_parameters->dpb_max_dec_pic_buffering_minus1,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sps->dpb_parameters->dpb_max_num_reorder_pics,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sps->dpb_parameters->dpb_max_latency_increase_plus1,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(0, sps->sps_log2_min_luma_coding_block_size_minus2);
  EXPECT_EQ(1, sps->sps_partition_constraints_override_enabled_flag);
  EXPECT_EQ(0, sps->sps_log2_diff_min_qt_min_cb_intra_slice_luma);
  EXPECT_EQ(0, sps->sps_max_mtt_hierarchy_depth_intra_slice_luma);
  EXPECT_EQ(1, sps->sps_qtbtt_dual_tree_intra_flag);
  EXPECT_EQ(0, sps->sps_log2_diff_min_qt_min_cb_intra_slice_chroma);
  EXPECT_EQ(0, sps->sps_max_mtt_hierarchy_depth_intra_slice_chroma);
  EXPECT_EQ(0, sps->sps_log2_diff_min_qt_min_cb_inter_slice);
  EXPECT_EQ(0, sps->sps_max_mtt_hierarchy_depth_inter_slice);
  EXPECT_EQ(1, sps->sps_max_luma_transform_size_64_flag);
  EXPECT_EQ(1, sps->sps_transform_skip_enabled_flag);
  EXPECT_EQ(1, sps->sps_log2_transform_skip_max_size_minus2);
  EXPECT_EQ(1, sps->sps_bdpcm_enabled_flag);
  EXPECT_EQ(1, sps->sps_mts_enabled_flag);
  EXPECT_EQ(0, sps->sps_explicit_mts_intra_enabled_flag);
  EXPECT_EQ(0, sps->sps_explicit_mts_inter_enabled_flag);
  EXPECT_EQ(0, sps->sps_lfnst_enabled_flag);
  EXPECT_EQ(0, sps->sps_joint_cbcr_enabled_flag);
  EXPECT_EQ(1, sps->sps_same_qp_table_for_chroma_flag);
  EXPECT_THAT(sps->sps_qp_table_start_minus26,
              ::testing::ElementsAreArray({-9}));
  EXPECT_THAT(sps->sps_num_points_in_qp_table_minus1,
              ::testing::ElementsAreArray({2}));
  EXPECT_EQ(1, sps->sps_delta_qp_in_val_minus1.size());
  EXPECT_THAT(sps->sps_delta_qp_in_val_minus1[0],
              ::testing::ElementsAreArray({4, 11, 7}));
  EXPECT_EQ(1, sps->sps_delta_qp_diff_val.size());
  EXPECT_THAT(sps->sps_delta_qp_diff_val[0],
              ::testing::ElementsAreArray({2, 7, 3}));
  EXPECT_EQ(1, sps->sps_sao_enabled_flag);
  EXPECT_EQ(1, sps->sps_alf_enabled_flag);
  EXPECT_EQ(1, sps->sps_ccalf_enabled_flag);
  EXPECT_EQ(0, sps->sps_lmcs_enabled_flag);
  EXPECT_EQ(0, sps->sps_weighted_pred_flag);
  EXPECT_EQ(0, sps->sps_weighted_bipred_flag);
  EXPECT_EQ(0, sps->sps_long_term_ref_pics_flag);
  EXPECT_EQ(0, sps->sps_idr_rpl_present_flag);
  EXPECT_EQ(1, sps->sps_rpl1_same_as_rpl0_flag);
  EXPECT_THAT(sps->sps_num_ref_pic_lists, ::testing::ElementsAreArray({1}));
  // ref_pic_list_struct
  EXPECT_EQ(0, sps->ref_pic_list_struct[0][0]->num_ref_entries);
  EXPECT_EQ(0, sps->ref_pic_list_struct[0][0]->inter_layer_ref_pic_flag.size());
  EXPECT_EQ(0, sps->ref_pic_list_struct[0][0]->st_ref_pic_flag.size());
  EXPECT_EQ(0, sps->ref_pic_list_struct[0][0]->abs_delta_poc_st.size());
  EXPECT_EQ(0, sps->ref_pic_list_struct[0][0]->strp_entry_sign_flag.size());
  EXPECT_EQ(0, sps->ref_pic_list_struct[0][0]->rpls_poc_lsb_lt.size());
  EXPECT_EQ(0, sps->ref_pic_list_struct[0][0]->ilrp_idx.size());
  EXPECT_EQ(0, sps->sps_ref_wraparound_enabled_flag);
  EXPECT_EQ(1, sps->sps_temporal_mvp_enabled_flag);
  EXPECT_EQ(0, sps->sps_sbtmvp_enabled_flag);
  EXPECT_EQ(0, sps->sps_amvr_enabled_flag);
  EXPECT_EQ(0, sps->sps_bdof_enabled_flag);
  EXPECT_EQ(0, sps->sps_smvd_enabled_flag);
  EXPECT_EQ(1, sps->sps_dmvr_enabled_flag);
  EXPECT_EQ(1, sps->sps_dmvr_control_present_in_ph_flag);
  EXPECT_EQ(0, sps->sps_mmvd_enabled_flag);
  EXPECT_EQ(2, sps->sps_six_minus_max_num_merge_cand);
  EXPECT_EQ(0, sps->sps_sbt_enabled_flag);
  EXPECT_EQ(0, sps->sps_affine_enabled_flag);
  EXPECT_EQ(0, sps->sps_bcw_enabled_flag);
  EXPECT_EQ(0, sps->sps_ciip_enabled_flag);
  EXPECT_EQ(0, sps->sps_gpm_enabled_flag);
  EXPECT_EQ(0, sps->sps_log2_parallel_merge_level_minus2);
  EXPECT_EQ(0, sps->sps_isp_enabled_flag);
  EXPECT_EQ(0, sps->sps_mrl_enabled_flag);
  EXPECT_EQ(0, sps->sps_mip_enabled_flag);
  EXPECT_EQ(1, sps->sps_cclm_enabled_flag);
  EXPECT_EQ(1, sps->sps_chroma_horizontal_collocated_flag);
  EXPECT_EQ(0, sps->sps_chroma_vertical_collocated_flag);
  EXPECT_EQ(0, sps->sps_palette_enabled_flag);
  EXPECT_EQ(2, sps->sps_min_qp_prime_ts);
  EXPECT_EQ(1, sps->sps_ibc_enabled_flag);
  EXPECT_EQ(0, sps->sps_six_minus_max_num_ibc_merge_cand);
  EXPECT_EQ(0, sps->sps_ladf_enabled_flag);
  EXPECT_EQ(0, sps->sps_explicit_scaling_list_enabled_flag);
  EXPECT_EQ(0, sps->sps_dep_quant_enabled_flag);
  EXPECT_EQ(1, sps->sps_sign_data_hiding_enabled_flag);
  EXPECT_EQ(0, sps->sps_virtual_boundaries_enabled_flag);
  EXPECT_EQ(1, sps->sps_timing_hrd_params_present_flag);
  // general_timing_hrd_parameters
  EXPECT_EQ(1, sps->general_timing_hrd_parameters->num_units_in_tick);
  EXPECT_EQ(30, sps->general_timing_hrd_parameters->time_scale);
  EXPECT_EQ(
      0,
      sps->general_timing_hrd_parameters->general_nal_hrd_params_present_flag);
  EXPECT_EQ(
      0,
      sps->general_timing_hrd_parameters->general_vcl_hrd_params_present_flag);
  // ols_timing_hrd_parameters
  EXPECT_THAT(sps->ols_timing_hrd_parameters->fixed_pic_rate_general_flag,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(
      0, sps->ols_timing_hrd_parameters->fixed_pic_rate_within_cvs_flag.size());
  EXPECT_THAT(sps->ols_timing_hrd_parameters->elemental_duration_in_tc_minus1,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(0, sps->ols_timing_hrd_parameters->low_delay_hrd_flag.size());
  EXPECT_EQ(0, sps->sps_field_seq_flag);
  EXPECT_EQ(0, sps->sps_vui_parameters_present_flag);
  EXPECT_EQ(0, sps->sps_extension_flag);
  // derived values
  int width = -1;
  int height = -1;
  EXPECT_EQ(0, sps->getResolution(&width, &height));
  EXPECT_EQ(176, width);
  EXPECT_EQ(144, height);
}

}  // namespace h266nal
