/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_slice_header_parser.h"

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

// Unpack RBSP and parse slice_header state from the supplied buffer.
std::unique_ptr<H266SliceHeaderParser::SliceHeaderState>
H266SliceHeaderParser::ParseSliceHeader(
    const uint8_t* data, size_t length, uint32_t nal_unit_type,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseSliceHeader(&bit_buffer, nal_unit_type, bitstream_parser_state);
}

std::unique_ptr<H266SliceHeaderParser::SliceHeaderState>
H266SliceHeaderParser::ParseSliceHeader(
    BitBuffer* bit_buffer, uint32_t nal_unit_type,
    struct H266BitstreamParserState* bitstream_parser_state) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;

  // H266 slice_header() parser.
  // Section 7.3.7 ("Slice header syntax") of the H.266
  // standard for a complete description.
  auto slice_header = std::make_unique<SliceHeaderState>();

  // store input values
  slice_header->nal_unit_type = nal_unit_type;

  // sh_picture_header_in_slice_header_flag  u(1)
  if (!bit_buffer->ReadBits(
          1, slice_header->sh_picture_header_in_slice_header_flag)) {
    return nullptr;
  }
  if (bitstream_parser_state == nullptr) {
    return nullptr;
  }
  if (slice_header->sh_picture_header_in_slice_header_flag) {
    // picture_header_structure()
    slice_header->picture_header = H266PictureHeaderParser::ParsePictureHeader(
        bit_buffer, bitstream_parser_state);
    if (slice_header->picture_header == nullptr) {
      return nullptr;
    }
    bitstream_parser_state->picture_header = slice_header->picture_header;
  }

  // the active picture header, PPS, and SPS
  slice_header->ph = bitstream_parser_state->picture_header;
  if (slice_header->ph == nullptr) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: slice header without a picture header\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  slice_header->pps = slice_header->ph->pps;
  slice_header->sps = slice_header->ph->sps;
  struct H266PpsParser::SliceLayout layout;
  if (!slice_header->pps->getSliceLayout(slice_header->sps.get(), &layout)) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: invalid slice layout\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  slice_header->NumTilesInPic = layout.NumTilesInPic;
  if (slice_header->sps->sps_subpic_info_present_flag) {
    // sh_subpic_id  u($sps->sps_subpic_id_len_minus1 + 1)
    if (!bit_buffer->ReadBits(slice_header->sps->sps_subpic_id_len_minus1 + 1,
                              slice_header->sh_subpic_id)) {
      return nullptr;
    }

    // CurrSubpicIdx is the index of the subpicture with SubpicIdVal equal
    // to sh_subpic_id (Equation 75)
    bool found = false;
    for (uint32_t i = 0; i <= slice_header->sps->sps_num_subpics_minus1; i++) {
      uint32_t SubpicIdVal = i;
      if (slice_header->sps->sps_subpic_id_mapping_explicitly_signalled_flag) {
        if (slice_header->pps->pps_subpic_id_mapping_present_flag &&
            i < slice_header->pps->pps_subpic_id.size()) {
          SubpicIdVal = slice_header->pps->pps_subpic_id[i];
        } else if (i < slice_header->sps->sps_subpic_id.size()) {
          SubpicIdVal = slice_header->sps->sps_subpic_id[i];
        }
      }
      if (SubpicIdVal == slice_header->sh_subpic_id) {
        slice_header->CurrSubpicIdx = i;
        found = true;
        break;
      }
    }
    if (!found) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: invalid sh_subpic_id: %" PRIu32 "\n",
              slice_header->sh_subpic_id);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  slice_header->NumSlicesInCurrSubpic =
      slice_header->pps->pps_rect_slice_flag
          ? layout.NumSlicesInSubpic[slice_header->CurrSubpicIdx]
          : 0;
  if ((slice_header->pps->pps_rect_slice_flag &&
       slice_header->NumSlicesInCurrSubpic > 1) ||
      (!slice_header->pps->pps_rect_slice_flag &&
       slice_header->NumTilesInPic > 1)) {
    const uint32_t sh_slice_address_len =
        slice_header->pps->pps_rect_slice_flag
            ? ceil_log2(slice_header->NumSlicesInCurrSubpic)
            : ceil_log2(slice_header->NumTilesInPic);
    const uint32_t sh_slice_address_max =
        slice_header->pps->pps_rect_slice_flag
            ? slice_header->NumSlicesInCurrSubpic - 1
            : slice_header->NumTilesInPic - 1;

    // sh_slice_address  u(sh_slice_address_len)
    if (!bit_buffer->ReadBits(sh_slice_address_len,
                              slice_header->sh_slice_address)) {
      return nullptr;
    }
    if (slice_header->sh_slice_address > sh_slice_address_max) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sh_slice_address: %" PRIu32 " not in range [%" PRIu32
              ", %" PRIu32 "]\n",
              slice_header->sh_slice_address, 0,
              static_cast<uint32_t>(sh_slice_address_max));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  for (uint32_t i = 0; i < slice_header->sps->NumExtraShBits; i++) {
    // sh_extra_bit  u(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    slice_header->sh_extra_bit.push_back(bits_tmp);
  }
  if (!slice_header->pps->pps_rect_slice_flag &&
      slice_header->NumTilesInPic - slice_header->sh_slice_address > 1) {
    // sh_num_tiles_in_slice_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            slice_header->sh_num_tiles_in_slice_minus1)) {
      return nullptr;
    }
    if (slice_header->sh_num_tiles_in_slice_minus1 >
        (slice_header->NumTilesInPic - 1 - slice_header->sh_slice_address)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sh_num_tiles_in_slice_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              slice_header->sh_num_tiles_in_slice_minus1, 0,
              static_cast<uint32_t>(slice_header->NumTilesInPic - 1 -
                                    slice_header->sh_slice_address));
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  if (slice_header->ph->ph_inter_slice_allowed_flag) {
    // sh_slice_type  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(slice_header->sh_slice_type)) {
      return nullptr;
    }
    if (slice_header->sh_slice_type > 2) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sh_slice_type: %" PRIu32 " not in range [%" PRIu32
              ", %" PRIu32 "]\n",
              slice_header->sh_slice_type, 0, 2);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  if (slice_header->nal_unit_type == IDR_W_RADL ||
      slice_header->nal_unit_type == IDR_N_LP ||
      slice_header->nal_unit_type == CRA_NUT ||
      slice_header->nal_unit_type == GDR_NUT) {
    // sh_no_output_of_prior_pics_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              slice_header->sh_no_output_of_prior_pics_flag)) {
      return nullptr;
    }
  }
  if (slice_header->sps->sps_alf_enabled_flag &&
      !slice_header->pps->pps_alf_info_in_ph_flag) {
    // sh_alf_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(1, slice_header->sh_alf_enabled_flag)) {
      return nullptr;
    }
    if (slice_header->sh_alf_enabled_flag) {
      // sh_num_alf_aps_ids_luma  u(3)
      if (!bit_buffer->ReadBits(3, slice_header->sh_num_alf_aps_ids_luma)) {
        return nullptr;
      }
      for (uint32_t i = 0; i < slice_header->sh_num_alf_aps_ids_luma; i++) {
        // sh_alf_aps_id_luma  u(3)
        if (!bit_buffer->ReadBits(3, bits_tmp)) {
          return nullptr;
        }
        slice_header->sh_alf_aps_id_luma.push_back(bits_tmp);
      }
      if (slice_header->sps->sps_chroma_format_idc != 0) {
        // sh_alf_cb_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, slice_header->sh_alf_cb_enabled_flag)) {
          return nullptr;
        }

        // sh_alf_cr_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, slice_header->sh_alf_cr_enabled_flag)) {
          return nullptr;
        }
      }
      if (slice_header->sh_alf_cb_enabled_flag ||
          slice_header->sh_alf_cr_enabled_flag) {
        // sh_alf_aps_id_chroma  u(3)
        if (!bit_buffer->ReadBits(3, slice_header->sh_alf_aps_id_chroma)) {
          return nullptr;
        }
      }
      if (slice_header->sps->sps_ccalf_enabled_flag) {
        // sh_alf_cc_cb_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, slice_header->sh_alf_cc_cb_enabled_flag)) {
          return nullptr;
        }
        if (slice_header->sh_alf_cc_cb_enabled_flag) {
          // sh_alf_cc_cb_aps_id  u(3)
          if (!bit_buffer->ReadBits(3, slice_header->sh_alf_cc_cb_aps_id)) {
            return nullptr;
          }
        }

        // sh_alf_cc_cr_enabled_flag  u(1)
        if (!bit_buffer->ReadBits(1, slice_header->sh_alf_cc_cr_enabled_flag)) {
          return nullptr;
        }
        if (slice_header->sh_alf_cc_cr_enabled_flag) {
          // sh_alf_cc_cr_aps_id  u(3)
          if (!bit_buffer->ReadBits(3, slice_header->sh_alf_cc_cr_aps_id)) {
            return nullptr;
          }
        }
      }
    }
  }
  if (slice_header->ph->ph_lmcs_enabled_flag &&
      !slice_header->sh_picture_header_in_slice_header_flag) {
    // sh_lmcs_used_flag  u(1)
    if (!bit_buffer->ReadBits(1, slice_header->sh_lmcs_used_flag)) {
      return nullptr;
    }
  }
  if (slice_header->ph->ph_explicit_scaling_list_enabled_flag &&
      !slice_header->sh_picture_header_in_slice_header_flag) {
    // sh_explicit_scaling_list_used_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, slice_header->sh_explicit_scaling_list_used_flag)) {
      return nullptr;
    }
  }
  if (!slice_header->pps->pps_rpl_info_in_ph_flag &&
      ((slice_header->nal_unit_type != IDR_W_RADL &&
        slice_header->nal_unit_type != IDR_N_LP) ||
       slice_header->sps->sps_idr_rpl_present_flag)) {
    // ref_pic_lists()
    slice_header->ref_pic_lists = H266RefPicListsParser::ParseRefPicLists(
        bit_buffer, slice_header->pps->pps_rpl1_idx_present_flag,
        slice_header->sps.get());
    if (slice_header->ref_pic_lists == nullptr) {
      return nullptr;
    }
  }

  // NumRefEntries[ i ] is num_ref_entries[ i ][ RplsIdx[ i ] ], from the
  // ref_pic_lists() in the slice header or in the picture header
  slice_header->NumRefEntries.assign(2, 0);
  if (slice_header->ref_pic_lists) {
    slice_header->NumRefEntries = slice_header->ref_pic_lists->NumRefEntries;
  } else if (slice_header->pps->pps_rpl_info_in_ph_flag &&
             slice_header->ph->ref_pic_lists) {
    slice_header->NumRefEntries =
        slice_header->ph->ref_pic_lists->NumRefEntries;
  }

  // sh_num_ref_idx_active_minus1[] keeps the coded order
  uint32_t sh_num_ref_idx_active_minus1_value[2] = {0, 0};
  if ((slice_header->sh_slice_type != SliceType_I &&
       slice_header->NumRefEntries[0] > 1) ||
      (slice_header->sh_slice_type == SliceType_B &&
       slice_header->NumRefEntries[1] > 1)) {
    // sh_num_ref_idx_active_override_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, slice_header->sh_num_ref_idx_active_override_flag)) {
      return nullptr;
    }
    if (slice_header->sh_num_ref_idx_active_override_flag) {
      for (uint32_t i = 0;
           i < (slice_header->sh_slice_type == SliceType_B ? 2 : 1); i++) {
        if (slice_header->NumRefEntries[i] > 1) {
          // sh_num_ref_idx_active_minus1  ue(v)
          if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
            return nullptr;
          }
          if (golomb_tmp > 14) {
#ifdef FPRINT_ERRORS
            fprintf(stderr,
                    "invalid sh_num_ref_idx_active_minus1: %" PRIu32
                    " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                    golomb_tmp, 0, 14);
#endif  // FPRINT_ERRORS
            return nullptr;
          }
          slice_header->sh_num_ref_idx_active_minus1.push_back(golomb_tmp);
          sh_num_ref_idx_active_minus1_value[i] =
              slice_header->sh_num_ref_idx_active_minus1.back();
        }
      }
    }
  }

  // Equation 139
  slice_header->NumRefIdxActive.assign(2, 0);
  for (uint32_t i = 0; i < 2; i++) {
    if (slice_header->sh_slice_type == SliceType_B ||
        (slice_header->sh_slice_type == SliceType_P && i == 0)) {
      if (slice_header->sh_num_ref_idx_active_override_flag) {
        slice_header->NumRefIdxActive[i] =
            sh_num_ref_idx_active_minus1_value[i] + 1;
      } else if (slice_header->NumRefEntries[i] >=
                 slice_header->pps->pps_num_ref_idx_default_active_minus1[i] +
                     1) {
        slice_header->NumRefIdxActive[i] =
            slice_header->pps->pps_num_ref_idx_default_active_minus1[i] + 1;
      } else {
        slice_header->NumRefIdxActive[i] = slice_header->NumRefEntries[i];
      }
    }
  }

  // sh_collocated_from_l0_flag is inferred to be ph_collocated_from_l0_flag
  // for B slices, and 1 for P slices (Section 7.4.8)
  slice_header->sh_collocated_from_l0_flag =
      (slice_header->sh_slice_type == SliceType_B)
          ? slice_header->ph->ph_collocated_from_l0_flag
          : 1;
  if (slice_header->sh_slice_type != SliceType_I) {
    if (slice_header->pps->pps_cabac_init_present_flag) {
      // sh_cabac_init_flag  u(1)
      if (!bit_buffer->ReadBits(1, slice_header->sh_cabac_init_flag)) {
        return nullptr;
      }
    }
    if (slice_header->ph->ph_temporal_mvp_enabled_flag &&
        !slice_header->pps->pps_rpl_info_in_ph_flag) {
      if (slice_header->sh_slice_type == SliceType_B) {
        // sh_collocated_from_l0_flag  u(1)
        if (!bit_buffer->ReadBits(1,
                                  slice_header->sh_collocated_from_l0_flag)) {
          return nullptr;
        }
      }
      if ((slice_header->sh_collocated_from_l0_flag &&
           slice_header->NumRefIdxActive[0] > 1) ||
          (!slice_header->sh_collocated_from_l0_flag &&
           slice_header->NumRefIdxActive[1] > 1)) {
        // sh_collocated_ref_idx  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(
                slice_header->sh_collocated_ref_idx)) {
          return nullptr;
        }
        if (slice_header->sh_collocated_ref_idx > 14) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid sh_collocated_ref_idx: %" PRIu32
                  " not in range [%" PRIu32 ", %" PRIu32 "]\n",
                  slice_header->sh_collocated_ref_idx, 0, 14);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
      }
    }
    if (!slice_header->pps->pps_wp_info_in_ph_flag &&
        ((slice_header->pps->pps_weighted_pred_flag &&
          slice_header->sh_slice_type == SliceType_P) ||
         (slice_header->pps->pps_weighted_bipred_flag &&
          slice_header->sh_slice_type == SliceType_B))) {
      // pred_weight_table()
      slice_header->pred_weight_table =
          H266PredWeightTableParser::ParsePredWeightTable(
              bit_buffer, slice_header->sps->sps_chroma_format_idc,
              slice_header->pps->pps_weighted_bipred_flag,
              slice_header->pps->pps_wp_info_in_ph_flag,
              slice_header->NumRefEntries[0], slice_header->NumRefEntries[1],
              slice_header->NumRefIdxActive[0],
              slice_header->NumRefIdxActive[1]);
      if (slice_header->pred_weight_table == nullptr) {
        return nullptr;
      }
    }
  }
  if (!slice_header->pps->pps_qp_delta_info_in_ph_flag) {
    // sh_qp_delta  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(slice_header->sh_qp_delta)) {
      return nullptr;
    }
    if (slice_header->sh_qp_delta < -128 || slice_header->sh_qp_delta > 127) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sh_qp_delta: %" PRId32 " not in range [%" PRId32
              ", %" PRId32 "]\n",
              slice_header->sh_qp_delta, -128, 127);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }
  if (slice_header->pps->pps_slice_chroma_qp_offsets_present_flag) {
    // sh_cb_qp_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(
            slice_header->sh_cb_qp_offset)) {
      return nullptr;
    }
    if (slice_header->sh_cb_qp_offset < -12 ||
        slice_header->sh_cb_qp_offset > 12) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sh_cb_qp_offset: %" PRId32 " not in range [%" PRId32
              ", %" PRId32 "]\n",
              slice_header->sh_cb_qp_offset, -12, 12);
