/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "h266_common.h"
#include "h266_nal_unit_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out an RTP FU (Fragmentation Units) data.
class H266RtpFuParser {
 public:
  // The parsed state of the RTP FU.
  struct RtpFuState {
    RtpFuState() = default;
    ~RtpFuState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    RtpFuState(const RtpFuState&) = delete;
    RtpFuState(RtpFuState&&) = delete;
    RtpFuState& operator=(const RtpFuState&) = delete;
    RtpFuState& operator=(RtpFuState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // common header
    std::unique_ptr<struct H266NalUnitHeaderParser::NalUnitHeaderState> header;

    // fu header
    uint32_t s_bit = 0;
    uint32_t e_bit = 0;
    // RFC 9328 Section 4.3.3: the P bit marks the last FU of the last VCL
    // NAL unit of a coded picture
    uint32_t p_bit = 0;
    uint32_t fu_type = 0;

    // optional payload
    std::unique_ptr<struct H266NalUnitPayloadParser::NalUnitPayloadState>
        nal_unit_payload;
  };

  // Unpack RBSP and parse RTP FU state from the supplied buffer.
  static std::unique_ptr<RtpFuState> ParseRtpFu(
      const uint8_t* data, size_t length,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
  static std::unique_ptr<RtpFuState> ParseRtpFu(
      BitBuffer* bit_buffer,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace h266nal
