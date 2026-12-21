cmake_minimum_required(VERSION 3.25)

# Prove that the four session shards together run exactly the CONTROL=all case
# list: the union equals the all list as a multiset, no case repeats across
# shards, and the shard count equals the all count. A case can then leave the
# matrix only by leaving the one ordered case table in test_state_session.sh.
#
# The list proof alone comes from the table, so it cannot see a renamed
# `case_selected <name>` call. session_binding closes that: it parses the table
# and every case_selected name out of the same script text and requires exact
# set equality, and it refuses a readiness-controls row because those bands
# belong to the dedicated RUN_SERIAL readiness test.
#
#   cmake -DSCRIPT=<test_state_session.sh> -DDRIVER=<state_session.sh>
#         -DFRAME_INDEX=<frame_index> -DWORK=<dir>
#         -DCMAKE_COMMAND=<cmake> -DRUN_RETROARCH=<run_retroarch.cmake>
#         "-DSHARDS=a;b;c;d" -P tests/cmake/session_shards.cmake
#
#   cmake -DSELFTEST=ON -DSCRIPT=<test_state_session.sh> -DWORK=<scratch> \
#         -P tests/cmake/session_shards.cmake

# Exact set equality between CASE_TABLE names and every case_selected name in
# the same script text, or "" when they agree.
function(session_binding script_text out_error)
  string(REGEX MATCH "CASE_TABLE='[^']*'" table_block "${script_text}")
  if(NOT table_block)
    set(${out_error} "CASE_TABLE='...' not found in the session script" PARENT_SCOPE)
    return()
  endif()
  string(REGEX REPLACE "^CASE_TABLE='([^']*)'$" "\\1" table_body "${table_block}")

  set(table_names "")
  string(REPLACE "\n" ";" table_lines "${table_body}")
  foreach(line IN LISTS table_lines)
    string(STRIP "${line}" row)
    if(row STREQUAL "")
      continue()
    endif()
    if(NOT row MATCHES "^([A-Za-z0-9-]+)[ \t]+([A-Za-z0-9-]+)$")
      set(${out_error} "CASE_TABLE row is not '<name> <shard>': ${row}" PARENT_SCOPE)
      return()
    endif()
    set(name "${CMAKE_MATCH_1}")
    if(name STREQUAL "readiness-controls")
      set(${out_error} "CASE_TABLE must not contain readiness-controls: the readiness bands belong to the dedicated RUN_SERIAL retroarch.session.readiness test" PARENT_SCOPE)
      return()
    endif()
    if(name IN_LIST table_names)
      set(${out_error} "CASE_TABLE repeats the name ${name}" PARENT_SCOPE)
      return()
    endif()
    list(APPEND table_names "${name}")
  endforeach()

  string(REGEX MATCHALL "case_selected ([A-Za-z0-9-]+)" selected_matches "${script_text}")
  set(selected_names "")
  foreach(match IN LISTS selected_matches)
    string(REGEX REPLACE "^case_selected " "" name "${match}")
    list(APPEND selected_names "${name}")
  endforeach()
  list(REMOVE_DUPLICATES selected_names)

  set(sorted_table "${table_names}")
  list(SORT sorted_table)
  set(sorted_selected "${selected_names}")
  list(SORT sorted_selected)
  if(NOT sorted_table STREQUAL sorted_selected)
    set(${out_error} "CASE_TABLE names (${sorted_table}) do not equal the case_selected names (${sorted_selected})" PARENT_SCOPE)
    return()
  endif()
  set(${out_error} "" PARENT_SCOPE)
endfunction()

