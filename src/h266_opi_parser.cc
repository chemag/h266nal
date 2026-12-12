/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_opi_parser.h"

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

// Unpack RBSP and parse opi state from the supplied buffer.
std::unique_ptr<H266OpiParser::OpiState> H266OpiParser::ParseOpi(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseOpi(&bit_buffer);
}

std::unique_ptr<H266OpiParser::OpiState> H266OpiParser::ParseOpi(
    BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;

  // H266 operating_point_information_rbsp() parser.
  // Section 7.3.2.2 ("Operating point information RBSP syntax") of the H.266
  // standard for a complete description.
  auto opi = std::make_unique<OpiState>();

  // opi_ols_info_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, opi->opi_ols_info_present_flag)) {
    return nullptr;
  }

  // opi_htid_info_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, opi->opi_htid_info_present_flag)) {
    return nullptr;
  }
  if (opi->opi_ols_info_present_flag) {
    // opi_ols_idx  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(opi->opi_ols_idx)) {
      return nullptr;
    }
  }
  if (opi->opi_htid_info_present_flag) {
    // opi_htid_plus1  u(3)
    if (!bit_buffer->ReadBits(3, opi->opi_htid_plus1)) {
      return nullptr;
    }
  }

  // opi_extension_flag  u(1)
  if (!bit_buffer->ReadBits(1, opi->opi_extension_flag)) {
    return nullptr;
  }
  if (opi->opi_extension_flag) {
    while (more_rbsp_data(bit_buffer)) {
      // opi_extension_data_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      opi->opi_extension_data_flag.push_back(bits_tmp);
    }
  }
  rbsp_trailing_bits(bit_buffer);

  return opi;
}

#ifdef FDUMP_DEFINE
void H266OpiParser::OpiState::fdump(FILE* outfp, int indent_level) const {
  fprintf(outfp, "opi {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "opi_ols_info_present_flag: %u", opi_ols_info_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "opi_htid_info_present_flag: %u", opi_htid_info_present_flag);
  if (opi_ols_info_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "opi_ols_idx: %u", opi_ols_idx);
  }
  if (opi_htid_info_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "opi_htid_plus1: %u", opi_htid_plus1);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "opi_extension_flag: %u", opi_extension_flag);
  if (opi_extension_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "opi_extension_data_flag {");
    for (const uint32_t& v : opi_extension_data_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
