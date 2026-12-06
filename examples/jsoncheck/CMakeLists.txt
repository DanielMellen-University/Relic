cmake_minimum_required(VERSION 3.16)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  project(jsoncheck LANGUAGES C)
  enable_testing()
  add_subdirectory(../.. relic)
endif()

relic_add_program(jsoncheck main.relic)
add_test(NAME jsoncheck_cli
  COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:jsoncheck>
    -DTMP=${CMAKE_CURRENT_BINARY_DIR}/checks
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check.cmake)
