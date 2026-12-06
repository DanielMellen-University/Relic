# A project outside the Relic tree that uses it the way a submodule would:
#   cmake -S tests/consumer -B build-consumer && cmake --build build-consumer
# CI builds this to check relic_add_program from a consuming project.
cmake_minimum_required(VERSION 3.16)
project(relic_consumer LANGUAGES C)
get_filename_component(relic_dir ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
add_subdirectory(${relic_dir} relic)
relic_add_program(hello hello.relic INSTALL)
enable_testing()
add_test(NAME hello COMMAND hello)
set_tests_properties(hello PROPERTIES PASS_REGULAR_EXPRESSION "^hello from a consuming project\nHELLO\n$")

relic_add_program(consumer_report reports/main.relic
  INSTALL_DESTINATION tools INSTALL_COMPONENT reporting
  EXPLICIT_MODULES DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shared/banner.relic")
add_test(NAME consumer_report COMMAND consumer_report "two words" --flag)
set_tests_properties(consumer_report PROPERTIES
  PASS_REGULAR_EXPRESSION "^\\{\"tool\":\"consumer report\",\"args\":\\[\"two words\",\"--flag\"\\]\\}\n$")

include(GNUInstallDirs)
add_test(NAME consumer_install
  COMMAND "${CMAKE_COMMAND}" "-DBUILD=${CMAKE_CURRENT_BINARY_DIR}"
    "-DCONFIG=$<CONFIG>" "-DHELLO=${CMAKE_INSTALL_BINDIR}/$<TARGET_FILE_NAME:hello>"
    "-DREPORT=tools/$<TARGET_FILE_NAME:consumer_report>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_install.cmake")

set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated.relic")
add_custom_command(OUTPUT "${generated}"
  COMMAND "${CMAKE_COMMAND}" -E copy
    "${CMAKE_CURRENT_SOURCE_DIR}/generated.relic.in" "${generated}"
  DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/generated.relic.in"
  VERBATIM)
set(version "${CMAKE_CURRENT_BINARY_DIR}/version.relic")
set(version_seed "${CMAKE_CURRENT_BINARY_DIR}/version.relic.in")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/version.relic.in" "${version_seed}" COPYONLY)
add_custom_command(OUTPUT "${version}"
  COMMAND "${CMAKE_COMMAND}" -E copy "${version_seed}" "${version}"
  DEPENDS "${version_seed}"
  VERBATIM)
relic_add_program(consumer_generated "${generated}" EXPLICIT_MODULES DEPENDS "${version}")
add_test(NAME consumer_generated COMMAND consumer_generated)
set_tests_properties(consumer_generated PROPERTIES
  PASS_REGULAR_EXPRESSION "^hello from a generated module\n$")

add_test(NAME consumer_invalid_options
  COMMAND "${CMAKE_COMMAND}" "-DRELIC=${relic_dir}"
    "-DBUILD=${CMAKE_CURRENT_BINARY_DIR}/invalid-options"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_options.cmake")

add_test(NAME consumer_dependency_rebuild
  COMMAND "${CMAKE_COMMAND}" "-DBUILD=${CMAKE_CURRENT_BINARY_DIR}"
    "-DCONFIG=$<CONFIG>" "-DSEED=${version_seed}"
    "-DSEED_TEMPLATE=${CMAKE_CURRENT_SOURCE_DIR}/version.relic.in"
    "-DAPP=$<TARGET_FILE:consumer_generated>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_rebuild.cmake")
set_tests_properties(consumer_dependency_rebuild PROPERTIES RUN_SERIAL TRUE)
