/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_general_constraints_info_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse general_constraints_info state from the supplied
// buffer.
std::unique_ptr<H266GeneralConstraintsInfoParser::GeneralConstraintsInfoState>
H266GeneralConstraintsInfoParser::ParseGeneralConstraintsInfo(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseGeneralConstraintsInfo(&bit_buffer);
}

std::unique_ptr<H266GeneralConstraintsInfoParser::GeneralConstraintsInfoState>
H266GeneralConstraintsInfoParser::ParseGeneralConstraintsInfo(
    BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;

  // H266 general_constraints_info() parser.
  // Section 7.3.3.2 ("General constraints information syntax") of the H.266
  // standard for a complete description.
  auto general_constraints_info =
      std::make_unique<GeneralConstraintsInfoState>();

  // gci_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, general_constraints_info->gci_present_flag)) {
    return nullptr;
  }
  if (general_constraints_info->gci_present_flag) {
    // general

    // gci_intra_only_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_intra_only_constraint_flag)) {
      return nullptr;
    }

    // gci_all_layers_independent_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_all_layers_independent_constraint_flag)) {
      return nullptr;
    }

    // gci_one_au_only_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_one_au_only_constraint_flag)) {
      return nullptr;
    }

    // picture format

    // gci_sixteen_minus_max_bitdepth_constraint_idc  u(4)
    if (!bit_buffer->ReadBits(
            4, general_constraints_info
                   ->gci_sixteen_minus_max_bitdepth_constraint_idc)) {
      return nullptr;
    }

    // gci_three_minus_max_chroma_format_constraint_idc  u(2)
    if (!bit_buffer->ReadBits(
            2, general_constraints_info
                   ->gci_three_minus_max_chroma_format_constraint_idc)) {
      return nullptr;
    }

    // NAL unit type related, tile, slice, subpicture partitioning

    // gci_no_mixed_nalu_types_in_pic_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_mixed_nalu_types_in_pic_constraint_flag)) {
      return nullptr;
    }

    // gci_no_trail_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_trail_constraint_flag)) {
      return nullptr;
    }

    // gci_no_stsa_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_stsa_constraint_flag)) {
      return nullptr;
    }

    // gci_no_rasl_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_rasl_constraint_flag)) {
      return nullptr;
    }

    // gci_no_radl_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_radl_constraint_flag)) {
      return nullptr;
    }

    // gci_no_idr_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_idr_constraint_flag)) {
      return nullptr;
    }

    // gci_no_cra_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_cra_constraint_flag)) {
      return nullptr;
    }

    // gci_no_gdr_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_gdr_constraint_flag)) {
      return nullptr;
    }

    // gci_no_aps_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_aps_constraint_flag)) {
      return nullptr;
    }

    // gci_no_idr_rpl_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_idr_rpl_constraint_flag)) {
      return nullptr;
    }

    // gci_one_tile_per_pic_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1,
            general_constraints_info->gci_one_tile_per_pic_constraint_flag)) {
      return nullptr;
    }

    // gci_pic_header_in_slice_header_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_pic_header_in_slice_header_constraint_flag)) {
      return nullptr;
    }

    // gci_one_slice_per_pic_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1,
            general_constraints_info->gci_one_slice_per_pic_constraint_flag)) {
      return nullptr;
    }

    // gci_no_rectangular_slice_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              general_constraints_info
                                  ->gci_no_rectangular_slice_constraint_flag)) {
      return nullptr;
    }

    // gci_one_slice_per_subpic_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              general_constraints_info
                                  ->gci_one_slice_per_subpic_constraint_flag)) {
      return nullptr;
    }

    // gci_no_subpic_info_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_subpic_info_constraint_flag)) {
      return nullptr;
    }

    // CTU and block partitioning, intra, inter, transform, quantization,
    // residual, loop filter

    // gci_three_minus_max_log2_ctu_size_constraint_idc  u(2)
    if (!bit_buffer->ReadBits(
            2, general_constraints_info
                   ->gci_three_minus_max_log2_ctu_size_constraint_idc)) {
      return nullptr;
    }

    // gci_no_partition_constraints_override_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_partition_constraints_override_constraint_flag)) {
      return nullptr;
    }

    // gci_no_mtt_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_mtt_constraint_flag)) {
      return nullptr;
    }

    // gci_no_qtbtt_dual_tree_intra_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_qtbtt_dual_tree_intra_constraint_flag)) {
      return nullptr;
    }

    // gci_no_palette_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_palette_constraint_flag)) {
      return nullptr;
    }

    // gci_no_ibc_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_ibc_constraint_flag)) {
      return nullptr;
    }

    // gci_no_isp_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_isp_constraint_flag)) {
      return nullptr;
    }

    // gci_no_mrl_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_mrl_constraint_flag)) {
      return nullptr;
    }

    // gci_no_mip_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_mip_constraint_flag)) {
      return nullptr;
    }

    // gci_no_cclm_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_cclm_constraint_flag)) {
      return nullptr;
    }

    // gci_no_ref_pic_resampling_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_ref_pic_resampling_constraint_flag)) {
      return nullptr;
    }

    // gci_no_res_change_in_clvs_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_res_change_in_clvs_constraint_flag)) {
      return nullptr;
    }

    // gci_no_weighted_prediction_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_weighted_prediction_constraint_flag)) {
      return nullptr;
    }

    // gci_no_ref_wraparound_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1,
            general_constraints_info->gci_no_ref_wraparound_constraint_flag)) {
      return nullptr;
    }

    // gci_no_temporal_mvp_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_temporal_mvp_constraint_flag)) {
      return nullptr;
    }

    // gci_no_sbtmvp_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_sbtmvp_constraint_flag)) {
      return nullptr;
    }

    // gci_no_amvr_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_amvr_constraint_flag)) {
      return nullptr;
    }

    // gci_no_bdof_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_bdof_constraint_flag)) {
      return nullptr;
    }

    // gci_no_smvd_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_smvd_constraint_flag)) {
      return nullptr;
    }

    // gci_no_dmvr_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_dmvr_constraint_flag)) {
      return nullptr;
    }

    // gci_no_mmvd_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_mmvd_constraint_flag)) {
      return nullptr;
    }

    // gci_no_affine_motion_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1,
            general_constraints_info->gci_no_affine_motion_constraint_flag)) {
      return nullptr;
    }

    // gci_no_prof_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_prof_constraint_flag)) {
      return nullptr;
    }

    // gci_no_bcw_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_bcw_constraint_flag)) {
      return nullptr;
    }

    // gci_no_ciip_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_ciip_constraint_flag)) {
      return nullptr;
    }

    // gci_no_gpm_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_gpm_constraint_flag)) {
      return nullptr;
    }

    // gci_no_luma_transform_size_64_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_luma_transform_size_64_constraint_flag)) {
      return nullptr;
    }

    // gci_no_transform_skip_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1,
            general_constraints_info->gci_no_transform_skip_constraint_flag)) {
      return nullptr;
    }

    // gci_no_bdpcm_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_bdpcm_constraint_flag)) {
      return nullptr;
    }

    // gci_no_mts_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_mts_constraint_flag)) {
      return nullptr;
    }

    // gci_no_lfnst_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_lfnst_constraint_flag)) {
      return nullptr;
    }

    // gci_no_joint_cbcr_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_joint_cbcr_constraint_flag)) {
      return nullptr;
    }

    // gci_no_sbt_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_sbt_constraint_flag)) {
      return nullptr;
    }

    // gci_no_act_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_act_constraint_flag)) {
      return nullptr;
    }

    // gci_no_explicit_scaling_list_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_explicit_scaling_list_constraint_flag)) {
      return nullptr;
    }

    // gci_no_dep_quant_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_dep_quant_constraint_flag)) {
      return nullptr;
    }

    // gci_no_sign_data_hiding_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              general_constraints_info
                                  ->gci_no_sign_data_hiding_constraint_flag)) {
      return nullptr;
    }

    // gci_no_cu_qp_delta_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_cu_qp_delta_constraint_flag)) {
      return nullptr;
    }

    // gci_no_chroma_qp_offset_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              general_constraints_info
                                  ->gci_no_chroma_qp_offset_constraint_flag)) {
      return nullptr;
    }

    // gci_no_sao_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_sao_constraint_flag)) {
      return nullptr;
    }

    // gci_no_alf_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_alf_constraint_flag)) {
      return nullptr;
    }

    // gci_no_ccalf_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_ccalf_constraint_flag)) {
      return nullptr;
    }

    // gci_no_lmcs_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_lmcs_constraint_flag)) {
      return nullptr;
    }

    // gci_no_ladf_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info->gci_no_ladf_constraint_flag)) {
      return nullptr;
    }

    // gci_no_virtual_boundaries_constraint_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, general_constraints_info
                   ->gci_no_virtual_boundaries_constraint_flag)) {
      return nullptr;
    }

    // gci_num_additional_bits  u(8)
    if (!bit_buffer->ReadBits(
            8, general_constraints_info->gci_num_additional_bits)) {
      return nullptr;
    }
    uint32_t numAdditionalBitsUsed = 0;
    if (general_constraints_info->gci_num_additional_bits > 5) {
      // gci_all_rap_pictures_constraint_flag  u(1)
      if (!bit_buffer->ReadBits(
              1,
              general_constraints_info->gci_all_rap_pictures_constraint_flag)) {
        return nullptr;
      }

      // gci_no_extended_precision_processing_constraint_flag  u(1)
      if (!bit_buffer->ReadBits(
              1, general_constraints_info
                     ->gci_no_extended_precision_processing_constraint_flag)) {
        return nullptr;
      }

      // gci_no_ts_residual_coding_rice_constraint_flag  u(1)
      if (!bit_buffer->ReadBits(
              1, general_constraints_info
                     ->gci_no_ts_residual_coding_rice_constraint_flag)) {
        return nullptr;
      }

      // gci_no_rrc_rice_extension_constraint_flag  u(1)
      if (!bit_buffer->ReadBits(
              1, general_constraints_info
                     ->gci_no_rrc_rice_extension_constraint_flag)) {
        return nullptr;
      }

      // gci_no_persistent_rice_adaptation_constraint_flag  u(1)
      if (!bit_buffer->ReadBits(
              1, general_constraints_info
                     ->gci_no_persistent_rice_adaptation_constraint_flag)) {
        return nullptr;
      }

      // gci_no_reverse_last_sig_coeff_constraint_flag  u(1)
      if (!bit_buffer->ReadBits(
              1, general_constraints_info
                     ->gci_no_reverse_last_sig_coeff_constraint_flag)) {
        return nullptr;
      }
      numAdditionalBitsUsed = 6;
    }
    for (uint32_t i = 0; i < general_constraints_info->gci_num_additional_bits -
                                 numAdditionalBitsUsed;
         i++) {
      // gci_reserved_bit  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      general_constraints_info->gci_reserved_bit.push_back(bits_tmp);
    }
  }
  while (!byte_aligned(bit_buffer)) {
    // gci_alignment_zero_bit  f(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
  }

  return general_constraints_info;
}

