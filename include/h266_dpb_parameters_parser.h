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

// A class for parsing out a dpb_parameters() (Section 7.3.4) from an H266 NALU.
class H266DpbParametersParser {
 public:
  // The parsed state of the dpb_parameters().
  struct DpbParametersState {
    DpbParametersState() = default;
    ~DpbParametersState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    DpbParametersState(const DpbParametersState&) = delete;
    DpbParametersState(DpbParametersState&&) = delete;
    DpbParametersState& operator=(const DpbParametersState&) = delete;
    DpbParametersState& operator=(DpbParametersState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t MaxSubLayersMinus1 = 0;
    uint32_t subLayerInfoFlag = 0;

    // contents
    std::vector<uint32_t> dpb_max_dec_pic_buffering_minus1;
    std::vector<uint32_t> dpb_max_num_reorder_pics;
    std::vector<uint32_t> dpb_max_latency_increase_plus1;
  };

  // Unpack RBSP and parse dpb_parameters state from the supplied buffer.
  static std::unique_ptr<DpbParametersState> ParseDpbParameters(
      const uint8_t* data, size_t length, uint32_t MaxSubLayersMinus1,
      uint32_t subLayerInfoFlag) noexcept;
  static std::unique_ptr<DpbParametersState> ParseDpbParameters(
      BitBuffer* bit_buffer, uint32_t MaxSubLayersMinus1,
      uint32_t subLayerInfoFlag) noexcept;
};

}  // namespace h266nal
