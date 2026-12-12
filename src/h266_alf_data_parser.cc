/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_alf_data_parser.h"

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

// Unpack RBSP and parse alf_data state from the supplied buffer.
std::unique_ptr<H266AlfDataParser::AlfDataState>
H266AlfDataParser::ParseAlfData(const uint8_t* data, size_t length,
                                uint32_t aps_chroma_present_flag) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseAlfData(&bit_buffer, aps_chroma_present_flag);
}

std::unique_ptr<H266AlfDataParser::AlfDataState>
H266AlfDataParser::ParseAlfData(BitBuffer* bit_buffer,
                                uint32_t aps_chroma_present_flag) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;

  // H266 alf_data() parser.
  // Section 7.3.2.18 ("Adaptive loop filter data syntax") of the H.266
  // standard for a complete description.
  auto alf_data = std::make_unique<AlfDataState>();

  // store input values
  alf_data->aps_chroma_present_flag = aps_chroma_present_flag;

  // alf_luma_filter_signal_flag  u(1)
  if (!bit_buffer->ReadBits(1, alf_data->alf_luma_filter_signal_flag)) {
    return nullptr;
  }
  if (alf_data->aps_chroma_present_flag) {
    // alf_chroma_filter_signal_flag  u(1)
    if (!bit_buffer->ReadBits(1, alf_data->alf_chroma_filter_signal_flag)) {
      return nullptr;
    }

    // alf_cc_cb_filter_signal_flag  u(1)
    if (!bit_buffer->ReadBits(1, alf_data->alf_cc_cb_filter_signal_flag)) {
      return nullptr;
    }

    // alf_cc_cr_filter_signal_flag  u(1)
    if (!bit_buffer->ReadBits(1, alf_data->alf_cc_cr_filter_signal_flag)) {
      return nullptr;
    }
  }
  if (alf_data->alf_luma_filter_signal_flag) {
    // alf_luma_clip_flag  u(1)
    if (!bit_buffer->ReadBits(1, alf_data->alf_luma_clip_flag)) {
      return nullptr;
    }

    // alf_luma_num_filters_signalled_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            alf_data->alf_luma_num_filters_signalled_minus1)) {
      return nullptr;
    }
    if (alf_data->alf_luma_num_filters_signalled_minus1 >
        (kNumAlfFilters - 1)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid alf_luma_num_filters_signalled_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              alf_data->alf_luma_num_filters_signalled_minus1, 0,
              static_cast<uint32_t>(kNumAlfFilters - 1));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    if (alf_data->alf_luma_num_filters_signalled_minus1 > 0) {
      for (uint32_t filtIdx = 0; filtIdx < kNumAlfFilters; filtIdx++) {
        // alf_luma_coeff_delta_idx
        // u(ceil_log2($alf_luma_num_filters_signalled_minus1 + 1))
        if (!bit_buffer->ReadBits(
                ceil_log2(alf_data->alf_luma_num_filters_signalled_minus1 + 1),
                bits_tmp)) {
          return nullptr;
        }
        if (bits_tmp > alf_data->alf_luma_num_filters_signalled_minus1) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid alf_luma_coeff_delta_idx: %" PRIu32
                  " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                  bits_tmp, 0,
                  static_cast<uint32_t>(
                      alf_data->alf_luma_num_filters_signalled_minus1));
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        alf_data->alf_luma_coeff_delta_idx.push_back(bits_tmp);
      }
    }

    // one row per filter; alf_luma_coeff_sign[][] keeps the coded order
    for (uint32_t sfIdx = 0;
         sfIdx <= alf_data->alf_luma_num_filters_signalled_minus1; sfIdx++) {
      alf_data->alf_luma_coeff_abs.emplace_back();
      alf_data->alf_luma_coeff_sign.emplace_back();
      for (uint32_t j = 0; j < 12; j++) {
        // alf_luma_coeff_abs  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        if (golomb_tmp > 128) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid alf_luma_coeff_abs: %" PRIu32
                  " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                  golomb_tmp, 0, 128);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        alf_data->alf_luma_coeff_abs.back().push_back(golomb_tmp);
        if (alf_data->alf_luma_coeff_abs.back().back()) {
          // alf_luma_coeff_sign  u(1)
          if (!bit_buffer->ReadBits(1, bits_tmp)) {
            return nullptr;
          }
          alf_data->alf_luma_coeff_sign.back().push_back(bits_tmp);
        }
      }
    }
    if (alf_data->alf_luma_clip_flag) {
      for (uint32_t sfIdx = 0;
           sfIdx <= alf_data->alf_luma_num_filters_signalled_minus1; sfIdx++) {
        alf_data->alf_luma_clip_idx.emplace_back();
        for (uint32_t j = 0; j < 12; j++) {
          // alf_luma_clip_idx  u(2)
          if (!bit_buffer->ReadBits(2, bits_tmp)) {
            return nullptr;
          }
          alf_data->alf_luma_clip_idx.back().push_back(bits_tmp);
        }
      }
    }
  }
  if (alf_data->alf_chroma_filter_signal_flag) {
    // alf_chroma_clip_flag  u(1)
    if (!bit_buffer->ReadBits(1, alf_data->alf_chroma_clip_flag)) {
      return nullptr;
    }

    // alf_chroma_num_alt_filters_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            alf_data->alf_chroma_num_alt_filters_minus1)) {
      return nullptr;
    }
    if (alf_data->alf_chroma_num_alt_filters_minus1 > 7) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid alf_chroma_num_alt_filters_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              alf_data->alf_chroma_num_alt_filters_minus1, 0, 7);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // one row per filter; alf_chroma_coeff_sign[][] keeps the coded order
    for (uint32_t altIdx = 0;
         altIdx <= alf_data->alf_chroma_num_alt_filters_minus1; altIdx++) {
      alf_data->alf_chroma_coeff_abs.emplace_back();
      alf_data->alf_chroma_coeff_sign.emplace_back();
      alf_data->alf_chroma_clip_idx.emplace_back();
      for (uint32_t j = 0; j < 6; j++) {
        // alf_chroma_coeff_abs  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        if (golomb_tmp > 128) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid alf_chroma_coeff_abs: %" PRIu32
                  " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                  golomb_tmp, 0, 128);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        alf_data->alf_chroma_coeff_abs.back().push_back(golomb_tmp);
        if (alf_data->alf_chroma_coeff_abs.back().back() > 0) {
          // alf_chroma_coeff_sign  u(1)
          if (!bit_buffer->ReadBits(1, bits_tmp)) {
            return nullptr;
          }
          alf_data->alf_chroma_coeff_sign.back().push_back(bits_tmp);
        }
      }
      if (alf_data->alf_chroma_clip_flag) {
        for (uint32_t j = 0; j < 6; j++) {
          // alf_chroma_clip_idx  u(2)
          if (!bit_buffer->ReadBits(2, bits_tmp)) {
            return nullptr;
          }
          alf_data->alf_chroma_clip_idx.back().push_back(bits_tmp);
        }
      }
    }
  }
  if (alf_data->alf_cc_cb_filter_signal_flag) {
    // alf_cc_cb_filters_signalled_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            alf_data->alf_cc_cb_filters_signalled_minus1)) {
      return nullptr;
    }
    if (alf_data->alf_cc_cb_filters_signalled_minus1 > 3) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid alf_cc_cb_filters_signalled_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              alf_data->alf_cc_cb_filters_signalled_minus1, 0, 3);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    for (uint32_t k = 0; k < alf_data->alf_cc_cb_filters_signalled_minus1 + 1;
         k++) {
      alf_data->alf_cc_cb_mapped_coeff_abs.emplace_back();
      alf_data->alf_cc_cb_coeff_sign.emplace_back();
      for (uint32_t j = 0; j < 7; j++) {
        // alf_cc_cb_mapped_coeff_abs  u(3)
        if (!bit_buffer->ReadBits(3, bits_tmp)) {
          return nullptr;
        }
        alf_data->alf_cc_cb_mapped_coeff_abs.back().push_back(bits_tmp);
        if (alf_data->alf_cc_cb_mapped_coeff_abs.back().back()) {
          // alf_cc_cb_coeff_sign  u(1)
          if (!bit_buffer->ReadBits(1, bits_tmp)) {
            return nullptr;
          }
          alf_data->alf_cc_cb_coeff_sign.back().push_back(bits_tmp);
        }
      }
    }
  }
  if (alf_data->alf_cc_cr_filter_signal_flag) {
    // alf_cc_cr_filters_signalled_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            alf_data->alf_cc_cr_filters_signalled_minus1)) {
      return nullptr;
    }
    if (alf_data->alf_cc_cr_filters_signalled_minus1 > 3) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid alf_cc_cr_filters_signalled_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              alf_data->alf_cc_cr_filters_signalled_minus1, 0, 3);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    for (uint32_t k = 0; k < alf_data->alf_cc_cr_filters_signalled_minus1 + 1;
         k++) {
      alf_data->alf_cc_cr_mapped_coeff_abs.emplace_back();
      alf_data->alf_cc_cr_coeff_sign.emplace_back();
      for (uint32_t j = 0; j < 7; j++) {
        // alf_cc_cr_mapped_coeff_abs  u(3)
        if (!bit_buffer->ReadBits(3, bits_tmp)) {
          return nullptr;
        }
        alf_data->alf_cc_cr_mapped_coeff_abs.back().push_back(bits_tmp);
        if (alf_data->alf_cc_cr_mapped_coeff_abs.back().back()) {
          // alf_cc_cr_coeff_sign  u(1)
          if (!bit_buffer->ReadBits(1, bits_tmp)) {
            return nullptr;
          }
          alf_data->alf_cc_cr_coeff_sign.back().push_back(bits_tmp);
        }
      }
    }
  }

  return alf_data;
}

