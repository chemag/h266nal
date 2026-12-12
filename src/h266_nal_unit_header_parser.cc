/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_nal_unit_header_parser.h"

#include <stdio.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse NAL Unit header state from the supplied buffer.
std::unique_ptr<H266NalUnitHeaderParser::NalUnitHeaderState>
H266NalUnitHeaderParser::ParseNalUnitHeader(const uint8_t* data,
                                            size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());

  return ParseNalUnitHeader(&bit_buffer);
}

bool H266NalUnitHeaderParser::GetNalUnitType(const uint8_t* data,
                                             const size_t length,
                                             NalUnitType& naluType) noexcept {
  BitBuffer bitBuffer(data, length);
  auto naluHeader = ParseNalUnitHeader(&bitBuffer);
  if (!naluHeader) {
    return false;
  }
  naluType = static_cast<NalUnitType>(naluHeader->nal_unit_type);
  return true;
}

std::unique_ptr<H266NalUnitHeaderParser::NalUnitHeaderState>
H266NalUnitHeaderParser::ParseNalUnitHeader(BitBuffer* bit_buffer) noexcept {
  // H266 NAL Unit Header (nal_unit_header()) parser.
  // Section 7.3.1.2 ("NAL unit header syntax") of the H.266
  // standard for a complete description.
  auto nal_unit_header = std::make_unique<NalUnitHeaderState>();

  // forbidden_zero_bit  f(1)
  if (!bit_buffer->ReadBits(1, nal_unit_header->forbidden_zero_bit)) {
    return nullptr;
  }

  // nuh_reserved_zero_bit  u(1)
  if (!bit_buffer->ReadBits(1, nal_unit_header->nuh_reserved_zero_bit)) {
    return nullptr;
  }

  // nuh_layer_id  u(6)
  if (!bit_buffer->ReadBits(6, nal_unit_header->nuh_layer_id)) {
    return nullptr;
  }

  // nal_unit_type  u(5)
  if (!bit_buffer->ReadBits(5, nal_unit_header->nal_unit_type)) {
    return nullptr;
  }

  // nuh_temporal_id_plus1  u(3)
  if (!bit_buffer->ReadBits(3, nal_unit_header->nuh_temporal_id_plus1)) {
    return nullptr;
  }
  // Section 7.4.2.2: "The value of nuh_temporal_id_plus1 shall not be equal
  // to 0."
  if (nal_unit_header->nuh_temporal_id_plus1 == 0) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: invalid nuh_temporal_id_plus1: 0\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  return nal_unit_header;
}

#ifdef FDUMP_DEFINE
void H266NalUnitHeaderParser::NalUnitHeaderState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "nal_unit_header {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "forbidden_zero_bit: %i", forbidden_zero_bit);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "nuh_reserved_zero_bit: %i", nuh_reserved_zero_bit);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "nuh_layer_id: %i", nuh_layer_id);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "nal_unit_type: %i", nal_unit_type);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "nuh_temporal_id_plus1: %i", nuh_temporal_id_plus1);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
