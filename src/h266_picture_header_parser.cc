/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_picture_header_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "h266_bitstream_parser_state.h"
#include "h266_common.h"

namespace h266nal {

// General note: this is based off the 2026/01 version of the H.266 standard
// (Rec. ITU-T H.266 (V4)). You can find it on this page:
// http://www.itu.int/rec/T-REC-H.266

// Unpack RBSP and parse picture_header state from the supplied buffer.
std::shared_ptr<H266PictureHeaderParser::PictureHeaderState>
H266PictureHeaderParser::ParsePictureHeader(
    const uint8_t* data, size_t length,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParsePictureHeader(&bit_buffer, bitstream_parser_state);
}

std::shared_ptr<H266PictureHeaderParser::PictureHeaderState>
H266PictureHeaderParser::ParsePictureHeader(
    BitBuffer* bit_buffer,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;

  // H266 picture_header_structure() parser.
  // Section 7.3.2.8 ("Picture header structure syntax") of the H.266
  // standard for a complete description.
  auto picture_header = std::make_shared<PictureHeaderState>();

  // ph_gdr_or_irap_pic_flag  u(1)
  if (!bit_buffer->ReadBits(1, picture_header->ph_gdr_or_irap_pic_flag)) {
    return nullptr;
  }

  // ph_non_ref_pic_flag  u(1)
  if (!bit_buffer->ReadBits(1, picture_header->ph_non_ref_pic_flag)) {
    return nullptr;
  }
  if (picture_header->ph_gdr_or_irap_pic_flag) {
    // ph_gdr_pic_flag  u(1)
    if (!bit_buffer->ReadBits(1, picture_header->ph_gdr_pic_flag)) {
      return nullptr;
    }
  }

  // ph_inter_slice_allowed_flag  u(1)
  if (!bit_buffer->ReadBits(1, picture_header->ph_inter_slice_allowed_flag)) {
    return nullptr;
  }
  if (picture_header->ph_inter_slice_allowed_flag) {
    // ph_intra_slice_allowed_flag  u(1)
    if (!bit_buffer->ReadBits(1, picture_header->ph_intra_slice_allowed_flag)) {
      return nullptr;
    }
  }

  // ph_pic_parameter_set_id  ue(v)
  if (!bit_buffer->ReadExponentialGolomb(
          picture_header->ph_pic_parameter_set_id)) {
    return nullptr;
  }
  if (picture_header->ph_pic_parameter_set_id > 63) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid ph_pic_parameter_set_id: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            picture_header->ph_pic_parameter_set_id, 0, 63);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // get the active PPS and SPS
  if (bitstream_parser_state == nullptr) {
    return nullptr;
  }
  picture_header->pps =
      bitstream_parser_state->GetPps(picture_header->ph_pic_parameter_set_id);
  if (picture_header->pps == nullptr) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "error: picture header refers to a non-existent pps: %" PRIu32 "\n",
            picture_header->ph_pic_parameter_set_id);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  picture_header->sps = bitstream_parser_state->GetSps(
      picture_header->pps->pps_seq_parameter_set_id);
  if (picture_header->sps == nullptr) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "error: picture header refers to a non-existent sps: %" PRIu32 "\n",
            picture_header->pps->pps_seq_parameter_set_id);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // ph_pic_order_cnt_lsb  u($sps->sps_log2_max_pic_order_cnt_lsb_minus4 + 4)
  if (!bit_buffer->ReadBits(
          picture_header->sps->sps_log2_max_pic_order_cnt_lsb_minus4 + 4,
          picture_header->ph_pic_order_cnt_lsb)) {
    return nullptr;
  }
  if (picture_header->ph_gdr_pic_flag) {
    // ph_recovery_poc_cnt  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            picture_header->ph_recovery_poc_cnt)) {
      return nullptr;
    }
  }
  for (uint32_t i = 0; i < picture_header->sps->NumExtraPhBits; i++) {
    // ph_extra_bit  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    picture_header->ph_extra_bit.push_back(bits_tmp);
  }
  if (picture_header->sps->sps_poc_msb_cycle_flag) {
    // ph_poc_msb_cycle_present_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              picture_header->ph_poc_msb_cycle_present_flag)) {
      return nullptr;
    }
    if (picture_header->ph_poc_msb_cycle_present_flag) {
      // ph_poc_msb_cycle_val  u($sps->sps_poc_msb_cycle_len_minus1 + 1)
      if (!bit_buffer->ReadBits(
              picture_header->sps->sps_poc_msb_cycle_len_minus1 + 1,
              picture_header->ph_poc_msb_cycle_val)) {
        return nullptr;
      }
    }
  }
  if (picture_header->sps->sps_alf_enabled_flag &&
      picture_header->pps->pps_alf_info_in_ph_flag) {
    // ph_alf_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, picture_header->ph_alf_enabled_flag)) {
      return nullptr;
    }
    if (picture_header->ph_alf_enabled_flag) {
      // ph_num_alf_aps_ids_luma  u(3)
      if (!bit_buffer->ReadBits(3, picture_header->ph_num_alf_aps_ids_luma)) {
        return nullptr;
      }
      for (uint32_t i = 0; i < picture_header->ph_num_alf_aps_ids_luma; i++) {
        // ph_alf_aps_id_luma  u(3)
        if (!bit_buffer->ReadBits(3, bits_tmp)) {
          return nullptr;
        }
        picture_header->ph_alf_aps_id_luma.push_back(bits_tmp);
      }
      if (picture_header->sps->sps_chroma_format_idc != 0) {
        // ph_alf_cb_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, picture_header->ph_alf_cb_enabled_flag)) {
          return nullptr;
        }

        // ph_alf_cr_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, picture_header->ph_alf_cr_enabled_flag)) {
          return nullptr;
        }
      }
      if (picture_header->ph_alf_cb_enabled_flag ||
          picture_header->ph_alf_cr_enabled_flag) {
        // ph_alf_aps_id_chroma  u(3)
        if (!bit_buffer->ReadBits(3, picture_header->ph_alf_aps_id_chroma)) {
          return nullptr;
        }
      }
      if (picture_header->sps->sps_ccalf_enabled_flag) {
        // ph_alf_cc_cb_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1,
                                  picture_header->ph_alf_cc_cb_enabled_flag)) {
          return nullptr;
        }
        if (picture_header->ph_alf_cc_cb_enabled_flag) {
          // ph_alf_cc_cb_aps_id  u(3)
          if (!bit_buffer->ReadBits(3, picture_header->ph_alf_cc_cb_aps_id)) {
            return nullptr;
          }
        }

        // ph_alf_cc_cr_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1,
                                  picture_header->ph_alf_cc_cr_enabled_flag)) {
          return nullptr;
        }
        if (picture_header->ph_alf_cc_cr_enabled_flag) {
          // ph_alf_cc_cr_aps_id  u(3)
          if (!bit_buffer->ReadBits(3, picture_header->ph_alf_cc_cr_aps_id)) {
            return nullptr;
          }
        }
      }
    }
  }
  if (picture_header->sps->sps_lmcs_enabled_flag) {
    // ph_lmcs_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, picture_header->ph_lmcs_enabled_flag)) {
      return nullptr;
    }
    if (picture_header->ph_lmcs_enabled_flag) {
      // ph_lmcs_aps_id  u(2)
      if (!bit_buffer->ReadBits(2, picture_header->ph_lmcs_aps_id)) {
        return nullptr;
      }
      if (picture_header->sps->sps_chroma_format_idc != 0) {
        // ph_chroma_residual_scale_flag  u(1)
        if (!bit_buffer->ReadBits(
                1, picture_header->ph_chroma_residual_scale_flag)) {
          return nullptr;
        }
      }
    }
  }
  if (picture_header->sps->sps_explicit_scaling_list_enabled_flag) {
    // ph_explicit_scaling_list_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, picture_header->ph_explicit_scaling_list_enabled_flag)) {
      return nullptr;
    }
    if (picture_header->ph_explicit_scaling_list_enabled_flag) {
      // ph_scaling_list_aps_id  u(3)
      if (!bit_buffer->ReadBits(3, picture_header->ph_scaling_list_aps_id)) {
        return nullptr;
      }
    }
  }
  if (picture_header->sps->sps_virtual_boundaries_enabled_flag &&
      !picture_header->sps->sps_virtual_boundaries_present_flag) {
    // ph_virtual_boundaries_present_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, picture_header->ph_virtual_boundaries_present_flag)) {
      return nullptr;
    }
    if (picture_header->ph_virtual_boundaries_present_flag) {
      // ph_num_ver_virtual_boundaries  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_num_ver_virtual_boundaries)) {
        return nullptr;
      }
      if (picture_header->ph_num_ver_virtual_boundaries > 3) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid ph_num_ver_virtual_boundaries: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                picture_header->ph_num_ver_virtual_boundaries, 0, 3);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      for (uint32_t i = 0; i < picture_header->ph_num_ver_virtual_boundaries;
           i++) {
        // ph_virtual_boundary_pos_x_minus1  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        picture_header->ph_virtual_boundary_pos_x_minus1.push_back(golomb_tmp);
      }

      // ph_num_hor_virtual_boundaries  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_num_hor_virtual_boundaries)) {
        return nullptr;
      }
      if (picture_header->ph_num_hor_virtual_boundaries > 3) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid ph_num_hor_virtual_boundaries: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                picture_header->ph_num_hor_virtual_boundaries, 0, 3);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      for (uint32_t i = 0; i < picture_header->ph_num_hor_virtual_boundaries;
           i++) {
        // ph_virtual_boundary_pos_y_minus1  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        picture_header->ph_virtual_boundary_pos_y_minus1.push_back(golomb_tmp);
      }
    }
  }
  if (picture_header->pps->pps_output_flag_present_flag &&
      !picture_header->ph_non_ref_pic_flag) {
    // ph_pic_output_flag  u(1)
    if (!bit_buffer->ReadBits(1, picture_header->ph_pic_output_flag)) {
      return nullptr;
    }
  }
  if (picture_header->pps->pps_rpl_info_in_ph_flag) {
    // ref_pic_lists()
    picture_header->ref_pic_lists = H266RefPicListsParser::ParseRefPicLists(
        bit_buffer, picture_header->pps->pps_rpl1_idx_present_flag,
        picture_header->sps.get());
    if (picture_header->ref_pic_lists == nullptr) {
      return nullptr;
    }
  }

  // NumRefEntries[ i ] is num_ref_entries[ i ][ RplsIdx[ i ] ] (only when
  // pps_rpl_info_in_ph_flag is 1)
  picture_header->NumRefEntries.assign(2, 0);
  if (picture_header->ref_pic_lists) {
    picture_header->NumRefEntries =
        picture_header->ref_pic_lists->NumRefEntries;
  }
  if (picture_header->sps->sps_partition_constraints_override_enabled_flag) {
    // ph_partition_constraints_override_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, picture_header->ph_partition_constraints_override_flag)) {
      return nullptr;
    }
  }
  if (picture_header->ph_intra_slice_allowed_flag) {
    if (picture_header->ph_partition_constraints_override_flag) {
      // ph_log2_diff_min_qt_min_cb_intra_slice_luma  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_log2_diff_min_qt_min_cb_intra_slice_luma)) {
        return nullptr;
      }
      if (picture_header->ph_log2_diff_min_qt_min_cb_intra_slice_luma > 6) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid ph_log2_diff_min_qt_min_cb_intra_slice_luma: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                picture_header->ph_log2_diff_min_qt_min_cb_intra_slice_luma, 0,
                6);
