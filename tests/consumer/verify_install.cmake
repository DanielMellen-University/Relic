string(RANDOM LENGTH 12 prefix_id)
set(prefix "${BUILD}/install-check/${prefix_id}")
set(install_args --install "${BUILD}")
if(NOT CONFIG STREQUAL "")
  list(APPEND install_args --config "${CONFIG}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" ${install_args} --prefix "${prefix}"
  RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT code EQUAL 0 OR NOT EXISTS "${prefix}/${HELLO}")
  message(FATAL_ERROR "Expected ${HELLO} in staged install (exit ${code})\n${out}${err}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -E env "RELIC_STD=${prefix}/no-stdlib"
  "${prefix}/${HELLO}" WORKING_DIRECTORY "${prefix}"
  RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
string(REPLACE "\r\n" "\n" out "${out}")
if(NOT code EQUAL 0 OR NOT out STREQUAL "hello from a consuming project\nHELLO\n" OR NOT err STREQUAL "")
  message(FATAL_ERROR "Installed executable did not run as expected (exit ${code})\n${out}${err}")
endif()
if(NOT EXISTS "${prefix}/${REPORT}")
  message(FATAL_ERROR "Expected ${REPORT} in staged install\n${out}")
endif()

set(component_prefix "${prefix}/component")
execute_process(COMMAND "${CMAKE_COMMAND}" ${install_args}
  --prefix "${component_prefix}" --component reporting
  RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT code EQUAL 0 OR NOT EXISTS "${component_prefix}/${REPORT}" OR EXISTS "${component_prefix}/${HELLO}")
  message(FATAL_ERROR "Expected only ${REPORT} in the reporting component (exit ${code})\n${out}${err}")
endif()
