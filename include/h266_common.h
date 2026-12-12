/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rtc_common.h"

namespace h266nal {

// Table 5 (Section 7.4.2.2): NAL unit type codes and NAL unit type classes
enum NalUnitType : uint8_t {
  TRAIL_NUT = 0,
  STSA_NUT = 1,
  RADL_NUT = 2,
  RASL_NUT = 3,
  RSV_VCL_4 = 4,
  RSV_VCL_5 = 5,
  RSV_VCL_6 = 6,
  IDR_W_RADL = 7,
  IDR_N_LP = 8,
  CRA_NUT = 9,
  GDR_NUT = 10,
  RSV_IRAP_11 = 11,
  OPI_NUT = 12,
  DCI_NUT = 13,
  VPS_NUT = 14,
  SPS_NUT = 15,
  PPS_NUT = 16,
  PREFIX_APS_NUT = 17,
  SUFFIX_APS_NUT = 18,
  PH_NUT = 19,
  AUD_NUT = 20,
  EOS_NUT = 21,
  EOB_NUT = 22,
  PREFIX_SEI_NUT = 23,
  SUFFIX_SEI_NUT = 24,
  FD_NUT = 25,
  RSV_NVCL_26 = 26,
  RSV_NVCL_27 = 27,
  // 28-31: unspecified (RFC 9328 uses 28 for AP and 29 for FU)
  AP = 28,
  FU = 29,
  UNSPEC_30 = 30,
  UNSPEC_31 = 31,
};

// Section A.3: Profiles (general_profile_idc values)
enum ProfileType : uint8_t {
  UNSPECIFIED = 0,
  // Section A.3.1
  MAIN_10 = 1,
  MAIN_10_STILL_PICTURE = 65,
  // Section A.3.2
  MAIN_10_444 = 33,
  MAIN_10_444_STILL_PICTURE = 97,
  // Section A.3.3
  MULTILAYER_MAIN_10 = 17,
  // Section A.3.4
  MULTILAYER_MAIN_10_444 = 49,
  // Section A.3.5
  MAIN_12 = 2,
  MAIN_12_INTRA = 10,
  MAIN_12_STILL_PICTURE = 66,
  MAIN_12_444 = 34,
  MAIN_12_444_INTRA = 42,
  MAIN_12_444_STILL_PICTURE = 98,
  MAIN_16_444 = 35,
  MAIN_16_444_INTRA = 43,
  MAIN_16_444_STILL_PICTURE = 99,
};

void profileTypeToString(enum ProfileType profile, std::string& str);

// Table 6 (Section 7.4.3.6): APS parameters type codes
enum ApsParamsType : uint8_t {
  ALF_APS = 0,
  LMCS_APS = 1,
  SCALING_APS = 2,
};

// Table 9 (Section 7.4.8): sh_slice_type
enum SliceType : uint8_t { SliceType_B = 0, SliceType_P = 1, SliceType_I = 2 };

namespace h266limits {
// Section 7.4.3.3: "The value of vps_max_layers_minus1 shall be less than
// 64" (vps_layer_id is u(6))
const uint32_t VPS_MAX_LAYERS = 64;
// Section 7.4.3.4: sps_max_sublayers_minus1 "shall be in the range of 0 to
// 6, inclusive"
const uint32_t MAX_SUBLAYERS = 7;
// Section 7.4.3.4: "The value of sps_num_subpics_minus1 shall be in the
// range of 0 to MaxSlicesPerAu - 1" (Table A.2: MaxSlicesPerAu is at most
// 1000, for level 6.3)
const uint32_t MAX_SLICES_PER_AU = 1000;
// Section 7.4.3.4: "The value of sps_num_ref_pic_lists[ i ] shall be in the
// range of 0 to 64, inclusive"
const uint32_t MAX_NUM_REF_PIC_LISTS = 64;
// Section 7.4.11: "The value of num_ref_entries[ listIdx ][ rplsIdx ] shall
// be in the range of 0 to MaxDpbSize + 13, inclusive" (MaxDpbSize is 16)
const uint32_t MAX_NUM_REF_ENTRIES = 29;
// Table A.2: MaxTileCols is at most 30 and MaxTilesPerAu at most 990 (level
// 6.3)
const uint32_t MAX_TILE_COLUMNS = 30;
const uint32_t MAX_TILES_PER_AU = 990;
}  // namespace h266limits

std::string NalUnitTypeToString(uint32_t nal_unit_type);

// Slice detector
bool IsSliceSegment(uint32_t nal_unit_type);

bool IsNalUnitTypeIrap(uint32_t nal_unit_type);

bool IsNalUnitTypeVcl(uint32_t nal_unit_type);

bool IsNalUnitTypeNonVcl(uint32_t nal_unit_type);

bool IsNalUnitTypeUnspecified(uint32_t nal_unit_type);

// Methods for parsing RBSP. See section 7.4.2.1 of the H266 spec.
//
// Decoding is simply a matter of finding any 00 00 03 sequence and removing
// the 03 byte (emulation byte).

// Remove any emulation byte escaping from a buffer. This is needed for
// byte-stream format packetization (e.g. Annex B data), but not for
// packet-stream format packetization (e.g. RTP payloads).
std::vector<uint8_t> UnescapeRbsp(const uint8_t* data, size_t length);

// Syntax functions and descriptors) (Section 7.2)
bool byte_aligned(BitBuffer* bit_buffer);
size_t get_current_offset(BitBuffer* bit_buffer);
bool more_rbsp_data(BitBuffer* bit_buffer);
bool rbsp_trailing_bits(BitBuffer* bit_buffer);
bool byte_alignment(BitBuffer* bit_buffer);

// Ceil( Log2( x ) ) (Section 5.7), the length of most u(v) syntax elements.
// Returns 0 for x <= 1.
uint32_t ceil_log2(uint32_t x) noexcept;

#if defined(FDUMP_DEFINE)
// fdump() indentation help
int indent_level_incr(int indent_level);
int indent_level_decr(int indent_level);
void fdump_indent_level(FILE* outfp, int indent_level);
// fdump() marker for a syntax structure that we do not parse yet
void fdump_unimplemented(FILE* outfp, const char* structure);
#endif  // FDUMP_DEFINE

// Report an syntax structure that we do not parse yet, e.g.
//   report_unimplemented("pps_range_extension()", "pps()")
// Every parser bails out through here, so that the message is worded the
// same way everywhere, and so that a caller can tell a bitstream we do not
// support from a bitstream that is broken. The count is process-wide:
// reset it before a parse if you mean to check it after one.
void report_unimplemented(const char* structure, const char* context) noexcept;
uint32_t get_unimplemented_count() noexcept;
void reset_unimplemented_count() noexcept;

// Generic Parsing Options
struct ParsingOptions {
  bool add_offset;
  bool add_length;
  bool add_parsed_length;
  bool add_checksum;
  bool add_resolution;
  ParsingOptions()
      : add_offset(true),
        add_length(true),
        add_parsed_length(true),
        add_checksum(true),
        add_resolution(true) {}
};

class NaluChecksum {
 public:
  // maximum length (in bytes)
  const static int kMaxLength = 32;
  static std::shared_ptr<NaluChecksum> GetNaluChecksum(
      BitBuffer* bit_buffer) noexcept;
  void fdump(char* output, int output_len) const;
  const char* GetChecksum() { return checksum; }
  int GetLength() { return length; }
  std::string GetPrintableChecksum() const;

 private:
  char checksum[kMaxLength];
  int length;
};

// some ffmpeg constants
const uint32_t kMaxWidth = 16888;
const uint32_t kMaxHeight = 16888;

}  // namespace h266nal
