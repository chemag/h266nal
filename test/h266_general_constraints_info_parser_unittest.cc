/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_general_constraints_info_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266GeneralConstraintsInfoParserTest : public ::testing::Test {
 public:
  H266GeneralConstraintsInfoParserTest() {}
  ~H266GeneralConstraintsInfoParserTest() override {}
};

TEST_F(H266GeneralConstraintsInfoParserTest, TestSampleGeneralConstraintsInfo) {
  // general_constraints_info() from the SPS of media/vvc.intra.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00
      // clang-format on
  };
  // fuzzer::conv: begin
  auto general_constraints_info =
      H266GeneralConstraintsInfoParser::ParseGeneralConstraintsInfo(
          buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(general_constraints_info != nullptr);

  EXPECT_EQ(0, general_constraints_info->gci_present_flag);
}

TEST_F(H266GeneralConstraintsInfoParserTest,
       TestGeneralConstraintsInfoPresent) {
  // spec-built general_constraints_info() with gci_present_flag 1, and
  // gci_num_additional_bits 8 (6 flags plus 2 gci_reserved_bit)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xa6, 0x89, 0x24, 0x94, 0x44, 0x44, 0x44, 0x44,
      0x44, 0x08, 0x56
      // clang-format on
  };
  // fuzzer::conv: begin
  auto general_constraints_info =
      H266GeneralConstraintsInfoParser::ParseGeneralConstraintsInfo(
          buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(general_constraints_info != nullptr);

  EXPECT_EQ(1, general_constraints_info->gci_present_flag);
  EXPECT_EQ(0, general_constraints_info->gci_intra_only_constraint_flag);
  EXPECT_EQ(
      1, general_constraints_info->gci_all_layers_independent_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_one_au_only_constraint_flag);
  EXPECT_EQ(
      6,
      general_constraints_info->gci_sixteen_minus_max_bitdepth_constraint_idc);
  EXPECT_EQ(2, general_constraints_info
                   ->gci_three_minus_max_chroma_format_constraint_idc);
  EXPECT_EQ(
      0,
      general_constraints_info->gci_no_mixed_nalu_types_in_pic_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_trail_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_stsa_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_rasl_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_radl_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_idr_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_cra_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_gdr_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_aps_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_idr_rpl_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_one_tile_per_pic_constraint_flag);
  EXPECT_EQ(
      1,
      general_constraints_info->gci_pic_header_in_slice_header_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_one_slice_per_pic_constraint_flag);
  EXPECT_EQ(0,
            general_constraints_info->gci_no_rectangular_slice_constraint_flag);
  EXPECT_EQ(1,
            general_constraints_info->gci_one_slice_per_subpic_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_subpic_info_constraint_flag);
  EXPECT_EQ(1, general_constraints_info
                   ->gci_three_minus_max_log2_ctu_size_constraint_idc);
  EXPECT_EQ(0, general_constraints_info
                   ->gci_no_partition_constraints_override_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_mtt_constraint_flag);
  EXPECT_EQ(
      0,
      general_constraints_info->gci_no_qtbtt_dual_tree_intra_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_palette_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_ibc_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_isp_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_mrl_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_mip_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_cclm_constraint_flag);
  EXPECT_EQ(
      1, general_constraints_info->gci_no_ref_pic_resampling_constraint_flag);
  EXPECT_EQ(
      0, general_constraints_info->gci_no_res_change_in_clvs_constraint_flag);
  EXPECT_EQ(
      0, general_constraints_info->gci_no_weighted_prediction_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_ref_wraparound_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_temporal_mvp_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_sbtmvp_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_amvr_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_bdof_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_smvd_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_dmvr_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_mmvd_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_affine_motion_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_prof_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_bcw_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_ciip_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_gpm_constraint_flag);
  EXPECT_EQ(
      1,
      general_constraints_info->gci_no_luma_transform_size_64_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_transform_skip_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_bdpcm_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_mts_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_lfnst_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_joint_cbcr_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_sbt_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_act_constraint_flag);
  EXPECT_EQ(
      1,
      general_constraints_info->gci_no_explicit_scaling_list_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_dep_quant_constraint_flag);
  EXPECT_EQ(0,
            general_constraints_info->gci_no_sign_data_hiding_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_cu_qp_delta_constraint_flag);
  EXPECT_EQ(1,
            general_constraints_info->gci_no_chroma_qp_offset_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_sao_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_alf_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_ccalf_constraint_flag);
  EXPECT_EQ(1, general_constraints_info->gci_no_lmcs_constraint_flag);
  EXPECT_EQ(0, general_constraints_info->gci_no_ladf_constraint_flag);
  EXPECT_EQ(
      0, general_constraints_info->gci_no_virtual_boundaries_constraint_flag);
  EXPECT_EQ(8, general_constraints_info->gci_num_additional_bits);
  EXPECT_EQ(0, general_constraints_info->gci_all_rap_pictures_constraint_flag);
  EXPECT_EQ(1, general_constraints_info
                   ->gci_no_extended_precision_processing_constraint_flag);
  EXPECT_EQ(
      0,
      general_constraints_info->gci_no_ts_residual_coding_rice_constraint_flag);
  EXPECT_EQ(
      1, general_constraints_info->gci_no_rrc_rice_extension_constraint_flag);
  EXPECT_EQ(0, general_constraints_info
                   ->gci_no_persistent_rice_adaptation_constraint_flag);
  EXPECT_EQ(
      1,
      general_constraints_info->gci_no_reverse_last_sig_coeff_constraint_flag);
  EXPECT_THAT(general_constraints_info->gci_reserved_bit,
              ::testing::ElementsAreArray({1, 0}));
}

}  // namespace h266nal
