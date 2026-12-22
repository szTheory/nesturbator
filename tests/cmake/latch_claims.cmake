cmake_minimum_required(VERSION 3.25)

# The latch-board claim ladder binds the documented claims to registered,
# enabled tests. Full CI supplies the proof that the tests pass.
#
# The negative control is a shape, not a list: a new board's control needs no
# edit here. The deferred registration guard still rejects a name no test
# registers, so the shape only says the name is a well-formed control.
set(NESTURBATOR_LATCH_CLAIM_NEGATIVE_REGEX
  "^(latch\\.negative\\.[a-z0-9_]+|latch\\.claims\\.self_test|hash\\.inventory\\.self_test)$")

# tests/CMakeLists.txt registers the full hash writer only outside the
# short-runs preset used by asan. A registered name must still be enabled.
set(NESTURBATOR_LATCH_SHORT_RUNS_TESTS runner.write_hashes.content)

# Returns the data lines (non-empty, not starting with #) in file order.
function(nesturbator_latch_claim_lines path out_lines out_error)
  set(${out_lines} "" PARENT_SCOPE)
  set(${out_error} "" PARENT_SCOPE)
  if(NOT EXISTS "${path}")
    set(${out_error} "${path} does not exist" PARENT_SCOPE)
    return()
  endif()
  file(STRINGS "${path}" lines)
  set(data "")
  foreach(line IN LISTS lines)
    if(line MATCHES "^[ \t]*$" OR line MATCHES "^#")
      continue()
    endif()
    if(line MATCHES "[;|]")
      set(${out_error} "a claim row contains a semicolon or a vertical bar" PARENT_SCOPE)
      return()
    endif()
    list(APPEND data "${line}")
  endforeach()
  if(NOT data)
    set(${out_error} "${path} has no claim rows" PARENT_SCOPE)
    return()
  endif()
  set(${out_lines} "${data}" PARENT_SCOPE)
endfunction()

# Validates the ladder's shape: six non-empty columns, unique ids in sorted
# order, and a negative control that names a registered latch.negative.* test or
# the existing-hash self-test. Registration itself is the guard's job.
function(nesturbator_latch_claims_check path out_error)
  set(${out_error} "" PARENT_SCOPE)
  nesturbator_latch_claim_lines("${path}" lines error)
  if(error)
    set(${out_error} "${error}" PARENT_SCOPE)
    return()
  endif()
  set(ids "")
  foreach(line IN LISTS lines)
    string(REPLACE "\t" ";" fields "${line}")
    list(LENGTH fields count)
    if(NOT count EQUAL 6)
      set(${out_error} "a claim row has ${count} columns, expected 6" PARENT_SCOPE)
      return()
    endif()
    foreach(index RANGE 0 5)
      list(GET fields ${index} cell)
      string(STRIP "${cell}" cell)
      if(cell STREQUAL "")
        set(${out_error} "a claim row has an empty column ${index}" PARENT_SCOPE)
        return()
      endif()
    endforeach()
    list(GET fields 0 id)
    list(GET fields 3 negative)
    if(id IN_LIST ids)
      set(${out_error} "duplicate claim id ${id}" PARENT_SCOPE)
      return()
    endif()
    if(NOT negative MATCHES "${NESTURBATOR_LATCH_CLAIM_NEGATIVE_REGEX}")
      set(${out_error} "claim ${id} names an unregistered negative control ${negative}"
        PARENT_SCOPE)
      return()
    endif()
    list(APPEND ids "${id}")
  endforeach()
  set(sorted_ids ${ids})
  # Compare numeric runs by value, so an unpadded id (BOARD-18-2) orders before
  # BOARD-18-10 while the displayed ids stay readable.
  list(SORT sorted_ids COMPARE NATURAL)
  if(NOT "${ids}" STREQUAL "${sorted_ids}")
    set(${out_error} "claim ids are not sorted" PARENT_SCOPE)
    return()
  endif()
endfunction()

# The configure-time guard: every proving and negative name must be a test in
# this directory's TESTS property and must not be disabled.
function(nesturbator_latch_claim_guard path)
  nesturbator_latch_claims_check("${path}" error)
  if(error)
    message(FATAL_ERROR "latch claims: ${error}")
  endif()
  get_property(tests DIRECTORY PROPERTY TESTS)
  nesturbator_latch_claim_lines("${path}" lines error)
  foreach(line IN LISTS lines)
    string(REPLACE "\t" ";" fields "${line}")
    list(GET fields 0 id)
    foreach(index IN ITEMS 2 3)
      list(GET fields ${index} name)
      if(NOT name IN_LIST tests)
        if(NESTURBATOR_SHORT_RUNS AND name IN_LIST NESTURBATOR_LATCH_SHORT_RUNS_TESTS)
          continue()
        endif()
        message(FATAL_ERROR "latch claims: ${id} names ${name}, which is not registered")
      endif()
      get_test_property(${name} DISABLED disabled)
      if(disabled)
        message(FATAL_ERROR "latch claims: ${id} names ${name}, which is disabled")
      endif()
    endforeach()
  endforeach()
