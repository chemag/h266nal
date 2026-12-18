/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_vps_parser.h"

#include <stdio.h>

#include <array>
#include <bitset>
#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse vps state from the supplied buffer.
std::shared_ptr<H266VpsParser::VpsState> H266VpsParser::ParseVps(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseVps(&bit_buffer);
}

std::shared_ptr<H266VpsParser::VpsState> H266VpsParser::ParseVps(
    BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;

  // H266 video_parameter_set_rbsp() parser.
  // Section 7.3.2.3 ("Video parameter set RBSP syntax") of the H.266
  // standard for a complete description.
  auto vps = std::make_shared<VpsState>();

  // vps_video_parameter_set_id  u(4)
  if (!bit_buffer->ReadBits(4, vps->vps_video_parameter_set_id)) {
    return nullptr;
  }

  // vps_max_layers_minus1  u(6)
  if (!bit_buffer->ReadBits(6, vps->vps_max_layers_minus1)) {
    return nullptr;
  }

  // Section 7.4.3.3: "The value of vps_max_sublayers_minus1 shall be in the
  // range of 0 to 6, inclusive."

  // vps_max_sublayers_minus1  u(3)
  if (!bit_buffer->ReadBits(3, vps->vps_max_sublayers_minus1)) {
    return nullptr;
  }
  if (vps->vps_max_sublayers_minus1 > 6) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid vps_max_sublayers_minus1: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            vps->vps_max_sublayers_minus1, 0, 6);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  if (vps->vps_max_layers_minus1 > 0 && vps->vps_max_sublayers_minus1 > 0) {
    // vps_default_ptl_dpb_hrd_max_tid_flag  u(1)
    if (!bit_buffer->ReadBits(1, vps->vps_default_ptl_dpb_hrd_max_tid_flag)) {
      return nullptr;
    }
  }
  if (vps->vps_max_layers_minus1 > 0) {
    // vps_all_independent_layers_flag  u(1)
    if (!bit_buffer->ReadBits(1, vps->vps_all_independent_layers_flag)) {
      return nullptr;
    }
  }

  // vps_independent_layer_flag[], vps_max_tid_ref_present_flag[], and
  // vps_max_tid_il_ref_pics_plus1[][] keep the coded order.
  // vps_direct_ref_layer_flag[][] has one row per layer (row i has the i
  // values for layer i, when present). The VpsIndependentLayerFlag[],
  // VpsDirectRefLayerFlag[][], and VpsMaxTidIlRefPicsPlus1[][] derived
  // values have every layer, with the inferred values.
  vps->VpsIndependentLayerFlag.assign(vps->vps_max_layers_minus1 + 1, 1);
  vps->VpsDirectRefLayerFlag.assign(
      vps->vps_max_layers_minus1 + 1,
      std::vector<uint32_t>(vps->vps_max_layers_minus1 + 1, 0));
  vps->VpsMaxTidIlRefPicsPlus1.assign(
      vps->vps_max_layers_minus1 + 1,
      std::vector<uint32_t>(vps->vps_max_layers_minus1 + 1,
                            vps->vps_max_sublayers_minus1 + 1));
  for (uint32_t i = 0; i <= vps->vps_max_layers_minus1; i++) {
    vps->vps_direct_ref_layer_flag.emplace_back();
    vps->vps_max_tid_il_ref_pics_plus1.emplace_back();

    // vps_layer_id  u(6)
    if (!bit_buffer->ReadBits(6, bits_tmp)) {
      return nullptr;
    }
    vps->vps_layer_id.push_back(bits_tmp);
    if (i > 0 && !vps->vps_all_independent_layers_flag) {
      // vps_independent_layer_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      vps->vps_independent_layer_flag.push_back(bits_tmp);
      vps->VpsIndependentLayerFlag[i] = vps->vps_independent_layer_flag.back();
      if (!vps->vps_independent_layer_flag.back()) {
        // vps_max_tid_ref_present_flag  u(1)
        if (!bit_buffer->ReadBits(1, bits_tmp)) {
          return nullptr;
        }
        vps->vps_max_tid_ref_present_flag.push_back(bits_tmp);
        for (uint32_t j = 0; j < i; j++) {
          // vps_direct_ref_layer_flag  u(1)
          if (!bit_buffer->ReadBits(1, bits_tmp)) {
            return nullptr;
          }
          vps->vps_direct_ref_layer_flag.back().push_back(bits_tmp);
          vps->VpsDirectRefLayerFlag[i][j] =
              vps->vps_direct_ref_layer_flag.back().back();
          if (vps->vps_max_tid_ref_present_flag.back() &&
              vps->vps_direct_ref_layer_flag.back().back()) {
            // vps_max_tid_il_ref_pics_plus1  u(3)
            if (!bit_buffer->ReadBits(3, bits_tmp)) {
              return nullptr;
            }
            vps->vps_max_tid_il_ref_pics_plus1.back().push_back(bits_tmp);
            vps->VpsMaxTidIlRefPicsPlus1[i][j] =
                vps->vps_max_tid_il_ref_pics_plus1.back().back();
          }
        }
      }
    }
  }

  // vps_each_layer_is_an_ols_flag is inferred to be 0 when
  // vps_all_independent_layers_flag is 0 (Section 7.4.3.3)
  if (vps->vps_max_layers_minus1 > 0 && !vps->vps_all_independent_layers_flag) {
    vps->vps_each_layer_is_an_ols_flag = 0;
  }
  if (vps->vps_max_layers_minus1 > 0) {
    if (vps->vps_all_independent_layers_flag) {
      // vps_each_layer_is_an_ols_flag  u(1)
      if (!bit_buffer->ReadBits(1, vps->vps_each_layer_is_an_ols_flag)) {
        return nullptr;
      }
    }
    if (!vps->vps_each_layer_is_an_ols_flag) {
      // vps_ols_mode_idc is inferred to be 2 when
      // vps_all_independent_layers_flag is 1 (Section 7.4.3.3)
      if (vps->vps_all_independent_layers_flag) {
        vps->vps_ols_mode_idc = 2;
      }
      if (!vps->vps_all_independent_layers_flag) {
        // vps_ols_mode_idc  u(2)
        if (!bit_buffer->ReadBits(2, vps->vps_ols_mode_idc)) {
          return nullptr;
        }
      }
      if (vps->vps_ols_mode_idc == 2) {
        // vps_num_output_layer_sets_minus2  u(8)
        if (!bit_buffer->ReadBits(8, vps->vps_num_output_layer_sets_minus2)) {
          return nullptr;
        }

        // row 0 of vps_ols_output_layer_flag[][] is OLS 1
        for (uint32_t i = 1; i <= vps->vps_num_output_layer_sets_minus2 + 1;
             i++) {
          vps->vps_ols_output_layer_flag.emplace_back();
          for (uint32_t j = 0; j <= vps->vps_max_layers_minus1; j++) {
            // vps_ols_output_layer_flag  u(1)
            if (!bit_buffer->ReadBits(1, bits_tmp)) {
              return nullptr;
            }
            vps->vps_ols_output_layer_flag.back().push_back(bits_tmp);
          }
        }
      }
    }

    // vps_num_ptls_minus1  u(8)
    if (!bit_buffer->ReadBits(8, vps->vps_num_ptls_minus1)) {
      return nullptr;
    }
  }
  vps->deriveOlsValues();

  // Section 7.4.3.3: "vps_num_ptls_minus1 shall be less than TotalNumOlss."
  if (vps->TotalNumOlss == 0 || vps->vps_num_ptls_minus1 >= vps->TotalNumOlss) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid vps_num_ptls_minus1: %" PRIu32 " (TotalNumOlss: %" PRIu32
            ")\n",
            vps->vps_num_ptls_minus1, vps->TotalNumOlss);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // vps_pt_present_flag[] and vps_ptl_max_tid[] keep the coded order. The
  // VpsPtPresentFlag[] and VpsPtlMaxTid[] derived values have every PTL, with
  // the inferred values.
  vps->VpsPtPresentFlag.assign(vps->vps_num_ptls_minus1 + 1, 1);
  vps->VpsPtlMaxTid.assign(vps->vps_num_ptls_minus1 + 1,
                           vps->vps_max_sublayers_minus1);
  for (uint32_t i = 0; i <= vps->vps_num_ptls_minus1; i++) {
    if (i > 0) {
      // vps_pt_present_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      vps->vps_pt_present_flag.push_back(bits_tmp);
      vps->VpsPtPresentFlag[i] = vps->vps_pt_present_flag.back();
    }
    if (!vps->vps_default_ptl_dpb_hrd_max_tid_flag) {
      // vps_ptl_max_tid  u(3)
      if (!bit_buffer->ReadBits(3, bits_tmp)) {
        return nullptr;
      }
      if (bits_tmp > vps->vps_max_sublayers_minus1) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid vps_ptl_max_tid: %" PRIu32 " not in range [%" PRIu32
                ", %" PRIu32 "]\n",
                bits_tmp, 0,
                static_cast<uint32_t>(vps->vps_max_sublayers_minus1));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      vps->vps_ptl_max_tid.push_back(bits_tmp);
      vps->VpsPtlMaxTid[i] = vps->vps_ptl_max_tid.back();
    }
  }
  while (!byte_aligned(bit_buffer)) {
    // vps_ptl_alignment_zero_bit  f(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
  }
  for (uint32_t i = 0; i <= vps->vps_num_ptls_minus1; i++) {
    // profile_tier_level()
    {
      auto profile_tier_level_tmp =
          H266ProfileTierLevelParser::ParseProfileTierLevel(
              bit_buffer, vps->VpsPtPresentFlag[i], vps->VpsPtlMaxTid[i]);
      if (profile_tier_level_tmp == nullptr) {
        return nullptr;
      }
      vps->profile_tier_level.push_back(std::move(profile_tier_level_tmp));
    }
  }
  for (uint32_t i = 0; i < vps->TotalNumOlss; i++) {
    if (vps->vps_num_ptls_minus1 > 0 &&
        vps->vps_num_ptls_minus1 + 1 != vps->TotalNumOlss) {
      // vps_ols_ptl_idx  u(8)
      if (!bit_buffer->ReadBits(8, bits_tmp)) {
        return nullptr;
      }
      if (bits_tmp > vps->vps_num_ptls_minus1) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid vps_ols_ptl_idx: %" PRIu32 " not in range [%" PRIu32
                ", %" PRIu32 "]\n",
                bits_tmp, 0, static_cast<uint32_t>(vps->vps_num_ptls_minus1));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      vps->vps_ols_ptl_idx.push_back(bits_tmp);
    }
  }
  if (!vps->vps_each_layer_is_an_ols_flag) {
    // vps_num_dpb_params_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(vps->vps_num_dpb_params_minus1)) {
      return nullptr;
    }
    if (vps->vps_num_dpb_params_minus1 >
        (vps->NumMultiLayerOlss > 0 ? vps->NumMultiLayerOlss - 1 : 0)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid vps_num_dpb_params_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              vps->vps_num_dpb_params_minus1, 0,
              static_cast<uint32_t>(
                  vps->NumMultiLayerOlss > 0 ? vps->NumMultiLayerOlss - 1 : 0));
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // Equation 34
    vps->VpsNumDpbParams = vps->vps_num_dpb_params_minus1 + 1;
    if (vps->vps_max_sublayers_minus1 > 0) {
      // vps_sublayer_dpb_params_present_flag  u(1)
      if (!bit_buffer->ReadBits(1, vps->vps_sublayer_dpb_params_present_flag)) {
        return nullptr;
      }
    }

    // vps_dpb_max_tid[] keeps the coded order
    for (uint32_t i = 0; i < vps->VpsNumDpbParams; i++) {
      uint32_t dpb_max_tid = vps->vps_max_sublayers_minus1;
      if (!vps->vps_default_ptl_dpb_hrd_max_tid_flag) {
        // vps_dpb_max_tid  u(3)
        if (!bit_buffer->ReadBits(3, bits_tmp)) {
          return nullptr;
        }
        if (bits_tmp > vps->vps_max_sublayers_minus1) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid vps_dpb_max_tid: %" PRIu32 " not in range [%" PRIu32
                  ", %" PRIu32 "]\n",
                  bits_tmp, 0,
                  static_cast<uint32_t>(vps->vps_max_sublayers_minus1));
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        vps->vps_dpb_max_tid.push_back(bits_tmp);
        dpb_max_tid = vps->vps_dpb_max_tid.back();
      }

      // dpb_parameters()
      {
        auto dpb_parameters_tmp = H266DpbParametersParser::ParseDpbParameters(
            bit_buffer, dpb_max_tid, vps->vps_sublayer_dpb_params_present_flag);
        if (dpb_parameters_tmp == nullptr) {
          return nullptr;
        }
        vps->dpb_parameters.push_back(std::move(dpb_parameters_tmp));
      }
    }
    for (uint32_t i = 0; i < vps->NumMultiLayerOlss; i++) {
      // vps_ols_dpb_pic_width  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      vps->vps_ols_dpb_pic_width.push_back(golomb_tmp);

      // vps_ols_dpb_pic_height  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      vps->vps_ols_dpb_pic_height.push_back(golomb_tmp);

      // vps_ols_dpb_chroma_format  u(2)
      if (!bit_buffer->ReadBits(2, bits_tmp)) {
        return nullptr;
      }
      vps->vps_ols_dpb_chroma_format.push_back(bits_tmp);

      // vps_ols_dpb_bitdepth_minus8  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      vps->vps_ols_dpb_bitdepth_minus8.push_back(golomb_tmp);
      if (vps->VpsNumDpbParams > 1 &&
          vps->VpsNumDpbParams != vps->NumMultiLayerOlss) {
        // vps_ols_dpb_params_idx  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        vps->vps_ols_dpb_params_idx.push_back(golomb_tmp);
      }
    }

    // vps_timing_hrd_params_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, vps->vps_timing_hrd_params_present_flag)) {
      return nullptr;
    }
    if (vps->vps_timing_hrd_params_present_flag) {
      // general_timing_hrd_parameters()
      vps->general_timing_hrd_parameters =
          H266GeneralTimingHrdParametersParser::ParseGeneralTimingHrdParameters(
              bit_buffer);
      if (vps->general_timing_hrd_parameters == nullptr) {
        return nullptr;
      }
      if (vps->vps_max_sublayers_minus1 > 0) {
        // vps_sublayer_cpb_params_present_flag  u(1)
        if (!bit_buffer->ReadBits(1,
                                  vps->vps_sublayer_cpb_params_present_flag)) {
          return nullptr;
        }
      }

      // vps_num_ols_timing_hrd_params_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              vps->vps_num_ols_timing_hrd_params_minus1)) {
        return nullptr;
      }
      if (vps->vps_num_ols_timing_hrd_params_minus1 >
          (vps->NumMultiLayerOlss > 0 ? vps->NumMultiLayerOlss - 1 : 0)) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid vps_num_ols_timing_hrd_params_minus1: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                vps->vps_num_ols_timing_hrd_params_minus1, 0,
                static_cast<uint32_t>(vps->NumMultiLayerOlss > 0
                                          ? vps->NumMultiLayerOlss - 1
                                          : 0));
