/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_sei_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266SeiRbspParserTest : public ::testing::Test {
 public:
  H266SeiRbspParserTest() {}
  ~H266SeiRbspParserTest() override {}
};

TEST_F(H266SeiRbspParserTest, TestSampleMasteringDisplayColourVolume) {
  // prefix SEI NAL unit payload from media/vvc.hdr10.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x89, 0x18, 0x33, 0xc2, 0x86, 0xc4, 0x1d, 0x4c,
      0x0b, 0xb8, 0x84, 0xd0, 0x3e, 0x80, 0x3d, 0x13,
      0x40, 0x42, 0x00, 0x98, 0x96, 0x80, 0x00, 0x00,
      0x03, 0x00, 0x01, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sei_rbsp = H266SeiRbspParser::ParseSeiRbsp(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sei_rbsp != nullptr);

  EXPECT_EQ(1, sei_rbsp->sei_message.size());
  EXPECT_EQ(SeiType::mastering_display_colour_volume,
            sei_rbsp->sei_message[0]->payload_type);
  EXPECT_EQ(24, sei_rbsp->sei_message[0]->payload_size);
  auto mdcv = reinterpret_cast<H266SeiMasteringDisplayColourVolumeParser::
                                   H266SeiMasteringDisplayColourVolumeState*>(
      sei_rbsp->sei_message[0]->payload_state.get());
  EXPECT_EQ(13250, mdcv->display_primaries_x[0]);
  EXPECT_EQ(34500, mdcv->display_primaries_y[0]);
  EXPECT_EQ(7500, mdcv->display_primaries_x[1]);
  EXPECT_EQ(3000, mdcv->display_primaries_y[1]);
  EXPECT_EQ(34000, mdcv->display_primaries_x[2]);
  EXPECT_EQ(16000, mdcv->display_primaries_y[2]);
  EXPECT_EQ(15635, mdcv->white_point_x);
  EXPECT_EQ(16450, mdcv->white_point_y);
  EXPECT_EQ(10000000, mdcv->max_display_mastering_luminance);
  EXPECT_EQ(1, mdcv->min_display_mastering_luminance);
}

TEST_F(H266SeiRbspParserTest, TestSampleContentLightLevelInfo) {
  // prefix SEI NAL unit payload from media/vvc.hdr10.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x90, 0x04, 0x03, 0xe8, 0x01, 0x90, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sei_rbsp = H266SeiRbspParser::ParseSeiRbsp(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sei_rbsp != nullptr);

  EXPECT_EQ(1, sei_rbsp->sei_message.size());
  EXPECT_EQ(SeiType::content_light_level_info,
            sei_rbsp->sei_message[0]->payload_type);
  auto cll = reinterpret_cast<
      H266SeiContentLightLevelInfoParser::H266SeiContentLightLevelInfoState*>(
      sei_rbsp->sei_message[0]->payload_state.get());
  EXPECT_EQ(1000, cll->max_content_light_level);
  EXPECT_EQ(400, cll->max_pic_average_light_level);
}

TEST_F(H266SeiRbspParserTest, TestSampleAlternativeTransferCharacteristics) {
  // prefix SEI NAL unit payload from media/vvc.hlg.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x93, 0x01, 0x12, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sei_rbsp = H266SeiRbspParser::ParseSeiRbsp(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sei_rbsp != nullptr);

  EXPECT_EQ(1, sei_rbsp->sei_message.size());
  EXPECT_EQ(SeiType::alternative_transfer_characteristics,
            sei_rbsp->sei_message[0]->payload_type);
  auto atc =
      reinterpret_cast<H266SeiAlternativeTransferCharacteristicsParser::
                           H266SeiAlternativeTransferCharacteristicsState*>(
          sei_rbsp->sei_message[0]->payload_state.get());
  EXPECT_EQ(18, atc->preferred_transfer_characteristics);
}

