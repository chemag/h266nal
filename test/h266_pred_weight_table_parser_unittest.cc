/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_pred_weight_table_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266PredWeightTableParserTest : public ::testing::Test {
 public:
  H266PredWeightTableParserTest() {}
  ~H266PredWeightTableParserTest() override {}
};

TEST_F(H266PredWeightTableParserTest, TestPredWeightTable) {
  // spec-built pred_weight_table() in a B slice header (no encoder at
  // hand writes weighted prediction): 4:2:0, pps_weighted_bipred_flag 1,
  // pps_wp_info_in_ph_flag 0, 2 active references in RPL 0, 1 in RPL 1
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x3b, 0x93, 0x14, 0x50, 0x56, 0x22, 0x63, 0x80
      // clang-format on
  };
  // fuzzer::conv: begin
  auto pred_weight_table = H266PredWeightTableParser::ParsePredWeightTable(
      buffer, arraysize(buffer), 1, 1, 0, 2, 1, 2, 1);
  // fuzzer::conv: end

  EXPECT_TRUE(pred_weight_table != nullptr);

  EXPECT_EQ(6, pred_weight_table->luma_log2_weight_denom);
  EXPECT_EQ(-1, pred_weight_table->delta_chroma_log2_weight_denom);
  EXPECT_EQ(2, pred_weight_table->NumWeightsL0);
  EXPECT_THAT(pred_weight_table->luma_weight_l0_flag,
              ::testing::ElementsAreArray({1, 0}));
  EXPECT_THAT(pred_weight_table->chroma_weight_l0_flag,
              ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(pred_weight_table->delta_luma_weight_l0,
              ::testing::ElementsAreArray({3}));
  EXPECT_THAT(pred_weight_table->luma_offset_l0,
              ::testing::ElementsAreArray({-2}));
  EXPECT_EQ(2, pred_weight_table->delta_chroma_weight_l0.size());
  EXPECT_EQ(0, pred_weight_table->delta_chroma_weight_l0[0].size());
  EXPECT_THAT(pred_weight_table->delta_chroma_weight_l0[1],
              ::testing::ElementsAreArray({5, 0}));
  EXPECT_THAT(pred_weight_table->delta_chroma_offset_l0[1],
              ::testing::ElementsAreArray({-10, 4}));
  EXPECT_EQ(1, pred_weight_table->NumWeightsL1);
  EXPECT_THAT(pred_weight_table->luma_weight_l1_flag,
              ::testing::ElementsAreArray({1}));
  EXPECT_THAT(pred_weight_table->chroma_weight_l1_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(pred_weight_table->delta_luma_weight_l1,
              ::testing::ElementsAreArray({-1}));
  EXPECT_THAT(pred_weight_table->luma_offset_l1,
              ::testing::ElementsAreArray({7}));
}

}  // namespace h266nal
