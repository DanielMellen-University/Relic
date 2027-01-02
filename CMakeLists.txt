cmake_minimum_required(VERSION 3.16)
project(relic VERSION 1.0.53 LANGUAGES C)

# C5: the default build needs only a C compiler. bootstrap/cgen.c (cgen
# compiled to C by itself) is built with runtime/c into relicc_stage0, which
# compiles selfhost/cgen.relic from this checkout into relicc (stage 1);
# relicc compiles programs to C. The C++ host (relic: tree-walker, VM, REPL,
# graphics) is optional and is used to cross-check the compiled side.
option(RELIC_BUILD_HOST "Also build the C++ host (relic) and its tests" OFF)
option(RELIC_SDL "Build the SDL2 graphics built-ins (std/graphics); turns on RELIC_BUILD_HOST" OFF)
option(RELIC_C_RUNTIME "Build the C runtime in runtime/c and the C compiler on it" ON)
option(RELIC_C_SDL "Also build relic_rt_gfx, the C runtime with SDL2 graphics, for relic_add_program(... GRAPHICS) (needs SDL2)" OFF)
# Added to another project with add_subdirectory, Relic leaves out its own
# compiled goldens by default and keeps relicc and
# relic_add_program (cmake/Relic.cmake).
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  set(RELIC_TOP_LEVEL ON)
else()
  set(RELIC_TOP_LEVEL OFF)
endif()
option(RELIC_CGEN_TESTS "Compile golden programs to C and run them" ${RELIC_TOP_LEVEL})
if(RELIC_SDL AND NOT RELIC_BUILD_HOST)
  # Graphics live in the host, so asking for them builds it.
  message(STATUS "RELIC_SDL is on, so the C++ host is built too")
  set(RELIC_BUILD_HOST ON)
endif()
if(NOT RELIC_C_RUNTIME AND NOT RELIC_BUILD_HOST)
  message(FATAL_ERROR "nothing to build: turn on RELIC_C_RUNTIME or RELIC_BUILD_HOST")
endif()

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