#endif  // FPRINT_ERRORS
        return nullptr;
      }

      // vps_hrd_max_tid[] keeps the coded order
      for (uint32_t i = 0; i <= vps->vps_num_ols_timing_hrd_params_minus1;
           i++) {
        uint32_t hrd_max_tid = vps->vps_max_sublayers_minus1;
        if (!vps->vps_default_ptl_dpb_hrd_max_tid_flag) {
          // vps_hrd_max_tid  u(3)
          if (!bit_buffer->ReadBits(3, bits_tmp)) {
            return nullptr;
          }
          if (bits_tmp > vps->vps_max_sublayers_minus1) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid vps_hrd_max_tid: %" PRIu32
                    " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                    bits_tmp, 0,
                    static_cast<uint32_t>(vps->vps_max_sublayers_minus1));
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          vps->vps_hrd_max_tid.push_back(bits_tmp);
          hrd_max_tid = vps->vps_hrd_max_tid.back();
        }
        uint32_t firstSubLayer =
            vps->vps_sublayer_cpb_params_present_flag ? 0 : hrd_max_tid;

        // ols_timing_hrd_parameters()
        {
          auto ols_timing_hrd_parameters_tmp =
              H266OlsTimingHrdParametersParser::ParseOlsTimingHrdParameters(
                  bit_buffer, firstSubLayer, hrd_max_tid,
                  vps->general_timing_hrd_parameters
                      ->general_nal_hrd_params_present_flag,
                  vps->general_timing_hrd_parameters
                      ->general_vcl_hrd_params_present_flag,
                  vps->general_timing_hrd_parameters
                      ->general_du_hrd_params_present_flag,
                  vps->general_timing_hrd_parameters->hrd_cpb_cnt_minus1);
          if (ols_timing_hrd_parameters_tmp == nullptr) {
            return nullptr;
          }
          vps->ols_timing_hrd_parameters.push_back(
              std::move(ols_timing_hrd_parameters_tmp));
        }
      }
      if (vps->vps_num_ols_timing_hrd_params_minus1 > 0 &&
          vps->vps_num_ols_timing_hrd_params_minus1 + 1 !=
              vps->NumMultiLayerOlss) {
        for (uint32_t i = 0; i < vps->NumMultiLayerOlss; i++) {
          // vps_ols_timing_hrd_idx  ue(v)
          if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
            return nullptr;
          }
          vps->vps_ols_timing_hrd_idx.push_back(golomb_tmp);
        }
      }
    }
  }

  // vps_extension_flag  u(1)
  if (!bit_buffer->ReadBits(1, vps->vps_extension_flag)) {
    return nullptr;
  }
  if (vps->vps_extension_flag) {
    while (more_rbsp_data(bit_buffer)) {
      // vps_extension_data_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      vps->vps_extension_data_flag.push_back(bits_tmp);
    }
  }
  rbsp_trailing_bits(bit_buffer);

  return vps;
}

