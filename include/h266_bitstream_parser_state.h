/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <map>
#include <memory>

#include "h266_aps_parser.h"
#include "h266_picture_header_parser.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "h266_vps_parser.h"

namespace h266nal {

// A class for keeping the state of a H266 Bitstream.
// The parsed state of the bitstream.
struct H266BitstreamParserState {
  H266BitstreamParserState() = default;
  ~H266BitstreamParserState() = default;
  // disable copy ctor, move ctor, and copy&move assignments
  H266BitstreamParserState(const H266BitstreamParserState&) = delete;
  H266BitstreamParserState(H266BitstreamParserState&&) = delete;
  H266BitstreamParserState& operator=(const H266BitstreamParserState&) = delete;
  H266BitstreamParserState& operator=(H266BitstreamParserState&&) = delete;

  // VPS, SPS, PPS, and APS use shared_ptr because they are referenced by
  // multiple NAL units (e.g., each picture header refers back to its
  // active PPS, which in turn refers to its active SPS and VPS).

  // VPS state
  std::map<uint32_t, std::shared_ptr<struct H266VpsParser::VpsState>> vps;
  // SPS state
  std::map<uint32_t, std::shared_ptr<struct H266SpsParser::SpsState>> sps;
  // PPS state
  std::map<uint32_t, std::shared_ptr<struct H266PpsParser::PpsState>> pps;
  // APS state, one map per aps_params_type (Section 7.4.3.6: APSs of
  // different types have separate aps_adaptation_parameter_set_id value
  // spaces)
  std::map<uint32_t, std::shared_ptr<struct H266ApsParser::ApsState>> alf_aps;
  std::map<uint32_t, std::shared_ptr<struct H266ApsParser::ApsState>> lmcs_aps;
  std::map<uint32_t, std::shared_ptr<struct H266ApsParser::ApsState>>
      scaling_aps;
  // the picture header of the current picture (from the last PH NAL unit,
  // or from the slice header when sh_picture_header_in_slice_header_flag
  // is 1)
  std::shared_ptr<struct H266PictureHeaderParser::PictureHeaderState>
      picture_header;

  // some accessors
  std::shared_ptr<struct H266VpsParser::VpsState> GetVps(uint32_t vps_id) const;
  std::shared_ptr<struct H266SpsParser::SpsState> GetSps(uint32_t sps_id) const;
  std::shared_ptr<struct H266PpsParser::PpsState> GetPps(uint32_t pps_id) const;
  std::shared_ptr<struct H266ApsParser::ApsState> GetAps(
      uint32_t aps_params_type, uint32_t aps_id) const;
  // store a parsed APS in the map of its type
  void SetAps(const std::shared_ptr<struct H266ApsParser::ApsState>& aps);
};

}  // namespace h266nal
