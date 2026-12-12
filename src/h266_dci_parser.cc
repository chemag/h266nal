/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_dci_parser.h"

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

// Unpack RBSP and parse dci state from the supplied buffer.
std::shared_ptr<H266DciParser::DciState> H266DciParser::ParseDci(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseDci(&bit_buffer);
}

std::shared_ptr<H266DciParser::DciState> H266DciParser::ParseDci(
    BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;

  // H266 decoding_capability_information_rbsp() parser.
  // Section 7.3.2.1 ("Decoding capability information RBSP syntax") of the
  // H.266 standard for a complete description.
  auto dci = std::make_shared<DciState>();

  // dci_reserved_zero_4bits  u(4)
  if (!bit_buffer->ReadBits(4, dci->dci_reserved_zero_4bits)) {
    return nullptr;
  }

  // Section 7.4.3.1: "The value of dci_num_ptls_minus1 shall be in the range
  // of 0 to 14, inclusive."

  // dci_num_ptls_minus1  u(4)
  if (!bit_buffer->ReadBits(4, dci->dci_num_ptls_minus1)) {
    return nullptr;
  }
  if (dci->dci_num_ptls_minus1 > 14) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid dci_num_ptls_minus1: %" PRIu32 " not in range [%" PRIu32
            ", %" PRIu32 "]\n",
            dci->dci_num_ptls_minus1, 0, 14);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  for (uint32_t i = 0; i <= dci->dci_num_ptls_minus1; i++) {
    // profile_tier_level()
    {
      auto profile_tier_level_tmp =
          H266ProfileTierLevelParser::ParseProfileTierLevel(bit_buffer, 1, 0);
      if (profile_tier_level_tmp == nullptr) {
        return nullptr;
      }
      dci->profile_tier_level.push_back(std::move(profile_tier_level_tmp));
    }
  }

  // dci_extension_flag  u(1)
  if (!bit_buffer->ReadBits(1, dci->dci_extension_flag)) {
    return nullptr;
  }
  if (dci->dci_extension_flag) {
    while (more_rbsp_data(bit_buffer)) {
      // dci_extension_data_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      dci->dci_extension_data_flag.push_back(bits_tmp);
    }
  }
  rbsp_trailing_bits(bit_buffer);

  return dci;
}

#ifdef FDUMP_DEFINE
void H266DciParser::DciState::fdump(FILE* outfp, int indent_level) const {
  fprintf(outfp, "dci {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dci_reserved_zero_4bits: %u", dci_reserved_zero_4bits);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dci_num_ptls_minus1: %u", dci_num_ptls_minus1);

  for (const auto& v : profile_tier_level) {
    fdump_indent_level(outfp, indent_level);
    v->fdump(outfp, indent_level);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dci_extension_flag: %u", dci_extension_flag);
  if (dci_extension_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "dci_extension_data_flag {");
    for (const uint32_t& v : dci_extension_data_flag) {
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
