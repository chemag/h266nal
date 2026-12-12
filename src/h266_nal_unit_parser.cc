/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_nal_unit_parser.h"

#include <stdio.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_nal_unit_header_parser.h"
#include "h266_nal_unit_payload_parser.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Parse NAL Unit state from the supplied buffer (unescaped version).
std::unique_ptr<H266NalUnitParser::NalUnitState>
H266NalUnitParser::ParseNalUnitUnescaped(
    const uint8_t* data, size_t length,
    struct H266BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  BitBuffer bit_buffer(data, length);

  return ParseNalUnit(&bit_buffer, bitstream_parser_state, parsing_options);
}

// Unpack RBSP and parse NAL Unit state from the supplied buffer.
std::unique_ptr<H266NalUnitParser::NalUnitState>
H266NalUnitParser::ParseNalUnit(
    const uint8_t* data, size_t length,
    struct H266BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());

  return ParseNalUnit(&bit_buffer, bitstream_parser_state, parsing_options);
}

std::unique_ptr<H266NalUnitParser::NalUnitState>
H266NalUnitParser::ParseNalUnit(
    BitBuffer* bit_buffer,
    struct H266BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  // H266 NAL Unit (nal_unit()) parser.
  // Section 7.3.1.1 ("General NAL unit syntax") of the H.266
  // standard for a complete description.
  auto nal_unit = std::make_unique<NalUnitState>();

  // need to calculate the checksum before parsing the bit buffer
  if (parsing_options.add_checksum) {
    // set the checksum
    nal_unit->checksum = NaluChecksum::GetNaluChecksum(bit_buffer);
  }

  // nal_unit_header()
  nal_unit->nal_unit_header =
      H266NalUnitHeaderParser::ParseNalUnitHeader(bit_buffer);
  if (nal_unit->nal_unit_header == nullptr) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: cannot ParseNalUnitHeader in nal unit\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // nal_unit_payload()
  nal_unit->nal_unit_payload = H266NalUnitPayloadParser::ParseNalUnitPayload(
      bit_buffer, nal_unit->nal_unit_header->nal_unit_type,
      bitstream_parser_state);
  if (nal_unit->nal_unit_payload == nullptr) {
    return nullptr;
  }

  // update the parsed length
  nal_unit->parsed_length = get_current_offset(bit_buffer);

  return nal_unit;
}

#ifdef FDUMP_DEFINE
void H266NalUnitParser::NalUnitState::fdump(
    FILE* outfp, int indent_level, ParsingOptions parsing_options) const {
  fprintf(outfp, "nal_unit {");
  indent_level = indent_level_incr(indent_level);

  // nal unit offset (starting at NAL unit header)
  if (parsing_options.add_offset) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "offset: 0x%08zx", offset);
  }

  // nal unit length (starting at NAL unit header)
  if (parsing_options.add_length) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "length: %zu", length);
  }

  // nal unit parsed length (starting at NAL unit header)
  if (parsing_options.add_parsed_length) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "parsed_length: %zu", parsed_length);
  }

  // nal unit checksum
  // note that the checksum is only calculated when the NAL unit was parsed
  // with add_checksum set, which may not be the case here
  if (parsing_options.add_checksum && checksum) {
    fdump_indent_level(outfp, indent_level);
    char checksum_printable[64] = {};
    checksum->fdump(checksum_printable, 64);
    fprintf(outfp, "checksum: 0x%s", checksum_printable);
  }

  // header
  fdump_indent_level(outfp, indent_level);
  nal_unit_header->fdump(outfp, indent_level);

  // payload
  fdump_indent_level(outfp, indent_level);
  nal_unit_payload->fdump(outfp, indent_level, nal_unit_header->nal_unit_type,
                          parsing_options);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
