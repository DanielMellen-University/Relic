set(build_args --build "${BUILD}" --parallel 1 --target consumer_generated)
if(NOT CONFIG STREQUAL "")
  list(APPEND build_args --config "${CONFIG}")
endif()

file(WRITE "${SEED}" "fun label() = \"the rebuilt module\"\n")
execute_process(COMMAND "${CMAKE_COMMAND}" ${build_args}
  RESULT_VARIABLE build_code OUTPUT_VARIABLE build_out ERROR_VARIABLE build_err)
execute_process(COMMAND "${APP}"
  RESULT_VARIABLE app_code OUTPUT_VARIABLE app_out ERROR_VARIABLE app_err)
string(REPLACE "\r\n" "\n" app_out "${app_out}")

configure_file("${SEED_TEMPLATE}" "${SEED}" COPYONLY)
execute_process(COMMAND "${CMAKE_COMMAND}" ${build_args}
  RESULT_VARIABLE restore_code OUTPUT_VARIABLE restore_out ERROR_VARIABLE restore_err)
if(NOT restore_code EQUAL 0)
  message(FATAL_ERROR "Could not restore the original consumer fixture\n${restore_out}${restore_err}")
endif()
if(NOT build_code EQUAL 0 OR NOT app_code EQUAL 0 OR NOT app_out STREQUAL "hello from the rebuilt module\n")
  message(FATAL_ERROR "Expected the changed module after rebuilding\n${build_out}${build_err}${app_out}${app_err}")
endif()
