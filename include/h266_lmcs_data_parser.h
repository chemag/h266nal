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

// A class for parsing out a lmcs_data() (Section 7.3.2.19) from an H266 NALU.
class H266LmcsDataParser {
 public:
  // The parsed state of the lmcs_data().
  struct LmcsDataState {
    LmcsDataState() = default;
    ~LmcsDataState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    LmcsDataState(const LmcsDataState&) = delete;
    LmcsDataState(LmcsDataState&&) = delete;
    LmcsDataState& operator=(const LmcsDataState&) = delete;
    LmcsDataState& operator=(LmcsDataState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t aps_chroma_present_flag = 0;

    // contents
    uint32_t lmcs_min_bin_idx = 0;
    uint32_t lmcs_delta_max_bin_idx = 0;
    uint32_t lmcs_delta_cw_prec_minus1 = 0;
    std::vector<uint32_t> lmcs_delta_abs_cw;
    std::vector<uint32_t> lmcs_delta_sign_cw_flag;
    uint32_t lmcs_delta_abs_crs = 0;
    uint32_t lmcs_delta_sign_crs_flag = 0;

    // derived values
    uint32_t LmcsMaxBinIdx = 0;
  };

  // Unpack RBSP and parse lmcs_data state from the supplied buffer.
  static std::unique_ptr<LmcsDataState> ParseLmcsData(
      const uint8_t* data, size_t length,
      uint32_t aps_chroma_present_flag) noexcept;
  static std::unique_ptr<LmcsDataState> ParseLmcsData(
      BitBuffer* bit_buffer, uint32_t aps_chroma_present_flag) noexcept;
};

}  // namespace h266nal
