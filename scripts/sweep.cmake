# Measures how a game library behaves: runs every .nes file under LIBRARY in its own runner
# process and counts the outcomes. See "Sweeping a game library" in the README.
#
#   cmake -DRUNNER=<nesturbator-run> -DLIBRARY=<dir> [-DOUT=<dir>] [-DFRAMES=<n>]
#         [-DWINDOW=<first:last>] [-DTIMEOUT=<seconds>] [-DPRESS=<button>@<frame>]
#         -P scripts/sweep.cmake
#
# Each title reports its effective region, where that region came from, and its mapper, so the
# report counts all three. PRESS is passed to every title as --press; an empty PRESS presses
# nothing. One press is the default because repeated Start can pause a game and report false
# silence.
#
# The library is only read. The script writes OUT/report.txt, OUT/titles.tsv and the folder
# OUT/sweep-work, which it makes itself and removes; it deletes nothing else but an earlier run's
# two result files. Titles appear only in titles.tsv, never on the console, except that a loaded
# title whose header and runner disagree on the mapper is named in that failure.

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
if(NOT DEFINED PRESS)
  set(PRESS "Start@120")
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

# sweep_declared_mapper: the mapper an image's own header declares, read here rather than taken
# from the runner. Source: NESdev Wiki "INES" (flags 6 and 7) and "NES 2.0" (bits 2-3 of byte 7
# equal 0b10 in a NES 2.0 header; byte 8's low nibble holds mapper bits 8-11). Bytes, not text: a
# file shorter than 16 bytes, or one without the NES magic, reports none and the run continues.
function(sweep_declared_mapper path out_var)
  set(declared none)
  if(NOT IS_DIRECTORY "${path}" AND EXISTS "${path}")
    file(READ "${path}" header_hex HEX LIMIT 16)
    string(LENGTH "${header_hex}" header_len)
    if(header_len GREATER 31 AND header_hex MATCHES "^4e45531a")
      string(SUBSTRING "${header_hex}" 12 2 b6_hex)
      string(SUBSTRING "${header_hex}" 14 2 b7_hex)
      string(SUBSTRING "${header_hex}" 16 2 b8_hex)
      math(EXPR b6 "0x${b6_hex}")
      math(EXPR b7 "0x${b7_hex}")
      math(EXPR b8 "0x${b8_hex}")
      math(EXPR declared "(${b6} >> 4) | (${b7} & 0xf0)")
      math(EXPR nes2_flag "${b7} & 0x0c")
      if(nes2_flag EQUAL 8)
        math(EXPR declared "${declared} | ((${b8} & 0x0f) << 8)")
      endif()
    endif()
  endif()
  set(${out_var} "${declared}" PARENT_SCOPE)
endfunction()

# sweep_declared_submapper: the NES 2.0 submapper an image's own header declares, read here rather
# than taken from the runner. Source: NESdev Wiki "NES 2.0" (byte 8's high nibble holds the
# submapper). A legacy iNES 1 header declares 0; a file shorter than 16 bytes, or one without the
# NES magic, reports none and the run continues.
function(sweep_declared_submapper path out_var)
  set(declared none)
  if(NOT IS_DIRECTORY "${path}" AND EXISTS "${path}")
    file(READ "${path}" header_hex HEX LIMIT 16)
    string(LENGTH "${header_hex}" header_len)
    if(header_len GREATER 31 AND header_hex MATCHES "^4e45531a")
      set(declared 0)
      string(SUBSTRING "${header_hex}" 14 2 b7_hex)
      string(SUBSTRING "${header_hex}" 16 2 b8_hex)
      math(EXPR b7 "0x${b7_hex}")
      math(EXPR b8 "0x${b8_hex}")
      math(EXPR nes2_flag "${b7} & 0x0c")
      if(nes2_flag EQUAL 8)
        math(EXPR declared "${b8} >> 4")
      endif()
    endif()
  endif()
  set(${out_var} "${declared}" PARENT_SCOPE)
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

