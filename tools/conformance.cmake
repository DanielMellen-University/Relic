# Shared conformance corpus runner.
#   cmake -DSRC=source/dir -DCASES=tests/conformance/cases
#         [-DRELIC=path/to/relic] [-DCOMPILED="name=path;name=path"]
#         -P tools/conformance.cmake
#
# Every case in CASES is name.relic plus name.out, name.err and name.code:
# the exact stdout, stderr and exit code every engine must give. An
# optional name.in is fed on stdin; without it the program gets empty
# input. The engines are the bytecode VM (relic FILE), the tree-walker
# (relic --tree FILE), the self-hosted interpreter (relic
# selfhost/run.relic FILE) and the compiled C program (one executable per
# case, passed in COMPILED). Without RELIC the first three are
# unavailable; without a compiled executable for a case the compiled
# engine is unavailable for it. The report names the unavailable engines
# and why, so a C-only build and a host build each say what they ran.
#
# An intentional difference for one engine is recorded beside the case as
# name.ENGINE.out, name.ENGINE.err, name.ENGINE.code and
# name.ENGINE.reason (ENGINE is vm, tree, selfhost or compiled; the
# reason says why that engine differs). That engine must then match the
# recorded result exactly, and it must still differ from the shared
# result: a recorded difference that disappears fails, so the record
# cannot go stale when an engine is fixed.
#
# A mismatch names the case, the engine and the first differing output
# (stdout, then stderr, then exit code), with the character where the
# text first differs and both texts in full.

if(NOT SRC OR NOT CASES)
  message(FATAL_ERROR "conformance: pass -DSRC=source/dir -DCASES=case/dir")
endif()
set(engines vm tree selfhost compiled)

# Which engines this build can run, and why the rest cannot.
set(available "")
set(unavailable "")
if(RELIC)
  if(NOT EXISTS "${RELIC}")
    message(FATAL_ERROR "conformance: RELIC does not exist: ${RELIC}")
  endif()
  list(APPEND available vm tree selfhost)
else()
  list(APPEND unavailable "vm (no host in this build)" "tree (no host in this build)"
    "selfhost (no host in this build)")
endif()
if(COMPILED)
  list(APPEND available compiled)
else()
  list(APPEND unavailable "compiled (no compiled cases in this build)")
endif()
if(NOT available)
  message(FATAL_ERROR "conformance: no engine is available in this build")
endif()
string(REPLACE ";" ", " available_text "${available}")
if(unavailable)
  string(REPLACE ";" ", " unavailable_text "${unavailable}")
else()
  set(unavailable_text "none")
endif()
message("conformance engines available: ${available_text}")
message("conformance engines unavailable: ${unavailable_text}")

# Compiled executables arrive as name=path entries.
foreach(entry ${COMPILED})
  string(FIND "${entry}" "=" cut)
  string(SUBSTRING "${entry}" 0 ${cut} entry_name)
  math(EXPR cut "${cut}+1")
  string(SUBSTRING "${entry}" ${cut} -1 entry_path)
  set(compiled_${entry_name} "${entry_path}")
endforeach()

function(read_expected path out_var)
  file(READ "${path}" text)
  string(REPLACE "\r\n" "\n" text "${text}")
  set(${out_var} "${text}" PARENT_SCOPE)
endfunction()

function(normalize text out_var)
  string(REPLACE "\r\n" "\n" text "${text}")
  # Error text names the case file; keep only its base name, with either
  # slash, the way the golden runner does.
  string(REPLACE "\\" "/" fwd "${CASES}")
  string(REPLACE "/" "\\" back "${CASES}")
  string(REPLACE "${fwd}/" "" text "${text}")
  string(REPLACE "${back}\\" "" text "${text}")
  string(REPLACE "${CASES}/" "" text "${text}")
  string(REPLACE "${CASES}\\" "" text "${text}")
  # A compiled case names its source as it was passed to the compiler,
  # which may be relative to the source root instead of absolute.
  get_filename_component(cases_base "${CASES}" NAME)
  string(REGEX REPLACE "(^|\n)[^ \n]*/${cases_base}/" "\\1" text "${text}")
  set(${out_var} "${text}" PARENT_SCOPE)
endfunction()

# First character index where a and b differ. Only called when they do.
function(first_diff a b out_var)
  string(LENGTH "${a}" len_a)
  string(LENGTH "${b}" len_b)
  set(n ${len_a})
  if(len_b LESS n)
    set(n ${len_b})
  endif()
  set(at ${n})
  if(n GREATER 0)
    math(EXPR last "${n}-1")
    foreach(i RANGE ${last})
      string(SUBSTRING "${a}" ${i} 1 char_a)
      string(SUBSTRING "${b}" ${i} 1 char_b)
      if(NOT char_a STREQUAL char_b)
        set(at ${i})
        break()
      endif()
    endforeach()
  endif()
  set(${out_var} ${at} PARENT_SCOPE)
endfunction()

