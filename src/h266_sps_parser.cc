/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_sps_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse sps state from the supplied buffer.
std::shared_ptr<H266SpsParser::SpsState> H266SpsParser::ParseSps(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseSps(&bit_buffer);
}

std::shared_ptr<H266SpsParser::SpsState> H266SpsParser::ParseSps(
    BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;
  int32_t sgolomb_tmp;

  // H266 seq_parameter_set_rbsp() parser.
  // Section 7.3.2.4 ("Sequence parameter set RBSP syntax") of the H.266
  // standard for a complete description.
  auto sps = std::make_shared<SpsState>();

  // sps_seq_parameter_set_id  u(4)
  if (!bit_buffer->ReadBits(4, sps->sps_seq_parameter_set_id)) {
    return nullptr;
  }

  // sps_video_parameter_set_id  u(4)
  if (!bit_buffer->ReadBits(4, sps->sps_video_parameter_set_id)) {
    return nullptr;
  }

  // Section 7.4.3.4: "The value of sps_max_sublayers_minus1 shall be in the
  // range of 0 to 6, inclusive."

  // sps_max_sublayers_minus1  u(3)
  if (!bit_buffer->ReadBits(3, sps->sps_max_sublayers_minus1)) {
    return nullptr;
  }
  if (sps->sps_max_sublayers_minus1 > 6) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_max_sublayers_minus1: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_max_sublayers_minus1, 0, 6);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // sps_chroma_format_idc  u(2)
  if (!bit_buffer->ReadBits(2, sps->sps_chroma_format_idc)) {
    return nullptr;
  }

  // Section 7.4.3.4: "The value of sps_log2_ctu_size_minus5 shall be in the
  // range of 0 to 2, inclusive."

  // sps_log2_ctu_size_minus5  u(2)
  if (!bit_buffer->ReadBits(2, sps->sps_log2_ctu_size_minus5)) {
    return nullptr;
  }
  if (sps->sps_log2_ctu_size_minus5 > 2) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_log2_ctu_size_minus5: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_log2_ctu_size_minus5, 0, 2);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // Equations 35 and 36
  sps->CtbLog2SizeY = sps->sps_log2_ctu_size_minus5 + 5;
  sps->CtbSizeY = 1U << sps->CtbLog2SizeY;

  // sps_ptl_dpb_hrd_params_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_ptl_dpb_hrd_params_present_flag)) {
    return nullptr;
  }
  if (sps->sps_ptl_dpb_hrd_params_present_flag) {
    // profile_tier_level()
    sps->profile_tier_level = H266ProfileTierLevelParser::ParseProfileTierLevel(
        bit_buffer, 1, sps->sps_max_sublayers_minus1);
    if (sps->profile_tier_level == nullptr) {
      return nullptr;
    }
  }

  // sps_gdr_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_gdr_enabled_flag)) {
    return nullptr;
  }

  // sps_ref_pic_resampling_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_ref_pic_resampling_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_ref_pic_resampling_enabled_flag) {
    // sps_res_change_in_clvs_allowed_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_res_change_in_clvs_allowed_flag)) {
      return nullptr;
    }
  }

  // sps_pic_width_max_in_luma_samples  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_pic_width_max_in_luma_samples)) {
    return nullptr;
  }
  if (sps->sps_pic_width_max_in_luma_samples < 1 ||
      sps->sps_pic_width_max_in_luma_samples > kMaxWidth) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_pic_width_max_in_luma_samples: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_pic_width_max_in_luma_samples, 1,
            static_cast<uint32_t>(kMaxWidth));
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // sps_pic_height_max_in_luma_samples  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_pic_height_max_in_luma_samples)) {
    return nullptr;
  }
  if (sps->sps_pic_height_max_in_luma_samples < 1 ||
      sps->sps_pic_height_max_in_luma_samples > kMaxHeight) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_pic_height_max_in_luma_samples: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_pic_height_max_in_luma_samples, 1,
            static_cast<uint32_t>(kMaxHeight));
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // sps_conformance_window_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_conformance_window_flag)) {
    return nullptr;
  }
  if (sps->sps_conformance_window_flag) {
    // sps_conf_win_left_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_conf_win_left_offset)) {
      return nullptr;
    }
    if (sps->sps_conf_win_left_offset >
        sps->sps_pic_width_max_in_luma_samples) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_conf_win_left_offset: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_conf_win_left_offset, 0,
              static_cast<uint32_t>(sps->sps_pic_width_max_in_luma_samples));
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_conf_win_right_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_conf_win_right_offset)) {
      return nullptr;
    }
    if (sps->sps_conf_win_right_offset >
        sps->sps_pic_width_max_in_luma_samples) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_conf_win_right_offset: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_conf_win_right_offset, 0,
              static_cast<uint32_t>(sps->sps_pic_width_max_in_luma_samples));
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_conf_win_top_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_conf_win_top_offset)) {
      return nullptr;
    }
    if (sps->sps_conf_win_top_offset >
        sps->sps_pic_height_max_in_luma_samples) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_conf_win_top_offset: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_conf_win_top_offset, 0,
              static_cast<uint32_t>(sps->sps_pic_height_max_in_luma_samples));
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_conf_win_bottom_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_conf_win_bottom_offset)) {
      return nullptr;
    }
    if (sps->sps_conf_win_bottom_offset >
        sps->sps_pic_height_max_in_luma_samples) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_conf_win_bottom_offset: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_conf_win_bottom_offset, 0,
              static_cast<uint32_t>(sps->sps_pic_height_max_in_luma_samples));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // sps_subpic_info_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_subpic_info_present_flag)) {
    return nullptr;
  }

  // tmpWidthVal and tmpHeightVal (Section 7.4.3.4)
  const uint32_t tmpWidthVal =
      (sps->sps_pic_width_max_in_luma_samples + sps->CtbSizeY - 1) /
      sps->CtbSizeY;
  const uint32_t tmpHeightVal =
      (sps->sps_pic_height_max_in_luma_samples + sps->CtbSizeY - 1) /
      sps->CtbSizeY;
  if (sps->sps_subpic_info_present_flag) {
    // sps_num_subpics_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_num_subpics_minus1)) {
      return nullptr;
    }
    if (sps->sps_num_subpics_minus1 > (h266limits::MAX_SLICES_PER_AU - 1)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_num_subpics_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_num_subpics_minus1, 0,
              static_cast<uint32_t>(h266limits::MAX_SLICES_PER_AU - 1));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    if (sps->sps_num_subpics_minus1 > 0) {
      // sps_independent_subpics_flag  u(1)
      if (!bit_buffer->ReadBits(1, sps->sps_independent_subpics_flag)) {
        return nullptr;
      }

      // sps_subpic_same_size_flag  u(1)
      if (!bit_buffer->ReadBits(1, sps->sps_subpic_same_size_flag)) {
        return nullptr;
      }
    }
  }

  // sps_subpic_ctu_top_left_x[], sps_subpic_ctu_top_left_y[],
  // sps_subpic_width_minus1[], sps_subpic_height_minus1[],
  // sps_subpic_treated_as_pic_flag[], and
  // sps_loop_filter_across_subpic_enabled_flag[] keep the coded order. The
  // SubpicCtuTopLeftX[], SubpicCtuTopLeftY[], SubpicWidthMinus1[], and
  // SubpicHeightMinus1[] derived values have every subpicture, with the
  // inferred values.
  sps->SubpicCtuTopLeftX.assign(sps->sps_num_subpics_minus1 + 1, 0);
  sps->SubpicCtuTopLeftY.assign(sps->sps_num_subpics_minus1 + 1, 0);
  sps->SubpicWidthMinus1.assign(sps->sps_num_subpics_minus1 + 1,
                                tmpWidthVal - 1);
  sps->SubpicHeightMinus1.assign(sps->sps_num_subpics_minus1 + 1,
                                 tmpHeightVal - 1);
  if (sps->sps_subpic_info_present_flag) {
    for (uint32_t i = 0;
         sps->sps_num_subpics_minus1 > 0 && i <= sps->sps_num_subpics_minus1;
         i++) {
      if (!sps->sps_subpic_same_size_flag || i == 0) {
        if (i > 0 && sps->sps_pic_width_max_in_luma_samples > sps->CtbSizeY) {
          // sps_subpic_ctu_top_left_x  u(ceil_log2(tmpWidthVal))
          if (!bit_buffer->ReadBits(ceil_log2(tmpWidthVal), bits_tmp)) {
            return nullptr;
          }
          sps->sps_subpic_ctu_top_left_x.push_back(bits_tmp);
          sps->SubpicCtuTopLeftX[i] = sps->sps_subpic_ctu_top_left_x.back();
        }
        if (i > 0 && sps->sps_pic_height_max_in_luma_samples > sps->CtbSizeY) {
          // sps_subpic_ctu_top_left_y  u(ceil_log2(tmpHeightVal))
          if (!bit_buffer->ReadBits(ceil_log2(tmpHeightVal), bits_tmp)) {
            return nullptr;
          }
          sps->sps_subpic_ctu_top_left_y.push_back(bits_tmp);
          sps->SubpicCtuTopLeftY[i] = sps->sps_subpic_ctu_top_left_y.back();
        }

        // Section 7.4.3.4: "The value of ( sps_subpic_ctu_top_left_x[ i ] *
        // CtbSizeY ) shall be less than ( sps_pic_width_max_in_luma_samples -
        // sps_conf_win_right_offset * SubWidthC )" (and the same for y): the
        // top-left CTU is inside the picture. The inferred width and height
        // below rely on it.
        if (sps->SubpicCtuTopLeftX[i] >= tmpWidthVal) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid sps_subpic_ctu_top_left_x[%" PRIu32 "]: %" PRIu32
                  " not in range [0, %" PRIu32 "]\n",
                  i, sps->SubpicCtuTopLeftX[i], tmpWidthVal - 1);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        if (sps->SubpicCtuTopLeftY[i] >= tmpHeightVal) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid sps_subpic_ctu_top_left_y[%" PRIu32 "]: %" PRIu32
                  " not in range [0, %" PRIu32 "]\n",
                  i, sps->SubpicCtuTopLeftY[i], tmpHeightVal - 1);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        if (i < sps->sps_num_subpics_minus1 &&
            sps->sps_pic_width_max_in_luma_samples > sps->CtbSizeY) {
          // sps_subpic_width_minus1  u(ceil_log2(tmpWidthVal))
          if (!bit_buffer->ReadBits(ceil_log2(tmpWidthVal), bits_tmp)) {
            return nullptr;
          }
          sps->sps_subpic_width_minus1.push_back(bits_tmp);
          sps->SubpicWidthMinus1[i] = sps->sps_subpic_width_minus1.back();
        } else {
          sps->SubpicWidthMinus1[i] =
              tmpWidthVal - sps->SubpicCtuTopLeftX[i] - 1;
        }
        if (i < sps->sps_num_subpics_minus1 &&
            sps->sps_pic_height_max_in_luma_samples > sps->CtbSizeY) {
          // sps_subpic_height_minus1  u(ceil_log2(tmpHeightVal))
          if (!bit_buffer->ReadBits(ceil_log2(tmpHeightVal), bits_tmp)) {
            return nullptr;
          }
          sps->sps_subpic_height_minus1.push_back(bits_tmp);
          sps->SubpicHeightMinus1[i] = sps->sps_subpic_height_minus1.back();
        } else {
          sps->SubpicHeightMinus1[i] =
              tmpHeightVal - sps->SubpicCtuTopLeftY[i] - 1;
        }
      } else {
        // Equation 37
        const uint32_t numSubpicCols =
            tmpWidthVal / (sps->SubpicWidthMinus1[0] + 1);
        if (numSubpicCols == 0) {
          return nullptr;
        }
        sps->SubpicCtuTopLeftX[i] =
            (i % numSubpicCols) * (sps->SubpicWidthMinus1[0] + 1);
        sps->SubpicCtuTopLeftY[i] =
            (i / numSubpicCols) * (sps->SubpicHeightMinus1[0] + 1);
        sps->SubpicWidthMinus1[i] = sps->SubpicWidthMinus1[0];
        sps->SubpicHeightMinus1[i] = sps->SubpicHeightMinus1[0];
      }

      // Section 6.3.1: the subpictures partition the picture, "with no
      // overlaps, no gaps, and no CTUs in the union that are outside the
      // picture". A coded width or height, or the position of a same size
      // subpicture (Equation 37), must not take the subpicture past the
      // picture.
      if (sps->SubpicCtuTopLeftX[i] + sps->SubpicWidthMinus1[i] >=
              tmpWidthVal ||
          sps->SubpicCtuTopLeftY[i] + sps->SubpicHeightMinus1[i] >=
              tmpHeightVal) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid subpicture %" PRIu32 ": CTUs [%" PRIu32 ", %" PRIu32
                "]x[%" PRIu32 ", %" PRIu32 "] not inside the %" PRIu32
                "x%" PRIu32 " CTU picture\n",
                i, sps->SubpicCtuTopLeftX[i],
                sps->SubpicCtuTopLeftX[i] + sps->SubpicWidthMinus1[i],
                sps->SubpicCtuTopLeftY[i],
                sps->SubpicCtuTopLeftY[i] + sps->SubpicHeightMinus1[i],
                tmpWidthVal, tmpHeightVal);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      if (!sps->sps_independent_subpics_flag) {
        // sps_subpic_treated_as_pic_flag  u(1)
        if (!bit_buffer->ReadBits(1, bits_tmp)) {
          return nullptr;
        }
        sps->sps_subpic_treated_as_pic_flag.push_back(bits_tmp);

        // sps_loop_filter_across_subpic_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, bits_tmp)) {
          return nullptr;
        }
        sps->sps_loop_filter_across_subpic_enabled_flag.push_back(bits_tmp);
      }
    }

    // sps_subpic_id_len_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_subpic_id_len_minus1)) {
      return nullptr;
    }
    if (sps->sps_subpic_id_len_minus1 > 15) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_subpic_id_len_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_subpic_id_len_minus1, 0, 15);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_subpic_id_mapping_explicitly_signalled_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, sps->sps_subpic_id_mapping_explicitly_signalled_flag)) {
      return nullptr;
    }
    if (sps->sps_subpic_id_mapping_explicitly_signalled_flag) {
      // sps_subpic_id_mapping_present_flag  u(1)
      if (!bit_buffer->ReadBits(1, sps->sps_subpic_id_mapping_present_flag)) {
        return nullptr;
      }
      if (sps->sps_subpic_id_mapping_present_flag) {
        for (uint32_t i = 0; i <= sps->sps_num_subpics_minus1; i++) {
          // sps_subpic_id  u($sps_subpic_id_len_minus1 + 1)
          if (!bit_buffer->ReadBits(sps->sps_subpic_id_len_minus1 + 1,
                                    bits_tmp)) {
            return nullptr;
          }
          sps->sps_subpic_id.push_back(bits_tmp);
        }
      }
    }
  }

  // Section 7.4.3.4: "sps_bitdepth_minus8 shall be in the range of 0 to 8,
  // inclusive."

  // sps_bitdepth_minus8  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(sps->sps_bitdepth_minus8)) {
    return nullptr;
  }
  if (sps->sps_bitdepth_minus8 > 8) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_bitdepth_minus8: %" PRIu32 " not in range [%" PRIu32
            ", %" PRIu32 "]\n",
            sps->sps_bitdepth_minus8, 0, 8);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // sps_entropy_coding_sync_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_entropy_coding_sync_enabled_flag)) {
    return nullptr;
  }

  // sps_entry_point_offsets_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_entry_point_offsets_present_flag)) {
    return nullptr;
  }

  // sps_log2_max_pic_order_cnt_lsb_minus4  u(4)
  if (!bit_buffer->ReadBits(4, sps->sps_log2_max_pic_order_cnt_lsb_minus4)) {
    return nullptr;
  }
  if (sps->sps_log2_max_pic_order_cnt_lsb_minus4 > 12) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_log2_max_pic_order_cnt_lsb_minus4: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_log2_max_pic_order_cnt_lsb_minus4, 0, 12);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // sps_poc_msb_cycle_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_poc_msb_cycle_flag)) {
    return nullptr;
  }
  if (sps->sps_poc_msb_cycle_flag) {
    // sps_poc_msb_cycle_len_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_poc_msb_cycle_len_minus1)) {
      return nullptr;
    }
    if (sps->sps_poc_msb_cycle_len_minus1 >
        (27 - sps->sps_log2_max_pic_order_cnt_lsb_minus4)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_poc_msb_cycle_len_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_poc_msb_cycle_len_minus1, 0,
              static_cast<uint32_t>(
                  27 - sps->sps_log2_max_pic_order_cnt_lsb_minus4));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // sps_num_extra_ph_bytes  u(2)
  if (!bit_buffer->ReadBits(2, sps->sps_num_extra_ph_bytes)) {
    return nullptr;
  }
  for (uint32_t i = 0; i < (sps->sps_num_extra_ph_bytes * 8); i++) {
    // sps_extra_ph_bit_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    sps->sps_extra_ph_bit_present_flag.push_back(bits_tmp);

    // Equation 41
    if (sps->sps_extra_ph_bit_present_flag.back()) {
      sps->NumExtraPhBits++;
    }
  }

  // sps_num_extra_sh_bytes  u(2)
  if (!bit_buffer->ReadBits(2, sps->sps_num_extra_sh_bytes)) {
    return nullptr;
  }
  for (uint32_t i = 0; i < (sps->sps_num_extra_sh_bytes * 8); i++) {
    // sps_extra_sh_bit_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    sps->sps_extra_sh_bit_present_flag.push_back(bits_tmp);

    // Equation 42
    if (sps->sps_extra_sh_bit_present_flag.back()) {
      sps->NumExtraShBits++;
    }
  }
  if (sps->sps_ptl_dpb_hrd_params_present_flag) {
    if (sps->sps_max_sublayers_minus1 > 0) {
      // sps_sublayer_dpb_params_flag  u(1)
      if (!bit_buffer->ReadBits(1, sps->sps_sublayer_dpb_params_flag)) {
        return nullptr;
      }
    }

    // dpb_parameters()
    sps->dpb_parameters = H266DpbParametersParser::ParseDpbParameters(
        bit_buffer, sps->sps_max_sublayers_minus1,
        sps->sps_sublayer_dpb_params_flag);
    if (sps->dpb_parameters == nullptr) {
      return nullptr;
    }
  }

  // sps_log2_min_luma_coding_block_size_minus2  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_log2_min_luma_coding_block_size_minus2)) {
    return nullptr;
  }
  if (sps->sps_log2_min_luma_coding_block_size_minus2 >
      (sps->CtbLog2SizeY - 2)) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_log2_min_luma_coding_block_size_minus2: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_log2_min_luma_coding_block_size_minus2, 0,
            static_cast<uint32_t>(sps->CtbLog2SizeY - 2));
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // Equations 43 and 44
  sps->MinCbLog2SizeY = sps->sps_log2_min_luma_coding_block_size_minus2 + 2;
  sps->MinCbSizeY = 1U << sps->MinCbLog2SizeY;

  // sps_partition_constraints_override_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(
          1, sps->sps_partition_constraints_override_enabled_flag)) {
    return nullptr;
  }

  // sps_log2_diff_min_qt_min_cb_intra_slice_luma  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_log2_diff_min_qt_min_cb_intra_slice_luma)) {
    return nullptr;
  }
  if (sps->sps_log2_diff_min_qt_min_cb_intra_slice_luma > 6) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_log2_diff_min_qt_min_cb_intra_slice_luma: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_log2_diff_min_qt_min_cb_intra_slice_luma, 0, 6);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // sps_max_mtt_hierarchy_depth_intra_slice_luma  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_max_mtt_hierarchy_depth_intra_slice_luma)) {
    return nullptr;
  }
  if (sps->sps_max_mtt_hierarchy_depth_intra_slice_luma >
      (2 * (sps->CtbLog2SizeY - sps->MinCbLog2SizeY))) {
#ifdef FPRINT_ERRORS
    fprintf(
        stderr,
        "invalid sps_max_mtt_hierarchy_depth_intra_slice_luma: %" PRIu32
        " not in range [%" PRIu32 ", %" PRIu32 "]\n",
        sps->sps_max_mtt_hierarchy_depth_intra_slice_luma, 0,
        static_cast<uint32_t>(2 * (sps->CtbLog2SizeY - sps->MinCbLog2SizeY)));
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  if (sps->sps_max_mtt_hierarchy_depth_intra_slice_luma != 0) {
    // sps_log2_diff_max_bt_min_qt_intra_slice_luma  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_log2_diff_max_bt_min_qt_intra_slice_luma)) {
      return nullptr;
    }
    if (sps->sps_log2_diff_max_bt_min_qt_intra_slice_luma > 6) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_log2_diff_max_bt_min_qt_intra_slice_luma: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_log2_diff_max_bt_min_qt_intra_slice_luma, 0, 6);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_log2_diff_max_tt_min_qt_intra_slice_luma  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_log2_diff_max_tt_min_qt_intra_slice_luma)) {
      return nullptr;
    }
    if (sps->sps_log2_diff_max_tt_min_qt_intra_slice_luma > 6) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_log2_diff_max_tt_min_qt_intra_slice_luma: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_log2_diff_max_tt_min_qt_intra_slice_luma, 0, 6);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  if (sps->sps_chroma_format_idc != 0) {
    // sps_qtbtt_dual_tree_intra_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_qtbtt_dual_tree_intra_flag)) {
      return nullptr;
    }
  }
  if (sps->sps_qtbtt_dual_tree_intra_flag) {
    // sps_log2_diff_min_qt_min_cb_intra_slice_chroma  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_log2_diff_min_qt_min_cb_intra_slice_chroma)) {
      return nullptr;
    }
    if (sps->sps_log2_diff_min_qt_min_cb_intra_slice_chroma > 6) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_log2_diff_min_qt_min_cb_intra_slice_chroma: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_log2_diff_min_qt_min_cb_intra_slice_chroma, 0, 6);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_max_mtt_hierarchy_depth_intra_slice_chroma  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_max_mtt_hierarchy_depth_intra_slice_chroma)) {
      return nullptr;
    }
    if (sps->sps_max_mtt_hierarchy_depth_intra_slice_chroma >
        (2 * (sps->CtbLog2SizeY - sps->MinCbLog2SizeY))) {
#ifdef FPRINT_ERRORS
      fprintf(
          stderr,
          "invalid sps_max_mtt_hierarchy_depth_intra_slice_chroma: %" PRIu32
          " not in range [%" PRIu32 ", %" PRIu32 "]\n",
          sps->sps_max_mtt_hierarchy_depth_intra_slice_chroma, 0,
          static_cast<uint32_t>(2 * (sps->CtbLog2SizeY - sps->MinCbLog2SizeY)));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    if (sps->sps_max_mtt_hierarchy_depth_intra_slice_chroma != 0) {
      // sps_log2_diff_max_bt_min_qt_intra_slice_chroma  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              sps->sps_log2_diff_max_bt_min_qt_intra_slice_chroma)) {
        return nullptr;
      }
      if (sps->sps_log2_diff_max_bt_min_qt_intra_slice_chroma > 6) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid sps_log2_diff_max_bt_min_qt_intra_slice_chroma: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_log2_diff_max_bt_min_qt_intra_slice_chroma, 0, 6);
