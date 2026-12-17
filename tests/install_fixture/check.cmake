# Drives the installed-package fixture. Run by the cmake_install_fixture test:
#
#   cmake -DBUILD=<Relic build> -DCONFIG=<config> -DWORK=<scratch folder>
#     -P tests/install_fixture/check.cmake
#
# Installs Relic into a prefix, copies this folder outside the Relic tree,
# and configures the copy with find_package(Relic CONFIG). Later commits add
# the build, install, rebuild and relocation checks.
cmake_minimum_required(VERSION 3.16)

foreach(v BUILD WORK)
  if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
    message(FATAL_ERROR "check.cmake: -D${v}=... is required")
  endif()
endforeach()
get_filename_component(FIXTURE "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)

# Start from an empty scratch folder every run.
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE code
    OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT code EQUAL 0)
    string(REPLACE ";" " " shown "${ARGN}")
    message(FATAL_ERROR "command failed (exit ${code}): ${shown}\n${out}${err}")
  endif()
endfunction()

# 1. Install Relic.
set(prefix "${WORK}/prefix")
set(install_args --install "${BUILD}" --prefix "${prefix}")
if(NOT CONFIG STREQUAL "")
  list(APPEND install_args --config "${CONFIG}")
endif()
run("${CMAKE_COMMAND}" ${install_args})
if(NOT EXISTS "${prefix}/bin/relicc" AND NOT EXISTS "${prefix}/bin/relicc.exe")
  message(FATAL_ERROR "installed Relic is missing bin/relicc")
endif()
foreach(f lib/cmake/Relic/RelicConfig.cmake share/relic/std/strings.relic)
  if(NOT EXISTS "${prefix}/${f}")
    message(FATAL_ERROR "installed Relic is missing ${f}")
  endif()
endforeach()
message(STATUS "installed Relic in ${prefix}")

# 2. Copy the fixture outside the Relic tree and configure it against the prefix.
set(src "${WORK}/fixture src")
file(COPY "${FIXTURE}/" DESTINATION "${src}")
set(fixture_build "${WORK}/fixture build")
run("${CMAKE_COMMAND}" -S "${src}" -B "${fixture_build}"
  "-DCMAKE_PREFIX_PATH=${prefix}" "-DCMAKE_BUILD_TYPE=Release")
message(STATUS "configured the fixture against the installed Relic")

# 3. Build the four programs and run the fixture's own tests.
set(build_config "")
if(NOT CONFIG STREQUAL "")
  set(build_config --config "${CONFIG}")
endif()
run("${CMAKE_COMMAND}" --build "${fixture_build}" ${build_config})
set(ctest_args --test-dir "${fixture_build}" --output-on-failure)
if(NOT CONFIG STREQUAL "")
  list(APPEND ctest_args -C "${CONFIG}")
endif()
run("${CMAKE_CTEST_COMMAND}" ${ctest_args})
message(STATUS "built and ran the fixture programs")