# The press is checked after the safety failures above, so their messages keep their order, and
# before the probe, so a typo never reaches a title.
if(NOT PRESS STREQUAL "")
  if(NOT PRESS MATCHES "^[A-Za-z]+@[1-9][0-9]*$")
    message(FATAL_ERROR "sweep: PRESS must be <button>@<frame>, for example Start@120, or empty")
  endif()
  string(REGEX REPLACE "^[A-Za-z]+@" "" press_frame "${PRESS}")
  if(press_frame GREATER FRAMES)
    message(FATAL_ERROR "sweep: PRESS frame ${press_frame} is beyond FRAMES ${FRAMES}")
  endif()
endif()

sweep_resolve("${RUNNER}" runner)
execute_process(COMMAND "${runner}" --version
  TIMEOUT 60 OUTPUT_VARIABLE version ERROR_VARIABLE version_err RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0" OR NOT version MATCHES "^nesturbator-run ")
  message(FATAL_ERROR "sweep: RUNNER is not nesturbator-run (--version gave ${rc}): ${runner}")
endif()
# An older runner answers --version but exits 2 on --audio-window, which would count every title
# as failed. The probe uses a small fixed frame with the configured button, so it proves the
# runner accepts --press and --audio-window without running to the real press frame (whose bound
# is already checked above). Without --rom it runs the built-in test card, so this needs no title.
if(PRESS STREQUAL "")
  set(probe_frames 1)
  set(probe_press "")
else()
  string(REGEX REPLACE "@[1-9][0-9]*$" "" probe_button "${PRESS}")
  set(probe_frames 1)
  set(probe_press "--press" "${probe_button}@1")
endif()
# One anchored pattern reads the --info line in the probe and in every title run. It begins at a
# line start and ends at a line end, so mapper=5x or an extra trailing field is rejected rather
# than read as a mapper. Group 2 is the region, 3 the source, 4 the mapper and 5 the submapper.
set(info_line "(^|\n)info region=(pal|ntsc) fps=[0-9]+/[0-9]+ sample_rate=[0-9]+/[0-9]+ source=(option|header|name|default) mapper=(none|[0-9]+) submapper=([0-9]+)(\n|$)")
execute_process(COMMAND "${runner}" --frames ${probe_frames} ${probe_press} --info
  --audio-window 1:1
  TIMEOUT 60 OUTPUT_VARIABLE probe ERROR_VARIABLE probe_err RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0" OR NOT probe MATCHES "${info_line}"
    OR NOT probe MATCHES "(^|\n)audio frames 1-1 silent(\n|$)")
  message(FATAL_ERROR
    "sweep: RUNNER failed the --press/--audio-window probe (exit ${rc}): ${probe_err}")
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
foreach(region_name IN ITEMS pal ntsc unknown)
  set("count_region_${region_name}" 0)
endforeach()
foreach(source_name IN ITEMS option header name default)
  set("count_source_${source_name}" 0)
endforeach()
# A mapper or a declared mapper is discovered in the loop; none is the value for a title that
# never loaded.
set(mapper_keys "")
set(declared_keys "")
set(cause_keys "")
set(count_pal_by_name 0)
set(count_ntsc_by_default 0)
set(count_pal_name_fell_back 0)

set(press_arg "")
if(NOT PRESS STREQUAL "")
  set(press_arg "--press" "${PRESS}")
endif()

# The one sentence both hosts print when a name-picked PAL loads only at NTSC.
set(fallback_notice "the file name selects PAL, but this cartridge loads only at NTSC; running it at NTSC")

# The runner names a refusal with a stable cause token and then the sentence from host/reject.c,
# anchored at the start of its output so that a path in another message cannot pass for one. The
# cause token is the stable key; the sentence stays the readable detail in the report.
set(refusal "(^|\n)nesturbator-run: cause=([a-z0-9-]+) ([^\n]*)")

set(index 0)
foreach(title IN LISTS titles)
  string(REPLACE "${open_mark}" "[" title "${title}")
  string(REPLACE "${close_mark}" "]" title "${title}")
  string(REPLACE "${semi_mark}" ";" title "${title}")
  math(EXPR index "${index} + 1")
  set(save "${work}/${index}")
  file(MAKE_DIRECTORY "${save}")
  sweep_declared_mapper("${root}/${title}" declared)
  sweep_declared_submapper("${root}/${title}" declared_submapper)
  execute_process(
    COMMAND "${runner}" --rom "${root}/${title}" --frames ${FRAMES}
      --audio-window ${WINDOW} --save-dir "${save}" --info ${press_arg}
    TIMEOUT ${TIMEOUT}
    OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr RESULT_VARIABLE rc)
  file(REMOVE_RECURSE "${save}")
  string(REPLACE "\r" "" stderr "${stderr}")

  # The info line is read with the same anchored pattern the probe uses, so the two can never
  # disagree. A title that never loaded has no line, so its region stays unknown, its source "-"
  # and its mapper "none".
  set(info_matched 0)
  set(region unknown)
  set(source "-")
  set(mapper none)
  set(runner_submapper none)
  if(stdout MATCHES "${info_line}")
    set(region "${CMAKE_MATCH_2}")
    set(source "${CMAKE_MATCH_3}")
    set(mapper "${CMAKE_MATCH_4}")
    set(runner_submapper "${CMAKE_MATCH_5}")
    set(info_matched 1)
  endif()
  # A completed run that printed no readable info line cannot be classified.
  if(rc EQUAL 0 AND NOT info_matched)
    message(FATAL_ERROR "sweep: ${title}: the --info line is missing or unreadable")
  endif()

  # A title that loaded must have the mapper its own header declares. A disagreement means the
  # runner's mapper and the image do not describe the same cartridge, so the measurement is
  # unsound; the failure names the title, the one console message that does.
  if(rc EQUAL 0)
    if(NOT declared MATCHES "^[0-9]+$" OR NOT declared EQUAL mapper)
      message(FATAL_ERROR
        "sweep: ${title} declares mapper ${declared} but the runner loaded mapper ${mapper}")
    endif()
    if(NOT declared_submapper MATCHES "^[0-9]+$" OR NOT declared_submapper EQUAL runner_submapper)
      message(FATAL_ERROR
        "sweep: ${title} declares submapper ${declared_submapper} but the runner reported submapper ${runner_submapper}")
    endif()
  endif()

  # A result that is not a number is CMake's description of a timeout or a fatal signal. The
  # runner's own statuses are in runner/exit_status.h; any other number is a crash.
  set(reason "")
  set(cause "")
  if(rc MATCHES "timeout")
    set(outcome "timed out")
  elseif(NOT rc MATCHES "^[0-9]+$")
    set(outcome "crashed")
  elseif(rc EQUAL 0 AND stdout MATCHES "(^|\n)audio frames [0-9]+-[0-9]+ silent(\n|$)")
    set(outcome "ran silent")
  elseif(rc EQUAL 0 AND stdout MATCHES "(^|\n)audio frames [0-9]+-[0-9]+ non-silent(\n|$)")
    set(outcome "ran non-silent")
  elseif(rc EQUAL 1 AND stderr MATCHES "(^|\n)nesturbator-run: JAM stopped replay")
    set(outcome "jammed")
  elseif(rc EQUAL 1 AND stderr MATCHES "${refusal}")
    set(outcome "refused")
    set(cause "${CMAKE_MATCH_2}")
    set(reason "${CMAKE_MATCH_3}")
    string(REPLACE ";" "," reason "${reason}")
  elseif(rc EQUAL 0 OR rc EQUAL 1 OR rc EQUAL 2 OR rc EQUAL 4)
    set(outcome "failed")
    # The first error line names the cause; a run that printed nothing gets a fixed cause so a
    # loaded title cannot silently lose its region.
    if(stderr MATCHES "(^|\n)([^\n]+)")
      set(reason "${CMAKE_MATCH_2}")
      string(REGEX REPLACE "^nesturbator-run: " "" reason "${reason}")
      string(REPLACE ";" "," reason "${reason}")
      string(REGEX REPLACE "[\t\r\n]" " " reason "${reason}")
    elseif(source STREQUAL "-")
      set(reason "no --info line")
    endif()
  else()
    set(outcome "crashed")
  endif()
  # A name-picked PAL that ran only at NTSC carries the shared notice as its reason, and is
  # counted apart from the titles that chose NTSC by default. A title that fell back and then
  # failed keeps its first error line, and a jammed, timed-out or crashed one keeps its empty
  # reason: the notice explains the region, not that outcome.
  set(fell_back 0)
  string(FIND "${stderr}" "${fallback_notice}" fallback_pos)
  if(NOT fallback_pos EQUAL -1)
    set(fell_back 1)
    math(EXPR count_pal_name_fell_back "${count_pal_name_fell_back} + 1")
    if(reason STREQUAL "" AND (outcome STREQUAL "ran silent" OR outcome STREQUAL "ran non-silent"))
      string(REPLACE ";" "," reason "${fallback_notice}")
    endif()
  endif()
  math(EXPR "count_${outcome}" "${count_${outcome}} + 1")
  math(EXPR "count_region_${region}" "${count_region_${region}} + 1")
  if(NOT source STREQUAL "-")
    math(EXPR "count_source_${source}" "${count_source_${source}} + 1")
  endif()
  # Every row carries a mapper, so the mapper counts are a total partition of the rows. The
  # cross-tab keeps one counter per mapper and outcome; the outcome key cannot hold a space.
  if(NOT DEFINED "count_mapper_${mapper}")
    set("count_mapper_${mapper}" 0)
    list(APPEND mapper_keys "${mapper}")
    foreach(outcome IN LISTS outcomes)
      string(REPLACE " " "_" outcome_key "${outcome}")
      set("count_mapper_outcome_${mapper}_${outcome_key}" 0)
    endforeach()
  endif()
  math(EXPR "count_mapper_${mapper}" "${count_mapper_${mapper}} + 1")
  string(REPLACE " " "_" outcome_key "${outcome}")
  math(EXPR "count_mapper_outcome_${mapper}_${outcome_key}"
    "${count_mapper_outcome_${mapper}_${outcome_key}} + 1")
  # The declared mapper is another total partition, and its cross-tab mirrors the loader's.
  if(NOT DEFINED "count_declared_${declared}")
    set("count_declared_${declared}" 0)
    list(APPEND declared_keys "${declared}")
    foreach(outcome IN LISTS outcomes)
      string(REPLACE " " "_" outcome_key "${outcome}")
      set("count_declared_outcome_${declared}_${outcome_key}" 0)
    endforeach()
  endif()
  math(EXPR "count_declared_${declared}" "${count_declared_${declared}} + 1")
  string(REPLACE " " "_" outcome_key "${outcome}")
  math(EXPR "count_declared_outcome_${declared}_${outcome_key}"
    "${count_declared_outcome_${declared}_${outcome_key}} + 1")
  # Refusals are counted by the stable cause token, never by the sentence.
  if(NOT cause STREQUAL "")
    if(NOT DEFINED "count_cause_${cause}")
      set("count_cause_${cause}" 0)
      list(APPEND cause_keys "${cause}")
    endif()
    math(EXPR "count_cause_${cause}" "${count_cause_${cause}} + 1")
  endif()
  if(region STREQUAL "pal" AND source STREQUAL "name")
    math(EXPR count_pal_by_name "${count_pal_by_name} + 1")
  endif()
  if(region STREQUAL "ntsc" AND source STREQUAL "default" AND NOT fell_back)
    math(EXPR count_ntsc_by_default "${count_ntsc_by_default} + 1")
  endif()
  # A tab or a line break in a name would break the row.
  string(REGEX REPLACE "[\t\r\n]" " " row_title "${title}")
  file(APPEND "${out_dir}/titles.tsv"
    "${outcome}\t${region}\t${source}\t${mapper}\t${declared}\t${declared_submapper}\t${cause}\t${reason}\t${row_title}\n")
endforeach()
file(REMOVE_RECURSE "${work}")

# The rows written to titles.tsv are an independent oracle: every title enumerated from the
# library must have exactly one row, and the outcome, region, mapper, declared and cause counts are
# rebuilt from the rows and compared with the loop counters. A row that loses or alters a field
# therefore fails here instead of reporting a plausible total. Each row's seven leading fields are
# read with one anchored pattern rather than by splitting the line into a CMake list, because a
# title may contain a semicolon.
file(READ "${out_dir}/titles.tsv" tsv_text)
string(REPLACE "\r" "" tsv_text "${tsv_text}")
foreach(outcome IN LISTS outcomes)
  set("row_count_${outcome}" 0)
endforeach()
foreach(region_name IN ITEMS pal ntsc unknown)
  set("row_count_region_${region_name}" 0)
endforeach()
foreach(mapper IN LISTS mapper_keys)
  set("row_count_mapper_${mapper}" 0)
endforeach()
foreach(declared IN LISTS declared_keys)
  set("row_count_declared_${declared}" 0)
endforeach()
foreach(cause IN LISTS cause_keys)
  set("row_count_cause_${cause}" 0)
endforeach()
set(row_count 0)
set(row_refused 0)
set(tsv_rest "${tsv_text}")
while(NOT tsv_rest STREQUAL "")
  string(FIND "${tsv_rest}" "\n" line_end)
  if(line_end EQUAL -1)
    set(line "${tsv_rest}")
    set(tsv_rest "")
  else()
    string(SUBSTRING "${tsv_rest}" 0 ${line_end} line)
    math(EXPR line_next "${line_end} + 1")
    string(SUBSTRING "${tsv_rest}" ${line_next} -1 tsv_rest)
  endif()
  # The final newline leaves an empty remainder, not a row.
  if(NOT line STREQUAL "")
    if(NOT line MATCHES "^([^\t]*)\t([^\t]*)\t([^\t]*)\t([^\t]*)\t([^\t]*)\t([^\t]*)\t([^\t]*)")
      message(FATAL_ERROR "sweep: a titles.tsv row has fewer than seven columns")
    endif()
    set(row_outcome "${CMAKE_MATCH_1}")
    set(row_region "${CMAKE_MATCH_2}")
    set(row_mapper "${CMAKE_MATCH_4}")
    set(row_declared "${CMAKE_MATCH_5}")
    set(row_submapper "${CMAKE_MATCH_6}")
    set(row_cause "${CMAKE_MATCH_7}")
    math(EXPR row_count "${row_count} + 1")
    if(NOT DEFINED "row_count_${row_outcome}")
      message(FATAL_ERROR "sweep: a titles.tsv row names the unknown outcome '${row_outcome}'")
    endif()
    math(EXPR "row_count_${row_outcome}" "${row_count_${row_outcome}} + 1")
    if(NOT DEFINED "row_count_region_${row_region}")
      message(FATAL_ERROR "sweep: a titles.tsv row names the unknown region '${row_region}'")
    endif()
    math(EXPR "row_count_region_${row_region}" "${row_count_region_${row_region}} + 1")
    if(NOT DEFINED "row_count_mapper_${row_mapper}")
      message(FATAL_ERROR "sweep: a titles.tsv row names the unknown mapper '${row_mapper}'")
    endif()
    math(EXPR "row_count_mapper_${row_mapper}" "${row_count_mapper_${row_mapper}} + 1")
    if(NOT DEFINED "row_count_declared_${row_declared}")
      message(FATAL_ERROR
        "sweep: a titles.tsv row names the unknown declared mapper '${row_declared}'")
    endif()
    math(EXPR "row_count_declared_${row_declared}" "${row_count_declared_${row_declared}} + 1")
    if(NOT row_cause STREQUAL "")
      if(NOT DEFINED "row_count_cause_${row_cause}")
        message(FATAL_ERROR "sweep: a titles.tsv row names the unknown cause '${row_cause}'")
      endif()
      math(EXPR "row_count_cause_${row_cause}" "${row_count_cause_${row_cause}} + 1")
    endif()
    if(row_outcome STREQUAL "refused")
      math(EXPR row_refused "${row_refused} + 1")
    endif()
    # A loaded row must name the same numeric mapper twice: the runner's and its header's.
    if(row_outcome STREQUAL "ran silent" OR row_outcome STREQUAL "ran non-silent")
      if(row_mapper MATCHES "^[0-9]+$" AND row_declared MATCHES "^[0-9]+$")
        if(NOT row_mapper EQUAL row_declared)
          message(FATAL_ERROR
            "sweep: a ${row_outcome} row has mapper ${row_mapper} and declared mapper ${row_declared}")
        endif()
      else()
        message(FATAL_ERROR
          "sweep: a ${row_outcome} row has mapper ${row_mapper} and declared mapper ${row_declared}")
      endif()
    endif()
  endif()
endwhile()

if(NOT row_count EQUAL title_count)
  message(FATAL_ERROR "sweep: ${row_count} rows were written for ${title_count} titles")
endif()
set(row_outcome_total 0)
foreach(outcome IN LISTS outcomes)
  if(NOT "${row_count_${outcome}}" EQUAL "${count_${outcome}}")
    message(FATAL_ERROR
      "sweep: the ${outcome} rows number ${row_count_${outcome}}, not the ${count_${outcome}} the loop counted")
  endif()
  math(EXPR row_outcome_total "${row_outcome_total} + ${row_count_${outcome}}")
endforeach()
if(NOT row_outcome_total EQUAL row_count)
  message(FATAL_ERROR
    "sweep: the outcome column adds up to ${row_outcome_total}, not the ${row_count} rows")
endif()
set(row_region_total 0)
foreach(region_name IN ITEMS pal ntsc unknown)
  if(NOT "${row_count_region_${region_name}}" EQUAL "${count_region_${region_name}}")
    message(FATAL_ERROR
      "sweep: the ${region_name} rows number ${row_count_region_${region_name}}, not the ${count_region_${region_name}} the loop counted")
  endif()
  math(EXPR row_region_total "${row_region_total} + ${row_count_region_${region_name}}")
endforeach()
if(NOT row_region_total EQUAL row_count)
  message(FATAL_ERROR
    "sweep: the region column adds up to ${row_region_total}, not the ${row_count} rows")
endif()
# A loaded row names its region, so its region column is pal or ntsc.
string(REGEX MATCHALL "\tpal\t|\tntsc\t" tsv_loaded "${tsv_text}")
list(LENGTH tsv_loaded loaded_row_count)
set(source_sum 0)
foreach(source_name IN ITEMS option header name default)
  math(EXPR source_sum "${source_sum} + ${count_source_${source_name}}")
endforeach()
if(NOT source_sum EQUAL loaded_row_count)
  message(FATAL_ERROR
    "sweep: the source counts add up to ${source_sum}, not the ${loaded_row_count} loaded rows")
endif()
set(row_mapper_total 0)
foreach(mapper IN LISTS mapper_keys)
  if(NOT "${row_count_mapper_${mapper}}" EQUAL "${count_mapper_${mapper}}")
    message(FATAL_ERROR
      "sweep: the mapper ${mapper} rows number ${row_count_mapper_${mapper}}, not the ${count_mapper_${mapper}} the loop counted")
  endif()
  math(EXPR row_mapper_total "${row_mapper_total} + ${row_count_mapper_${mapper}}")
endforeach()
if(NOT row_mapper_total EQUAL row_count)
  message(FATAL_ERROR
    "sweep: the mapper column adds up to ${row_mapper_total}, not the ${row_count} rows")
endif()
set(row_declared_total 0)
foreach(declared IN LISTS declared_keys)
  if(NOT "${row_count_declared_${declared}}" EQUAL "${count_declared_${declared}}")
    message(FATAL_ERROR
      "sweep: the declared mapper ${declared} rows number ${row_count_declared_${declared}}, not the ${count_declared_${declared}} the loop counted")
  endif()
  math(EXPR row_declared_total "${row_declared_total} + ${row_count_declared_${declared}}")
endforeach()
if(NOT row_declared_total EQUAL row_count)
  message(FATAL_ERROR
    "sweep: the declared mapper column adds up to ${row_declared_total}, not the ${row_count} rows")
endif()
# A cause exists only on a refused row.
set(row_cause_total 0)
foreach(cause IN LISTS cause_keys)
  if(NOT "${row_count_cause_${cause}}" EQUAL "${count_cause_${cause}}")
    message(FATAL_ERROR
      "sweep: the cause ${cause} rows number ${row_count_cause_${cause}}, not the ${count_cause_${cause}} the loop counted")
  endif()
  math(EXPR row_cause_total "${row_cause_total} + ${row_count_cause_${cause}}")
endforeach()
if(NOT row_cause_total EQUAL row_refused)
  message(FATAL_ERROR
    "sweep: the cause counts add up to ${row_cause_total}, not the ${row_refused} refused rows")
endif()

# CMake's list sort is lexical, so pad a numeric mapper to ten digits and give "none" a key that
# sorts before a digit. The ordered result is the mapper keys themselves: none first, then numeric
# order. Both the loader mapper and the declared mapper blocks use it.
function(sweep_mapper_order keys out_var)
  set(mapper_sort "")
  foreach(mapper IN LISTS ${keys})
    if(mapper STREQUAL "none")
      list(APPEND mapper_sort "-none")
    else()
      string(LENGTH "${mapper}" mapper_len)
      math(EXPR mapper_pad "10 - ${mapper_len}")
      string(REPEAT "0" ${mapper_pad} mapper_padding)
      list(APPEND mapper_sort "${mapper_padding}${mapper}")
    endif()
  endforeach()
  list(SORT mapper_sort)
  set(ordered "")
  foreach(key IN LISTS mapper_sort)
    if(key STREQUAL "-none")
      list(APPEND ordered "none")
    else()
      string(REGEX REPLACE "^0+" "" mapper "${key}")
      if(mapper STREQUAL "")
        set(mapper "0")
      endif()
      list(APPEND ordered "${mapper}")
    endif()
  endforeach()
  set(${out_var} "${ordered}" PARENT_SCOPE)
endfunction()

set(press_line "${PRESS}")
if(PRESS STREQUAL "")
  set(press_line "none")
endif()
set(counts "")
foreach(outcome IN LISTS outcomes)
  string(APPEND counts "${outcome}: ${count_${outcome}}\n")
endforeach()
set(by_cause "")
list(SORT cause_keys)
foreach(cause IN LISTS cause_keys)
  string(APPEND by_cause "  ${count_cause_${cause}} ${cause}\n")
endforeach()
sweep_mapper_order(mapper_keys mapper_order)
sweep_mapper_order(declared_keys declared_order)
set(mapper_counts "")
set(mapper_outcomes "")
foreach(mapper IN LISTS mapper_order)
  string(APPEND mapper_counts "mapper ${mapper}: ${count_mapper_${mapper}}\n")
  set(outcome_counts "")
  foreach(outcome IN LISTS outcomes)
    string(REPLACE " " "_" outcome_key "${outcome}")
    string(APPEND outcome_counts " ${outcome}=${count_mapper_outcome_${mapper}_${outcome_key}}")
  endforeach()
  string(APPEND mapper_outcomes "  ${mapper}${outcome_counts}\n")
endforeach()
set(declared_counts "")
set(declared_outcomes "")
foreach(declared IN LISTS declared_order)
  string(APPEND declared_counts "declared mapper ${declared}: ${count_declared_${declared}}\n")
  set(outcome_counts "")
  foreach(outcome IN LISTS outcomes)
    string(REPLACE " " "_" outcome_key "${outcome}")
    string(APPEND outcome_counts " ${outcome}=${count_declared_outcome_${declared}_${outcome_key}}")
  endforeach()
  string(APPEND declared_outcomes "  ${declared}${outcome_counts}\n")
endforeach()
file(WRITE "${out_dir}/report.txt"
  "titles: ${title_count}\nframes: ${FRAMES}\nwindow: ${WINDOW}\ntimeout: ${TIMEOUT}\n"
  "press: ${press_line}\n"
  "${counts}"
  "region pal: ${count_region_pal}\nregion ntsc: ${count_region_ntsc}\n"
  "region unknown: ${count_region_unknown}\n"
  "source option: ${count_source_option}\nsource header: ${count_source_header}\n"
  "source name: ${count_source_name}\nsource default: ${count_source_default}\n"
  "${mapper_counts}"
  "${declared_counts}"
  "outcomes by mapper:\n${mapper_outcomes}"
  "outcomes by declared mapper:\n${declared_outcomes}"
  "pal by name: ${count_pal_by_name}\nntsc by default: ${count_ntsc_by_default}\n"
  "pal name fell back to ntsc: ${count_pal_name_fell_back}\n"
  "refused by cause:\n${by_cause}")
message(STATUS "${title_count} titles\n${counts}results in ${out_dir}")
