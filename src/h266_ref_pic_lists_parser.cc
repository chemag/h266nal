/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "h266_ref_pic_lists_parser.h"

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

// Unpack RBSP and parse ref_pic_lists state from the supplied buffer.
std::unique_ptr<H266RefPicListsParser::RefPicListsState>
H266RefPicListsParser::ParseRefPicLists(
    const uint8_t* data, size_t length, uint32_t pps_rpl1_idx_present_flag,
    const struct H266SpsParser::SpsState* sps) noexcept {
  std::vector<uint8_t> unpacked_buffer = UnescapeRbsp(data, length);
  BitBuffer bit_buffer(unpacked_buffer.data(), unpacked_buffer.size());
  return ParseRefPicLists(&bit_buffer, pps_rpl1_idx_present_flag, sps);
}

std::unique_ptr<H266RefPicListsParser::RefPicListsState>
H266RefPicListsParser::ParseRefPicLists(
    BitBuffer* bit_buffer, uint32_t pps_rpl1_idx_present_flag,
    const struct H266SpsParser::SpsState* sps) noexcept {
  uint32_t bits_tmp;
  uint32_t golomb_tmp;

  // H266 ref_pic_lists() parser.
  // Section 7.3.9 ("Reference picture lists syntax") of the H.266
  // standard for a complete description.
  auto ref_pic_lists = std::make_unique<RefPicListsState>();

  // store input values
  ref_pic_lists->pps_rpl1_idx_present_flag = pps_rpl1_idx_present_flag;
  // rpl_sps_flag[], rpl_idx[], and ref_pic_list_struct[] keep the coded
  // order. poc_lsb_lt[][], delta_poc_msb_cycle_present_flag[][], and
  // delta_poc_msb_cycle_lt[][] have one row per list. The RplSpsFlag[],
  // RplIdx[], and RplsIdx[] derived values have both lists, with the inferred
  // values, and NumRefEntries[ i ] and NumLtrpEntries[ i ] are
  // num_ref_entries[ i ][ RplsIdx[ i ] ] and NumLtrpEntries[ i ][ RplsIdx[ i ]
  // ].
  if (sps == nullptr) {
    return nullptr;
  }
  ref_pic_lists->RplSpsFlag.assign(2, 0);
  ref_pic_lists->RplIdx.assign(2, 0);
  ref_pic_lists->RplsIdx.assign(2, 0);
  ref_pic_lists->NumRefEntries.assign(2, 0);
  ref_pic_lists->NumLtrpEntries.assign(2, 0);
  for (uint32_t i = 0; i < 2; i++) {
    ref_pic_lists->poc_lsb_lt.emplace_back();
    ref_pic_lists->delta_poc_msb_cycle_present_flag.emplace_back();
    ref_pic_lists->delta_poc_msb_cycle_lt.emplace_back();
    const uint32_t sps_num_ref_pic_lists = sps->getNumRefPicLists(i);

    // rpl_sps_flag[ 1 ] is inferred to be rpl_sps_flag[ 0 ] when
    // pps_rpl1_idx_present_flag is 0 (Section 7.4.10)
    if (sps_num_ref_pic_lists > 0 && i == 1 &&
        !ref_pic_lists->pps_rpl1_idx_present_flag) {
      ref_pic_lists->RplSpsFlag[1] = ref_pic_lists->RplSpsFlag[0];
    }
    if (sps_num_ref_pic_lists > 0 &&
        (i == 0 || (i == 1 && ref_pic_lists->pps_rpl1_idx_present_flag))) {
      // rpl_sps_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      ref_pic_lists->rpl_sps_flag.push_back(bits_tmp);
      ref_pic_lists->RplSpsFlag[i] = ref_pic_lists->rpl_sps_flag.back();
    }
    if (ref_pic_lists->RplSpsFlag[i]) {
      // rpl_idx[ 1 ] is inferred to be rpl_idx[ 0 ] when
      // pps_rpl1_idx_present_flag is 0 (Section 7.4.10)
      if (i == 1 && !ref_pic_lists->pps_rpl1_idx_present_flag &&
          sps_num_ref_pic_lists > 1) {
        ref_pic_lists->RplIdx[1] = ref_pic_lists->RplIdx[0];
      }
      if (sps_num_ref_pic_lists > 1 &&
          (i == 0 || (i == 1 && ref_pic_lists->pps_rpl1_idx_present_flag))) {
        // rpl_idx  u(ceil_log2(sps_num_ref_pic_lists))
        if (!bit_buffer->ReadBits(ceil_log2(sps_num_ref_pic_lists), bits_tmp)) {
          return nullptr;
        }
        if (bits_tmp > (sps_num_ref_pic_lists - 1)) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid rpl_idx: %" PRIu32 " not in range [%" PRIu32
                  ", %" PRIu32 "]\n",
                  bits_tmp, 0,
                  static_cast<uint32_t>(sps_num_ref_pic_lists - 1));
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        ref_pic_lists->rpl_idx.push_back(bits_tmp);
        ref_pic_lists->RplIdx[i] = ref_pic_lists->rpl_idx.back();
      }
    } else {
      // ref_pic_list_struct()
      {
        auto ref_pic_list_struct_tmp =
            H266RefPicListStructParser::ParseRefPicListStruct(
                bit_buffer, i, sps_num_ref_pic_lists, sps_num_ref_pic_lists,
                sps->sps_long_term_ref_pics_flag,
                sps->sps_inter_layer_prediction_enabled_flag,
                sps->sps_weighted_pred_flag, sps->sps_weighted_bipred_flag,
                sps->sps_log2_max_pic_order_cnt_lsb_minus4);
        if (ref_pic_list_struct_tmp == nullptr) {
          return nullptr;
        }
        ref_pic_lists->ref_pic_list_struct.push_back(
            std::move(ref_pic_list_struct_tmp));
      }
    }

    // Equation 146
    ref_pic_lists->RplsIdx[i] = ref_pic_lists->RplSpsFlag[i]
                                    ? ref_pic_lists->RplIdx[i]
                                    : sps_num_ref_pic_lists;
    const struct H266RefPicListStructParser::RefPicListStructState* rpls =
        ref_pic_lists->RplSpsFlag[i]
            ? sps->getRefPicListStruct(i, ref_pic_lists->RplsIdx[i])
            : ref_pic_lists->ref_pic_list_struct.back().get();
    if (rpls == nullptr) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "error: invalid ref_pic_list_struct index: %" PRIu32 "\n",
              ref_pic_lists->RplsIdx[i]);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    ref_pic_lists->NumRefEntries[i] = rpls->num_ref_entries;
    ref_pic_lists->NumLtrpEntries[i] = rpls->NumLtrpEntries;
    for (uint32_t j = 0; j < rpls->NumLtrpEntries; j++) {
      if (rpls->ltrp_in_header_flag) {
        // poc_lsb_lt  u(sps->sps_log2_max_pic_order_cnt_lsb_minus4 + 4)
        if (!bit_buffer->ReadBits(
                sps->sps_log2_max_pic_order_cnt_lsb_minus4 + 4, bits_tmp)) {
          return nullptr;
        }
        ref_pic_lists->poc_lsb_lt.back().push_back(bits_tmp);
      }

      // delta_poc_msb_cycle_present_flag  u(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return nullptr;
      }
      ref_pic_lists->delta_poc_msb_cycle_present_flag.back().push_back(
          bits_tmp);
      if (ref_pic_lists->delta_poc_msb_cycle_present_flag.back().back()) {
        // delta_poc_msb_cycle_lt  ue(v)
        if (!bit_buffer->ReadExponentialGolomb(golomb_tmp)) {
          return nullptr;
        }
        ref_pic_lists->delta_poc_msb_cycle_lt.back().push_back(golomb_tmp);
      }
    }
  }

  return ref_pic_lists;
}

