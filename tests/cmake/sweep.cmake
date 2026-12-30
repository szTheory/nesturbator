# End-to-end test of scripts/sweep.cmake on copies of tracked test ROMs, fuzz seeds and images
# generated here.
#
#   cmake -DRUNNER=<nesturbator-run> -DFIXTURE=<runner.sweep_fixture> -DSOURCE_DIR=<repository>
#         -DWORK=<scratch dir> -P sweep.cmake

cmake_minimum_required(VERSION 3.25)

foreach(var RUNNER FIXTURE SOURCE_DIR WORK)
  if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
    message(FATAL_ERROR "runner.sweep: -D${var}=... is required")
  endif()
endforeach()

set(silent_rom "${SOURCE_DIR}/tests/roms/nesteroids.nes")
set(sound_rom "${SOURCE_DIR}/tests/roms/dabg.nes")
set(corpus "${SOURCE_DIR}/tests/fuzz/corpus")

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# Runs the script. Extra arguments are passed as they are, so they must hold no semicolon or
# bracket.
function(run_sweep runner library out)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DRUNNER=${runner}" "-DLIBRARY=${library}" "-DOUT=${out}"
      ${ARGN} -P "${SOURCE_DIR}/scripts/sweep.cmake"
    WORKING_DIRECTORY "${WORK}"
    OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr RESULT_VARIABLE rc)
  set(sweep_rc "${rc}" PARENT_SCOPE)
  # CMake wraps error messages, so compare with the white space collapsed.
  string(REGEX REPLACE "[ \r\n]+" " " log "${stdout} ${stderr}")
  set(sweep_log "${log}" PARENT_SCOPE)
endfunction()

function(expect_success case)
  if(NOT sweep_rc STREQUAL "0")
    message(FATAL_ERROR "runner.sweep ${case}: exit ${sweep_rc}\n${sweep_log}")
  endif()
endfunction()

function(expect_failure case text)
  string(FIND "${sweep_log}" "${text}" position)
  if(sweep_rc STREQUAL "0" OR position EQUAL -1)
    message(FATAL_ERROR
      "runner.sweep ${case}: wanted a failure saying '${text}', got exit ${sweep_rc}\n${sweep_log}")
  endif()
endfunction()

function(read_text path out_var)
  file(READ "${path}" text)
  string(REPLACE "\r" "" text "${text}")
  set(${out_var} "${text}" PARENT_SCOPE)
endfunction()

# The whole report, from its settings, the seven counts, the region and source split, the mapper
# and declared-mapper blocks, the two derived counts and the cause lines.
function(expect_report case out titles frames window timeout press non_silent silent refused
    jammed timed_out crashed failed region_pal region_ntsc region_unknown source_option
    source_header source_name source_default mapper_counts declared_counts mapper_outcomes
    declared_outcomes pal_by_name ntsc_by_default fell_back causes)
  read_text("${out}/report.txt" report)
  set(wanted "titles: ${titles}\nframes: ${frames}\nwindow: ${window}\ntimeout: ${timeout}\n")
  string(APPEND wanted "press: ${press}\n")
  string(APPEND wanted "ran non-silent: ${non_silent}\nran silent: ${silent}\n")
  string(APPEND wanted "refused: ${refused}\njammed: ${jammed}\ntimed out: ${timed_out}\n")
  string(APPEND wanted "crashed: ${crashed}\nfailed: ${failed}\n")
  string(APPEND wanted "region pal: ${region_pal}\nregion ntsc: ${region_ntsc}\n")
  string(APPEND wanted "region unknown: ${region_unknown}\n")
  string(APPEND wanted "source option: ${source_option}\nsource header: ${source_header}\n")
  string(APPEND wanted "source name: ${source_name}\nsource default: ${source_default}\n")
  string(APPEND wanted "${mapper_counts}")
  string(APPEND wanted "${declared_counts}")
  string(APPEND wanted "outcomes by mapper:\n${mapper_outcomes}")
  string(APPEND wanted "outcomes by declared mapper:\n${declared_outcomes}")
  string(APPEND wanted "pal by name: ${pal_by_name}\nntsc by default: ${ntsc_by_default}\n")
  string(APPEND wanted "pal name fell back to ntsc: ${fell_back}\n")
  string(APPEND wanted "refused by cause:\n${causes}")
  if(NOT report STREQUAL wanted)
    message(FATAL_ERROR
      "runner.sweep ${case}: report differs\n--- got\n${report}--- wanted\n${wanted}")
  endif()