#ifdef FDUMP_DEFINE
void H266GeneralConstraintsInfoParser::GeneralConstraintsInfoState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "general_constraints_info {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "gci_present_flag: %u", gci_present_flag);
  if (gci_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_intra_only_constraint_flag: %u",
            gci_intra_only_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_all_layers_independent_constraint_flag: %u",
            gci_all_layers_independent_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_one_au_only_constraint_flag: %u",
            gci_one_au_only_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_sixteen_minus_max_bitdepth_constraint_idc: %u",
            gci_sixteen_minus_max_bitdepth_constraint_idc);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_three_minus_max_chroma_format_constraint_idc: %u",
            gci_three_minus_max_chroma_format_constraint_idc);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_mixed_nalu_types_in_pic_constraint_flag: %u",
            gci_no_mixed_nalu_types_in_pic_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_trail_constraint_flag: %u",
            gci_no_trail_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_stsa_constraint_flag: %u",
            gci_no_stsa_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_rasl_constraint_flag: %u",
            gci_no_rasl_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_radl_constraint_flag: %u",
            gci_no_radl_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_idr_constraint_flag: %u",
            gci_no_idr_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_cra_constraint_flag: %u",
            gci_no_cra_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_gdr_constraint_flag: %u",
            gci_no_gdr_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_aps_constraint_flag: %u",
            gci_no_aps_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_idr_rpl_constraint_flag: %u",
            gci_no_idr_rpl_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_one_tile_per_pic_constraint_flag: %u",
            gci_one_tile_per_pic_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_pic_header_in_slice_header_constraint_flag: %u",
            gci_pic_header_in_slice_header_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_one_slice_per_pic_constraint_flag: %u",
            gci_one_slice_per_pic_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_rectangular_slice_constraint_flag: %u",
            gci_no_rectangular_slice_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_one_slice_per_subpic_constraint_flag: %u",
            gci_one_slice_per_subpic_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_subpic_info_constraint_flag: %u",
            gci_no_subpic_info_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_three_minus_max_log2_ctu_size_constraint_idc: %u",
            gci_three_minus_max_log2_ctu_size_constraint_idc);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_partition_constraints_override_constraint_flag: %u",
            gci_no_partition_constraints_override_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_mtt_constraint_flag: %u",
            gci_no_mtt_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_qtbtt_dual_tree_intra_constraint_flag: %u",
            gci_no_qtbtt_dual_tree_intra_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_palette_constraint_flag: %u",
            gci_no_palette_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_ibc_constraint_flag: %u",
            gci_no_ibc_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_isp_constraint_flag: %u",
            gci_no_isp_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_mrl_constraint_flag: %u",
            gci_no_mrl_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_mip_constraint_flag: %u",
            gci_no_mip_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_cclm_constraint_flag: %u",
            gci_no_cclm_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_ref_pic_resampling_constraint_flag: %u",
            gci_no_ref_pic_resampling_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_res_change_in_clvs_constraint_flag: %u",
            gci_no_res_change_in_clvs_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_weighted_prediction_constraint_flag: %u",
            gci_no_weighted_prediction_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_ref_wraparound_constraint_flag: %u",
            gci_no_ref_wraparound_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_temporal_mvp_constraint_flag: %u",
            gci_no_temporal_mvp_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_sbtmvp_constraint_flag: %u",
            gci_no_sbtmvp_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_amvr_constraint_flag: %u",
            gci_no_amvr_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_bdof_constraint_flag: %u",
            gci_no_bdof_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_smvd_constraint_flag: %u",
            gci_no_smvd_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_dmvr_constraint_flag: %u",
            gci_no_dmvr_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_mmvd_constraint_flag: %u",
            gci_no_mmvd_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_affine_motion_constraint_flag: %u",
            gci_no_affine_motion_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_prof_constraint_flag: %u",
            gci_no_prof_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_bcw_constraint_flag: %u",
            gci_no_bcw_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_ciip_constraint_flag: %u",
            gci_no_ciip_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_gpm_constraint_flag: %u",
            gci_no_gpm_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_luma_transform_size_64_constraint_flag: %u",
            gci_no_luma_transform_size_64_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_transform_skip_constraint_flag: %u",
            gci_no_transform_skip_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_bdpcm_constraint_flag: %u",
            gci_no_bdpcm_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_mts_constraint_flag: %u",
            gci_no_mts_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_lfnst_constraint_flag: %u",
            gci_no_lfnst_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_joint_cbcr_constraint_flag: %u",
            gci_no_joint_cbcr_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_sbt_constraint_flag: %u",
            gci_no_sbt_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_act_constraint_flag: %u",
            gci_no_act_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_explicit_scaling_list_constraint_flag: %u",
            gci_no_explicit_scaling_list_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_dep_quant_constraint_flag: %u",
            gci_no_dep_quant_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_sign_data_hiding_constraint_flag: %u",
            gci_no_sign_data_hiding_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_cu_qp_delta_constraint_flag: %u",
            gci_no_cu_qp_delta_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_chroma_qp_offset_constraint_flag: %u",
            gci_no_chroma_qp_offset_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_sao_constraint_flag: %u",
            gci_no_sao_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_alf_constraint_flag: %u",
            gci_no_alf_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_ccalf_constraint_flag: %u",
            gci_no_ccalf_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_lmcs_constraint_flag: %u",
            gci_no_lmcs_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_ladf_constraint_flag: %u",
            gci_no_ladf_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_no_virtual_boundaries_constraint_flag: %u",
            gci_no_virtual_boundaries_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_num_additional_bits: %u", gci_num_additional_bits);
    if (gci_num_additional_bits > 5) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "gci_all_rap_pictures_constraint_flag: %u",
              gci_all_rap_pictures_constraint_flag);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "gci_no_extended_precision_processing_constraint_flag: %u",
              gci_no_extended_precision_processing_constraint_flag);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "gci_no_ts_residual_coding_rice_constraint_flag: %u",
              gci_no_ts_residual_coding_rice_constraint_flag);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "gci_no_rrc_rice_extension_constraint_flag: %u",
              gci_no_rrc_rice_extension_constraint_flag);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "gci_no_persistent_rice_adaptation_constraint_flag: %u",
              gci_no_persistent_rice_adaptation_constraint_flag);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "gci_no_reverse_last_sig_coeff_constraint_flag: %u",
              gci_no_reverse_last_sig_coeff_constraint_flag);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "gci_reserved_bit {");
    for (const uint32_t& v : gci_reserved_bit) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
