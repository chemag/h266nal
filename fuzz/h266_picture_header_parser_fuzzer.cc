/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// h266_picture_header_parser_unittest.cc.
// Do not edit directly.

#include "h266_picture_header_parser.h"
#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"


// libfuzzer infra to test the fuzz target
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  // the code below is copied verbatim out of a unit test, where it sits
  // inside "namespace h266nal", and so refers to the project's types
  // unqualified. This entry point cannot: it has to be extern "C" at
  // global scope. Pull the namespace in rather than qualifying each name,
  // which would mean keeping a list of them here.
  using namespace h266nal;  // NOLINT(build/namespaces)
  // a test with no fuzzer::conv markers converts to an empty body
  (void)data;
  (void)size;
  {
  const uint8_t sps_buffer[] = {
      // clang-format off
      0x00, 0x23, 0x02, 0x56, 0x00, 0x00, 0x03, 0x01,
      0x00, 0x00, 0x03, 0x00, 0x00, 0x03, 0x00, 0x58,
      0x80, 0x91, 0x38, 0x80, 0x20, 0x46, 0xf0, 0x00,
      0xd0, 0x20, 0x80, 0x01
      // clang-format on
  };
  const uint8_t pps_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x2c, 0x40, 0x48, 0x89, 0x80, 0x58,
      0x98, 0x80
      // clang-format on
  };
  H266BitstreamParserState bitstream_parser_state;
  auto sps = H266SpsParser::ParseSps(sps_buffer, sizeof(sps_buffer));
  auto pps = H266PpsParser::ParsePps(pps_buffer, sizeof(pps_buffer));
  if (sps != nullptr) {
    bitstream_parser_state.sps[sps->sps_seq_parameter_set_id] = sps;
  }
  if (pps != nullptr) {
    bitstream_parser_state.pps[pps->pps_pic_parameter_set_id] = pps;
  }
  auto picture_header = H266PictureHeaderParser::ParsePictureHeader(
      data, size, &bitstream_parser_state);
  }
  {
  const uint8_t sps_buffer[] = {
      // clang-format off
      0x00, 0x0b, 0x02, 0x20, 0x80, 0x00, 0x80, 0x58,
      0x80, 0x91, 0x1a, 0x80, 0x2f, 0xff, 0xd6, 0x10,
      0x9b, 0x2b, 0x18, 0x20, 0x41, 0x38, 0x21, 0xa2,
      0xe2, 0x22, 0x22, 0x25, 0xf1, 0x11, 0x12, 0xea,
      0x22, 0x22, 0x5d, 0xc4, 0x44, 0x4b, 0x92, 0x22,
      0x22, 0x5c, 0xb1, 0x11, 0x12, 0xe6, 0x88, 0x88,
      0x97, 0x3c, 0x44, 0x45, 0x6f, 0xc9, 0xf9, 0x7f,
      0xcb, 0xfa, 0x97, 0xf7, 0x2f, 0xe4, 0x97, 0xf2,
      0xcb, 0xf9, 0xa5, 0xfc, 0xf2, 0xfe, 0x22, 0x5f,
      0x51, 0x12, 0xfb, 0x88, 0x97, 0xc9, 0x11, 0x2f,
      0x96, 0x22, 0x5f, 0x34, 0x44, 0xbe, 0x78, 0x8a,
      0x19, 0x82, 0x31, 0xe2, 0x80, 0x00, 0x00, 0x03,
      0x00, 0x80, 0x00, 0x00, 0x0f, 0x18, 0x80
      // clang-format on
  };
  const uint8_t pps_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x2c, 0x40, 0x48, 0x88, 0x42, 0x06,
      0x08
      // clang-format on
  };
  H266BitstreamParserState bitstream_parser_state;
  auto sps = H266SpsParser::ParseSps(sps_buffer, sizeof(sps_buffer));
  auto pps = H266PpsParser::ParsePps(pps_buffer, sizeof(pps_buffer));
  if (sps != nullptr) {
    bitstream_parser_state.sps[sps->sps_seq_parameter_set_id] = sps;
  }
  if (pps != nullptr) {
    bitstream_parser_state.pps[pps->pps_pic_parameter_set_id] = pps;
  }
  auto picture_header = H266PictureHeaderParser::ParsePictureHeader(
      data, size, &bitstream_parser_state);
  }
  return 0;
}