endfunction()

# The library files made here, so that each can be checked after a sweep.
set_property(GLOBAL PROPERTY file_count 0)
function(remember path)
  get_property(n GLOBAL PROPERTY file_count)
  file(SHA256 "${path}" hash)
  set_property(GLOBAL PROPERTY file_${n} "${path}")
  set_property(GLOBAL PROPERTY hash_${n} "${hash}")
  math(EXPR n "${n} + 1")
  set_property(GLOBAL PROPERTY file_count ${n})
endfunction()

function(add_file source target)
  file(COPY_FILE "${source}" "${target}")
  remember("${target}")
endfunction()

function(snapshot out_var)
  file(GLOB_RECURSE entries LIST_DIRECTORIES true "${WORK}/lib-names [[]x]/*"
    "${WORK}/lib-mixed/*" "${WORK}/lib-mapper/*" "${WORK}/lib-odd/*" "${WORK}/lib-one/*"
    "${WORK}/lib-seeds/*" "${WORK}/lib-boundary/*")
  set(${out_var} "${entries}" PARENT_SCOPE)
endfunction()

function(expect_library_unchanged case)
  get_property(n GLOBAL PROPERTY file_count)
  math(EXPR last "${n} - 1")
  foreach(i RANGE ${last})
    get_property(path GLOBAL PROPERTY file_${i})
    get_property(wanted GLOBAL PROPERTY hash_${i})
    if(NOT EXISTS "${path}")
      message(FATAL_ERROR "runner.sweep ${case}: library file is gone: ${path}")
    endif()
    file(SHA256 "${path}" hash)
    if(NOT hash STREQUAL wanted)
      message(FATAL_ERROR "runner.sweep ${case}: library file changed: ${path}")
    endif()
  endforeach()
  snapshot(now)
  if(NOT now STREQUAL library_entries)
    message(FATAL_ERROR "runner.sweep ${case}: library entries differ\n${now}\n${library_entries}")
  endif()
endfunction()

# Names that CMake's lists would merge or split.
set(names "${WORK}/lib-names [x]")
file(MAKE_DIRECTORY "${names}/sub [x]")
add_file("${silent_rom}" "${names}/a [.nes")
add_file("${silent_rom}" "${names}/c [!].nes")
add_file("${silent_rom}" "${names}/d;e.nes")
add_file("${silent_rom}" "${names}/e ].nes")
add_file("${silent_rom}" "${names}/g \$x {y}.nes")
add_file("${silent_rom}" "${names}/UPPER.NES")
add_file("${silent_rom}" "${names}/sub [x]/inner.nes")
file(WRITE "${names}/notes.txt" "not a game\n")
remember("${names}/notes.txt")

# One or more titles for each outcome that needs no special settings.
set(mixed "${WORK}/lib-mixed")
file(MAKE_DIRECTORY "${mixed}")
add_file("${silent_rom}" "${mixed}/silent.nes")
set(europe "nesteroids (Europe).nes")
add_file("${silent_rom}" "${mixed}/${europe}")
add_file("${sound_rom}" "${mixed}/sound.nes")
add_file("${corpus}/mapper-206" "${mixed}/mapper-206.nes")
add_file("${corpus}/mapper-206" "${mixed}/mapper-206 again.nes")
add_file("${corpus}/mmc3-four-screen" "${mixed}/four-screen.nes")
add_file("${corpus}/truncated-header" "${mixed}/truncated.nes")
execute_process(COMMAND "${FIXTURE}" jam "${mixed}/jam.nes" RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "runner.sweep: the fixture could not write the JAM image (${rc})")
endif()
remember("${mixed}/jam.nes")
execute_process(COMMAND "${FIXTURE}" pal "${mixed}/pal.nes" RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "runner.sweep: the fixture could not write the PAL image (${rc})")
endif()
remember("${mixed}/pal.nes")
set(fallback_image "Fallback (Europe).nes")
execute_process(COMMAND "${FIXTURE}" fallback "${mixed}/${fallback_image}" RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "runner.sweep: the fixture could not write the fallback image (${rc})")
endif()
remember("${mixed}/${fallback_image}")
file(WRITE "${mixed}/zero.nes" "")
remember("${mixed}/zero.nes")

