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

// A class for parsing out a scaling_list_data() (Section 7.3.2.20) from an H266
// NALU.
class H266ScalingListDataParser {
 public:
  // The parsed state of the scaling_list_data().
  struct ScalingListDataState {
    ScalingListDataState() = default;
    ~ScalingListDataState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ScalingListDataState(const ScalingListDataState&) = delete;
    ScalingListDataState(ScalingListDataState&&) = delete;
    ScalingListDataState& operator=(const ScalingListDataState&) = delete;
    ScalingListDataState& operator=(ScalingListDataState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t aps_chroma_present_flag = 0;

    // contents
    std::vector<uint32_t> scaling_list_copy_mode_flag;
    std::vector<uint32_t> scaling_list_pred_mode_flag;
    std::vector<uint32_t> scaling_list_pred_id_delta;
    std::vector<int32_t> scaling_list_dc_coef;
    std::vector<std::vector<int32_t>> scaling_list_delta_coef;
  };

  // Unpack RBSP and parse scaling_list_data state from the supplied buffer.
  static std::unique_ptr<ScalingListDataState> ParseScalingListData(
      const uint8_t* data, size_t length,
      uint32_t aps_chroma_present_flag) noexcept;
  static std::unique_ptr<ScalingListDataState> ParseScalingListData(
      BitBuffer* bit_buffer, uint32_t aps_chroma_present_flag) noexcept;
};

}  // namespace h266nal