#endif  // FPRINT_ERRORS
        return nullptr;
      }

      // ph_max_mtt_hierarchy_depth_intra_slice_luma  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_max_mtt_hierarchy_depth_intra_slice_luma)) {
        return nullptr;
      }
      if (picture_header->ph_max_mtt_hierarchy_depth_intra_slice_luma >
          (2 * (picture_header->sps->CtbLog2SizeY -
                picture_header->sps->MinCbLog2SizeY))) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid ph_max_mtt_hierarchy_depth_intra_slice_luma: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            picture_header->ph_max_mtt_hierarchy_depth_intra_slice_luma, 0,
            static_cast<uint32_t>(2 * (picture_header->sps->CtbLog2SizeY -
                                       picture_header->sps->MinCbLog2SizeY)));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      if (picture_header->ph_max_mtt_hierarchy_depth_intra_slice_luma != 0) {
        // ph_log2_diff_max_bt_min_qt_intra_slice_luma  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(
                picture_header->ph_log2_diff_max_bt_min_qt_intra_slice_luma)) {
          return nullptr;
        }
        if (picture_header->ph_log2_diff_max_bt_min_qt_intra_slice_luma > 6) {
#ifdef FPRINT_ERRORS
          fprintf(
              stderr,
              "invalid ph_log2_diff_max_bt_min_qt_intra_slice_luma: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              picture_header->ph_log2_diff_max_bt_min_qt_intra_slice_luma, 0,
              6);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // ph_log2_diff_max_tt_min_qt_intra_slice_luma  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(
                picture_header->ph_log2_diff_max_tt_min_qt_intra_slice_luma)) {
          return nullptr;
        }
        if (picture_header->ph_log2_diff_max_tt_min_qt_intra_slice_luma > 6) {
#ifdef FPRINT_ERRORS
          fprintf(
              stderr,
              "invalid ph_log2_diff_max_tt_min_qt_intra_slice_luma: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              picture_header->ph_log2_diff_max_tt_min_qt_intra_slice_luma, 0,
              6);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
      }
      if (picture_header->sps->sps_qtbtt_dual_tree_intra_flag) {
        // ph_log2_diff_min_qt_min_cb_intra_slice_chroma  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(
                picture_header
                    ->ph_log2_diff_min_qt_min_cb_intra_slice_chroma)) {
          return nullptr;
        }
        if (picture_header->ph_log2_diff_min_qt_min_cb_intra_slice_chroma > 6) {
#ifdef FPRINT_ERRORS
          fprintf(
              stderr,
              "invalid ph_log2_diff_min_qt_min_cb_intra_slice_chroma: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              picture_header->ph_log2_diff_min_qt_min_cb_intra_slice_chroma, 0,
              6);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // ph_max_mtt_hierarchy_depth_intra_slice_chroma  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(
                picture_header
                    ->ph_max_mtt_hierarchy_depth_intra_slice_chroma)) {
          return nullptr;
        }
        if (picture_header->ph_max_mtt_hierarchy_depth_intra_slice_chroma >
            (2 * (picture_header->sps->CtbLog2SizeY -
                  picture_header->sps->MinCbLog2SizeY))) {
#ifdef FPRINT_ERRORS
          fprintf(
              stderr,
              "invalid ph_max_mtt_hierarchy_depth_intra_slice_chroma: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              picture_header->ph_max_mtt_hierarchy_depth_intra_slice_chroma, 0,
              static_cast<uint32_t>(2 * (picture_header->sps->CtbLog2SizeY -
                                         picture_header->sps->MinCbLog2SizeY)));
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        if (picture_header->ph_max_mtt_hierarchy_depth_intra_slice_chroma !=
            0) {
          // ph_log2_diff_max_bt_min_qt_intra_slice_chroma  ue(v)
          if (!bit_buffer->ReadExponentialGolomb(
                  picture_header
                      ->ph_log2_diff_max_bt_min_qt_intra_slice_chroma)) {
            return nullptr;
          }
          if (picture_header->ph_log2_diff_max_bt_min_qt_intra_slice_chroma >
              6) {
#ifdef FPRINT_ERRORS
            fprintf(
                stderr,
                "invalid ph_log2_diff_max_bt_min_qt_intra_slice_chroma: "
                "%" PRIu32 " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                picture_header->ph_log2_diff_max_bt_min_qt_intra_slice_chroma,
                0, 6);
#endif  // FPRINT_ERRORS
            return nullptr;
          }

          // ph_log2_diff_max_tt_min_qt_intra_slice_chroma  ue(v)
          if (!bit_buffer->ReadExponentialGolomb(
                  picture_header
                      ->ph_log2_diff_max_tt_min_qt_intra_slice_chroma)) {
            return nullptr;
          }
          if (picture_header->ph_log2_diff_max_tt_min_qt_intra_slice_chroma >
              6) {
#ifdef FPRINT_ERRORS
            fprintf(
                stderr,
                "invalid ph_log2_diff_max_tt_min_qt_intra_slice_chroma: "
                "%" PRIu32 " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                picture_header->ph_log2_diff_max_tt_min_qt_intra_slice_chroma,
                0, 6);
#endif  // FPRINT_ERRORS
            return nullptr;
          }
        }
      }
    }
    if (picture_header->pps->pps_cu_qp_delta_enabled_flag) {
      // ph_cu_qp_delta_subdiv_intra_slice  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_cu_qp_delta_subdiv_intra_slice)) {
        return nullptr;
      }
      if (picture_header->ph_cu_qp_delta_subdiv_intra_slice >
          (2 * (picture_header->sps->CtbLog2SizeY -
                picture_header->sps->MinCbLog2SizeY +
                picture_header->ph_max_mtt_hierarchy_depth_intra_slice_luma))) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid ph_cu_qp_delta_subdiv_intra_slice: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            picture_header->ph_cu_qp_delta_subdiv_intra_slice, 0,
            static_cast<uint32_t>(
                2 *
                (picture_header->sps->CtbLog2SizeY -
                 picture_header->sps->MinCbLog2SizeY +
                 picture_header->ph_max_mtt_hierarchy_depth_intra_slice_luma)));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }
    if (picture_header->pps->pps_cu_chroma_qp_offset_list_enabled_flag) {
      // ph_cu_chroma_qp_offset_subdiv_intra_slice  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_cu_chroma_qp_offset_subdiv_intra_slice)) {
        return nullptr;
      }
      if (picture_header->ph_cu_chroma_qp_offset_subdiv_intra_slice >
          (2 * (picture_header->sps->CtbLog2SizeY -
                picture_header->sps->MinCbLog2SizeY +
                picture_header->ph_max_mtt_hierarchy_depth_intra_slice_luma))) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid ph_cu_chroma_qp_offset_subdiv_intra_slice: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            picture_header->ph_cu_chroma_qp_offset_subdiv_intra_slice, 0,
            static_cast<uint32_t>(
                2 *
                (picture_header->sps->CtbLog2SizeY -
                 picture_header->sps->MinCbLog2SizeY +
                 picture_header->ph_max_mtt_hierarchy_depth_intra_slice_luma)));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }
  }
  if (picture_header->ph_inter_slice_allowed_flag) {
    if (picture_header->ph_partition_constraints_override_flag) {
      // ph_log2_diff_min_qt_min_cb_inter_slice  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_log2_diff_min_qt_min_cb_inter_slice)) {
        return nullptr;
      }
      if (picture_header->ph_log2_diff_min_qt_min_cb_inter_slice > 6) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid ph_log2_diff_min_qt_min_cb_inter_slice: %" PRIu32
                " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                picture_header->ph_log2_diff_min_qt_min_cb_inter_slice, 0, 6);
#endif  // FPRINT_ERRORS
        return nullptr;
      }

      // ph_max_mtt_hierarchy_depth_inter_slice  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_max_mtt_hierarchy_depth_inter_slice)) {
        return nullptr;
      }
      if (picture_header->ph_max_mtt_hierarchy_depth_inter_slice >
          (2 * (picture_header->sps->CtbLog2SizeY -
                picture_header->sps->MinCbLog2SizeY))) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid ph_max_mtt_hierarchy_depth_inter_slice: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            picture_header->ph_max_mtt_hierarchy_depth_inter_slice, 0,
            static_cast<uint32_t>(2 * (picture_header->sps->CtbLog2SizeY -
                                       picture_header->sps->MinCbLog2SizeY)));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      if (picture_header->ph_max_mtt_hierarchy_depth_inter_slice != 0) {
        // ph_log2_diff_max_bt_min_qt_inter_slice  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(
                picture_header->ph_log2_diff_max_bt_min_qt_inter_slice)) {
          return nullptr;
        }
        if (picture_header->ph_log2_diff_max_bt_min_qt_inter_slice > 6) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid ph_log2_diff_max_bt_min_qt_inter_slice: %" PRIu32
                  " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                  picture_header->ph_log2_diff_max_bt_min_qt_inter_slice, 0, 6);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // ph_log2_diff_max_tt_min_qt_inter_slice  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(
                picture_header->ph_log2_diff_max_tt_min_qt_inter_slice)) {
          return nullptr;
        }
        if (picture_header->ph_log2_diff_max_tt_min_qt_inter_slice > 6) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid ph_log2_diff_max_tt_min_qt_inter_slice: %" PRIu32
                  " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                  picture_header->ph_log2_diff_max_tt_min_qt_inter_slice, 0, 6);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
      }
    }
    if (picture_header->pps->pps_cu_qp_delta_enabled_flag) {
      // ph_cu_qp_delta_subdiv_inter_slice  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_cu_qp_delta_subdiv_inter_slice)) {
        return nullptr;
      }
      if (picture_header->ph_cu_qp_delta_subdiv_inter_slice >
          (2 * (picture_header->sps->CtbLog2SizeY -
                picture_header->sps->MinCbLog2SizeY +
                picture_header->ph_max_mtt_hierarchy_depth_inter_slice))) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid ph_cu_qp_delta_subdiv_inter_slice: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            picture_header->ph_cu_qp_delta_subdiv_inter_slice, 0,
            static_cast<uint32_t>(
                2 * (picture_header->sps->CtbLog2SizeY -
                     picture_header->sps->MinCbLog2SizeY +
                     picture_header->ph_max_mtt_hierarchy_depth_inter_slice)));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }
    if (picture_header->pps->pps_cu_chroma_qp_offset_list_enabled_flag) {
      // ph_cu_chroma_qp_offset_subdiv_inter_slice  ue(v)
      if (!bit_buffer->ReadExponentialGolomb(
              picture_header->ph_cu_chroma_qp_offset_subdiv_inter_slice)) {
        return nullptr;
      }
      if (picture_header->ph_cu_chroma_qp_offset_subdiv_inter_slice >
          (2 * (picture_header->sps->CtbLog2SizeY -
                picture_header->sps->MinCbLog2SizeY +
                picture_header->ph_max_mtt_hierarchy_depth_inter_slice))) {
#ifdef FPRINT_ERRORS
        fprintf(
            stderr,
            "invalid ph_cu_chroma_qp_offset_subdiv_inter_slice: %" PRIu32
            " not in range [%" PRIu32 ", %" PRIu32 "]\n",
            picture_header->ph_cu_chroma_qp_offset_subdiv_inter_slice, 0,
            static_cast<uint32_t>(
                2 * (picture_header->sps->CtbLog2SizeY -
                     picture_header->sps->MinCbLog2SizeY +
                     picture_header->ph_max_mtt_hierarchy_depth_inter_slice)));
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }
    if (picture_header->sps->sps_temporal_mvp_enabled_flag) {
      // ph_temporal_mvp_enabled_flag  u(1)
      if (!bit_buffer->ReadBits(1,
                                picture_header->ph_temporal_mvp_enabled_flag)) {
        return nullptr;
      }
      if (picture_header->ph_temporal_mvp_enabled_flag &&
          picture_header->pps->pps_rpl_info_in_ph_flag) {
        if (picture_header->NumRefEntries[1] > 0) {
          // ph_collocated_from_l0_flag  u(1)
          if (!bit_buffer->ReadBits(
                  1, picture_header->ph_collocated_from_l0_flag)) {
            return nullptr;
          }
        }
        if ((picture_header->ph_collocated_from_l0_flag &&
             picture_header->NumRefEntries[0] > 1) ||
            (!picture_header->ph_collocated_from_l0_flag &&
             picture_header->NumRefEntries[1] > 1)) {
          // ph_collocated_ref_idx  ue(v)
          if (!bit_buffer->ReadExponentialGolomb(
                  picture_header->ph_collocated_ref_idx)) {
            return nullptr;
          }
          if (picture_header->ph_collocated_ref_idx >
              (h266limits::MAX_NUM_REF_ENTRIES)) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid ph_collocated_ref_idx: %" PRIu32
                    " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                    picture_header->ph_collocated_ref_idx, 0,
                    static_cast<uint32_t>(h266limits::MAX_NUM_REF_ENTRIES));
#endif  // FPRINT_ERRORS
            return nullptr;
          }
        }
      }
    }
    if (picture_header->sps->sps_mmvd_fullpel_only_enabled_flag) {
      // ph_mmvd_fullpel_only_flag  u(1)
      if (!bit_buffer->ReadBits(1, picture_header->ph_mmvd_fullpel_only_flag)) {
        return nullptr;
      }
    }

    // presenceFlag
    if (!picture_header->pps->pps_rpl_info_in_ph_flag ||
        picture_header->NumRefEntries[1] > 0) {
      // ph_mvd_l1_zero_flag  u(1)
      if (!bit_buffer->ReadBits(1, picture_header->ph_mvd_l1_zero_flag)) {
        return nullptr;
      }
      if (picture_header->sps->sps_bdof_control_present_in_ph_flag) {
        // ph_bdof_disabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, picture_header->ph_bdof_disabled_flag)) {
          return nullptr;
        }
      }
      if (picture_header->sps->sps_dmvr_control_present_in_ph_flag) {
        // ph_dmvr_disabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, picture_header->ph_dmvr_disabled_flag)) {
          return nullptr;
        }
      }
    }
    if (picture_header->sps->sps_prof_control_present_in_ph_flag) {
      // ph_prof_disabled_flag  u(1)
      if (!bit_buffer->ReadBits(1, picture_header->ph_prof_disabled_flag)) {
        return nullptr;
      }
    }
    if ((picture_header->pps->pps_weighted_pred_flag ||
         picture_header->pps->pps_weighted_bipred_flag) &&
        picture_header->pps->pps_wp_info_in_ph_flag) {
      // pred_weight_table()
      picture_header->pred_weight_table =
          H266PredWeightTableParser::ParsePredWeightTable(
              bit_buffer, picture_header->sps->sps_chroma_format_idc,
              picture_header->pps->pps_weighted_bipred_flag,
              picture_header->pps->pps_wp_info_in_ph_flag,
              picture_header->NumRefEntries[0],
              picture_header->NumRefEntries[1], 0, 0);
      if (picture_header->pred_weight_table == nullptr) {
        return nullptr;
      }
    }
  }
  if (picture_header->pps->pps_qp_delta_info_in_ph_flag) {
    // ph_qp_delta  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(picture_header->ph_qp_delta)) {
      return nullptr;
    }
    if (picture_header->ph_qp_delta < -128 ||
        picture_header->ph_qp_delta > 127) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid ph_qp_delta: %" PRId32 " not in range [%" PRId32
              ", %" PRId32 "]\n",
              picture_header->ph_qp_delta, -128, 127);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  if (picture_header->sps->sps_joint_cbcr_enabled_flag) {
    // ph_joint_cbcr_sign_flag  u(1)
    if (!bit_buffer->ReadBits(1, picture_header->ph_joint_cbcr_sign_flag)) {
      return nullptr;
    }
  }
  if (picture_header->sps->sps_sao_enabled_flag &&
      picture_header->pps->pps_sao_info_in_ph_flag) {
    // ph_sao_luma_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, picture_header->ph_sao_luma_enabled_flag)) {
      return nullptr;
    }
    if (picture_header->sps->sps_chroma_format_idc != 0) {
      // ph_sao_chroma_enabled_flag  u(1)
      if (!bit_buffer->ReadBits(1,
                                picture_header->ph_sao_chroma_enabled_flag)) {
        return nullptr;
      }
    }
  }

  // ph_deblocking_filter_disabled_flag, when not present, is inferred to be
  // pps_deblocking_filter_disabled_flag, or 0 when the deblocking parameters
  // are present in the picture header (Section 7.4.3.8)
  picture_header->ph_deblocking_filter_disabled_flag =
      picture_header->pps->pps_deblocking_filter_disabled_flag;
  if (picture_header->pps->pps_dbf_info_in_ph_flag) {
    // ph_deblocking_params_present_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, picture_header->ph_deblocking_params_present_flag)) {
      return nullptr;
    }
    if (picture_header->ph_deblocking_params_present_flag) {
      if (picture_header->pps->pps_deblocking_filter_disabled_flag) {
        picture_header->ph_deblocking_filter_disabled_flag = 0;
      }
      if (!picture_header->pps->pps_deblocking_filter_disabled_flag) {
        // ph_deblocking_filter_disabled_flag  u(1)
        if (!bit_buffer->ReadBits(
                1, picture_header->ph_deblocking_filter_disabled_flag)) {
          return nullptr;
        }
      }
      if (!picture_header->ph_deblocking_filter_disabled_flag) {
        // ph_luma_beta_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                picture_header->ph_luma_beta_offset_div2)) {
          return nullptr;
        }
        if (picture_header->ph_luma_beta_offset_div2 < -12 ||
            picture_header->ph_luma_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid ph_luma_beta_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  picture_header->ph_luma_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // ph_luma_tc_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                picture_header->ph_luma_tc_offset_div2)) {
          return nullptr;
        }
        if (picture_header->ph_luma_tc_offset_div2 < -12 ||
            picture_header->ph_luma_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid ph_luma_tc_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  picture_header->ph_luma_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        if (picture_header->pps->pps_chroma_tool_offsets_present_flag) {
          // ph_cb_beta_offset_div2  se(v)
          if (!bit_buffer->ReadSignedExponentialGolomb(
                  picture_header->ph_cb_beta_offset_div2)) {
            return nullptr;
          }
          if (picture_header->ph_cb_beta_offset_div2 < -12 ||
              picture_header->ph_cb_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid ph_cb_beta_offset_div2: %" PRId32
                    " not in range [%" PRId32 ", %" PRId32 "]\n",
                    picture_header->ph_cb_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
            return nullptr;
          }

          // ph_cb_tc_offset_div2  se(v)
          if (!bit_buffer->ReadSignedExponentialGolomb(
                  picture_header->ph_cb_tc_offset_div2)) {
            return nullptr;
          }
          if (picture_header->ph_cb_tc_offset_div2 < -12 ||
              picture_header->ph_cb_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid ph_cb_tc_offset_div2: %" PRId32
                    " not in range [%" PRId32 ", %" PRId32 "]\n",
                    picture_header->ph_cb_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
            return nullptr;
          }

          // ph_cr_beta_offset_div2  se(v)
          if (!bit_buffer->ReadSignedExponentialGolomb(
                  picture_header->ph_cr_beta_offset_div2)) {
            return nullptr;
          }
          if (picture_header->ph_cr_beta_offset_div2 < -12 ||
              picture_header->ph_cr_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid ph_cr_beta_offset_div2: %" PRId32
                    " not in range [%" PRId32 ", %" PRId32 "]\n",
                    picture_header->ph_cr_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
            return nullptr;
          }

          // ph_cr_tc_offset_div2  se(v)
          if (!bit_buffer->ReadSignedExponentialGolomb(
                  picture_header->ph_cr_tc_offset_div2)) {
            return nullptr;
          }
          if (picture_header->ph_cr_tc_offset_div2 < -12 ||
              picture_header->ph_cr_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid ph_cr_tc_offset_div2: %" PRId32
                    " not in range [%" PRId32 ", %" PRId32 "]\n",
                    picture_header->ph_cr_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
            return nullptr;
          }
        }
      }
    }
  }
  if (picture_header->pps->pps_picture_header_extension_present_flag) {
    // ph_extension_length  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            picture_header->ph_extension_length)) {
      return nullptr;
    }
    if (picture_header->ph_extension_length > 256) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid ph_extension_length: %" PRIu32 " not in range [%" PRIu32
              ", %" PRIu32 "]\n",
              picture_header->ph_extension_length, 0, 256);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    for (uint32_t i = 0; i < picture_header->ph_extension_length; i++) {
      // ph_extension_data_byte  u(8)
      if (!bit_buffer->ReadBits(8, bits_tmp)) {
        return nullptr;
      }
      picture_header->ph_extension_data_byte.push_back(bits_tmp);
    }
  }

  return picture_header;
}

