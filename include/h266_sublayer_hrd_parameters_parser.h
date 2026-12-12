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

// A class for parsing out a sublayer_hrd_parameters() (Section 7.3.5.3) from an
// H266 NALU.
class H266SublayerHrdParametersParser {
 public:
  // The parsed state of the sublayer_hrd_parameters().
  struct SublayerHrdParametersState {
    SublayerHrdParametersState() = default;
    ~SublayerHrdParametersState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SublayerHrdParametersState(const SublayerHrdParametersState&) = delete;
    SublayerHrdParametersState(SublayerHrdParametersState&&) = delete;
    SublayerHrdParametersState& operator=(const SublayerHrdParametersState&) =
        delete;
    SublayerHrdParametersState& operator=(SublayerHrdParametersState&&) =
        delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t subLayerId = 0;
    uint32_t hrd_cpb_cnt_minus1 = 0;
    uint32_t general_du_hrd_params_present_flag = 0;

    // contents
    std::vector<uint32_t> bit_rate_value_minus1;
    std::vector<uint32_t> cpb_size_value_minus1;
    std::vector<uint32_t> cpb_size_du_value_minus1;
    std::vector<uint32_t> bit_rate_du_value_minus1;
    std::vector<uint32_t> cbr_flag;
  };

  // Unpack RBSP and parse sublayer_hrd_parameters state from the supplied
  // buffer.
  static std::unique_ptr<SublayerHrdParametersState> ParseSublayerHrdParameters(
      const uint8_t* data, size_t length, uint32_t subLayerId,
      uint32_t hrd_cpb_cnt_minus1,
      uint32_t general_du_hrd_params_present_flag) noexcept;
  static std::unique_ptr<SublayerHrdParametersState> ParseSublayerHrdParameters(
      BitBuffer* bit_buffer, uint32_t subLayerId, uint32_t hrd_cpb_cnt_minus1,
      uint32_t general_du_hrd_params_present_flag) noexcept;
};

}  // namespace h266nal
