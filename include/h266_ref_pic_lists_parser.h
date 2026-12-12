/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_ref_pic_list_struct_parser.h"
#include "h266_sps_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a ref_pic_lists() (Section 7.3.9) from an H266 NALU.
class H266RefPicListsParser {
 public:
  // The parsed state of the ref_pic_lists().
  struct RefPicListsState {
    RefPicListsState() = default;
    ~RefPicListsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    RefPicListsState(const RefPicListsState&) = delete;
    RefPicListsState(RefPicListsState&&) = delete;
    RefPicListsState& operator=(const RefPicListsState&) = delete;
    RefPicListsState& operator=(RefPicListsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t pps_rpl1_idx_present_flag = 0;

    // contents
    std::vector<uint32_t> rpl_sps_flag;
    std::vector<uint32_t> rpl_idx;
    std::vector<std::unique_ptr<
        struct H266RefPicListStructParser::RefPicListStructState>>
        ref_pic_list_struct;
    std::vector<std::vector<uint32_t>> poc_lsb_lt;
    std::vector<std::vector<uint32_t>> delta_poc_msb_cycle_present_flag;
    std::vector<std::vector<uint32_t>> delta_poc_msb_cycle_lt;

    // derived values
    std::vector<uint32_t> RplSpsFlag;
    std::vector<uint32_t> RplIdx;
    std::vector<uint32_t> RplsIdx;
    std::vector<uint32_t> NumRefEntries;
    std::vector<uint32_t> NumLtrpEntries;
  };

  // Unpack RBSP and parse ref_pic_lists state from the supplied buffer.
  static std::unique_ptr<RefPicListsState> ParseRefPicLists(
      const uint8_t* data, size_t length, uint32_t pps_rpl1_idx_present_flag,
      const struct H266SpsParser::SpsState* sps) noexcept;
  static std::unique_ptr<RefPicListsState> ParseRefPicLists(
      BitBuffer* bit_buffer, uint32_t pps_rpl1_idx_present_flag,
      const struct H266SpsParser::SpsState* sps) noexcept;
};

}  // namespace h266nal
