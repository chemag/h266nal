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

// A class for parsing out a operating_point_information_rbsp()
// (Section 7.3.2.2) from an H266 NALU.
class H266OpiParser {
 public:
  // The parsed state of the operating_point_information_rbsp().
  struct OpiState {
    OpiState() = default;
    ~OpiState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    OpiState(const OpiState&) = delete;
    OpiState(OpiState&&) = delete;
    OpiState& operator=(const OpiState&) = delete;
    OpiState& operator=(OpiState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t opi_ols_info_present_flag = 0;
    uint32_t opi_htid_info_present_flag = 0;
    uint32_t opi_ols_idx = 0;
    uint32_t opi_htid_plus1 = 0;
    uint32_t opi_extension_flag = 0;
    std::vector<uint32_t> opi_extension_data_flag;
  };

  // Unpack RBSP and parse opi state from the supplied buffer.
  static std::unique_ptr<OpiState> ParseOpi(const uint8_t* data,
                                            size_t length) noexcept;
  static std::unique_ptr<OpiState> ParseOpi(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
