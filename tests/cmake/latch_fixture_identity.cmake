# Compare each owned fixture with a fresh generator run.
cmake_minimum_required(VERSION 3.25)

foreach(required GENERATOR FIXTURE WORK BOARD)
  if(NOT DEFINED ${required})
    message(FATAL_ERROR "latch_fixture_identity: ${required} is required")
  endif()
endforeach()

# The generator's own table is the one board allowlist: ask it which boards it
# supports rather than repeating the set here.
execute_process(
  COMMAND "${GENERATOR}" --boards
  RESULT_VARIABLE boards_result
  OUTPUT_VARIABLE boards_output
  ERROR_VARIABLE boards_error)
if(NOT boards_result STREQUAL "0")
  message(FATAL_ERROR
    "latch_fixture_identity: generator --boards exited ${boards_result}\n${boards_output}\n${boards_error}")
endif()
string(REPLACE "\n" ";" boards "${boards_output}")
list(REMOVE_ITEM boards "")
if(NOT BOARD IN_LIST boards)
  message(FATAL_ERROR "latch_fixture_identity: unsupported board ${BOARD}; generator lists ${boards}")
endif()

file(MAKE_DIRECTORY "${WORK}")
set(generated "${WORK}/${BOARD}.nes")
file(REMOVE "${generated}")
execute_process(
  COMMAND "${GENERATOR}" "${BOARD}" "${generated}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error)
if(NOT result STREQUAL "0")
  message(FATAL_ERROR "latch_fixture_identity: generator exited ${result}\n${output}\n${error}")
endif()
if(NOT EXISTS "${generated}" OR IS_DIRECTORY "${generated}")
  message(FATAL_ERROR "latch_fixture_identity: generator wrote no file at ${generated}")
endif()
if(NOT EXISTS "${FIXTURE}" OR IS_DIRECTORY "${FIXTURE}")
  message(FATAL_ERROR "latch_fixture_identity: committed fixture missing at ${FIXTURE}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E compare_files "${FIXTURE}" "${generated}"
  RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
  file(SHA256 "${FIXTURE}" committed)
  file(SHA256 "${generated}" fresh)
  message(FATAL_ERROR
    "latch_fixture_identity: committed fixture ${committed} differs from a fresh generator run ${fresh}; regenerate tests/roms/${BOARD}.nes with latch_fixture_gen")
endif()
message(STATUS "latch.fixture_identity: committed fixture equals a fresh generator run")
