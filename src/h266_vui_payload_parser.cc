/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_vui_payload_parser.h"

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

// Unpack RBSP and parse vui_payload state from the supplied buffer.
std::unique_ptr<H266VuiPayloadParser::VuiPayloadState>
H266VuiPayloadParser::ParseVuiPayload(const uint8_t* data, size_t length,
                                      uint32_t payloadSize) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseVuiPayload(&bit_buffer, payloadSize);
}

std::unique_ptr<H266VuiPayloadParser::VuiPayloadState>
H266VuiPayloadParser::ParseVuiPayload(BitBuffer* bit_buffer,
                                      uint32_t payloadSize) noexcept {
  uint32_t bits_tmp;

  // H266 vui_payload() parser.
  // Section 7.3.2.21 ("VUI payload syntax") of the H.266
  // standard for a complete description.
  auto vui_payload = std::make_unique<VuiPayloadState>();

  // store input values
  vui_payload->payloadSize = payloadSize;
  size_t start_byte_offset = 0;
  size_t start_bit_offset = 0;
  bit_buffer->GetCurrentOffset(&start_byte_offset, &start_bit_offset);
  const uint64_t payload_bits =
      8 * static_cast<uint64_t>(vui_payload->payloadSize);
  if (bit_buffer->RemainingBitCount() < payload_bits) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "error: vui_payload() size (%" PRIu32
            " bytes) larger than the buffer\n",
            vui_payload->payloadSize);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  const uint64_t end_remaining_bits =
      bit_buffer->RemainingBitCount() - payload_bits;

  // vui_parameters()
  vui_payload->vui_parameters =
      H266VuiParametersParser::ParseVuiParameters(bit_buffer);
  if (vui_payload->vui_parameters == nullptr) {
    return nullptr;
  }

  // more_data_in_payload(): the payload is longer than vui_parameters(). The
  // rest is the (optional) vui_reserved_payload_extension_data, then
  // vui_payload_bit_equal_to_one, then vui_payload_bit_equal_to_zero bits
  // up to the end of the payload: the last bit equal to 1 in the payload is
  // vui_payload_bit_equal_to_one (payload_extension_present(), Section
  // 7.4.3.21).
  if (bit_buffer->RemainingBitCount() < end_remaining_bits) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: vui_parameters() longer than vui_payload()\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  const uint64_t left_bits =
      bit_buffer->RemainingBitCount() - end_remaining_bits;
  if (left_bits > 0) {
    std::vector<uint32_t> bits;
    for (uint64_t i = 0; i < left_bits; i++) {
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      bits.push_back(bits_tmp);
    }
    size_t last_one = bits.size();
    for (size_t i = bits.size(); i > 0; i--) {
      if (bits[i - 1] == 1) {
        last_one = i - 1;
        break;
      }
    }
    if (last_one == bits.size()) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: no vui_payload_bit_equal_to_one\n");
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    // vui_reserved_payload_extension_data  u(v)
    vui_payload->vui_reserved_payload_extension_data_length =
        static_cast<uint32_t>(last_one);
  }

  return vui_payload;
}

#ifdef FDUMP_DEFINE
void H266VuiPayloadParser::VuiPayloadState::fdump(FILE* outfp,
                                                  int indent_level) const {
  fprintf(outfp, "vui_payload {");
  indent_level = indent_level_incr(indent_level);

  if (vui_parameters) {
    fdump_indent_level(outfp, indent_level);
    vui_parameters->fdump(outfp, indent_level);
  }
  if (vui_reserved_payload_extension_data_length > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vui_reserved_payload_extension_data_length: %u",
            vui_reserved_payload_extension_data_length);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
