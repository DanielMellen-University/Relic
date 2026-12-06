file(MAKE_DIRECTORY "${BUILD}")
file(WRITE "${BUILD}/main.relic" "print(1)\n")
function(expect_failure args diagnostic)
  file(WRITE "${BUILD}/CMakeLists.txt"
    "cmake_minimum_required(VERSION 3.16)\nproject(invalid LANGUAGES C)\n"
    "add_executable(relicc IMPORTED)\ninclude(\"${RELIC}/cmake/Relic.cmake\")\n"
    "relic_add_program(invalid main.relic ${args})\n")
  execute_process(COMMAND "${CMAKE_COMMAND}" -S "${BUILD}" -B "${BUILD}/build"
    OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE code)
  if(code EQUAL 0 OR NOT err MATCHES "${diagnostic}")
    message(FATAL_ERROR "Expected a configuration error for ${args}\n${out}${err}")
  endif()
endfunction()
expect_failure(INSTAL "unknown arguments: INSTAL")
expect_failure(INSTALL_DESTINATION "missing values for INSTALL_DESTINATION")