file(GLOB case_files ${CASES}/*.relic)
list(SORT case_files)
if(NOT case_files)
  message(FATAL_ERROR "conformance: no cases in ${CASES}")
endif()

# A difference record must name a real case and engine.
file(GLOB reason_files ${CASES}/*.reason)
foreach(reason_file ${reason_files})
  get_filename_component(stem "${reason_file}" NAME)
  string(REGEX REPLACE "\\.reason$" "" stem "${stem}")
  string(REGEX REPLACE "\\.[^.]*$" "" reason_case "${stem}")
  string(REGEX REPLACE "^.*\\." "" reason_engine "${stem}")
  list(FIND engines "${reason_engine}" engine_at)
  if(NOT EXISTS "${CASES}/${reason_case}.relic" OR engine_at EQUAL -1)
    message(FATAL_ERROR "conformance: stray difference record ${reason_file}")
  endif()
endforeach()

set(failures 0)
set(runs 0)
set(recorded 0)
foreach(case_file ${case_files})
  get_filename_component(name "${case_file}" NAME_WE)
  foreach(ext out err code)
    if(NOT EXISTS "${CASES}/${name}.${ext}")
      message(FATAL_ERROR "conformance: case ${name} has no ${name}.${ext}")
    endif()
  endforeach()
  read_expected("${CASES}/${name}.out" want_out)
  read_expected("${CASES}/${name}.err" want_err)
  read_expected("${CASES}/${name}.code" want_code)
  string(STRIP "${want_code}" want_code)
  if(NOT want_code MATCHES "^[0-9]+$")
    message(FATAL_ERROR "conformance: case ${name} has a bad exit code: '${want_code}'")
  endif()
  set(stdin_file ${SRC}/tools/empty.in)
  if(EXISTS "${CASES}/${name}.in")
    set(stdin_file "${CASES}/${name}.in")
  endif()

  foreach(engine ${available})
    # The expected result for this engine: the shared one, or its
    # recorded difference.
    set(exp_out "${want_out}")
    set(exp_err "${want_err}")
    set(exp_code "${want_code}")
    set(has_record FALSE)
    foreach(ext out err code reason)
      if(EXISTS "${CASES}/${name}.${engine}.${ext}")
        set(has_record TRUE)
      endif()
    endforeach()
    if(has_record)
      foreach(ext out err code reason)
        if(NOT EXISTS "${CASES}/${name}.${engine}.${ext}")
          message(FATAL_ERROR
            "conformance: case ${name} engine ${engine} records a difference but has no ${name}.${engine}.${ext}")
        endif()
      endforeach()
      read_expected("${CASES}/${name}.${engine}.out" exp_out)
      read_expected("${CASES}/${name}.${engine}.err" exp_err)
      read_expected("${CASES}/${name}.${engine}.code" exp_code)
      string(STRIP "${exp_code}" exp_code)
      read_expected("${CASES}/${name}.${engine}.reason" reason)
      string(STRIP "${reason}" reason)
      if(NOT reason)
        message(FATAL_ERROR
          "conformance: case ${name} engine ${engine} records a difference with no reason")
      endif()
      if(exp_out STREQUAL want_out AND exp_err STREQUAL want_err AND exp_code STREQUAL want_code)
        message(FATAL_ERROR
          "conformance: case ${name} engine ${engine} records a difference that is the shared result")
      endif()
      math(EXPR recorded "${recorded}+1")
    endif()

    if(engine STREQUAL "vm")
      set(command ${RELIC} ${case_file})
    elseif(engine STREQUAL "tree")
      set(command ${RELIC} --tree ${case_file})
    elseif(engine STREQUAL "selfhost")
      set(command ${RELIC} ${SRC}/selfhost/run.relic ${case_file})
    else()
      if(NOT DEFINED compiled_${name})
        message("conformance: case ${name} engine compiled unavailable (no executable for this case)")
        continue()
      endif()
      set(command ${CMAKE_COMMAND} -E env RELIC_LEAK_CHECK=1 ${compiled_${name}})
    endif()
    execute_process(COMMAND ${command}
      INPUT_FILE ${stdin_file}
      WORKING_DIRECTORY ${CASES}
      OUTPUT_VARIABLE got_out
      ERROR_VARIABLE got_err
      RESULT_VARIABLE got_code
      TIMEOUT 60)
    normalize("${got_out}" got_out)
    normalize("${got_err}" got_err)
    math(EXPR runs "${runs}+1")

    if(has_record AND got_out STREQUAL want_out AND got_err STREQUAL want_err
        AND got_code STREQUAL want_code)
      message("conformance mismatch: case=${name} engine=${engine} "
        "first differing output: recorded difference disappeared "
        "(the engine now gives the shared result; reason was: ${reason})")
      math(EXPR failures "${failures}+1")
      continue()
    endif()
    if(NOT got_out STREQUAL exp_out)
      first_diff("${exp_out}" "${got_out}" at)
      message("conformance mismatch: case=${name} engine=${engine} "
        "first differing output: stdout at character ${at}\n"
        "--- want stdout\n${exp_out}--- got stdout\n${got_out}--- end")
      math(EXPR failures "${failures}+1")
    elseif(NOT got_err STREQUAL exp_err)
      first_diff("${exp_err}" "${got_err}" at)
      message("conformance mismatch: case=${name} engine=${engine} "
        "first differing output: stderr at character ${at}\n"
        "--- want stderr\n${exp_err}--- got stderr\n${got_err}--- end")
      math(EXPR failures "${failures}+1")
    elseif(NOT got_code STREQUAL exp_code)
      message("conformance mismatch: case=${name} engine=${engine} "
        "first differing output: exit code (want ${exp_code}, got ${got_code})")
      math(EXPR failures "${failures}+1")
    endif()
  endforeach()
endforeach()

list(LENGTH case_files case_count)
message("conformance: ${case_count} cases, ${runs} engine runs, "
  "${recorded} recorded differences checked, ${failures} mismatches")
message("conformance engines unavailable: ${unavailable_text}")
if(failures GREATER 0)
  message(FATAL_ERROR "conformance: ${failures} mismatches")
endif()
