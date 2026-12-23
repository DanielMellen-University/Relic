# relic_add_program(name file [GRAPHICS] [INSTALL] [INSTALL_DESTINATION dir] [INSTALL_COMPONENT name] [EXPLICIT_MODULES] [DEPENDS extra_files...])
#
# Builds the Relic program `file` into an executable target `name`: relicc
# compiles it, with every module it uses, to one C file in the build folder,
# which is built with the C runtime (runtime/c) and its strict flags.
#
# Works inside the Relic tree, in any CMake project that adds Relic with
# add_subdirectory (for example a relic/ submodule), and in a project that
# uses an installed Relic package:
#
#   add_subdirectory(relic)
#   relic_add_program(hello src/hello.relic)
#
#   find_package(Relic CONFIG REQUIRED)
#   relic_add_program(hello src/hello.relic)
#
# Rebuilds: the C is written again when relicc changes, when `file` changes,
# or when any .relic file under the folder of `file` (subfolders included)
# or in Relic's std/ changes. A module outside that folder (`use ../x`) is not
# seen on its own; list it under DEPENDS. Files in the build folder are left
# out. relicc follows `use` itself, so this only decides when it runs again.
#
# GRAPHICS links the program with relic_rt_gfx, the runtime with the SDL2
# graphics module, so std/graphics opens real windows. That library exists
# when Relic is configured with -DRELIC_C_SDL=ON. Without it the program
# links relic_rt as usual: std/graphics loads and available() is false.
# Programs without GRAPHICS never link SDL2.
#
# The program finds std/ at the path of the Relic tree it was built from
# ($RELIC_STD overrides that at run time).
# In the source tree this file sits in cmake/, one level below the root.
# In an installed package it sits in lib/cmake/Relic/, where the folder
# above it is not a source tree, so only record RELIC_ROOT when the std/
# folder that marks the source tree is really there. Recording the install
# folder instead would also clobber the root of a source tree added with
# add_subdirectory by the same project.
get_filename_component(_relic_root_candidate ${CMAKE_CURRENT_LIST_DIR}/.. ABSOLUTE)
if(EXISTS "${_relic_root_candidate}/std/strings.relic")
  set(RELIC_ROOT ${_relic_root_candidate} CACHE INTERNAL "Relic source tree")
endif()
unset(_relic_root_candidate)

# An installed package (RelicConfig.cmake) defines Relic::relicc and
# Relic::relic_rt and sets Relic_STD_DIR. The source tree and a project that
# adds Relic with add_subdirectory use relicc, relic_rt and <root>/std.
# These are picked inside the function: a consumer calls it from its own
# directory, which does not see variables set in Relic's directory.

function(relic_add_program name file)
  cmake_parse_arguments(ARG "GRAPHICS;INSTALL;EXPLICIT_MODULES" "INSTALL_DESTINATION;INSTALL_COMPONENT" "DEPENDS" ${ARGN})
  if(ARG_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "relic_add_program(${name}): unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
  endif()
  if(ARG_KEYWORDS_MISSING_VALUES)
    message(FATAL_ERROR "relic_add_program(${name}): missing values for ${ARG_KEYWORDS_MISSING_VALUES}")
  endif()
  if(TARGET Relic::relicc)
    set(compiler Relic::relicc)
    set(runtime Relic::relic_rt)
    set(runtime_gfx Relic::relic_rt_gfx)
    set(std_source "${Relic_STD_DIR}")
    # The installed relicc has the std/ path of the machine that built it
    # compiled in, so point it at the installed std/ explicitly.
    set(compiler_env ${CMAKE_COMMAND} -E env "RELIC_STD=${Relic_STD_DIR}/")
    # A target name is only turned into a path when it is the command
    # itself, not an argument of cmake -E env, so name the file here.
    set(compiler_command "$<TARGET_FILE:Relic::relicc>")
  else()
    set(compiler relicc)
    set(runtime relic_rt)
    set(runtime_gfx relic_rt_gfx)
    set(std_source "${RELIC_ROOT}/std")
    set(compiler_env "")
    set(compiler_command relicc)
  endif()
  if(NOT TARGET ${compiler})
    message(FATAL_ERROR "relic_add_program: no relicc target; add Relic with add_subdirectory or find_package(Relic CONFIG) first")
  endif()
  get_filename_component(src "${file}" ABSOLUTE)
  get_source_file_property(generated "${src}" GENERATED)
  if(NOT EXISTS "${src}" AND NOT generated)
    message(FATAL_ERROR "relic_add_program(${name}): ${src} not found")
  endif()
  set(near "")
  if(NOT ARG_EXPLICIT_MODULES)
    get_filename_component(dir "${src}" DIRECTORY)
    file(GLOB_RECURSE near CONFIGURE_DEPENDS "${dir}/*.relic")
    file(TO_CMAKE_PATH "${CMAKE_BINARY_DIR}" bin)
    list(FILTER near EXCLUDE REGEX "^${bin}/")
  endif()
  file(GLOB std CONFIGURE_DEPENDS ${std_source}/*.relic)
  file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/relic_programs)
  set(c ${CMAKE_CURRENT_BINARY_DIR}/relic_programs/${name}.c)
  add_custom_command(OUTPUT ${c}
    COMMAND ${compiler_env} ${compiler_command} ${src} -o ${c}
    DEPENDS ${compiler} ${src} ${near} ${std} ${ARG_DEPENDS}
    COMMENT "relicc ${file}"
    VERBATIM)
  add_executable(${name} ${c})
  if(ARG_GRAPHICS AND TARGET ${runtime_gfx})
    target_link_libraries(${name} PRIVATE ${runtime_gfx})
  else()
    if(ARG_GRAPHICS)
      message(STATUS "relic_add_program(${name}): no SDL2 graphics (configure with -DRELIC_C_SDL=ON); using the stub")
    endif()
    target_link_libraries(${name} PRIVATE ${runtime})
  endif()
  relic_c_target(${name})
  if(ARG_INSTALL OR DEFINED ARG_INSTALL_DESTINATION OR DEFINED ARG_INSTALL_COMPONENT)
    if(DEFINED ARG_INSTALL_DESTINATION)
      set(destination "${ARG_INSTALL_DESTINATION}")
    else()
      include(GNUInstallDirs)
      set(destination "${CMAKE_INSTALL_BINDIR}")
    endif()
    set(install_options RUNTIME DESTINATION "${destination}")
    if(DEFINED ARG_INSTALL_COMPONENT)
      list(APPEND install_options COMPONENT "${ARG_INSTALL_COMPONENT}")
    endif()
    install(TARGETS "${name}" ${install_options})
  endif()
endfunction()
