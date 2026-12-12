/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_rtp_fu_parser.h"

#include <stdio.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_nal_unit_parser.h"

namespace h266nal {

// General note: this is based off rfc9328.
// You can find it on this page:
// https://tools.ietf.org/html/rfc9328#section-4.3.3

// Unpack RBSP and parse RTP FU state from the supplied buffer.
std::unique_ptr<H266RtpFuParser::RtpFuState> H266RtpFuParser::ParseRtpFu(
    const uint8_t* data, size_t length,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseRtpFu(&bit_buffer, bitstream_parser_state);
}

std::unique_ptr<H266RtpFuParser::RtpFuState> H266RtpFuParser::ParseRtpFu(
    BitBuffer* bit_buffer,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  // H266 RTP FU pseudo-NAL Unit.
  auto rtp_fu = std::make_unique<RtpFuState>();

  // first read the common header
  rtp_fu->header = H266NalUnitHeaderParser::ParseNalUnitHeader(bit_buffer);
  if (rtp_fu->header == nullptr) {
    return nullptr;
  }

  // read the fu header
  if (!bit_buffer->ReadBits(1, rtp_fu->s_bit)) {
    return nullptr;
  }
  if (!bit_buffer->ReadBits(1, rtp_fu->e_bit)) {
    return nullptr;
  }
  if (!bit_buffer->ReadBits(1, rtp_fu->p_bit)) {
    return nullptr;
  }
  if (!bit_buffer->ReadBits(5, rtp_fu->fu_type)) {
    return nullptr;
  }

  if (rtp_fu->s_bit == 0) {
    // not the start of a fragmented NAL: stop here
    return rtp_fu;
  }

  // start of a fragmented NAL: keep reading
  rtp_fu->nal_unit_payload = H266NalUnitPayloadParser::ParseNalUnitPayload(
      bit_buffer, rtp_fu->fu_type, bitstream_parser_state);
  if (rtp_fu->nal_unit_payload == nullptr) {
    return nullptr;
  }

  return rtp_fu;
}

#ifdef FDUMP_DEFINE
void H266RtpFuParser::RtpFuState::fdump(FILE* outfp, int indent_level,
                                        ParsingOptions parsing_options) const {
  fprintf(outfp, "rtp_fu {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  header->fdump(outfp, indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "s_bit: %i", s_bit);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "e_bit: %i", e_bit);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "p_bit: %i", p_bit);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "fu_type: %i", fu_type);

  if (s_bit == 1) {
    // start of a fragmented NAL: dump payload
    fdump_indent_level(outfp, indent_level);
    nal_unit_payload->fdump(outfp, indent_level, fu_type, parsing_options);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
