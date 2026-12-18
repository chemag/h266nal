/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_vps_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "h266_common.h"
#include "rtc_common.h"

namespace h266nal {

class H266VpsParserTest : public ::testing::Test {
 public:
  H266VpsParserTest() {}
  ~H266VpsParserTest() override {}
};

namespace {

// The values derived by H266VpsParser::VpsState::deriveOlsValues().
struct OlsValues {
  uint32_t TotalNumOlss = 0;
  std::vector<uint32_t> NumLayersInOls;
  uint32_t NumMultiLayerOlss = 0;
};

// Reference derivation of TotalNumOlss, NumLayersInOls[], and
// NumMultiLayerOlss: a straightforward transcription of Equations 28 to 33
// (Section 7.4.3.3), with the flag arrays of the spec. deriveOlsValues()
// computes the same values with layer masks, and must match it.
OlsValues ReferenceOlsValues(const H266VpsParser::VpsState& vps) {
  const uint32_t num_layers = vps.vps_max_layers_minus1 + 1;
  OlsValues out;

  // Equation 28
  std::vector<std::vector<uint32_t>> dependencyFlag(
      num_layers, std::vector<uint32_t>(num_layers, 0));
  for (uint32_t i = 0; i < num_layers; i++) {
    for (uint32_t j = 0; j < num_layers; j++) {
      dependencyFlag[i][j] = vps.VpsDirectRefLayerFlag[i][j];
      for (uint32_t k = 0; k < i; k++) {
        if (vps.VpsDirectRefLayerFlag[i][k] && dependencyFlag[k][j]) {
          dependencyFlag[i][j] = 1;
        }
      }
    }
  }

  // Equation 30
  const uint32_t olsModeIdc =
      vps.vps_each_layer_is_an_ols_flag ? 4 : vps.vps_ols_mode_idc;

  // Equation 31
  if (olsModeIdc == 4 || olsModeIdc == 0 || olsModeIdc == 1) {
    out.TotalNumOlss = vps.vps_max_layers_minus1 + 1;
  } else if (olsModeIdc == 2) {
    out.TotalNumOlss = vps.vps_num_output_layer_sets_minus2 + 2;
  }

  // Equations 32 and 33
  out.NumLayersInOls.assign(out.TotalNumOlss, 0);
  if (out.TotalNumOlss > 0) {
    out.NumLayersInOls[0] = 1;
  }
  for (uint32_t i = 1; i < out.TotalNumOlss; i++) {
    if (vps.vps_each_layer_is_an_ols_flag) {
      out.NumLayersInOls[i] = 1;
    } else if (vps.vps_ols_mode_idc == 0 || vps.vps_ols_mode_idc == 1) {
      out.NumLayersInOls[i] = i + 1;
    } else if (vps.vps_ols_mode_idc == 2) {
      // vps_ols_output_layer_flag[] keeps the coded order: row 0 is OLS 1
      std::vector<uint32_t> layerIncludedInOlsFlag(num_layers, 0);
      for (uint32_t k = 0; k < num_layers; k++) {
        if (vps.vps_ols_output_layer_flag[i - 1][k]) {
          layerIncludedInOlsFlag[k] = 1;
          for (uint32_t r = 0; r < num_layers; r++) {
            if (dependencyFlag[k][r]) {
              layerIncludedInOlsFlag[r] = 1;
            }
          }
        }
      }
      uint32_t j = 0;
      for (uint32_t k = 0; k < num_layers; k++) {
        if (layerIncludedInOlsFlag[k]) {
          j++;
        }
      }
      out.NumLayersInOls[i] = j;
    }
    if (out.NumLayersInOls[i] > 1) {
      out.NumMultiLayerOlss++;
    }
  }
  return out;
}

void ExpectOlsValuesMatchReference(const H266VpsParser::VpsState& vps) {
  const OlsValues ref = ReferenceOlsValues(vps);
  EXPECT_EQ(ref.TotalNumOlss, vps.TotalNumOlss);
  EXPECT_EQ(ref.NumLayersInOls, vps.NumLayersInOls);
  EXPECT_EQ(ref.NumMultiLayerOlss, vps.NumMultiLayerOlss);
}

// Random values from a fixed seed. std::mt19937's output sequence is fixed
// by the standard (the std::*_distribution classes are not), so the
// configurations are the same with every standard library.
class Rng {
 public:
  explicit Rng(uint32_t seed) : gen_(seed) {}
  // a value in [0, n)
  uint32_t Below(uint32_t n) { return static_cast<uint32_t>(gen_() % n); }
  // 1 with probability num / den
  uint32_t Flag(uint32_t num, uint32_t den) { return Below(den) < num ? 1 : 0; }

 private:
  std::mt19937 gen_;
};

}  // namespace

TEST_F(H266VpsParserTest, TestVpsTwoLayers) {
  // spec-built video_parameter_set_rbsp() for two layers, the second one
  // depending on the first (no encoder at hand writes a VPS)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x10, 0x40, 0x00, 0x48, 0x03, 0x22, 0x33, 0xc0,
      0x00, 0x22, 0x40, 0xc0, 0x00, 0x95, 0xc0, 0x2c,
      0x20, 0x12, 0x15, 0x90
      // clang-format on
  };
  // fuzzer::conv: begin
  auto vps = H266VpsParser::ParseVps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(vps != nullptr);