set(one "${WORK}/lib-one")
file(MAKE_DIRECTORY "${one}")
add_file("${silent_rom}" "${one}/one.nes")

# Every other loader seed: none may crash the runner or fail to be read.
set(seeds "${WORK}/lib-seeds")
file(MAKE_DIRECTORY "${seeds}")
file(GLOB seed_files RELATIVE "${corpus}" "${corpus}/*")
list(REMOVE_ITEM seed_files empty)
list(LENGTH seed_files seed_count)
foreach(seed IN LISTS seed_files)
  add_file("${corpus}/${seed}" "${seeds}/${seed}.nes")
endforeach()

# Two boards in one library, so that the mapper column must tell them apart.
set(mapper_lib "${WORK}/lib-mapper")
file(MAKE_DIRECTORY "${mapper_lib}")
add_file("${SOURCE_DIR}/tests/roms/mmc5.nes" "${mapper_lib}/mmc5.nes")
add_file("${silent_rom}" "${mapper_lib}/nesteroids.nes")

# The iNES 1 mapper-field boundary: mapper 15 has a zero high nibble in byte 7 and no board
# profile, while mapper 16 sets byte 7 bit 4 and is refused by the default board's mapper range.
set(boundary "${WORK}/lib-boundary")
file(MAKE_DIRECTORY "${boundary}")
execute_process(COMMAND "${FIXTURE}" mapper15 "${boundary}/mapper15.nes" RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "runner.sweep: the fixture could not write the mapper-15 image (${rc})")
endif()
remember("${boundary}/mapper15.nes")
execute_process(COMMAND "${FIXTURE}" mapper16 "${boundary}/mapper16.nes" RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "runner.sweep: the fixture could not write the mapper-16 image (${rc})")
endif()
remember("${boundary}/mapper16.nes")

# macOS metadata files are not titles, and a name cannot break its row.
set(odd "${WORK}/lib-odd")
file(MAKE_DIRECTORY "${odd}/sub")
add_file("${silent_rom}" "${odd}/plain.nes")
file(WRITE "${odd}/._plain.nes" "metadata\n")
remember("${odd}/._plain.nes")
file(WRITE "${odd}/sub/._inner.nes" "metadata\n")
remember("${odd}/sub/._inner.nes")
set(odd_count 1)
# Windows does not allow these characters in a name.
if(NOT CMAKE_HOST_WIN32)
  add_file("${silent_rom}" "${odd}/tab\there.nes")
  add_file("${silent_rom}" "${odd}/line\nbreak.nes")
  set(odd_count 3)
endif()
set(metadata_only "${WORK}/metadata-only")
file(MAKE_DIRECTORY "${metadata_only}")
file(WRITE "${metadata_only}/._gone.nes" "metadata\n")

snapshot(library_entries)

set(out "${WORK}/out-names")
run_sweep("${RUNNER}" "${names}" "${out}" -DFRAMES=60 -DPRESS=)
expect_success(names)
expect_report(names "${out}" 7 60 1:60 60 none 0 7 0 0 0 0 0 0 7 0 0 0 0 7
  "mapper 0: 7\n"
  "declared mapper 0: 7\n"
  "  0 ran non-silent=0 ran silent=7 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  "  0 ran non-silent=0 ran silent=7 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  0 7 0 "")
read_text("${out}/titles.tsv" tsv)
foreach(name IN ITEMS "a [.nes" "c [!].nes" "d\\;e.nes" "e ].nes" "g \$x {y}.nes" "UPPER.NES"
    "sub [x]/inner.nes")
  # A quoted ITEMS entry keeps its semicolon only when escaped.
  string(REPLACE "\\;" ";" name "${name}")
  string(FIND "${tsv}" "ran silent\tntsc\tdefault\t0\t0\t0\t\t\t${name}\n" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "runner.sweep names: titles.tsv lacks '${name}':\n${tsv}")
  endif()
endforeach()

