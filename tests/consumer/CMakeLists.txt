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
