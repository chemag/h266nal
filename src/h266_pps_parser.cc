/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_pps_parser.h"

#include <stdio.h>

#include <algorithm>
#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse pps state from the supplied buffer.
std::shared_ptr<H266PpsParser::PpsState> H266PpsParser::ParsePps(
    const uint8_t* data, size_t length) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParsePps(&bit_buffer);
}

std::shared_ptr<H266PpsParser::PpsState> H266PpsParser::ParsePps(
    BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;
  int32_t sgolomb_tmp;

  // H266 pic_parameter_set_rbsp() parser.
  // Section 7.3.2.5 ("Picture parameter set RBSP syntax") of the H.266
  // standard for a complete description.
  auto pps = std::make_shared<PpsState>();

  // pps_pic_parameter_set_id  u(6)
  if (!bit_buffer->ReadBits(6, pps->pps_pic_parameter_set_id)) {
    return nullptr;
  }

  // pps_seq_parameter_set_id  u(4)
  if (!bit_buffer->ReadBits(4, pps->pps_seq_parameter_set_id)) {
    return nullptr;
  }

  // pps_mixed_nalu_types_in_pic_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_mixed_nalu_types_in_pic_flag)) {
    return nullptr;
  }

  // pps_pic_width_in_luma_samples  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(pps->pps_pic_width_in_luma_samples)) {
    return nullptr;
  }
  if (pps->pps_pic_width_in_luma_samples < 1 ||
      pps->pps_pic_width_in_luma_samples > kMaxWidth) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid pps_pic_width_in_luma_samples: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            pps->pps_pic_width_in_luma_samples, 1,
            static_cast<uint32_t>(kMaxWidth));
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // pps_pic_height_in_luma_samples  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(pps->pps_pic_height_in_luma_samples)) {
    return nullptr;
  }
  if (pps->pps_pic_height_in_luma_samples < 1 ||
      pps->pps_pic_height_in_luma_samples > kMaxHeight) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid pps_pic_height_in_luma_samples: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            pps->pps_pic_height_in_luma_samples, 1,
            static_cast<uint32_t>(kMaxHeight));
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // pps_conformance_window_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_conformance_window_flag)) {
    return nullptr;
  }
  if (pps->pps_conformance_window_flag) {
    // pps_conf_win_left_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(pps->pps_conf_win_left_offset)) {
      return nullptr;
    }
    if (pps->pps_conf_win_left_offset > pps->pps_pic_width_in_luma_samples) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_conf_win_left_offset: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              pps->pps_conf_win_left_offset, 0,
              static_cast<uint32_t>(pps->pps_pic_width_in_luma_samples));
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // pps_conf_win_right_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(pps->pps_conf_win_right_offset)) {
      return nullptr;
    }
    if (pps->pps_conf_win_right_offset > pps->pps_pic_width_in_luma_samples) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_conf_win_right_offset: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              pps->pps_conf_win_right_offset, 0,
              static_cast<uint32_t>(pps->pps_pic_width_in_luma_samples));
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // pps_conf_win_top_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(pps->pps_conf_win_top_offset)) {
      return nullptr;
    }
    if (pps->pps_conf_win_top_offset > pps->pps_pic_height_in_luma_samples) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_conf_win_top_offset: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              pps->pps_conf_win_top_offset, 0,
              static_cast<uint32_t>(pps->pps_pic_height_in_luma_samples));
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // pps_conf_win_bottom_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(pps->pps_conf_win_bottom_offset)) {
      return nullptr;
    }
    if (pps->pps_conf_win_bottom_offset > pps->pps_pic_height_in_luma_samples) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_conf_win_bottom_offset: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              pps->pps_conf_win_bottom_offset, 0,
              static_cast<uint32_t>(pps->pps_pic_height_in_luma_samples));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // pps_scaling_window_explicit_signalling_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            pps->pps_scaling_window_explicit_signalling_flag)) {
    return nullptr;
  }
  if (pps->pps_scaling_window_explicit_signalling_flag) {
    // pps_scaling_win_left_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(
            pps->pps_scaling_win_left_offset)) {
      return nullptr;
    }

    // pps_scaling_win_right_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(
            pps->pps_scaling_win_right_offset)) {
      return nullptr;
    }

    // pps_scaling_win_top_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(
            pps->pps_scaling_win_top_offset)) {
      return nullptr;
    }

    // pps_scaling_win_bottom_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(
            pps->pps_scaling_win_bottom_offset)) {
      return nullptr;
    }
  }

  // pps_output_flag_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_output_flag_present_flag)) {
    return nullptr;
  }

  // pps_no_pic_partition_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_no_pic_partition_flag)) {
    return nullptr;
  }

  // pps_subpic_id_mapping_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_subpic_id_mapping_present_flag)) {
    return nullptr;
  }
  if (pps->pps_subpic_id_mapping_present_flag) {
    if (!pps->pps_no_pic_partition_flag) {
      // pps_num_subpics_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(pps->pps_num_subpics_minus1)) {
        return nullptr;
      }
      if (pps->pps_num_subpics_minus1 > (h266limits::MAX_SLICES_PER_AU - 1)) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid pps_num_subpics_minus1: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                pps->pps_num_subpics_minus1, 0,
                static_cast<uint32_t>(h266limits::MAX_SLICES_PER_AU - 1));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }

    // pps_subpic_id_len_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(pps->pps_subpic_id_len_minus1)) {
      return nullptr;
    }
    if (pps->pps_subpic_id_len_minus1 > 15) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_subpic_id_len_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              pps->pps_subpic_id_len_minus1, 0, 15);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    for (uint32_t i = 0; i <= pps->pps_num_subpics_minus1; i++) {
      // pps_subpic_id  u($pps_subpic_id_len_minus1 + 1)
      if (!bit_buffer->ReadBits(pps->pps_subpic_id_len_minus1 + 1, bits_tmp)) {
        return nullptr;
      }
      pps->pps_subpic_id.push_back(bits_tmp);
    }
  }
  if (!pps->pps_no_pic_partition_flag) {
    // pps_log2_ctu_size_minus5  u(2)
    if (!bit_buffer->ReadBits(2, pps->pps_log2_ctu_size_minus5)) {
      return nullptr;
    }
    if (pps->pps_log2_ctu_size_minus5 > 2) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_log2_ctu_size_minus5: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              pps->pps_log2_ctu_size_minus5, 0, 2);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // Equations 35, 39, and 40 (with pps_log2_ctu_size_minus5, which is equal
    // to sps_log2_ctu_size_minus5)
    pps->CtbSizeY = 1U << (pps->pps_log2_ctu_size_minus5 + 5);
    pps->PicWidthInCtbsY =
        (pps->pps_pic_width_in_luma_samples + pps->CtbSizeY - 1) /
        pps->CtbSizeY;
    pps->PicHeightInCtbsY =
        (pps->pps_pic_height_in_luma_samples + pps->CtbSizeY - 1) /
        pps->CtbSizeY;

    // pps_num_exp_tile_columns_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            pps->pps_num_exp_tile_columns_minus1)) {
      return nullptr;
    }
    if (pps->pps_num_exp_tile_columns_minus1 > (pps->PicWidthInCtbsY - 1)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_num_exp_tile_columns_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              pps->pps_num_exp_tile_columns_minus1, 0,
              static_cast<uint32_t>(pps->PicWidthInCtbsY - 1));
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // pps_num_exp_tile_rows_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(pps->pps_num_exp_tile_rows_minus1)) {
      return nullptr;
    }
    if (pps->pps_num_exp_tile_rows_minus1 > (pps->PicHeightInCtbsY - 1)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_num_exp_tile_rows_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              pps->pps_num_exp_tile_rows_minus1, 0,
              static_cast<uint32_t>(pps->PicHeightInCtbsY - 1));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    for (uint32_t i = 0; i <= pps->pps_num_exp_tile_columns_minus1; i++) {
      // pps_tile_column_width_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      if (golomb_tmp > (pps->PicWidthInCtbsY - 1)) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid pps_tile_column_width_minus1: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                golomb_tmp, 0, static_cast<uint32_t>(pps->PicWidthInCtbsY - 1));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      pps->pps_tile_column_width_minus1.push_back(golomb_tmp);
    }
    for (uint32_t i = 0; i <= pps->pps_num_exp_tile_rows_minus1; i++) {
      // pps_tile_row_height_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
        return nullptr;
      }
      if (golomb_tmp > (pps->PicHeightInCtbsY - 1)) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid pps_tile_row_height_minus1: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                golomb_tmp, 0,
                static_cast<uint32_t>(pps->PicHeightInCtbsY - 1));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      pps->pps_tile_row_height_minus1.push_back(golomb_tmp);
    }
    if (!pps->deriveTileValues()) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: invalid tile layout in pps\n");
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    if (pps->NumTilesInPic > 1) {
      // pps_loop_filter_across_tiles_enabled_flag  u(1)
      if (!bit_buffer->ReadBits(
              1, pps->pps_loop_filter_across_tiles_enabled_flag)) {
        return nullptr;
      }

      // pps_rect_slice_flag  u(1)
      if (!bit_buffer->ReadBits(1, pps->pps_rect_slice_flag)) {
        return nullptr;
      }
    }
    if (pps->pps_rect_slice_flag) {
      // pps_single_slice_per_subpic_flag  u(1)
      if (!bit_buffer->ReadBits(1, pps->pps_single_slice_per_subpic_flag)) {
        return nullptr;
      }
    }
    if (pps->pps_rect_slice_flag && !pps->pps_single_slice_per_subpic_flag) {
      // pps_num_slices_in_pic_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              pps->pps_num_slices_in_pic_minus1)) {
        return nullptr;
      }
      if (pps->pps_num_slices_in_pic_minus1 >
          (h266limits::MAX_SLICES_PER_AU - 1)) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid pps_num_slices_in_pic_minus1: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                pps->pps_num_slices_in_pic_minus1, 0,
                static_cast<uint32_t>(h266limits::MAX_SLICES_PER_AU - 1));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      if (pps->pps_num_slices_in_pic_minus1 > 1) {
        // pps_tile_idx_delta_present_flag  u(1)
        if (!bit_buffer->ReadBits(1, pps->pps_tile_idx_delta_present_flag)) {
          return nullptr;
        }
      }

      // The pps_slice_width_in_tiles_minus1[],
      // pps_slice_height_in_tiles_minus1[], pps_num_exp_slices_in_tile[],
      // pps_exp_slice_height_in_ctus_minus1[][], and pps_tile_idx_delta_val[]
      // vectors keep the coded order (one row of
      // pps_exp_slice_height_in_ctus_minus1[][] per loop iteration). The
      // SliceTopLeftTileIdx[], SliceWidthInTiles[], SliceHeightInTiles[],
      // NumSlicesInTile[], and SliceHeightInCtus[] derived values have every
      // slice (Equation 21).
      const uint32_t num_slices = pps->pps_num_slices_in_pic_minus1 + 1;
      pps->SliceTopLeftTileIdx.assign(num_slices, 0);
      pps->SliceWidthInTiles.assign(num_slices, 1);
      pps->SliceHeightInTiles.assign(num_slices, 1);
      pps->NumSlicesInTile.assign(num_slices, 1);
      pps->SliceHeightInCtus.assign(num_slices, 0);
      uint32_t tileIdx = 0;
      uint32_t next_slice = 0;
      for (uint32_t i = 0; i < pps->pps_num_slices_in_pic_minus1; i++) {
        pps->pps_exp_slice_height_in_ctus_minus1.emplace_back();
        pps->SliceTopLeftTileIdx[i] = tileIdx;
        const uint32_t tileX = tileIdx % pps->NumTileColumns;
        const uint32_t tileY = tileIdx / pps->NumTileColumns;
        if (tileY >= pps->NumTileRows) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "error: invalid slice tile index in pps: %" PRIu32 "\n",
                  tileIdx);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        uint32_t slice_width_in_tiles_minus1 = 0;
        uint32_t slice_height_in_tiles_minus1 = 0;
        if (tileX != pps->NumTileColumns - 1) {
          // pps_slice_width_in_tiles_minus1  ue(v)
          if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
            return nullptr;
          }
          if (golomb_tmp > (pps->NumTileColumns - 1 - tileX)) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid pps_slice_width_in_tiles_minus1: %" PRIu32
                    " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                    golomb_tmp, 0,
                    static_cast<uint32_t>(pps->NumTileColumns - 1 - tileX));
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          pps->pps_slice_width_in_tiles_minus1.push_back(golomb_tmp);
          slice_width_in_tiles_minus1 =
              pps->pps_slice_width_in_tiles_minus1.back();
        }
        if (tileY != pps->NumTileRows - 1 &&
            (pps->pps_tile_idx_delta_present_flag || tileX == 0)) {
          // pps_slice_height_in_tiles_minus1  ue(v)
          if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
            return nullptr;
          }
          if (golomb_tmp > (pps->NumTileRows - 1 - tileY)) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid pps_slice_height_in_tiles_minus1: %" PRIu32
                    " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                    golomb_tmp, 0,
                    static_cast<uint32_t>(pps->NumTileRows - 1 - tileY));
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          pps->pps_slice_height_in_tiles_minus1.push_back(golomb_tmp);
          slice_height_in_tiles_minus1 =
              pps->pps_slice_height_in_tiles_minus1.back();
        } else if (tileY != pps->NumTileRows - 1 && i > 0) {
          // inferred to be pps_slice_height_in_tiles_minus1[ i - 1 ]
          slice_height_in_tiles_minus1 = pps->SliceHeightInTiles[i - 1] - 1;
        }
        pps->SliceWidthInTiles[i] = slice_width_in_tiles_minus1 + 1;
        pps->SliceHeightInTiles[i] = slice_height_in_tiles_minus1 + 1;
        if (slice_width_in_tiles_minus1 == 0 &&
            slice_height_in_tiles_minus1 == 0 && pps->RowHeightVal[tileY] > 1) {
          // pps_num_exp_slices_in_tile  ue(v)
          if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
            return nullptr;
          }
          if (golomb_tmp > (pps->RowHeightVal[tileY] - 1)) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid pps_num_exp_slices_in_tile: %" PRIu32
                    " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                    golomb_tmp, 0,
                    static_cast<uint32_t>(pps->RowHeightVal[tileY] - 1));
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          pps->pps_num_exp_slices_in_tile.push_back(golomb_tmp);
          for (uint32_t j = 0; j < pps->pps_num_exp_slices_in_tile.back();
               j++) {
            // pps_exp_slice_height_in_ctus_minus1  ue(v)
            if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
              return nullptr;
            }
            if (golomb_tmp > (pps->RowHeightVal[tileY] - 1)) {
#ifdef FPRINT_ERRORS
              fprintf(stderr,
                      "invalid pps_exp_slice_height_in_ctus_minus1: %" PRIu32
                      " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                      golomb_tmp, 0,
                      static_cast<uint32_t>(pps->RowHeightVal[tileY] - 1));
#endif  // FPRINT_ERRORS
              return nullptr;
            }
            pps->pps_exp_slice_height_in_ctus_minus1.back().push_back(
                golomb_tmp);
          }

          // Equation 21: the slices in the tile
          uint32_t remainingHeightInCtbsY = pps->RowHeightVal[tileY];
          uint32_t j = 0;
          if (pps->pps_num_exp_slices_in_tile.back() == 0) {
            pps->SliceHeightInCtus[i] = remainingHeightInCtbsY;
            j = 1;
          } else {
            for (j = 0; j < pps->pps_num_exp_slices_in_tile.back(); j++) {
              const uint32_t height =
                  pps->pps_exp_slice_height_in_ctus_minus1.back()[j] + 1;
              if (i + j >= num_slices || height > remainingHeightInCtbsY) {
                return nullptr;
              }
              pps->SliceHeightInCtus[i + j] = height;
              remainingHeightInCtbsY -= height;
            }
            const uint32_t uniformSliceHeight =
                pps->SliceHeightInCtus[i + j - 1];
            while (remainingHeightInCtbsY >= uniformSliceHeight) {
              if (i + j >= num_slices) {
                return nullptr;
              }
              pps->SliceHeightInCtus[i + j] = uniformSliceHeight;
              remainingHeightInCtbsY -= uniformSliceHeight;
              j++;
            }
            if (remainingHeightInCtbsY > 0) {
              if (i + j >= num_slices) {
                return nullptr;
              }
              pps->SliceHeightInCtus[i + j] = remainingHeightInCtbsY;
              j++;
            }
          }
          pps->NumSlicesInTile[i] = j;
          for (uint32_t k = 0; k < j; k++) {
            pps->SliceTopLeftTileIdx[i + k] = tileIdx;
            pps->SliceWidthInTiles[i + k] = 1;
            pps->SliceHeightInTiles[i + k] = 1;
          }
          i += pps->NumSlicesInTile[i] - 1;
        } else if (slice_width_in_tiles_minus1 == 0 &&
                   slice_height_in_tiles_minus1 == 0) {
          pps->SliceHeightInCtus[i] = pps->RowHeightVal[tileY];
        }
        if (pps->pps_tile_idx_delta_present_flag &&
            i < pps->pps_num_slices_in_pic_minus1) {
          // pps_tile_idx_delta_val  se(v)
          if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
            return nullptr;
          }
          if (sgolomb_tmp < (1 - static_cast<int32_t>(pps->NumTilesInPic)) ||
              sgolomb_tmp > (static_cast<int32_t>(pps->NumTilesInPic) - 1)) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid pps_tile_idx_delta_val: %" PRId32
                    " not in range [%" PRId32 ", %" PRId32 "]\n",
                    sgolomb_tmp,
                    static_cast<int32_t>(
                        1 - static_cast<int32_t>(pps->NumTilesInPic)),
                    static_cast<int32_t>(
                        static_cast<int32_t>(pps->NumTilesInPic) - 1));
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          pps->pps_tile_idx_delta_val.push_back(sgolomb_tmp);
        }

        // Equation 21: the first tile of the next slice
        if (i < pps->pps_num_slices_in_pic_minus1) {
          int64_t next_tile_idx = tileIdx;
          if (pps->pps_tile_idx_delta_present_flag) {
            next_tile_idx += pps->pps_tile_idx_delta_val.back();
          } else {
            next_tile_idx += pps->SliceWidthInTiles[i];
            if (next_tile_idx % pps->NumTileColumns == 0) {
              // in int64_t: a 0 slice height must not wrap in uint32_t
              next_tile_idx +=
                  (static_cast<int64_t>(pps->SliceHeightInTiles[i]) - 1) *
                  static_cast<int64_t>(pps->NumTileColumns);
            }
          }
          if (next_tile_idx < 0 || next_tile_idx >= pps->NumTilesInPic) {
#ifdef FPRINT_ERRORS
            fprintf(stderr, "error: invalid slice tile index in pps\n");
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          tileIdx = static_cast<uint32_t>(next_tile_idx);
        }
        next_slice = i + 1;
      }

      // Equation 21: the last slice takes the rest of the picture
      if (next_slice == pps->pps_num_slices_in_pic_minus1) {
        const uint32_t i = next_slice;
        pps->SliceTopLeftTileIdx[i] = tileIdx;
        pps->SliceWidthInTiles[i] =
            pps->NumTileColumns - tileIdx % pps->NumTileColumns;
        pps->SliceHeightInTiles[i] =
            pps->NumTileRows - tileIdx / pps->NumTileColumns;
        pps->NumSlicesInTile[i] = 1;
        if (pps->SliceWidthInTiles[i] == 1 && pps->SliceHeightInTiles[i] == 1) {
          pps->SliceHeightInCtus[i] =
              pps->RowHeightVal[tileIdx / pps->NumTileColumns];
        }
      }
    }
    if (!pps->pps_rect_slice_flag || pps->pps_single_slice_per_subpic_flag ||
        pps->pps_num_slices_in_pic_minus1 > 0) {
      // pps_loop_filter_across_slices_enabled_flag  u(1)
      if (!bit_buffer->ReadBits(
              1, pps->pps_loop_filter_across_slices_enabled_flag)) {
        return nullptr;
      }
    }
  }

  // pps_cabac_init_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_cabac_init_present_flag)) {
    return nullptr;
  }
  for (uint32_t i = 0; i < 2; i++) {
    // pps_num_ref_idx_default_active_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
      return nullptr;
    }
    if (golomb_tmp > 14) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_num_ref_idx_default_active_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              golomb_tmp, 0, 14);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    pps->pps_num_ref_idx_default_active_minus1.push_back(golomb_tmp);
  }

  // pps_rpl1_idx_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_rpl1_idx_present_flag)) {
    return nullptr;
  }

  // pps_weighted_pred_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_weighted_pred_flag)) {
    return nullptr;
  }

  // pps_weighted_bipred_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_weighted_bipred_flag)) {
    return nullptr;
  }

  // pps_ref_wraparound_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_ref_wraparound_enabled_flag)) {
    return nullptr;
  }
  if (pps->pps_ref_wraparound_enabled_flag) {
    // pps_pic_width_minus_wraparound_offset  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            pps->pps_pic_width_minus_wraparound_offset)) {
      return nullptr;
    }
  }

  // pps_init_qp_minus26  se(v)
  if (!bit_buffer->ReadSignedExponentialGolomb(pps->pps_init_qp_minus26)) {
    return nullptr;
  }
  if (pps->pps_init_qp_minus26 < (-26 - 63) || pps->pps_init_qp_minus26 > 37) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid pps_init_qp_minus26: %" PRId32 " not in range [%" PRId32
            ", %" PRId32 "]\n",
            pps->pps_init_qp_minus26, static_cast<int32_t>(-26 - 63), 37);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // pps_cu_qp_delta_enabled_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_cu_qp_delta_enabled_flag)) {
    return nullptr;
  }

  // pps_chroma_tool_offsets_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_chroma_tool_offsets_present_flag)) {
    return nullptr;
  }
  if (pps->pps_chroma_tool_offsets_present_flag) {
    // pps_cb_qp_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(pps->pps_cb_qp_offset)) {
      return nullptr;
    }
    if (pps->pps_cb_qp_offset < -12 || pps->pps_cb_qp_offset > 12) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_cb_qp_offset: %" PRId32 " not in range [%" PRId32
              ", %" PRId32 "]\n",
              pps->pps_cb_qp_offset, -12, 12);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // pps_cr_qp_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(pps->pps_cr_qp_offset)) {
      return nullptr;
    }
    if (pps->pps_cr_qp_offset < -12 || pps->pps_cr_qp_offset > 12) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid pps_cr_qp_offset: %" PRId32 " not in range [%" PRId32
              ", %" PRId32 "]\n",
              pps->pps_cr_qp_offset, -12, 12);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // pps_joint_cbcr_qp_offset_present_flag  u(1)
    if (!bit_buffer->ReadBits(1, pps->pps_joint_cbcr_qp_offset_present_flag)) {
      return nullptr;
    }
    if (pps->pps_joint_cbcr_qp_offset_present_flag) {
      // pps_joint_cbcr_qp_offset_value  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(
              pps->pps_joint_cbcr_qp_offset_value)) {
        return nullptr;
      }
      if (pps->pps_joint_cbcr_qp_offset_value < -12 ||
          pps->pps_joint_cbcr_qp_offset_value > 12) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid pps_joint_cbcr_qp_offset_value: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                pps->pps_joint_cbcr_qp_offset_value, -12, 12);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }

    // pps_slice_chroma_qp_offsets_present_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              pps->pps_slice_chroma_qp_offsets_present_flag)) {
      return nullptr;
    }

    // pps_cu_chroma_qp_offset_list_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              pps->pps_cu_chroma_qp_offset_list_enabled_flag)) {
      return nullptr;
    }
    if (pps->pps_cu_chroma_qp_offset_list_enabled_flag) {
      // pps_chroma_qp_offset_list_len_minus1  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              pps->pps_chroma_qp_offset_list_len_minus1)) {
        return nullptr;
      }
      if (pps->pps_chroma_qp_offset_list_len_minus1 > 5) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid pps_chroma_qp_offset_list_len_minus1: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                pps->pps_chroma_qp_offset_list_len_minus1, 0, 5);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      for (uint32_t i = 0; i <= pps->pps_chroma_qp_offset_list_len_minus1;
           i++) {
        // pps_cb_qp_offset_list  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
          return nullptr;
        }
        if (sgolomb_tmp < -12 || sgolomb_tmp > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid pps_cb_qp_offset_list: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  sgolomb_tmp, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        pps->pps_cb_qp_offset_list.push_back(sgolomb_tmp);

        // pps_cr_qp_offset_list  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
          return nullptr;
        }
        if (sgolomb_tmp < -12 || sgolomb_tmp > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid pps_cr_qp_offset_list: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  sgolomb_tmp, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        pps->pps_cr_qp_offset_list.push_back(sgolomb_tmp);
        if (pps->pps_joint_cbcr_qp_offset_present_flag) {
          // pps_joint_cbcr_qp_offset_list  se(v)
          if (!bit_buffer->ReadSignedExponentialGolomb(sgolomb_tmp)) {
            return nullptr;
          }
          if (sgolomb_tmp < -12 || sgolomb_tmp > 12) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid pps_joint_cbcr_qp_offset_list: %" PRId32
                    " not in range [%" PRId32 ", %" PRId32 "]\n",
                    sgolomb_tmp, -12, 12);
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          pps->pps_joint_cbcr_qp_offset_list.push_back(sgolomb_tmp);
        }
      }
    }
  }

  // pps_deblocking_filter_control_present_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            pps->pps_deblocking_filter_control_present_flag)) {
    return nullptr;
  }
  if (pps->pps_deblocking_filter_control_present_flag) {
    // pps_deblocking_filter_override_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, pps->pps_deblocking_filter_override_enabled_flag)) {
      return nullptr;
    }

    // pps_deblocking_filter_disabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, pps->pps_deblocking_filter_disabled_flag)) {
      return nullptr;
    }
    if (!pps->pps_no_pic_partition_flag &&
        pps->pps_deblocking_filter_override_enabled_flag) {
      // pps_dbf_info_in_ph_flag  u(1)
      if (!bit_buffer->ReadBits(1, pps->pps_dbf_info_in_ph_flag)) {
        return nullptr;
      }
    }
    if (!pps->pps_deblocking_filter_disabled_flag) {
      // pps_luma_beta_offset_div2  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(
              pps->pps_luma_beta_offset_div2)) {
        return nullptr;
      }
      if (pps->pps_luma_beta_offset_div2 < -12 ||
          pps->pps_luma_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid pps_luma_beta_offset_div2: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                pps->pps_luma_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
        return nullptr;
      }

      // pps_luma_tc_offset_div2  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(
              pps->pps_luma_tc_offset_div2)) {
        return nullptr;
      }
      if (pps->pps_luma_tc_offset_div2 < -12 ||
          pps->pps_luma_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid pps_luma_tc_offset_div2: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                pps->pps_luma_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      if (pps->pps_chroma_tool_offsets_present_flag) {
        // pps_cb_beta_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                pps->pps_cb_beta_offset_div2)) {
          return nullptr;
        }
        if (pps->pps_cb_beta_offset_div2 < -12 ||
            pps->pps_cb_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid pps_cb_beta_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  pps->pps_cb_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // pps_cb_tc_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                pps->pps_cb_tc_offset_div2)) {
          return nullptr;
        }
        if (pps->pps_cb_tc_offset_div2 < -12 ||
            pps->pps_cb_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid pps_cb_tc_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  pps->pps_cb_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // pps_cr_beta_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                pps->pps_cr_beta_offset_div2)) {
          return nullptr;
        }
        if (pps->pps_cr_beta_offset_div2 < -12 ||
            pps->pps_cr_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid pps_cr_beta_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  pps->pps_cr_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // pps_cr_tc_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                pps->pps_cr_tc_offset_div2)) {
          return nullptr;
        }
        if (pps->pps_cr_tc_offset_div2 < -12 ||
            pps->pps_cr_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid pps_cr_tc_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  pps->pps_cr_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
      }
    }
  }
  if (!pps->pps_no_pic_partition_flag) {
    // pps_rpl_info_in_ph_flag  u(1)
    if (!bit_buffer->ReadBits(1, pps->pps_rpl_info_in_ph_flag)) {
      return nullptr;
    }

    // pps_sao_info_in_ph_flag  u(1)
    if (!bit_buffer->ReadBits(1, pps->pps_sao_info_in_ph_flag)) {
      return nullptr;
    }

    // pps_alf_info_in_ph_flag  u(1)
    if (!bit_buffer->ReadBits(1, pps->pps_alf_info_in_ph_flag)) {
      return nullptr;
    }
    if ((pps->pps_weighted_pred_flag || pps->pps_weighted_bipred_flag) &&
        pps->pps_rpl_info_in_ph_flag) {
      // pps_wp_info_in_ph_flag  u(1)
      if (!bit_buffer->ReadBits(1, pps->pps_wp_info_in_ph_flag)) {
        return nullptr;
      }
    }

    // pps_qp_delta_info_in_ph_flag  u(1)
    if (!bit_buffer->ReadBits(1, pps->pps_qp_delta_info_in_ph_flag)) {
      return nullptr;
    }
  }

  // pps_picture_header_extension_present_flag  u(1)
  if (!bit_buffer->ReadBits(1,
                            pps->pps_picture_header_extension_present_flag)) {
    return nullptr;
  }

  // pps_slice_header_extension_present_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_slice_header_extension_present_flag)) {
    return nullptr;
  }

  // pps_extension_flag  u(1)
  if (!bit_buffer->ReadBits(1, pps->pps_extension_flag)) {
    return nullptr;
  }
  if (pps->pps_extension_flag) {
    while (more_rbsp_data(bit_buffer)) {
      // pps_extension_data_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      pps->pps_extension_data_flag.push_back(bits_tmp);
    }
  }
  rbsp_trailing_bits(bit_buffer);

  return pps;
}

