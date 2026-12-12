/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_sublayer_hrd_parameters_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a ols_timing_hrd_parameters() (Section 7.3.5.2) from
// an H266 NALU.
class H266OlsTimingHrdParametersParser {
 public:
  // The parsed state of the ols_timing_hrd_parameters().
  struct OlsTimingHrdParametersState {
    OlsTimingHrdParametersState() = default;
    ~OlsTimingHrdParametersState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    OlsTimingHrdParametersState(const OlsTimingHrdParametersState&) = delete;
    OlsTimingHrdParametersState(OlsTimingHrdParametersState&&) = delete;
    OlsTimingHrdParametersState& operator=(const OlsTimingHrdParametersState&) =
        delete;
    OlsTimingHrdParametersState& operator=(OlsTimingHrdParametersState&&) =
        delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t firstSubLayer = 0;
    uint32_t MaxSubLayersVal = 0;
    uint32_t general_nal_hrd_params_present_flag = 0;
    uint32_t general_vcl_hrd_params_present_flag = 0;
    uint32_t general_du_hrd_params_present_flag = 0;
    uint32_t hrd_cpb_cnt_minus1 = 0;

    // contents
    std::vector<uint32_t> fixed_pic_rate_general_flag;
    std::vector<uint32_t> fixed_pic_rate_within_cvs_flag;
    std::vector<uint32_t> elemental_duration_in_tc_minus1;
    std::vector<uint32_t> low_delay_hrd_flag;
    std::vector<std::unique_ptr<
        struct H266SublayerHrdParametersParser::SublayerHrdParametersState>>
        sublayer_hrd_parameters;
  };

  // Unpack RBSP and parse ols_timing_hrd_parameters state from the supplied
  // buffer.
  static std::unique_ptr<OlsTimingHrdParametersState>
  ParseOlsTimingHrdParameters(const uint8_t* data, size_t length,
                              uint32_t firstSubLayer, uint32_t MaxSubLayersVal,
                              uint32_t general_nal_hrd_params_present_flag,
                              uint32_t general_vcl_hrd_params_present_flag,
                              uint32_t general_du_hrd_params_present_flag,
                              uint32_t hrd_cpb_cnt_minus1) noexcept;
  static std::unique_ptr<OlsTimingHrdParametersState>
  ParseOlsTimingHrdParameters(BitBuffer* bit_buffer, uint32_t firstSubLayer,
                              uint32_t MaxSubLayersVal,
                              uint32_t general_nal_hrd_params_present_flag,
                              uint32_t general_vcl_hrd_params_present_flag,
                              uint32_t general_du_hrd_params_present_flag,
                              uint32_t hrd_cpb_cnt_minus1) noexcept;
};

}  // namespace h266nal
