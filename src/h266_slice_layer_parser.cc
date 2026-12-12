/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_slice_layer_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse slice_layer state from the supplied buffer.
std::unique_ptr<H266SliceLayerParser::SliceLayerState>
H266SliceLayerParser::ParseSliceLayer(
    const uint8_t* data, size_t length, uint32_t nal_unit_type,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseSliceLayer(&bit_buffer, nal_unit_type, bitstream_parser_state);
}

std::unique_ptr<H266SliceLayerParser::SliceLayerState>
H266SliceLayerParser::ParseSliceLayer(
    BitBuffer* bit_buffer, uint32_t nal_unit_type,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  // H266 slice_layer_rbsp() parser.
  // Section 7.3.2.14 ("Slice layer RBSP syntax") of the H.266
  // standard for a complete description.
  auto slice_layer = std::make_unique<SliceLayerState>();

  // store input values
  slice_layer->nal_unit_type = nal_unit_type;

  // slice_header()
  slice_layer->slice_header = H266SliceHeaderParser::ParseSliceHeader(
      bit_buffer, slice_layer->nal_unit_type, bitstream_parser_state);
  if (slice_layer->slice_header == nullptr) {
    return nullptr;
  }

  // slice_data() and rbsp_slice_trailing_bits() are not parsed

  return slice_layer;
}

#ifdef FDUMP_DEFINE
void H266SliceLayerParser::SliceLayerState::fdump(FILE* outfp,
                                                  int indent_level) const {
  fprintf(outfp, "slice_layer {");
  indent_level = indent_level_incr(indent_level);

  if (slice_header) {
    fdump_indent_level(outfp, indent_level);
    slice_header->fdump(outfp, indent_level);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
