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
# The library folder can be lib, lib64 or lib/<arch>, so look for the
# package config instead of assuming a path.
file(GLOB_RECURSE configs RELATIVE "${prefix}" "${prefix}/*/RelicConfig.cmake")
if(NOT configs)
  message(FATAL_ERROR "installed Relic is missing RelicConfig.cmake")
endif()
if(NOT EXISTS "${prefix}/share/relic/std/strings.relic")
  message(FATAL_ERROR "installed Relic is missing share/relic/std/strings.relic")
endif()
# The whole package is there: compiler, runtime archive, header, every
# std module, and the four CMake package files side by side.
list(GET configs 0 config_rel)
get_filename_component(config_dir "${prefix}/${config_rel}" DIRECTORY)
foreach(f RelicConfig.cmake RelicConfigVersion.cmake RelicTargets.cmake
          Relic.cmake RelicCTarget.cmake)
  if(NOT EXISTS "${config_dir}/${f}")
    message(FATAL_ERROR "installed Relic package is missing ${f}")
  endif()
endforeach()
if(NOT EXISTS "${prefix}/include/relic/relic.h")
  message(FATAL_ERROR "installed Relic is missing include/relic/relic.h")
endif()
file(GLOB runtime_archives "${prefix}/lib*/*relic_rt.*" "${prefix}/lib*/*/*relic_rt.*")
if(NOT runtime_archives)
  message(FATAL_ERROR "installed Relic is missing the relic_rt archive")
endif()
file(GLOB installed_std "${prefix}/share/relic/std/*.relic")
list(LENGTH installed_std installed_std_count)
if(installed_std_count LESS 10)
  message(FATAL_ERROR "installed Relic std/ looks incomplete: ${installed_std_count} modules")
endif()
message(STATUS "installed Relic in ${prefix} (${installed_std_count} std modules)")

# The package files must not name the Relic source tree or the build
# folder: the install has to work after it is moved (checked again below)
# and on a machine with no Relic checkout at all.
get_filename_component(relic_source "${FIXTURE}/../.." ABSOLUTE)
foreach(f RelicConfig.cmake RelicConfigVersion.cmake RelicTargets.cmake
          Relic.cmake RelicCTarget.cmake)
  file(READ "${config_dir}/${f}" package_text)
  foreach(root "${relic_source}" "${BUILD}")
    string(REPLACE "\\" "/" root_slash "${root}")
    if(package_text MATCHES "${root_slash}")
      message(FATAL_ERROR "${f} names ${root_slash}; the package is not relocatable")
    endif()
  endforeach()
endforeach()
message(STATUS "the installed package files name no source or build folder")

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

# 4. Install the fixture programs and run them from the install folder.
# The runtime finds std/ at compile time only, so point RELIC_STD somewhere
# that does not exist to prove the installed programs need no std/ folder.
set(app_prefix "${WORK}/fixture install")
set(app_install --install "${fixture_build}" --prefix "${app_prefix}")
if(NOT CONFIG STREQUAL "")
  list(APPEND app_install --config "${CONFIG}")
endif()
run("${CMAKE_COMMAND}" ${app_install})

