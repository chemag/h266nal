/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a vui_parameters() (Rec. ITU-T H.274 | ISO/IEC
// 23002-7, Section 7.2) from an H266 NALU.
class H266VuiParametersParser {
 public:
  // The parsed state of the vui_parameters().
  struct VuiParametersState {
    VuiParametersState() = default;
    ~VuiParametersState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    VuiParametersState(const VuiParametersState&) = delete;
    VuiParametersState(VuiParametersState&&) = delete;
    VuiParametersState& operator=(const VuiParametersState&) = delete;
    VuiParametersState& operator=(VuiParametersState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t vui_progressive_source_flag = 0;
    uint32_t vui_interlaced_source_flag = 0;
    uint32_t vui_non_packed_constraint_flag = 0;
    uint32_t vui_non_projected_constraint_flag = 0;
    uint32_t vui_aspect_ratio_info_present_flag = 0;
    uint32_t vui_aspect_ratio_constant_flag = 0;
    uint32_t vui_aspect_ratio_idc = 0;
    uint32_t vui_sar_width = 0;
    uint32_t vui_sar_height = 0;
    uint32_t vui_overscan_info_present_flag = 0;
    uint32_t vui_overscan_appropriate_flag = 0;
    uint32_t vui_colour_description_present_flag = 0;
    uint32_t vui_colour_primaries = 2;
    uint32_t vui_transfer_characteristics = 2;
    uint32_t vui_matrix_coeffs = 2;
    uint32_t vui_full_range_flag = 0;
    uint32_t vui_chroma_loc_info_present_flag = 0;
    uint32_t vui_chroma_sample_loc_type_frame = 6;
    uint32_t vui_chroma_sample_loc_type_top_field = 6;
    uint32_t vui_chroma_sample_loc_type_bottom_field = 6;
  };

  // Unpack RBSP and parse vui_parameters state from the supplied buffer.
  static std::unique_ptr<VuiParametersState> ParseVuiParameters(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<VuiParametersState> ParseVuiParameters(
      BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
