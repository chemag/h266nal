/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_bitstream_parser_state.h"

#include <stdio.h>

#include <cstdint>
#include <memory>

#include "h266_aps_parser.h"
#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "h266_vps_parser.h"

namespace {
typedef std::shared_ptr<struct h266nal::H266VpsParser::VpsState>
    SharedPtrVpsState;
typedef std::shared_ptr<struct h266nal::H266SpsParser::SpsState>
    SharedPtrSpsState;
typedef std::shared_ptr<struct h266nal::H266PpsParser::PpsState>
    SharedPtrPpsState;
typedef std::shared_ptr<struct h266nal::H266ApsParser::ApsState>
    SharedPtrApsState;
}  // namespace

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

std::shared_ptr<struct H266VpsParser::VpsState>
H266BitstreamParserState::GetVps(uint32_t vps_id) const {
  // check the VPS exists in the bitstream parser state
  auto it = vps.find(vps_id);
  if (it == vps.end()) {
    return SharedPtrVpsState(nullptr);
  }
  return SharedPtrVpsState(it->second);
}

std::shared_ptr<struct H266SpsParser::SpsState>
H266BitstreamParserState::GetSps(uint32_t sps_id) const {
  // check the SPS exists in the bitstream parser state
  auto it = sps.find(sps_id);
  if (it == sps.end()) {
    return SharedPtrSpsState(nullptr);
  }
  return SharedPtrSpsState(it->second);
}

std::shared_ptr<struct H266PpsParser::PpsState>
H266BitstreamParserState::GetPps(uint32_t pps_id) const {
  // check the PPS exists in the bitstream parser state
  auto it = pps.find(pps_id);
  if (it == pps.end()) {
    return SharedPtrPpsState(nullptr);
  }
  return SharedPtrPpsState(it->second);
}

std::shared_ptr<struct H266ApsParser::ApsState>
H266BitstreamParserState::GetAps(uint32_t aps_params_type,
                                 uint32_t aps_id) const {
  const std::map<uint32_t, SharedPtrApsState>* aps_map = nullptr;
  switch (aps_params_type) {
    case ALF_APS:
      aps_map = &alf_aps;
      break;
    case LMCS_APS:
      aps_map = &lmcs_aps;
      break;
    case SCALING_APS:
      aps_map = &scaling_aps;
      break;
    default:
      return SharedPtrApsState(nullptr);
  }
  // check the APS exists in the bitstream parser state
  auto it = aps_map->find(aps_id);
  if (it == aps_map->end()) {
    return SharedPtrApsState(nullptr);
  }
  return SharedPtrApsState(it->second);
}

void H266BitstreamParserState::SetAps(
    const std::shared_ptr<struct H266ApsParser::ApsState>& aps) {
  if (aps == nullptr) {
    return;
  }
  switch (aps->aps_params_type) {
    case ALF_APS:
      alf_aps[aps->aps_adaptation_parameter_set_id] = aps;
      break;
    case LMCS_APS:
      lmcs_aps[aps->aps_adaptation_parameter_set_id] = aps;
      break;
    case SCALING_APS:
      scaling_aps[aps->aps_adaptation_parameter_set_id] = aps;
      break;
    default:
      break;
  }
}

}  // namespace h266nal
