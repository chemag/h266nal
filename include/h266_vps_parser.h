/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "h266_common.h"
#include "h266_dpb_parameters_parser.h"
#include "h266_general_timing_hrd_parameters_parser.h"
#include "h266_ols_timing_hrd_parameters_parser.h"
#include "h266_profile_tier_level_parser.h"
#include "rtc_common.h"

namespace h266nal {

// A class for parsing out a video_parameter_set_rbsp() (Section 7.3.2.3) from
// an H266 NALU.
class H266VpsParser {
 public:
  // The parsed state of the video_parameter_set_rbsp().
  struct VpsState {
    VpsState() = default;
    ~VpsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    VpsState(const VpsState&) = delete;
    VpsState(VpsState&&) = delete;
    VpsState& operator=(const VpsState&) = delete;
    VpsState& operator=(VpsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t vps_video_parameter_set_id = 0;
    uint32_t vps_max_layers_minus1 = 0;
    uint32_t vps_max_sublayers_minus1 = 0;
    uint32_t vps_default_ptl_dpb_hrd_max_tid_flag = 1;
    uint32_t vps_all_independent_layers_flag = 1;
    std::vector<uint32_t> vps_layer_id;
    std::vector<uint32_t> vps_independent_layer_flag;
    std::vector<uint32_t> vps_max_tid_ref_present_flag;
    std::vector<std::vector<uint32_t>> vps_direct_ref_layer_flag;
    std::vector<std::vector<uint32_t>> vps_max_tid_il_ref_pics_plus1;
    uint32_t vps_each_layer_is_an_ols_flag = 1;
    uint32_t vps_ols_mode_idc = 0;
    uint32_t vps_num_output_layer_sets_minus2 = 0;
    std::vector<std::vector<uint32_t>> vps_ols_output_layer_flag;
    uint32_t vps_num_ptls_minus1 = 0;
    std::vector<uint32_t> vps_pt_present_flag;
    std::vector<uint32_t> vps_ptl_max_tid;
    std::vector<std::unique_ptr<
        struct H266ProfileTierLevelParser::ProfileTierLevelState>>
        profile_tier_level;
    std::vector<uint32_t> vps_ols_ptl_idx;
    uint32_t vps_num_dpb_params_minus1 = 0;
    uint32_t vps_sublayer_dpb_params_present_flag = 0;
    std::vector<uint32_t> vps_dpb_max_tid;
    std::vector<
        std::unique_ptr<struct H266DpbParametersParser::DpbParametersState>>
        dpb_parameters;
    std::vector<uint32_t> vps_ols_dpb_pic_width;
    std::vector<uint32_t> vps_ols_dpb_pic_height;
    std::vector<uint32_t> vps_ols_dpb_chroma_format;
    std::vector<uint32_t> vps_ols_dpb_bitdepth_minus8;
    std::vector<uint32_t> vps_ols_dpb_params_idx;
    uint32_t vps_timing_hrd_params_present_flag = 0;
    std::unique_ptr<struct H266GeneralTimingHrdParametersParser::
                        GeneralTimingHrdParametersState>
        general_timing_hrd_parameters;
    uint32_t vps_sublayer_cpb_params_present_flag = 0;
    uint32_t vps_num_ols_timing_hrd_params_minus1 = 0;
    std::vector<uint32_t> vps_hrd_max_tid;
    std::vector<std::unique_ptr<
        struct H266OlsTimingHrdParametersParser::OlsTimingHrdParametersState>>
        ols_timing_hrd_parameters;
    std::vector<uint32_t> vps_ols_timing_hrd_idx;
    uint32_t vps_extension_flag = 0;
    std::vector<uint32_t> vps_extension_data_flag;

    // derived values
    std::vector<uint32_t> VpsIndependentLayerFlag;
    std::vector<std::vector<uint32_t>> VpsDirectRefLayerFlag;
    std::vector<std::vector<uint32_t>> VpsMaxTidIlRefPicsPlus1;
    std::vector<uint32_t> VpsPtPresentFlag;
    std::vector<uint32_t> VpsPtlMaxTid;
    uint32_t TotalNumOlss = 0;
    std::vector<uint32_t> NumLayersInOls;
    uint32_t NumMultiLayerOlss = 0;
    uint32_t VpsNumDpbParams = 0;

    // Section 7.4.3.3: derive TotalNumOlss, NumLayersInOls[], and
    // NumMultiLayerOlss (Equations 28 to 33).
    void deriveOlsValues() noexcept;
  };

  // Unpack RBSP and parse vps state from the supplied buffer.
  static std::shared_ptr<VpsState> ParseVps(const uint8_t* data,
                                            size_t length) noexcept;
  static std::shared_ptr<VpsState> ParseVps(BitBuffer* bit_buffer) noexcept;
};

}  // namespace h266nal
