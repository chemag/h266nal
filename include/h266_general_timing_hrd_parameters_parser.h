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

// A class for parsing out a general_timing_hrd_parameters() (Section 7.3.5.1)
// from an H266 NALU.
class H266GeneralTimingHrdParametersParser {
 public:
  // The parsed state of the general_timing_hrd_parameters().
  struct GeneralTimingHrdParametersState {
    GeneralTimingHrdParametersState() = default;
    ~GeneralTimingHrdParametersState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    GeneralTimingHrdParametersState(const GeneralTimingHrdParametersState&) =
        delete;
    GeneralTimingHrdParametersState(GeneralTimingHrdParametersState&&) = delete;
    GeneralTimingHrdParametersState& operator=(
        const GeneralTimingHrdParametersState&) = delete;
    GeneralTimingHrdParametersState& operator=(
        GeneralTimingHrdParametersState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t num_units_in_tick = 0;
    uint32_t time_scale = 0;
    uint32_t general_nal_hrd_params_present_flag = 0;
    uint32_t general_vcl_hrd_params_present_flag = 0;
    uint32_t general_same_pic_timing_in_all_ols_flag = 0;
    uint32_t general_du_hrd_params_present_flag = 0;
    uint32_t tick_divisor_minus2 = 0;
    uint32_t bit_rate_scale = 0;
    uint32_t cpb_size_scale = 0;
    uint32_t cpb_size_du_scale = 0;
    uint32_t hrd_cpb_cnt_minus1 = 0;
  };

  // Unpack RBSP and parse general_timing_hrd_parameters state from the supplied
  // buffer.
  static std::unique_ptr<GeneralTimingHrdParametersState>
  ParseGeneralTimingHrdParameters(const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<GeneralTimingHrdParametersState>
  ParseGeneralTimingHrdParameters(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
