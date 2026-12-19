cmake_minimum_required(VERSION 3.25)

# Prove that the four session shards together run exactly the CONTROL=all case
# list: the union equals the all list as a multiset, no case repeats across
# shards, and the shard count equals the all count. A case can then leave the
# matrix only by leaving the one ordered case table in test_state_session.sh.
#
#   cmake -DSCRIPT=<test_state_session.sh> -DDRIVER=<state_session.sh>
#         -DFRAME_INDEX=<frame_index> -DWORK=<dir>
#         -DCMAKE_COMMAND=<cmake> -DRUN_RETROARCH=<run_retroarch.cmake>
#         "-DSHARDS=a;b;c;d" -P tests/cmake/session_shards.cmake

if(NOT SCRIPT OR NOT DRIVER OR NOT FRAME_INDEX OR NOT WORK OR NOT RUN_RETROARCH OR NOT SHARDS)
  message(FATAL_ERROR "session_shards: SCRIPT, DRIVER, FRAME_INDEX, WORK, RUN_RETROARCH and SHARDS are required")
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
