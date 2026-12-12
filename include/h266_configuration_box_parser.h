/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_general_constraints_info_parser.h"
#include "h266_nal_unit_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out an H266 configuration box (vvcC) payload: the
// FullBox version and flags, followed by a VvcDecoderConfigurationRecord
// (ISO/IEC 14496-15:2022, Section 11.2.4.2).
class H266ConfigurationBoxParser {
 public:
  // The parsed state of the vvcC.
  struct ConfigurationBoxState {
    ConfigurationBoxState() = default;
    ~ConfigurationBoxState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ConfigurationBoxState(const ConfigurationBoxState&) = delete;
    ConfigurationBoxState(ConfigurationBoxState&&) = delete;
    ConfigurationBoxState& operator=(const ConfigurationBoxState&) = delete;
    ConfigurationBoxState& operator=(ConfigurationBoxState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // FullBox header (ISO/IEC 14496-12, Section 4.2)
    uint32_t version = 0;
    uint32_t flags = 0;

    // VvcDecoderConfigurationRecord (Section 11.2.4.2.2)
    uint32_t reserved1 = 0;
    uint32_t LengthSizeMinusOne = 0;
    uint32_t ptl_present_flag = 0;
    uint32_t ols_idx = 0;
    uint32_t num_sublayers = 0;
    uint32_t constant_frame_rate = 0;
    uint32_t chroma_format_idc = 0;
    uint32_t bit_depth_minus8 = 0;
    uint32_t reserved2 = 0;

    // VvcPTLRecord(num_sublayers) native_ptl (Section 11.2.4.2.2)
    uint32_t reserved3 = 0;
    uint32_t num_bytes_constraint_info = 0;
    uint32_t general_profile_idc = 0;
    uint32_t general_tier_flag = 0;
    uint32_t general_level_idc = 0;
    uint32_t ptl_frame_only_constraint_flag = 0;
    uint32_t ptl_multilayer_enabled_flag = 0;
    // general_constraint_info, (8 * num_bytes_constraint_info - 2) bits:
    // num_bytes_constraint_info - 1 full bytes, and a last byte that holds
    // its 6 last bits (in its 6 least significant bits)
    std::vector<uint8_t> general_constraint_info;
    // general_constraint_info, parsed as a general_constraints_info()
    // (H.266 Section 7.3.3.2). nullptr if the bits do not parse.
    std::unique_ptr<
        struct H266GeneralConstraintsInfoParser::GeneralConstraintsInfoState>
        general_constraints_info;
    // indexed by i, as in the standard (num_sublayers - 1 elements)
    std::vector<uint32_t> ptl_sublayer_level_present_flag;
    uint32_t ptl_reserved_zero_bits = 0;
    std::vector<uint32_t> sublayer_level_idc;
    uint32_t ptl_num_sub_profiles = 0;
    std::vector<uint32_t> general_sub_profile_idc;

    uint32_t max_picture_width = 0;
    uint32_t max_picture_height = 0;
    uint32_t avg_frame_rate = 0;

    uint32_t num_of_arrays = 0;
    std::vector<uint32_t> array_completeness;
    std::vector<uint32_t> reserved4;
    std::vector<uint32_t> NAL_unit_type;
    std::vector<uint32_t> num_nalus;
    std::vector<std::vector<uint32_t>> nal_unit_length;
    std::vector<
        std::vector<std::unique_ptr<struct H266NalUnitParser::NalUnitState>>>
        nal_unit;
  };

  // Parse vvcC state from the supplied buffer (the box payload, after the
  // 8-byte box header: version, flags, and the decoder configuration
  // record). The NAL units are added to the bitstream parser state.
  static std::shared_ptr<ConfigurationBoxState> ParseConfigurationBox(
      const uint8_t* data, size_t length,
      struct H266BitstreamParserState* bitstream_parser_state,
      ParsingOptions parsing_options) noexcept;
  static std::shared_ptr<ConfigurationBoxState> ParseConfigurationBox(
      BitBuffer* bit_buffer,
      struct H266BitstreamParserState* bitstream_parser_state,
      ParsingOptions parsing_options) noexcept;
};

}  // namespace h266nal