if(SELFTEST)
  if(NOT SCRIPT OR NOT WORK)
    message(FATAL_ERROR "session_shards self-test: SCRIPT and WORK are required")
  endif()
  if(NOT EXISTS "${SCRIPT}")
    message(FATAL_ERROR "session_shards self-test: SCRIPT is missing: ${SCRIPT}")
  endif()
  file(MAKE_DIRECTORY "${WORK}")
  file(READ "${SCRIPT}" real_text)

  session_binding("${real_text}" real_error)
  if(real_error)
    message(FATAL_ERROR "session_shards self-test: the real script fails the binding: ${real_error}")
  endif()

  function(expect_mutation label mutated_text token)
    session_binding("${mutated_text}" mutation_error)
    if(NOT mutation_error)
      message(FATAL_ERROR "session_shards self-test ${label}: the mutation passed but must fail")
    endif()
    string(FIND "${mutation_error}" "${token}" position)
    if(position EQUAL -1)
      message(FATAL_ERROR "session_shards self-test ${label}: expected '${token}' in '${mutation_error}'")
    endif()
  endfunction()

  string(REPLACE "case_selected wrong-readiness" "case_selected wrong-readiness-renamed"
    renamed "${real_text}")
  if(renamed STREQUAL real_text)
    message(FATAL_ERROR "session_shards self-test rename: the mutation changed nothing")
  endif()
  expect_mutation(rename "${renamed}" "wrong-readiness-renamed")

  string(REPLACE "\ntracer-prefix interruption\n" "\n" dropped "${real_text}")
  if(dropped STREQUAL real_text)
    message(FATAL_ERROR "session_shards self-test dropped-row: the mutation changed nothing")
  endif()
  expect_mutation(dropped-row "${dropped}" "tracer-prefix")

  string(REPLACE "\ntracer-prefix interruption\n"
    "\ntracer-prefix interruption\ntracer-prefix interruption\n"
    duplicated "${real_text}")
  if(duplicated STREQUAL real_text)
    message(FATAL_ERROR "session_shards self-test duplicate-row: the mutation changed nothing")
  endif()
  expect_mutation(duplicate-row "${duplicated}" "repeats")

  string(REPLACE "\nhosted-wrapper interruption\n"
    "\nreadiness-controls interruption\nhosted-wrapper interruption\n"
    readded "${real_text}")
  string(REPLACE "if case_selected hosted-wrapper; then"
    "if case_selected readiness-controls; then run_readiness_controls; fi\nif case_selected hosted-wrapper; then"
    readded "${readded}")
  if(readded STREQUAL real_text)
    message(FATAL_ERROR "session_shards self-test readded-readiness: the mutation changed nothing")
  endif()
  expect_mutation(readded-readiness "${readded}" "readiness-controls")

  message(STATUS "session_shards self-test: ok")
  return()
endif()

if(NOT SCRIPT OR NOT DRIVER OR NOT FRAME_INDEX OR NOT WORK OR NOT RUN_RETROARCH OR NOT SHARDS)
  message(FATAL_ERROR "session_shards: SCRIPT, DRIVER, FRAME_INDEX, WORK, RUN_RETROARCH and SHARDS are required")
endif()

file(READ "${SCRIPT}" script_text)
session_binding("${script_text}" binding_error)
if(binding_error)
  message(FATAL_ERROR "session_shards: ${binding_error}")
endif()

function(session_cases out)
  set(shard "${ARGV1}")
  set(env "STATE_SESSION_LIST=1" "STATE_SESSION_CONTROL=all")
  set(work "${WORK}")
  if(shard STREQUAL "")
    set(tag all)
  else()
    list(APPEND env "STATE_SESSION_SHARD=${shard}")
    set(tag "${shard}")
  endif()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env ${env}
      sh "${SCRIPT}" "${DRIVER}" "${FRAME_INDEX}" "${work}/${tag}"
      "${CMAKE_COMMAND}" "${RUN_RETROARCH}"
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
  if(NOT status EQUAL 0)
    message(FATAL_ERROR "session_shards: ${tag} list exited ${status}: ${error}")
  endif()
  string(STRIP "${output}" output)
  if(output STREQUAL "")
    set(${out} "" PARENT_SCOPE)
    return()
  endif()
  string(REPLACE "\n" ";" cases "${output}")
  set(${out} "${cases}" PARENT_SCOPE)
endfunction()

session_cases(all)
list(LENGTH all all_count)
if(all_count EQUAL 0)
  message(FATAL_ERROR "session_shards: CONTROL=all listed no cases")
endif()
set(unique "${all}")
list(REMOVE_DUPLICATES unique)
list(LENGTH unique unique_count)
if(NOT unique_count EQUAL all_count)
  message(FATAL_ERROR "session_shards: the all list repeats a case name")
endif()

set(union "")
foreach(shard IN LISTS SHARDS)
  session_cases(cases "${shard}")
  list(LENGTH cases shard_count)
  if(shard_count EQUAL 0)
    message(FATAL_ERROR "session_shards: shard ${shard} listed no cases")
  endif()
  foreach(case IN LISTS cases)
    list(FIND all "${case}" position)
    if(position EQUAL -1)
      message(FATAL_ERROR "session_shards: shard ${shard} lists ${case}, which CONTROL=all does not")
    endif()
    list(FIND union "${case}" repeated)
    if(NOT repeated EQUAL -1)
      message(FATAL_ERROR "session_shards: ${case} is in more than one shard")
    endif()
    list(APPEND union "${case}")
  endforeach()
  message(STATUS "session shard ${shard}: ${shard_count} cases")
endforeach()

list(LENGTH union union_count)
if(NOT union_count EQUAL all_count)
  message(FATAL_ERROR "session_shards: shards list ${union_count} cases; CONTROL=all lists ${all_count}")
endif()
list(SORT union)
set(sorted_all "${all}")
list(SORT sorted_all)
if(NOT "${union}" STREQUAL "${sorted_all}")
  message(FATAL_ERROR "session_shards: the shard union differs from the all list")
endif()

message(STATUS "session shards: ${union_count} cases across ${SHARDS}, union equals CONTROL=all")
