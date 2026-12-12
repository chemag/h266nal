/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_alf_data_parser.h"
#include "h266_common.h"
#include "h266_lmcs_data_parser.h"
#include "h266_scaling_list_data_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a adaptation_parameter_set_rbsp() (Section 7.3.2.6)
// from an H266 NALU.
class H266ApsParser {
 public:
  // The parsed state of the adaptation_parameter_set_rbsp().
  struct ApsState {
    ApsState() = default;
    ~ApsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ApsState(const ApsState&) = delete;
    ApsState(ApsState&&) = delete;
    ApsState& operator=(const ApsState&) = delete;
    ApsState& operator=(ApsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t aps_params_type = 0;
    uint32_t aps_adaptation_parameter_set_id = 0;
    uint32_t aps_chroma_present_flag = 0;
    std::unique_ptr<struct H266AlfDataParser::AlfDataState> alf_data;
    std::unique_ptr<struct H266LmcsDataParser::LmcsDataState> lmcs_data;
    std::unique_ptr<struct H266ScalingListDataParser::ScalingListDataState>
        scaling_list_data;
    uint32_t aps_extension_flag = 0;
    std::vector<uint32_t> aps_extension_data_flag;
  };

  // Unpack RBSP and parse aps state from the supplied buffer.
  static std::shared_ptr<ApsState> ParseAps(const uint8_t* data,
                                            size_t length) noexcept;
  static std::shared_ptr<ApsState> ParseAps(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