#ifdef FDUMP_DEFINE
void H266RefPicListsParser::RefPicListsState::fdump(FILE* outfp,
                                                    int indent_level) const {
  fprintf(outfp, "ref_pic_lists {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "rpl_sps_flag {");
  for (const uint32_t& v : rpl_sps_flag) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "rpl_idx {");
  for (const uint32_t& v : rpl_idx) {
    fprintf(outfp, " %u", v);
  }
  fprintf(outfp, " }");

  for (const auto& v : ref_pic_list_struct) {
    fdump_indent_level(outfp, indent_level);
    v->fdump(outfp, indent_level);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "poc_lsb_lt {");
  for (const std::vector<uint32_t>& vv : poc_lsb_lt) {
    fprintf(outfp, " {");
    for (const uint32_t& v : vv) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_poc_msb_cycle_present_flag {");
  for (const std::vector<uint32_t>& vv : delta_poc_msb_cycle_present_flag) {
    fprintf(outfp, " {");
    for (const uint32_t& v : vv) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_poc_msb_cycle_lt {");
  for (const std::vector<uint32_t>& vv : delta_poc_msb_cycle_lt) {
    fprintf(outfp, " {");
    for (const uint32_t& v : vv) {
      fprintf(outfp, " %u", v);
    }
    fprintf(outfp, " }");
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace h266nal
