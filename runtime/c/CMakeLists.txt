# The C runtime for compiled Relic (milestone C1). Plain C99.
# Built as part of the main project, or on its own:
#   cmake -S runtime/c -B build-c && cmake --build build-c && ctest --test-dir build-c
cmake_minimum_required(VERSION 3.16)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  project(relic_c_runtime LANGUAGES C)
  enable_testing()
else()
  enable_language(C)
endif()
get_filename_component(RELIC_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)

option(RELIC_C_WERROR "Treat C runtime warnings as errors" OFF)
option(RELIC_C_SANITIZE "Build the C runtime with ASan and UBSan (gcc/clang)" OFF)

option(RELIC_C_SDL "Also build relic_rt_gfx: the C runtime with the SDL2 graphics module (rl_gfx_sdl.c); needs SDL2" OFF)

# relic_c_target(t): strict C flags, shared with the installed package.
include(${RELIC_ROOT}/cmake/RelicCTarget.cmake)

# The runtime is built once as objects, then packed twice: relic_rt with the
# graphics stub (what every program links by default) and, with RELIC_C_SDL,
# relic_rt_gfx with the SDL2 module. A program links one of the two
# (relic_add_program(... GRAPHICS) picks relic_rt_gfx), so only programs that
# ask for graphics depend on SDL2.
add_library(relic_rt_base OBJECT rl_core.c rl_ops.c rl_builtins.c rl_host.c rl_process.c rl_udp.c ../net/udp.c ../net/udp_bank.c)
target_include_directories(relic_rt_base PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(relic_rt_base PRIVATE RL_STD_DIR="${RELIC_ROOT}/std/")
relic_c_target(relic_rt_base)

add_library(relic_rt STATIC $<TARGET_OBJECTS:relic_rt_base> rl_gfx_stub.c)
include(GNUInstallDirs)
# The build tree uses runtime/c; an installed package uses include/relic.
target_include_directories(relic_rt PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/relic>)
relic_c_target(relic_rt)
if(RELIC_C_SANITIZE AND NOT MSVC)
  # The archive itself is instrumented, so a program that links it needs
  # the sanitizer runtimes too. Carry that on the interface, or an
  # installed package fails to link in a project that did not opt in.
  target_compile_options(relic_rt INTERFACE
    -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
  target_link_options(relic_rt INTERFACE -fsanitize=address,undefined)
endif()
if(MSVC)
  # A compiled program calls itself once per Relic call (800 deep at most), and its frames
  # run larger than GCC's; the 1 MB Windows default is tight for a deep std/json encode.
  # 8 MB is what Linux and macOS give by default. Programs that link relic_rt inherit it.
  target_link_options(relic_rt INTERFACE /STACK:8388608)
endif()
if(WIN32)
  target_link_libraries(relic_rt PUBLIC ws2_32)
else()
  target_link_libraries(relic_rt PUBLIC m)
endif()

# Graphics for compiled programs: the same host_gfx_* table as the C++ host
# (src/builtins/graphics.cpp). SDL2_image and SDL2_ttf are used when found.
set(RL_C_SDL_IMAGE OFF)
set(RL_C_SDL_TTF OFF)
if(RELIC_C_SDL)
  find_package(SDL2 REQUIRED)
  add_library(relic_rt_gfx STATIC $<TARGET_OBJECTS:relic_rt_base> rl_gfx_sdl.c)
  target_include_directories(relic_rt_gfx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  relic_c_target(relic_rt_gfx)
  if(MSVC)
    target_link_options(relic_rt_gfx INTERFACE /STACK:8388608)
  endif()
  if(WIN32)
    target_link_libraries(relic_rt_gfx PUBLIC ws2_32)
  else()
    target_link_libraries(relic_rt_gfx PUBLIC m)
  endif()
  if(TARGET SDL2::SDL2)
    target_link_libraries(relic_rt_gfx PUBLIC SDL2::SDL2)
  else()
    target_include_directories(relic_rt_gfx PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(relic_rt_gfx PUBLIC ${SDL2_LIBRARIES})
  endif()
  # The built-in 8x12 font is shared with the host.
  target_include_directories(relic_rt_gfx PRIVATE ${RELIC_ROOT}/src/builtins)
  find_package(SDL2_image CONFIG QUIET)
  if(TARGET SDL2_image::SDL2_image)
    target_compile_definitions(relic_rt_gfx PRIVATE RL_HAVE_SDL_IMAGE)
    target_link_libraries(relic_rt_gfx PUBLIC SDL2_image::SDL2_image)
    set(RL_C_SDL_IMAGE ON)
    message(STATUS "Relic C graphics: PNG images on (SDL2_image)")
  endif()
  find_package(SDL2_ttf CONFIG QUIET)
  if(TARGET SDL2_ttf::SDL2_ttf)
    target_compile_definitions(relic_rt_gfx PRIVATE RL_HAVE_SDL_TTF)
    target_link_libraries(relic_rt_gfx PUBLIC SDL2_ttf::SDL2_ttf)
    set(RL_C_SDL_TTF ON)
    message(STATUS "Relic C graphics: TrueType fonts on (SDL2_ttf)")
  endif()
  message(STATUS "Relic C graphics: relic_rt_gfx on (SDL2)")
endif()
# What the module was built with, for the tests in the top-level CMakeLists.
set(RELIC_C_SDL_IMAGE ${RL_C_SDL_IMAGE} CACHE INTERNAL "C graphics have SDL2_image")
set(RELIC_C_SDL_TTF ${RL_C_SDL_TTF} CACHE INTERNAL "C graphics have SDL2_ttf")

add_executable(relic_rt_tests tests/test_runtime.c)
target_link_libraries(relic_rt_tests PRIVATE relic_rt)
target_include_directories(relic_rt_tests PRIVATE ${RELIC_ROOT}/src/builtins)
relic_c_target(relic_rt_tests)
add_test(NAME c_runtime COMMAND relic_rt_tests WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

add_executable(relic_rt_hardening_tests tests/test_hardening.c)
target_link_libraries(relic_rt_hardening_tests PRIVATE relic_rt)
relic_c_target(relic_rt_hardening_tests)
add_test(NAME c_runtime_hardening COMMAND relic_rt_hardening_tests
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
set_tests_properties(c_runtime_hardening PROPERTIES ENVIRONMENT "RELIC_LEAK_CHECK=1")

add_executable(relic_rt_input_tests tests/test_input.c)
target_link_libraries(relic_rt_input_tests PRIVATE relic_rt)
relic_c_target(relic_rt_input_tests)
add_test(NAME c_runtime_input
  COMMAND ${CMAKE_COMMAND}
    -DEXE=$<TARGET_FILE:relic_rt_input_tests>
    -DIN=${CMAKE_CURRENT_SOURCE_DIR}/tests/input
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_input.cmake)
set_tests_properties(c_runtime_input PROPERTIES ENVIRONMENT "RELIC_LEAK_CHECK=1")

add_executable(relic_rt_demo tests/demo.c)
target_link_libraries(relic_rt_demo PRIVATE relic_rt)
relic_c_target(relic_rt_demo)
add_test(NAME c_demo
  COMMAND ${CMAKE_COMMAND}
    -DEXE=$<TARGET_FILE:relic_rt_demo>
    -DEXPECTED=${RELIC_ROOT}/tests/golden/c_demo.out
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)

add_executable(relic_udp_native_tests ../net/udp.c ../net/udp_bank.c ../net/test_udp.c)
relic_c_target(relic_udp_native_tests)
if(WIN32)
  target_link_libraries(relic_udp_native_tests PRIVATE ws2_32)
endif()
add_test(NAME udp_native_loopback COMMAND relic_udp_native_tests)
set_tests_properties(udp_native_loopback PROPERTIES TIMEOUT 10)
