/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_aud_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse aud state from the supplied buffer.
std::unique_ptr<H266AudParser::AudState> H266AudParser::ParseAud(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseAud(&bit_buffer);
}

std::unique_ptr<H266AudParser::AudState> H266AudParser::ParseAud(
    BitBuffer* bit_buffer) noexcept {
  // H266 access_unit_delimiter_rbsp() parser.
  // Section 7.3.2.10 ("AU delimiter RBSP syntax") of the H.266
  // standard for a complete description.
  auto aud = std::make_unique<AudState>();

  // aud_irap_or_gdr_flag  u(1)
  if (!bit_buffer->ReadBits(1, aud->aud_irap_or_gdr_flag)) {
    return nullptr;
  }

  // aud_pic_type  u(3)
  if (!bit_buffer->ReadBits(3, aud->aud_pic_type)) {
    return nullptr;
  }
  rbsp_trailing_bits(bit_buffer);

  return aud;
}

#ifdef FDUMP_DEFINE
void H266AudParser::AudState::fdump(FILE* outfp, int indent_level) const {
  fprintf(outfp, "aud {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "aud_irap_or_gdr_flag: %u", aud_irap_or_gdr_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "aud_pic_type: %u", aud_pic_type);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