#endif  // FPRINT_ERRORS
        return nullptr;
      }

      // sps_log2_diff_max_tt_min_qt_intra_slice_chroma  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              sps->sps_log2_diff_max_tt_min_qt_intra_slice_chroma)) {
        return nullptr;
      }
      if (sps->sps_log2_diff_max_tt_min_qt_intra_slice_chroma > 6) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid sps_log2_diff_max_tt_min_qt_intra_slice_chroma: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_log2_diff_max_tt_min_qt_intra_slice_chroma, 0, 6);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }
  }

  // sps_log2_diff_min_qt_min_cb_inter_slice  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_log2_diff_min_qt_min_cb_inter_slice)) {
    return nullptr;
  }
  if (sps->sps_log2_diff_min_qt_min_cb_inter_slice > 6) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_log2_diff_min_qt_min_cb_inter_slice: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_log2_diff_min_qt_min_cb_inter_slice, 0, 6);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // sps_max_mtt_hierarchy_depth_inter_slice  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_max_mtt_hierarchy_depth_inter_slice)) {
    return nullptr;
  }
  if (sps->sps_max_mtt_hierarchy_depth_inter_slice >
      (2 * (sps->CtbLog2SizeY - sps->MinCbLog2SizeY))) {
#ifdef FPRINT_ERRORS
    fprintf(
        stderr,
        "invalid sps_max_mtt_hierarchy_depth_inter_slice: %" PRIu32
        " not in range [%" PRIu32 ", %" PRIu32 "]\n",
        sps->sps_max_mtt_hierarchy_depth_inter_slice, 0,
        static_cast<uint32_t>(2 * (sps->CtbLog2SizeY - sps->MinCbLog2SizeY)));
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  if (sps->sps_max_mtt_hierarchy_depth_inter_slice != 0) {
    // sps_log2_diff_max_bt_min_qt_inter_slice  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_log2_diff_max_bt_min_qt_inter_slice)) {
      return nullptr;
    }
    if (sps->sps_log2_diff_max_bt_min_qt_inter_slice > 6) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_log2_diff_max_bt_min_qt_inter_slice: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_log2_diff_max_bt_min_qt_inter_slice, 0, 6);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_log2_diff_max_tt_min_qt_inter_slice  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_log2_diff_max_tt_min_qt_inter_slice)) {
      return nullptr;
    }
    if (sps->sps_log2_diff_max_tt_min_qt_inter_slice > 6) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_log2_diff_max_tt_min_qt_inter_slice: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_log2_diff_max_tt_min_qt_inter_slice, 0, 6);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  if (sps->CtbSizeY > 32) {
    // sps_max_luma_transform_size_64_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_max_luma_transform_size_64_flag)) {
      return nullptr;
    }
  }

  // sps_transform_skip_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_transform_skip_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_transform_skip_enabled_flag) {
    // sps_log2_transform_skip_max_size_minus2  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_log2_transform_skip_max_size_minus2)) {
      return nullptr;
    }
    if (sps->sps_log2_transform_skip_max_size_minus2 > 3) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_log2_transform_skip_max_size_minus2: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_log2_transform_skip_max_size_minus2, 0, 3);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_bdpcm_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_bdpcm_enabled_flag)) {
      return nullptr;
    }
  }

  // sps_mts_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_mts_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_mts_enabled_flag) {
    // sps_explicit_mts_intra_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_explicit_mts_intra_enabled_flag)) {
      return nullptr;
    }

    // sps_explicit_mts_inter_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_explicit_mts_inter_enabled_flag)) {
      return nullptr;
    }
  }

  // sps_lfnst_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_lfnst_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_chroma_format_idc != 0) {
    // sps_joint_cbcr_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_joint_cbcr_enabled_flag)) {
      return nullptr;
    }

    // sps_same_qp_table_for_chroma_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_same_qp_table_for_chroma_flag)) {
      return nullptr;
    }
    const uint32_t numQpTables =
        sps->sps_same_qp_table_for_chroma_flag
            ? 1
            : (sps->sps_joint_cbcr_enabled_flag ? 3 : 2);
    for (uint32_t i = 0; i < numQpTables; i++) {
      sps->sps_delta_qp_in_val_minus1.emplace_back();
      sps->sps_delta_qp_diff_val.emplace_back();

      // sps_qp_table_start_minus26  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
        return nullptr;
      }
      if (sgolomb_tmp <
              (-26 - 6 * static_cast<int32_t>(sps->sps_bitdepth_minus8)) ||
          sgolomb_tmp > 36) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid sps_qp_table_start_minus26: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                sgolomb_tmp,
                static_cast<int32_t>(
                    -26 - 6 * static_cast<int32_t>(sps->sps_bitdepth_minus8)),
                36);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      sps->sps_qp_table_start_minus26.push_back(sgolomb_tmp);

      // sps_num_points_in_qp_table_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      if (golomb_tmp > (36 + 6 * sps->sps_bitdepth_minus8)) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid sps_num_points_in_qp_table_minus1: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                golomb_tmp, 0,
                static_cast<uint32_t>(36 + 6 * sps->sps_bitdepth_minus8));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      sps->sps_num_points_in_qp_table_minus1.push_back(golomb_tmp);
      for (uint32_t j = 0; j <= sps->sps_num_points_in_qp_table_minus1.back();
           j++) {
        // sps_delta_qp_in_val_minus1  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        sps->sps_delta_qp_in_val_minus1.back().push_back(golomb_tmp);

        // sps_delta_qp_diff_val  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        sps->sps_delta_qp_diff_val.back().push_back(golomb_tmp);
      }
    }
  }

  // sps_sao_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_sao_enabled_flag)) {
    return nullptr;
  }

  // sps_alf_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_alf_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_alf_enabled_flag && sps->sps_chroma_format_idc != 0) {
    // sps_ccalf_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_ccalf_enabled_flag)) {
      return nullptr;
    }
  }

  // sps_lmcs_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_lmcs_enabled_flag)) {
    return nullptr;
  }

  // sps_weighted_pred_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_weighted_pred_flag)) {
    return nullptr;
  }

  // sps_weighted_bipred_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_weighted_bipred_flag)) {
    return nullptr;
  }

  // sps_long_term_ref_pics_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_long_term_ref_pics_flag)) {
    return nullptr;
  }
  if (sps->sps_video_parameter_set_id > 0) {
    // sps_inter_layer_prediction_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              sps->sps_inter_layer_prediction_enabled_flag)) {
      return nullptr;
    }
  }

  // sps_idr_rpl_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_idr_rpl_present_flag)) {
    return nullptr;
  }

  // sps_rpl1_same_as_rpl0_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_rpl1_same_as_rpl0_flag)) {
    return nullptr;
  }

  // ref_pic_list_struct[][] has a row per list (one row when
  // sps_rpl1_same_as_rpl0_flag is 1: see getRefPicListStruct())
  for (uint32_t i = 0; i < (sps->sps_rpl1_same_as_rpl0_flag ? 1 : 2); i++) {
    sps->ref_pic_list_struct.emplace_back();

    // sps_num_ref_pic_lists  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
      return nullptr;
    }
    if (golomb_tmp > (h266limits::MAX_NUM_REF_PIC_LISTS)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_num_ref_pic_lists: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              golomb_tmp, 0,
              static_cast<uint32_t>(h266limits::MAX_NUM_REF_PIC_LISTS));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    sps->sps_num_ref_pic_lists.push_back(golomb_tmp);
    for (uint32_t j = 0; j < sps->sps_num_ref_pic_lists[i]; j++) {
      // ref_pic_list_struct()
      {
        auto ref_pic_list_struct_tmp =
            H266RefPicListStructParser::ParseRefPicListStruct(
                bit_buffer, i, j, sps->sps_num_ref_pic_lists[i],
                sps->sps_long_term_ref_pics_flag,
                sps->sps_inter_layer_prediction_enabled_flag,
                sps->sps_weighted_pred_flag, sps->sps_weighted_bipred_flag,
                sps->sps_log2_max_pic_order_cnt_lsb_minus4);
        if (ref_pic_list_struct_tmp == nullptr) {
          return nullptr;
        }
        sps->ref_pic_list_struct.back().push_back(
            std::move(ref_pic_list_struct_tmp));
      }
    }
  }

  // sps_ref_wraparound_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_ref_wraparound_enabled_flag)) {
    return nullptr;
  }

  // sps_temporal_mvp_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_temporal_mvp_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_temporal_mvp_enabled_flag) {
    // sps_sbtmvp_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_sbtmvp_enabled_flag)) {
      return nullptr;
    }
  }

  // sps_amvr_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_amvr_enabled_flag)) {
    return nullptr;
  }

  // sps_bdof_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_bdof_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_bdof_enabled_flag) {
    // sps_bdof_control_present_in_ph_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_bdof_control_present_in_ph_flag)) {
      return nullptr;
    }
  }

  // sps_smvd_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_smvd_enabled_flag)) {
    return nullptr;
  }

  // sps_dmvr_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_dmvr_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_dmvr_enabled_flag) {
    // sps_dmvr_control_present_in_ph_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_dmvr_control_present_in_ph_flag)) {
      return nullptr;
    }
  }

  // sps_mmvd_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_mmvd_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_mmvd_enabled_flag) {
    // sps_mmvd_fullpel_only_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_mmvd_fullpel_only_enabled_flag)) {
      return nullptr;
    }
  }

  // sps_six_minus_max_num_merge_cand  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_six_minus_max_num_merge_cand)) {
    return nullptr;
  }
  if (sps->sps_six_minus_max_num_merge_cand > 5) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_six_minus_max_num_merge_cand: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_six_minus_max_num_merge_cand, 0, 5);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // Equation 58
  sps->MaxNumMergeCand = 6 - sps->sps_six_minus_max_num_merge_cand;

  // sps_sbt_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_sbt_enabled_flag)) {
    return nullptr;
  }

  // sps_affine_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_affine_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_affine_enabled_flag) {
    // sps_five_minus_max_num_subblock_merge_cand  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_five_minus_max_num_subblock_merge_cand)) {
      return nullptr;
    }
    if (sps->sps_five_minus_max_num_subblock_merge_cand > 5) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_five_minus_max_num_subblock_merge_cand: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_five_minus_max_num_subblock_merge_cand, 0, 5);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sps_6param_affine_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_6param_affine_enabled_flag)) {
      return nullptr;
    }
    if (sps->sps_amvr_enabled_flag) {
      // sps_affine_amvr_enabled_flag  u(1)
      if (!bit_buffer->ReadBits(1, sps->sps_affine_amvr_enabled_flag)) {
        return nullptr;
      }
    }

    // sps_affine_prof_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_affine_prof_enabled_flag)) {
      return nullptr;
    }
    if (sps->sps_affine_prof_enabled_flag) {
      // sps_prof_control_present_in_ph_flag  u(1)
      if (!bit_buffer->ReadBits(1, sps->sps_prof_control_present_in_ph_flag)) {
        return nullptr;
      }
    }
  }

  // sps_bcw_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_bcw_enabled_flag)) {
    return nullptr;
  }

  // sps_ciip_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_ciip_enabled_flag)) {
    return nullptr;
  }
  if (sps->MaxNumMergeCand >= 2) {
    // sps_gpm_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_gpm_enabled_flag)) {
      return nullptr;
    }
    if (sps->sps_gpm_enabled_flag && sps->MaxNumMergeCand >= 3) {
      // sps_max_num_merge_cand_minus_max_num_gpm_cand  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              sps->sps_max_num_merge_cand_minus_max_num_gpm_cand)) {
        return nullptr;
      }
      if (sps->sps_max_num_merge_cand_minus_max_num_gpm_cand >
          (sps->MaxNumMergeCand - 2)) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid sps_max_num_merge_cand_minus_max_num_gpm_cand: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_max_num_merge_cand_minus_max_num_gpm_cand, 0,
            static_cast<uint32_t>(sps->MaxNumMergeCand - 2));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }
  }

  // sps_log2_parallel_merge_level_minus2  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          sps->sps_log2_parallel_merge_level_minus2)) {
    return nullptr;
  }
  if (sps->sps_log2_parallel_merge_level_minus2 > (sps->CtbLog2SizeY - 2)) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sps_log2_parallel_merge_level_minus2: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            sps->sps_log2_parallel_merge_level_minus2, 0,
            static_cast<uint32_t>(sps->CtbLog2SizeY - 2));
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // sps_isp_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_isp_enabled_flag)) {
    return nullptr;
  }

  // sps_mrl_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_mrl_enabled_flag)) {
    return nullptr;
  }

  // sps_mip_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_mip_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_chroma_format_idc != 0) {
    // sps_cclm_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_cclm_enabled_flag)) {
      return nullptr;
    }
  }
  if (sps->sps_chroma_format_idc == 1) {
    // sps_chroma_horizontal_collocated_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_chroma_horizontal_collocated_flag)) {
      return nullptr;
    }

    // sps_chroma_vertical_collocated_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_chroma_vertical_collocated_flag)) {
      return nullptr;
    }
  }

  // sps_palette_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_palette_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_chroma_format_idc == 3 &&
      !sps->sps_max_luma_transform_size_64_flag) {
    // sps_act_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_act_enabled_flag)) {
      return nullptr;
    }
  }
  if (sps->sps_transform_skip_enabled_flag || sps->sps_palette_enabled_flag) {
    // sps_min_qp_prime_ts  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_min_qp_prime_ts)) {
      return nullptr;
    }
    if (sps->sps_min_qp_prime_ts > 8) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_min_qp_prime_ts: %" PRIu32 " not in range [%" PRIu32
              ", %" PRIu32 "]\n",
              sps->sps_min_qp_prime_ts, 0, 8);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // sps_ibc_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_ibc_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_ibc_enabled_flag) {
    // sps_six_minus_max_num_ibc_merge_cand  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            sps->sps_six_minus_max_num_ibc_merge_cand)) {
      return nullptr;
    }
    if (sps->sps_six_minus_max_num_ibc_merge_cand > 5) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_six_minus_max_num_ibc_merge_cand: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_six_minus_max_num_ibc_merge_cand, 0, 5);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // sps_ladf_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_ladf_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_ladf_enabled_flag) {
    // sps_num_ladf_intervals_minus2  u(2)
    if (!bit_buffer->ReadBits(2, sps->sps_num_ladf_intervals_minus2)) {
      return nullptr;
    }

    // sps_ladf_lowest_interval_qp_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(
            sps->sps_ladf_lowest_interval_qp_offset)) {
      return nullptr;
    }
    for (uint32_t i = 0; i < sps->sps_num_ladf_intervals_minus2 + 1; i++) {
      // sps_ladf_qp_offset  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
        return nullptr;
      }
      sps->sps_ladf_qp_offset.push_back(sgolomb_tmp);

      // sps_ladf_delta_threshold_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      sps->sps_ladf_delta_threshold_minus1.push_back(golomb_tmp);
    }
  }

  // sps_explicit_scaling_list_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_explicit_scaling_list_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_lfnst_enabled_flag &&
      sps->sps_explicit_scaling_list_enabled_flag) {
    // sps_scaling_matrix_for_lfnst_disabled_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, sps->sps_scaling_matrix_for_lfnst_disabled_flag)) {
      return nullptr;
    }
  }
  if (sps->sps_act_enabled_flag &&
      sps->sps_explicit_scaling_list_enabled_flag) {
    // sps_scaling_matrix_for_alternative_colour_space_disabled_flag  u(1)
    if (!bit_buffer->ReadBits(
            1,
            sps->sps_scaling_matrix_for_alternative_colour_space_disabled_flag)) {
      return nullptr;
    }
  }
  if (sps->sps_scaling_matrix_for_alternative_colour_space_disabled_flag) {
    // sps_scaling_matrix_designated_colour_space_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, sps->sps_scaling_matrix_designated_colour_space_flag)) {
      return nullptr;
    }
  }

  // sps_dep_quant_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_dep_quant_enabled_flag)) {
    return nullptr;
  }

  // sps_sign_data_hiding_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_sign_data_hiding_enabled_flag)) {
    return nullptr;
  }

  // sps_virtual_boundaries_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_virtual_boundaries_enabled_flag)) {
    return nullptr;
  }
  if (sps->sps_virtual_boundaries_enabled_flag) {
    // sps_virtual_boundaries_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_virtual_boundaries_present_flag)) {
      return nullptr;
    }
    if (sps->sps_virtual_boundaries_present_flag) {
      // sps_num_ver_virtual_boundaries  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              sps->sps_num_ver_virtual_boundaries)) {
        return nullptr;
      }
      if (sps->sps_num_ver_virtual_boundaries > 3) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid sps_num_ver_virtual_boundaries: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                sps->sps_num_ver_virtual_boundaries, 0, 3);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      for (uint32_t i = 0; i < sps->sps_num_ver_virtual_boundaries; i++) {
        // sps_virtual_boundary_pos_x_minus1  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        sps->sps_virtual_boundary_pos_x_minus1.push_back(golomb_tmp);
      }

      // sps_num_hor_virtual_boundaries  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              sps->sps_num_hor_virtual_boundaries)) {
        return nullptr;
      }
      if (sps->sps_num_hor_virtual_boundaries > 3) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid sps_num_hor_virtual_boundaries: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                sps->sps_num_hor_virtual_boundaries, 0, 3);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      for (uint32_t i = 0; i < sps->sps_num_hor_virtual_boundaries; i++) {
        // sps_virtual_boundary_pos_y_minus1  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        sps->sps_virtual_boundary_pos_y_minus1.push_back(golomb_tmp);
      }
    }
  }
  if (sps->sps_ptl_dpb_hrd_params_present_flag) {
    // sps_timing_hrd_params_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_timing_hrd_params_present_flag)) {
      return nullptr;
    }
    if (sps->sps_timing_hrd_params_present_flag) {
      // general_timing_hrd_parameters()
      sps->general_timing_hrd_parameters =
          H266GeneralTimingHrdParametersParser::ParseGeneralTimingHrdParameters(
              bit_buffer);
      if (sps->general_timing_hrd_parameters == nullptr) {
        return nullptr;
      }
      if (sps->sps_max_sublayers_minus1 > 0) {
        // sps_sublayer_cpb_params_present_flag  u(1)
        if (!bit_buffer->ReadBits(1,
                                  sps->sps_sublayer_cpb_params_present_flag)) {
          return nullptr;
        }
      }
      const uint32_t firstSubLayer = sps->sps_sublayer_cpb_params_present_flag
                                         ? 0
                                         : sps->sps_max_sublayers_minus1;

      // ols_timing_hrd_parameters()
      sps->ols_timing_hrd_parameters =
          H266OlsTimingHrdParametersParser::ParseOlsTimingHrdParameters(
              bit_buffer, firstSubLayer, sps->sps_max_sublayers_minus1,
              sps->general_timing_hrd_parameters
                  ->general_nal_hrd_params_present_flag,
              sps->general_timing_hrd_parameters
                  ->general_vcl_hrd_params_present_flag,
              sps->general_timing_hrd_parameters
                  ->general_du_hrd_params_present_flag,
              sps->general_timing_hrd_parameters->hrd_cpb_cnt_minus1);
      if (sps->ols_timing_hrd_parameters == nullptr) {
        return nullptr;
      }
    }
  }

  // sps_field_seq_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_field_seq_flag)) {
    return nullptr;
  }

  // sps_vui_parameters_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_vui_parameters_present_flag)) {
    return nullptr;
  }
  if (sps->sps_vui_parameters_present_flag) {
    // sps_vui_payload_size_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(sps->sps_vui_payload_size_minus1)) {
      return nullptr;
    }
    if (sps->sps_vui_payload_size_minus1 > 1023) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sps_vui_payload_size_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              sps->sps_vui_payload_size_minus1, 0, 1023);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    while (!byte_aligned(bit_buffer)) {
      // sps_vui_alignment_zero_bit  f(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
    }

    // vui_payload()
    sps->vui_payload = H266VuiPayloadParser::ParseVuiPayload(
        bit_buffer, sps->sps_vui_payload_size_minus1 + 1);
    if (sps->vui_payload == nullptr) {
      return nullptr;
    }
  }

  // sps_extension_flag  u(1)
  if (!bit_buffer->ReadBits(1, sps->sps_extension_flag)) {
    return nullptr;
  }
  if (sps->sps_extension_flag) {
    // sps_range_extension_flag  u(1)
    if (!bit_buffer->ReadBits(1, sps->sps_range_extension_flag)) {
      return nullptr;
    }

    // sps_extension_7bits  u(7)
    if (!bit_buffer->ReadBits(7, sps->sps_extension_7bits)) {
      return nullptr;
    }
    if (sps->sps_range_extension_flag) {
      // sps_range_extension()
      sps->sps_range_extension =
          H266SpsRangeExtensionParser::ParseSpsRangeExtension(
              bit_buffer, sps->sps_transform_skip_enabled_flag);
      if (sps->sps_range_extension == nullptr) {
        return nullptr;
      }
    }
  }
  if (sps->sps_extension_7bits) {
    while (more_rbsp_data(bit_buffer)) {
      // sps_extension_data_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      sps->sps_extension_data_flag.push_back(bits_tmp);
    }
  }
  rbsp_trailing_bits(bit_buffer);

  return sps;
}

