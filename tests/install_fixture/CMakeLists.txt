# A project outside the Relic tree that uses an installed Relic package:
#   cmake --install build --prefix <prefix>
#   cmake -S <copy of this folder> -B <build> -DCMAKE_PREFIX_PATH=<prefix>
# Relic's cmake_install_fixture test copies this folder to a scratch
# directory, installs Relic, and builds, installs and rebuilds these programs.
cmake_minimum_required(VERSION 3.16)
project(relic_install_fixture LANGUAGES C)

find_package(Relic 1.0 CONFIG REQUIRED)

# The package must bring everything relic_add_program needs, with no help
# from the Relic source tree: both imported targets, the std/ folder the
# installed compiler reads, the runtime header, and a real version.
foreach(target Relic::relicc Relic::relic_rt)
  if(NOT TARGET ${target})
    message(FATAL_ERROR "installed Relic package is missing target ${target}")
  endif()
endforeach()
if(NOT COMMAND relic_add_program)
  message(FATAL_ERROR "installed Relic package does not define relic_add_program")
endif()
if(NOT EXISTS "${Relic_STD_DIR}/strings.relic")
  message(FATAL_ERROR "Relic_STD_DIR does not hold the installed std/: ${Relic_STD_DIR}")
endif()
if(NOT EXISTS "${Relic_INCLUDE_DIR}/relic.h")
  message(FATAL_ERROR "Relic_INCLUDE_DIR does not hold relic.h: ${Relic_INCLUDE_DIR}")
endif()
if(NOT Relic_VERSION MATCHES "^1\.")
  message(FATAL_ERROR "unexpected Relic_VERSION from the package: ${Relic_VERSION}")
endif()
message(STATUS "fixture found Relic ${Relic_VERSION} with std/ at ${Relic_STD_DIR}")

relic_add_program(fixture_hello hello.relic INSTALL)

relic_add_program(fixture_stats stats.relic INSTALL)

relic_add_program(fixture_greet greet.relic INSTALL)

relic_add_program(fixture_report report.relic INSTALL INSTALL_DESTINATION tools)

relic_add_program(fixture_json json.relic INSTALL)

# An entry point in a subfolder, importing a module from its parent folder.
relic_add_program(fixture_nested src/nested.relic INSTALL
  DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/lib/greeting.relic")

# A generated entry point in the build folder, copied by a custom command.
set(fixture_generated_src "${CMAKE_CURRENT_BINARY_DIR}/generated.relic")
add_custom_command(OUTPUT "${fixture_generated_src}"
  COMMAND "${CMAKE_COMMAND}" -E copy
    "${CMAKE_CURRENT_SOURCE_DIR}/generated.relic.in" "${fixture_generated_src}"
  DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/generated.relic.in"
  VERBATIM)
relic_add_program(fixture_generated "${fixture_generated_src}" INSTALL EXPLICIT_MODULES)

relic_add_program(fixture_tool tool.relic
  INSTALL_DESTINATION tools INSTALL_COMPONENT fixture-tools)

relic_add_program(fixture_graphics graphics.relic INSTALL GRAPHICS)

enable_testing()
add_subdirectory(sub)
add_test(NAME fixture_hello COMMAND fixture_hello)
set_tests_properties(fixture_hello PROPERTIES
  PASS_REGULAR_EXPRESSION "^hello from an installed Relic\nHELLO\n$")
add_test(NAME fixture_stats COMMAND fixture_stats)
set_tests_properties(fixture_stats PROPERTIES
  PASS_REGULAR_EXPRESSION "^count 6\ntotal 108\nmax 42\n$")
add_test(NAME fixture_greet COMMAND fixture_greet)
set_tests_properties(fixture_greet PROPERTIES
  PASS_REGULAR_EXPRESSION "^hello Ada from the shared module\nhello Linus from the shared module\n$")
add_test(NAME fixture_report COMMAND fixture_report Ada "Bob Ray")
set_tests_properties(fixture_report PROPERTIES
  PASS_REGULAR_EXPRESSION "^count 2\nhello Ada from the shared module [|] hello Bob Ray from the shared module\n$")
add_test(NAME fixture_json COMMAND fixture_json)
set_tests_properties(fixture_json PROPERTIES
  PASS_REGULAR_EXPRESSION "^fixture\n[[]\"cmake\",\"install\"[]]\nAda 3\n$")
add_test(NAME fixture_nested COMMAND fixture_nested)
set_tests_properties(fixture_nested PROPERTIES
  PASS_REGULAR_EXPRESSION "^HELLO NESTED FROM THE SHARED MODULE\n$")
add_test(NAME fixture_generated COMMAND fixture_generated)
set_tests_properties(fixture_generated PROPERTIES
  PASS_REGULAR_EXPRESSION "^generated entry point\n$")
add_test(NAME fixture_tool COMMAND fixture_tool one two)
set_tests_properties(fixture_tool PROPERTIES
  PASS_REGULAR_EXPRESSION "^fixture tool 2\n$")
add_test(NAME fixture_graphics COMMAND fixture_graphics)
set_tests_properties(fixture_graphics PROPERTIES
  PASS_REGULAR_EXPRESSION "^false\nbool\n$")
