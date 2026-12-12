/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_vui_parameters_parser.h"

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

// Unpack RBSP and parse vui_parameters state from the supplied buffer.
std::unique_ptr<H266VuiParametersParser::VuiParametersState>
H266VuiParametersParser::ParseVuiParameters(const uint8_t* data,
                                            size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseVuiParameters(&bit_buffer);
}

std::unique_ptr<H266VuiParametersParser::VuiParametersState>
H266VuiParametersParser::ParseVuiParameters(BitBuffer* bit_buffer) noexcept {
  // H266 vui_parameters() parser.
  // Section 7.2 of Rec. ITU-T H.274 ("VUI parameters syntax") of the H.266
  // standard for a complete description.
  auto vui_parameters = std::make_unique<VuiParametersState>();

  // vui_progressive_source_flag  u(1)
  if (!bit_buffer->ReadBits(1, vui_parameters->vui_progressive_source_flag)) {
    return nullptr;
  }

  // vui_interlaced_source_flag  u(1)
  if (!bit_buffer->ReadBits(1, vui_parameters->vui_interlaced_source_flag)) {
    return nullptr;
  }

  // vui_non_packed_constraint_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            vui_parameters->vui_non_packed_constraint_flag)) {
    return nullptr;
  }

  // vui_non_projected_constraint_flag  u(1)
  if (!bit_buffer->ReadBits(
          1, vui_parameters->vui_non_projected_constraint_flag)) {
    return nullptr;
  }

  // vui_aspect_ratio_info_present_flag  u(1)
  if (!bit_buffer->ReadBits(
          1, vui_parameters->vui_aspect_ratio_info_present_flag)) {
    return nullptr;
  }
  if (vui_parameters->vui_aspect_ratio_info_present_flag) {
    // vui_aspect_ratio_constant_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              vui_parameters->vui_aspect_ratio_constant_flag)) {
      return nullptr;
    }

    // vui_aspect_ratio_idc  u(8)
    if (!bit_buffer->ReadBits(8, vui_parameters->vui_aspect_ratio_idc)) {
      return nullptr;
    }
    if (vui_parameters->vui_aspect_ratio_idc == 255) {
      // vui_sar_width  u(16)
      if (!bit_buffer->ReadBits(16, vui_parameters->vui_sar_width)) {
        return nullptr;
      }

      // vui_sar_height  u(16)
      if (!bit_buffer->ReadBits(16, vui_parameters->vui_sar_height)) {
        return nullptr;
      }
    }
  }

  // vui_overscan_info_present_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            vui_parameters->vui_overscan_info_present_flag)) {
    return nullptr;
  }
  if (vui_parameters->vui_overscan_info_present_flag) {
    // vui_overscan_appropriate_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              vui_parameters->vui_overscan_appropriate_flag)) {
      return nullptr;
    }
  }

  // vui_colour_description_present_flag  u(1)
  if (!bit_buffer->ReadBits(
          1, vui_parameters->vui_colour_description_present_flag)) {
    return nullptr;
  }
  if (vui_parameters->vui_colour_description_present_flag) {
    // vui_colour_primaries  u(8)
    if (!bit_buffer->ReadBits(8, vui_parameters->vui_colour_primaries)) {
      return nullptr;
    }

    // vui_transfer_characteristics  u(8)
    if (!bit_buffer->ReadBits(8,
                              vui_parameters->vui_transfer_characteristics)) {
      return nullptr;
    }

    // vui_matrix_coeffs  u(8)
    if (!bit_buffer->ReadBits(8, vui_parameters->vui_matrix_coeffs)) {
      return nullptr;
    }

    // vui_full_range_flag  u(1)
    if (!bit_buffer->ReadBits(1, vui_parameters->vui_full_range_flag)) {
      return nullptr;
    }
  }

  // vui_chroma_loc_info_present_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            vui_parameters->vui_chroma_loc_info_present_flag)) {
    return nullptr;
  }
  if (vui_parameters->vui_chroma_loc_info_present_flag) {
    if (vui_parameters->vui_progressive_source_flag &&
        !vui_parameters->vui_interlaced_source_flag) {
      // vui_chroma_sample_loc_type_frame  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              vui_parameters->vui_chroma_sample_loc_type_frame)) {
        return nullptr;
      }
      if (vui_parameters->vui_chroma_sample_loc_type_frame > 6) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid vui_chroma_sample_loc_type_frame: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                vui_parameters->vui_chroma_sample_loc_type_frame, 0, 6);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    } else {
      // vui_chroma_sample_loc_type_top_field  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              vui_parameters->vui_chroma_sample_loc_type_top_field)) {
        return nullptr;
      }
      if (vui_parameters->vui_chroma_sample_loc_type_top_field > 6) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid vui_chroma_sample_loc_type_top_field: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                vui_parameters->vui_chroma_sample_loc_type_top_field, 0, 6);
#endif  // FPRINT_ERRORS
        return nullptr;
      }

      // vui_chroma_sample_loc_type_bottom_field  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              vui_parameters->vui_chroma_sample_loc_type_bottom_field)) {
        return nullptr;
      }
      if (vui_parameters->vui_chroma_sample_loc_type_bottom_field > 6) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid vui_chroma_sample_loc_type_bottom_field: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                vui_parameters->vui_chroma_sample_loc_type_bottom_field, 0, 6);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }
  }

  return vui_parameters;
}

#ifdef FDUMP_DEFINE
void H266VuiParametersParser::VuiParametersState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "vui_parameters {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vui_progressive_source_flag: %u",
          vui_progressive_source_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vui_interlaced_source_flag: %u", vui_interlaced_source_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vui_non_packed_constraint_flag: %u",
          vui_non_packed_constraint_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vui_non_projected_constraint_flag: %u",
          vui_non_projected_constraint_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vui_aspect_ratio_info_present_flag: %u",
          vui_aspect_ratio_info_present_flag);
  if (vui_aspect_ratio_info_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vui_aspect_ratio_constant_flag: %u",
            vui_aspect_ratio_constant_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vui_aspect_ratio_idc: %u", vui_aspect_ratio_idc);
    if (vui_aspect_ratio_idc == 255) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vui_sar_width: %u", vui_sar_width);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vui_sar_height: %u", vui_sar_height);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vui_overscan_info_present_flag: %u",
          vui_overscan_info_present_flag);
  if (vui_overscan_info_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vui_overscan_appropriate_flag: %u",
            vui_overscan_appropriate_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vui_colour_description_present_flag: %u",
          vui_colour_description_present_flag);
  if (vui_colour_description_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vui_colour_primaries: %u", vui_colour_primaries);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vui_transfer_characteristics: %u",
            vui_transfer_characteristics);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vui_matrix_coeffs: %u", vui_matrix_coeffs);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vui_full_range_flag: %u", vui_full_range_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vui_chroma_loc_info_present_flag: %u",
          vui_chroma_loc_info_present_flag);
  if (vui_chroma_loc_info_present_flag) {
    if (vui_progressive_source_flag && !vui_interlaced_source_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vui_chroma_sample_loc_type_frame: %u",
              vui_chroma_sample_loc_type_frame);
    } else {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vui_chroma_sample_loc_type_top_field: %u",
              vui_chroma_sample_loc_type_top_field);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vui_chroma_sample_loc_type_bottom_field: %u",
              vui_chroma_sample_loc_type_bottom_field);
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
