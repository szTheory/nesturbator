# End-to-end test of scripts/sweep.cmake on copies of tracked test ROMs.
#
#   cmake -DRUNNER=<nesturbator-run> -DSOURCE_DIR=<repository> -DWORK=<scratch dir> -P sweep.cmake

cmake_minimum_required(VERSION 3.25)

foreach(var RUNNER SOURCE_DIR WORK)
  if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
    message(FATAL_ERROR "runner.sweep: -D${var}=... is required")
  endif()
endforeach()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/two")
# nesteroids is silent over these frames, dabg is not.
file(COPY_FILE "${SOURCE_DIR}/tests/roms/nesteroids.nes" "${WORK}/two/nesteroids.nes")
file(COPY_FILE "${SOURCE_DIR}/tests/roms/dabg.nes" "${WORK}/two/dabg.nes")

execute_process(
  COMMAND "${CMAKE_COMMAND}" "-DRUNNER=${RUNNER}" "-DLIBRARY=${WORK}/two" "-DOUT=${WORK}/out"
    -DFRAMES=600 -DWINDOW=1:600 -P "${SOURCE_DIR}/scripts/sweep.cmake"
  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "runner.sweep two: exit ${rc}\n${out}${err}")
endif()

file(READ "${WORK}/out/report.txt" report)
string(REPLACE "\r" "" report "${report}")
set(wanted "titles: 2\nframes: 600\nwindow: 1:600\ntimeout: 60\n")
string(APPEND wanted "ran non-silent: 1\nran silent: 1\nrefused: 0\njammed: 0\n")
string(APPEND wanted "timed out: 0\ncrashed: 0\nfailed: 0\nrefused by reason:\n")
if(NOT report STREQUAL wanted)
  message(FATAL_ERROR "runner.sweep two: report differs\n--- got\n${report}--- wanted\n${wanted}")
endif()