# run_app(<expected> <exe> [args...]): runs an installed program and compares stdout.
function(run_app expected exe)
  if(NOT EXISTS "${exe}")
    message(FATAL_ERROR "installed fixture program missing: ${exe}")
  endif()
  execute_process(COMMAND "${CMAKE_COMMAND}" -E env "RELIC_STD=${WORK}/no std"
    "${exe}" ${ARGN}
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
  string(REPLACE "\r\n" "\n" out "${out}")
  if(NOT code EQUAL 0 OR NOT out STREQUAL expected)
    message(FATAL_ERROR "${exe} printed unexpected output (exit ${code})\n${out}${err}")
  endif()
endfunction()

# Script mode has no project, so CMAKE_EXECUTABLE_SUFFIX is empty even on
# Windows, where the installed programs are fixture_hello.exe and friends.
if(CMAKE_HOST_WIN32)
  set(exe ".exe")
else()
  set(exe "")
endif()

# built_exe(<out> <build-dir> <name>): a multi-config generator (Visual
# Studio) puts the program in a per-config subfolder of the build dir.
function(built_exe out dir name)
  if(NOT CONFIG STREQUAL "" AND EXISTS "${dir}/${CONFIG}/${name}${exe}")
    set(${out} "${dir}/${CONFIG}/${name}${exe}" PARENT_SCOPE)
  else()
    set(${out} "${dir}/${name}${exe}" PARENT_SCOPE)
  endif()
endfunction()
run_app("hello from an installed Relic\nHELLO\n" "${app_prefix}/bin/fixture_hello${exe}")
run_app("count 6\ntotal 108\nmax 42\n" "${app_prefix}/bin/fixture_stats${exe}")
run_app("hello Ada from the shared module\nhello Linus from the shared module\n"
  "${app_prefix}/bin/fixture_greet${exe}")
run_app("count 2\nhello Ada from the shared module | hello Bob Ray from the shared module\n"
  "${app_prefix}/tools/fixture_report${exe}" Ada "Bob Ray")
run_app("fixture\n[\"cmake\",\"install\"]\nAda 3\n"
  "${app_prefix}/bin/fixture_json${exe}")
run_app("HELLO NESTED FROM THE SHARED MODULE\n"
  "${app_prefix}/bin/fixture_nested${exe}")
run_app("generated entry point\n"
  "${app_prefix}/bin/fixture_generated${exe}")
run_app("fixture tool 1\n" "${app_prefix}/tools/fixture_tool${exe}" one)
run_app("false\nbool\n" "${app_prefix}/bin/fixture_graphics${exe}")
run_app("hello from a subdirectory\n" "${app_prefix}/bin/fixture_sub${exe}")
message(STATUS "installed the fixture programs and ran them")

# The fixture-tools component installs on its own, without the others.
set(component_prefix "${WORK}/component install")
set(component_install --install "${fixture_build}" --prefix "${component_prefix}"
  --component fixture-tools)
if(NOT CONFIG STREQUAL "")
  list(APPEND component_install --config "${CONFIG}")
endif()
run("${CMAKE_COMMAND}" ${component_install})
run_app("fixture tool 0\n" "${component_prefix}/tools/fixture_tool${exe}")
if(EXISTS "${component_prefix}/bin/fixture_hello${exe}")
  message(FATAL_ERROR "component install also installed fixture_hello")
endif()
message(STATUS "the fixture-tools component installs on its own")

# A DESTDIR staged install lands under the staging folder, prefix and
# all, the way a packager would stage the fixture programs. (CMake does
# not stage with DESTDIR the same way on Windows, so skip it there.)
if(NOT CMAKE_HOST_WIN32)
  set(destdir "${WORK}/destdir")
  set(destdir_install --install "${fixture_build}" --prefix "/opt/fixture")
  if(NOT CONFIG STREQUAL "")
    list(APPEND destdir_install --config "${CONFIG}")
  endif()
  run("${CMAKE_COMMAND}" -E env "DESTDIR=${destdir}"
    "${CMAKE_COMMAND}" ${destdir_install})
  run_app("hello from an installed Relic\nHELLO\n"
    "${destdir}/opt/fixture/bin/fixture_hello${exe}")
  message(STATUS "a DESTDIR staged install runs from the staging folder")
endif()

# 5. Edit the shared module: the two programs that use it must get new C and
# new output. The other two sit in the same folder, so relicc runs for them
# again too (it depends on every .relic file under the program's folder),
# but their C must not change.
function(stamp out path)
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "expected ${path}")
  endif()
  file(SHA256 "${path}" h)
  set(${out} "${h}" PARENT_SCOPE)
endfunction()

set(fb "${fixture_build}")
foreach(n hello stats greet report)
  stamp(before_c_${n} "${fb}/relic_programs/fixture_${n}.c")
endforeach()

set(shared "${src}/lib/greeting.relic")
file(READ "${shared}" shared_text)
string(REPLACE "from the shared module" "from the edited module" edited_text "${shared_text}")
if(edited_text STREQUAL shared_text)
  message(FATAL_ERROR "could not edit ${shared}")