TEST_F(H266SeiRbspParserTest, TestSampleDecodedPictureHash) {
  // suffix SEI NAL unit payload (MD5) from media/vvc.bt709.vvenc.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x84, 0x32, 0x00, 0x00, 0xc4, 0x68, 0x65, 0x97,
      0x89, 0x41, 0x39, 0xa1, 0x9e, 0x70, 0xa8, 0x5b,
      0x0d, 0x40, 0x29, 0x48, 0x07, 0x42, 0x3e, 0x31,
      0xe3, 0xc2, 0xc7, 0x21, 0xea, 0x6d, 0xf5, 0x02,
      0xcb, 0xeb, 0x46, 0x22, 0x1a, 0xe4, 0x10, 0x9f,
      0x7f, 0x5a, 0x45, 0xb6, 0xda, 0xfd, 0x91, 0x67,
      0x42, 0xd0, 0x16, 0x4e, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sei_rbsp = H266SeiRbspParser::ParseSeiRbsp(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sei_rbsp != nullptr);

  EXPECT_EQ(1, sei_rbsp->sei_message.size());
  EXPECT_EQ(SeiType::decoded_picture_hash,
            sei_rbsp->sei_message[0]->payload_type);
  EXPECT_EQ(50, sei_rbsp->sei_message[0]->payload_size);
  auto dph = reinterpret_cast<
      H266SeiDecodedPictureHashParser::H266SeiDecodedPictureHashState*>(
      sei_rbsp->sei_message[0]->payload_state.get());
  EXPECT_EQ(0, dph->dph_sei_hash_type);
  EXPECT_EQ(0, dph->dph_sei_single_component_flag);
  EXPECT_EQ(3, dph->dph_sei_picture_md5.size());
  EXPECT_THAT(dph->dph_sei_picture_md5[0],
              ::testing::ElementsAreArray({196, 104, 101, 151, 137, 65, 57, 161,
                                           158, 112, 168, 91, 13, 64, 41, 72}));
  EXPECT_EQ(0, dph->dph_sei_picture_crc.size());
  EXPECT_EQ(0, dph->dph_sei_picture_checksum.size());
}

TEST_F(H266SeiRbspParserTest, TestSampleDecodedPictureHashChecksum) {
  // suffix SEI NAL unit payload (checksum) from media/vvc.400.8bit.uvg266.266
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x84, 0x06, 0x02, 0x80, 0x00, 0x35, 0x36, 0xd2,
      0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sei_rbsp = H266SeiRbspParser::ParseSeiRbsp(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sei_rbsp != nullptr);

  EXPECT_EQ(1, sei_rbsp->sei_message.size());
  auto dph = reinterpret_cast<
      H266SeiDecodedPictureHashParser::H266SeiDecodedPictureHashState*>(
      sei_rbsp->sei_message[0]->payload_state.get());
  EXPECT_EQ(2, dph->dph_sei_hash_type);
  // 4:0:0: a single component
  EXPECT_EQ(1, dph->dph_sei_single_component_flag);
  EXPECT_EQ(1, dph->dph_sei_picture_checksum.size());
}

