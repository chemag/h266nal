/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_configuration_box_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_general_constraints_info_parser.h"
#include "h266_nal_unit_parser.h"

namespace h266nal {

// General note: this is based on vvcC (VvcConfigurationBox), whose payload
// is a FullBox header (version and flags, ISO/IEC 14496-12 Section 4.2)
// followed by a VvcDecoderConfigurationRecord, as defined in ISO/IEC
// 14496-15:2022, Section 11.2.4.2 (syntax in 11.2.4.2.2, semantics in
// 11.2.4.2.3). The field order was checked against ffmpeg's writer
// (libavformat/vvc.c, vvcc_write()) and readers (libavcodec/cbs_h266.c,
// libavcodec/bsf/vvc_mp4toannexb.c), and against the vvcC boxes ffmpeg
// writes for the media/ streams.

// Parse vvcC state from the supplied buffer.
std::shared_ptr<H266ConfigurationBoxParser::ConfigurationBoxState>
H266ConfigurationBoxParser::ParseConfigurationBox(
    const uint8_t* data, size_t length,
    struct H266BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  // vvcC boxes are not escaped (only the NAL units inside are)
  BitBuffer bit_buffer(data, length);

  return ParseConfigurationBox(&bit_buffer, bitstream_parser_state,
                               parsing_options);
}

std::shared_ptr<H266ConfigurationBoxParser::ConfigurationBoxState>
H266ConfigurationBoxParser::ParseConfigurationBox(
    BitBuffer* bit_buffer,
    struct H266BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  uint32_t bits_tmp;

  // H266 configuration box (vvcC) payload.
  auto configuration_box = std::make_shared<ConfigurationBoxState>();

  // FullBox('vvcC', version = 0, flags)
  // unsigned int(8) version = 0;
  if (!bit_buffer->ReadBits(8, configuration_box->version)) {
    return nullptr;
  }
  if (configuration_box->version != 0) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: vvcC version is not 0: %u\n",
            configuration_box->version);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // bit(24) flags;
  if (!bit_buffer->ReadBits(24, configuration_box->flags)) {
    return nullptr;
  }

