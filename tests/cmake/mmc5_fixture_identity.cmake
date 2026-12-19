# Rebuilds the committed owned MMC5 hash fixture with the committed generator
# and compares the bytes with tests/roms/mmc5.nes (60-07). The fixture is
# generated from owned code and listed in the manifest; this check is what keeps
# the committed bytes from drifting away from the generator that produced them.
#
#   cmake -DGENERATOR=<exe> -DFIXTURE=<file> -DWORK=<dir> -P mmc5_fixture_identity.cmake

cmake_minimum_required(VERSION 3.25)

foreach(required GENERATOR FIXTURE WORK)
  if(NOT DEFINED ${required})
    message(FATAL_ERROR "mmc5_fixture_identity: ${required} is required")
  endif()
endforeach()

file(MAKE_DIRECTORY "${WORK}")
set(generated "${WORK}/mmc5.nes")
file(REMOVE "${generated}")
execute_process(
  COMMAND "${GENERATOR}" "${generated}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error)
if(NOT result STREQUAL "0")
  message(FATAL_ERROR "mmc5_fixture_identity: generator exited ${result}\n${output}\n${error}")
endif()
if(NOT EXISTS "${generated}" OR IS_DIRECTORY "${generated}")
  message(FATAL_ERROR "mmc5_fixture_identity: generator wrote no file at ${generated}")
endif()
if(NOT EXISTS "${FIXTURE}" OR IS_DIRECTORY "${FIXTURE}")
  message(FATAL_ERROR "mmc5_fixture_identity: committed fixture missing at ${FIXTURE}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E compare_files "${FIXTURE}" "${generated}"
  RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
  file(SHA256 "${FIXTURE}" committed)
  file(SHA256 "${generated}" fresh)
  message(FATAL_ERROR
    "mmc5_fixture_identity: committed fixture ${committed} differs from a fresh generator run ${fresh}; regenerate tests/roms/mmc5.nes with mmc5_fixture_gen")
endif()
message(STATUS "mmc5.fixture_identity: committed fixture equals a fresh generator run")