TEST_F(H266SeiRbspParserTest, TestSampleUserDataUnregistered) {
  // prefix SEI NAL unit payload from media/vvc.400.8bit.uvg266.266 (encoder
  // info) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x05, 0x98, 0x32, 0xfe, 0x46, 0x6c, 0x98, 0x41,
      0x42, 0x69, 0xae, 0x35, 0x6a, 0x91, 0x54, 0x9e,
      0xf3, 0xf1, 0x75, 0x76, 0x67, 0x32, 0x36, 0x36,
      0x20, 0x56, 0x56, 0x43, 0x20, 0x45, 0x6e, 0x63,
      0x6f, 0x64, 0x65, 0x72, 0x20, 0x76, 0x2e, 0x20,
      0x30, 0x2e, 0x32, 0x2e, 0x33, 0x20, 0x2d, 0x20,
      0x43, 0x6f, 0x70, 0x79, 0x6c, 0x65, 0x66, 0x74,
      0x20, 0x32, 0x30, 0x32, 0x30, 0x2d, 0x20, 0x2d,
      0x20, 0x68, 0x74, 0x74, 0x70, 0x3a, 0x2f, 0x2f,
      0x75, 0x6c, 0x74, 0x72, 0x61, 0x76, 0x69, 0x64,
      0x65, 0x6f, 0x2e, 0x66, 0x69, 0x2f, 0x20, 0x2d,
      0x20, 0x6f, 0x70, 0x74, 0x69, 0x6f, 0x6e, 0x73,
      0x3a, 0x20, 0x31, 0x37, 0x36, 0x78, 0x31, 0x34,
      0x34, 0x20, 0x64, 0x65, 0x62, 0x6c, 0x6f, 0x63,
      0x6b, 0x3d, 0x31, 0x3a, 0x30, 0x3a, 0x30, 0x20,
      0x73, 0x61, 0x6f, 0x3d, 0x30, 0x20, 0x69, 0x6e,
      0x74, 0x72, 0x61, 0x5f, 0x70, 0x65, 0x72, 0x69,
      0x6f, 0x64, 0x3d, 0x36, 0x34, 0x20, 0x71, 0x70,
      0x3d, 0x33, 0x37, 0x20, 0x72, 0x65, 0x66, 0x3d,
      0x31, 0x00, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sei_rbsp = H266SeiRbspParser::ParseSeiRbsp(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sei_rbsp != nullptr);

  EXPECT_EQ(1, sei_rbsp->sei_message.size());
  EXPECT_EQ(SeiType::user_data_unregistered,
            sei_rbsp->sei_message[0]->payload_type);
  EXPECT_EQ(152, sei_rbsp->sei_message[0]->payload_size);
  auto udu = reinterpret_cast<
      H266SeiUserDataUnregisteredParser::H266SeiUserDataUnregisteredState*>(
      sei_rbsp->sei_message[0]->payload_state.get());
  EXPECT_EQ(0x32fe466c98414269, udu->uuid_iso_iec_11578_1);
  EXPECT_EQ(0xae356a91549ef3f1, udu->uuid_iso_iec_11578_2);
  EXPECT_EQ(136, udu->payload.size());
  // "uvg266 VVC Encoder"
  EXPECT_EQ('u', udu->payload[0]);
  EXPECT_EQ('v', udu->payload[1]);
  EXPECT_EQ('g', udu->payload[2]);
}

TEST_F(H266SeiRbspParserTest, TestSampleUnknown) {
  // prefix SEI NAL unit payload from media/vvc.fgc.vvenc.266 (film grain
  // characteristics, which we keep raw)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x13, 0x17, 0x00, 0xb8, 0x02, 0x0a, 0xfa, 0x06,
      0x80, 0xd0, 0x1a, 0x00, 0x20, 0xaf, 0xa0, 0xd0,
      0x68, 0x34, 0x00, 0x82, 0xbe, 0x83, 0x41, 0xa0,
      0xd6, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sei_rbsp = H266SeiRbspParser::ParseSeiRbsp(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sei_rbsp != nullptr);

  EXPECT_EQ(1, sei_rbsp->sei_message.size());
  EXPECT_EQ(SeiType::film_grain_characteristics,
            sei_rbsp->sei_message[0]->payload_type);
  EXPECT_EQ(23, sei_rbsp->sei_message[0]->payload_size);
  auto unknown = reinterpret_cast<H266SeiUnknownParser::H266SeiUnknownState*>(
      sei_rbsp->sei_message[0]->payload_state.get());
  EXPECT_EQ(23, unknown->payload.size());
  EXPECT_EQ(0x00, unknown->payload[0]);
  EXPECT_EQ(0xb8, unknown->payload[1]);
}

TEST_F(H266SeiRbspParserTest, TestTwoSeiMessages) {
  // the MDCV and CLL sei_message() of media/vvc.hdr10.vvenc.266 in one
  // SEI NAL unit payload
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x89, 0x18, 0x33, 0xc2, 0x86, 0xc4, 0x1d, 0x4c,
      0x0b, 0xb8, 0x84, 0xd0, 0x3e, 0x80, 0x3d, 0x13,
      0x40, 0x42, 0x00, 0x98, 0x96, 0x80, 0x00, 0x00,
      0x03, 0x00, 0x01, 0x90, 0x04, 0x03, 0xe8, 0x01,
      0x90, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto sei_rbsp = H266SeiRbspParser::ParseSeiRbsp(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sei_rbsp != nullptr);

  EXPECT_EQ(2, sei_rbsp->sei_message.size());
  EXPECT_EQ(SeiType::mastering_display_colour_volume,
            sei_rbsp->sei_message[0]->payload_type);
  EXPECT_EQ(SeiType::content_light_level_info,
            sei_rbsp->sei_message[1]->payload_type);
  EXPECT_EQ(4, sei_rbsp->sei_message[1]->payload_size);
}

}  // namespace h266nal
