/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_dpb_parameters_parser.h"
#include "h266_general_timing_hrd_parameters_parser.h"
#include "h266_ols_timing_hrd_parameters_parser.h"
#include "h266_profile_tier_level_parser.h"
#include "h266_ref_pic_list_struct_parser.h"
#include "h266_sps_range_extension_parser.h"
#include "h266_vui_payload_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a seq_parameter_set_rbsp() (Section 7.3.2.4) from an
// H266 NALU.
class H266SpsParser {
 public:
  // The parsed state of the seq_parameter_set_rbsp().
  // The fields follow the syntax order of Section 7.3.2.4, as in every
  // other parser state, so that the state, the parser, and the dump read
  // like the standard. The order the analyzer suggests would save 48 bytes
  // per SPS (there are at most 16): not worth losing that.
  // NOLINTNEXTLINE(clang-analyzer-optin.performance.Padding)
  struct SpsState {
    SpsState() = default;
    ~SpsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SpsState(const SpsState&) = delete;
    SpsState(SpsState&&) = delete;
    SpsState& operator=(const SpsState&) = delete;
    SpsState& operator=(SpsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t sps_seq_parameter_set_id = 0;
    uint32_t sps_video_parameter_set_id = 0;
    uint32_t sps_max_sublayers_minus1 = 0;
    uint32_t sps_chroma_format_idc = 0;
    uint32_t sps_log2_ctu_size_minus5 = 0;
    uint32_t sps_ptl_dpb_hrd_params_present_flag = 0;
    std::unique_ptr<struct H266ProfileTierLevelParser::ProfileTierLevelState>
        profile_tier_level;
    uint32_t sps_gdr_enabled_flag = 0;
    uint32_t sps_ref_pic_resampling_enabled_flag = 0;
    uint32_t sps_res_change_in_clvs_allowed_flag = 0;
    uint32_t sps_pic_width_max_in_luma_samples = 0;
    uint32_t sps_pic_height_max_in_luma_samples = 0;
    uint32_t sps_conformance_window_flag = 0;
    uint32_t sps_conf_win_left_offset = 0;
    uint32_t sps_conf_win_right_offset = 0;
    uint32_t sps_conf_win_top_offset = 0;
    uint32_t sps_conf_win_bottom_offset = 0;
    uint32_t sps_subpic_info_present_flag = 0;
    uint32_t sps_num_subpics_minus1 = 0;
    uint32_t sps_independent_subpics_flag = 1;
    uint32_t sps_subpic_same_size_flag = 0;
    std::vector<uint32_t> sps_subpic_ctu_top_left_x;
    std::vector<uint32_t> sps_subpic_ctu_top_left_y;
    std::vector<uint32_t> sps_subpic_width_minus1;
    std::vector<uint32_t> sps_subpic_height_minus1;
    std::vector<uint32_t> sps_subpic_treated_as_pic_flag;
    std::vector<uint32_t> sps_loop_filter_across_subpic_enabled_flag;
    uint32_t sps_subpic_id_len_minus1 = 0;
    uint32_t sps_subpic_id_mapping_explicitly_signalled_flag = 0;
    uint32_t sps_subpic_id_mapping_present_flag = 0;
    std::vector<uint32_t> sps_subpic_id;
    uint32_t sps_bitdepth_minus8 = 0;
    uint32_t sps_entropy_coding_sync_enabled_flag = 0;
    uint32_t sps_entry_point_offsets_present_flag = 0;
    uint32_t sps_log2_max_pic_order_cnt_lsb_minus4 = 0;
    uint32_t sps_poc_msb_cycle_flag = 0;
    uint32_t sps_poc_msb_cycle_len_minus1 = 0;
    uint32_t sps_num_extra_ph_bytes = 0;
    std::vector<uint32_t> sps_extra_ph_bit_present_flag;
    uint32_t sps_num_extra_sh_bytes = 0;
    std::vector<uint32_t> sps_extra_sh_bit_present_flag;
    uint32_t sps_sublayer_dpb_params_flag = 0;
    std::unique_ptr<struct H266DpbParametersParser::DpbParametersState>
        dpb_parameters;
    uint32_t sps_log2_min_luma_coding_block_size_minus2 = 0;
    uint32_t sps_partition_constraints_override_enabled_flag = 0;
    uint32_t sps_log2_diff_min_qt_min_cb_intra_slice_luma = 0;
    uint32_t sps_max_mtt_hierarchy_depth_intra_slice_luma = 0;
    uint32_t sps_log2_diff_max_bt_min_qt_intra_slice_luma = 0;
    uint32_t sps_log2_diff_max_tt_min_qt_intra_slice_luma = 0;
    uint32_t sps_qtbtt_dual_tree_intra_flag = 0;
    uint32_t sps_log2_diff_min_qt_min_cb_intra_slice_chroma = 0;
    uint32_t sps_max_mtt_hierarchy_depth_intra_slice_chroma = 0;
    uint32_t sps_log2_diff_max_bt_min_qt_intra_slice_chroma = 0;
    uint32_t sps_log2_diff_max_tt_min_qt_intra_slice_chroma = 0;
    uint32_t sps_log2_diff_min_qt_min_cb_inter_slice = 0;
    uint32_t sps_max_mtt_hierarchy_depth_inter_slice = 0;
    uint32_t sps_log2_diff_max_bt_min_qt_inter_slice = 0;
    uint32_t sps_log2_diff_max_tt_min_qt_inter_slice = 0;
    uint32_t sps_max_luma_transform_size_64_flag = 0;
    uint32_t sps_transform_skip_enabled_flag = 0;
    uint32_t sps_log2_transform_skip_max_size_minus2 = 0;
    uint32_t sps_bdpcm_enabled_flag = 0;
    uint32_t sps_mts_enabled_flag = 0;
    uint32_t sps_explicit_mts_intra_enabled_flag = 0;
    uint32_t sps_explicit_mts_inter_enabled_flag = 0;
    uint32_t sps_lfnst_enabled_flag = 0;
    uint32_t sps_joint_cbcr_enabled_flag = 0;
    uint32_t sps_same_qp_table_for_chroma_flag = 0;
    std::vector<int32_t> sps_qp_table_start_minus26;
    std::vector<uint32_t> sps_num_points_in_qp_table_minus1;
    std::vector<std::vector<uint32_t>> sps_delta_qp_in_val_minus1;
    std::vector<std::vector<uint32_t>> sps_delta_qp_diff_val;
    uint32_t sps_sao_enabled_flag = 0;
    uint32_t sps_alf_enabled_flag = 0;
    uint32_t sps_ccalf_enabled_flag = 0;
    uint32_t sps_lmcs_enabled_flag = 0;
    uint32_t sps_weighted_pred_flag = 0;
    uint32_t sps_weighted_bipred_flag = 0;
    uint32_t sps_long_term_ref_pics_flag = 0;
    uint32_t sps_inter_layer_prediction_enabled_flag = 0;
    uint32_t sps_idr_rpl_present_flag = 0;
    uint32_t sps_rpl1_same_as_rpl0_flag = 0;
    std::vector<uint32_t> sps_num_ref_pic_lists;
    std::vector<std::vector<std::unique_ptr<
        struct H266RefPicListStructParser::RefPicListStructState>>>
        ref_pic_list_struct;
    uint32_t sps_ref_wraparound_enabled_flag = 0;
    uint32_t sps_temporal_mvp_enabled_flag = 0;
    uint32_t sps_sbtmvp_enabled_flag = 0;
    uint32_t sps_amvr_enabled_flag = 0;
    uint32_t sps_bdof_enabled_flag = 0;
    uint32_t sps_bdof_control_present_in_ph_flag = 0;
    uint32_t sps_smvd_enabled_flag = 0;
    uint32_t sps_dmvr_enabled_flag = 0;
    uint32_t sps_dmvr_control_present_in_ph_flag = 0;
    uint32_t sps_mmvd_enabled_flag = 0;
    uint32_t sps_mmvd_fullpel_only_enabled_flag = 0;
    uint32_t sps_six_minus_max_num_merge_cand = 0;
    uint32_t sps_sbt_enabled_flag = 0;
    uint32_t sps_affine_enabled_flag = 0;
    uint32_t sps_five_minus_max_num_subblock_merge_cand = 0;
    uint32_t sps_6param_affine_enabled_flag = 0;
    uint32_t sps_affine_amvr_enabled_flag = 0;
    uint32_t sps_affine_prof_enabled_flag = 0;
    uint32_t sps_prof_control_present_in_ph_flag = 0;
    uint32_t sps_bcw_enabled_flag = 0;
    uint32_t sps_ciip_enabled_flag = 0;
    uint32_t sps_gpm_enabled_flag = 0;
    uint32_t sps_max_num_merge_cand_minus_max_num_gpm_cand = 0;
    uint32_t sps_log2_parallel_merge_level_minus2 = 0;
    uint32_t sps_isp_enabled_flag = 0;
    uint32_t sps_mrl_enabled_flag = 0;
    uint32_t sps_mip_enabled_flag = 0;
    uint32_t sps_cclm_enabled_flag = 0;
    uint32_t sps_chroma_horizontal_collocated_flag = 0;
    uint32_t sps_chroma_vertical_collocated_flag = 0;
    uint32_t sps_palette_enabled_flag = 0;
    uint32_t sps_act_enabled_flag = 0;
    uint32_t sps_min_qp_prime_ts = 0;
    uint32_t sps_ibc_enabled_flag = 0;
    uint32_t sps_six_minus_max_num_ibc_merge_cand = 0;
    uint32_t sps_ladf_enabled_flag = 0;
    uint32_t sps_num_ladf_intervals_minus2 = 0;
    int32_t sps_ladf_lowest_interval_qp_offset = 0;
    std::vector<int32_t> sps_ladf_qp_offset;
    std::vector<uint32_t> sps_ladf_delta_threshold_minus1;
    uint32_t sps_explicit_scaling_list_enabled_flag = 0;
    uint32_t sps_scaling_matrix_for_lfnst_disabled_flag = 0;
    uint32_t sps_scaling_matrix_for_alternative_colour_space_disabled_flag = 0;
    uint32_t sps_scaling_matrix_designated_colour_space_flag = 0;
    uint32_t sps_dep_quant_enabled_flag = 0;
    uint32_t sps_sign_data_hiding_enabled_flag = 0;
    uint32_t sps_virtual_boundaries_enabled_flag = 0;
    uint32_t sps_virtual_boundaries_present_flag = 0;
    uint32_t sps_num_ver_virtual_boundaries = 0;
    std::vector<uint32_t> sps_virtual_boundary_pos_x_minus1;
    uint32_t sps_num_hor_virtual_boundaries = 0;
    std::vector<uint32_t> sps_virtual_boundary_pos_y_minus1;
    uint32_t sps_timing_hrd_params_present_flag = 0;
    std::unique_ptr<struct H266GeneralTimingHrdParametersParser::
                        GeneralTimingHrdParametersState>
        general_timing_hrd_parameters;
    uint32_t sps_sublayer_cpb_params_present_flag = 0;
    std::unique_ptr<
        struct H266OlsTimingHrdParametersParser::OlsTimingHrdParametersState>
        ols_timing_hrd_parameters;
    uint32_t sps_field_seq_flag = 0;
    uint32_t sps_vui_parameters_present_flag = 0;
    uint32_t sps_vui_payload_size_minus1 = 0;
    std::unique_ptr<struct H266VuiPayloadParser::VuiPayloadState> vui_payload;
    uint32_t sps_extension_flag = 0;
    uint32_t sps_range_extension_flag = 0;
    uint32_t sps_extension_7bits = 0;
    std::unique_ptr<struct H266SpsRangeExtensionParser::SpsRangeExtensionState>
        sps_range_extension;
    std::vector<uint32_t> sps_extension_data_flag;

    // derived values
    uint32_t CtbLog2SizeY = 0;
    uint32_t CtbSizeY = 0;
    uint32_t MinCbLog2SizeY = 0;
    uint32_t MinCbSizeY = 0;
    uint32_t MaxNumMergeCand = 0;
    uint32_t NumExtraPhBits = 0;
    uint32_t NumExtraShBits = 0;
    std::vector<uint32_t> SubpicCtuTopLeftX;
    std::vector<uint32_t> SubpicCtuTopLeftY;
    std::vector<uint32_t> SubpicWidthMinus1;
    std::vector<uint32_t> SubpicHeightMinus1;

    // the ref_pic_list_struct(listIdx, rplsIdx) of the SPS, which for
    // listIdx 1 is the one of listIdx 0 when sps_rpl1_same_as_rpl0_flag is 1
    // (Section 7.4.3.4). Returns nullptr when there is no such structure.
    const struct H266RefPicListStructParser::RefPicListStructState*
    getRefPicListStruct(uint32_t listIdx, uint32_t rplsIdx) const noexcept;
    // sps_num_ref_pic_lists[ listIdx ], with the value for listIdx 1 when
    // sps_rpl1_same_as_rpl0_flag is 1
    uint32_t getNumRefPicLists(uint32_t listIdx) const noexcept;
    uint32_t getPicWidthInCtbsY() const noexcept;
    uint32_t getPicHeightInCtbsY() const noexcept;
    int getSubWidthC() const noexcept;
    int getSubHeightC() const noexcept;
    int getResolution(int* width, int* height) const noexcept;
  };

  // Unpack RBSP and parse sps state from the supplied buffer.
  static std::shared_ptr<SpsState> ParseSps(const uint8_t* data,
                                            size_t length) noexcept;
  static std::shared_ptr<SpsState> ParseSps(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