set(out "${WORK}/out-odd")
run_sweep("${RUNNER}" "${odd}" "${out}" -DFRAMES=60 -DPRESS=)
expect_success(odd)
expect_report(odd "${out}" ${odd_count} 60 1:60 60 none 0 ${odd_count} 0 0 0 0 0 0 ${odd_count} 0
  0 0 0 ${odd_count}
  "mapper 0: ${odd_count}\n"
  "declared mapper 0: ${odd_count}\n"
  "  0 ran non-silent=0 ran silent=${odd_count} refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  "  0 ran non-silent=0 ran silent=${odd_count} refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  0 ${odd_count} 0 "")
read_text("${out}/titles.tsv" tsv)
set(names_wanted "plain.nes")
if(NOT CMAKE_HOST_WIN32)
  list(APPEND names_wanted "tab here.nes" "line break.nes")
endif()
foreach(name IN LISTS names_wanted)
  string(FIND "${tsv}" "ran silent\tntsc\tdefault\t0\t0\t0\t\t\t${name}\n" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "runner.sweep odd: titles.tsv lacks '${name}':\n${tsv}")
  endif()
endforeach()

set(out "${WORK}/out-mixed")
# dabg sounds only in the first second.
run_sweep("${RUNNER}" "${mixed}" "${out}" -DFRAMES=600 -DWINDOW=1:600 -DPRESS=)
expect_success(mixed)
# Sorted by cause token.
set(causes "  1 four-screen\n")
string(APPEND causes "  1 header\n")
string(APPEND causes "  2 mapper-range\n")
string(APPEND causes "  1 pal-board\n")
set(mapper_counts "mapper none: 6\nmapper 0: 4\nmapper 4: 1\n")
set(declared_counts "declared mapper none: 2\ndeclared mapper 0: 4\n")
string(APPEND declared_counts "declared mapper 4: 3\ndeclared mapper 206: 2\n")
set(mapper_outcomes "  none ran non-silent=0 ran silent=0 refused=5 jammed=0 timed out=0 crashed=0 failed=1\n")
string(APPEND mapper_outcomes
  "  0 ran non-silent=1 ran silent=2 refused=0 jammed=1 timed out=0 crashed=0 failed=0\n")
string(APPEND mapper_outcomes
  "  4 ran non-silent=0 ran silent=1 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n")
set(declared_outcomes
  "  none ran non-silent=0 ran silent=0 refused=1 jammed=0 timed out=0 crashed=0 failed=1\n")
string(APPEND declared_outcomes
  "  0 ran non-silent=1 ran silent=2 refused=0 jammed=1 timed out=0 crashed=0 failed=0\n")
string(APPEND declared_outcomes
  "  4 ran non-silent=0 ran silent=1 refused=2 jammed=0 timed out=0 crashed=0 failed=0\n")
string(APPEND declared_outcomes
  "  206 ran non-silent=0 ran silent=0 refused=2 jammed=0 timed out=0 crashed=0 failed=0\n")
expect_report(mixed "${out}" 11 600 1:600 60 none 1 3 5 1 0 0 1 1 4 6 0 1 1 3
  "${mapper_counts}" "${declared_counts}" "${mapper_outcomes}" "${declared_outcomes}" 1 2 1
  "${causes}")
read_text("${out}/titles.tsv" tsv)
# The European-named copy is PAL because of its name.
string(FIND "${tsv}" "ran silent\tpal\tname\t0\t0\t0\t\t\t${europe}\n" position)
if(position EQUAL -1)
  message(FATAL_ERROR "runner.sweep mixed: titles.tsv lacks the pal/name row:\n${tsv}")
endif()
# A name-picked PAL that loads only at NTSC carries the notice in its row.
string(FIND "${tsv}"
  "ran silent\tntsc\tdefault\t4\t4\t4\t\tthe file name selects PAL, but this cartridge loads only at NTSC, running it at NTSC\t${fallback_image}\n"
  position)
if(position EQUAL -1)
  message(FATAL_ERROR "runner.sweep mixed: titles.tsv lacks the fallback row:\n${tsv}")
endif()
# A failed title names the runner's first error line; its own header declares nothing.
string(FIND "${tsv}" "failed\tunknown\t-\tnone\tnone\tnone\t\tcannot read cartridge" position)
if(position EQUAL -1)
  message(FATAL_ERROR "runner.sweep mixed: titles.tsv lacks the failed cause:\n${tsv}")