endif()
# Make sure the edit gets a newer timestamp than the files built before it.
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)
file(WRITE "${shared}" "${edited_text}")

run("${CMAKE_COMMAND}" --build "${fixture_build}" ${build_config})

foreach(n greet report)
  stamp(after_c_${n} "${fb}/relic_programs/fixture_${n}.c")
  if(after_c_${n} STREQUAL before_c_${n})
    message(FATAL_ERROR "fixture_${n} uses lib/greeting but was not rebuilt after the edit")
  endif()
endforeach()
foreach(n hello stats)
  stamp(after_c_${n} "${fb}/relic_programs/fixture_${n}.c")
  if(NOT after_c_${n} STREQUAL before_c_${n})
    message(FATAL_ERROR "fixture_${n} does not use lib/greeting but was rebuilt after the edit")
  endif()
endforeach()
built_exe(greet_exe "${fb}" fixture_greet)
built_exe(report_exe "${fb}" fixture_report)
run_app("hello Ada from the edited module\nhello Linus from the edited module\n"
  "${greet_exe}")
run_app("count 2\nhello Ada from the edited module | hello Bob Ray from the edited module\n"
  "${report_exe}" Ada "Bob Ray")
message(STATUS "a shared module edit rebuilt the programs that use it")

# Editing an entry point itself rebuilds that program with new output.
set(hello_src "${src}/hello.relic")
file(READ "${hello_src}" hello_text)
string(REPLACE "hello from an installed Relic" "hello after an edit"
  hello_edited "${hello_text}")
