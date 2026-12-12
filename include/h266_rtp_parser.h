/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "h266_common.h"
#include "h266_rtp_ap_parser.h"
#include "h266_rtp_fu_parser.h"
#include "h266_rtp_single_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out an RTP NAL Unit data.
class H266RtpParser {
 public:
  // The parsed state of the RTP NAL Unit.
  struct RtpState {
    RtpState() = default;
    ~RtpState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    RtpState(const RtpState&) = delete;
    RtpState(RtpState&&) = delete;
    RtpState& operator=(const RtpState&) = delete;
    RtpState& operator=(RtpState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    std::unique_ptr<struct H266NalUnitHeaderParser::NalUnitHeaderState>
        nal_unit_header;
    std::unique_ptr<struct H266RtpSingleParser::RtpSingleState> rtp_single;
    std::unique_ptr<struct H266RtpApParser::RtpApState> rtp_ap;
    std::unique_ptr<struct H266RtpFuParser::RtpFuState> rtp_fu;
  };

  // Unpack RBSP and parse RTP NAL Unit state from the supplied buffer.
  static std::unique_ptr<RtpState> ParseRtp(
      const uint8_t* data, size_t length,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
  static std::unique_ptr<RtpState> ParseRtp(
      BitBuffer* bit_buffer,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace h266nal
