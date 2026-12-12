/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_slice_header_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a slice_layer_rbsp() (Section 7.3.2.14) from an H266
// NALU.
class H266SliceLayerParser {
 public:
  // The parsed state of the slice_layer_rbsp().
  struct SliceLayerState {
    SliceLayerState() = default;
    ~SliceLayerState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SliceLayerState(const SliceLayerState&) = delete;
    SliceLayerState(SliceLayerState&&) = delete;
    SliceLayerState& operator=(const SliceLayerState&) = delete;
    SliceLayerState& operator=(SliceLayerState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t nal_unit_type = 0;

    // contents
    std::unique_ptr<struct H266SliceHeaderParser::SliceHeaderState>
        slice_header;
  };

  // Unpack RBSP and parse slice_layer state from the supplied buffer.
  static std::unique_ptr<SliceLayerState> ParseSliceLayer(
      const uint8_t* data, size_t length, uint32_t nal_unit_type,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
  static std::unique_ptr<SliceLayerState> ParseSliceLayer(
      BitBuffer* bit_buffer, uint32_t nal_unit_type,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace h266nal
