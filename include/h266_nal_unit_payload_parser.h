/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "h266_aps_parser.h"
#include "h266_aud_parser.h"
#include "h266_bitstream_parser_state.h"
#include "h266_common.h"
#include "h266_dci_parser.h"
#include "h266_opi_parser.h"
#include "h266_picture_header_parser.h"
#include "h266_pps_parser.h"
#include "h266_sei_parser.h"
#include "h266_slice_layer_parser.h"
#include "h266_sps_parser.h"
#include "h266_vps_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out an H266 NAL Unit Payload.
class H266NalUnitPayloadParser {
 public:
  // The parsed state of the NAL Unit Payload. Only some select values are
  // stored. Add more as they are actually needed.
  struct NalUnitPayloadState {
    NalUnitPayloadState() = default;
    ~NalUnitPayloadState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    NalUnitPayloadState(const NalUnitPayloadState&) = delete;
    NalUnitPayloadState(NalUnitPayloadState&&) = delete;
    NalUnitPayloadState& operator=(const NalUnitPayloadState&) = delete;
    NalUnitPayloadState& operator=(NalUnitPayloadState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level, uint32_t nal_unit_type,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // Whether the payload of a NAL unit of the given type was parsed. A
    // NAL unit whose payload fails to parse is not fatal (we keep the NAL
    // unit, with an empty payload), so this is how a caller notices.
    // Types whose payload we do not parse at all (e.g. FD_NUT) count as
    // parsed: there is nothing missing.
    bool IsPayloadParsed(uint32_t nal_unit_type) const noexcept;

    std::unique_ptr<struct H266OpiParser::OpiState> opi;
    std::shared_ptr<struct H266DciParser::DciState> dci;
    std::shared_ptr<struct H266VpsParser::VpsState> vps;
    std::shared_ptr<struct H266SpsParser::SpsState> sps;
    std::shared_ptr<struct H266PpsParser::PpsState> pps;
    std::shared_ptr<struct H266ApsParser::ApsState> aps;
    std::shared_ptr<struct H266PictureHeaderParser::PictureHeaderState>
        picture_header;
    std::unique_ptr<struct H266AudParser::AudState> aud;
    std::unique_ptr<struct H266SliceLayerParser::SliceLayerState> slice_layer;
    std::unique_ptr<struct H266SeiRbspParser::SeiRbspState> sei;
  };

  // Unpack RBSP and parse NAL unit payload state from the supplied buffer.
  static std::unique_ptr<NalUnitPayloadState> ParseNalUnitPayload(
      const uint8_t* data, size_t length, uint32_t nal_unit_type,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
  static std::unique_ptr<NalUnitPayloadState> ParseNalUnitPayload(
      BitBuffer* bit_buffer, uint32_t nal_unit_type,
      struct H266BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace h266nal