  EXPECT_EQ(1, vps->vps_video_parameter_set_id);
  EXPECT_EQ(1, vps->vps_max_layers_minus1);
  EXPECT_EQ(0, vps->vps_max_sublayers_minus1);
  EXPECT_EQ(1, vps->vps_default_ptl_dpb_hrd_max_tid_flag);
  EXPECT_EQ(0, vps->vps_all_independent_layers_flag);
  EXPECT_THAT(vps->vps_layer_id, ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(vps->vps_independent_layer_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(vps->vps_max_tid_ref_present_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_EQ(2, vps->vps_direct_ref_layer_flag.size());
  EXPECT_EQ(0, vps->vps_direct_ref_layer_flag[0].size());
  EXPECT_THAT(vps->vps_direct_ref_layer_flag[1],
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0, vps->vps_each_layer_is_an_ols_flag);
  EXPECT_EQ(0, vps->vps_ols_mode_idc);
  EXPECT_EQ(1, vps->vps_num_ptls_minus1);
  EXPECT_THAT(vps->vps_pt_present_flag, ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0, vps->vps_ptl_max_tid.size());
  EXPECT_EQ(2, vps->profile_tier_level.size());
  EXPECT_EQ(17, vps->profile_tier_level[0]->general_profile_idc);
  EXPECT_EQ(51, vps->profile_tier_level[0]->general_level_idc);
  EXPECT_EQ(1, vps->profile_tier_level[0]->ptl_multilayer_enabled_flag);
  EXPECT_EQ(64, vps->profile_tier_level[1]->general_level_idc);
  EXPECT_EQ(0, vps->vps_ols_ptl_idx.size());
  EXPECT_EQ(0, vps->vps_num_dpb_params_minus1);
  EXPECT_EQ(1, vps->dpb_parameters.size());
  EXPECT_THAT(vps->dpb_parameters[0]->dpb_max_dec_pic_buffering_minus1,
              ::testing::ElementsAreArray({4}));
  EXPECT_THAT(vps->vps_ols_dpb_pic_width, ::testing::ElementsAreArray({352}));
  EXPECT_THAT(vps->vps_ols_dpb_pic_height, ::testing::ElementsAreArray({288}));
  EXPECT_THAT(vps->vps_ols_dpb_chroma_format, ::testing::ElementsAreArray({1}));
  EXPECT_THAT(vps->vps_ols_dpb_bitdepth_minus8,
              ::testing::ElementsAreArray({2}));
  EXPECT_EQ(0, vps->vps_timing_hrd_params_present_flag);
  EXPECT_EQ(0, vps->vps_extension_flag);
  // derived values
  EXPECT_EQ(2, vps->TotalNumOlss);
  EXPECT_THAT(vps->NumLayersInOls, ::testing::ElementsAreArray({1, 2}));
  EXPECT_EQ(1, vps->NumMultiLayerOlss);
  EXPECT_EQ(1, vps->VpsNumDpbParams);
}

TEST_F(H266VpsParserTest, TestDeriveOlsValuesMatchesReference) {
  // randomized configurations (fixed seed), in two passes: every layer
  // count (1 to 64) with every OLS mode (vps_each_layer_is_an_ols_flag 1, or
  // vps_ols_mode_idc 0 to 3), lower triangular VpsDirectRefLayerFlag
  // matrices and output layer flags of several densities, and 1 to 256
  // output layer sets
  Rng rng(266);
  const uint32_t kDensity[][2] = {{0, 1}, {1, 64}, {1, 8}, {1, 2}, {1, 1}};
  uint32_t max_layers_in_ols = 0;
  uint32_t partial_olss = 0;
  for (uint32_t iter = 0; iter < 64 * 10; iter++) {
    SCOPED_TRACE("iter " + std::to_string(iter));
    H266VpsParser::VpsState vps;
    const uint32_t num_layers = iter % 64 + 1;
    const uint32_t mode = (iter / 64) % 5;
    vps.vps_max_layers_minus1 = num_layers - 1;
    // the second pass makes every other layer count fully dependent (each
    // layer refers to every layer below it)
    const bool dense = (iter >= 64 * 5) && (num_layers % 2 == 0);
    const uint32_t* ref_density = kDensity[dense ? 4 : rng.Below(5)];
    vps.VpsDirectRefLayerFlag.assign(num_layers,
                                     std::vector<uint32_t>(num_layers, 0));
    for (uint32_t i = 1; i < num_layers; i++) {
      for (uint32_t j = 0; j < i; j++) {
        vps.VpsDirectRefLayerFlag[i][j] =
            rng.Flag(ref_density[0], ref_density[1]);
      }
    }
    // mode 4: vps_each_layer_is_an_ols_flag 1, which overrides
    // vps_ols_mode_idc (Equation 30)
    vps.vps_each_layer_is_an_ols_flag = (mode == 4) ? 1 : 0;
    vps.vps_ols_mode_idc = (mode == 4) ? rng.Below(4) : mode;
    if (vps.vps_ols_mode_idc == 2) {
      vps.vps_num_output_layer_sets_minus2 = rng.Below(256);
      const uint32_t* out_density = kDensity[1 + rng.Below(4)];
      vps.vps_ols_output_layer_flag.assign(
          vps.vps_num_output_layer_sets_minus2 + 1,
          std::vector<uint32_t>(num_layers, 0));
      for (auto& row : vps.vps_ols_output_layer_flag) {
        for (auto& flag : row) {
          flag = rng.Flag(out_density[0], out_density[1]);
        }
      }
    }

    vps.deriveOlsValues();
    ExpectOlsValuesMatchReference(vps);
    if (mode == 2) {
      for (const uint32_t n : vps.NumLayersInOls) {
        max_layers_in_ols = std::max(max_layers_in_ols, n);
        if (n > 1 && n < num_layers) {
          partial_olss++;
        }
      }
    }
  }
  // the configurations reach full and partial multi-layer OLSs
  EXPECT_EQ(64, max_layers_in_ols);
  EXPECT_LT(1000, partial_olss);
}

TEST_F(H266VpsParserTest, TestDeriveOlsValuesLayerChain) {
  // 64 layers, each one referring to the one below it only, so that the
  // Equation 28 closure of layer k is every layer below k. 257 OLSs
  // (vps_ols_mode_idc 2): OLS i outputs layer (i - 1) % 64 only, which
  // takes in (i - 1) % 64 + 1 layers.
  H266VpsParser::VpsState vps;
  vps.vps_max_layers_minus1 = 63;
  vps.vps_all_independent_layers_flag = 0;
  vps.vps_each_layer_is_an_ols_flag = 0;
  vps.vps_ols_mode_idc = 2;
  vps.vps_num_output_layer_sets_minus2 = 255;
  vps.VpsDirectRefLayerFlag.assign(64, std::vector<uint32_t>(64, 0));
  for (uint32_t i = 1; i < 64; i++) {
    vps.VpsDirectRefLayerFlag[i][i - 1] = 1;
  }
  vps.vps_ols_output_layer_flag.assign(256, std::vector<uint32_t>(64, 0));
  for (uint32_t i = 1; i <= 256; i++) {
    vps.vps_ols_output_layer_flag[i - 1][(i - 1) % 64] = 1;
  }

  vps.deriveOlsValues();
  ExpectOlsValuesMatchReference(vps);
  EXPECT_EQ(257, vps.TotalNumOlss);
  ASSERT_EQ(257, vps.NumLayersInOls.size());
  EXPECT_EQ(1, vps.NumLayersInOls[0]);
  for (uint32_t i = 1; i <= 256; i++) {
    EXPECT_EQ((i - 1) % 64 + 1, vps.NumLayersInOls[i]) << "OLS " << i;
  }
  // every OLS but 0, 1, 65, 129, and 193 has more than one layer
  EXPECT_EQ(252, vps.NumMultiLayerOlss);
}

TEST_F(H266VpsParserTest, TestVpsManyIndependentLayers) {
  // fuzzer-grown VPS (the RBSP of a 49-byte h266_nal_unit_parser_fuzzer
  // input): 58 independent layers, each one an OLS, and
  // vps_num_ptls_minus1 76, which is rejected (it must be less than
  // TotalNumOlss, 58). deriveOlsValues() used to run the O(n^3)
  // Equation 28 loop for every VPS, which took ~116 us in a release
  // build for this input.
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x2e, 0x4f, 0x12, 0x42, 0x36, 0xc3, 0xc5, 0x00,
      0xec, 0x9f, 0x1e, 0xcb, 0x05, 0xed, 0x00, 0x7a,
      0x7f, 0x24, 0x52, 0x32, 0x39, 0x00, 0x00, 0x00,
      0x00, 0x40, 0x00, 0x23, 0x94, 0x94, 0x94, 0x94,
      0x94, 0x94, 0x94, 0x94, 0x94, 0x94, 0x94, 0x94,
      0x94, 0x94, 0x94, 0x94, 0x94, 0x94, 0xc0
      // clang-format on
  };
  // fuzzer::conv: begin
  auto vps = H266VpsParser::ParseVps(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(vps == nullptr);

  // the derivation for the same VPS: 58 layers, all independent, each one
  // an OLS
  H266VpsParser::VpsState state;
  state.vps_max_layers_minus1 = 57;
  state.vps_all_independent_layers_flag = 1;
  state.vps_each_layer_is_an_ols_flag = 1;
  state.VpsDirectRefLayerFlag.assign(58, std::vector<uint32_t>(58, 0));
  state.deriveOlsValues();
  ExpectOlsValuesMatchReference(state);
  EXPECT_EQ(58, state.TotalNumOlss);
  EXPECT_EQ(std::vector<uint32_t>(58, 1), state.NumLayersInOls);
  EXPECT_EQ(0, state.NumMultiLayerOlss);
}

}  // namespace h266nal
