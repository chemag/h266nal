/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a general_constraints_info() (Section 7.3.3.2) from
// an H266 NALU.
class H266GeneralConstraintsInfoParser {
 public:
  // The parsed state of the general_constraints_info().
  struct GeneralConstraintsInfoState {
    GeneralConstraintsInfoState() = default;
    ~GeneralConstraintsInfoState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    GeneralConstraintsInfoState(const GeneralConstraintsInfoState&) = delete;
    GeneralConstraintsInfoState(GeneralConstraintsInfoState&&) = delete;
    GeneralConstraintsInfoState& operator=(const GeneralConstraintsInfoState&) =
        delete;
    GeneralConstraintsInfoState& operator=(GeneralConstraintsInfoState&&) =
        delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t gci_present_flag = 0;
    uint32_t gci_intra_only_constraint_flag = 0;
    uint32_t gci_all_layers_independent_constraint_flag = 0;
    uint32_t gci_one_au_only_constraint_flag = 0;
    uint32_t gci_sixteen_minus_max_bitdepth_constraint_idc = 0;
    uint32_t gci_three_minus_max_chroma_format_constraint_idc = 0;
    uint32_t gci_no_mixed_nalu_types_in_pic_constraint_flag = 0;
    uint32_t gci_no_trail_constraint_flag = 0;
    uint32_t gci_no_stsa_constraint_flag = 0;
    uint32_t gci_no_rasl_constraint_flag = 0;
    uint32_t gci_no_radl_constraint_flag = 0;
    uint32_t gci_no_idr_constraint_flag = 0;
    uint32_t gci_no_cra_constraint_flag = 0;
    uint32_t gci_no_gdr_constraint_flag = 0;
    uint32_t gci_no_aps_constraint_flag = 0;
    uint32_t gci_no_idr_rpl_constraint_flag = 0;
    uint32_t gci_one_tile_per_pic_constraint_flag = 0;
    uint32_t gci_pic_header_in_slice_header_constraint_flag = 0;
    uint32_t gci_one_slice_per_pic_constraint_flag = 0;
    uint32_t gci_no_rectangular_slice_constraint_flag = 0;
    uint32_t gci_one_slice_per_subpic_constraint_flag = 0;
    uint32_t gci_no_subpic_info_constraint_flag = 0;
    uint32_t gci_three_minus_max_log2_ctu_size_constraint_idc = 0;
    uint32_t gci_no_partition_constraints_override_constraint_flag = 0;
    uint32_t gci_no_mtt_constraint_flag = 0;
    uint32_t gci_no_qtbtt_dual_tree_intra_constraint_flag = 0;
    uint32_t gci_no_palette_constraint_flag = 0;
    uint32_t gci_no_ibc_constraint_flag = 0;
    uint32_t gci_no_isp_constraint_flag = 0;
    uint32_t gci_no_mrl_constraint_flag = 0;
    uint32_t gci_no_mip_constraint_flag = 0;
    uint32_t gci_no_cclm_constraint_flag = 0;
    uint32_t gci_no_ref_pic_resampling_constraint_flag = 0;
    uint32_t gci_no_res_change_in_clvs_constraint_flag = 0;
    uint32_t gci_no_weighted_prediction_constraint_flag = 0;
    uint32_t gci_no_ref_wraparound_constraint_flag = 0;
    uint32_t gci_no_temporal_mvp_constraint_flag = 0;
    uint32_t gci_no_sbtmvp_constraint_flag = 0;
    uint32_t gci_no_amvr_constraint_flag = 0;
    uint32_t gci_no_bdof_constraint_flag = 0;
    uint32_t gci_no_smvd_constraint_flag = 0;
    uint32_t gci_no_dmvr_constraint_flag = 0;
    uint32_t gci_no_mmvd_constraint_flag = 0;
    uint32_t gci_no_affine_motion_constraint_flag = 0;
    uint32_t gci_no_prof_constraint_flag = 0;
    uint32_t gci_no_bcw_constraint_flag = 0;
    uint32_t gci_no_ciip_constraint_flag = 0;
    uint32_t gci_no_gpm_constraint_flag = 0;
    uint32_t gci_no_luma_transform_size_64_constraint_flag = 0;
    uint32_t gci_no_transform_skip_constraint_flag = 0;
    uint32_t gci_no_bdpcm_constraint_flag = 0;
    uint32_t gci_no_mts_constraint_flag = 0;
    uint32_t gci_no_lfnst_constraint_flag = 0;
    uint32_t gci_no_joint_cbcr_constraint_flag = 0;
    uint32_t gci_no_sbt_constraint_flag = 0;
    uint32_t gci_no_act_constraint_flag = 0;
    uint32_t gci_no_explicit_scaling_list_constraint_flag = 0;
    uint32_t gci_no_dep_quant_constraint_flag = 0;
    uint32_t gci_no_sign_data_hiding_constraint_flag = 0;
    uint32_t gci_no_cu_qp_delta_constraint_flag = 0;
    uint32_t gci_no_chroma_qp_offset_constraint_flag = 0;
    uint32_t gci_no_sao_constraint_flag = 0;
    uint32_t gci_no_alf_constraint_flag = 0;
    uint32_t gci_no_ccalf_constraint_flag = 0;
    uint32_t gci_no_lmcs_constraint_flag = 0;
    uint32_t gci_no_ladf_constraint_flag = 0;
    uint32_t gci_no_virtual_boundaries_constraint_flag = 0;
    uint32_t gci_num_additional_bits = 0;
    uint32_t gci_all_rap_pictures_constraint_flag = 0;
    uint32_t gci_no_extended_precision_processing_constraint_flag = 0;
    uint32_t gci_no_ts_residual_coding_rice_constraint_flag = 0;
    uint32_t gci_no_rrc_rice_extension_constraint_flag = 0;
    uint32_t gci_no_persistent_rice_adaptation_constraint_flag = 0;
    uint32_t gci_no_reverse_last_sig_coeff_constraint_flag = 0;
    std::vector<uint32_t> gci_reserved_bit;
  };

  // Unpack RBSP and parse general_constraints_info state from the supplied
  // buffer.
  static std::unique_ptr<GeneralConstraintsInfoState>
  ParseGeneralConstraintsInfo(const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<GeneralConstraintsInfoState>
  ParseGeneralConstraintsInfo(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
