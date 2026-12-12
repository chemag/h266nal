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

// A class for parsing out a pred_weight_table() (Section 7.3.8) from an H266
// NALU.
class H266PredWeightTableParser {
 public:
  // The parsed state of the pred_weight_table().
  struct PredWeightTableState {
    PredWeightTableState() = default;
    ~PredWeightTableState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    PredWeightTableState(const PredWeightTableState&) = delete;
    PredWeightTableState(PredWeightTableState&&) = delete;
    PredWeightTableState& operator=(const PredWeightTableState&) = delete;
    PredWeightTableState& operator=(PredWeightTableState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t sps_chroma_format_idc = 0;
    uint32_t pps_weighted_bipred_flag = 0;
    uint32_t pps_wp_info_in_ph_flag = 0;
    uint32_t num_ref_entries_l0 = 0;
    uint32_t num_ref_entries_l1 = 0;
    uint32_t NumRefIdxActive_l0 = 0;
    uint32_t NumRefIdxActive_l1 = 0;

    // contents
    uint32_t luma_log2_weight_denom = 0;
    int32_t delta_chroma_log2_weight_denom = 0;
    uint32_t num_l0_weights = 0;
    std::vector<uint32_t> luma_weight_l0_flag;
    std::vector<uint32_t> chroma_weight_l0_flag;
    std::vector<int32_t> delta_luma_weight_l0;
    std::vector<int32_t> luma_offset_l0;
    std::vector<std::vector<int32_t>> delta_chroma_weight_l0;
    std::vector<std::vector<int32_t>> delta_chroma_offset_l0;
    uint32_t num_l1_weights = 0;
    std::vector<uint32_t> luma_weight_l1_flag;
    std::vector<uint32_t> chroma_weight_l1_flag;
    std::vector<int32_t> delta_luma_weight_l1;
    std::vector<int32_t> luma_offset_l1;
    std::vector<std::vector<int32_t>> delta_chroma_weight_l1;
    std::vector<std::vector<int32_t>> delta_chroma_offset_l1;

    // derived values
    uint32_t NumWeightsL0 = 0;
    uint32_t NumWeightsL1 = 0;
  };

  // Unpack RBSP and parse pred_weight_table state from the supplied buffer.
  static std::unique_ptr<PredWeightTableState> ParsePredWeightTable(
      const uint8_t* data, size_t length, uint32_t sps_chroma_format_idc,
      uint32_t pps_weighted_bipred_flag, uint32_t pps_wp_info_in_ph_flag,
      uint32_t num_ref_entries_l0, uint32_t num_ref_entries_l1,
      uint32_t NumRefIdxActive_l0, uint32_t NumRefIdxActive_l1) noexcept;
  static std::unique_ptr<PredWeightTableState> ParsePredWeightTable(
      BitBuffer* bit_buffer, uint32_t sps_chroma_format_idc,
      uint32_t pps_weighted_bipred_flag, uint32_t pps_wp_info_in_ph_flag,
      uint32_t num_ref_entries_l0, uint32_t num_ref_entries_l1,
      uint32_t NumRefIdxActive_l0, uint32_t NumRefIdxActive_l1) noexcept;
};

}  // namespace h266nal
