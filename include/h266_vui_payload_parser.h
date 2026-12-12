/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_vui_parameters_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a vui_payload() (Section 7.3.2.21) from an H266 NALU.
class H266VuiPayloadParser {
 public:
  // The parsed state of the vui_payload().
  struct VuiPayloadState {
    VuiPayloadState() = default;
    ~VuiPayloadState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    VuiPayloadState(const VuiPayloadState&) = delete;
    VuiPayloadState(VuiPayloadState&&) = delete;
    VuiPayloadState& operator=(const VuiPayloadState&) = delete;
    VuiPayloadState& operator=(VuiPayloadState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t payloadSize = 0;

    // contents
    std::unique_ptr<struct H266VuiParametersParser::VuiParametersState>
        vui_parameters;

    // derived values
    uint32_t vui_reserved_payload_extension_data_length = 0;
  };

  // Unpack RBSP and parse vui_payload state from the supplied buffer.
  static std::unique_ptr<VuiPayloadState> ParseVuiPayload(
      const uint8_t* data, size_t length, uint32_t payloadSize) noexcept;
  static std::unique_ptr<VuiPayloadState> ParseVuiPayload(
      BitBuffer* bit_buffer, uint32_t payloadSize) noexcept;
};

}  // namespace h266nal