endif()
# A refused row carries the mapper its own header declares, beside the loader's none, and the
# stable cause token beside the sentence.
foreach(row IN ITEMS
    "refused\tunknown\t-\tnone\t206\t0\tmapper-range\tmapper 206 is not supported, supported mappers are 0, 1, 2, 3, 4, 5, 7, 9, 11, 23, 33, 37, 47, 66, 69, 71, 79, 87, 118 and 119\tmapper-206.nes"
    "refused\tunknown\t-\tnone\t4\t0\tfour-screen\tfour-screen cartridges are not supported\tfour-screen.nes"
    "refused\tunknown\t-\tnone\t4\t4\tpal-board\tmapper 4 submapper 4 is not supported with PAL timing\tpal.nes"
    "refused\tunknown\t-\tnone\tnone\tnone\theader\tnot an iNES image: the file is shorter than 16 bytes, above 64 MiB, or lacks the NES magic\ttruncated.nes")
  string(FIND "${tsv}" "${row}\n" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "runner.sweep mixed: titles.tsv lacks '${row}':\n${tsv}")
  endif()
endforeach()

# A mapper-5 title and a mapper-0 title in one library: the mapper column separates them and the
# report counts each board.
set(out "${WORK}/out-mapper")
run_sweep("${RUNNER}" "${mapper_lib}" "${out}" -DFRAMES=60 -DPRESS=)
expect_success(mapper)
set(mapper_counts "mapper 0: 1\nmapper 5: 1\n")
set(declared_counts "declared mapper 0: 1\ndeclared mapper 5: 1\n")
set(mapper_outcomes
  "  0 ran non-silent=0 ran silent=1 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n")
string(APPEND mapper_outcomes
  "  5 ran non-silent=1 ran silent=0 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n")
set(declared_outcomes
  "  0 ran non-silent=0 ran silent=1 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n")
string(APPEND declared_outcomes
  "  5 ran non-silent=1 ran silent=0 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n")
expect_report(mapper "${out}" 2 60 1:60 60 none 1 1 0 0 0 0 0 0 2 0 0 0 0 2
  "${mapper_counts}" "${declared_counts}" "${mapper_outcomes}" "${declared_outcomes}" 0 2 0 "")
read_text("${out}/titles.tsv" tsv)
foreach(row IN ITEMS "ran non-silent\tntsc\tdefault\t5\t5\t0\t\t\tmmc5.nes"
    "ran silent\tntsc\tdefault\t0\t0\t0\t\t\tnesteroids.nes")
  string(FIND "${tsv}" "${row}\n" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "runner.sweep mapper: titles.tsv lacks '${row}':\n${tsv}")
  endif()
endforeach()

# The iNES 1 mapper-field boundary: both images are refused, each by its own check, and the
# declared mapper is read from the header rather than restated from the loader.
set(out "${WORK}/out-boundary")
run_sweep("${RUNNER}" "${boundary}" "${out}" -DFRAMES=60 -DPRESS=)
expect_success(boundary)
read_text("${out}/report.txt" report)
foreach(line IN ITEMS "mapper none: 2" "declared mapper 15: 1" "declared mapper 16: 1"
    "refused by cause:" "  1 mapper-range" "  1 profile-mapper")
  string(FIND "${report}" "${line}\n" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "runner.sweep boundary: report lacks '${line}':\n${report}")
  endif()
endforeach()
read_text("${out}/titles.tsv" tsv)
foreach(row IN ITEMS
    "refused\tunknown\t-\tnone\t15\t0\tprofile-mapper\tmapper 15 is not supported, supported mappers are 0, 1, 2, 3, 4, 5, 7, 9, 11, 23, 33, 37, 47, 66, 69, 71, 79, 87, 118 and 119\tmapper15.nes"
    "refused\tunknown\t-\tnone\t16\t0\tmapper-range\tmapper 16 is not supported, supported mappers are 0, 1, 2, 3, 4, 5, 7, 9, 11, 23, 33, 37, 47, 66, 69, 71, 79, 87, 118 and 119\tmapper16.nes")
  string(FIND "${tsv}" "${row}\n" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "runner.sweep boundary: titles.tsv lacks '${row}':\n${tsv}")
  endif()