  // VvcDecoderConfigurationRecord()
  // bit(5) reserved = '11111'b;
  if (!bit_buffer->ReadBits(5, configuration_box->reserved1)) {
    return nullptr;
  }
  if (configuration_box->reserved1 != 0b11111) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: reserved1 is not 0b11111: %u\n",
            configuration_box->reserved1);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // unsigned int(2) LengthSizeMinusOne;
  if (!bit_buffer->ReadBits(2, configuration_box->LengthSizeMinusOne)) {
    return nullptr;
  }

  // unsigned int(1) ptl_present_flag;
  if (!bit_buffer->ReadBits(1, configuration_box->ptl_present_flag)) {
    return nullptr;
  }

  if (configuration_box->ptl_present_flag) {
    // unsigned int(9) ols_idx;
    if (!bit_buffer->ReadBits(9, configuration_box->ols_idx)) {
      return nullptr;
    }

    // unsigned int(3) num_sublayers;
    if (!bit_buffer->ReadBits(3, configuration_box->num_sublayers)) {
      return nullptr;
    }

    // unsigned int(2) constant_frame_rate;
    if (!bit_buffer->ReadBits(2, configuration_box->constant_frame_rate)) {
      return nullptr;
    }

    // unsigned int(2) chroma_format_idc;
    if (!bit_buffer->ReadBits(2, configuration_box->chroma_format_idc)) {
      return nullptr;
    }

    // unsigned int(3) bit_depth_minus8;
    if (!bit_buffer->ReadBits(3, configuration_box->bit_depth_minus8)) {
      return nullptr;
    }

    // bit(5) reserved = '11111'b;
    if (!bit_buffer->ReadBits(5, configuration_box->reserved2)) {
      return nullptr;
    }
    if (configuration_box->reserved2 != 0b11111) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: reserved2 is not 0b11111: %u\n",
              configuration_box->reserved2);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // VvcPTLRecord(num_sublayers) native_ptl;
    // bit(2) reserved = 0;
    if (!bit_buffer->ReadBits(2, configuration_box->reserved3)) {
      return nullptr;
    }
    if (configuration_box->reserved3 != 0) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: reserved3 is not 0: %u\n",
              configuration_box->reserved3);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // unsigned int(6) num_bytes_constraint_info;
    if (!bit_buffer->ReadBits(6,
                              configuration_box->num_bytes_constraint_info)) {
      return nullptr;
    }
    if (configuration_box->num_bytes_constraint_info == 0) {
      // the 2 flags below are part of the constraint info bytes
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: num_bytes_constraint_info is 0\n");
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // unsigned int(7) general_profile_idc;
    if (!bit_buffer->ReadBits(7, configuration_box->general_profile_idc)) {
      return nullptr;
    }

    // unsigned int(1) general_tier_flag;
    if (!bit_buffer->ReadBits(1, configuration_box->general_tier_flag)) {
      return nullptr;
    }

    // unsigned int(8) general_level_idc;
    if (!bit_buffer->ReadBits(8, configuration_box->general_level_idc)) {
      return nullptr;
    }

    // the constraint info bytes: the 2 flags and general_constraint_info
    std::vector<uint8_t> constraint_info(
        configuration_box->num_bytes_constraint_info);
    if (!bit_buffer->ReadBytes(constraint_info.size(),
                               constraint_info.data())) {
      return nullptr;
    }
    BitBuffer constraint_info_buffer(constraint_info.data(),
                                     constraint_info.size());

    // unsigned int(1) ptl_frame_only_constraint_flag;
    if (!constraint_info_buffer.ReadBits(
            1, configuration_box->ptl_frame_only_constraint_flag)) {
      return nullptr;
    }

    // unsigned int(1) ptl_multilayer_enabled_flag;
    if (!constraint_info_buffer.ReadBits(
            1, configuration_box->ptl_multilayer_enabled_flag)) {
      return nullptr;
    }

    // unsigned int(8*num_bytes_constraint_info - 2) general_constraint_info;
    for (size_t i = 0; i + 1 < constraint_info.size(); i++) {
      if (!constraint_info_buffer.ReadBits(8, bits_tmp)) {
        return nullptr;
      }
      configuration_box->general_constraint_info.push_back(
          static_cast<uint8_t>(bits_tmp));
    }
    if (!constraint_info_buffer.ReadBits(6, bits_tmp)) {
      return nullptr;
    }
    configuration_box->general_constraint_info.push_back(
        static_cast<uint8_t>(bits_tmp));

    // general_constraint_info carries the general_constraints_info() of the
    // bitstream (starting at gci_present_flag), which starts 2 bits into
    // the first byte. Parse it from there, so that its alignment bits end
    // at the end of the constraint info bytes. This is informative: the
    // record is valid even if the bits do not parse.
    BitBuffer gci_buffer(constraint_info.data(), constraint_info.size());
    if (gci_buffer.ConsumeBits(2)) {
      configuration_box->general_constraints_info =
          H266GeneralConstraintsInfoParser::ParseGeneralConstraintsInfo(
              &gci_buffer);
    }

    if (configuration_box->num_sublayers > 1) {
      // for (i = num_sublayers - 2; i >= 0; i--)
      //   unsigned int(1) ptl_sublayer_level_present_flag[i];
      configuration_box->ptl_sublayer_level_present_flag.resize(
          configuration_box->num_sublayers - 1, 0);
      for (uint32_t k = 0; k + 1 < configuration_box->num_sublayers; k++) {
        const size_t i = configuration_box->num_sublayers - 2 - k;
        if (!bit_buffer->ReadBits(
                1, configuration_box->ptl_sublayer_level_present_flag[i])) {
          return nullptr;
        }
      }

      // for (j = num_sublayers; j <= 8 && num_sublayers > 1; j++)
      //   bit(1) ptl_reserved_zero_bit = 0;
      if (!bit_buffer->ReadBits(9 - configuration_box->num_sublayers,
                                configuration_box->ptl_reserved_zero_bits)) {
        return nullptr;
      }
      if (configuration_box->ptl_reserved_zero_bits != 0) {
#ifdef FPRINT_ERRORS
        fprintf(stderr, "error: ptl_reserved_zero_bit is not 0: 0x%x\n",
                configuration_box->ptl_reserved_zero_bits);
#endif  // FPRINT_ERRORS
        return nullptr;
      }

      // for (i = num_sublayers - 2; i >= 0; i--)
      //   if (ptl_sublayer_level_present_flag[i])
      //     unsigned int(8) sublayer_level_idc[i];
      configuration_box->sublayer_level_idc.resize(
          configuration_box->num_sublayers - 1, 0);
      for (uint32_t k = 0; k + 1 < configuration_box->num_sublayers; k++) {
        const size_t i = configuration_box->num_sublayers - 2 - k;
        if (configuration_box->ptl_sublayer_level_present_flag[i]) {
          if (!bit_buffer->ReadBits(8,
                                    configuration_box->sublayer_level_idc[i])) {
            return nullptr;
          }
        }
      }
    }

    // unsigned int(8) ptl_num_sub_profiles;
    if (!bit_buffer->ReadBits(8, configuration_box->ptl_num_sub_profiles)) {
      return nullptr;
    }

    for (uint32_t j = 0; j < configuration_box->ptl_num_sub_profiles; j++) {
      // unsigned int(32) general_sub_profile_idc[j];
      if (!bit_buffer->ReadBits(32, bits_tmp)) {
        return nullptr;
      }
      configuration_box->general_sub_profile_idc.push_back(bits_tmp);
    }
    // end of VvcPTLRecord

    // unsigned int(16) max_picture_width;
    if (!bit_buffer->ReadBits(16, configuration_box->max_picture_width)) {
      return nullptr;
    }

    // unsigned int(16) max_picture_height;
    if (!bit_buffer->ReadBits(16, configuration_box->max_picture_height)) {
      return nullptr;
    }

    // unsigned int(16) avg_frame_rate;
    if (!bit_buffer->ReadBits(16, configuration_box->avg_frame_rate)) {
      return nullptr;
    }
  }

  // unsigned int(8) num_of_arrays;
  if (!bit_buffer->ReadBits(8, configuration_box->num_of_arrays)) {
    return nullptr;
  }

  for (uint32_t j = 0; j < configuration_box->num_of_arrays; j++) {
    // unsigned int(1) array_completeness;
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    configuration_box->array_completeness.push_back(bits_tmp);

    // bit(2) reserved = 0;
    if (!bit_buffer->ReadBits(2, bits_tmp)) {
      return nullptr;
    }
    configuration_box->reserved4.push_back(bits_tmp);
    if (configuration_box->reserved4.back() != 0) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: reserved4[%u] is not 0: %u\n", j,
              configuration_box->reserved4.back());
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // unsigned int(5) NAL_unit_type;
    if (!bit_buffer->ReadBits(5, bits_tmp)) {
      return nullptr;
    }
    configuration_box->NAL_unit_type.push_back(bits_tmp);

    // if (NAL_unit_type != DCI_NUT && NAL_unit_type != OPI_NUT)
    //   unsigned int(16) num_nalus;
    // (an array of DCI or OPI NAL units has exactly 1 NAL unit)
    if (bits_tmp != NalUnitType::DCI_NUT && bits_tmp != NalUnitType::OPI_NUT) {
      if (!bit_buffer->ReadBits(16, bits_tmp)) {
        return nullptr;
      }
    } else {
      bits_tmp = 1;
    }
    configuration_box->num_nalus.push_back(bits_tmp);

    configuration_box->nal_unit_length.emplace_back();
    configuration_box->nal_unit.emplace_back();
    for (uint32_t i = 0; i < configuration_box->num_nalus.back(); i++) {
      // unsigned int(16) nal_unit_length;
      if (!bit_buffer->ReadBits(16, bits_tmp)) {
        return nullptr;
      }
      configuration_box->nal_unit_length.back().push_back(bits_tmp);

      // bit(8*nal_unit_length) nal_unit;
      size_t length = configuration_box->nal_unit_length.back().back();
      std::vector<uint8_t> data(length);
      if (!bit_buffer->ReadBytes(length, data.data())) {
        return nullptr;
      }
      configuration_box->nal_unit.back().push_back(
          H266NalUnitParser::ParseNalUnit(
              data.data(), length, bitstream_parser_state, parsing_options));
    }
  }

  return configuration_box;
}