enable_testing()
file(GLOB GOLDEN_TESTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/golden/*.relic)

# Expected output of the headless SDL tests (tests/sdl, examples/mini_desktop),
# shared by the host (RELIC_SDL) and compiled (RELIC_C_SDL) runs.
set(GFX_SMOKE_OUT "4 3\nnone\nbool bool\nint false\ndone")
set(GFX_EVENTS_OUT "^\\[80, 60\\]\nkey a false\ntext h[^\n]+\nmouse_down 1 12 34\nmouse_up 1 12 34\nwheel -2\nresize 100 70\na\n30 20\nstring\ndone")
set(GFX_SIMULATE_OUT "^key_down a true true false false\nkey_up a true false false false\nkey_down s false false false true\nmove 40 50 0 0\ndown 1 11 22\nup 1 11 22\nquit true\ndone")
set(MINI_DESKTOP_OUT "hi\n> ls data\nsettings.json\n> cat nope.txt\nerror: files.read..: cannot open nope.txt\nnotes: hello notes saved\nfocus: 0")
set(GFX_PNG_OUT "^true\n5 4\n")
set(GFX_TTF_OUT "^true\nwide true\ntall true\nint int 0\ndone")
set(GFX_WINDOW_OUT "^first\nsecond [^\n]+\n\\[120, 80\\]\nfloat true\n1\\.0\n1\\.0 30 20\ntrue\n\\[160, 100\\]\nfalse\nfalse\nbool bool\nfalse\ntrue\nbool bool\nint true\n0\\.0\ntrue\nfloat true\ntrue\ntrue\ndone")
# Every error message, in order; host and compiled must print the same.
# (";" is written "." here: ctest would split the pattern at a ";".)
set(GFX_WINDOW_ERRORS_OUT "^graphics\\.title\\(\\): no window is open. call open first\ngraphics\\.ticks\\(\\): no window is open. call open first\ngraphics\\.present_capped\\(\\): no window is open. call open first\ngraphics\\.set_title\\(\\): title must be a string, got int\ngraphics\\.set_window_size\\(\\): width and height must be above 0\ngraphics\\.set_window_size\\(\\): width must be a whole number\ngraphics\\.set_window_size\\(\\): height must be a number, got string\ngraphics\\.set_fullscreen\\(\\): on must be true or false, got int\ngraphics\\.set_fullscreen\\(\\): on must be true or false, got none\ngraphics\\.set_cursor\\(\\): unknown cursor: spinner. use arrow, text, wait, crosshair, hand, move, no, resize_ew, resize_ns, resize_nwse or resize_nesw\ngraphics\\.set_cursor\\(\\): cursor must be a string, got int\ngraphics\\.show_cursor\\(\\): on must be true or false, got string\ngraphics\\.set_vsync\\(\\): on must be true or false, got int\ngraphics\\.present_capped\\(\\): fps must be above 0\ngraphics\\.present_capped\\(\\): fps must be above 0\ngraphics\\.present_capped\\(\\): fps must be a number, got string\ngraphics\\.window_size\\(\\): no window is open. call open first\ndone")
if(RELIC_SDL OR RELIC_C_SDL)
  # A TrueType font for gfx_ttf: DejaVu Sans where it is installed (Linux),
  # else Arial, which macOS and Windows ship. -DRELIC_TEST_FONT=path overrides.
  find_file(RELIC_TEST_FONT NAMES DejaVuSans.ttf Arial.ttf arial.ttf
    PATHS /usr/share/fonts/truetype/dejavu /usr/share/fonts/TTF /Library/Fonts
      /System/Library/Fonts/Supplemental C:/Windows/Fonts NO_DEFAULT_PATH)
endif()

if(RELIC_BUILD_HOST)
  enable_language(CXX)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)

  configure_file(src/version.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/generated/version.hpp)

  add_library(relic_core STATIC
    src/core.cpp
    runtime/net/udp.c
    runtime/net/udp_bank.c
    src/diag/diag.cpp
    src/lexer/lexer.cpp
    src/ast/ast.cpp
    src/parser/parser.cpp
    src/fmt/fmt.cpp
    src/interp/value.cpp
    src/interp/gc.cpp
    src/interp/interp.cpp
    src/interp/stack.cpp
    src/builtins/builtins.cpp
    src/builtins/process.cpp
    src/vm/vm.cpp
    src/builtins/graphics.cpp
  )
  if(WIN32)
    target_link_libraries(relic_core PUBLIC ws2_32)
  endif()
  target_include_directories(relic_core PUBLIC src ${CMAKE_CURRENT_BINARY_DIR}/generated)
  # Graphics (M11): SDL2 is optional. Off by default so CI builds without it.
  if(RELIC_SDL)
    find_package(SDL2 REQUIRED)
    target_compile_definitions(relic_core PRIVATE RELIC_HAVE_SDL)
    if(TARGET SDL2::SDL2)
      target_link_libraries(relic_core PUBLIC SDL2::SDL2)
    else()
      target_include_directories(relic_core PRIVATE ${SDL2_INCLUDE_DIRS})
      target_link_libraries(relic_core PUBLIC ${SDL2_LIBRARIES})
    endif()
    # Optional extras: PNG (and JPG) images via SDL2_image, TrueType text via SDL2_ttf.
    find_package(SDL2_image CONFIG QUIET)
    if(TARGET SDL2_image::SDL2_image)
      target_compile_definitions(relic_core PRIVATE RELIC_HAVE_SDL_IMAGE)
      target_link_libraries(relic_core PUBLIC SDL2_image::SDL2_image)
      message(STATUS "Relic graphics: PNG images on (SDL2_image)")
    endif()
    find_package(SDL2_ttf CONFIG QUIET)
    if(TARGET SDL2_ttf::SDL2_ttf)
      target_compile_definitions(relic_core PRIVATE RELIC_HAVE_SDL_TTF)
      target_link_libraries(relic_core PUBLIC SDL2_ttf::SDL2_ttf)
      message(STATUS "Relic graphics: TrueType fonts on (SDL2_ttf)")
    endif()
  endif()
  target_compile_definitions(relic_core PRIVATE RELIC_STD_DIR="${CMAKE_CURRENT_SOURCE_DIR}/std/")

  add_executable(relic src/main.cpp)
  target_link_libraries(relic PRIVATE relic_core)
  if(MSVC)
    # The tree-walker recurses once per Relic call; the 1 MB Windows default is
    # too small for the 800-call limit. MSVC frames run larger than GCC and
    # Clang ones, so give it 16 MB (Linux and macOS default to 8 MB).
    target_link_options(relic PRIVATE /STACK:16777216)
  endif()

  add_executable(relic_tests tests/unit/main.cpp)
  target_link_libraries(relic_tests PRIVATE relic_core)
  add_test(NAME unit COMMAND relic_tests)

  # Without the C runtime there is no compiler to build tools/golden_runner.relic,
  # so those host builds still compare goldens with the CMake script.
  if(NOT RELIC_C_RUNTIME)
    foreach(t ${GOLDEN_TESTS})
      get_filename_component(name ${t} NAME_WE)
      add_test(NAME golden_${name}
        COMMAND ${CMAKE_COMMAND}
          -DRELIC=$<TARGET_FILE:relic>
          -DTEST=${t}
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_golden.cmake)
    endforeach()
  endif()

  if(RELIC_SDL)
    # Headless SDL smoke test: input, text and image calls run without a display.
    add_test(NAME gfx_smoke COMMAND relic gfx_smoke.relic WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/sdl)
    set_tests_properties(gfx_smoke PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy"
      PASS_REGULAR_EXPRESSION "${GFX_SMOKE_OUT}")
    # Event queue (simulated keys, text, clicks, wheel, resize), extra drawing, clipboard.
    add_test(NAME gfx_events COMMAND relic gfx_events.relic WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/sdl)
    set_tests_properties(gfx_events PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy"
      PASS_REGULAR_EXPRESSION "${GFX_EVENTS_OUT}")

    add_test(NAME gfx_simulate COMMAND relic gfx_simulate.relic WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/sdl)
    set_tests_properties(gfx_simulate PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy"
      PASS_REGULAR_EXPRESSION "${GFX_SIMULATE_OUT}")
    # Window title and size, fullscreen, cursor, vsync and frame timing, and their errors.
    foreach(t gfx_window gfx_window_errors)
      string(TOUPPER ${t} up)
      add_test(NAME ${t} COMMAND relic ${t}.relic WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/sdl)
      set_tests_properties(${t} PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy"
        PASS_REGULAR_EXPRESSION "${${up}_OUT}")
    endforeach()
    # Mini desktop example: multi-app event loop, headless.
    add_test(NAME mini_desktop COMMAND relic desktop.relic WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/examples/mini_desktop)
    # It writes examples/mini_desktop/data, as c_mini_desktop does, so the two
    # never run at the same time.
    set_tests_properties(mini_desktop PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy"
      PASS_REGULAR_EXPRESSION "${MINI_DESKTOP_OUT}" RESOURCE_LOCK mini_desktop_data)
    if(TARGET SDL2_image::SDL2_image)
      add_test(NAME gfx_png COMMAND relic gfx_png.relic WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/sdl)
      set_tests_properties(gfx_png PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy"
        PASS_REGULAR_EXPRESSION "${GFX_PNG_OUT}")
    endif()
    if(TARGET SDL2_ttf::SDL2_ttf AND RELIC_TEST_FONT)
      add_test(NAME gfx_ttf COMMAND relic gfx_ttf.relic ${RELIC_TEST_FONT} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/sdl)
      set_tests_properties(gfx_ttf PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy"
        PASS_REGULAR_EXPRESSION "${GFX_TTF_OUT}")
    endif()
  endif()

  # files.remove_tree on a folder with links in it: the links go, not what they point at
  add_test(NAME remove_tree_link
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:relic> -DPROGRAM=${CMAKE_CURRENT_SOURCE_DIR}/tests/links/remove_tree_link.relic
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/remove_tree_link -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_remove_tree_link.cmake)
  # The examples in docs/GUIDE.md print what the guide shows (since 1.0.52).
  add_test(NAME guide_examples
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/guide_examples -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_guide.cmake)
  # The `call(args)` → `value` examples in docs/STDLIB.md give that value (since 1.0.52).
  add_test(NAME stdlib_examples
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/stdlib_examples -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_stdlib_examples.cmake)

  add_test(NAME selfhost_lexer
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_lexers.cmake)

  add_test(NAME selfhost_parser
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_parsers.cmake)

  add_test(NAME selfhost_interp
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_interp.cmake)

  # SH4: selfhost/check.relic prints what `relic check` prints, on the hand-written
  # cases in tests/check_cases and on every .relic file in the tree.
  add_test(NAME selfhost_check
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DCORPUS=1
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_check.cmake)

  # ... and the same on the Relic-written interpreter (slow: two cases).
  add_test(NAME selfhost_check_nested
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DNESTED=1
      "-DONLY=late.relic|suggest.relic" -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_check.cmake)

  # SH4: selfhost/repl.relic behaves like the host's REPL on every REPL script
  # (tests/golden/repl_*.relic and tests/repl_cases/*.in).
  add_test(NAME selfhost_repl
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_repl.cmake)

  # ... and the same on the Relic-written interpreter (slow: a few scripts).
  add_test(NAME selfhost_repl_nested
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DNESTED=1
      "-DONLY=repl_state|stdin_shared" -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_repl.cmake)

  # Self-host: args reach the program, and run.relic can run itself (two levels).
  add_test(NAME selfhost_args
    COMMAND relic ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/run.relic ${CMAKE_CURRENT_SOURCE_DIR}/tests/selfhost/args.relic one --two)
  set_tests_properties(selfhost_args PROPERTIES
    PASS_REGULAR_EXPRESSION "^args \\[\"one\", \"--two\"\\] \\[\"one\", \"--two\"\\]")
  add_test(NAME selfhost_nested
    COMMAND relic ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/run.relic ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/run.relic ${CMAKE_CURRENT_SOURCE_DIR}/tests/selfhost/args.relic deep)
  set_tests_properties(selfhost_nested PROPERTIES
    PASS_REGULAR_EXPRESSION "^args \\[\"deep\"\\] \\[\"deep\"\\]")
  # Self-host: the hooks an IDE uses (rt.out, rt.steps, rt.denied).
  add_test(NAME selfhost_hooks
    COMMAND relic ${CMAKE_CURRENT_SOURCE_DIR}/tests/selfhost/hooks.relic)
  set_tests_properties(selfhost_hooks PROPERTIES
    PASS_REGULAR_EXPRESSION "^hooks ok\n$")

  # Self-host: exit codes and the "cannot open" message match the host.
  add_test(NAME selfhost_cli
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_selfhost_cli.cmake)

  add_test(NAME selfhost_run_unreadable
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DDRIVER=run -DTMP=${CMAKE_CURRENT_BINARY_DIR}/unreadable_run
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_unreadable_input.cmake)
  set_tests_properties(selfhost_run_unreadable PROPERTIES SKIP_REGULAR_EXPRESSION "unreadable-skip:")

  set(tokens_input_tool)
  if(RELIC_C_RUNTIME AND RELIC_CGEN_TESTS)
    set(tokens_input_tool -DTOOL=$<TARGET_FILE:cgen_selfhost_tokens>)
  endif()
  add_test(NAME selfhost_tokens_unreadable
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DDRIVER=tokens ${tokens_input_tool} -DTMP=${CMAKE_CURRENT_BINARY_DIR}/unreadable_tokens
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_unreadable_input.cmake)
  set_tests_properties(selfhost_tokens_unreadable PROPERTIES SKIP_REGULAR_EXPRESSION "unreadable-skip:")

  set(ast_input_tool)
  if(RELIC_C_RUNTIME AND RELIC_CGEN_TESTS)
    set(ast_input_tool -DTOOL=$<TARGET_FILE:cgen_selfhost_ast>)
  endif()
  add_test(NAME selfhost_ast_unreadable
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DDRIVER=ast ${ast_input_tool} -DTMP=${CMAKE_CURRENT_BINARY_DIR}/unreadable_ast
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_unreadable_input.cmake)
  set_tests_properties(selfhost_ast_unreadable PROPERTIES SKIP_REGULAR_EXPRESSION "unreadable-skip:")

  set(check_input_tool)
  if(RELIC_C_RUNTIME AND RELIC_CGEN_TESTS)
    set(check_input_tool -DTOOL=$<TARGET_FILE:cgen_selfhost_check>)
  endif()
  add_test(NAME selfhost_check_unreadable
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DDRIVER=check ${check_input_tool} -DTMP=${CMAKE_CURRENT_BINARY_DIR}/unreadable_check
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_unreadable_input.cmake)
  set_tests_properties(selfhost_check_unreadable PROPERTIES SKIP_REGULAR_EXPRESSION "unreadable-skip:")

  set(cgen_input_tool)
  if(RELIC_C_RUNTIME)
    set(cgen_input_tool -DTOOL=$<TARGET_FILE:relicc>)
  endif()
  add_test(NAME selfhost_cgen_unreadable
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DDRIVER=cgen ${cgen_input_tool} -DTMP=${CMAKE_CURRENT_BINARY_DIR}/unreadable_cgen
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_unreadable_input.cmake)
  set_tests_properties(selfhost_cgen_unreadable PROPERTIES SKIP_REGULAR_EXPRESSION "unreadable-skip:")

  add_test(NAME selfhost_unreadable_skip_failure
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/unreadable_skip_failure
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/test_unreadable_skip_failure.cmake)
  set_tests_properties(selfhost_unreadable_skip_failure PROPERTIES SKIP_REGULAR_EXPRESSION "unreadable-skip:")

  # The command line as CLI.md describes it.
  add_test(NAME cli
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DTMP=${CMAKE_CURRENT_BINARY_DIR}/cli_test
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_cli.cmake)

  # relic fmt: goldens, idempotence, and the same output from every .relic file.
  add_test(NAME fmt
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/fmt_test
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_fmt.cmake)

  # The formatter never writes into the source tree: parallel doc_counts and
  # a formatter killed mid-run both leave it untouched.
  add_test(NAME fmt_isolation
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/fmt_isolation_test
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_fmt_isolation.cmake)

  add_test(NAME vm_matches_tree_walker
    COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_vm.cmake)
endif() # RELIC_BUILD_HOST

# The program counts quoted in docs/TESTING.md and docs/CGEN.md match the tree.
add_test(NAME doc_counts
  COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_doc_counts.cmake)

# The three copies of the method-hint table agree, and each entry names a real function.
add_test(NAME method_hint_tables
  COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_method_hints.cmake)

# ---- C: runtime, bootstrap compiler, compiled goldens ----
if(RELIC_C_RUNTIME)
  add_subdirectory(runtime/c)
  set(RELIC_BOOT ${CMAKE_CURRENT_BINARY_DIR}/bootstrap)
  file(MAKE_DIRECTORY ${RELIC_BOOT} ${CMAKE_CURRENT_BINARY_DIR}/cgen)
  file(GLOB RELIC_CGEN_DEPS ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/*.relic ${CMAKE_CURRENT_SOURCE_DIR}/std/*.relic)

  # Stage 0: the committed C. Stage 1: cgen from this checkout, compiled by
  # stage 0. relicc is the compiler a build uses: relicc FILE -o OUT.c
  add_executable(relicc_stage0 ${CMAKE_CURRENT_SOURCE_DIR}/bootstrap/cgen.c)
  target_link_libraries(relicc_stage0 PRIVATE relic_rt)
  relic_c_target(relicc_stage0)
  add_custom_command(OUTPUT ${RELIC_BOOT}/stage1.c
    COMMAND relicc_stage0 ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/cgen.relic --root ${CMAKE_CURRENT_SOURCE_DIR} -o ${RELIC_BOOT}/stage1.c
    DEPENDS relicc_stage0 ${RELIC_CGEN_DEPS}
    COMMENT "stage 1: relicc_stage0 selfhost/cgen.relic"
    VERBATIM)
  add_executable(relicc ${RELIC_BOOT}/stage1.c)
  target_link_libraries(relicc PRIVATE relic_rt)
  relic_c_target(relicc)

  # relic_add_program(name file): a .relic program as an executable target.
  include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Relic.cmake)
  if(RELIC_BUILD_HOST OR RELIC_CGEN_TESTS)
    relic_add_program(golden_runner tools/golden_runner.relic)
  endif()
  if(RELIC_TOP_LEVEL)
    add_subdirectory(examples/tablecheck)
    add_subdirectory(examples/jsoncheck)
    add_subdirectory(examples/sourcecheck)
    relic_add_program(example_compiled examples/compiled/main.relic)
    add_test(NAME example_compiled COMMAND example_compiled one two)
    set_tests_properties(example_compiled PROPERTIES PASS_REGULAR_EXPRESSION
      "^hello Ada\nhello Linus\nhello Grace\nAda, Linus, Grace\nargs: \\[\"one\", \"two\"\\]\n$")
  endif()

  # RELIC_C_SDL: the headless SDL tests again, compiled to C and linked with
  # relic_rt_gfx (GRAPHICS). Same expected output as the host.
  if(RELIC_C_SDL AND RELIC_TOP_LEVEL)
    set(sdl ${CMAKE_CURRENT_SOURCE_DIR}/tests/sdl)
    set(gfx_c_tests gfx_smoke gfx_events gfx_simulate gfx_window gfx_window_errors)
    if(RELIC_C_SDL_IMAGE)
      list(APPEND gfx_c_tests gfx_png)
    endif()
    foreach(t ${gfx_c_tests})
      string(TOUPPER ${t} up)
      relic_add_program(c_${t} ${sdl}/${t}.relic GRAPHICS)
      add_test(NAME c_${t} COMMAND c_${t} WORKING_DIRECTORY ${sdl})
      set_tests_properties(c_${t} PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;RELIC_LEAK_CHECK=1"
        PASS_REGULAR_EXPRESSION "${${up}_OUT}")
    endforeach()
    if(RELIC_C_SDL_TTF AND RELIC_TEST_FONT)
      relic_add_program(c_gfx_ttf ${sdl}/gfx_ttf.relic GRAPHICS)
      add_test(NAME c_gfx_ttf COMMAND c_gfx_ttf ${RELIC_TEST_FONT} WORKING_DIRECTORY ${sdl})
      set_tests_properties(c_gfx_ttf PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;RELIC_LEAK_CHECK=1"
        PASS_REGULAR_EXPRESSION "${GFX_TTF_OUT}")
    endif()
    relic_add_program(c_mini_desktop examples/mini_desktop/desktop.relic GRAPHICS)
    add_test(NAME c_mini_desktop COMMAND c_mini_desktop WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/examples/mini_desktop)
    set_tests_properties(c_mini_desktop PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;RELIC_LEAK_CHECK=1"
      PASS_REGULAR_EXPRESSION "${MINI_DESKTOP_OUT}" RESOURCE_LOCK mini_desktop_data)
  endif()

  # bootstrap/cgen.c must be what cgen writes from the current sources.
  add_test(NAME bootstrap_fresh
    COMMAND ${CMAKE_COMMAND} -DTOOL=$<TARGET_FILE:relicc_stage0> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DOUT=${RELIC_BOOT}/fresh.c -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_bootstrap.cmake)
  # Stage 2: relicc compiling cgen writes the C it was built from.
  add_test(NAME bootstrap_fixed_point
    COMMAND ${CMAKE_COMMAND} -DSTAGE1=$<TARGET_FILE:relicc> -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DROOT=${CMAKE_CURRENT_SOURCE_DIR}
      -DSTAGE0_C=${RELIC_BOOT}/stage1.c -DOUT=${RELIC_BOOT}/stage2.c
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/cgen_fixed_point.cmake)
  if(RELIC_BUILD_HOST)
    # Cross-check: cgen run on the host writes the committed C too.
    add_test(NAME bootstrap_matches_host
      COMMAND ${CMAKE_COMMAND} -DTOOL=$<TARGET_FILE:relic> -DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/selfhost/cgen.relic
        -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DOUT=${RELIC_BOOT}/host.c -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_bootstrap.cmake)
  endif()
endif()

if(RELIC_BUILD_HOST AND TARGET golden_runner)
  foreach(t ${GOLDEN_TESTS})
    get_filename_component(name ${t} NAME_WE)
    add_test(NAME golden_${name}
      COMMAND golden_runner $<TARGET_FILE:relic> ${t})
  endforeach()
endif()

# Golden programs compiled to C, built against runtime/c with the same strict
# flags, run by tools/golden_runner.relic and compared with the same .out/.err
# files. REPL tests and tests
# with .args (CLI flags) are left out. Without the host, relicc compiles
# them; with the host, cgen.relic runs on the host (as before C5) and
# cgen_stage1_matches_host checks relicc writes the same C for each.
# relic_cgen_test(name file) works for any program with a golden.
if(RELIC_C_RUNTIME AND RELIC_CGEN_TESTS)
  # relic_cgen_exe(name src): src compiled to C and built as cgen_<name>.
  function(relic_cgen_exe name src)
    set(c ${CMAKE_CURRENT_BINARY_DIR}/cgen/${name}.c)
    if(RELIC_BUILD_HOST)
      add_custom_command(OUTPUT ${c}
        COMMAND relic ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/cgen.relic ${src} -o ${c} --stub
        DEPENDS relic ${src} ${RELIC_CGEN_DEPS}
        COMMENT "cgen ${name}.relic"
        VERBATIM)
    else()
      add_custom_command(OUTPUT ${c}
        COMMAND relicc ${src} -o ${c} --stub
        DEPENDS relicc ${src} ${RELIC_CGEN_DEPS}
        COMMENT "relicc ${name}.relic"
        VERBATIM)
    endif()
    add_executable(cgen_${name} ${c})
    target_link_libraries(cgen_${name} PRIVATE relic_rt)
    relic_c_target(cgen_${name})
  endfunction()
  function(relic_cgen_test name src)
    relic_cgen_exe(${name} ${src})
    add_test(NAME cgen_${name}
      COMMAND golden_runner --cgen $<TARGET_FILE:cgen_${name}> ${src})
    set_tests_properties(cgen_${name} PROPERTIES SKIP_REGULAR_EXPRESSION "cgen-skip: ")
  endfunction()
  foreach(t ${GOLDEN_TESTS})
    get_filename_component(name ${t} NAME_WE)
    get_filename_component(dir ${t} DIRECTORY)
    if(NOT name MATCHES "^repl_" AND NOT EXISTS ${dir}/${name}.args)
      relic_cgen_test(${name} ${t})
    endif()
  endforeach()
  # A known-bad .out must make the runner exit nonzero and name the mismatch.
  add_test(NAME golden_runner_mismatch
    COMMAND ${CMAKE_COMMAND}
      -DRUNNER=$<TARGET_FILE:golden_runner>
      -DEXE=$<TARGET_FILE:cgen_hello>
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/golden_runner_mismatch
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_golden_runner_mismatch.cmake)
  # Shared conformance corpus (tests/conformance/cases): every case compiled
  # to C here, so the conformance test below can run the compiled engine in
  # the default C-only build and beside the host engines in a host build.
  # The self-test fixtures are compiled the same way.
  set(CONFORMANCE_COMPILED "")
  file(GLOB CONFORMANCE_CASES ${CMAKE_CURRENT_SOURCE_DIR}/tests/conformance/cases/*.relic)
  foreach(t ${CONFORMANCE_CASES})
    get_filename_component(name ${t} NAME_WE)
    relic_cgen_exe(conformance_${name} ${t})
    list(APPEND CONFORMANCE_COMPILED "${name}=$<TARGET_FILE:cgen_conformance_${name}>")
  endforeach()
  set(CONFORMANCE_SELFTEST_COMPILED "")
  foreach(fixture mismatch/bad_stdout stale_diff/stale_diff)
    get_filename_component(name ${fixture} NAME)
    relic_cgen_exe(conformance_selftest_${name}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/conformance/selftest/${fixture}.relic)
    list(APPEND CONFORMANCE_SELFTEST_COMPILED
      "${name}=$<TARGET_FILE:cgen_conformance_selftest_${name}>")
  endforeach()
  # Cases for the compiled side only (expected output from relic --tree).
  file(GLOB CGEN_ONLY_TESTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/cgen/*.relic)
  foreach(t ${CGEN_ONLY_TESTS})
    get_filename_component(name ${t} NAME_WE)
    relic_cgen_test(only_${name} ${t})
  endforeach()
  # files.remove_tree on a folder with links in it, compiled to C (the C runtime's host_remove)
  relic_cgen_exe(remove_tree_link ${CMAKE_CURRENT_SOURCE_DIR}/tests/links/remove_tree_link.relic)
  add_test(NAME cgen_remove_tree_link
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:cgen_remove_tree_link>
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/remove_tree_link_c -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_remove_tree_link.cmake)
  add_test(NAME relicc_cli
    COMMAND ${CMAKE_COMMAND} -DRELICC=$<TARGET_FILE:relicc> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DCC=${CMAKE_C_COMPILER} -DGENERATOR=${CMAKE_GENERATOR} -DPLATFORM=${CMAKE_GENERATOR_PLATFORM}
      -DCONFIG=$<CONFIG> -DTMP=${CMAKE_CURRENT_BINARY_DIR}/relicc_cli
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_relicc_cli.cmake)
  # The 10,000-level limit on expressions and `else if` chains, on every engine.
  set(depth_host)
  if(RELIC_BUILD_HOST)
    set(depth_host -DRELIC=$<TARGET_FILE:relic>)
  endif()
  add_test(NAME depth_limit
    COMMAND ${CMAKE_COMMAND} -DRELICC=$<TARGET_FILE:relicc> ${depth_host} -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DTMP=${CMAKE_CURRENT_BINARY_DIR}/depth_limit -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_depth_limit.cmake)
  if(RELIC_BUILD_HOST)
    # --tree: a big expression inside deep recursion is a clean error, not a crash
    add_test(NAME tree_stack
      COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DTMP=${CMAKE_CURRENT_BINARY_DIR}/tree_stack
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_tree_stack.cmake)
  endif()
  if(RELIC_BUILD_HOST)
    include(${CMAKE_CURRENT_SOURCE_DIR}/tools/malformed_utf8_cases.cmake)
    foreach(name ${utf8_cases})
      relic_cgen_exe(diag_utf8_${name} "${utf8_dir}/${name}.relic")
      add_test(NAME cgen_diag_utf8_${name}
        COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
          -DTEST=${utf8_dir}/${name}.relic -DEXE=$<TARGET_FILE:cgen_diag_utf8_${name}>
          -DTMP=${utf8_dir}/${name} -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_malformed_utf8.cmake)
    endforeach()
    add_test(NAME cgen_stage1_matches_host
      COMMAND ${CMAKE_COMMAND} -DTOOL=$<TARGET_FILE:relicc> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
        -DHOST_C=${CMAKE_CURRENT_BINARY_DIR}/cgen -DOUT=${RELIC_BOOT}/goldens
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_stage1_host.cmake)
    # The Relic-written lexer, parser and code generator compiled to C by
    # cgen on the host. The compiled lexer and parser must match --tokens
    # and --ast on every file; the compiled cgen must write exactly the C
    # that cgen on the host wrote for it (a fixed point).
    relic_cgen_exe(selfhost_tokens ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/tokens.relic)
    relic_cgen_exe(selfhost_ast ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/ast.relic)
    relic_cgen_exe(selfhost_cgen ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/cgen.relic)
    relic_cgen_exe(selfhost_check ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/check.relic)
    relic_cgen_exe(selfhost_repl ${CMAKE_CURRENT_SOURCE_DIR}/selfhost/repl.relic)
    add_test(NAME cgen_selfhost_lexer
      COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
        -DTOOL=$<TARGET_FILE:cgen_selfhost_tokens> -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_lexers.cmake)
    add_test(NAME cgen_selfhost_parser
      COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
        -DTOOL=$<TARGET_FILE:cgen_selfhost_ast> -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_parsers.cmake)
    add_test(NAME cgen_selfhost_check
      COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DCORPUS=1
        -DTOOL=$<TARGET_FILE:cgen_selfhost_check> -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_check.cmake)
    add_test(NAME cgen_selfhost_repl
      COMMAND ${CMAKE_COMMAND} -DRELIC=$<TARGET_FILE:relic> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
        -DTOOL=$<TARGET_FILE:cgen_selfhost_repl> -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_repl.cmake)
    add_test(NAME cgen_fixed_point
      COMMAND ${CMAKE_COMMAND} -DSTAGE1=$<TARGET_FILE:cgen_selfhost_cgen> -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
        -DSTAGE0_C=${CMAKE_CURRENT_BINARY_DIR}/cgen/selfhost_cgen.c -DOUT=${CMAKE_CURRENT_BINARY_DIR}/cgen/selfhost_cgen.stage2.c
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/cgen_fixed_point.cmake)
  endif()
endif()

# Shared conformance corpus: the same synthetic programs on every engine
# this build has. The default C-only build runs the compiled cases and
# reports the VM, tree-walker and self-hosted interpreter unavailable; a
# host build runs all four engines. The self-test proves the runner fails
# on a deliberately mismatched fixture and on a recorded difference that
# has disappeared.
if(RELIC_TOP_LEVEL AND (RELIC_BUILD_HOST OR CONFORMANCE_COMPILED))
  set(conformance_host)
  if(RELIC_BUILD_HOST)
    set(conformance_host -DRELIC=$<TARGET_FILE:relic>)
  endif()
  add_test(NAME conformance
    COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      -DCASES=${CMAKE_CURRENT_SOURCE_DIR}/tests/conformance/cases
      ${conformance_host} "-DCOMPILED=${CONFORMANCE_COMPILED}"
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/conformance.cmake)
  set_tests_properties(conformance PROPERTIES TIMEOUT 600)
  add_test(NAME conformance_selftest
    COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
      ${conformance_host} "-DCOMPILED=${CONFORMANCE_SELFTEST_COMPILED}"
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_conformance_selftest.cmake)
  set_tests_properties(conformance_selftest PROPERTIES TIMEOUT 600)
endif()

# std_files and std_folders write std_files.tmp and std_folders.tmpdir in
# tests/golden, and so do the cases that run every golden, so they take turns
# (in parallel, one could remove the folder while another was using it).
# The files goldens below each use their own .tmpdir, but a golden and its
# cgen twin share it, so they take turns too.
foreach(t golden_std_files golden_std_folders cgen_std_files cgen_std_folders golden_std_files_errors golden_std_files_lines_edges golden_std_files_more_errors golden_std_files_write_edges golden_std_files_type_errors golden_std_strings_more golden_std_os_run cgen_std_os_run golden_std_io_is_file cgen_std_io_is_file golden_std_io_write_lines cgen_std_io_write_lines golden_std_io_copy cgen_std_io_copy cgen_std_files_errors cgen_std_files_lines_edges cgen_std_files_more_errors cgen_std_files_write_edges cgen_std_files_type_errors cgen_std_strings_more selfhost_interp vm_matches_tree_walker)
  if(TEST ${t})
    set_tests_properties(${t} PROPERTIES RESOURCE_LOCK golden_disk_files)
  endif()
endforeach()

# Two separate Relic programs share no state; the receiver binds an ephemeral
# localhost port before starting the sender and waits with a bounded deadline.
set(RELIC_UDP_TESTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/net)
if(RELIC_C_RUNTIME AND RELIC_TOP_LEVEL)
  relic_add_program(udp_test_sender ${RELIC_UDP_TESTS}/udp_sender.relic)
  relic_add_program(udp_test_receiver ${RELIC_UDP_TESTS}/udp_receiver.relic)
  add_test(NAME udp_compiled_exchange COMMAND udp_test_receiver $<TARGET_FILE:udp_test_sender>)
  set_tests_properties(udp_compiled_exchange PROPERTIES TIMEOUT 15)
  relic_add_program(udp_test_deadline ${RELIC_UDP_TESTS}/udp_deadline.relic)
  add_test(NAME udp_compiled_deadline COMMAND udp_test_deadline)
  set_tests_properties(udp_compiled_deadline PROPERTIES TIMEOUT 15)
  relic_add_program(udp_test_with_socket ${RELIC_UDP_TESTS}/udp_with_socket.relic)
  add_test(NAME udp_compiled_with_socket COMMAND udp_test_with_socket)
  set_tests_properties(udp_compiled_with_socket PROPERTIES TIMEOUT 15)
  relic_add_program(udp_test_drain ${RELIC_UDP_TESTS}/udp_drain.relic)
  add_test(NAME udp_compiled_drain COMMAND udp_test_drain)
  set_tests_properties(udp_compiled_drain PROPERTIES TIMEOUT 15)
  relic_add_program(udp_test_tick_sim ${RELIC_UDP_TESTS}/udp_tick_sim.relic)
  add_test(NAME udp_compiled_tick_sim COMMAND udp_test_tick_sim)
  set_tests_properties(udp_compiled_tick_sim PROPERTIES TIMEOUT 15)
  relic_add_program(udp_tick_demo ${CMAKE_CURRENT_SOURCE_DIR}/examples/udp_tick_demo.relic)
  add_test(NAME udp_compiled_tick_demo COMMAND udp_tick_demo)
  set_tests_properties(udp_compiled_tick_demo PROPERTIES TIMEOUT 15)
endif()
if(RELIC_BUILD_HOST AND RELIC_TOP_LEVEL)
  foreach(mode tree vm)
    add_test(NAME udp_${mode}_exchange COMMAND relic --${mode} ${RELIC_UDP_TESTS}/udp_receiver.relic
      $<TARGET_FILE:relic> --${mode} ${RELIC_UDP_TESTS}/udp_sender.relic)
    set_tests_properties(udp_${mode}_exchange PROPERTIES TIMEOUT 15)
    add_test(NAME udp_${mode}_deadline COMMAND relic --${mode} ${RELIC_UDP_TESTS}/udp_deadline.relic)
    set_tests_properties(udp_${mode}_deadline PROPERTIES TIMEOUT 15)
    add_test(NAME udp_${mode}_with_socket COMMAND relic --${mode} ${RELIC_UDP_TESTS}/udp_with_socket.relic)
    set_tests_properties(udp_${mode}_with_socket PROPERTIES TIMEOUT 15)
    add_test(NAME udp_${mode}_drain COMMAND relic --${mode} ${RELIC_UDP_TESTS}/udp_drain.relic)
    set_tests_properties(udp_${mode}_drain PROPERTIES TIMEOUT 15)
    add_test(NAME udp_${mode}_tick_sim COMMAND relic --${mode} ${RELIC_UDP_TESTS}/udp_tick_sim.relic)
    set_tests_properties(udp_${mode}_tick_sim PROPERTIES TIMEOUT 15)
    add_test(NAME udp_${mode}_tick_demo COMMAND relic --${mode} ${CMAKE_CURRENT_SOURCE_DIR}/examples/udp_tick_demo.relic)
    set_tests_properties(udp_${mode}_tick_demo PROPERTIES TIMEOUT 15)
  endforeach()
endif()

# ---- install: relicc and the C runtime, for projects that use an installed Relic ----
# Only the top-level build installs Relic itself. A project that adds Relic
# with add_subdirectory keeps installing just what it asks for.
if(RELIC_C_RUNTIME AND RELIC_TOP_LEVEL)
  include(GNUInstallDirs)
  set(RELIC_INSTALL_CMAKEDIR ${CMAKE_INSTALL_LIBDIR}/cmake/Relic)
  install(TARGETS relicc
    EXPORT RelicTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(TARGETS relic_rt
    EXPORT RelicTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  # relic.h, the header the C that relicc writes includes.
  install(FILES runtime/c/relic.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/relic)
  # relicc reads std/ while it compiles, so the standard library goes with it.
  install(DIRECTORY std/ DESTINATION ${CMAKE_INSTALL_DATADIR}/relic/std
    FILES_MATCHING PATTERN "*.relic")
  # Relic::relicc and Relic::relic_rt, so an installed package does not
  # take the plain names relicc and relic_rt from the consuming project.
  include(CMakePackageConfigHelpers)
  configure_package_config_file(cmake/RelicConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/cmake/RelicConfig.cmake
    INSTALL_DESTINATION ${RELIC_INSTALL_CMAKEDIR})
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/cmake/RelicConfig.cmake
    DESTINATION ${RELIC_INSTALL_CMAKEDIR})
  # Same minor or newer within 1.x is compatible; find_package(Relic 1.0)
  # works and a request for another major version is refused.
  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/cmake/RelicConfigVersion.cmake
    COMPATIBILITY SameMajorVersion)
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/cmake/RelicConfigVersion.cmake
    DESTINATION ${RELIC_INSTALL_CMAKEDIR})
  # relic_add_program and the strict C flags it gives compiled programs.
  install(FILES cmake/Relic.cmake cmake/RelicCTarget.cmake
    DESTINATION ${RELIC_INSTALL_CMAKEDIR})
  install(EXPORT RelicTargets
    FILE RelicTargets.cmake
    NAMESPACE Relic::
    DESTINATION ${RELIC_INSTALL_CMAKEDIR})
endif()

# Installed-package fixture: install Relic, then build, install and rebuild
# four programs in a project outside the tree that finds it with
# find_package(Relic CONFIG).
if(RELIC_C_RUNTIME AND RELIC_TOP_LEVEL)
  add_test(NAME cmake_install_fixture
    COMMAND ${CMAKE_COMMAND}
      "-DBUILD=${CMAKE_CURRENT_BINARY_DIR}"
      "-DCONFIG=$<CONFIG>"
      "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/install_fixture"
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/install_fixture/check.cmake)
  set_tests_properties(cmake_install_fixture PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE
    LABELS "external;cmake;install")
endif()
