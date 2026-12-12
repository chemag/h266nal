/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "rtc_common.h"

namespace h266nal {

// clang-tidy suggests narrowing this to int16_t, since the enumerators
// span -1 to 227. They are not the domain: payload_type is accumulated
// from the bitstream as a uint32_t (Section 7.3.6) and cast in whole, so
// an unrecognised type above 32767 would be truncated rather than
// carried through as unknown. The base type is also part of the mangled
// name of anything taking a SeiType, so narrowing it breaks the ABI.
// NOLINTNEXTLINE(performance-enum-size)
// Section D.2.1: SEI payload types
enum class SeiType {
  buffering_period = 0,
  pic_timing = 1,
  filler_payload = 3,
  user_data_registered_itu_t_t35 = 4,
  user_data_unregistered = 5,
  film_grain_characteristics = 19,
  frame_packing_arrangement = 45,
  display_orientation = 47,
  green_metadata = 56,
  parameter_sets_inclusion_indication = 129,
  decoding_unit_info = 130,
  decoded_picture_hash = 132,
  scalable_nesting = 133,
  mastering_display_colour_volume = 137,
  colour_transform_info = 142,
  content_light_level_info = 144,
  dependent_rap_indication = 145,
  alternative_transfer_characteristics = 147,
  ambient_viewing_environment = 148,
  content_colour_volume = 149,
  equirectangular_projection = 150,
  generalized_cubemap_projection = 153,
  sphere_rotation = 154,
  regionwise_packing = 155,
  omni_viewport = 156,
  alpha_channel_info = 165,
  frame_field_info = 168,
  depth_representation_info = 177,
  multiview_acquisition_info = 179,
  multiview_view_position = 180,
  sei_manifest = 200,
  sei_prefix_indication = 201,
  annotated_regions = 202,
  subpic_level_info = 203,
  sample_aspect_ratio_info = 204,
  shutter_interval_info = 205,
  extended_drap_indication = 206,
  constrained_rasl_encoding_indication = 207,
  scalability_dimension_info = 208,
  vdi_sei_envelope = 209,
  nn_post_filter_characteristics = 210,
  nn_post_filter_activation = 211,
  phase_indication = 212,
  sei_processing_order = 213,
  processing_order_nesting = 214,
  encoder_optimization_info = 215,
  source_picture_timing_info = 216,
  object_mask_info = 217,
  modality_info = 218,
  text_description = 219,
  digitally_signed_content_initialization = 220,
  digitally_signed_content_selection = 221,
  digitally_signed_content_verification = 222,
  generative_face_video = 223,
  generative_enhancement_face_video = 224,
  ai_usage_restrictions_request = 225,
  packed_regions_info = 226,
  image_format_metadata = 227,
  unknown = -1
};

// classes for parsing out a supplemental enhancement information (SEI) data
// from an H266 NALU.

class H266SeiPayloadParser {
 public:
  H266SeiPayloadParser() = default;
  virtual ~H266SeiPayloadParser() = default;
  // disable copy ctor, move ctor, and copy&move assignments
  H266SeiPayloadParser(const H266SeiPayloadParser&) = delete;
  H266SeiPayloadParser(H266SeiPayloadParser&&) = delete;
  H266SeiPayloadParser& operator=(const H266SeiPayloadParser&) = delete;
  H266SeiPayloadParser& operator=(H266SeiPayloadParser&&) = delete;