#ifdef FDUMP_DEFINE
void H266AlfDataParser::AlfDataState::fdump(FILE* outfp,
                                            int indent_level) const {
  fprintf(outfp, "alf_data {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "alf_luma_filter_signal_flag: %u",
          alf_luma_filter_signal_flag);
  if (aps_chroma_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_chroma_filter_signal_flag: %u",
            alf_chroma_filter_signal_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_cc_cb_filter_signal_flag: %u",
            alf_cc_cb_filter_signal_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_cc_cr_filter_signal_flag: %u",
            alf_cc_cr_filter_signal_flag);
  }
  if (alf_luma_filter_signal_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_luma_clip_flag: %u", alf_luma_clip_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_luma_num_filters_signalled_minus1: %u",
            alf_luma_num_filters_signalled_minus1);
    if (alf_luma_num_filters_signalled_minus1 > 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "alf_luma_coeff_delta_idx {");
      for (const uint32_t& v : alf_luma_coeff_delta_idx) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_luma_coeff_abs {");
    for (const std::vector<uint32_t>& vv : alf_luma_coeff_abs) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_luma_coeff_sign {");
    for (const std::vector<uint32_t>& vv : alf_luma_coeff_sign) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");
    if (alf_luma_clip_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "alf_luma_clip_idx {");
      for (const std::vector<uint32_t>& vv : alf_luma_clip_idx) {
        fprintf(outfp, " {");
        for (const uint32_t& v : vv) {
          fprintf(outfp, " %u", v);
        }
        fprintf(outfp, " }");
      }
      fprintf(outfp, " }");
    }
  }
  if (alf_chroma_filter_signal_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_chroma_clip_flag: %u", alf_chroma_clip_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_chroma_num_alt_filters_minus1: %u",
            alf_chroma_num_alt_filters_minus1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_chroma_coeff_abs {");
    for (const std::vector<uint32_t>& vv : alf_chroma_coeff_abs) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_chroma_coeff_sign {");
    for (const std::vector<uint32_t>& vv : alf_chroma_coeff_sign) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_chroma_clip_idx {");
    for (const std::vector<uint32_t>& vv : alf_chroma_clip_idx) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");
  }
  if (alf_cc_cb_filter_signal_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_cc_cb_filters_signalled_minus1: %u",
            alf_cc_cb_filters_signalled_minus1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_cc_cb_mapped_coeff_abs {");
    for (const std::vector<uint32_t>& vv : alf_cc_cb_mapped_coeff_abs) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_cc_cb_coeff_sign {");
    for (const std::vector<uint32_t>& vv : alf_cc_cb_coeff_sign) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");
  }
  if (alf_cc_cr_filter_signal_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_cc_cr_filters_signalled_minus1: %u",
            alf_cc_cr_filters_signalled_minus1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_cc_cr_mapped_coeff_abs {");
    for (const std::vector<uint32_t>& vv : alf_cc_cr_mapped_coeff_abs) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alf_cc_cr_coeff_sign {");
    for (const std::vector<uint32_t>& vv : alf_cc_cr_coeff_sign) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
