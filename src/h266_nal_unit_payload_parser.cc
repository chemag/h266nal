/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_nal_unit_payload_parser.h"

#include <stdio.h>

#include <cstdint>
#include <memory>
#include <vector>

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

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse NAL Unit payload state from the supplied buffer.
std::unique_ptr<H266NalUnitPayloadParser::NalUnitPayloadState>
H266NalUnitPayloadParser::ParseNalUnitPayload(
    const uint8_t* data, size_t length, uint32_t nal_unit_type,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());

  return ParseNalUnitPayload(&bit_buffer, nal_unit_type,
                             bitstream_parser_state);
}

std::unique_ptr<H266NalUnitPayloadParser::NalUnitPayloadState>
H266NalUnitPayloadParser::ParseNalUnitPayload(
    BitBuffer* bit_buffer, uint32_t nal_unit_type,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  // H266 NAL Unit Payload (nal_unit()) parser.
  // Section 7.3.1.1 ("General NAL unit syntax") of the H.266
  // standard for a complete description.
  auto nal_unit_payload = std::make_unique<NalUnitPayloadState>();
  if (bitstream_parser_state == nullptr) {
    return nal_unit_payload;
  }

  // payload (Table 5, Section 7.4.2.2)
  switch (nal_unit_type) {
    case TRAIL_NUT:
    case STSA_NUT:
    case RADL_NUT:
    case RASL_NUT:
    case IDR_W_RADL:
    case IDR_N_LP:
    case CRA_NUT:
    case GDR_NUT:
      // slice_layer_rbsp()
      nal_unit_payload->slice_layer = H266SliceLayerParser::ParseSliceLayer(
          bit_buffer, nal_unit_type, bitstream_parser_state);
      break;
    case RSV_VCL_4:
    case RSV_VCL_5:
    case RSV_VCL_6:
    case RSV_IRAP_11:
      // reserved VCL NAL unit types
      break;
    case OPI_NUT:
      // operating_point_information_rbsp()
      nal_unit_payload->opi = H266OpiParser::ParseOpi(bit_buffer);
      break;
    case DCI_NUT:
      // decoding_capability_information_rbsp()
      nal_unit_payload->dci = H266DciParser::ParseDci(bit_buffer);
      break;
    case VPS_NUT: {
      // video_parameter_set_rbsp()
      nal_unit_payload->vps = H266VpsParser::ParseVps(bit_buffer);
      if (nal_unit_payload->vps != nullptr) {
        uint32_t vps_id = nal_unit_payload->vps->vps_video_parameter_set_id;
        bitstream_parser_state->vps[vps_id] = nal_unit_payload->vps;
      }
      break;
    }
    case SPS_NUT: {
      // seq_parameter_set_rbsp()
      nal_unit_payload->sps = H266SpsParser::ParseSps(bit_buffer);
      if (nal_unit_payload->sps != nullptr) {
        uint32_t sps_id = nal_unit_payload->sps->sps_seq_parameter_set_id;
        bitstream_parser_state->sps[sps_id] = nal_unit_payload->sps;
      }
      break;
    }
    case PPS_NUT: {
      // pic_parameter_set_rbsp()
      nal_unit_payload->pps = H266PpsParser::ParsePps(bit_buffer);
      if (nal_unit_payload->pps != nullptr) {
        uint32_t pps_id = nal_unit_payload->pps->pps_pic_parameter_set_id;
        bitstream_parser_state->pps[pps_id] = nal_unit_payload->pps;
      }
      break;
    }
    case PREFIX_APS_NUT:
    case SUFFIX_APS_NUT:
      // adaptation_parameter_set_rbsp()
      nal_unit_payload->aps = H266ApsParser::ParseAps(bit_buffer);
      bitstream_parser_state->SetAps(nal_unit_payload->aps);
      break;
    case PH_NUT:
      // picture_header_rbsp()
      nal_unit_payload->picture_header =
          H266PictureHeaderParser::ParsePictureHeader(bit_buffer,
                                                      bitstream_parser_state);
      if (nal_unit_payload->picture_header != nullptr) {
        rbsp_trailing_bits(bit_buffer);
        bitstream_parser_state->picture_header =
            nal_unit_payload->picture_header;
      }
      break;
    case AUD_NUT:
      // access_unit_delimiter_rbsp()
      nal_unit_payload->aud = H266AudParser::ParseAud(bit_buffer);
      break;
    case EOS_NUT:
      // end_of_seq_rbsp() (empty)
      break;
    case EOB_NUT:
      // end_of_bitstream_rbsp() (empty)
      break;
    case PREFIX_SEI_NUT:
    case SUFFIX_SEI_NUT:
      // sei_rbsp()
      nal_unit_payload->sei = H266SeiRbspParser::ParseSeiRbsp(bit_buffer);
      break;
    case FD_NUT:
      // filler_data_rbsp()
      // TODO(chemag): add support for filler_data()
      break;
    case RSV_NVCL_26:
    case RSV_NVCL_27:
      // reserved
      break;
    default:
      // unspecified
      break;
  }

  return nal_unit_payload;
}