endforeach()

# A pressed title run: the fixture answers Start as a game that is heard.
set(out "${WORK}/out-press")
run_sweep("${FIXTURE}" "${one}" "${out}" -DFRAMES=600 -DPRESS=Start@30)
expect_success(press)
expect_report(press "${out}" 1 600 61:600 60 Start@30 1 0 0 0 0 0 0 1 0 0 0 0 1 0
  "mapper 0: 1\n"
  "declared mapper 0: 1\n"
  "  0 ran non-silent=1 ran silent=0 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  "  0 ran non-silent=1 ran silent=0 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  1 0 0 "")
read_text("${out}/titles.tsv" tsv)
if(NOT tsv STREQUAL "ran non-silent\tpal\tname\t0\t0\t0\t\t\tone.nes\n")
  message(FATAL_ERROR "runner.sweep press: titles.tsv differs:\n${tsv}")
endif()

set(out "${WORK}/out-timeout")
run_sweep("${RUNNER}" "${one}" "${out}" -DFRAMES=4294967295 -DTIMEOUT=1)
expect_success(timeout)
expect_report(timeout "${out}" 1 4294967295 61:4294967295 1 Start@120 0 0 0 0 1 0 0 0 0 1 0 0 0 0
  "mapper none: 1\n"
  "declared mapper 0: 1\n"
  "  none ran non-silent=0 ran silent=0 refused=0 jammed=0 timed out=1 crashed=0 failed=0\n"
  "  0 ran non-silent=0 ran silent=0 refused=0 jammed=0 timed out=1 crashed=0 failed=0\n"
  0 0 0 "")

set(out "${WORK}/out-crash")
run_sweep("${FIXTURE}" "${one}" "${out}" -DFRAMES=60 -DPRESS=)
expect_success(crash)
expect_report(crash "${out}" 1 60 1:60 60 none 0 0 0 0 0 1 0 0 0 1 0 0 0 0
  "mapper none: 1\n"
  "declared mapper 0: 1\n"
  "  none ran non-silent=0 ran silent=0 refused=0 jammed=0 timed out=0 crashed=1 failed=0\n"
  "  0 ran non-silent=0 ran silent=0 refused=0 jammed=0 timed out=0 crashed=1 failed=0\n"
  0 0 0 "")

set(out "${WORK}/out-seeds")
run_sweep("${RUNNER}" "${seeds}" "${out}" -DFRAMES=1 -DPRESS=)
expect_success(seeds)
read_text("${out}/report.txt" report)
foreach(line IN ITEMS "titles: ${seed_count}" "timed out: 0" "crashed: 0" "failed: 0")
  string(FIND "${report}" "${line}\n" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "runner.sweep seeds: report lacks '${line}':\n${report}")
  endif()
endforeach()

expect_library_unchanged(sweeps)
foreach(case IN ITEMS names mixed mapper press timeout crash seeds)
  if(EXISTS "${WORK}/out-${case}/sweep-work")
    message(FATAL_ERROR "runner.sweep ${case}: sweep-work was left behind")
  endif()
endforeach()

# Nothing to sweep.
file(MAKE_DIRECTORY "${WORK}/none" "${WORK}/text-only")
file(WRITE "${WORK}/text-only/notes.txt" "not a game\n")
foreach(library IN ITEMS none text-only metadata-only)
  run_sweep("${RUNNER}" "${WORK}/${library}" "${WORK}/out-${library}")
  expect_failure(${library} "no .nes files were found")
endforeach()

