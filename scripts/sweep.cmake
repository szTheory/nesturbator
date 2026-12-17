# Measures how a game library behaves: runs every .nes file under LIBRARY in its own runner
# process and counts the outcomes. See "Sweeping a game library" in the README.
#
#   cmake -DRUNNER=<nesturbator-run> -DLIBRARY=<dir> [-DOUT=<dir>] [-DFRAMES=<n>]
#         [-DWINDOW=<first:last>] [-DTIMEOUT=<seconds>] -P scripts/sweep.cmake
#
# The library is only read. The script writes OUT/report.txt, OUT/titles.tsv and the folder
# OUT/sweep-work, which it makes itself and removes; it deletes nothing else but an earlier run's
# two result files. Titles appear only
# in titles.tsv, never on the console.

cmake_minimum_required(VERSION 3.25)

foreach(var RUNNER LIBRARY)
  if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
    message(FATAL_ERROR "sweep: -D${var}=... is required")
  endif()
endforeach()
if(NOT DEFINED OUT OR OUT STREQUAL "")
  set(OUT "${CMAKE_CURRENT_LIST_DIR}/../.local/sweep")
endif()
if(NOT DEFINED FRAMES)
  set(FRAMES 1800)
endif()
if(NOT FRAMES MATCHES "^[1-9][0-9]*$" OR FRAMES GREATER 4294967295)
  message(FATAL_ERROR "sweep: FRAMES must be a number from 1 to 4294967295")
endif()
if(NOT DEFINED WINDOW)
  if(FRAMES LESS 61)
    set(WINDOW "1:${FRAMES}")
  else()
    set(WINDOW "61:${FRAMES}")
  endif()
endif()
if(NOT WINDOW MATCHES "^([1-9][0-9]*):([1-9][0-9]*)$")
  message(FATAL_ERROR "sweep: WINDOW must be FIRST:LAST with 1 <= FIRST <= LAST <= FRAMES")
endif()
if(CMAKE_MATCH_1 GREATER CMAKE_MATCH_2 OR CMAKE_MATCH_2 GREATER FRAMES)
  message(FATAL_ERROR "sweep: WINDOW must be FIRST:LAST with 1 <= FIRST <= LAST <= FRAMES")
endif()
if(NOT DEFINED TIMEOUT)
  set(TIMEOUT 60)
endif()
if(NOT TIMEOUT MATCHES "^[1-9][0-9]*$")
  message(FATAL_ERROR "sweep: TIMEOUT must be a whole number of seconds, at least 1")
endif()