#ifdef FDUMP_DEFINE
void H266PpsParser::PpsState::fdump(FILE* outfp, int indent_level) const {
  fprintf(outfp, "pps {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_pic_parameter_set_id: %u", pps_pic_parameter_set_id);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_seq_parameter_set_id: %u", pps_seq_parameter_set_id);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_mixed_nalu_types_in_pic_flag: %u",
          pps_mixed_nalu_types_in_pic_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_pic_width_in_luma_samples: %u",
          pps_pic_width_in_luma_samples);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_pic_height_in_luma_samples: %u",
          pps_pic_height_in_luma_samples);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_conformance_window_flag: %u",
          pps_conformance_window_flag);
  if (pps_conformance_window_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_conf_win_left_offset: %u", pps_conf_win_left_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_conf_win_right_offset: %u", pps_conf_win_right_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_conf_win_top_offset: %u", pps_conf_win_top_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_conf_win_bottom_offset: %u",
            pps_conf_win_bottom_offset);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_scaling_window_explicit_signalling_flag: %u",
          pps_scaling_window_explicit_signalling_flag);
  if (pps_scaling_window_explicit_signalling_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_scaling_win_left_offset: %i",
            pps_scaling_win_left_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_scaling_win_right_offset: %i",
            pps_scaling_win_right_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_scaling_win_top_offset: %i",
            pps_scaling_win_top_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_scaling_win_bottom_offset: %i",
            pps_scaling_win_bottom_offset);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_output_flag_present_flag: %u",
          pps_output_flag_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_no_pic_partition_flag: %u", pps_no_pic_partition_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_subpic_id_mapping_present_flag: %u",
          pps_subpic_id_mapping_present_flag);
  if (pps_subpic_id_mapping_present_flag) {
    if (!pps_no_pic_partition_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_num_subpics_minus1: %u", pps_num_subpics_minus1);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_subpic_id_len_minus1: %u", pps_subpic_id_len_minus1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_subpic_id {");
    for (const uint32_t& v : pps_subpic_id) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }
  if (!pps_no_pic_partition_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_log2_ctu_size_minus5: %u", pps_log2_ctu_size_minus5);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_num_exp_tile_columns_minus1: %u",
            pps_num_exp_tile_columns_minus1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_num_exp_tile_rows_minus1: %u",
            pps_num_exp_tile_rows_minus1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_tile_column_width_minus1 {");
    for (const uint32_t& v : pps_tile_column_width_minus1) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_tile_row_height_minus1 {");
    for (const uint32_t& v : pps_tile_row_height_minus1) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
    if (NumTilesInPic > 1) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_loop_filter_across_tiles_enabled_flag: %u",
              pps_loop_filter_across_tiles_enabled_flag);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_rect_slice_flag: %u", pps_rect_slice_flag);
    }
    if (pps_rect_slice_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_single_slice_per_subpic_flag: %u",
              pps_single_slice_per_subpic_flag);
    }
    if (pps_rect_slice_flag && !pps_single_slice_per_subpic_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_num_slices_in_pic_minus1: %u",
              pps_num_slices_in_pic_minus1);
      if (pps_num_slices_in_pic_minus1 > 1) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "pps_tile_idx_delta_present_flag: %u",
                pps_tile_idx_delta_present_flag);
      }

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_slice_width_in_tiles_minus1 {");
      for (const uint32_t& v : pps_slice_width_in_tiles_minus1) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_slice_height_in_tiles_minus1 {");
      for (const uint32_t& v : pps_slice_height_in_tiles_minus1) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_num_exp_slices_in_tile {");
      for (const uint32_t& v : pps_num_exp_slices_in_tile) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_exp_slice_height_in_ctus_minus1 {");
      for (const std::vector<uint32_t>& vv :
           pps_exp_slice_height_in_ctus_minus1) {
        fprintf(outfp, " {");
        for (const uint32_t& v : vv) {
          fprintf(outfp, " %u", v);
        }
        fprintf(outfp, " }");
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_tile_idx_delta_val {");
      for (const int32_t& v : pps_tile_idx_delta_val) {
        fprintf(outfp, " %i", v);
      }
      fprintf(outfp, " }");
    }
    if (!pps_rect_slice_flag || pps_single_slice_per_subpic_flag ||
        pps_num_slices_in_pic_minus1 > 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_loop_filter_across_slices_enabled_flag: %u",
              pps_loop_filter_across_slices_enabled_flag);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_cabac_init_present_flag: %u",
          pps_cabac_init_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_num_ref_idx_default_active_minus1 {");
  for (const uint32_t& v : pps_num_ref_idx_default_active_minus1) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_rpl1_idx_present_flag: %u", pps_rpl1_idx_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_weighted_pred_flag: %u", pps_weighted_pred_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_weighted_bipred_flag: %u", pps_weighted_bipred_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_ref_wraparound_enabled_flag: %u",
          pps_ref_wraparound_enabled_flag);
  if (pps_ref_wraparound_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_pic_width_minus_wraparound_offset: %u",
            pps_pic_width_minus_wraparound_offset);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_init_qp_minus26: %i", pps_init_qp_minus26);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_cu_qp_delta_enabled_flag: %u",
          pps_cu_qp_delta_enabled_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_chroma_tool_offsets_present_flag: %u",
          pps_chroma_tool_offsets_present_flag);
  if (pps_chroma_tool_offsets_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_cb_qp_offset: %i", pps_cb_qp_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_cr_qp_offset: %i", pps_cr_qp_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_joint_cbcr_qp_offset_present_flag: %u",
            pps_joint_cbcr_qp_offset_present_flag);
    if (pps_joint_cbcr_qp_offset_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_joint_cbcr_qp_offset_value: %i",
              pps_joint_cbcr_qp_offset_value);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_slice_chroma_qp_offsets_present_flag: %u",
            pps_slice_chroma_qp_offsets_present_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_cu_chroma_qp_offset_list_enabled_flag: %u",
            pps_cu_chroma_qp_offset_list_enabled_flag);
    if (pps_cu_chroma_qp_offset_list_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_chroma_qp_offset_list_len_minus1: %u",
              pps_chroma_qp_offset_list_len_minus1);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_cb_qp_offset_list {");
      for (const int32_t& v : pps_cb_qp_offset_list) {
        fprintf(outfp, " %i", v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_cr_qp_offset_list {");
      for (const int32_t& v : pps_cr_qp_offset_list) {
        fprintf(outfp, " %i", v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_joint_cbcr_qp_offset_list {");
      for (const int32_t& v : pps_joint_cbcr_qp_offset_list) {
        fprintf(outfp, " %i", v);
      }
      fprintf(outfp, " }");
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_deblocking_filter_control_present_flag: %u",
          pps_deblocking_filter_control_present_flag);
  if (pps_deblocking_filter_control_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_deblocking_filter_override_enabled_flag: %u",
            pps_deblocking_filter_override_enabled_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_deblocking_filter_disabled_flag: %u",
            pps_deblocking_filter_disabled_flag);
    if (!pps_no_pic_partition_flag &&
        pps_deblocking_filter_override_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_dbf_info_in_ph_flag: %u", pps_dbf_info_in_ph_flag);
    }
    if (!pps_deblocking_filter_disabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_luma_beta_offset_div2: %i",
              pps_luma_beta_offset_div2);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_luma_tc_offset_div2: %i", pps_luma_tc_offset_div2);
      if (pps_chroma_tool_offsets_present_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "pps_cb_beta_offset_div2: %i", pps_cb_beta_offset_div2);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "pps_cb_tc_offset_div2: %i", pps_cb_tc_offset_div2);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "pps_cr_beta_offset_div2: %i", pps_cr_beta_offset_div2);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "pps_cr_tc_offset_div2: %i", pps_cr_tc_offset_div2);
      }
    }
  }
  if (!pps_no_pic_partition_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_rpl_info_in_ph_flag: %u", pps_rpl_info_in_ph_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_sao_info_in_ph_flag: %u", pps_sao_info_in_ph_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_alf_info_in_ph_flag: %u", pps_alf_info_in_ph_flag);
    if ((pps_weighted_pred_flag || pps_weighted_bipred_flag) &&
        pps_rpl_info_in_ph_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "pps_wp_info_in_ph_flag: %u", pps_wp_info_in_ph_flag);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_qp_delta_info_in_ph_flag: %u",
            pps_qp_delta_info_in_ph_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_picture_header_extension_present_flag: %u",
          pps_picture_header_extension_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_slice_header_extension_present_flag: %u",
          pps_slice_header_extension_present_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "pps_extension_flag: %u", pps_extension_flag);
  if (pps_extension_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "pps_extension_data_flag {");
    for (const uint32_t& v : pps_extension_data_flag) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

bool H266PpsParser::PpsState::deriveTileValues() noexcept {
  // Equation 14
  ColWidthVal.clear();
  uint32_t remainingWidthInCtbsY = PicWidthInCtbsY;
  for (uint32_t i = 0; i <= pps_num_exp_tile_columns_minus1; i++) {
    uint32_t width = pps_tile_column_width_minus1[i] + 1;
    if (width > remainingWidthInCtbsY) {
      return false;
    }
    ColWidthVal.push_back(width);
    remainingWidthInCtbsY -= width;
  }
  uint32_t uniformTileColWidth =
      pps_tile_column_width_minus1[pps_num_exp_tile_columns_minus1] + 1;
  while (remainingWidthInCtbsY >= uniformTileColWidth) {
    ColWidthVal.push_back(uniformTileColWidth);
    remainingWidthInCtbsY -= uniformTileColWidth;
  }
  if (remainingWidthInCtbsY > 0) {
    ColWidthVal.push_back(remainingWidthInCtbsY);
  }
  NumTileColumns = static_cast<uint32_t>(ColWidthVal.size());

  // Equation 15
  RowHeightVal.clear();
  uint32_t remainingHeightInCtbsY = PicHeightInCtbsY;
  for (uint32_t j = 0; j <= pps_num_exp_tile_rows_minus1; j++) {
    uint32_t height = pps_tile_row_height_minus1[j] + 1;
    if (height > remainingHeightInCtbsY) {
      return false;
    }
    RowHeightVal.push_back(height);
    remainingHeightInCtbsY -= height;
  }
  uint32_t uniformTileRowHeight =
      pps_tile_row_height_minus1[pps_num_exp_tile_rows_minus1] + 1;
  while (remainingHeightInCtbsY >= uniformTileRowHeight) {
    RowHeightVal.push_back(uniformTileRowHeight);
    remainingHeightInCtbsY -= uniformTileRowHeight;
  }
  if (remainingHeightInCtbsY > 0) {
    RowHeightVal.push_back(remainingHeightInCtbsY);
  }
  NumTileRows = static_cast<uint32_t>(RowHeightVal.size());

  NumTilesInPic = NumTileColumns * NumTileRows;

  // Equations 16 and 17
  TileColBdVal.assign(NumTileColumns + 1, 0);
  for (uint32_t i = 0; i < NumTileColumns; i++) {
    TileColBdVal[i + 1] = TileColBdVal[i] + ColWidthVal[i];
  }
  TileRowBdVal.assign(NumTileRows + 1, 0);
  for (uint32_t j = 0; j < NumTileRows; j++) {
    TileRowBdVal[j + 1] = TileRowBdVal[j] + RowHeightVal[j];
  }
  return true;
}

bool H266PpsParser::PpsState::getSliceLayout(
    const struct H266SpsParser::SpsState* sps,
    struct SliceLayout* layout) const noexcept {
  if (sps == nullptr || layout == nullptr || sps->CtbSizeY == 0) {
    return false;
  }
  const uint32_t ctb_size = sps->CtbSizeY;
  layout->PicWidthInCtbsY =
      (pps_pic_width_in_luma_samples + ctb_size - 1) / ctb_size;
  layout->PicHeightInCtbsY =
      (pps_pic_height_in_luma_samples + ctb_size - 1) / ctb_size;
  // tiles (a single tile when pps_no_pic_partition_flag is 1)
  std::vector<uint32_t> col_width;
  std::vector<uint32_t> row_height;
  if (pps_no_pic_partition_flag) {
    col_width.push_back(layout->PicWidthInCtbsY);
    row_height.push_back(layout->PicHeightInCtbsY);
  } else {
    if (PicWidthInCtbsY != layout->PicWidthInCtbsY ||
        PicHeightInCtbsY != layout->PicHeightInCtbsY) {
      // pps_log2_ctu_size_minus5 is not sps_log2_ctu_size_minus5
      return false;
    }
    col_width = ColWidthVal;
    row_height = RowHeightVal;
  }
  layout->NumTileColumns = static_cast<uint32_t>(col_width.size());
  layout->NumTileRows = static_cast<uint32_t>(row_height.size());
  layout->NumTilesInPic = layout->NumTileColumns * layout->NumTileRows;
  layout->TileColBdVal.assign(layout->NumTileColumns + 1, 0);
  for (uint32_t i = 0; i < layout->NumTileColumns; i++) {
    layout->TileColBdVal[i + 1] = layout->TileColBdVal[i] + col_width[i];
  }
  layout->TileRowBdVal.assign(layout->NumTileRows + 1, 0);
  for (uint32_t j = 0; j < layout->NumTileRows; j++) {
    layout->TileRowBdVal[j + 1] = layout->TileRowBdVal[j] + row_height[j];
  }

  // Equations 18 and 19
  std::vector<uint32_t> ctbToTileColIdx(layout->PicWidthInCtbsY + 1, 0);
  std::vector<uint32_t> ctbToTileRowIdx(layout->PicHeightInCtbsY + 1, 0);
  layout->CtbToTileColBd.assign(layout->PicWidthInCtbsY + 1, 0);
  layout->CtbToTileRowBd.assign(layout->PicHeightInCtbsY + 1, 0);
  uint32_t tileX = 0;
  for (uint32_t ctbAddrX = 0; ctbAddrX <= layout->PicWidthInCtbsY; ctbAddrX++) {
    if (tileX < layout->NumTileColumns &&
        ctbAddrX == layout->TileColBdVal[tileX + 1]) {
      tileX++;
    }
    layout->CtbToTileColBd[ctbAddrX] =
        layout->TileColBdVal[std::min(tileX, layout->NumTileColumns)];
    ctbToTileColIdx[ctbAddrX] = tileX;
  }
  uint32_t tileY = 0;
  for (uint32_t ctbAddrY = 0; ctbAddrY <= layout->PicHeightInCtbsY;
       ctbAddrY++) {
    if (tileY < layout->NumTileRows &&
        ctbAddrY == layout->TileRowBdVal[tileY + 1]) {
      tileY++;
    }
    layout->CtbToTileRowBd[ctbAddrY] =
        layout->TileRowBdVal[std::min(tileY, layout->NumTileRows)];
    ctbToTileRowIdx[ctbAddrY] = tileY;
  }

  layout->CtbAddrInSlice.clear();
  layout->NumSlicesInSubpic.clear();
  if (!pps_rect_slice_flag) {
    // raster-scan slices: the slice header has the tile range
    return true;
  }

  // Equation 22 (AddCtbsToSlice())
  auto add_ctbs_to_slice = [layout](std::vector<uint32_t>* slice,
                                    uint32_t startX, uint32_t stopX,
                                    uint32_t startY, uint32_t stopY) {
    for (uint32_t ctbY = startY; ctbY < stopY; ctbY++) {
      for (uint32_t ctbX = startX; ctbX < stopX; ctbX++) {
        slice->push_back(ctbY * layout->PicWidthInCtbsY + ctbX);
      }
    }
  };

  const uint32_t num_subpics = sps->sps_num_subpics_minus1 + 1;
  if (pps_single_slice_per_subpic_flag) {
    if (!sps->sps_subpic_info_present_flag) {
      // there is only one slice in a picture
      layout->CtbAddrInSlice.emplace_back();
      for (uint32_t j = 0; j < layout->NumTileRows; j++) {
        for (uint32_t i = 0; i < layout->NumTileColumns; i++) {
          add_ctbs_to_slice(
              &layout->CtbAddrInSlice.back(), layout->TileColBdVal[i],
              layout->TileColBdVal[i + 1], layout->TileRowBdVal[j],
              layout->TileRowBdVal[j + 1]);
        }
      }
    } else {
      for (uint32_t i = 0; i < num_subpics; i++) {
        const uint32_t leftX = sps->SubpicCtuTopLeftX[i];
        const uint32_t rightX = leftX + sps->SubpicWidthMinus1[i];
        const uint32_t topY = sps->SubpicCtuTopLeftY[i];
        const uint32_t bottomY = topY + sps->SubpicHeightMinus1[i];
        if (rightX >= layout->PicWidthInCtbsY ||
            bottomY >= layout->PicHeightInCtbsY) {
          return false;
        }
        // Equation 20
        const uint32_t SubpicWidthInTiles =
            ctbToTileColIdx[rightX] + 1 - ctbToTileColIdx[leftX];
        const uint32_t SubpicHeightInTiles =
            ctbToTileRowIdx[bottomY] + 1 - ctbToTileRowIdx[topY];
        const bool subpicHeightLessThanOneTileFlag =
            SubpicHeightInTiles == 1 &&
            sps->SubpicHeightMinus1[i] + 1 < row_height[ctbToTileRowIdx[topY]];
        layout->CtbAddrInSlice.emplace_back();
        if (subpicHeightLessThanOneTileFlag) {
          // the slice is a set of CTU rows in a tile
          add_ctbs_to_slice(&layout->CtbAddrInSlice.back(), leftX, rightX + 1,
                            topY, bottomY + 1);
        } else {
          // the slice is a set of complete tiles
          const uint32_t tile_x = ctbToTileColIdx[leftX];
          const uint32_t tile_y = ctbToTileRowIdx[topY];
          for (uint32_t j = 0; j < SubpicHeightInTiles; j++) {
            for (uint32_t k = 0; k < SubpicWidthInTiles; k++) {
              add_ctbs_to_slice(&layout->CtbAddrInSlice.back(),
                                layout->TileColBdVal[tile_x + k],
                                layout->TileColBdVal[tile_x + k + 1],
                                layout->TileRowBdVal[tile_y + j],
                                layout->TileRowBdVal[tile_y + j + 1]);
            }
          }
        }
      }
    }
  } else {
    const uint32_t num_slices = pps_num_slices_in_pic_minus1 + 1;
    if (SliceTopLeftTileIdx.size() != num_slices) {
      return false;
    }
    layout->CtbAddrInSlice.resize(num_slices);
    for (uint32_t i = 0; i < num_slices; i++) {
      const uint32_t tile_x = SliceTopLeftTileIdx[i] % layout->NumTileColumns;
      const uint32_t tile_y = SliceTopLeftTileIdx[i] / layout->NumTileColumns;
      if (tile_x + SliceWidthInTiles[i] > layout->NumTileColumns ||
          tile_y + SliceHeightInTiles[i] > layout->NumTileRows) {
        return false;
      }
      if (SliceWidthInTiles[i] == 1 && SliceHeightInTiles[i] == 1) {
        // the slices in a tile
        uint32_t ctbY = layout->TileRowBdVal[tile_y];
        for (uint32_t j = 0; j < NumSlicesInTile[i]; j++) {
          if (i + j >= num_slices) {
            return false;
          }
          const uint32_t stopY = std::min(ctbY + SliceHeightInCtus[i + j],
                                          layout->TileRowBdVal[tile_y + 1]);
          add_ctbs_to_slice(&layout->CtbAddrInSlice[i + j],
                            layout->TileColBdVal[tile_x],
                            layout->TileColBdVal[tile_x + 1], ctbY, stopY);
          ctbY = stopY;
        }
        i += NumSlicesInTile[i] - 1;
      } else {
        for (uint32_t j = 0; j < SliceHeightInTiles[i]; j++) {
          for (uint32_t k = 0; k < SliceWidthInTiles[i]; k++) {
            add_ctbs_to_slice(&layout->CtbAddrInSlice[i],
                              layout->TileColBdVal[tile_x + k],
                              layout->TileColBdVal[tile_x + k + 1],
                              layout->TileRowBdVal[tile_y + j],
                              layout->TileRowBdVal[tile_y + j + 1]);
          }
        }
      }
    }
  }
  for (const auto& slice : layout->CtbAddrInSlice) {
    if (slice.empty()) {
      return false;
    }
  }

  // Equation 23
  layout->NumSlicesInSubpic.assign(num_subpics, 0);
  for (uint32_t i = 0; i < num_subpics; i++) {
    for (const auto& slice : layout->CtbAddrInSlice) {
      const uint32_t posX = slice[0] % layout->PicWidthInCtbsY;
      const uint32_t posY = slice[0] / layout->PicWidthInCtbsY;
      if (posX >= sps->SubpicCtuTopLeftX[i] &&
          posX < sps->SubpicCtuTopLeftX[i] + sps->SubpicWidthMinus1[i] + 1 &&
          posY >= sps->SubpicCtuTopLeftY[i] &&
          posY < sps->SubpicCtuTopLeftY[i] + sps->SubpicHeightMinus1[i] + 1) {
        layout->NumSlicesInSubpic[i]++;
      }
    }
  }
  return true;
}

}  // namespace h266nal