# Bad settings stop before any title runs and before anything is made.
set(out "${WORK}/out-bad")
run_sweep("${WORK}/no-such-runner" "${one}" "${out}")
expect_failure(missing-runner "RUNNER")
run_sweep("${CMAKE_COMMAND}" "${one}" "${out}")
expect_failure(wrong-runner "RUNNER")
# A runner that answers --version but has no --audio-window.
set(ENV{SWEEP_FIXTURE_OLD} 1)
run_sweep("${FIXTURE}" "${one}" "${out}")
expect_failure(old-runner "failed the --press/--audio-window probe")
unset(ENV{SWEEP_FIXTURE_OLD})
# A runner from before the mapper field: the probe must reject its info line.
set(ENV{SWEEP_FIXTURE_NO_MAPPER} 1)
run_sweep("${FIXTURE}" "${one}" "${out}")
expect_failure(no-mapper "failed the --press/--audio-window probe")
unset(ENV{SWEEP_FIXTURE_NO_MAPPER})
# A runner that prints the mapper field but no submapper field: the probe rejects it before any
# title runs.
set(ENV{SWEEP_FIXTURE_NO_SUBMAPPER} 1)
run_sweep("${FIXTURE}" "${one}" "${out}")
expect_failure(no-submapper "failed the --press/--audio-window probe")
unset(ENV{SWEEP_FIXTURE_NO_SUBMAPPER})
# A submapper that is not a number is rejected by the same anchored pattern.
set(ENV{SWEEP_FIXTURE_BAD_SUBMAPPER} 1)
run_sweep("${FIXTURE}" "${one}" "${out}")
expect_failure(bad-submapper "failed the --press/--audio-window probe")
unset(ENV{SWEEP_FIXTURE_BAD_SUBMAPPER})
# A loaded title whose runner mapper disagrees with its header fails and names the title.
set(ENV{SWEEP_FIXTURE_WRONG_MAPPER} 1)
run_sweep("${FIXTURE}" "${one}" "${WORK}/out-wrong-mapper" -DFRAMES=60 -DPRESS=)
expect_failure(wrong-mapper "declares mapper 0 but the runner loaded mapper 5")
unset(ENV{SWEEP_FIXTURE_WRONG_MAPPER})
# A completed run whose info line is unreadable fails: a mapper that is not a number, an extra
# trailing field, and a missing mapper field.
set(ENV{SWEEP_FIXTURE_BAD_MAPPER} 1)
run_sweep("${FIXTURE}" "${one}" "${WORK}/out-bad-mapper" -DFRAMES=60 -DPRESS=)
expect_failure(bad-mapper "the --info line is missing or unreadable")
unset(ENV{SWEEP_FIXTURE_BAD_MAPPER})
set(ENV{SWEEP_FIXTURE_EXTRA_FIELD} 1)
run_sweep("${FIXTURE}" "${one}" "${WORK}/out-extra-field" -DFRAMES=60 -DPRESS=)
expect_failure(extra-field "the --info line is missing or unreadable")
unset(ENV{SWEEP_FIXTURE_EXTRA_FIELD})
set(ENV{SWEEP_FIXTURE_TITLE_NO_MAPPER} 1)
run_sweep("${FIXTURE}" "${one}" "${WORK}/out-title-no-mapper" -DFRAMES=60 -DPRESS=)
expect_failure(title-no-mapper "the --info line is missing or unreadable")
unset(ENV{SWEEP_FIXTURE_TITLE_NO_MAPPER})
foreach(window IN ITEMS 0:10 10:9 1:601 600)
  run_sweep("${RUNNER}" "${one}" "${out}" -DFRAMES=600 -DWINDOW=${window})
  expect_failure(window-${window} "WINDOW")
endforeach()
# A malformed or out-of-range press stops before any title runs.
foreach(bad_press IN ITEMS Start Start@0 Start@x)
  run_sweep("${RUNNER}" "${one}" "${out}" -DFRAMES=600 "-DPRESS=${bad_press}")
  expect_failure(press-${bad_press} "PRESS must be <button>@<frame>")
endforeach()
run_sweep("${RUNNER}" "${one}" "${out}" -DFRAMES=600 -DPRESS=Start@601)
expect_failure(press-beyond "PRESS frame 601 is beyond FRAMES 600")
if(EXISTS "${out}")
  message(FATAL_ERROR "runner.sweep: a refused run made ${out}")
endif()

# The library is never written: OUT in it, or it in the work folder.
function(refused case library out text)
  run_sweep("${RUNNER}" "${library}" "${out}" -DFRAMES=60)
  expect_failure(${case} "${text}")
  expect_library_unchanged(${case})
endfunction()

set(inside "OUT must not be LIBRARY or inside it")
refused(out-is-library "${names}" "${names}" "${inside}")
refused(out-under-library "${mixed}" "${mixed}/results/new" "${inside}")
string(TOUPPER "${mixed}" upper)
refused(out-other-case "${mixed}" "${upper}/results" "${inside}")

