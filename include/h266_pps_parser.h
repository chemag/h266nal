/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a pic_parameter_set_rbsp() (Section 7.3.2.5) from an
// H266 NALU.
class H266PpsParser {
 public:
  // The slice layout of a picture (Section 6.5.1), derived from the SPS
  // and the PPS. Used to parse the slice header.
  struct SliceLayout {
    uint32_t PicWidthInCtbsY = 0;
    uint32_t PicHeightInCtbsY = 0;
    uint32_t NumTileColumns = 0;
    uint32_t NumTileRows = 0;
    uint32_t NumTilesInPic = 0;
    std::vector<uint32_t> TileColBdVal;
    std::vector<uint32_t> TileRowBdVal;
    std::vector<uint32_t> CtbToTileColBd;
    std::vector<uint32_t> CtbToTileRowBd;
    // rectangular slices only (pps_rect_slice_flag equal to 1)
    std::vector<std::vector<uint32_t>> CtbAddrInSlice;
    std::vector<uint32_t> NumSlicesInSubpic;
  };

  // The parsed state of the pic_parameter_set_rbsp().
  struct PpsState {
    PpsState() = default;
    ~PpsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    PpsState(const PpsState&) = delete;
    PpsState(PpsState&&) = delete;
    PpsState& operator=(const PpsState&) = delete;
    PpsState& operator=(PpsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t pps_pic_parameter_set_id = 0;
    uint32_t pps_seq_parameter_set_id = 0;
    uint32_t pps_mixed_nalu_types_in_pic_flag = 0;
    uint32_t pps_pic_width_in_luma_samples = 0;
    uint32_t pps_pic_height_in_luma_samples = 0;
    uint32_t pps_conformance_window_flag = 0;
    uint32_t pps_conf_win_left_offset = 0;
    uint32_t pps_conf_win_right_offset = 0;
    uint32_t pps_conf_win_top_offset = 0;
    uint32_t pps_conf_win_bottom_offset = 0;
    uint32_t pps_scaling_window_explicit_signalling_flag = 0;
    int32_t pps_scaling_win_left_offset = 0;
    int32_t pps_scaling_win_right_offset = 0;
    int32_t pps_scaling_win_top_offset = 0;
    int32_t pps_scaling_win_bottom_offset = 0;
    uint32_t pps_output_flag_present_flag = 0;
    uint32_t pps_no_pic_partition_flag = 0;
    uint32_t pps_subpic_id_mapping_present_flag = 0;
    uint32_t pps_num_subpics_minus1 = 0;
    uint32_t pps_subpic_id_len_minus1 = 0;
    std::vector<uint32_t> pps_subpic_id;
    uint32_t pps_log2_ctu_size_minus5 = 0;
    uint32_t pps_num_exp_tile_columns_minus1 = 0;
    uint32_t pps_num_exp_tile_rows_minus1 = 0;
    std::vector<uint32_t> pps_tile_column_width_minus1;
    std::vector<uint32_t> pps_tile_row_height_minus1;
    uint32_t pps_loop_filter_across_tiles_enabled_flag = 0;
    uint32_t pps_rect_slice_flag = 1;
    uint32_t pps_single_slice_per_subpic_flag = 1;
    uint32_t pps_num_slices_in_pic_minus1 = 0;
    uint32_t pps_tile_idx_delta_present_flag = 0;
    std::vector<uint32_t> pps_slice_width_in_tiles_minus1;
    std::vector<uint32_t> pps_slice_height_in_tiles_minus1;
    std::vector<uint32_t> pps_num_exp_slices_in_tile;
    std::vector<std::vector<uint32_t>> pps_exp_slice_height_in_ctus_minus1;
    std::vector<int32_t> pps_tile_idx_delta_val;
    uint32_t pps_loop_filter_across_slices_enabled_flag = 0;
    uint32_t pps_cabac_init_present_flag = 0;
    std::vector<uint32_t> pps_num_ref_idx_default_active_minus1;
    uint32_t pps_rpl1_idx_present_flag = 0;
    uint32_t pps_weighted_pred_flag = 0;
    uint32_t pps_weighted_bipred_flag = 0;
    uint32_t pps_ref_wraparound_enabled_flag = 0;
    uint32_t pps_pic_width_minus_wraparound_offset = 0;
    int32_t pps_init_qp_minus26 = 0;
    uint32_t pps_cu_qp_delta_enabled_flag = 0;
    uint32_t pps_chroma_tool_offsets_present_flag = 0;
    int32_t pps_cb_qp_offset = 0;
    int32_t pps_cr_qp_offset = 0;
    uint32_t pps_joint_cbcr_qp_offset_present_flag = 0;
    int32_t pps_joint_cbcr_qp_offset_value = 0;
    uint32_t pps_slice_chroma_qp_offsets_present_flag = 0;
    uint32_t pps_cu_chroma_qp_offset_list_enabled_flag = 0;
    uint32_t pps_chroma_qp_offset_list_len_minus1 = 0;
    std::vector<int32_t> pps_cb_qp_offset_list;
    std::vector<int32_t> pps_cr_qp_offset_list;
    std::vector<int32_t> pps_joint_cbcr_qp_offset_list;
    uint32_t pps_deblocking_filter_control_present_flag = 0;
    uint32_t pps_deblocking_filter_override_enabled_flag = 0;
    uint32_t pps_deblocking_filter_disabled_flag = 0;
    uint32_t pps_dbf_info_in_ph_flag = 0;
    int32_t pps_luma_beta_offset_div2 = 0;
    int32_t pps_luma_tc_offset_div2 = 0;
    int32_t pps_cb_beta_offset_div2 = 0;
    int32_t pps_cb_tc_offset_div2 = 0;
    int32_t pps_cr_beta_offset_div2 = 0;
    int32_t pps_cr_tc_offset_div2 = 0;
    uint32_t pps_rpl_info_in_ph_flag = 0;
    uint32_t pps_sao_info_in_ph_flag = 0;
    uint32_t pps_alf_info_in_ph_flag = 0;
    uint32_t pps_wp_info_in_ph_flag = 0;
    uint32_t pps_qp_delta_info_in_ph_flag = 0;
    uint32_t pps_picture_header_extension_present_flag = 0;
    uint32_t pps_slice_header_extension_present_flag = 0;
    uint32_t pps_extension_flag = 0;
    std::vector<uint32_t> pps_extension_data_flag;

    // derived values
    uint32_t CtbSizeY = 0;
    uint32_t PicWidthInCtbsY = 0;
    uint32_t PicHeightInCtbsY = 0;
    uint32_t NumTileColumns = 1;
    uint32_t NumTileRows = 1;
    uint32_t NumTilesInPic = 1;
    std::vector<uint32_t> ColWidthVal;
    std::vector<uint32_t> RowHeightVal;
    std::vector<uint32_t> TileColBdVal;
    std::vector<uint32_t> TileRowBdVal;
    std::vector<uint32_t> SliceTopLeftTileIdx;
    std::vector<uint32_t> SliceWidthInTiles;
    std::vector<uint32_t> SliceHeightInTiles;
    std::vector<uint32_t> NumSlicesInTile;
    std::vector<uint32_t> SliceHeightInCtus;

    // Section 6.5.1: derive the tile column widths and row heights, and
    // the tile boundaries (Equations 14 to 17), for a picture of
    // PicWidthInCtbsY by PicHeightInCtbsY CTBs. Returns false when the tile
    // layout does not fit in the picture.
    bool deriveTileValues() noexcept;

    // Section 6.5.1: the slice layout of the pictures referring to this
    // PPS, using the subpicture layout of the SPS (Equations 18 to 23).
    // Returns false when the layout is invalid.
    bool getSliceLayout(const struct H266SpsParser::SpsState* sps,
                        struct SliceLayout* layout) const noexcept;
  };

  // Unpack RBSP and parse pps state from the supplied buffer.
  static std::shared_ptr<PpsState> ParsePps(const uint8_t* data,
                                            size_t length) noexcept;
  static std::shared_ptr<PpsState> ParsePps(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