endfunction()

# ---- script mode ----
if(NOT CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  return()
endif()

if(SELFTEST)
  foreach(required IN ITEMS CLAIMS CLAIMS_CMAKE WORK GENERATOR MAKE_PROGRAM)
    if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
      message(FATAL_ERROR "latch_claims self-test: -D${required}=<value> is required")
    endif()
  endforeach()
  file(REMOVE_RECURSE "${WORK}")
  file(MAKE_DIRECTORY "${WORK}")
  file(READ "${CLAIMS}" base)

  function(expect_check_error name content wanted)
    file(WRITE "${WORK}/${name}.tsv" "${content}")
    nesturbator_latch_claims_check("${WORK}/${name}.tsv" error)
    if(NOT error)
      message(FATAL_ERROR "latch_claims self-test: accepted ${name}")
    endif()
    if(NOT error MATCHES "${wanted}")
      message(FATAL_ERROR "latch_claims self-test: ${name} rejected for the wrong reason: ${error}")
    endif()
  endfunction()

  function(expect_check_ok name content)
    file(WRITE "${WORK}/${name}.tsv" "${content}")
    nesturbator_latch_claims_check("${WORK}/${name}.tsv" error)
    if(error)
      message(FATAL_ERROR "latch_claims self-test: rejected ${name}: ${error}")
    endif()
  endfunction()

  # A complete row with one empty column, and a row with the wrong width.
  expect_check_error(empty "" "no claim rows")
  expect_check_error(short_row "BOARD-02-01\tclaim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\n"
    "expected 6")
  expect_check_error(empty_limits
    "BOARD-02-01\tclaim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\t\n" "empty column 5")
  expect_check_error(empty_proving
    "BOARD-02-01\tclaim\t\tlatch.negative.m66\tNESdev\tlimit\n" "empty column 2")
  # A new negative name is accepted by the shape check; only the registration
  # guard decides whether a test exists. The unregistered case is proven below.
  expect_check_ok(negative_shape
    "BOARD-02-01\tclaim\tcore.mapper_latch\tlatch.negative.other\tNESdev\tlimit\n")
  # The id sort compares numeric runs by value. A two-digit pair orders the same
  # either way, so the proof is the unpadded pair: the natural order is accepted
  # and the lexicographic order is rejected.
  set(natural_order "BOARD-18-2\tclaim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\tlimit\nBOARD-18-10\tclaim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\tlimit\n")
  expect_check_ok(numeric_order "${natural_order}")
  set(lexicographic_order "BOARD-18-10\tclaim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\tlimit\nBOARD-18-2\tclaim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\tlimit\n")
  expect_check_error(numeric_order_reversed "${lexicographic_order}" "not sorted")
  expect_check_error(semicolon
    "BOARD-02-01\ta;claim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\tlimit\n"
    "a claim row contains a semicolon or a vertical bar")
  expect_check_error(vertical_bar
    "BOARD-02-01\ta|claim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\tlimit\n"
    "a claim row contains a semicolon or a vertical bar")
  expect_check_error(duplicate "${base}\n${base}" "duplicate claim id")
  set(unsorted_rows "BOARD-02-02\tclaim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\tlimit\nBOARD-02-01\tclaim\tcore.mapper_latch\tlatch.negative.m66\tNESdev\tlimit\n")
  expect_check_error(unsorted "${unsorted_rows}" "not sorted")
  nesturbator_latch_claims_check("${CLAIMS}" error)
  if(error)
    message(FATAL_ERROR "latch_claims self-test: rejected the real ladder: ${error}")
  endif()

  # The guard in a scratch project: the same rows with stub tests, one name
  # omitted or renamed, one disabled. Each mutation must fail for its reason.
  file(WRITE "${WORK}/guard/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.25)
project(latch_claim_guard LANGUAGES NONE)
enable_testing()
foreach(required IN ITEMS CLAIMS CLAIMS_CMAKE)
  if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
    message(FATAL_ERROR "latch claim guard self-test needs ${required}")
  endif()
endforeach()
include("${CLAIMS_CMAKE}")
file(STRINGS "${CLAIMS}" raw_lines)
set(names "")
foreach(line IN LISTS raw_lines)
  if(line MATCHES "^[ \t]*$" OR line MATCHES "^#")
    continue()
  endif()
  string(REPLACE "\t" ";" fields "${line}")
  list(GET fields 2 proving)
  list(GET fields 3 negative)
  list(APPEND names "${proving}" "${negative}")
endforeach()
list(REMOVE_DUPLICATES names)
foreach(name IN LISTS names)
  if(name STREQUAL OMIT)
    continue()
  endif()
  if(name STREQUAL RENAME_FROM)
    add_test(NAME "${RENAME_TO}" COMMAND "${CMAKE_COMMAND}" -E true)
  else()
    add_test(NAME "${name}" COMMAND "${CMAKE_COMMAND}" -E true)
  endif()
endforeach()
if(NOT DISABLE STREQUAL "")
  set_tests_properties("${DISABLE}" PROPERTIES DISABLED TRUE)
endif()
cmake_language(DEFER CALL nesturbator_latch_claim_guard "${CLAIMS}")
]=])

  function(configure_guard name claims omit rename_from rename_to disable short_runs)
    execute_process(COMMAND "${CMAKE_COMMAND}"
      -S "${WORK}/guard" -B "${WORK}/guard-build-${name}"
      -G "${GENERATOR}" "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}"
      "-DCLAIMS=${claims}" "-DCLAIMS_CMAKE=${CLAIMS_CMAKE}"
      "-DOMIT=${omit}" "-DRENAME_FROM=${rename_from}" "-DRENAME_TO=${rename_to}"
      "-DDISABLE=${disable}" "-DNESTURBATOR_SHORT_RUNS=${short_runs}"
      RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    string(REGEX REPLACE "[ \t\r\n]+" " " flat "${out} ${err}")
    set(guard_rc ${rc} PARENT_SCOPE)
    set(guard_text "${flat}" PARENT_SCOPE)
  endfunction()

  function(expect_guard_ok name claims omit rename_from rename_to disable short_runs)
    configure_guard(${name} "${claims}" "${omit}" "${rename_from}" "${rename_to}" "${disable}"
      "${short_runs}")
    if(NOT guard_rc EQUAL 0)
      message(FATAL_ERROR "latch_claims self-test: guard rejected ${name}: ${guard_text}")
    endif()
  endfunction()

  function(expect_guard_fail name claims omit rename_from rename_to disable short_runs wanted)
    configure_guard(${name} "${claims}" "${omit}" "${rename_from}" "${rename_to}" "${disable}"
      "${short_runs}")
    if(guard_rc EQUAL 0)
      message(FATAL_ERROR "latch_claims self-test: guard accepted ${name}")
    endif()
    if(NOT guard_text MATCHES "${wanted}")
      message(FATAL_ERROR "latch_claims self-test: ${name} failed for the wrong reason: ${guard_text}")
    endif()
  endfunction()

  expect_guard_ok(control "${CLAIMS}" "" "" "" "" OFF)
  expect_guard_fail(dropped "${CLAIMS}" "core.mapper_latch" "" "" "" OFF
    "core\\.mapper_latch, which is not registered")
  expect_guard_fail(renamed "${CLAIMS}" "" "core.mapper_latch" "core.mapper_latch_renamed" "" OFF
    "core\\.mapper_latch, which is not registered")
  expect_guard_fail(disabled_negative "${CLAIMS}" "" "" "" "latch.negative.m66" OFF
    "latch\\.negative\\.m66, which is disabled")
  expect_guard_fail(disabled_proving "${CLAIMS}" "" "" "" "core.mapper_latch" OFF
    "core\\.mapper_latch, which is disabled")
  expect_guard_ok(short_run_omission "${CLAIMS}" "runner.write_hashes.content" "" "" "" ON)
  expect_guard_fail(short_run_wrong_omission "${CLAIMS}" "core.mapper_latch" "" "" "" ON
    "core\\.mapper_latch, which is not registered")
  expect_guard_fail(full_run_hash_omission "${CLAIMS}" "runner.write_hashes.content" "" "" "" OFF
    "runner\\.write_hashes\\.content, which is not registered")
  expect_guard_fail(short_run_disabled_hash "${CLAIMS}" "" "" "" "runner.write_hashes.content" ON
    "runner\\.write_hashes\\.content, which is disabled")
  # The shape accepts latch.negative.other; the guard must reject it when no
  # test registers that name.
  string(REPLACE "latch.negative.m11" "latch.negative.other" unregistered_negative "${base}")
  file(WRITE "${WORK}/unregistered-negative.tsv" "${unregistered_negative}")
  expect_guard_fail(unregistered_negative "${WORK}/unregistered-negative.tsv"
    "latch.negative.other" "" "" "" OFF
    "latch\\.negative\\.other, which is not registered")
  message(STATUS "latch_claims self-test: shape and guard controls passed")
  return()
endif()

if(NOT DEFINED CLAIMS)
  message(FATAL_ERROR "latch_claims: -DCLAIMS=<path> is required")
endif()
nesturbator_latch_claims_check("${CLAIMS}" error)
if(error)
  message(FATAL_ERROR "latch_claims: ${error}")
endif()
message(STATUS "latch_claims: ok")
