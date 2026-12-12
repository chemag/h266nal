# add executable
#add_executable(main main.cc)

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

add_executable(h266nal-bin h266nal.cc)
target_include_directories(h266nal-bin PUBLIC ../src)
target_link_libraries(h266nal-bin PUBLIC h266nal)
# rename executable using target properties
set_target_properties(h266nal-bin PROPERTIES OUTPUT_NAME h266nal)

# getopt port needed on windows
if(WIN32)
  target_include_directories(h266nal-bin PRIVATE ../ya_getopt)
  target_sources(h266nal-bin PRIVATE ../ya_getopt/ya_getopt.c)
endif()
