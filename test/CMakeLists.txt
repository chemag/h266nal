find_package(GTest REQUIRED)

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

function(add_h266nal_test TARGET)
  add_executable(${TARGET} ${TARGET}.cc)
  add_test(${TARGET} ${TARGET})
  target_link_libraries(${TARGET} PUBLIC h266nal)
  target_link_libraries(${TARGET} PUBLIC GTest::gtest GTest::gtest_main)
endfunction()

add_h266nal_test(h266_common_unittest)
add_h266nal_test(h266_nal_unit_header_parser_unittest)
add_h266nal_test(h266_general_constraints_info_parser_unittest)
add_h266nal_test(h266_profile_tier_level_parser_unittest)
add_h266nal_test(h266_dpb_parameters_parser_unittest)
add_h266nal_test(h266_general_timing_hrd_parameters_parser_unittest)
add_h266nal_test(h266_sublayer_hrd_parameters_parser_unittest)
add_h266nal_test(h266_ols_timing_hrd_parameters_parser_unittest)
add_h266nal_test(h266_dci_parser_unittest)
add_h266nal_test(h266_opi_parser_unittest)
add_h266nal_test(h266_vps_parser_unittest)
