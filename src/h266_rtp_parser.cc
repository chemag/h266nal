/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_rtp_parser.h"

#include <stdio.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_nal_unit_parser.h"

namespace h266nal {

// General note: this is based off rfc9328.
// You can find it on this page:
// https://tools.ietf.org/html/rfc9328#section-4.3

// Unpack RBSP and parse RTP NAL Unit state from the supplied buffer.
std::unique_ptr<H266RtpParser::RtpState> H266RtpParser::ParseRtp(
    const uint8_t* data, size_t length,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  // an AP is not unpacked as a whole (see H266RtpApParser::ParseRtpAp())
  NalUnitType nal_unit_type;
  if (H266NalUnitHeaderParser::GetNalUnitType(data, length, nal_unit_type) &&
      nal_unit_type == AP) {
    BitBuffer bit_buffer(data, length);
    return ParseRtp(&bit_buffer, bitstream_parser_state);
  }
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseRtp(&bit_buffer, bitstream_parser_state);
}

std::unique_ptr<H266RtpParser::RtpState> H266RtpParser::ParseRtp(
    BitBuffer* bit_buffer,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  // H266 RTP NAL Unit pseudo-NAL Unit.
  auto rtp = std::make_unique<RtpState>();

  // peek a pseudo-nal_unit_header
  rtp->nal_unit_header =
      H266NalUnitHeaderParser::ParseNalUnitHeader(bit_buffer);
  if (rtp->nal_unit_header == nullptr) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: cannot ParseNalUnitHeader in rtp packet\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  bit_buffer->Seek(0, 0);

  if (rtp->nal_unit_header->nal_unit_type <= RSV_NVCL_27) {
    // rtp_single()
    rtp->rtp_single =
        H266RtpSingleParser::ParseRtpSingle(bit_buffer, bitstream_parser_state);
    if (rtp->rtp_single == nullptr) {
      return nullptr;
    }

  } else if (rtp->nal_unit_header->nal_unit_type == AP) {
    // rtp_ap()
    rtp->rtp_ap =
        H266RtpApParser::ParseRtpAp(bit_buffer, bitstream_parser_state);
    if (rtp->rtp_ap == nullptr) {
      return nullptr;
    }

  } else if (rtp->nal_unit_header->nal_unit_type == FU) {
    // rtp_fu()
    rtp->rtp_fu =
        H266RtpFuParser::ParseRtpFu(bit_buffer, bitstream_parser_state);
    if (rtp->rtp_fu == nullptr) {
      return nullptr;
    }
  }

  return rtp;
}

#ifdef FDUMP_DEFINE
void H266RtpParser::RtpState::fdump(FILE* outfp, int indent_level,
                                    ParsingOptions parsing_options) const {
  fprintf(outfp, "rtp {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  nal_unit_header->fdump(outfp, indent_level);

  if (nal_unit_header->nal_unit_type <= RSV_NVCL_27) {
    // rtp_single()
    rtp_single->fdump(outfp, indent_level, parsing_options);
  } else if (nal_unit_header->nal_unit_type == AP) {
    // rtp_ap()
    rtp_ap->fdump(outfp, indent_level, parsing_options);
  } else if (nal_unit_header->nal_unit_type == FU) {
    // rtp_fu()
    rtp_fu->fdump(outfp, indent_level, parsing_options);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
