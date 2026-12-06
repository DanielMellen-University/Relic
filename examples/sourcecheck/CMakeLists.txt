cmake_minimum_required(VERSION 3.16)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  project(sourcecheck LANGUAGES C)
  enable_testing()
  add_subdirectory(../.. relic)
endif()

get_filename_component(selfhost "../../selfhost" ABSOLUTE)
relic_add_program(sourcecheck main.relic
  DEPENDS "${selfhost}/analysis/checker.relic" "${selfhost}/lexer.relic"
    "${selfhost}/parser.relic" "${selfhost}/interp.relic" "${selfhost}/tokens_fmt.relic")
add_test(NAME sourcecheck_cli
  COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:sourcecheck>"
    "-DTMP=${CMAKE_CURRENT_BINARY_DIR}/checks" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check.cmake")