#endif  // FPRINT_ERRORS
      return nullptr;
    }

    // sh_cr_qp_offset  se(v)
    if (!bit_buffer->ReadSignedExponentialGolomb(
            slice_header->sh_cr_qp_offset)) {
      return nullptr;
    }
    if (slice_header->sh_cr_qp_offset < -12 ||
        slice_header->sh_cr_qp_offset > 12) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sh_cr_qp_offset: %" PRId32 " not in range [%" PRId32
              ", %" PRId32 "]\n",
              slice_header->sh_cr_qp_offset, -12, 12);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    if (slice_header->sps->sps_joint_cbcr_enabled_flag) {
      // sh_joint_cbcr_qp_offset  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(
              slice_header->sh_joint_cbcr_qp_offset)) {
        return nullptr;
      }
      if (slice_header->sh_joint_cbcr_qp_offset < -12 ||
          slice_header->sh_joint_cbcr_qp_offset > 12) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid sh_joint_cbcr_qp_offset: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                slice_header->sh_joint_cbcr_qp_offset, -12, 12);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    }
  }
  if (slice_header->pps->pps_cu_chroma_qp_offset_list_enabled_flag) {
    // sh_cu_chroma_qp_offset_enabled_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, slice_header->sh_cu_chroma_qp_offset_enabled_flag)) {
      return nullptr;
    }
  }
  if (slice_header->sps->sps_sao_enabled_flag &&
      !slice_header->pps->pps_sao_info_in_ph_flag) {
    // sh_sao_luma_used_flag  u(1)
    if (!bit_buffer->ReadBits(1, slice_header->sh_sao_luma_used_flag)) {
      return nullptr;
    }
    if (slice_header->sps->sps_chroma_format_idc != 0) {
      // sh_sao_chroma_used_flag  u(1)
      if (!bit_buffer->ReadBits(1, slice_header->sh_sao_chroma_used_flag)) {
        return nullptr;
      }
    }
  }
  if (slice_header->pps->pps_deblocking_filter_override_enabled_flag &&
      !slice_header->pps->pps_dbf_info_in_ph_flag) {
    // sh_deblocking_params_present_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, slice_header->sh_deblocking_params_present_flag)) {
      return nullptr;
    }
  }

  // sh_deblocking_filter_disabled_flag, when not present, is inferred to be
  // ph_deblocking_filter_disabled_flag, or 0 when the deblocking parameters
  // are present in the slice header (Section 7.4.8)
  slice_header->sh_deblocking_filter_disabled_flag =
      (slice_header->pps->pps_deblocking_filter_disabled_flag &&
       slice_header->sh_deblocking_params_present_flag)
          ? 0
          : slice_header->ph->ph_deblocking_filter_disabled_flag;
  if (slice_header->sh_deblocking_params_present_flag) {
    if (!slice_header->pps->pps_deblocking_filter_disabled_flag) {
      // sh_deblocking_filter_disabled_flag  u(1)
      if (!bit_buffer->ReadBits(
              1, slice_header->sh_deblocking_filter_disabled_flag)) {
        return nullptr;
      }
    }
    if (!slice_header->sh_deblocking_filter_disabled_flag) {
      // sh_luma_beta_offset_div2  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(
              slice_header->sh_luma_beta_offset_div2)) {
        return nullptr;
      }
      if (slice_header->sh_luma_beta_offset_div2 < -12 ||
          slice_header->sh_luma_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid sh_luma_beta_offset_div2: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                slice_header->sh_luma_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
        return nullptr;
      }

      // sh_luma_tc_offset_div2  se(v)
      if (!bit_buffer->ReadSignedExponentialGolomb(
              slice_header->sh_luma_tc_offset_div2)) {
        return nullptr;
      }
      if (slice_header->sh_luma_tc_offset_div2 < -12 ||
          slice_header->sh_luma_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid sh_luma_tc_offset_div2: %" PRId32
                " not in range [%" PRId32 ", %" PRId32 "]\n",
                slice_header->sh_luma_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      if (slice_header->pps->pps_chroma_tool_offsets_present_flag) {
        // sh_cb_beta_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                slice_header->sh_cb_beta_offset_div2)) {
          return nullptr;
        }
        if (slice_header->sh_cb_beta_offset_div2 < -12 ||
            slice_header->sh_cb_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid sh_cb_beta_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  slice_header->sh_cb_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // sh_cb_tc_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                slice_header->sh_cb_tc_offset_div2)) {
          return nullptr;
        }
        if (slice_header->sh_cb_tc_offset_div2 < -12 ||
            slice_header->sh_cb_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid sh_cb_tc_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  slice_header->sh_cb_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // sh_cr_beta_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                slice_header->sh_cr_beta_offset_div2)) {
          return nullptr;
        }
        if (slice_header->sh_cr_beta_offset_div2 < -12 ||
            slice_header->sh_cr_beta_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid sh_cr_beta_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  slice_header->sh_cr_beta_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }

        // sh_cr_tc_offset_div2  se(v)
        if (!bit_buffer->ReadSignedExponentialGolomb(
                slice_header->sh_cr_tc_offset_div2)) {
          return nullptr;
        }
        if (slice_header->sh_cr_tc_offset_div2 < -12 ||
            slice_header->sh_cr_tc_offset_div2 > 12) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid sh_cr_tc_offset_div2: %" PRId32
                  " not in range [%" PRId32 ", %" PRId32 "]\n",
                  slice_header->sh_cr_tc_offset_div2, -12, 12);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
      }
    }
  }
  if (slice_header->sps->sps_dep_quant_enabled_flag) {
    // sh_dep_quant_used_flag  u(1)
    if (!bit_buffer->ReadBits(1, slice_header->sh_dep_quant_used_flag)) {
      return nullptr;
    }
  }
  if (slice_header->sps->sps_sign_data_hiding_enabled_flag &&
      !slice_header->sh_dep_quant_used_flag) {
    // sh_sign_data_hiding_used_flag  u(1)
    if (!bit_buffer->ReadBits(1, slice_header->sh_sign_data_hiding_used_flag)) {
      return nullptr;
    }
  }
  if (slice_header->sps->sps_transform_skip_enabled_flag &&
      !slice_header->sh_dep_quant_used_flag &&
      !slice_header->sh_sign_data_hiding_used_flag) {
    // sh_ts_residual_coding_disabled_flag  u(1)
    if (!bit_buffer->ReadBits(
            1, slice_header->sh_ts_residual_coding_disabled_flag)) {
      return nullptr;
    }
  }
  if (!slice_header->sh_ts_residual_coding_disabled_flag &&
      slice_header->sps->sps_range_extension &&
      slice_header->sps->sps_range_extension
          ->sps_ts_residual_coding_rice_present_in_sh_flag) {
    // sh_ts_residual_coding_rice_idx_minus1  u(3)
    if (!bit_buffer->ReadBits(
            3, slice_header->sh_ts_residual_coding_rice_idx_minus1)) {
      return nullptr;
    }
  }
  if (slice_header->sps->sps_range_extension &&
      slice_header->sps->sps_range_extension
          ->sps_reverse_last_sig_coeff_enabled_flag) {
    // sh_reverse_last_sig_coeff_flag  u(1)
    if (!bit_buffer->ReadBits(1,
                              slice_header->sh_reverse_last_sig_coeff_flag)) {
      return nullptr;
    }
  }
  if (slice_header->pps->pps_slice_header_extension_present_flag) {
    // sh_slice_header_extension_length  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            slice_header->sh_slice_header_extension_length)) {
      return nullptr;
    }
    if (slice_header->sh_slice_header_extension_length > 256) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sh_slice_header_extension_length: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              slice_header->sh_slice_header_extension_length, 0, 256);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    for (uint32_t i = 0; i < slice_header->sh_slice_header_extension_length;
         i++) {
      // sh_slice_header_extension_data_byte  u(8)
      if (!bit_buffer->ReadBits(8, bits_tmp)) {
        return nullptr;
      }
      slice_header->sh_slice_header_extension_data_byte.push_back(bits_tmp);
    }
  }

  // Equation 113: the CTBs in the slice
  std::vector<uint32_t> CtbAddrInCurrSlice;
  if (slice_header->pps->pps_rect_slice_flag) {
    uint32_t picLevelSliceIdx = slice_header->sh_slice_address;
    for (uint32_t j = 0; j < slice_header->CurrSubpicIdx; j++) {
      picLevelSliceIdx += layout.NumSlicesInSubpic[j];
    }
    if (picLevelSliceIdx >= layout.CtbAddrInSlice.size()) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: invalid slice index: %" PRIu32 "\n",
              picLevelSliceIdx);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    CtbAddrInCurrSlice = layout.CtbAddrInSlice[picLevelSliceIdx];
  } else {
    for (uint32_t tileIdx = slice_header->sh_slice_address;
         tileIdx <= slice_header->sh_slice_address +
                        slice_header->sh_num_tiles_in_slice_minus1;
         tileIdx++) {
      const uint32_t tileX = tileIdx % layout.NumTileColumns;
      const uint32_t tileY = tileIdx / layout.NumTileColumns;
      for (uint32_t ctbY = layout.TileRowBdVal[tileY];
           ctbY < layout.TileRowBdVal[tileY + 1]; ctbY++) {
        for (uint32_t ctbX = layout.TileColBdVal[tileX];
             ctbX < layout.TileColBdVal[tileX + 1]; ctbX++) {
          CtbAddrInCurrSlice.push_back(ctbY * layout.PicWidthInCtbsY + ctbX);
        }
      }
    }
  }
  slice_header->NumCtusInCurrSlice =
      static_cast<uint32_t>(CtbAddrInCurrSlice.size());

  // Equation 141
  slice_header->NumEntryPoints = 0;
  if (slice_header->sps->sps_entry_point_offsets_present_flag) {
    for (uint32_t i = 1; i < slice_header->NumCtusInCurrSlice; i++) {
      const uint32_t ctbAddrX = CtbAddrInCurrSlice[i] % layout.PicWidthInCtbsY;
      const uint32_t ctbAddrY = CtbAddrInCurrSlice[i] / layout.PicWidthInCtbsY;
      const uint32_t prevCtbAddrX =
          CtbAddrInCurrSlice[i - 1] % layout.PicWidthInCtbsY;
      const uint32_t prevCtbAddrY =
          CtbAddrInCurrSlice[i - 1] / layout.PicWidthInCtbsY;
      if (layout.CtbToTileRowBd[ctbAddrY] !=
              layout.CtbToTileRowBd[prevCtbAddrY] ||
          layout.CtbToTileColBd[ctbAddrX] !=
              layout.CtbToTileColBd[prevCtbAddrX] ||
          (ctbAddrY != prevCtbAddrY &&
           slice_header->sps->sps_entropy_coding_sync_enabled_flag)) {
        slice_header->NumEntryPoints++;
      }
    }
  }
  if (slice_header->NumEntryPoints > 0) {
    // sh_entry_offset_len_minus1  ue(v)
    if (!bit_buffer->ReadExponentialGolomb(
            slice_header->sh_entry_offset_len_minus1)) {
      return nullptr;
    }
    if (slice_header->sh_entry_offset_len_minus1 > 31) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid sh_entry_offset_len_minus1: %" PRIu32
              " not in range [%" PRIu32 ", %" PRIu32 "]\n",
              slice_header->sh_entry_offset_len_minus1, 0, 31);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    for (uint32_t i = 0; i < slice_header->NumEntryPoints; i++) {
      // sh_entry_point_offset_minus1  u($sh_entry_offset_len_minus1 + 1)
      if (!bit_buffer->ReadBits(slice_header->sh_entry_offset_len_minus1 + 1,
                                bits_tmp)) {
        return nullptr;
      }
      slice_header->sh_entry_point_offset_minus1.push_back(bits_tmp);
    }
  }
  if (!byte_alignment(bit_buffer)) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: invalid byte_alignment() in slice header\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  return slice_header;
}

