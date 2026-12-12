/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_ref_pic_list_struct_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266RefPicListStructParserTest : public ::testing::Test {
 public:
  H266RefPicListStructParserTest() {}
  ~H266RefPicListStructParserTest() override {}
};

TEST_F(H266RefPicListStructParserTest, TestSampleRefPicListStruct) {
  // ref_pic_list_struct(0, 0) from the SPS of media/vvc.420.8bit.vvenc.266
  // (sps_num_ref_pic_lists[ 0 ] 37, no long-term references)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x20, 0x20, 0x82, 0x08, 0x40
      // clang-format on
  };
  // fuzzer::conv: begin
  auto ref_pic_list_struct = H266RefPicListStructParser::ParseRefPicListStruct(
      buffer, arraysize(buffer), 0, 0, 37, 0, 0, 0, 0, 4);
  // fuzzer::conv: end

  EXPECT_TRUE(ref_pic_list_struct != nullptr);

  EXPECT_EQ(3, ref_pic_list_struct->num_ref_entries);
  EXPECT_EQ(0, ref_pic_list_struct->inter_layer_ref_pic_flag.size());
  EXPECT_EQ(0, ref_pic_list_struct->st_ref_pic_flag.size());
  EXPECT_THAT(ref_pic_list_struct->abs_delta_poc_st,
              ::testing::ElementsAreArray({31, 31, 15}));
  EXPECT_THAT(ref_pic_list_struct->strp_entry_sign_flag,
              ::testing::ElementsAreArray({1, 1, 0}));
  EXPECT_EQ(0, ref_pic_list_struct->rpls_poc_lsb_lt.size());
  EXPECT_EQ(0, ref_pic_list_struct->ilrp_idx.size());
  // derived values
  EXPECT_THAT(ref_pic_list_struct->AbsDeltaPocSt,
              ::testing::ElementsAreArray({32, 32, 16}));
  EXPECT_EQ(0, ref_pic_list_struct->NumLtrpEntries);
}

}  // namespace h266nal
