option(H266NAL_SMALL_FOOTPRINT "small footprint build" OFF)

if(H266NAL_SMALL_FOOTPRINT)
  message(STATUS "src: small footprint selected")
  add_compile_definitions(SMALL_FOOTPRINT)
else()
  message(STATUS "src: normal footprint selected")
  add_compile_definitions(FDUMP_DEFINE)
  add_compile_definitions(RTP_DEFINE)
  add_compile_definitions(FPRINT_ERRORS)
endif()

add_library(h266nal
    rtc_common.cc
    h266_common.cc
    h266_utils.cc
    h266_nal_unit_header_parser.cc
    h266_general_constraints_info_parser.cc
    h266_profile_tier_level_parser.cc
    h266_dpb_parameters_parser.cc
    h266_general_timing_hrd_parameters_parser.cc
    h266_sublayer_hrd_parameters_parser.cc
    h266_ols_timing_hrd_parameters_parser.cc
    h266_dci_parser.cc
    h266_opi_parser.cc
    h266_vps_parser.cc
    h266_ref_pic_list_struct_parser.cc
    h266_vui_parameters_parser.cc
    h266_vui_payload_parser.cc
    h266_sps_range_extension_parser.cc
    h266_sps_parser.cc
    h266_pps_parser.cc
    h266_alf_data_parser.cc
    h266_lmcs_data_parser.cc
    h266_scaling_list_data_parser.cc
    h266_aps_parser.cc
    h266_bitstream_parser_state.cc
    h266_pred_weight_table_parser.cc
    h266_ref_pic_lists_parser.cc
    h266_picture_header_parser.cc
    h266_slice_header_parser.cc
    h266_slice_layer_parser.cc
    h266_aud_parser.cc
    h266_sei_parser.cc
    h266_nal_unit_payload_parser.cc
    h266_nal_unit_parser.cc
    h266_configuration_box_parser.cc
    h266_bitstream_parser.cc
)

if(NOT H266NAL_SMALL_FOOTPRINT)
  target_sources(h266nal PRIVATE
      h266_rtp_single_parser.cc
      h266_rtp_ap_parser.cc
      h266_rtp_fu_parser.cc
      h266_rtp_parser.cc
  )
endif()

target_include_directories(h266nal PUBLIC ../include)
if (WIN32)
  target_link_libraries(h266nal PUBLIC wsock32 ws2_32)
endif()

# https://cmake.org/cmake/help/latest/guide/tutorial/index.html#adding-a-version-number-and-configured-header-file
configure_file(config.h.in config.h)

# this allows the 'config.h' file to be used throughout the program
target_include_directories(h266nal PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")
