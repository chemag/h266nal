include_directories(PUBLIC ../include)

include_directories(PUBLIC ../src)

# MacOS requirements
include_directories(PUBLIC /usr/local/include)
link_directories(/usr/local/lib)

if(H266NAL_SMALL_FOOTPRINT)
  add_compile_definitions(SMALL_FOOTPRINT)
else()
  add_compile_definitions(FDUMP_DEFINE)
  add_compile_definitions(RTP_DEFINE)
  add_compile_definitions(FPRINT_ERRORS)
endif()

# the sanitizer and coverage flags come from the top-level CMakeLists.txt,
# so that the library gets instrumented too; all that is left here is
# linking the fuzzers against libFuzzer itself
add_link_options(-fsanitize=fuzzer)

function(add_fuzzer TARGET)
  if(NOT WIN32)
    add_executable(${TARGET} ${TARGET}.cc)
    target_link_libraries(${TARGET} PUBLIC h266nal)
  endif()
endfunction()

# Hand-written, not produced by converter.py. See the comment in the source.
add_fuzzer(h266_common__unescape_rbsp_fuzzer)

add_fuzzer(h266_nal_unit_header_parser_fuzzer)
add_fuzzer(h266_general_constraints_info_parser_fuzzer)
add_fuzzer(h266_profile_tier_level_parser_fuzzer)
add_fuzzer(h266_dpb_parameters_parser_fuzzer)
add_fuzzer(h266_general_timing_hrd_parameters_parser_fuzzer)
add_fuzzer(h266_sublayer_hrd_parameters_parser_fuzzer)
add_fuzzer(h266_ols_timing_hrd_parameters_parser_fuzzer)
add_fuzzer(h266_dci_parser_fuzzer)
add_fuzzer(h266_opi_parser_fuzzer)
add_fuzzer(h266_vps_parser_fuzzer)
add_fuzzer(h266_ref_pic_list_struct_parser_fuzzer)
add_fuzzer(h266_vui_parameters_parser_fuzzer)
add_fuzzer(h266_vui_payload_parser_fuzzer)
add_fuzzer(h266_sps_range_extension_parser_fuzzer)
add_fuzzer(h266_sps_parser_fuzzer)
add_fuzzer(h266_pps_parser_fuzzer)
add_fuzzer(h266_alf_data_parser_fuzzer)
add_fuzzer(h266_lmcs_data_parser_fuzzer)
add_fuzzer(h266_scaling_list_data_parser_fuzzer)
add_fuzzer(h266_aps_parser_fuzzer)
add_fuzzer(h266_bitstream_parser_state_fuzzer)
add_fuzzer(h266_pred_weight_table_parser_fuzzer)
add_fuzzer(h266_ref_pic_lists_parser_fuzzer)
add_fuzzer(h266_picture_header_parser_fuzzer)
add_fuzzer(h266_slice_header_parser_fuzzer)
add_fuzzer(h266_slice_layer_parser_fuzzer)
add_fuzzer(h266_aud_parser_fuzzer)
add_fuzzer(h266_sei_parser_fuzzer)
add_fuzzer(h266_nal_unit_parser_fuzzer)
add_fuzzer(h266_configuration_box_parser_fuzzer)
add_fuzzer(h266_bitstream_parser_fuzzer)

if(NOT H266NAL_SMALL_FOOTPRINT)
  add_fuzzer(h266_rtp_single_parser_fuzzer)
  add_fuzzer(h266_rtp_ap_parser_fuzzer)
  add_fuzzer(h266_rtp_fu_parser_fuzzer)
  add_fuzzer(h266_rtp_parser_fuzzer)
endif()