set(work_message "LIBRARY must not be OUT/sweep-work or inside it")
foreach(case IN ITEMS equal under)
  set(out "${WORK}/out-work-${case}")
  if(case STREQUAL "equal")
    set(library "${out}/sweep-work")
  else()
    set(library "${out}/sweep-work/games")
  endif()
  file(MAKE_DIRECTORY "${library}")
  file(COPY_FILE "${silent_rom}" "${library}/kept.nes")
  refused(library-work-${case} "${library}" "${out}" "${work_message}")
  if(NOT EXISTS "${library}/kept.nes")
    message(FATAL_ERROR "runner.sweep library-work-${case}: the title is gone")
  endif()
endforeach()

set(out "${WORK}/out-leftover")
file(MAKE_DIRECTORY "${out}/sweep-work")
file(WRITE "${out}/sweep-work/marker" "mine\n")
refused(leftover "${one}" "${out}" "remove it")
if(NOT EXISTS "${out}/sweep-work/marker")
  message(FATAL_ERROR "runner.sweep leftover: the marker was removed")
endif()

# Elsewhere than on Windows a backslash is part of a name, which the script cannot resolve.
if(NOT CMAKE_HOST_WIN32)
  set(backslash "a folder path with a backslash is not supported")
  refused(library-backslash "${WORK}/lib\\one" "${WORK}/out-backslash" "${backslash}")
  refused(out-backslash "${one}" "${WORK}/out\\backslash" "${backslash}")
endif()

# Windows needs a privilege to make symbolic links.
if(NOT CMAKE_HOST_WIN32)
  file(CREATE_LINK "${names}/sub [x]" "${WORK}/link-into" SYMBOLIC)
  refused(out-through-link "${names}" "${WORK}/link-into/results" "${inside}")
  file(CREATE_LINK "${WORK}/nowhere" "${WORK}/link-dangling" SYMBOLIC)
  refused(out-dangling-link "${one}" "${WORK}/link-dangling/results" "symbolic link")
  foreach(result IN ITEMS report.txt titles.tsv)
    set(out "${WORK}/out-linked-${result}")
    file(MAKE_DIRECTORY "${out}")
    file(CREATE_LINK "${one}/one.nes" "${out}/${result}" SYMBOLIC)
    refused(linked-${result} "${one}" "${out}" "symbolic link")
  endforeach()
endif()

# Result files that are hard links to a title are replaced, not written through.
set(out "${WORK}/out-hard-linked")
file(MAKE_DIRECTORY "${out}")
file(CREATE_LINK "${one}/one.nes" "${out}/report.txt")
file(CREATE_LINK "${one}/one.nes" "${out}/titles.tsv")
run_sweep("${RUNNER}" "${one}" "${out}" -DFRAMES=60 -DPRESS=)
expect_success(hard-linked)
expect_report(hard-linked "${out}" 1 60 1:60 60 none 0 1 0 0 0 0 0 0 1 0 0 0 0 1
  "mapper 0: 1\n"
  "declared mapper 0: 1\n"
  "  0 ran non-silent=0 ran silent=1 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  "  0 ran non-silent=0 ran silent=1 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  0 1 0 "")
expect_library_unchanged(hard-linked)

# A second run into the same OUT, with relative paths, describes only itself.
set(out "${WORK}/out-mixed")
run_sweep("${RUNNER}" lib-one out-mixed -DFRAMES=600)
expect_success(again)
expect_report(again "${out}" 1 600 61:600 60 Start@120 0 1 0 0 0 0 0 0 1 0 0 0 0 1
  "mapper 0: 1\n"
  "declared mapper 0: 1\n"
  "  0 ran non-silent=0 ran silent=1 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  "  0 ran non-silent=0 ran silent=1 refused=0 jammed=0 timed out=0 crashed=0 failed=0\n"
  0 1 0 "")
read_text("${out}/titles.tsv" tsv)
if(NOT tsv STREQUAL "ran silent\tntsc\tdefault\t0\t0\t0\t\t\tone.nes\n")
  message(FATAL_ERROR "runner.sweep again: titles.tsv differs:\n${tsv}")
endif()
expect_library_unchanged(again)