#ifdef FDUMP_DEFINE
void H266PictureHeaderParser::PictureHeaderState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "picture_header {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ph_gdr_or_irap_pic_flag: %u", ph_gdr_or_irap_pic_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ph_non_ref_pic_flag: %u", ph_non_ref_pic_flag);
  if (ph_gdr_or_irap_pic_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_gdr_pic_flag: %u", ph_gdr_pic_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ph_inter_slice_allowed_flag: %u",
          ph_inter_slice_allowed_flag);
  if (ph_inter_slice_allowed_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_intra_slice_allowed_flag: %u",
            ph_intra_slice_allowed_flag);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ph_pic_parameter_set_id: %u", ph_pic_parameter_set_id);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ph_pic_order_cnt_lsb: %u", ph_pic_order_cnt_lsb);
  if (ph_gdr_pic_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_recovery_poc_cnt: %u", ph_recovery_poc_cnt);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "ph_extra_bit {");
  for (const uint32_t& v : ph_extra_bit) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");
  if (sps->sps_poc_msb_cycle_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_poc_msb_cycle_present_flag: %u",
            ph_poc_msb_cycle_present_flag);
    if (ph_poc_msb_cycle_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_poc_msb_cycle_val: %u", ph_poc_msb_cycle_val);
    }
  }
  if (sps->sps_alf_enabled_flag && pps->pps_alf_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_alf_enabled_flag: %u", ph_alf_enabled_flag);
    if (ph_alf_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_num_alf_aps_ids_luma: %u", ph_num_alf_aps_ids_luma);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_alf_aps_id_luma {");
      for (const uint32_t& v : ph_alf_aps_id_luma) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
      if (sps->sps_chroma_format_idc != 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_alf_cb_enabled_flag: %u", ph_alf_cb_enabled_flag);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_alf_cr_enabled_flag: %u", ph_alf_cr_enabled_flag);
      }
      if (ph_alf_cb_enabled_flag || ph_alf_cr_enabled_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_alf_aps_id_chroma: %u", ph_alf_aps_id_chroma);
      }
      if (sps->sps_ccalf_enabled_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_alf_cc_cb_enabled_flag: %u",
                ph_alf_cc_cb_enabled_flag);
        if (ph_alf_cc_cb_enabled_flag) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_alf_cc_cb_aps_id: %u", ph_alf_cc_cb_aps_id);
        }

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_alf_cc_cr_enabled_flag: %u",
                ph_alf_cc_cr_enabled_flag);
        if (ph_alf_cc_cr_enabled_flag) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_alf_cc_cr_aps_id: %u", ph_alf_cc_cr_aps_id);
        }
      }
    }
  }
  if (sps->sps_lmcs_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_lmcs_enabled_flag: %u", ph_lmcs_enabled_flag);
    if (ph_lmcs_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_lmcs_aps_id: %u", ph_lmcs_aps_id);
      if (sps->sps_chroma_format_idc != 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_chroma_residual_scale_flag: %u",
                ph_chroma_residual_scale_flag);
      }
    }
  }
  if (sps->sps_explicit_scaling_list_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_explicit_scaling_list_enabled_flag: %u",
            ph_explicit_scaling_list_enabled_flag);
    if (ph_explicit_scaling_list_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_scaling_list_aps_id: %u", ph_scaling_list_aps_id);
    }
  }
  if (sps->sps_virtual_boundaries_enabled_flag &&
      !sps->sps_virtual_boundaries_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_virtual_boundaries_present_flag: %u",
            ph_virtual_boundaries_present_flag);
    if (ph_virtual_boundaries_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_num_ver_virtual_boundaries: %u",
              ph_num_ver_virtual_boundaries);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_virtual_boundary_pos_x_minus1 {");
      for (const uint32_t& v : ph_virtual_boundary_pos_x_minus1) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_num_hor_virtual_boundaries: %u",
              ph_num_hor_virtual_boundaries);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_virtual_boundary_pos_y_minus1 {");
      for (const uint32_t& v : ph_virtual_boundary_pos_y_minus1) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
  }
  if (pps->pps_output_flag_present_flag && !ph_non_ref_pic_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_pic_output_flag: %u", ph_pic_output_flag);
  }
  if (pps->pps_rpl_info_in_ph_flag) {
    if (ref_pic_lists) {
      fdump_indent_level(outfp, indent_level);
      ref_pic_lists->fdump(outfp, indent_level);
    }
  }
  if (sps->sps_partition_constraints_override_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_partition_constraints_override_flag: %u",
            ph_partition_constraints_override_flag);
  }
  if (ph_intra_slice_allowed_flag) {
    if (ph_partition_constraints_override_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_log2_diff_min_qt_min_cb_intra_slice_luma: %u",
              ph_log2_diff_min_qt_min_cb_intra_slice_luma);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_max_mtt_hierarchy_depth_intra_slice_luma: %u",
              ph_max_mtt_hierarchy_depth_intra_slice_luma);
      if (ph_max_mtt_hierarchy_depth_intra_slice_luma != 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_log2_diff_max_bt_min_qt_intra_slice_luma: %u",
                ph_log2_diff_max_bt_min_qt_intra_slice_luma);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_log2_diff_max_tt_min_qt_intra_slice_luma: %u",
                ph_log2_diff_max_tt_min_qt_intra_slice_luma);
      }
      if (sps->sps_qtbtt_dual_tree_intra_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_log2_diff_min_qt_min_cb_intra_slice_chroma: %u",
                ph_log2_diff_min_qt_min_cb_intra_slice_chroma);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_max_mtt_hierarchy_depth_intra_slice_chroma: %u",
                ph_max_mtt_hierarchy_depth_intra_slice_chroma);
        if (ph_max_mtt_hierarchy_depth_intra_slice_chroma != 0) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_log2_diff_max_bt_min_qt_intra_slice_chroma: %u",
                  ph_log2_diff_max_bt_min_qt_intra_slice_chroma);

          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_log2_diff_max_tt_min_qt_intra_slice_chroma: %u",
                  ph_log2_diff_max_tt_min_qt_intra_slice_chroma);
        }
      }
    }
    if (pps->pps_cu_qp_delta_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_cu_qp_delta_subdiv_intra_slice: %u",
              ph_cu_qp_delta_subdiv_intra_slice);
    }
    if (pps->pps_cu_chroma_qp_offset_list_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_cu_chroma_qp_offset_subdiv_intra_slice: %u",
              ph_cu_chroma_qp_offset_subdiv_intra_slice);
    }
  }
  if (ph_inter_slice_allowed_flag) {
    if (ph_partition_constraints_override_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_log2_diff_min_qt_min_cb_inter_slice: %u",
              ph_log2_diff_min_qt_min_cb_inter_slice);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_max_mtt_hierarchy_depth_inter_slice: %u",
              ph_max_mtt_hierarchy_depth_inter_slice);
      if (ph_max_mtt_hierarchy_depth_inter_slice != 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_log2_diff_max_bt_min_qt_inter_slice: %u",
                ph_log2_diff_max_bt_min_qt_inter_slice);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_log2_diff_max_tt_min_qt_inter_slice: %u",
                ph_log2_diff_max_tt_min_qt_inter_slice);
      }
    }
    if (pps->pps_cu_qp_delta_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_cu_qp_delta_subdiv_inter_slice: %u",
              ph_cu_qp_delta_subdiv_inter_slice);
    }
    if (pps->pps_cu_chroma_qp_offset_list_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_cu_chroma_qp_offset_subdiv_inter_slice: %u",
              ph_cu_chroma_qp_offset_subdiv_inter_slice);
    }
    if (sps->sps_temporal_mvp_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_temporal_mvp_enabled_flag: %u",
              ph_temporal_mvp_enabled_flag);
      if (ph_temporal_mvp_enabled_flag && pps->pps_rpl_info_in_ph_flag) {
        if (NumRefEntries[1] > 0) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_collocated_from_l0_flag: %u",
                  ph_collocated_from_l0_flag);
        }
        if ((ph_collocated_from_l0_flag && NumRefEntries[0] > 1) ||
            (!ph_collocated_from_l0_flag && NumRefEntries[1] > 1)) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_collocated_ref_idx: %u", ph_collocated_ref_idx);
        }
      }
    }
    if (sps->sps_mmvd_fullpel_only_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_mmvd_fullpel_only_flag: %u",
              ph_mmvd_fullpel_only_flag);
    }
    if (!pps->pps_rpl_info_in_ph_flag || NumRefEntries[1] > 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_mvd_l1_zero_flag: %u", ph_mvd_l1_zero_flag);
      if (sps->sps_bdof_control_present_in_ph_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_bdof_disabled_flag: %u", ph_bdof_disabled_flag);
      }
      if (sps->sps_dmvr_control_present_in_ph_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_dmvr_disabled_flag: %u", ph_dmvr_disabled_flag);
      }
    }
    if (sps->sps_prof_control_present_in_ph_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_prof_disabled_flag: %u", ph_prof_disabled_flag);
    }
    if ((pps->pps_weighted_pred_flag || pps->pps_weighted_bipred_flag) &&
        pps->pps_wp_info_in_ph_flag) {
      if (pred_weight_table) {
        fdump_indent_level(outfp, indent_level);
        pred_weight_table->fdump(outfp, indent_level);
      }
    }
  }
  if (pps->pps_qp_delta_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_qp_delta: %i", ph_qp_delta);
  }
  if (sps->sps_joint_cbcr_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_joint_cbcr_sign_flag: %u", ph_joint_cbcr_sign_flag);
  }
  if (sps->sps_sao_enabled_flag && pps->pps_sao_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_sao_luma_enabled_flag: %u", ph_sao_luma_enabled_flag);
    if (sps->sps_chroma_format_idc != 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ph_sao_chroma_enabled_flag: %u",
              ph_sao_chroma_enabled_flag);
    }
  }
  if (pps->pps_dbf_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_deblocking_params_present_flag: %u",
            ph_deblocking_params_present_flag);
    if (ph_deblocking_params_present_flag) {
      if (!pps->pps_deblocking_filter_disabled_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_deblocking_filter_disabled_flag: %u",
                ph_deblocking_filter_disabled_flag);
      }
      if (!ph_deblocking_filter_disabled_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_luma_beta_offset_div2: %i",
                ph_luma_beta_offset_div2);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "ph_luma_tc_offset_div2: %i", ph_luma_tc_offset_div2);
        if (pps->pps_chroma_tool_offsets_present_flag) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_cb_beta_offset_div2: %i", ph_cb_beta_offset_div2);

          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_cb_tc_offset_div2: %i", ph_cb_tc_offset_div2);

          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_cr_beta_offset_div2: %i", ph_cr_beta_offset_div2);

          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "ph_cr_tc_offset_div2: %i", ph_cr_tc_offset_div2);
        }
      }
    }
  }
  if (pps->pps_picture_header_extension_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_extension_length: %u", ph_extension_length);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ph_extension_data_byte {");
    for (const uint32_t& v : ph_extension_data_byte) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
