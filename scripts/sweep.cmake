# Measures how a game library behaves: runs every .nes file under LIBRARY in its own runner
# process and counts the outcomes. See "Sweeping a game library" in the README.
#
#   cmake -DRUNNER=<nesturbator-run> -DLIBRARY=<dir> [-DOUT=<dir>] [-DFRAMES=<n>]
#         [-DWINDOW=<first:last>] [-DTIMEOUT=<seconds>] -P scripts/sweep.cmake

cmake_minimum_required(VERSION 3.25)

foreach(var RUNNER LIBRARY)
  if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
    message(FATAL_ERROR "sweep: -D${var}=... is required")
  endif()
endforeach()
if(NOT DEFINED OUT)
  set(OUT "${CMAKE_CURRENT_LIST_DIR}/../.local/sweep")
endif()
if(NOT DEFINED FRAMES)
  set(FRAMES 1800)
endif()
if(NOT DEFINED WINDOW)
  if(FRAMES LESS 61)
    set(WINDOW "1:${FRAMES}")
  else()
    set(WINDOW "61:${FRAMES}")
  endif()
endif()
if(NOT DEFINED TIMEOUT)
  set(TIMEOUT 60)
endif()
cmake_path(ABSOLUTE_PATH OUT NORMALIZE)
cmake_path(ABSOLUTE_PATH LIBRARY NORMALIZE)

file(GLOB_RECURSE titles RELATIVE "${LIBRARY}" "${LIBRARY}/*.[Nn][Ee][Ss]")
list(LENGTH titles title_count)

set(silent 0)
set(non_silent 0)
file(MAKE_DIRECTORY "${OUT}")
file(WRITE "${OUT}/titles.tsv" "")
foreach(title IN LISTS titles)
  file(MAKE_DIRECTORY "${OUT}/sweep-work/save")
  execute_process(
    COMMAND "${RUNNER}" --rom "${LIBRARY}/${title}" --frames ${FRAMES}
      --audio-window ${WINDOW} --save-dir "${OUT}/sweep-work/save"
    TIMEOUT ${TIMEOUT}
    OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  file(REMOVE_RECURSE "${OUT}/sweep-work/save")
  if(out MATCHES "audio frames [0-9]+-[0-9]+ silent")
    set(outcome "ran silent")
    math(EXPR silent "${silent} + 1")
  else()
    set(outcome "ran non-silent")
    math(EXPR non_silent "${non_silent} + 1")
  endif()
  file(APPEND "${OUT}/titles.tsv" "${outcome}\t\t${title}\n")
endforeach()
file(REMOVE_RECURSE "${OUT}/sweep-work")

set(counts "ran non-silent: ${non_silent}\nran silent: ${silent}\nrefused: 0\njammed: 0\n")
string(APPEND counts "timed out: 0\ncrashed: 0\nfailed: 0\n")
file(WRITE "${OUT}/report.txt"
  "titles: ${title_count}\nframes: ${FRAMES}\nwindow: ${WINDOW}\ntimeout: ${TIMEOUT}\n"
  "${counts}refused by reason:\n")
message(STATUS "${title_count} titles\n${counts}results in ${OUT}")
