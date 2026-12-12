/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_profile_tier_level_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a decoding_capability_information_rbsp()
// (Section 7.3.2.1) from an H266 NALU.
class H266DciParser {
 public:
  // The parsed state of the decoding_capability_information_rbsp().
  struct DciState {
    DciState() = default;
    ~DciState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    DciState(const DciState&) = delete;
    DciState(DciState&&) = delete;
    DciState& operator=(const DciState&) = delete;
    DciState& operator=(DciState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t dci_reserved_zero_4bits = 0;
    uint32_t dci_num_ptls_minus1 = 0;
    std::vector<std::unique_ptr<
        struct H266ProfileTierLevelParser::ProfileTierLevelState>>
        profile_tier_level;
    uint32_t dci_extension_flag = 0;
    std::vector<uint32_t> dci_extension_data_flag;
  };

  // Unpack RBSP and parse dci state from the supplied buffer.
  static std::shared_ptr<DciState> ParseDci(const uint8_t* data,
                                            size_t length) noexcept;
  static std::shared_ptr<DciState> ParseDci(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
