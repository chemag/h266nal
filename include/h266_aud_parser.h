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

// A class for parsing out a access_unit_delimiter_rbsp() (Section 7.3.2.10)
// from an H266 NALU.
class H266AudParser {
 public:
  // The parsed state of the access_unit_delimiter_rbsp().
  struct AudState {
    AudState() = default;
    ~AudState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    AudState(const AudState&) = delete;
    AudState(AudState&&) = delete;
    AudState& operator=(const AudState&) = delete;
    AudState& operator=(AudState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t aud_irap_or_gdr_flag = 0;
    uint32_t aud_pic_type = 0;
  };

  // Unpack RBSP and parse aud state from the supplied buffer.
  static std::unique_ptr<AudState> ParseAud(const uint8_t* data,
                                            size_t length) noexcept;
  static std::unique_ptr<AudState> ParseAud(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
