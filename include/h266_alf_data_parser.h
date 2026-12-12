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

// A class for parsing out a alf_data() (Section 7.3.2.18) from an H266 NALU.
class H266AlfDataParser {
 public:
  // Section 7.4.3.18: NumAlfFilters
  const static uint32_t kNumAlfFilters = 25;

  // The parsed state of the alf_data().
  struct AlfDataState {
    AlfDataState() = default;
    ~AlfDataState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    AlfDataState(const AlfDataState&) = delete;
    AlfDataState(AlfDataState&&) = delete;
    AlfDataState& operator=(const AlfDataState&) = delete;
    AlfDataState& operator=(AlfDataState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t aps_chroma_present_flag = 0;

    // contents
    uint32_t alf_luma_filter_signal_flag = 0;
    uint32_t alf_chroma_filter_signal_flag = 0;
    uint32_t alf_cc_cb_filter_signal_flag = 0;
    uint32_t alf_cc_cr_filter_signal_flag = 0;
    uint32_t alf_luma_clip_flag = 0;
    uint32_t alf_luma_num_filters_signalled_minus1 = 0;
    std::vector<uint32_t> alf_luma_coeff_delta_idx;
    std::vector<std::vector<uint32_t>> alf_luma_coeff_abs;
    std::vector<std::vector<uint32_t>> alf_luma_coeff_sign;
    std::vector<std::vector<uint32_t>> alf_luma_clip_idx;
    uint32_t alf_chroma_clip_flag = 0;
    uint32_t alf_chroma_num_alt_filters_minus1 = 0;
    std::vector<std::vector<uint32_t>> alf_chroma_coeff_abs;
    std::vector<std::vector<uint32_t>> alf_chroma_coeff_sign;
    std::vector<std::vector<uint32_t>> alf_chroma_clip_idx;
    uint32_t alf_cc_cb_filters_signalled_minus1 = 0;
    std::vector<std::vector<uint32_t>> alf_cc_cb_mapped_coeff_abs;
    std::vector<std::vector<uint32_t>> alf_cc_cb_coeff_sign;
    uint32_t alf_cc_cr_filters_signalled_minus1 = 0;
    std::vector<std::vector<uint32_t>> alf_cc_cr_mapped_coeff_abs;
    std::vector<std::vector<uint32_t>> alf_cc_cr_coeff_sign;
  };

  // Unpack RBSP and parse alf_data state from the supplied buffer.
  static std::unique_ptr<AlfDataState> ParseAlfData(
      const uint8_t* data, size_t length,
      uint32_t aps_chroma_present_flag) noexcept;
  static std::unique_ptr<AlfDataState> ParseAlfData(
      BitBuffer* bit_buffer, uint32_t aps_chroma_present_flag) noexcept;
};

}  // namespace h266nal
