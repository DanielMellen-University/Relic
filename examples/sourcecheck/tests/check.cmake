file(MAKE_DIRECTORY "${TMP}")
file(WRITE "${TMP}/clean.relic" "print(1)\n")
file(WRITE "${TMP}/scope.relic" "print(unbound)\n")
file(WRITE "${TMP}/syntax.relic" "if\n    print(1)\n")
file(WRITE "${TMP}/-option.relic" "print(1)\n")

function(expect label expected_code expected_out expected_err)
  execute_process(COMMAND "${CMAKE_COMMAND}" -E env RELIC_LEAK_CHECK=1
    "${EXE}" ${ARGN} WORKING_DIRECTORY "${TMP}" RESULT_VARIABLE code
    OUTPUT_VARIABLE out ERROR_VARIABLE err)
  string(REPLACE "\r\n" "\n" out "${out}")
  string(REPLACE "\r\n" "\n" err "${err}")
  if(NOT "${code}" STREQUAL "${expected_code}" OR NOT "${out}" STREQUAL "${expected_out}" OR NOT "${err}" STREQUAL "${expected_err}")
    message(FATAL_ERROR "${label}: exit ${code} (expected ${expected_code})\nstdout: ${out}\nexpected: ${expected_out}\nstderr: ${err}\nexpected: ${expected_err}")
  endif()
endfunction()

expect(clean 0 "" "" clean.relic)
expect(scope 1 "" "scope.relic:1:7: warning: 'unbound' is not defined\n" scope.relic)
expect(syntax 1 "" "syntax.relic:1:3: error: expected an expression, got end of line\n" syntax.relic)
expect(mixed 2 "" "scope.relic:1:7: warning: 'unbound' is not defined\nmissing.relic: error: cannot read file\n" scope.relic missing.relic)
expect(no_args 2 "" "sourcecheck: provide at least one file\n")
expect(dash_name 0 "" "" -- -option.relic)
