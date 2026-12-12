/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_pred_weight_table_parser.h"
#include "h266_ref_pic_lists_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

struct H266BitstreamParserState;

// A class for parsing out a picture_header_structure() (Section 7.3.2.8) from
// an H266 NALU.
class H266PictureHeaderParser {
 public:
  // The parsed state of the picture_header_structure().
  struct PictureHeaderState {
    PictureHeaderState() = default;
    ~PictureHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    PictureHeaderState(const PictureHeaderState&) = delete;
    PictureHeaderState(PictureHeaderState&&) = delete;
    PictureHeaderState& operator=(const PictureHeaderState&) = delete;
    PictureHeaderState& operator=(PictureHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t ph_gdr_or_irap_pic_flag = 0;
    uint32_t ph_non_ref_pic_flag = 0;
    uint32_t ph_gdr_pic_flag = 0;
    uint32_t ph_inter_slice_allowed_flag = 0;
    uint32_t ph_intra_slice_allowed_flag = 1;
    uint32_t ph_pic_parameter_set_id = 0;
    uint32_t ph_pic_order_cnt_lsb = 0;
    uint32_t ph_recovery_poc_cnt = 0;
    std::vector<uint32_t> ph_extra_bit;
    uint32_t ph_poc_msb_cycle_present_flag = 0;
    uint32_t ph_poc_msb_cycle_val = 0;
    uint32_t ph_alf_enabled_flag = 0;
    uint32_t ph_num_alf_aps_ids_luma = 0;
    std::vector<uint32_t> ph_alf_aps_id_luma;
    uint32_t ph_alf_cb_enabled_flag = 0;
    uint32_t ph_alf_cr_enabled_flag = 0;
    uint32_t ph_alf_aps_id_chroma = 0;
    uint32_t ph_alf_cc_cb_enabled_flag = 0;
    uint32_t ph_alf_cc_cb_aps_id = 0;
    uint32_t ph_alf_cc_cr_enabled_flag = 0;
    uint32_t ph_alf_cc_cr_aps_id = 0;
    uint32_t ph_lmcs_enabled_flag = 0;
    uint32_t ph_lmcs_aps_id = 0;
    uint32_t ph_chroma_residual_scale_flag = 0;
    uint32_t ph_explicit_scaling_list_enabled_flag = 0;
    uint32_t ph_scaling_list_aps_id = 0;
    uint32_t ph_virtual_boundaries_present_flag = 0;
    uint32_t ph_num_ver_virtual_boundaries = 0;
    std::vector<uint32_t> ph_virtual_boundary_pos_x_minus1;
    uint32_t ph_num_hor_virtual_boundaries = 0;
    std::vector<uint32_t> ph_virtual_boundary_pos_y_minus1;
    uint32_t ph_pic_output_flag = 1;
    std::unique_ptr<struct H266RefPicListsParser::RefPicListsState>
        ref_pic_lists;
    uint32_t ph_partition_constraints_override_flag = 0;
    uint32_t ph_log2_diff_min_qt_min_cb_intra_slice_luma = 0;
    uint32_t ph_max_mtt_hierarchy_depth_intra_slice_luma = 0;
    uint32_t ph_log2_diff_max_bt_min_qt_intra_slice_luma = 0;
    uint32_t ph_log2_diff_max_tt_min_qt_intra_slice_luma = 0;
    uint32_t ph_log2_diff_min_qt_min_cb_intra_slice_chroma = 0;
    uint32_t ph_max_mtt_hierarchy_depth_intra_slice_chroma = 0;
    uint32_t ph_log2_diff_max_bt_min_qt_intra_slice_chroma = 0;
    uint32_t ph_log2_diff_max_tt_min_qt_intra_slice_chroma = 0;
    uint32_t ph_cu_qp_delta_subdiv_intra_slice = 0;
    uint32_t ph_cu_chroma_qp_offset_subdiv_intra_slice = 0;
    uint32_t ph_log2_diff_min_qt_min_cb_inter_slice = 0;
    uint32_t ph_max_mtt_hierarchy_depth_inter_slice = 0;
    uint32_t ph_log2_diff_max_bt_min_qt_inter_slice = 0;
    uint32_t ph_log2_diff_max_tt_min_qt_inter_slice = 0;
    uint32_t ph_cu_qp_delta_subdiv_inter_slice = 0;
    uint32_t ph_cu_chroma_qp_offset_subdiv_inter_slice = 0;
    uint32_t ph_temporal_mvp_enabled_flag = 0;
    uint32_t ph_collocated_from_l0_flag = 1;
    uint32_t ph_collocated_ref_idx = 0;
    uint32_t ph_mmvd_fullpel_only_flag = 0;
    uint32_t ph_mvd_l1_zero_flag = 1;
    uint32_t ph_bdof_disabled_flag = 0;
    uint32_t ph_dmvr_disabled_flag = 0;
    uint32_t ph_prof_disabled_flag = 0;
    std::unique_ptr<struct H266PredWeightTableParser::PredWeightTableState>
        pred_weight_table;
    int32_t ph_qp_delta = 0;
    uint32_t ph_joint_cbcr_sign_flag = 0;
    uint32_t ph_sao_luma_enabled_flag = 0;
    uint32_t ph_sao_chroma_enabled_flag = 0;
    uint32_t ph_deblocking_params_present_flag = 0;
    uint32_t ph_deblocking_filter_disabled_flag = 0;
    int32_t ph_luma_beta_offset_div2 = 0;
    int32_t ph_luma_tc_offset_div2 = 0;
    int32_t ph_cb_beta_offset_div2 = 0;
    int32_t ph_cb_tc_offset_div2 = 0;
    int32_t ph_cr_beta_offset_div2 = 0;
    int32_t ph_cr_tc_offset_div2 = 0;
    uint32_t ph_extension_length = 0;
    std::vector<uint32_t> ph_extension_data_byte;

    // derived values
    std::shared_ptr<struct H266SpsParser::SpsState> sps;
    std::shared_ptr<struct H266PpsParser::PpsState> pps;
    std::vector<uint32_t> NumRefEntries;
  };

  // Unpack RBSP and parse picture_header state from the supplied buffer.
  static std::shared_ptr<PictureHeaderState> ParsePictureHeader(
      const uint8_t* data, size_t length,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
  static std::shared_ptr<PictureHeaderState> ParsePictureHeader(
      BitBuffer* bit_buffer,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace h266nal