bool H266NalUnitPayloadParser::NalUnitPayloadState::IsPayloadParsed(
    uint32_t nal_unit_type) const noexcept {
  switch (nal_unit_type) {
    case OPI_NUT:
      return opi != nullptr;
    case DCI_NUT:
      return dci != nullptr;
    case VPS_NUT:
      return vps != nullptr;
    case SPS_NUT:
      return sps != nullptr;
    case PPS_NUT:
      return pps != nullptr;
    case PREFIX_APS_NUT:
    case SUFFIX_APS_NUT:
      return aps != nullptr;
    case PH_NUT:
      return picture_header != nullptr;
    case AUD_NUT:
      return aud != nullptr;
    case PREFIX_SEI_NUT:
    case SUFFIX_SEI_NUT:
      return sei != nullptr;
    default:
      if (IsSliceSegment(nal_unit_type)) {
        return slice_layer != nullptr;
      }
      // a payload we do not parse: nothing is missing
      return true;
  }
}

#ifdef FDUMP_DEFINE
void H266NalUnitPayloadParser::NalUnitPayloadState::fdump(
    FILE* outfp, int indent_level, uint32_t nal_unit_type,
    ParsingOptions parsing_options) const {
  fprintf(outfp, "nal_unit_payload {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  switch (nal_unit_type) {
    case TRAIL_NUT:
    case STSA_NUT:
    case RADL_NUT:
    case RASL_NUT:
    case IDR_W_RADL:
    case IDR_N_LP:
    case CRA_NUT:
    case GDR_NUT:
      if (slice_layer) {
        slice_layer->fdump(outfp, indent_level);
      }
      break;
    case OPI_NUT:
      if (opi) {
        opi->fdump(outfp, indent_level);
      }
      break;
    case DCI_NUT:
      if (dci) {
        dci->fdump(outfp, indent_level);
      }
      break;
    case VPS_NUT:
      if (vps) {
        vps->fdump(outfp, indent_level);
      }
      break;
    case SPS_NUT:
      if (sps) {
        sps->fdump(outfp, indent_level, parsing_options);
      }
      break;
    case PPS_NUT:
      if (pps) {
        pps->fdump(outfp, indent_level);
      }
      break;
    case PREFIX_APS_NUT:
    case SUFFIX_APS_NUT:
      if (aps) {
        aps->fdump(outfp, indent_level);
      }
      break;
    case PH_NUT:
      if (picture_header) {
        picture_header->fdump(outfp, indent_level);
      }
      break;
    case AUD_NUT:
      if (aud) {
        aud->fdump(outfp, indent_level);
      }
      break;
    case PREFIX_SEI_NUT:
    case SUFFIX_SEI_NUT:
      if (sei) {
        sei->fdump(outfp, indent_level);
      }
      break;
    default:
      // reserved, unspecified, or a payload we do not parse (EOS, EOB, FD)
      break;
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
