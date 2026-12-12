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

// A class for parsing out a ref_pic_list_struct() (Section 7.3.10) from an H266
// NALU.
class H266RefPicListStructParser {
 public:
  // The parsed state of the ref_pic_list_struct().
  struct RefPicListStructState {
    RefPicListStructState() = default;
    ~RefPicListStructState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    RefPicListStructState(const RefPicListStructState&) = delete;
    RefPicListStructState(RefPicListStructState&&) = delete;
    RefPicListStructState& operator=(const RefPicListStructState&) = delete;
    RefPicListStructState& operator=(RefPicListStructState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t listIdx = 0;
    uint32_t rplsIdx = 0;
    uint32_t sps_num_ref_pic_lists = 0;
    uint32_t sps_long_term_ref_pics_flag = 0;
    uint32_t sps_inter_layer_prediction_enabled_flag = 0;
    uint32_t sps_weighted_pred_flag = 0;
    uint32_t sps_weighted_bipred_flag = 0;
    uint32_t sps_log2_max_pic_order_cnt_lsb_minus4 = 0;

    // contents
    uint32_t num_ref_entries = 0;
    uint32_t ltrp_in_header_flag = 0;
    std::vector<uint32_t> inter_layer_ref_pic_flag;
    std::vector<uint32_t> st_ref_pic_flag;
    std::vector<uint32_t> abs_delta_poc_st;
    std::vector<uint32_t> strp_entry_sign_flag;
    std::vector<uint32_t> rpls_poc_lsb_lt;
    std::vector<uint32_t> ilrp_idx;

    // derived values
    std::vector<uint32_t> InterLayerRefPicFlag;
    std::vector<uint32_t> StRefPicFlag;
    std::vector<int32_t> AbsDeltaPocSt;
    uint32_t NumLtrpEntries = 0;
  };

  // Unpack RBSP and parse ref_pic_list_struct state from the supplied buffer.
  static std::unique_ptr<RefPicListStructState> ParseRefPicListStruct(
      const uint8_t* data, size_t length, uint32_t listIdx, uint32_t rplsIdx,
      uint32_t sps_num_ref_pic_lists, uint32_t sps_long_term_ref_pics_flag,
      uint32_t sps_inter_layer_prediction_enabled_flag,
      uint32_t sps_weighted_pred_flag, uint32_t sps_weighted_bipred_flag,
      uint32_t sps_log2_max_pic_order_cnt_lsb_minus4) noexcept;
  static std::unique_ptr<RefPicListStructState> ParseRefPicListStruct(
      BitBuffer* bit_buffer, uint32_t listIdx, uint32_t rplsIdx,
      uint32_t sps_num_ref_pic_lists, uint32_t sps_long_term_ref_pics_flag,
      uint32_t sps_inter_layer_prediction_enabled_flag,
      uint32_t sps_weighted_pred_flag, uint32_t sps_weighted_bipred_flag,
      uint32_t sps_log2_max_pic_order_cnt_lsb_minus4) noexcept;
};

}  // namespace h266nal