  struct H266SeiPayloadState {
    H266SeiPayloadState() = default;
    virtual ~H266SeiPayloadState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiPayloadState(const H266SeiPayloadState&) = delete;
    H266SeiPayloadState(H266SeiPayloadState&&) = delete;
    H266SeiPayloadState& operator=(const H266SeiPayloadState&) = delete;
    H266SeiPayloadState& operator=(H266SeiPayloadState&&) = delete;
#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const = 0;
#endif  // FDUMP_DEFINE
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size) = 0;
};

class H266SeiUserDataRegisteredItuTT35Parser : public H266SeiPayloadParser {
 public:
  struct H266SeiUserDataRegisteredItuTT35State
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiUserDataRegisteredItuTT35State() = default;
    virtual ~H266SeiUserDataRegisteredItuTT35State() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiUserDataRegisteredItuTT35State(
        const H266SeiUserDataRegisteredItuTT35State&) = delete;
    H266SeiUserDataRegisteredItuTT35State(
        H266SeiUserDataRegisteredItuTT35State&&) = delete;
    H266SeiUserDataRegisteredItuTT35State& operator=(
        const H266SeiUserDataRegisteredItuTT35State&) = delete;
    H266SeiUserDataRegisteredItuTT35State& operator=(
        H266SeiUserDataRegisteredItuTT35State&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    uint8_t itu_t_t35_country_code = 0;
    uint8_t itu_t_t35_country_code_extension_byte = 0;
    std::vector<uint8_t> payload;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiUserDataUnregisteredParser : public H266SeiPayloadParser {
 public:
  struct H266SeiUserDataUnregisteredState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiUserDataUnregisteredState() = default;
    virtual ~H266SeiUserDataUnregisteredState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiUserDataUnregisteredState(const H266SeiUserDataUnregisteredState&) =
        delete;
    H266SeiUserDataUnregisteredState(H266SeiUserDataUnregisteredState&&) =
        delete;
    H266SeiUserDataUnregisteredState& operator=(
        const H266SeiUserDataUnregisteredState&) = delete;
    H266SeiUserDataUnregisteredState& operator=(
        H266SeiUserDataUnregisteredState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    uint64_t uuid_iso_iec_11578_1 = 0;
    uint64_t uuid_iso_iec_11578_2 = 0;
    std::vector<uint8_t> payload;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiAlphaChannelInfoParser : public H266SeiPayloadParser {
 public:
  struct H266SeiAlphaChannelInfoState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiAlphaChannelInfoState() = default;
    virtual ~H266SeiAlphaChannelInfoState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiAlphaChannelInfoState(const H266SeiAlphaChannelInfoState&) = delete;
    H266SeiAlphaChannelInfoState(H266SeiAlphaChannelInfoState&&) = delete;
    H266SeiAlphaChannelInfoState& operator=(
        const H266SeiAlphaChannelInfoState&) = delete;
    H266SeiAlphaChannelInfoState& operator=(H266SeiAlphaChannelInfoState&&) =
        delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    uint32_t alpha_channel_cancel_flag = 0;
    uint32_t alpha_channel_use_idc = 0;
    uint32_t alpha_channel_bit_depth_minus8 = 0;
    uint32_t alpha_transparent_value = 0;
    uint32_t alpha_opaque_value = 0;
    uint32_t alpha_channel_incr_flag = 0;
    uint32_t alpha_channel_clip_flag = 0;
    uint32_t alpha_channel_clip_type_flag = 0;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiMasteringDisplayColourVolumeParser : public H266SeiPayloadParser {
 public:
  struct H266SeiMasteringDisplayColourVolumeState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiMasteringDisplayColourVolumeState() = default;
    virtual ~H266SeiMasteringDisplayColourVolumeState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiMasteringDisplayColourVolumeState(
        const H266SeiMasteringDisplayColourVolumeState&) = delete;
    H266SeiMasteringDisplayColourVolumeState(
        H266SeiMasteringDisplayColourVolumeState&&) = delete;
    H266SeiMasteringDisplayColourVolumeState& operator=(
        const H266SeiMasteringDisplayColourVolumeState&) = delete;
    H266SeiMasteringDisplayColourVolumeState& operator=(
        H266SeiMasteringDisplayColourVolumeState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    // Display primaries x and y coordinates (0.00002 increments)
    uint16_t display_primaries_x[3] = {0};
    uint16_t display_primaries_y[3] = {0};
    // White point x and y coordinates (0.00002 increments)
    uint16_t white_point_x = 0;
    uint16_t white_point_y = 0;
    // Max and min display mastering luminance (0.0001 cd/m^2)
    uint32_t max_display_mastering_luminance = 0;
    uint32_t min_display_mastering_luminance = 0;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiContentLightLevelInfoParser : public H266SeiPayloadParser {
 public:
  struct H266SeiContentLightLevelInfoState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiContentLightLevelInfoState() = default;
    virtual ~H266SeiContentLightLevelInfoState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiContentLightLevelInfoState(
        const H266SeiContentLightLevelInfoState&) = delete;
    H266SeiContentLightLevelInfoState(H266SeiContentLightLevelInfoState&&) =
        delete;
    H266SeiContentLightLevelInfoState& operator=(
        const H266SeiContentLightLevelInfoState&) = delete;
    H266SeiContentLightLevelInfoState& operator=(
        H266SeiContentLightLevelInfoState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    // Max content light level (1 cd/m^2)
    uint16_t max_content_light_level = 0;
    // Max picture average light level (1 cd/m^2)
    uint16_t max_pic_average_light_level = 0;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiContentColourVolumeParser : public H266SeiPayloadParser {
 public:
  struct H266SeiContentColourVolumeState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiContentColourVolumeState() = default;
    virtual ~H266SeiContentColourVolumeState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiContentColourVolumeState(const H266SeiContentColourVolumeState&) =
        delete;
    H266SeiContentColourVolumeState(H266SeiContentColourVolumeState&&) = delete;
    H266SeiContentColourVolumeState& operator=(
        const H266SeiContentColourVolumeState&) = delete;
    H266SeiContentColourVolumeState& operator=(
        H266SeiContentColourVolumeState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    uint32_t ccv_cancel_flag = 0;
    uint32_t ccv_persistence_flag = 0;
    uint32_t ccv_primaries_present_flag = 0;
    uint32_t ccv_min_luminance_value_present_flag = 0;
    uint32_t ccv_max_luminance_value_present_flag = 0;
    uint32_t ccv_avg_luminance_value_present_flag = 0;
    uint32_t ccv_reserved_zero_2bits = 0;
    int32_t ccv_primaries_x[3] = {0};
    int32_t ccv_primaries_y[3] = {0};
    uint32_t ccv_min_luminance_value = 0;
    uint32_t ccv_max_luminance_value = 0;
    uint32_t ccv_avg_luminance_value = 0;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiAlternativeTransferCharacteristicsParser
    : public H266SeiPayloadParser {
 public:
  struct H266SeiAlternativeTransferCharacteristicsState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiAlternativeTransferCharacteristicsState() = default;
    virtual ~H266SeiAlternativeTransferCharacteristicsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiAlternativeTransferCharacteristicsState(
        const H266SeiAlternativeTransferCharacteristicsState&) = delete;
    H266SeiAlternativeTransferCharacteristicsState(
        H266SeiAlternativeTransferCharacteristicsState&&) = delete;
    H266SeiAlternativeTransferCharacteristicsState& operator=(
        const H266SeiAlternativeTransferCharacteristicsState&) = delete;
    H266SeiAlternativeTransferCharacteristicsState& operator=(
        H266SeiAlternativeTransferCharacteristicsState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    // Preferred transfer characteristics
    uint8_t preferred_transfer_characteristics = 0;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiAmbientViewingEnvironmentParser : public H266SeiPayloadParser {
 public:
  struct H266SeiAmbientViewingEnvironmentState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiAmbientViewingEnvironmentState() = default;
    virtual ~H266SeiAmbientViewingEnvironmentState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiAmbientViewingEnvironmentState(
        const H266SeiAmbientViewingEnvironmentState&) = delete;
    H266SeiAmbientViewingEnvironmentState(
        H266SeiAmbientViewingEnvironmentState&&) = delete;
    H266SeiAmbientViewingEnvironmentState& operator=(
        const H266SeiAmbientViewingEnvironmentState&) = delete;
    H266SeiAmbientViewingEnvironmentState& operator=(
        H266SeiAmbientViewingEnvironmentState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    // Ambient illuminance in units of 1/10000 lux
    uint32_t ambient_illuminance = 0;
    // Normalized x chromaticity coordinate of ambient light (0.00002
    // increments)
    uint16_t ambient_light_x = 0;
    // Normalized y chromaticity coordinate of ambient light (0.00002
    // increments)
    uint16_t ambient_light_y = 0;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiDecodedPictureHashParser : public H266SeiPayloadParser {
 public:
  struct H266SeiDecodedPictureHashState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiDecodedPictureHashState() = default;
    virtual ~H266SeiDecodedPictureHashState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiDecodedPictureHashState(const H266SeiDecodedPictureHashState&) =
        delete;
    H266SeiDecodedPictureHashState(H266SeiDecodedPictureHashState&&) = delete;
    H266SeiDecodedPictureHashState& operator=(
        const H266SeiDecodedPictureHashState&) = delete;
    H266SeiDecodedPictureHashState& operator=(
        H266SeiDecodedPictureHashState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    uint32_t dph_sei_hash_type = 0;
    uint32_t dph_sei_single_component_flag = 0;
    uint32_t dph_sei_reserved_zero_7bits = 0;
    // one row per colour component
    std::vector<std::vector<uint32_t>> dph_sei_picture_md5;
    std::vector<uint32_t> dph_sei_picture_crc;
    std::vector<uint32_t> dph_sei_picture_checksum;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiUnknownParser : public H266SeiPayloadParser {
 public:
  struct H266SeiUnknownState
      : public H266SeiPayloadParser::H266SeiPayloadState {
    H266SeiUnknownState() = default;
    virtual ~H266SeiUnknownState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    H266SeiUnknownState(const H266SeiUnknownState&) = delete;
    H266SeiUnknownState(H266SeiUnknownState&&) = delete;
    H266SeiUnknownState& operator=(const H266SeiUnknownState&) = delete;
    H266SeiUnknownState& operator=(H266SeiUnknownState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE
    std::vector<uint8_t> payload;
  };
  virtual std::unique_ptr<H266SeiPayloadState> parse_payload(
      BitBuffer* bit_buffer, uint32_t payload_size);
};

class H266SeiMessageParser {
 public:
  // The parsed state of the SEI.
  struct SeiMessageState {
    SeiMessageState() = default;
    virtual ~SeiMessageState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SeiMessageState(const SeiMessageState&) = delete;
    SeiMessageState(SeiMessageState&&) = delete;
    SeiMessageState& operator=(const SeiMessageState&) = delete;
    SeiMessageState& operator=(SeiMessageState&&) = delete;

#ifdef FDUMP_DEFINE
    virtual void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    SeiType payload_type = SeiType::unknown;
    uint32_t payload_size = 0;
    std::unique_ptr<H266SeiPayloadParser::H266SeiPayloadState> payload_state;
  };

  static std::unique_ptr<H266SeiMessageParser::SeiMessageState> ParseSei(
      BitBuffer* bit_buffer) noexcept;
  static std::unique_ptr<H266SeiMessageParser::SeiMessageState> ParseSei(
      const uint8_t* data, size_t length) noexcept;
};

// A class for parsing out a supplemental enhancement information RBSP
// (sei_rbsp(), Section 7.3.2.9: one or more sei_message()) from an H266
// NALU.
class H266SeiRbspParser {
 public:
  // The parsed state of the SEI RBSP.
  struct SeiRbspState {
    SeiRbspState() = default;
    ~SeiRbspState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SeiRbspState(const SeiRbspState&) = delete;
    SeiRbspState(SeiRbspState&&) = delete;
    SeiRbspState& operator=(const SeiRbspState&) = delete;
    SeiRbspState& operator=(SeiRbspState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    std::vector<std::unique_ptr<struct H266SeiMessageParser::SeiMessageState>>
        sei_message;
  };

  static std::unique_ptr<SeiRbspState> ParseSeiRbsp(
      BitBuffer* bit_buffer) noexcept;
  static std::unique_ptr<SeiRbspState> ParseSeiRbsp(const uint8_t* data,
                                                    size_t length) noexcept;
};

}  // namespace h266nal
