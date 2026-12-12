/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_picture_header_parser.h"
#include "h266_pps_parser.h"
#include "h266_pred_weight_table_parser.h"
#include "h266_ref_pic_lists_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a slice_header() (Section 7.3.7) from an H266 NALU.
class H266SliceHeaderParser {
 public:
  // The parsed state of the slice_header().
  struct SliceHeaderState {
    SliceHeaderState() = default;
    ~SliceHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SliceHeaderState(const SliceHeaderState&) = delete;
    SliceHeaderState(SliceHeaderState&&) = delete;
    SliceHeaderState& operator=(const SliceHeaderState&) = delete;
    SliceHeaderState& operator=(SliceHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t nal_unit_type = 0;

    // contents
    uint32_t sh_picture_header_in_slice_header_flag = 0;
    uint32_t sh_subpic_id = 0;
    uint32_t sh_slice_address = 0;
    std::vector<uint32_t> sh_extra_bit;
    uint32_t sh_num_tiles_in_slice_minus1 = 0;
    uint32_t sh_slice_type = 2;
    uint32_t sh_no_output_of_prior_pics_flag = 0;
    uint32_t sh_alf_enabled_flag = 0;
    uint32_t sh_num_alf_aps_ids_luma = 0;
    std::vector<uint32_t> sh_alf_aps_id_luma;
    uint32_t sh_alf_cb_enabled_flag = 0;
    uint32_t sh_alf_cr_enabled_flag = 0;
    uint32_t sh_alf_aps_id_chroma = 0;
    uint32_t sh_alf_cc_cb_enabled_flag = 0;
    uint32_t sh_alf_cc_cb_aps_id = 0;
    uint32_t sh_alf_cc_cr_enabled_flag = 0;
    uint32_t sh_alf_cc_cr_aps_id = 0;
    uint32_t sh_lmcs_used_flag = 0;
    uint32_t sh_explicit_scaling_list_used_flag = 0;
    std::unique_ptr<struct H266RefPicListsParser::RefPicListsState>
        ref_pic_lists;
    uint32_t sh_num_ref_idx_active_override_flag = 0;
    std::vector<uint32_t> sh_num_ref_idx_active_minus1;
    uint32_t sh_cabac_init_flag = 0;
    uint32_t sh_collocated_from_l0_flag = 0;
    uint32_t sh_collocated_ref_idx = 0;
    std::unique_ptr<struct H266PredWeightTableParser::PredWeightTableState>
        pred_weight_table;
    int32_t sh_qp_delta = 0;
    int32_t sh_cb_qp_offset = 0;
    int32_t sh_cr_qp_offset = 0;
    int32_t sh_joint_cbcr_qp_offset = 0;
    uint32_t sh_cu_chroma_qp_offset_enabled_flag = 0;
    uint32_t sh_sao_luma_used_flag = 0;
    uint32_t sh_sao_chroma_used_flag = 0;
    uint32_t sh_deblocking_params_present_flag = 0;
    uint32_t sh_deblocking_filter_disabled_flag = 0;
    int32_t sh_luma_beta_offset_div2 = 0;
    int32_t sh_luma_tc_offset_div2 = 0;
    int32_t sh_cb_beta_offset_div2 = 0;
    int32_t sh_cb_tc_offset_div2 = 0;
    int32_t sh_cr_beta_offset_div2 = 0;
    int32_t sh_cr_tc_offset_div2 = 0;
    uint32_t sh_dep_quant_used_flag = 0;
    uint32_t sh_sign_data_hiding_used_flag = 0;
    uint32_t sh_ts_residual_coding_disabled_flag = 0;
    uint32_t sh_ts_residual_coding_rice_idx_minus1 = 0;
    uint32_t sh_reverse_last_sig_coeff_flag = 0;
    uint32_t sh_slice_header_extension_length = 0;
    std::vector<uint32_t> sh_slice_header_extension_data_byte;
    uint32_t sh_entry_offset_len_minus1 = 0;
    std::vector<uint32_t> sh_entry_point_offset_minus1;

    // derived values
    std::shared_ptr<struct H266PictureHeaderParser::PictureHeaderState>
        picture_header;
    std::shared_ptr<struct H266PictureHeaderParser::PictureHeaderState> ph;
    std::shared_ptr<struct H266SpsParser::SpsState> sps;
    std::shared_ptr<struct H266PpsParser::PpsState> pps;
    uint32_t CurrSubpicIdx = 0;
    uint32_t NumTilesInPic = 0;
    uint32_t NumSlicesInCurrSubpic = 0;
    std::vector<uint32_t> NumRefEntries;
    std::vector<uint32_t> NumRefIdxActive;
    uint32_t NumCtusInCurrSlice = 0;
    uint32_t NumEntryPoints = 0;
  };

  // Unpack RBSP and parse slice_header state from the supplied buffer.
  static std::unique_ptr<SliceHeaderState> ParseSliceHeader(
      const uint8_t* data, size_t length, uint32_t nal_unit_type,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
  static std::unique_ptr<SliceHeaderState> ParseSliceHeader(
      BitBuffer* bit_buffer, uint32_t nal_unit_type,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace h266nal
