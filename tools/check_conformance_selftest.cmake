# The conformance runner must fail on a deliberately mismatched fixture
# and on a recorded difference that has disappeared.
#   cmake -DSRC=source/dir [-DRELIC=path/to/relic]
#         [-DCOMPILED="name=path;name=path"]
#         -P tools/check_conformance_selftest.cmake
# COMPILED holds the compiled fixtures (bad_stdout and stale_diff) in a
# build with the C runtime; a host build runs them on the host engines.

function(expect_runner_failure label cases pattern)
  set(args -DSRC=${SRC} -DCASES=${cases})
  if(RELIC)
    list(APPEND args -DRELIC=${RELIC})
  endif()
  if(COMPILED)
    # Keep the name=path entries in one -D argument for the runner.
    string(REPLACE ";" "\\;" compiled_arg "${COMPILED}")
    list(APPEND args "-DCOMPILED=${compiled_arg}")
  endif()
  execute_process(COMMAND ${CMAKE_COMMAND} ${args}
      -P ${SRC}/tools/conformance.cmake
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    RESULT_VARIABLE code
    TIMEOUT 120)
  set(report "${out}\n${err}")
  if(code EQUAL 0)
    message(FATAL_ERROR
      "conformance self-test: ${label} passed but must fail\n${report}")
  endif()
  if(NOT report MATCHES "${pattern}")
    message(FATAL_ERROR
      "conformance self-test: ${label} failed without naming the case, "
      "engine and first differing output\n${report}")
  endif()
  message("conformance self-test: ${label} fails as it must")
endfunction()

expect_runner_failure("mismatched fixture"
  ${SRC}/tests/conformance/selftest/mismatch
  "conformance mismatch: case=bad_stdout engine=(vm|tree|selfhost|compiled) first differing output: stdout")
expect_runner_failure("disappeared recorded difference"
  ${SRC}/tests/conformance/selftest/stale_diff
  "conformance mismatch: case=stale_diff engine=(vm|tree|selfhost|compiled) first differing output: recorded difference disappeared")