#ifdef FDUMP_DEFINE
void H266ConfigurationBoxParser::ConfigurationBoxState::fdump(
    FILE* outfp, int indent_level, ParsingOptions parsing_options) const {
  fprintf(outfp, "configuration_box {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "version: %u", version);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "flags: %u", flags);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "reserved1: %u", reserved1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "LengthSizeMinusOne: %u", LengthSizeMinusOne);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ptl_present_flag: %u", ptl_present_flag);

  if (ptl_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ols_idx: %u", ols_idx);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "num_sublayers: %u", num_sublayers);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "constant_frame_rate: %u", constant_frame_rate);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "chroma_format_idc: %u", chroma_format_idc);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "bit_depth_minus8: %u", bit_depth_minus8);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "reserved2: %u", reserved2);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "native_ptl {");
    indent_level = indent_level_incr(indent_level);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "reserved3: %u", reserved3);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "num_bytes_constraint_info: %u", num_bytes_constraint_info);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_profile_idc: %u", general_profile_idc);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_tier_flag: %u", general_tier_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_level_idc: %u", general_level_idc);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ptl_frame_only_constraint_flag: %u",
            ptl_frame_only_constraint_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ptl_multilayer_enabled_flag: %u",
            ptl_multilayer_enabled_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_constraint_info {");
    for (const uint8_t& v : general_constraint_info) {
      fprintf(outfp, " 0x%02x", v);
    }
    fprintf(outfp, " }");

    if (general_constraints_info) {
      fdump_indent_level(outfp, indent_level);
      general_constraints_info->fdump(outfp, indent_level);
    }

    if (num_sublayers > 1) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ptl_sublayer_level_present_flag {");
      for (const uint32_t& v : ptl_sublayer_level_present_flag) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ptl_reserved_zero_bits: %u", ptl_reserved_zero_bits);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sublayer_level_idc {");
      for (const uint32_t& v : sublayer_level_idc) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ptl_num_sub_profiles: %u", ptl_num_sub_profiles);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "general_sub_profile_idc {");
    for (const uint32_t& v : general_sub_profile_idc) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    indent_level = indent_level_decr(indent_level);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "}");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "max_picture_width: %u", max_picture_width);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "max_picture_height: %u", max_picture_height);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "avg_frame_rate: %u", avg_frame_rate);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "num_of_arrays: %u", num_of_arrays);

  for (uint32_t j = 0; j < num_of_arrays; j++) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "array_completeness[%u]: %u", j, array_completeness[j]);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "reserved4[%u]: %u", j, reserved4[j]);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "NAL_unit_type[%u]: %u", j, NAL_unit_type[j]);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "num_nalus[%u]: %u", j, num_nalus[j]);

    for (uint32_t i = 0; i < num_nalus[j]; i++) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "nal_unit_length[%u][%u]: %u", j, i,
              nal_unit_length[j][i]);

      if (nal_unit[j][i] != nullptr) {
        fdump_indent_level(outfp, indent_level);
        nal_unit[j][i]->fdump(outfp, indent_level, parsing_options);
      }
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
