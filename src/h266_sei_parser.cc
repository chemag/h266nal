/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_sei_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)), and of the 2026/01 version of the H.274
// standard (Rec. ITU-T H.274), which specifies most of the SEI messages.
// You can find them on these pages:
// http://www.itu.int/rec/T-REC-H.266
// http://www.itu.int/rec/T-REC-H.274

// Unpack RBSP and parse SEI state from the supplied buffer.
std::unique_ptr<H266SeiMessageParser::SeiMessageState>
H266SeiMessageParser::ParseSei(const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseSei(&bit_buffer);
}

std::unique_ptr<H266SeiMessageParser::SeiMessageState>
H266SeiMessageParser::ParseSei(BitBuffer* bit_buffer) noexcept {
  // H266 SEI NAL Unit (access_unit_delimiter_rbsp()) parser.
  // Section 7.3.6 ("Supplemental enhancement information message syntax") of
  // the H.266 standard for a complete description.

  uint32_t payload_type = 0;
  uint32_t payload_size = 0;
  uint32_t ff_byte = 0xff;
  auto sei_message_state = std::make_unique<SeiMessageState>();

  // ff_byte/last_payload_type_byte  f(8)
  ff_byte = 0xff;
  while (ff_byte == 0xff) {
    if (!bit_buffer->ReadBits(8, ff_byte)) {
      return nullptr;
    }
    if (payload_type > UINT32_MAX - ff_byte) {
      return nullptr;
    }
    payload_type += ff_byte;
  }
  sei_message_state->payload_type = static_cast<SeiType>(payload_type);

  // ff_byte/last_payload_size_byte  f(8)
  ff_byte = 0xff;
  while (ff_byte == 0xff) {
    if (!bit_buffer->ReadBits(8, ff_byte)) {
      return nullptr;
    }
    if (payload_size > UINT32_MAX - ff_byte) {
      return nullptr;
    }
    payload_size += ff_byte;
  }
  sei_message_state->payload_size = payload_size;

  // Section D.2.1: General SEI message syntax
  // TODO(chema): move dispatcher to a separate function
  // TODO(chema): enforce nal_unit_type check
  // sei_payload(payloadType, payloadSize)
  std::unique_ptr<H266SeiPayloadParser> payload_parser = nullptr;
  switch (static_cast<SeiType>(payload_type)) {
    case SeiType::user_data_registered_itu_t_t35:
      payload_parser =
          std::make_unique<H266SeiUserDataRegisteredItuTT35Parser>();
      break;
    case SeiType::user_data_unregistered:
      payload_parser = std::make_unique<H266SeiUserDataUnregisteredParser>();
      break;
    case SeiType::mastering_display_colour_volume:
      payload_parser =
          std::make_unique<H266SeiMasteringDisplayColourVolumeParser>();
      break;
    case SeiType::content_light_level_info:
      payload_parser = std::make_unique<H266SeiContentLightLevelInfoParser>();
      break;
    case SeiType::content_colour_volume:
      payload_parser = std::make_unique<H266SeiContentColourVolumeParser>();
      break;
    case SeiType::alternative_transfer_characteristics:
      payload_parser =
          std::make_unique<H266SeiAlternativeTransferCharacteristicsParser>();
      break;
    case SeiType::ambient_viewing_environment:
      payload_parser =
          std::make_unique<H266SeiAmbientViewingEnvironmentParser>();
      break;
    case SeiType::alpha_channel_info:
      payload_parser = std::make_unique<H266SeiAlphaChannelInfoParser>();
      break;
    case SeiType::decoded_picture_hash:
      payload_parser = std::make_unique<H266SeiDecodedPictureHashParser>();
      break;
    default:
      payload_parser = std::make_unique<H266SeiUnknownParser>();
      break;
  }

  // The payload parsers read at most payload_size bytes. Whatever they
  // leave (a payload we do not parse fully, or the sei_payload() extension
  // bits of Section D.2.1) is skipped, so that the next sei_message() starts
  // at the right place.
  if (bit_buffer->RemainingBitCount() <
      8 * static_cast<uint64_t>(payload_size)) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: sei payload size (%u) larger than the buffer\n",
            payload_size);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  std::vector<uint8_t> payload_buffer(payload_size);
  for (size_t i = 0; i < payload_size; i++) {
    if (!bit_buffer->ReadUInt8(payload_buffer[i])) {
      return nullptr;
    }
  }
  BitBuffer payload_reader(payload_buffer.data(), payload_buffer.size());
  sei_message_state->payload_state =
      payload_parser->parse_payload(&payload_reader, payload_size);
  return sei_message_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiUserDataRegisteredItuTT35Parser::parse_payload(BitBuffer* bit_buffer,
                                                      uint32_t payload_size) {
  // H266 SEI user data ITU T-35 (user_data_registered_itu_t_t35()) parser.
  // Section 8.3.1 ("User data registered by Rec. ITU-T T.35 SEI message
  // syntax") of the H.274 standard for a complete description.
  uint32_t remaining_payload_size = payload_size;
  if (remaining_payload_size == 0) {
    return nullptr;
  }
  auto payload_state =
      std::make_unique<H266SeiUserDataRegisteredItuTT35State>();

  // itu_t_t35_country_code  b(8)
  if (!bit_buffer->ReadUInt8(payload_state->itu_t_t35_country_code)) {
    return nullptr;
  }
  remaining_payload_size--;

  if (payload_state->itu_t_t35_country_code == 0xff) {
    if (remaining_payload_size <= 0) {
      return nullptr;
    }

    // itu_t_t35_country_code_extension_byte  b(8)
    if (!bit_buffer->ReadUInt8(
            payload_state->itu_t_t35_country_code_extension_byte)) {
      return nullptr;
    }
    remaining_payload_size--;
  }

  payload_state->payload.resize(remaining_payload_size);
  for (size_t i = 0; i < payload_state->payload.size(); ++i) {
    // itu_t_t35_payload_byte  b(8)
    if (!bit_buffer->ReadUInt8(payload_state->payload[i])) {
      return nullptr;
    }
  }
  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiUserDataUnregisteredParser::parse_payload(BitBuffer* bit_buffer,
                                                 uint32_t payload_size) {
  uint32_t bits_tmp;

  // H266 SEI user data unregistered (user_data_unregistered()) parser.
  // Section 8.4.1 ("User data unregistered SEI message syntax") of
  // the H.274 standard for a complete description.
  uint32_t remaining_payload_size = payload_size;
  if (remaining_payload_size < 16) {
    return nullptr;
  }
  auto payload_state = std::make_unique<H266SeiUserDataUnregisteredState>();

  // uuid_iso_iec_11578  u(128)
  payload_state->uuid_iso_iec_11578_1 = 0;
  if (!bit_buffer->ReadBits(32, bits_tmp)) {
    return nullptr;
  }
  payload_state->uuid_iso_iec_11578_1 |= static_cast<uint64_t>(bits_tmp) << 32U;
  if (!bit_buffer->ReadBits(32, bits_tmp)) {
    return nullptr;
  }
  payload_state->uuid_iso_iec_11578_1 |= static_cast<uint64_t>(bits_tmp);

  payload_state->uuid_iso_iec_11578_2 = 0;
  if (!bit_buffer->ReadBits(32, bits_tmp)) {
    return nullptr;
  }
  payload_state->uuid_iso_iec_11578_2 |= static_cast<uint64_t>(bits_tmp) << 32U;
  if (!bit_buffer->ReadBits(32, bits_tmp)) {
    return nullptr;
  }
  payload_state->uuid_iso_iec_11578_2 |= static_cast<uint64_t>(bits_tmp);

  remaining_payload_size -= 16;

  payload_state->payload.resize(remaining_payload_size);
  for (size_t i = 0; i < payload_state->payload.size(); ++i) {
    // user_data_payload_byte  b(8)
    if (!bit_buffer->ReadUInt8(payload_state->payload[i])) {
      return nullptr;
    }
  }
  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiAlphaChannelInfoParser::parse_payload(BitBuffer* bit_buffer,
                                             uint32_t payload_size) {
  (void)payload_size;
  // H266 SEI alpha channel info (alpha_channel_info()) parser.
  // Section 8.23.1 ("Alpha channel information SEI message syntax") of
  // the H.274 standard for a complete description.
  auto payload_state = std::make_unique<H266SeiAlphaChannelInfoState>();

  // alpha_channel_cancel_flag  u(1)
  if (!bit_buffer->ReadBits(1, payload_state->alpha_channel_cancel_flag)) {
    return nullptr;
  }

  if (!payload_state->alpha_channel_cancel_flag) {
    // alpha_channel_use_idc  u(3)
    if (!bit_buffer->ReadBits(3, payload_state->alpha_channel_use_idc)) {
      return nullptr;
    }

    // alpha_channel_bit_depth_minus8  u(3)
    if (!bit_buffer->ReadBits(3,
                              payload_state->alpha_channel_bit_depth_minus8)) {
      return nullptr;
    }

    // alpha_transparent_value  u(v)
    // The number of bits used for the representation of the
    // alpha_transparent_value syntax element is
    // alpha_channel_bit_depth_minus8 + 9
    if (!bit_buffer->ReadBits(payload_state->alpha_channel_bit_depth_minus8 + 9,
                              payload_state->alpha_transparent_value)) {
      return nullptr;
    }

    // alpha_opaque_value  u(v)
    // The number of bits used for the representation of the
    // alpha_opaque_value syntax element is alpha_channel_bit_depth_minus8 + 9
    if (!bit_buffer->ReadBits(payload_state->alpha_channel_bit_depth_minus8 + 9,
                              payload_state->alpha_opaque_value)) {
      return nullptr;
    }

    // alpha_channel_incr_flag  u(1)
    if (!bit_buffer->ReadBits(1, payload_state->alpha_channel_incr_flag)) {
      return nullptr;
    }

    // alpha_channel_clip_flag  u(1)
    if (!bit_buffer->ReadBits(1, payload_state->alpha_channel_clip_flag)) {
      return nullptr;
    }

    if (payload_state->alpha_channel_clip_flag) {
      // alpha_channel_clip_type_flag  u(1)
      if (!bit_buffer->ReadBits(1,
                                payload_state->alpha_channel_clip_type_flag)) {
        return nullptr;
      }
    }
  }

  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiMasteringDisplayColourVolumeParser::parse_payload(
    BitBuffer* bit_buffer, uint32_t payload_size) {
  (void)payload_size;
  // H266 SEI mastering display colour volume
  // (mastering_display_colour_volume()) parser. Section 8.9.1 ("Mastering
  // display colour volume SEI message syntax") of the H.274 standard for a
  // complete description.
  auto payload_state =
      std::make_unique<H266SeiMasteringDisplayColourVolumeState>();

  // display_primaries_x[c] and display_primaries_y[c]  u(16) each
  for (int c = 0; c < 3; c++) {
    uint32_t primaries_x, primaries_y;
    if (!bit_buffer->ReadBits(16, primaries_x)) {
      return nullptr;
    }
    payload_state->display_primaries_x[c] = static_cast<uint16_t>(primaries_x);

    if (!bit_buffer->ReadBits(16, primaries_y)) {
      return nullptr;
    }
    payload_state->display_primaries_y[c] = static_cast<uint16_t>(primaries_y);
  }

  // white_point_x  u(16)
  uint32_t white_x, white_y;
  if (!bit_buffer->ReadBits(16, white_x)) {
    return nullptr;
  }
  payload_state->white_point_x = static_cast<uint16_t>(white_x);

  // white_point_y  u(16)
  if (!bit_buffer->ReadBits(16, white_y)) {
    return nullptr;
  }
  payload_state->white_point_y = static_cast<uint16_t>(white_y);

  // max_display_mastering_luminance  u(32)
  if (!bit_buffer->ReadBits(32,
                            payload_state->max_display_mastering_luminance)) {
    return nullptr;
  }

  // min_display_mastering_luminance  u(32)
  if (!bit_buffer->ReadBits(32,
                            payload_state->min_display_mastering_luminance)) {
    return nullptr;
  }

  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiContentLightLevelInfoParser::parse_payload(BitBuffer* bit_buffer,
                                                  uint32_t payload_size) {
  (void)payload_size;
  // H266 SEI content light level info (content_light_level_info()) parser.
  // Section 8.10.1 ("Content light level information SEI message syntax")
  // of the H.274 standard for a complete description.
  auto payload_state = std::make_unique<H266SeiContentLightLevelInfoState>();

  // max_content_light_level  u(16)
  uint32_t max_content_light, max_pic_average;
  if (!bit_buffer->ReadBits(16, max_content_light)) {
    return nullptr;
  }
  payload_state->max_content_light_level =
      static_cast<uint16_t>(max_content_light);

  // max_pic_average_light_level  u(16)
  if (!bit_buffer->ReadBits(16, max_pic_average)) {
    return nullptr;
  }
  payload_state->max_pic_average_light_level =
      static_cast<uint16_t>(max_pic_average);

  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiContentColourVolumeParser::parse_payload(BitBuffer* bit_buffer,
                                                uint32_t payload_size) {
  (void)payload_size;
  // H266 SEI content colour volume (content_colour_volume()) parser.
  // Section 8.14.1 ("Content colour volume SEI message syntax")
  // of the H.274 standard for a complete description.
  auto payload_state = std::make_unique<H266SeiContentColourVolumeState>();

  // ccv_cancel_flag  u(1)
  if (!bit_buffer->ReadBits(1, payload_state->ccv_cancel_flag)) {
    return nullptr;
  }

  if (!payload_state->ccv_cancel_flag) {
    // ccv_persistence_flag  u(1)
    if (!bit_buffer->ReadBits(1, payload_state->ccv_persistence_flag)) {
      return nullptr;
    }

    // ccv_primaries_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, payload_state->ccv_primaries_present_flag)) {
      return nullptr;
    }

    // ccv_min_luminance_value_present_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, payload_state->ccv_min_luminance_value_present_flag)) {
      return nullptr;
    }

    // ccv_max_luminance_value_present_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, payload_state->ccv_max_luminance_value_present_flag)) {
      return nullptr;
    }

    // ccv_avg_luminance_value_present_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, payload_state->ccv_avg_luminance_value_present_flag)) {
      return nullptr;
    }

    // ccv_reserved_zero_2bits  u(2)
    if (!bit_buffer->ReadBits(2, payload_state->ccv_reserved_zero_2bits)) {
      return nullptr;
    }

    if (payload_state->ccv_primaries_present_flag) {
      for (int c = 0; c < 3; c++) {
        // ccv_primaries_x[c]  i(32)
        uint32_t primaries_x;
        if (!bit_buffer->ReadBits(32, primaries_x)) {
          return nullptr;
        }
        payload_state->ccv_primaries_x[c] = static_cast<int32_t>(primaries_x);

        // ccv_primaries_y[c]  i(32)
        uint32_t primaries_y;
        if (!bit_buffer->ReadBits(32, primaries_y)) {
          return nullptr;
        }
        payload_state->ccv_primaries_y[c] = static_cast<int32_t>(primaries_y);
      }
    }

    if (payload_state->ccv_min_luminance_value_present_flag) {
      // ccv_min_luminance_value  u(32)
      if (!bit_buffer->ReadBits(32, payload_state->ccv_min_luminance_value)) {
        return nullptr;
      }
    }

    if (payload_state->ccv_max_luminance_value_present_flag) {
      // ccv_max_luminance_value  u(32)
      if (!bit_buffer->ReadBits(32, payload_state->ccv_max_luminance_value)) {
        return nullptr;
      }
    }

    if (payload_state->ccv_avg_luminance_value_present_flag) {
      // ccv_avg_luminance_value  u(32)
      if (!bit_buffer->ReadBits(32, payload_state->ccv_avg_luminance_value)) {
        return nullptr;
      }
    }
  }

  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiAlternativeTransferCharacteristicsParser::parse_payload(
    BitBuffer* bit_buffer, uint32_t payload_size) {
  (void)payload_size;
  // H266 SEI alternative transfer characteristics
  // (alternative_transfer_characteristics()) parser.
  // Section 8.12.1 ("Alternative transfer characteristics information SEI
  // message syntax") of the H.274 standard for a complete description.
  auto payload_state =
      std::make_unique<H266SeiAlternativeTransferCharacteristicsState>();

  // preferred_transfer_characteristics  u(8)
  uint32_t preferred_transfer_char;
  if (!bit_buffer->ReadBits(8, preferred_transfer_char)) {
    return nullptr;
  }
  payload_state->preferred_transfer_characteristics =
      static_cast<uint8_t>(preferred_transfer_char);

  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiAmbientViewingEnvironmentParser::parse_payload(BitBuffer* bit_buffer,
                                                      uint32_t payload_size) {
  (void)payload_size;
  // H266 SEI ambient viewing environment
  // (ambient_viewing_environment()) parser.
  // Section 8.13.1 ("Ambient viewing environment SEI message syntax")
  // of the H.274 standard for a complete description.
  auto payload_state =
      std::make_unique<H266SeiAmbientViewingEnvironmentState>();

  // ambient_illuminance  u(32)
  uint32_t ambient_illuminance;
  if (!bit_buffer->ReadBits(32, ambient_illuminance)) {
    return nullptr;
  }
  payload_state->ambient_illuminance = ambient_illuminance;

  // ambient_light_x  u(16)
  uint32_t ambient_light_x;
  if (!bit_buffer->ReadBits(16, ambient_light_x)) {
    return nullptr;
  }
  payload_state->ambient_light_x = static_cast<uint16_t>(ambient_light_x);

  // ambient_light_y  u(16)
  uint32_t ambient_light_y;
  if (!bit_buffer->ReadBits(16, ambient_light_y)) {
    return nullptr;
  }
  payload_state->ambient_light_y = static_cast<uint16_t>(ambient_light_y);

  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiUnknownParser::parse_payload(BitBuffer* bit_buffer,
                                    uint32_t payload_size) {
  // We have no specific details for this sei, just keep all the bytes
  // in a payload buffer.
  uint32_t remaining_payload_size = payload_size;
  if (remaining_payload_size == 0) {
    return nullptr;
  }
  auto payload_state = std::make_unique<H266SeiUnknownState>();
  payload_state->payload.resize(remaining_payload_size);
  for (size_t i = 0; i < payload_state->payload.size(); ++i) {
    if (!bit_buffer->ReadUInt8(payload_state->payload[i])) {
      return nullptr;
    }
  }
  return payload_state;
}

std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState>
H266SeiDecodedPictureHashParser::parse_payload(BitBuffer* bit_buffer,
                                               uint32_t payload_size) {
  (void)payload_size;
  // H266 SEI decoded picture hash (decoded_picture_hash()) parser.
  // Section 8.8.1 ("Decoded picture hash SEI message syntax") of
  // the H.274 standard for a complete description.
  auto payload_state = std::make_unique<H266SeiDecodedPictureHashState>();

  // dph_sei_hash_type  u(8)
  if (!bit_buffer->ReadBits(8, payload_state->dph_sei_hash_type)) {
    return nullptr;
  }

  // dph_sei_single_component_flag  u(1)
  if (!bit_buffer->ReadBits(1, payload_state->dph_sei_single_component_flag)) {
    return nullptr;
  }

  // dph_sei_reserved_zero_7bits  u(7)
  if (!bit_buffer->ReadBits(7, payload_state->dph_sei_reserved_zero_7bits)) {
    return nullptr;
  }

  uint32_t bits_tmp;
  for (uint32_t cIdx = 0;
       cIdx < (payload_state->dph_sei_single_component_flag ? 1u : 3u);
       cIdx++) {
    if (payload_state->dph_sei_hash_type == 0) {
      payload_state->dph_sei_picture_md5.emplace_back();
      for (uint32_t i = 0; i < 16; i++) {
        // dph_sei_picture_md5[ cIdx ][ i ]  b(8)
        if (!bit_buffer->ReadBits(8, bits_tmp)) {
          return nullptr;
        }
        payload_state->dph_sei_picture_md5.back().push_back(bits_tmp);
      }
    } else if (payload_state->dph_sei_hash_type == 1) {
      // dph_sei_picture_crc[ cIdx ]  u(16)
      if (!bit_buffer->ReadBits(16, bits_tmp)) {
        return nullptr;
      }
      payload_state->dph_sei_picture_crc.push_back(bits_tmp);
    } else if (payload_state->dph_sei_hash_type == 2) {
      // dph_sei_picture_checksum[ cIdx ]  u(32)
      if (!bit_buffer->ReadBits(32, bits_tmp)) {
        return nullptr;
      }
      payload_state->dph_sei_picture_checksum.push_back(bits_tmp);
    }
  }
  return payload_state;
}

// Unpack RBSP and parse SEI RBSP state from the supplied buffer.
std::unique_ptr<H266SeiRbspParser::SeiRbspState>
H266SeiRbspParser::ParseSeiRbsp(const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseSeiRbsp(&bit_buffer);
}

std::unique_ptr<H266SeiRbspParser::SeiRbspState>
H266SeiRbspParser::ParseSeiRbsp(BitBuffer* bit_buffer) noexcept {
  // H266 SEI RBSP (sei_rbsp()) parser.
  // Section 7.3.2.9 ("Supplemental enhancement information RBSP syntax") of
  // the H.266 standard for a complete description.
  auto sei_rbsp = std::make_unique<SeiRbspState>();

  do {
    // sei_message()
    auto sei_message = H266SeiMessageParser::ParseSei(bit_buffer);
    if (sei_message == nullptr) {
      return nullptr;
    }
    sei_rbsp->sei_message.push_back(std::move(sei_message));
  } while (more_rbsp_data(bit_buffer));

  rbsp_trailing_bits(bit_buffer);

  return sei_rbsp;
}

#ifdef FDUMP_DEFINE

void H266SeiMessageParser::SeiMessageState::fdump(FILE* outfp,
                                                  int indent_level) const {
  fprintf(outfp, "sei message {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "payload_type: %i", static_cast<int>(payload_type));

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "payload_size: %u", payload_size);

  if (payload_state != nullptr) {
    fdump_indent_level(outfp, indent_level);
    payload_state->fdump(outfp, indent_level);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiUserDataRegisteredItuTT35Parser::
    H266SeiUserDataRegisteredItuTT35State::fdump(FILE* outfp,
                                                 int indent_level) const {
  fprintf(outfp, "user_data_registered_itu_t_t35 {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "itu_t_t35_country_code: %i", itu_t_t35_country_code);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "itu_t_t35_country_code_extension_byte: %i",
          itu_t_t35_country_code_extension_byte);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "payload_size: %zu", payload.size());

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "payload {");
  for (const uint8_t& v : payload) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiUserDataUnregisteredParser::H266SeiUserDataUnregisteredState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "user_data_unregistered {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  // this is an UUID: 4-2-2-2-6 structure
  fprintf(outfp,
          "uuid_iso_iec_11578: %08" PRIx64 "-%04" PRIx64 "-%04" PRIx64
          "-%04" PRIx64 "-%012" PRIx64,
          uuid_iso_iec_11578_1 >> 32U, (uuid_iso_iec_11578_1 >> 16U) & 0xffffU,
          uuid_iso_iec_11578_1 & 0xffffU, uuid_iso_iec_11578_2 >> 48U,
          uuid_iso_iec_11578_2 & 0x0000ffffffffffffU);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "payload_size: %zu", payload.size());

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "payload {");
  for (const uint8_t& v : payload) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiAlphaChannelInfoParser::H266SeiAlphaChannelInfoState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "alpha_channel_info {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "alpha_channel_cancel_flag: %i", alpha_channel_cancel_flag);

  if (!alpha_channel_cancel_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alpha_channel_use_idc: %i", alpha_channel_use_idc);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alpha_channel_bit_depth_minus8: %i",
            alpha_channel_bit_depth_minus8);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alpha_transparent_value: %i", alpha_transparent_value);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alpha_opaque_value: %i", alpha_opaque_value);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alpha_channel_incr_flag: %i", alpha_channel_incr_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "alpha_channel_clip_flag: %i", alpha_channel_clip_flag);

    if (alpha_channel_clip_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "alpha_channel_clip_type_flag: %i",
              alpha_channel_clip_type_flag);
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiMasteringDisplayColourVolumeParser::
    H266SeiMasteringDisplayColourVolumeState::fdump(FILE* outfp,
                                                    int indent_level) const {
  fprintf(outfp, "mastering_display_colour_volume {");
  indent_level = indent_level_incr(indent_level);

  for (int c = 0; c < 3; c++) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "display_primaries[%d]_x: %u (%.5f)", c,
            display_primaries_x[c], display_primaries_x[c] * 0.00002);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "display_primaries[%d]_y: %u (%.5f)", c,
            display_primaries_y[c], display_primaries_y[c] * 0.00002);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "white_point_x: %u (%.5f)", white_point_x,
          white_point_x * 0.00002);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "white_point_y: %u (%.5f)", white_point_y,
          white_point_y * 0.00002);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "max_display_mastering_luminance: %u (%.4f cd/m^2)",
          max_display_mastering_luminance,
          max_display_mastering_luminance * 0.0001);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "min_display_mastering_luminance: %u (%.4f cd/m^2)",
          min_display_mastering_luminance,
          min_display_mastering_luminance * 0.0001);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiContentLightLevelInfoParser::H266SeiContentLightLevelInfoState::
    fdump(FILE* outfp, int indent_level) const {
  fprintf(outfp, "content_light_level_info {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "max_content_light_level: %u cd/m^2", max_content_light_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "max_pic_average_light_level: %u cd/m^2",
          max_pic_average_light_level);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiContentColourVolumeParser::H266SeiContentColourVolumeState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "content_colour_volume {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ccv_cancel_flag: %u", ccv_cancel_flag);

  if (!ccv_cancel_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ccv_persistence_flag: %u", ccv_persistence_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ccv_primaries_present_flag: %u",
            ccv_primaries_present_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ccv_min_luminance_value_present_flag: %u",
            ccv_min_luminance_value_present_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ccv_max_luminance_value_present_flag: %u",
            ccv_max_luminance_value_present_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ccv_avg_luminance_value_present_flag: %u",
            ccv_avg_luminance_value_present_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ccv_reserved_zero_2bits: %u", ccv_reserved_zero_2bits);

    if (ccv_primaries_present_flag) {
      for (int c = 0; c < 3; c++) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ccv_primaries_x[%d]: %d", c, ccv_primaries_x[c]);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ccv_primaries_y[%d]: %d", c, ccv_primaries_y[c]);
      }
    }

    if (ccv_min_luminance_value_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ccv_min_luminance_value: %u", ccv_min_luminance_value);
    }

    if (ccv_max_luminance_value_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ccv_max_luminance_value: %u", ccv_max_luminance_value);
    }

    if (ccv_avg_luminance_value_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ccv_avg_luminance_value: %u", ccv_avg_luminance_value);
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiAlternativeTransferCharacteristicsParser::
    H266SeiAlternativeTransferCharacteristicsState::fdump(
        FILE* outfp, int indent_level) const {
  fprintf(outfp, "alternative_transfer_characteristics {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "preferred_transfer_characteristics: %u",
          preferred_transfer_characteristics);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiAmbientViewingEnvironmentParser::
    H266SeiAmbientViewingEnvironmentState::fdump(FILE* outfp,
                                                 int indent_level) const {
  fprintf(outfp, "ambient_viewing_environment {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ambient_illuminance: %u", ambient_illuminance);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ambient_light_x: %u", ambient_light_x);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ambient_light_y: %u", ambient_light_y);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiUnknownParser::H266SeiUnknownState::fdump(FILE* outfp,
                                                      int indent_level) const {
  fprintf(outfp, "unimplemented {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "payload_size: %zu ", payload.size());

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "payload {");
  for (const uint8_t& v : payload) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
void H266SeiDecodedPictureHashParser::H266SeiDecodedPictureHashState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "decoded_picture_hash {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dph_sei_hash_type: %u", dph_sei_hash_type);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dph_sei_single_component_flag: %u",
          dph_sei_single_component_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "dph_sei_reserved_zero_7bits: %u",
          dph_sei_reserved_zero_7bits);

  if (dph_sei_hash_type == 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "dph_sei_picture_md5 {");
    for (const std::vector<uint32_t>& vv : dph_sei_picture_md5) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");
  } else if (dph_sei_hash_type == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "dph_sei_picture_crc {");
    for (const uint32_t& v : dph_sei_picture_crc) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  } else if (dph_sei_hash_type == 2) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "dph_sei_picture_checksum {");
    for (const uint32_t& v : dph_sei_picture_checksum) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void H266SeiRbspParser::SeiRbspState::fdump(FILE* outfp,
                                            int indent_level) const {
  fprintf(outfp, "sei_rbsp {");
  indent_level = indent_level_incr(indent_level);

  for (const auto& v : sei_message) {
    fdump_indent_level(outfp, indent_level);
    v->fdump(outfp, indent_level);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