#ifdef FDUMP_DEFINE
void H266VpsParser::VpsState::fdump(FILE* outfp, int indent_level) const {
  fprintf(outfp, "vps {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_video_parameter_set_id: %u", vps_video_parameter_set_id);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_max_layers_minus1: %u", vps_max_layers_minus1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_max_sublayers_minus1: %u", vps_max_sublayers_minus1);
  if (vps_max_layers_minus1 > 0 && vps_max_sublayers_minus1 > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_default_ptl_dpb_hrd_max_tid_flag: %u",
            vps_default_ptl_dpb_hrd_max_tid_flag);
  }
  if (vps_max_layers_minus1 > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_all_independent_layers_flag: %u",
            vps_all_independent_layers_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_layer_id {");
  for (const uint32_t& v : vps_layer_id) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_independent_layer_flag {");
  for (const uint32_t& v : vps_independent_layer_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_max_tid_ref_present_flag {");
  for (const uint32_t& v : vps_max_tid_ref_present_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_direct_ref_layer_flag {");
  for (const std::vector<uint32_t>& vv : vps_direct_ref_layer_flag) {
    fprintf(outfp, " {");
    for (const uint32_t& v : vv) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_max_tid_il_ref_pics_plus1 {");
  for (const std::vector<uint32_t>& vv : vps_max_tid_il_ref_pics_plus1) {
    fprintf(outfp, " {");
    for (const uint32_t& v : vv) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");
  if (vps_max_layers_minus1 > 0) {
    if (vps_all_independent_layers_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vps_each_layer_is_an_ols_flag: %u",
              vps_each_layer_is_an_ols_flag);
    }
    if (!vps_each_layer_is_an_ols_flag) {
      if (!vps_all_independent_layers_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "vps_ols_mode_idc: %u", vps_ols_mode_idc);
      }
      if (vps_ols_mode_idc == 2) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "vps_num_output_layer_sets_minus2: %u",
                vps_num_output_layer_sets_minus2);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "vps_ols_output_layer_flag {");
        for (const std::vector<uint32_t>& vv : vps_ols_output_layer_flag) {
          fprintf(outfp, " {");
          for (const uint32_t& v : vv) {
            fprintf(outfp, " %u", v);
          }
          fprintf(outfp, " }");
        }
        fprintf(outfp, " }");
      }
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_num_ptls_minus1: %u", vps_num_ptls_minus1);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_pt_present_flag {");
  for (const uint32_t& v : vps_pt_present_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_ptl_max_tid {");
  for (const uint32_t& v : vps_ptl_max_tid) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  for (const auto& v : profile_tier_level) {
    fdump_indent_level(outfp, indent_level);
    v->fdump(outfp, indent_level);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_ols_ptl_idx {");
  for (const uint32_t& v : vps_ols_ptl_idx) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");
  if (!vps_each_layer_is_an_ols_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_num_dpb_params_minus1: %u", vps_num_dpb_params_minus1);
    if (vps_max_sublayers_minus1 > 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vps_sublayer_dpb_params_present_flag: %u",
              vps_sublayer_dpb_params_present_flag);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_dpb_max_tid {");
    for (const uint32_t& v : vps_dpb_max_tid) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    for (const auto& v : dpb_parameters) {
      fdump_indent_level(outfp, indent_level);
      v->fdump(outfp, indent_level);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_ols_dpb_pic_width {");
    for (const uint32_t& v : vps_ols_dpb_pic_width) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_ols_dpb_pic_height {");
    for (const uint32_t& v : vps_ols_dpb_pic_height) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_ols_dpb_chroma_format {");
    for (const uint32_t& v : vps_ols_dpb_chroma_format) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_ols_dpb_bitdepth_minus8 {");
    for (const uint32_t& v : vps_ols_dpb_bitdepth_minus8) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_ols_dpb_params_idx {");
    for (const uint32_t& v : vps_ols_dpb_params_idx) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_timing_hrd_params_present_flag: %u",
            vps_timing_hrd_params_present_flag);
    if (vps_timing_hrd_params_present_flag) {
      if (general_timing_hrd_parameters) {
        fdump_indent_level(outfp, indent_level);
        general_timing_hrd_parameters->fdump(outfp, indent_level);
      }
      if (vps_max_sublayers_minus1 > 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "vps_sublayer_cpb_params_present_flag: %u",
                vps_sublayer_cpb_params_present_flag);
      }

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vps_num_ols_timing_hrd_params_minus1: %u",
              vps_num_ols_timing_hrd_params_minus1);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "vps_hrd_max_tid {");
      for (const uint32_t& v : vps_hrd_max_tid) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");

      for (const auto& v : ols_timing_hrd_parameters) {
        fdump_indent_level(outfp, indent_level);
        v->fdump(outfp, indent_level);
      }
      if (vps_num_ols_timing_hrd_params_minus1 > 0 &&
          vps_num_ols_timing_hrd_params_minus1 + 1 != NumMultiLayerOlss) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "vps_ols_timing_hrd_idx {");
        for (const uint32_t& v : vps_ols_timing_hrd_idx) {
          fprintf(outfp, " %u", v);
        }
        fprintf(outfp, " }");
      }
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "vps_extension_flag: %u", vps_extension_flag);
  if (vps_extension_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "vps_extension_data_flag {");
    for (const uint32_t& v : vps_extension_data_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

void H266VpsParser::VpsState::deriveOlsValues() noexcept {
  // vps_max_layers_minus1 is u(6), so there are at most 64 layers, and a
  // set of layers fits in a uint64_t mask (bit k is layer k)
  const uint32_t num_layers = vps_max_layers_minus1 + 1;

  // Equation 30
  uint32_t olsModeIdc = vps_each_layer_is_an_ols_flag ? 4 : vps_ols_mode_idc;

  // Equation 31
  if (olsModeIdc == 4 || olsModeIdc == 0 || olsModeIdc == 1) {
    TotalNumOlss = vps_max_layers_minus1 + 1;
  } else if (olsModeIdc == 2) {
    TotalNumOlss = vps_num_output_layer_sets_minus2 + 2;
  } else {
    // vps_ols_mode_idc equal to 3 is reserved
    TotalNumOlss = 0;
  }

  // Equation 28: the reference layers of each layer, only needed for
  // vps_ols_mode_idc equal to 2. dependencyMask[i] has bit j set when
  // dependencyFlag[i][j] is 1. The spec loop sets dependencyFlag[i][j]
  // when layer i refers directly to layer j, or to a layer k < i that
  // depends on layer j, so row i is the direct row OR-ed with the
  // (already complete) rows of its direct reference layers k < i.
  std::array<uint64_t, 64> dependencyMask = {};
  if (olsModeIdc == 2) {
    for (uint32_t i = 0; i < num_layers; i++) {
      uint64_t direct = 0;
      for (uint32_t j = 0; j < num_layers; j++) {
        if (VpsDirectRefLayerFlag[i][j]) {
          direct |= uint64_t{1} << j;
        }
      }
      uint64_t mask = direct;
      for (uint32_t k = 0; k < i; k++) {
        if ((direct >> k) & 1U) {
          mask |= dependencyMask[k];
        }
      }
      dependencyMask[i] = mask;
    }
  }

  // Equations 32 and 33
  NumLayersInOls.assign(TotalNumOlss, 0);
  NumMultiLayerOlss = 0;
  if (TotalNumOlss > 0) {
    NumLayersInOls[0] = 1;
  }
  for (uint32_t i = 1; i < TotalNumOlss; i++) {
    if (vps_each_layer_is_an_ols_flag) {
      NumLayersInOls[i] = 1;
    } else if (vps_ols_mode_idc == 0 || vps_ols_mode_idc == 1) {
      NumLayersInOls[i] = i + 1;
    } else if (vps_ols_mode_idc == 2) {
      // vps_ols_output_layer_flag[] keeps the coded order: row 0 is OLS 1.
      // layerIncludedInOlsFlag[i][] as a mask: the output layers, and the
      // reference layers of each output layer
      const std::vector<uint32_t>& output_layer_flag =
          vps_ols_output_layer_flag[i - 1];
      uint64_t layerIncludedInOls = 0;
      for (uint32_t k = 0; k < num_layers; k++) {
        if (output_layer_flag[k]) {
          layerIncludedInOls |= (uint64_t{1} << k) | dependencyMask[k];
        }
      }
      NumLayersInOls[i] =
          static_cast<uint32_t>(std::bitset<64>(layerIncludedInOls).count());
    }
    if (NumLayersInOls[i] > 1) {
      NumMultiLayerOlss++;
    }
  }
}

}  // namespace h266nal