# Makes path absolute and resolves symbolic links in the part of it that exists.
function(sweep_resolve path out_var)
  if(CMAKE_HOST_WIN32)
    string(REPLACE "\\" "/" path "${path}")
  endif()
  cmake_path(ABSOLUTE_PATH path BASE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" NORMALIZE)
  # file(REAL_PATH) reads a backslash as a separator, which would name another folder.
  if(NOT CMAKE_HOST_WIN32 AND path MATCHES "\\\\")
    message(FATAL_ERROR "sweep: a folder path with a backslash is not supported: ${path}")
  endif()
  string(REGEX REPLACE "(.)/$" "\\1" head "${path}")
  set(tail "")
  while(NOT EXISTS "${head}")
    if(IS_SYMLINK "${head}")
      message(FATAL_ERROR "sweep: ${head} is a symbolic link that leads nowhere")
    endif()
    cmake_path(GET head PARENT_PATH parent)
    if(parent STREQUAL head)
      break()
    endif()
    cmake_path(GET head FILENAME name)
    set(tail "/${name}${tail}")
    set(head "${parent}")
  endwhile()
  file(REAL_PATH "${head}" real)
  if(NOT tail STREQUAL "")
    string(REGEX REPLACE "/$" "" real "${real}")
  endif()
  set(${out_var} "${real}${tail}" PARENT_SCOPE)
endfunction()

# Whether path is base or lies inside it. Letter case is ignored, so that a file system that
# ignores it cannot slip a path past the checks.
function(sweep_within path base out_var)
  string(TOLOWER "${path}/" path)
  string(TOLOWER "${base}" base)
  string(REGEX REPLACE "/$" "" base "${base}")
  string(FIND "${path}" "${base}/" position)
  if(position EQUAL 0)
    set(${out_var} TRUE PARENT_SCOPE)
  else()
    set(${out_var} FALSE PARENT_SCOPE)
  endif()
endfunction()

# Every check comes before anything is created, written or removed.
sweep_resolve("${LIBRARY}" library)
sweep_resolve("${OUT}" out_dir)
if(NOT IS_DIRECTORY "${library}")
  message(FATAL_ERROR "sweep: LIBRARY is not a directory: ${library}")
endif()
set(work "${out_dir}/sweep-work")
sweep_within("${out_dir}" "${library}" inside)
if(inside)
  message(FATAL_ERROR "sweep: OUT must not be LIBRARY or inside it: ${out_dir}")
endif()
sweep_within("${library}" "${work}" inside)
if(inside)
  message(FATAL_ERROR "sweep: LIBRARY must not be OUT/sweep-work or inside it: ${library}")
endif()
foreach(result IN ITEMS report.txt titles.tsv)
  if(IS_SYMLINK "${out_dir}/${result}")
    message(FATAL_ERROR "sweep: ${out_dir}/${result} is a symbolic link; remove it")
  endif()
endforeach()
if(EXISTS "${work}" OR IS_SYMLINK "${work}")
  message(FATAL_ERROR
    "sweep: ${work} already exists, perhaps left by an interrupted run; remove it and run again")
endif()

sweep_resolve("${RUNNER}" runner)
execute_process(COMMAND "${runner}" --version
  TIMEOUT 60 OUTPUT_VARIABLE version ERROR_VARIABLE version_err RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0" OR NOT version MATCHES "^nesturbator-run ")
  message(FATAL_ERROR "sweep: RUNNER is not nesturbator-run (--version gave ${rc}): ${runner}")
endif()
# An older runner answers --version but exits 2 on --audio-window, which would count every title
# as failed. Without --rom it runs the built-in test card, so this needs no title.
execute_process(COMMAND "${runner}" --frames 1 --audio-window 1:1
  TIMEOUT 60 OUTPUT_VARIABLE probe ERROR_VARIABLE probe_err RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0" OR NOT probe MATCHES "audio frames 1-1 ")
  message(FATAL_ERROR "sweep: RUNNER cannot do --audio-window, use a newer one: ${runner}")
endif()

# File names may hold the characters CMake lists are made of. A semicolon separates two results
# only when the library path follows it; every other semicolon and every bracket is hidden while
# the names are in a list, and put back one name at a time.
string(ASCII 1 open_mark)
string(ASCII 2 close_mark)
string(ASCII 3 semi_mark)
string(ASCII 4 split_mark)
string(REGEX REPLACE "([[*?])" "[\\1]" pattern "${library}")
string(REGEX REPLACE "/$" "" pattern "${pattern}")
string(REGEX REPLACE "/$" "" root "${library}")
file(GLOB_RECURSE found "${pattern}/*.[Nn][Ee][Ss]")
if("${found}" STREQUAL "")
  message(FATAL_ERROR "sweep: no .nes files were found under ${library}")
endif()
string(REPLACE ";${root}/" "${split_mark}" titles ";${found}")
string(REPLACE ";" "${semi_mark}" titles "${titles}")
string(REPLACE "[" "${open_mark}" titles "${titles}")
string(REPLACE "]" "${close_mark}" titles "${titles}")
if(NOT titles MATCHES "^${split_mark}")
  message(FATAL_ERROR "sweep: could not read the file list of ${library}")
endif()
string(SUBSTRING "${titles}" 1 -1 titles)
string(REPLACE "${split_mark}" ";" titles "${titles}")
# macOS keeps a file's metadata beside it as ._name on drives that cannot hold it; not a title.
list(FILTER titles EXCLUDE REGEX "(^|/)[.]_[^/]*$")
list(LENGTH titles title_count)
if(title_count EQUAL 0)
  message(FATAL_ERROR "sweep: no .nes files were found under ${library}")
endif()

# Both results are emptied now, so that an interrupted run leaves no earlier report beside its
# own list.
# They are removed first because writing through a hard link would change the other file, which
# may be a title.
file(MAKE_DIRECTORY "${out_dir}")
file(REMOVE "${out_dir}/report.txt" "${out_dir}/titles.tsv")
file(WRITE "${out_dir}/titles.tsv" "")
file(WRITE "${out_dir}/report.txt" "")
file(MAKE_DIRECTORY "${work}")

set(outcomes "ran non-silent" "ran silent" "refused" "jammed" "timed out" "crashed" "failed")
foreach(outcome IN LISTS outcomes)
  set("count_${outcome}" 0)
endforeach()
set(reasons "")

# The sentences of host/reject.c, anchored at the start of the runner's line so that a path in
# another message cannot pass for one.
set(refusal "(mapper [0-9]+ (submapper [0-9]+ )?is not supported|four-screen |MMC6 |Dendy timing |FC-GMK profile ")
string(APPEND refusal "refused|malformed or unsupported|unrecognised header format|")
string(APPEND refusal "region conflict|iNES 1 header|file length does not match)")

set(index 0)
foreach(title IN LISTS titles)
  string(REPLACE "${open_mark}" "[" title "${title}")
  string(REPLACE "${close_mark}" "]" title "${title}")
  string(REPLACE "${semi_mark}" ";" title "${title}")
  math(EXPR index "${index} + 1")
  set(save "${work}/${index}")
  file(MAKE_DIRECTORY "${save}")
  execute_process(
    COMMAND "${runner}" --rom "${root}/${title}" --frames ${FRAMES}
      --audio-window ${WINDOW} --save-dir "${save}"
    TIMEOUT ${TIMEOUT}
    OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr RESULT_VARIABLE rc)
  file(REMOVE_RECURSE "${save}")
  string(REPLACE "\r" "" stderr "${stderr}")

  # A result that is not a number is CMake's description of a timeout or a fatal signal. The
  # runner's own statuses are in runner/exit_status.h; any other number is a crash.
  set(reason "")
  if(rc MATCHES "timeout")
    set(outcome "timed out")
  elseif(NOT rc MATCHES "^[0-9]+$")
    set(outcome "crashed")
  elseif(rc EQUAL 0 AND stdout MATCHES "audio frames [0-9]+-[0-9]+ silent")
    set(outcome "ran silent")
  elseif(rc EQUAL 0 AND stdout MATCHES "audio frames [0-9]+-[0-9]+ non-silent")
    set(outcome "ran non-silent")
  elseif(rc EQUAL 1 AND stderr MATCHES "(^|\n)nesturbator-run: JAM stopped replay")
    set(outcome "jammed")
  elseif(rc EQUAL 1 AND stderr MATCHES "(^|\n)nesturbator-run: ${refusal}[^\n]*")
    set(outcome "refused")
    string(REGEX REPLACE "^\n?nesturbator-run: " "" reason "${CMAKE_MATCH_0}")
    string(REPLACE ";" "," reason "${reason}")
    string(MD5 key "${reason}")
    if(NOT DEFINED "reason_${key}")
      set("reason_${key}" 0)
      list(APPEND reasons "${reason}")
    endif()
    math(EXPR "reason_${key}" "${reason_${key}} + 1")
  elseif(rc EQUAL 0 OR rc EQUAL 1 OR rc EQUAL 2 OR rc EQUAL 4)
    set(outcome "failed")
  else()
    set(outcome "crashed")
  endif()
  math(EXPR "count_${outcome}" "${count_${outcome}} + 1")
  # A tab or a line break in a name would break the row.
  string(REGEX REPLACE "[\t\r\n]" " " row_title "${title}")
  file(APPEND "${out_dir}/titles.tsv" "${outcome}\t${reason}\t${row_title}\n")
endforeach()
file(REMOVE_RECURSE "${work}")

set(counts "")
foreach(outcome IN LISTS outcomes)
  string(APPEND counts "${outcome}: ${count_${outcome}}\n")
endforeach()
set(by_reason "")
list(SORT reasons)
foreach(reason IN LISTS reasons)
  string(MD5 key "${reason}")
  string(APPEND by_reason "  ${reason_${key}} ${reason}\n")
endforeach()
file(WRITE "${out_dir}/report.txt"
  "titles: ${title_count}\nframes: ${FRAMES}\nwindow: ${WINDOW}\ntimeout: ${TIMEOUT}\n"
  "${counts}refused by reason:\n${by_reason}")
message(STATUS "${title_count} titles\n${counts}results in ${out_dir}")
