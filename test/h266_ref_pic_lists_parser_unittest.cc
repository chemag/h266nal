/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_ref_pic_lists_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "h266_pps_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

class H266RefPicListsParserTest : public ::testing::Test {
 public:
  H266RefPicListsParserTest() {}
  ~H266RefPicListsParserTest() override {}
};

TEST_F(H266RefPicListsParserTest, TestSampleRefPicListsExplicit) {
  // ref_pic_lists() from a slice header of media/vvc.400.8bit.uvg266.266
  // (uvg266, a P slice) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x42, 0x30
      // clang-format on
  };
  // fuzzer::conv: begin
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
  auto sps = H266SpsParser::ParseSps(sps_buffer, sizeof(sps_buffer));
  auto pps = H266PpsParser::ParsePps(pps_buffer, sizeof(pps_buffer));
  uint32_t pps_rpl1_idx_present_flag =
      (pps != nullptr) ? pps->pps_rpl1_idx_present_flag : 0;
  auto ref_pic_lists = H266RefPicListsParser::ParseRefPicLists(
      buffer, arraysize(buffer), pps_rpl1_idx_present_flag, sps.get());
  // fuzzer::conv: end

  EXPECT_TRUE(ref_pic_lists != nullptr);

  EXPECT_EQ(0, ref_pic_lists->rpl_sps_flag.size());
  EXPECT_EQ(0, ref_pic_lists->rpl_idx.size());
  // ref_pic_list_struct
  EXPECT_EQ(1, ref_pic_lists->ref_pic_list_struct[0]->num_ref_entries);
  EXPECT_EQ(
      0,
      ref_pic_lists->ref_pic_list_struct[0]->inter_layer_ref_pic_flag.size());
  EXPECT_EQ(0, ref_pic_lists->ref_pic_list_struct[0]->st_ref_pic_flag.size());
  EXPECT_THAT(ref_pic_lists->ref_pic_list_struct[0]->abs_delta_poc_st,
              ::testing::ElementsAreArray({7}));
  EXPECT_THAT(ref_pic_lists->ref_pic_list_struct[0]->strp_entry_sign_flag,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0, ref_pic_lists->ref_pic_list_struct[0]->rpls_poc_lsb_lt.size());
  EXPECT_EQ(0, ref_pic_lists->ref_pic_list_struct[0]->ilrp_idx.size());
  // ref_pic_list_struct
  EXPECT_EQ(0, ref_pic_lists->ref_pic_list_struct[1]->num_ref_entries);
  EXPECT_EQ(
      0,
      ref_pic_lists->ref_pic_list_struct[1]->inter_layer_ref_pic_flag.size());
  EXPECT_EQ(0, ref_pic_lists->ref_pic_list_struct[1]->st_ref_pic_flag.size());
  EXPECT_EQ(0, ref_pic_lists->ref_pic_list_struct[1]->abs_delta_poc_st.size());
  EXPECT_EQ(0,
            ref_pic_lists->ref_pic_list_struct[1]->strp_entry_sign_flag.size());
  EXPECT_EQ(0, ref_pic_lists->ref_pic_list_struct[1]->rpls_poc_lsb_lt.size());
  EXPECT_EQ(0, ref_pic_lists->ref_pic_list_struct[1]->ilrp_idx.size());
  EXPECT_EQ(2, ref_pic_lists->poc_lsb_lt.size());
  EXPECT_EQ(0, ref_pic_lists->poc_lsb_lt[0].size());
  EXPECT_EQ(0, ref_pic_lists->poc_lsb_lt[1].size());
  EXPECT_EQ(2, ref_pic_lists->delta_poc_msb_cycle_present_flag.size());
  EXPECT_EQ(0, ref_pic_lists->delta_poc_msb_cycle_present_flag[0].size());
  EXPECT_EQ(0, ref_pic_lists->delta_poc_msb_cycle_present_flag[1].size());
  EXPECT_EQ(2, ref_pic_lists->delta_poc_msb_cycle_lt.size());
  EXPECT_EQ(0, ref_pic_lists->delta_poc_msb_cycle_lt[0].size());
  EXPECT_EQ(0, ref_pic_lists->delta_poc_msb_cycle_lt[1].size());
  // derived values
  EXPECT_THAT(ref_pic_lists->NumRefEntries,
              ::testing::ElementsAreArray({1, 0}));
}

TEST_F(H266RefPicListsParserTest, TestSampleRefPicListsSps) {
  // ref_pic_lists() from a slice header of media/vvc.lowdelay.vvenc.266 (vvenc,
  // a B slice) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xa0
      // clang-format on
  };
  // fuzzer::conv: begin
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
  auto sps = H266SpsParser::ParseSps(sps_buffer, sizeof(sps_buffer));
  auto pps = H266PpsParser::ParsePps(pps_buffer, sizeof(pps_buffer));
  uint32_t pps_rpl1_idx_present_flag =
      (pps != nullptr) ? pps->pps_rpl1_idx_present_flag : 0;
  auto ref_pic_lists = H266RefPicListsParser::ParseRefPicLists(
      buffer, arraysize(buffer), pps_rpl1_idx_present_flag, sps.get());
  // fuzzer::conv: end

  EXPECT_TRUE(ref_pic_lists != nullptr);

  EXPECT_THAT(ref_pic_lists->rpl_sps_flag, ::testing::ElementsAreArray({1}));
  EXPECT_THAT(ref_pic_lists->rpl_idx, ::testing::ElementsAreArray({8}));
  EXPECT_EQ(2, ref_pic_lists->poc_lsb_lt.size());
  EXPECT_EQ(0, ref_pic_lists->poc_lsb_lt[0].size());
  EXPECT_EQ(0, ref_pic_lists->poc_lsb_lt[1].size());
  EXPECT_EQ(2, ref_pic_lists->delta_poc_msb_cycle_present_flag.size());
  EXPECT_EQ(0, ref_pic_lists->delta_poc_msb_cycle_present_flag[0].size());
  EXPECT_EQ(0, ref_pic_lists->delta_poc_msb_cycle_present_flag[1].size());
  EXPECT_EQ(2, ref_pic_lists->delta_poc_msb_cycle_lt.size());
  EXPECT_EQ(0, ref_pic_lists->delta_poc_msb_cycle_lt[0].size());
  EXPECT_EQ(0, ref_pic_lists->delta_poc_msb_cycle_lt[1].size());
  // derived values
  EXPECT_THAT(ref_pic_lists->RplsIdx, ::testing::ElementsAreArray({8, 8}));
}

}  // namespace h266nal