if(hello_edited STREQUAL hello_text)
  message(FATAL_ERROR "could not edit ${hello_src}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)
file(WRITE "${hello_src}" "${hello_edited}")
run("${CMAKE_COMMAND}" --build "${fixture_build}" ${build_config}
  --target fixture_hello)
built_exe(hello_exe "${fb}" fixture_hello)
run_app("hello after an edit\nHELLO\n" "${hello_exe}")
file(WRITE "${hello_src}" "${hello_text}")
run("${CMAKE_COMMAND}" --build "${fixture_build}" ${build_config}
  --target fixture_hello)
run_app("hello from an installed Relic\nHELLO\n" "${hello_exe}")
message(STATUS "an entry point edit rebuilt its program")

# Put the original module back and rebuild, so a second run starts clean.
file(WRITE "${shared}" "${shared_text}")
run("${CMAKE_COMMAND}" --build "${fixture_build}" ${build_config})
built_exe(greet_exe "${fb}" fixture_greet)
run_app("hello Ada from the shared module\nhello Linus from the shared module\n"
  "${greet_exe}")

# A build with nothing changed leaves every generated C file alone, and
# deleting a generated C file brings it back on the next build.
foreach(n hello stats greet report json nested generated tool graphics)
  stamp(noop_before_${n} "${fb}/relic_programs/fixture_${n}.c")
endforeach()
run("${CMAKE_COMMAND}" --build "${fixture_build}" ${build_config})
foreach(n hello stats greet report json nested generated tool graphics)
  stamp(noop_after_${n} "${fb}/relic_programs/fixture_${n}.c")
  if(NOT noop_after_${n} STREQUAL noop_before_${n})
    message(FATAL_ERROR "a no-op build rewrote fixture_${n}.c")
  endif()
endforeach()
file(REMOVE "${fb}/relic_programs/fixture_stats.c")
run("${CMAKE_COMMAND}" --build "${fixture_build}" ${build_config}
  --target fixture_stats)
stamp(stats_regenerated "${fb}/relic_programs/fixture_stats.c")
if(NOT stats_regenerated STREQUAL noop_before_stats)
  message(FATAL_ERROR "regenerated fixture_stats.c differs from the original")
endif()
message(STATUS "a no-op build is quiet and a deleted C file regenerates")

# 6. Move the installed Relic somewhere else and build a fresh copy of the
# fixture against the moved prefix. The package must not depend on where it
# was installed, or on the Relic source tree.
set(moved "${WORK}/moved prefix")
file(RENAME "${prefix}" "${moved}")
set(src2 "${WORK}/relocated src")
file(COPY "${FIXTURE}/" DESTINATION "${src2}")
set(build2 "${WORK}/relocated build")
run("${CMAKE_COMMAND}" -S "${src2}" -B "${build2}"
  "-DCMAKE_PREFIX_PATH=${moved}" "-DCMAKE_BUILD_TYPE=Release")
run("${CMAKE_COMMAND}" --build "${build2}" ${build_config})
set(ctest2_args --test-dir "${build2}" --output-on-failure)
if(NOT CONFIG STREQUAL "")
  list(APPEND ctest2_args -C "${CONFIG}")
endif()
run("${CMAKE_CTEST_COMMAND}" ${ctest2_args})
built_exe(greet2_exe "${build2}" fixture_greet)
built_exe(stats2_exe "${build2}" fixture_stats)
run_app("hello Ada from the shared module\nhello Linus from the shared module\n"
  "${greet2_exe}")
# relicc in the moved prefix must read the moved std/.
run_app("count 6\ntotal 108\nmax 42\n" "${stats2_exe}")
message(STATUS "built the fixture against the relocated Relic install")

# A clean rebuild of the relocated fixture still builds and passes.
run("${CMAKE_COMMAND}" --build "${build2}" ${build_config} --clean-first)
run("${CMAKE_CTEST_COMMAND}" ${ctest2_args})
message(STATUS "a clean rebuild against the relocated install passes")

# 7. Without the package on the search path, configuring the fixture must
# fail with a find_package error, not pick up something else.
set(build3 "${WORK}/no package build")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${src2}" -B "${build3}"
  "-DCMAKE_PREFIX_PATH=${WORK}/empty prefix" "-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF"
  "-DCMAKE_BUILD_TYPE=Release"
  RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(code EQUAL 0 OR NOT err MATCHES "Relic")
  message(FATAL_ERROR "expected find_package(Relic) to fail without the installed package (exit ${code})\n${out}${err}")
endif()
message(STATUS "configuring without the installed package fails as expected")

# 8. Pointing Relic_DIR straight at the package folder works too, for
# projects that keep the prefix off CMAKE_PREFIX_PATH.
file(GLOB_RECURSE moved_configs "${moved}/*/RelicConfig.cmake")
list(GET moved_configs 0 moved_config)
get_filename_component(relic_dir "${moved_config}" DIRECTORY)
set(build4 "${WORK}/relic dir build")
run("${CMAKE_COMMAND}" -S "${src2}" -B "${build4}"
  "-DRelic_DIR=${relic_dir}" "-DCMAKE_BUILD_TYPE=Release")
run("${CMAKE_COMMAND}" --build "${build4}" ${build_config} --target fixture_hello)
built_exe(hello4_exe "${build4}" fixture_hello)
run_app("hello from an installed Relic\nHELLO\n" "${hello4_exe}")
message(STATUS "configuring with Relic_DIR works")

# 9. Version requests: 1.0 is accepted and reports the package version,
# another major version is refused by RelicConfigVersion.cmake.
set(probe_src "${WORK}/version probe")
file(MAKE_DIRECTORY "${probe_src}")
file(WRITE "${probe_src}/CMakeLists.txt"
  "cmake_minimum_required(VERSION 3.16)\n"
  "project(relic_version_probe LANGUAGES C)\n"
  "find_package(Relic \${RELIC_WANT} CONFIG REQUIRED)\n"
  "message(STATUS \"probe found Relic \${Relic_VERSION}\")\n")
run("${CMAKE_COMMAND}" -S "${probe_src}" -B "${WORK}/version probe build"
  "-DCMAKE_PREFIX_PATH=${moved}" "-DRELIC_WANT=1.0")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${probe_src}"
  -B "${WORK}/version probe build 2"
  "-DCMAKE_PREFIX_PATH=${moved}" "-DRELIC_WANT=2"
  RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(code EQUAL 0 OR NOT err MATCHES "Relic")
  message(FATAL_ERROR "expected find_package(Relic 2) to be refused (exit ${code})\n${out}${err}")
endif()
message(STATUS "version requests accept 1.0 and refuse 2")