#ifdef FDUMP_DEFINE
void H266SliceHeaderParser::SliceHeaderState::fdump(FILE* outfp,
                                                    int indent_level) const {
  fprintf(outfp, "slice_header {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sh_picture_header_in_slice_header_flag: %u",
          sh_picture_header_in_slice_header_flag);
  if (sh_picture_header_in_slice_header_flag) {
    fdump_indent_level(outfp, indent_level);
    picture_header->fdump(outfp, indent_level);
  }
  if (sps->sps_subpic_info_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_subpic_id: %u", sh_subpic_id);
  }
  if ((pps->pps_rect_slice_flag && NumSlicesInCurrSubpic > 1) ||
      (!pps->pps_rect_slice_flag && NumTilesInPic > 1)) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_slice_address: %u", sh_slice_address);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "sh_extra_bit {");
  for (const uint32_t& v : sh_extra_bit) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");
  if (!pps->pps_rect_slice_flag && NumTilesInPic - sh_slice_address > 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_num_tiles_in_slice_minus1: %u",
            sh_num_tiles_in_slice_minus1);
  }
  if (ph->ph_inter_slice_allowed_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_slice_type: %u", sh_slice_type);
  }
  if (nal_unit_type == IDR_W_RADL || nal_unit_type == IDR_N_LP ||
      nal_unit_type == CRA_NUT || nal_unit_type == GDR_NUT) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_no_output_of_prior_pics_flag: %u",
            sh_no_output_of_prior_pics_flag);
  }
  if (sps->sps_alf_enabled_flag && !pps->pps_alf_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_alf_enabled_flag: %u", sh_alf_enabled_flag);
    if (sh_alf_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_num_alf_aps_ids_luma: %u", sh_num_alf_aps_ids_luma);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_alf_aps_id_luma {");
      for (const uint32_t& v : sh_alf_aps_id_luma) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
      if (sps->sps_chroma_format_idc != 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_alf_cb_enabled_flag: %u", sh_alf_cb_enabled_flag);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_alf_cr_enabled_flag: %u", sh_alf_cr_enabled_flag);
      }
      if (sh_alf_cb_enabled_flag || sh_alf_cr_enabled_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_alf_aps_id_chroma: %u", sh_alf_aps_id_chroma);
      }
      if (sps->sps_ccalf_enabled_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_alf_cc_cb_enabled_flag: %u",
                sh_alf_cc_cb_enabled_flag);
        if (sh_alf_cc_cb_enabled_flag) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "sh_alf_cc_cb_aps_id: %u", sh_alf_cc_cb_aps_id);
        }

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_alf_cc_cr_enabled_flag: %u",
                sh_alf_cc_cr_enabled_flag);
        if (sh_alf_cc_cr_enabled_flag) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "sh_alf_cc_cr_aps_id: %u", sh_alf_cc_cr_aps_id);
        }
      }
    }
  }
  if (ph->ph_lmcs_enabled_flag && !sh_picture_header_in_slice_header_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_lmcs_used_flag: %u", sh_lmcs_used_flag);
  }
  if (ph->ph_explicit_scaling_list_enabled_flag &&
      !sh_picture_header_in_slice_header_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_explicit_scaling_list_used_flag: %u",
            sh_explicit_scaling_list_used_flag);
  }
  if (!pps->pps_rpl_info_in_ph_flag &&
      ((nal_unit_type != IDR_W_RADL && nal_unit_type != IDR_N_LP) ||
       sps->sps_idr_rpl_present_flag)) {
    if (ref_pic_lists) {
      fdump_indent_level(outfp, indent_level);
      ref_pic_lists->fdump(outfp, indent_level);
    }
  }
  if ((sh_slice_type != SliceType_I && NumRefEntries[0] > 1) ||
      (sh_slice_type == SliceType_B && NumRefEntries[1] > 1)) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_num_ref_idx_active_override_flag: %u",
            sh_num_ref_idx_active_override_flag);
    if (sh_num_ref_idx_active_override_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_num_ref_idx_active_minus1 {");
      for (const uint32_t& v : sh_num_ref_idx_active_minus1) {
        fprintf(outfp, " %u", v);
      }
      fprintf(outfp, " }");
    }
  }
  if (sh_slice_type != SliceType_I) {
    if (pps->pps_cabac_init_present_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_cabac_init_flag: %u", sh_cabac_init_flag);
    }
    if (ph->ph_temporal_mvp_enabled_flag && !pps->pps_rpl_info_in_ph_flag) {
      if (sh_slice_type == SliceType_B) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_collocated_from_l0_flag: %u",
                sh_collocated_from_l0_flag);
      }
      if ((sh_collocated_from_l0_flag && NumRefIdxActive[0] > 1) ||
          (!sh_collocated_from_l0_flag && NumRefIdxActive[1] > 1)) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_collocated_ref_idx: %u", sh_collocated_ref_idx);
      }
    }
    if (!pps->pps_wp_info_in_ph_flag &&
        ((pps->pps_weighted_pred_flag && sh_slice_type == SliceType_P) ||
         (pps->pps_weighted_bipred_flag && sh_slice_type == SliceType_B))) {
      if (pred_weight_table) {
        fdump_indent_level(outfp, indent_level);
        pred_weight_table->fdump(outfp, indent_level);
      }
    }
  }
  if (!pps->pps_qp_delta_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_qp_delta: %i", sh_qp_delta);
  }
  if (pps->pps_slice_chroma_qp_offsets_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_cb_qp_offset: %i", sh_cb_qp_offset);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_cr_qp_offset: %i", sh_cr_qp_offset);
    if (sps->sps_joint_cbcr_enabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_joint_cbcr_qp_offset: %i", sh_joint_cbcr_qp_offset);
    }
  }
  if (pps->pps_cu_chroma_qp_offset_list_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_cu_chroma_qp_offset_enabled_flag: %u",
            sh_cu_chroma_qp_offset_enabled_flag);
  }
  if (sps->sps_sao_enabled_flag && !pps->pps_sao_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_sao_luma_used_flag: %u", sh_sao_luma_used_flag);
    if (sps->sps_chroma_format_idc != 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_sao_chroma_used_flag: %u", sh_sao_chroma_used_flag);
    }
  }
  if (pps->pps_deblocking_filter_override_enabled_flag &&
      !pps->pps_dbf_info_in_ph_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_deblocking_params_present_flag: %u",
            sh_deblocking_params_present_flag);
  }
  if (sh_deblocking_params_present_flag) {
    if (!pps->pps_deblocking_filter_disabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_deblocking_filter_disabled_flag: %u",
              sh_deblocking_filter_disabled_flag);
    }
    if (!sh_deblocking_filter_disabled_flag) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_luma_beta_offset_div2: %i", sh_luma_beta_offset_div2);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "sh_luma_tc_offset_div2: %i", sh_luma_tc_offset_div2);
      if (pps->pps_chroma_tool_offsets_present_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_cb_beta_offset_div2: %i", sh_cb_beta_offset_div2);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_cb_tc_offset_div2: %i", sh_cb_tc_offset_div2);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_cr_beta_offset_div2: %i", sh_cr_beta_offset_div2);

        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "sh_cr_tc_offset_div2: %i", sh_cr_tc_offset_div2);
      }
    }
  }
  if (sps->sps_dep_quant_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_dep_quant_used_flag: %u", sh_dep_quant_used_flag);
  }
  if (sps->sps_sign_data_hiding_enabled_flag && !sh_dep_quant_used_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_sign_data_hiding_used_flag: %u",
            sh_sign_data_hiding_used_flag);
  }
  if (sps->sps_transform_skip_enabled_flag && !sh_dep_quant_used_flag &&
      !sh_sign_data_hiding_used_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_ts_residual_coding_disabled_flag: %u",
            sh_ts_residual_coding_disabled_flag);
  }
  if (!sh_ts_residual_coding_disabled_flag && sps->sps_range_extension &&
      sps->sps_range_extension
          ->sps_ts_residual_coding_rice_present_in_sh_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_ts_residual_coding_rice_idx_minus1: %u",
            sh_ts_residual_coding_rice_idx_minus1);
  }
  if (sps->sps_range_extension &&
      sps->sps_range_extension->sps_reverse_last_sig_coeff_enabled_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_reverse_last_sig_coeff_flag: %u",
            sh_reverse_last_sig_coeff_flag);
  }
  if (pps->pps_slice_header_extension_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_slice_header_extension_length: %u",
            sh_slice_header_extension_length);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_slice_header_extension_data_byte {");
    for (const uint32_t& v : sh_slice_header_extension_data_byte) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }
  if (NumEntryPoints > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_entry_offset_len_minus1: %u",
            sh_entry_offset_len_minus1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "sh_entry_point_offset_minus1 {");
    for (const uint32_t& v : sh_entry_point_offset_minus1) {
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
