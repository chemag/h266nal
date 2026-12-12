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

// A class for parsing out a sps_range_extension() (Section 7.3.2.22) from an
// H266 NALU.
class H266SpsRangeExtensionParser {
 public:
  // The parsed state of the sps_range_extension().
  struct SpsRangeExtensionState {
    SpsRangeExtensionState() = default;
    ~SpsRangeExtensionState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SpsRangeExtensionState(const SpsRangeExtensionState&) = delete;
    SpsRangeExtensionState(SpsRangeExtensionState&&) = delete;
    SpsRangeExtensionState& operator=(const SpsRangeExtensionState&) = delete;
    SpsRangeExtensionState& operator=(SpsRangeExtensionState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t sps_transform_skip_enabled_flag = 0;

    // contents
    uint32_t sps_extended_precision_flag = 0;
    uint32_t sps_ts_residual_coding_rice_present_in_sh_flag = 0;
    uint32_t sps_rrc_rice_extension_flag = 0;
    uint32_t sps_persistent_rice_adaptation_enabled_flag = 0;
    uint32_t sps_reverse_last_sig_coeff_enabled_flag = 0;
  };

  // Unpack RBSP and parse sps_range_extension state from the supplied buffer.
  static std::unique_ptr<SpsRangeExtensionState> ParseSpsRangeExtension(
      const uint8_t* data, size_t length,
      uint32_t sps_transform_skip_enabled_flag) noexcept;
  static std::unique_ptr<SpsRangeExtensionState> ParseSpsRangeExtension(
      BitBuffer* bit_buffer, uint32_t sps_transform_skip_enabled_flag) noexcept;
};

}  // namespace h266nal