#ifdef FDUMP_DEFINE
void H266SpsParser::SpsState::fdump(FILE* outfp, int indent_level,
                                    ParsingOptions parsing_options) const {
  fprintf(outfp, "sps {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_seq_parameter_set_id: %u", sps_seq_parameter_set_id);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_video_parameter_set_id: %u", sps_video_parameter_set_id);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_max_sublayers_minus1: %u", sps_max_sublayers_minus1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_chroma_format_idc: %u", sps_chroma_format_idc);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_log2_ctu_size_minus5: %u", sps_log2_ctu_size_minus5);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_ptl_dpb_hrd_params_present_flag: %u",
          sps_ptl_dpb_hrd_params_present_flag);
  if (sps_ptl_dpb_hrd_params_present_flag) {
    if (profile_tier_level) {
      fdump_indent_level(outfp, indent_level);
      profile_tier_level->fdump(outfp, indent_level);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_gdr_enabled_flag: %u", sps_gdr_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_ref_pic_resampling_enabled_flag: %u",
          sps_ref_pic_resampling_enabled_flag);
  if (sps_ref_pic_resampling_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_res_change_in_clvs_allowed_flag: %u",
            sps_res_change_in_clvs_allowed_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_pic_width_max_in_luma_samples: %u",
          sps_pic_width_max_in_luma_samples);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_pic_height_max_in_luma_samples: %u",
          sps_pic_height_max_in_luma_samples);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_conformance_window_flag: %u",
          sps_conformance_window_flag);
  if (sps_conformance_window_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_conf_win_left_offset: %u", sps_conf_win_left_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_conf_win_right_offset: %u", sps_conf_win_right_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_conf_win_top_offset: %u", sps_conf_win_top_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_conf_win_bottom_offset: %u",
            sps_conf_win_bottom_offset);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_subpic_info_present_flag: %u",
          sps_subpic_info_present_flag);
  if (sps_subpic_info_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_num_subpics_minus1: %u", sps_num_subpics_minus1);
    if (sps_num_subpics_minus1 > 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_independent_subpics_flag: %u",
              sps_independent_subpics_flag);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_subpic_same_size_flag: %u",
              sps_subpic_same_size_flag);
    }
  }
  if (sps_subpic_info_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_subpic_ctu_top_left_x {");
    for (const uint32_t& v : sps_subpic_ctu_top_left_x) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_subpic_ctu_top_left_y {");
    for (const uint32_t& v : sps_subpic_ctu_top_left_y) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_subpic_width_minus1 {");
    for (const uint32_t& v : sps_subpic_width_minus1) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_subpic_height_minus1 {");
    for (const uint32_t& v : sps_subpic_height_minus1) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_subpic_treated_as_pic_flag {");
    for (const uint32_t& v : sps_subpic_treated_as_pic_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_loop_filter_across_subpic_enabled_flag {");
    for (const uint32_t& v : sps_loop_filter_across_subpic_enabled_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_subpic_id_len_minus1: %u", sps_subpic_id_len_minus1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_subpic_id_mapping_explicitly_signalled_flag: %u",
            sps_subpic_id_mapping_explicitly_signalled_flag);
    if (sps_subpic_id_mapping_explicitly_signalled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_subpic_id_mapping_present_flag: %u",
              sps_subpic_id_mapping_present_flag);
      if (sps_subpic_id_mapping_present_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sps_subpic_id {");
        for (const uint32_t& v : sps_subpic_id) {
          fprintf(outfp, " %u", v);
        }
        fprintf(outfp, " }");
      }
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_bitdepth_minus8: %u", sps_bitdepth_minus8);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_entropy_coding_sync_enabled_flag: %u",
          sps_entropy_coding_sync_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_entry_point_offsets_present_flag: %u",
          sps_entry_point_offsets_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_log2_max_pic_order_cnt_lsb_minus4: %u",
          sps_log2_max_pic_order_cnt_lsb_minus4);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_poc_msb_cycle_flag: %u", sps_poc_msb_cycle_flag);
  if (sps_poc_msb_cycle_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_poc_msb_cycle_len_minus1: %u",
            sps_poc_msb_cycle_len_minus1);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_num_extra_ph_bytes: %u", sps_num_extra_ph_bytes);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_extra_ph_bit_present_flag {");
  for (const uint32_t& v : sps_extra_ph_bit_present_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_num_extra_sh_bytes: %u", sps_num_extra_sh_bytes);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_extra_sh_bit_present_flag {");
  for (const uint32_t& v : sps_extra_sh_bit_present_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");
  if (sps_ptl_dpb_hrd_params_present_flag) {
    if (sps_max_sublayers_minus1 > 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_sublayer_dpb_params_flag: %u",
              sps_sublayer_dpb_params_flag);
    }

    if (dpb_parameters) {
      fdump_indent_level(outfp, indent_level);
      dpb_parameters->fdump(outfp, indent_level);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_log2_min_luma_coding_block_size_minus2: %u",
          sps_log2_min_luma_coding_block_size_minus2);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_partition_constraints_override_enabled_flag: %u",
          sps_partition_constraints_override_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_log2_diff_min_qt_min_cb_intra_slice_luma: %u",
          sps_log2_diff_min_qt_min_cb_intra_slice_luma);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_max_mtt_hierarchy_depth_intra_slice_luma: %u",
          sps_max_mtt_hierarchy_depth_intra_slice_luma);
  if (sps_max_mtt_hierarchy_depth_intra_slice_luma != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_log2_diff_max_bt_min_qt_intra_slice_luma: %u",
            sps_log2_diff_max_bt_min_qt_intra_slice_luma);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_log2_diff_max_tt_min_qt_intra_slice_luma: %u",
            sps_log2_diff_max_tt_min_qt_intra_slice_luma);
  }
  if (sps_chroma_format_idc != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_qtbtt_dual_tree_intra_flag: %u",
            sps_qtbtt_dual_tree_intra_flag);
  }
  if (sps_qtbtt_dual_tree_intra_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_log2_diff_min_qt_min_cb_intra_slice_chroma: %u",
            sps_log2_diff_min_qt_min_cb_intra_slice_chroma);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_max_mtt_hierarchy_depth_intra_slice_chroma: %u",
            sps_max_mtt_hierarchy_depth_intra_slice_chroma);
    if (sps_max_mtt_hierarchy_depth_intra_slice_chroma != 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_log2_diff_max_bt_min_qt_intra_slice_chroma: %u",
              sps_log2_diff_max_bt_min_qt_intra_slice_chroma);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_log2_diff_max_tt_min_qt_intra_slice_chroma: %u",
              sps_log2_diff_max_tt_min_qt_intra_slice_chroma);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_log2_diff_min_qt_min_cb_inter_slice: %u",
          sps_log2_diff_min_qt_min_cb_inter_slice);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_max_mtt_hierarchy_depth_inter_slice: %u",
          sps_max_mtt_hierarchy_depth_inter_slice);
  if (sps_max_mtt_hierarchy_depth_inter_slice != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_log2_diff_max_bt_min_qt_inter_slice: %u",
            sps_log2_diff_max_bt_min_qt_inter_slice);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_log2_diff_max_tt_min_qt_inter_slice: %u",
            sps_log2_diff_max_tt_min_qt_inter_slice);
  }
  if (CtbSizeY > 32) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_max_luma_transform_size_64_flag: %u",
            sps_max_luma_transform_size_64_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_transform_skip_enabled_flag: %u",
          sps_transform_skip_enabled_flag);
  if (sps_transform_skip_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_log2_transform_skip_max_size_minus2: %u",
            sps_log2_transform_skip_max_size_minus2);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_bdpcm_enabled_flag: %u", sps_bdpcm_enabled_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_mts_enabled_flag: %u", sps_mts_enabled_flag);
  if (sps_mts_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_explicit_mts_intra_enabled_flag: %u",
            sps_explicit_mts_intra_enabled_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_explicit_mts_inter_enabled_flag: %u",
            sps_explicit_mts_inter_enabled_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_lfnst_enabled_flag: %u", sps_lfnst_enabled_flag);
  if (sps_chroma_format_idc != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_joint_cbcr_enabled_flag: %u",
            sps_joint_cbcr_enabled_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_same_qp_table_for_chroma_flag: %u",
            sps_same_qp_table_for_chroma_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_qp_table_start_minus26 {");
    for (const int32_t& v : sps_qp_table_start_minus26) {
      fprintf(outfp, " %i", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_num_points_in_qp_table_minus1 {");
    for (const uint32_t& v : sps_num_points_in_qp_table_minus1) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_delta_qp_in_val_minus1 {");
    for (const std::vector<uint32_t>& vv : sps_delta_qp_in_val_minus1) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_delta_qp_diff_val {");
    for (const std::vector<uint32_t>& vv : sps_delta_qp_diff_val) {
      fprintf(outfp, " {");
      for (const uint32_t& v : vv) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
    fprintf(outfp, " }");
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_sao_enabled_flag: %u", sps_sao_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_alf_enabled_flag: %u", sps_alf_enabled_flag);
  if (sps_alf_enabled_flag && sps_chroma_format_idc != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_ccalf_enabled_flag: %u", sps_ccalf_enabled_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_lmcs_enabled_flag: %u", sps_lmcs_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_weighted_pred_flag: %u", sps_weighted_pred_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_weighted_bipred_flag: %u", sps_weighted_bipred_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_long_term_ref_pics_flag: %u",
          sps_long_term_ref_pics_flag);
  if (sps_video_parameter_set_id > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_inter_layer_prediction_enabled_flag: %u",
            sps_inter_layer_prediction_enabled_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_idr_rpl_present_flag: %u", sps_idr_rpl_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_rpl1_same_as_rpl0_flag: %u", sps_rpl1_same_as_rpl0_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_num_ref_pic_lists {");
  for (const uint32_t& v : sps_num_ref_pic_lists) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  for (const auto& vv : ref_pic_list_struct) {
    for (const auto& v : vv) {
      fdump_indent_level(outfp, indent_level);
      v->fdump(outfp, indent_level);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_ref_wraparound_enabled_flag: %u",
          sps_ref_wraparound_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_temporal_mvp_enabled_flag: %u",
          sps_temporal_mvp_enabled_flag);
  if (sps_temporal_mvp_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_sbtmvp_enabled_flag: %u", sps_sbtmvp_enabled_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_amvr_enabled_flag: %u", sps_amvr_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_bdof_enabled_flag: %u", sps_bdof_enabled_flag);
  if (sps_bdof_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_bdof_control_present_in_ph_flag: %u",
            sps_bdof_control_present_in_ph_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_smvd_enabled_flag: %u", sps_smvd_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_dmvr_enabled_flag: %u", sps_dmvr_enabled_flag);
  if (sps_dmvr_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_dmvr_control_present_in_ph_flag: %u",
            sps_dmvr_control_present_in_ph_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_mmvd_enabled_flag: %u", sps_mmvd_enabled_flag);
  if (sps_mmvd_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_mmvd_fullpel_only_enabled_flag: %u",
            sps_mmvd_fullpel_only_enabled_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_six_minus_max_num_merge_cand: %u",
          sps_six_minus_max_num_merge_cand);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_sbt_enabled_flag: %u", sps_sbt_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_affine_enabled_flag: %u", sps_affine_enabled_flag);
  if (sps_affine_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_five_minus_max_num_subblock_merge_cand: %u",
            sps_five_minus_max_num_subblock_merge_cand);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_6param_affine_enabled_flag: %u",
            sps_6param_affine_enabled_flag);
    if (sps_amvr_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_affine_amvr_enabled_flag: %u",
              sps_affine_amvr_enabled_flag);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_affine_prof_enabled_flag: %u",
            sps_affine_prof_enabled_flag);
    if (sps_affine_prof_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_prof_control_present_in_ph_flag: %u",
              sps_prof_control_present_in_ph_flag);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_bcw_enabled_flag: %u", sps_bcw_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_ciip_enabled_flag: %u", sps_ciip_enabled_flag);
  if (MaxNumMergeCand >= 2) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_gpm_enabled_flag: %u", sps_gpm_enabled_flag);
    if (sps_gpm_enabled_flag && MaxNumMergeCand >= 3) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_max_num_merge_cand_minus_max_num_gpm_cand: %u",
              sps_max_num_merge_cand_minus_max_num_gpm_cand);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_log2_parallel_merge_level_minus2: %u",
          sps_log2_parallel_merge_level_minus2);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_isp_enabled_flag: %u", sps_isp_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_mrl_enabled_flag: %u", sps_mrl_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_mip_enabled_flag: %u", sps_mip_enabled_flag);
  if (sps_chroma_format_idc != 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_cclm_enabled_flag: %u", sps_cclm_enabled_flag);
  }
  if (sps_chroma_format_idc == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_chroma_horizontal_collocated_flag: %u",
            sps_chroma_horizontal_collocated_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_chroma_vertical_collocated_flag: %u",
            sps_chroma_vertical_collocated_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_palette_enabled_flag: %u", sps_palette_enabled_flag);
  if (sps_chroma_format_idc == 3 && !sps_max_luma_transform_size_64_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_act_enabled_flag: %u", sps_act_enabled_flag);
  }
  if (sps_transform_skip_enabled_flag || sps_palette_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_min_qp_prime_ts: %u", sps_min_qp_prime_ts);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_ibc_enabled_flag: %u", sps_ibc_enabled_flag);
  if (sps_ibc_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_six_minus_max_num_ibc_merge_cand: %u",
            sps_six_minus_max_num_ibc_merge_cand);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_ladf_enabled_flag: %u", sps_ladf_enabled_flag);
  if (sps_ladf_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_num_ladf_intervals_minus2: %u",
            sps_num_ladf_intervals_minus2);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_ladf_lowest_interval_qp_offset: %i",
            sps_ladf_lowest_interval_qp_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_ladf_qp_offset {");
    for (const int32_t& v : sps_ladf_qp_offset) {
      fprintf(outfp, " %i", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_ladf_delta_threshold_minus1 {");
    for (const uint32_t& v : sps_ladf_delta_threshold_minus1) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_explicit_scaling_list_enabled_flag: %u",
          sps_explicit_scaling_list_enabled_flag);
  if (sps_lfnst_enabled_flag && sps_explicit_scaling_list_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_scaling_matrix_for_lfnst_disabled_flag: %u",
            sps_scaling_matrix_for_lfnst_disabled_flag);
  }
  if (sps_act_enabled_flag && sps_explicit_scaling_list_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp,
            "sps_scaling_matrix_for_alternative_colour_space_disabled_flag: %u",
            sps_scaling_matrix_for_alternative_colour_space_disabled_flag);
  }
  if (sps_scaling_matrix_for_alternative_colour_space_disabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_scaling_matrix_designated_colour_space_flag: %u",
            sps_scaling_matrix_designated_colour_space_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_dep_quant_enabled_flag: %u", sps_dep_quant_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_sign_data_hiding_enabled_flag: %u",
          sps_sign_data_hiding_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_virtual_boundaries_enabled_flag: %u",
          sps_virtual_boundaries_enabled_flag);
  if (sps_virtual_boundaries_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_virtual_boundaries_present_flag: %u",
            sps_virtual_boundaries_present_flag);
    if (sps_virtual_boundaries_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_num_ver_virtual_boundaries: %u",
              sps_num_ver_virtual_boundaries);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_virtual_boundary_pos_x_minus1 {");
      for (const uint32_t& v : sps_virtual_boundary_pos_x_minus1) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_num_hor_virtual_boundaries: %u",
              sps_num_hor_virtual_boundaries);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sps_virtual_boundary_pos_y_minus1 {");
      for (const uint32_t& v : sps_virtual_boundary_pos_y_minus1) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
  }
  if (sps_ptl_dpb_hrd_params_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_timing_hrd_params_present_flag: %u",
            sps_timing_hrd_params_present_flag);
    if (sps_timing_hrd_params_present_flag) {
      if (general_timing_hrd_parameters) {
        fdump_indent_level(outfp, indent_level);
        general_timing_hrd_parameters->fdump(outfp, indent_level);
      }
      if (sps_max_sublayers_minus1 > 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sps_sublayer_cpb_params_present_flag: %u",
                sps_sublayer_cpb_params_present_flag);
      }

      if (ols_timing_hrd_parameters) {
        fdump_indent_level(outfp, indent_level);
        ols_timing_hrd_parameters->fdump(outfp, indent_level);
      }
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_field_seq_flag: %u", sps_field_seq_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_vui_parameters_present_flag: %u",
          sps_vui_parameters_present_flag);
  if (sps_vui_parameters_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_vui_payload_size_minus1: %u",
            sps_vui_payload_size_minus1);

    if (vui_payload) {
      fdump_indent_level(outfp, indent_level);
      vui_payload->fdump(outfp, indent_level);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sps_extension_flag: %u", sps_extension_flag);
  if (sps_extension_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_range_extension_flag: %u", sps_range_extension_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_extension_7bits: %u", sps_extension_7bits);
    if (sps_range_extension_flag) {
      if (sps_range_extension) {
        fdump_indent_level(outfp, indent_level);
        sps_range_extension->fdump(outfp, indent_level);
      }
    }
  }
  if (sps_extension_7bits) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sps_extension_data_flag {");
    for (const uint32_t& v : sps_extension_data_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }
  if (parsing_options.add_resolution) {
    // add video resolution
    int width = -1;
    int height = -1;
    getResolution(&width, &height);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "width: %i", width);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "height: %i", height);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

const struct H266RefPicListStructParser::RefPicListStructState*
H266SpsParser::SpsState::getRefPicListStruct(uint32_t listIdx,
                                             uint32_t rplsIdx) const noexcept {
  if (listIdx == 1 && sps_rpl1_same_as_rpl0_flag) {
    listIdx = 0;
  }
  if (listIdx >= ref_pic_list_struct.size() ||
      rplsIdx >= ref_pic_list_struct[listIdx].size()) {
    return nullptr;
  }
  return ref_pic_list_struct[listIdx][rplsIdx].get();
}

uint32_t H266SpsParser::SpsState::getNumRefPicLists(
    uint32_t listIdx) const noexcept {
  if (listIdx == 1 && sps_rpl1_same_as_rpl0_flag) {
    listIdx = 0;
  }
  if (listIdx >= sps_num_ref_pic_lists.size()) {
    return 0;
  }
  return sps_num_ref_pic_lists[listIdx];
}

uint32_t H266SpsParser::SpsState::getPicWidthInCtbsY() const noexcept {
  // Equation 39 (with the maximum picture width)
  if (CtbSizeY == 0) {
    return 0;
  }
  return (sps_pic_width_max_in_luma_samples + CtbSizeY - 1) / CtbSizeY;
}

uint32_t H266SpsParser::SpsState::getPicHeightInCtbsY() const noexcept {
  // Equation 40 (with the maximum picture height)
  if (CtbSizeY == 0) {
    return 0;
  }
  return (sps_pic_height_max_in_luma_samples + CtbSizeY - 1) / CtbSizeY;
}

int H266SpsParser::SpsState::getSubWidthC() const noexcept {
  // Table 2
  return (sps_chroma_format_idc == 1 || sps_chroma_format_idc == 2) ? 2 : 1;
}

int H266SpsParser::SpsState::getSubHeightC() const noexcept {
  // Table 2
  return (sps_chroma_format_idc == 1) ? 2 : 1;
}

int H266SpsParser::SpsState::getResolution(int* width,
                                           int* height) const noexcept {
  if (width == nullptr || height == nullptr) {
    return -1;
  }
  // Section 7.4.3.4
  int SubWidthC = getSubWidthC();
  int SubHeightC = getSubHeightC();
  *width = static_cast<int>(sps_pic_width_max_in_luma_samples);
  *height = static_cast<int>(sps_pic_height_max_in_luma_samples);
  *width -= (SubWidthC * static_cast<int>(sps_conf_win_left_offset) +
             SubWidthC * static_cast<int>(sps_conf_win_right_offset));
  *height -= (SubHeightC * static_cast<int>(sps_conf_win_top_offset)) +
             (SubHeightC * static_cast<int>(sps_conf_win_bottom_offset));
  return 0;
}

}  // namespace h266nal
