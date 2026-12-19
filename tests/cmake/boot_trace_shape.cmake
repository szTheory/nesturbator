cmake_minimum_required(VERSION 3.25)

# 61-02: the sanitized boot-trace shape checker's self-test. It writes a valid
# synthetic trace, proves the checker accepts it, then writes one mutation per
# rejection and proves each fails with its named reason. No real ROM is used and
# every file stays under WORK.

if(NOT DEFINED BOOT_TRACE OR BOOT_TRACE STREQUAL "")
  message(FATAL_ERROR "boot_trace_shape: BOOT_TRACE is not set")
endif()
if(NOT DEFINED WORK OR WORK STREQUAL "")
  message(FATAL_ERROR "boot_trace_shape: WORK is not set")
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# 64-character lowercase hex digests. Distinct values mark the relations the
# checker must see: start != title, stage != start, scripted input != idle
# input, and the split bands differ.
string(REPEAT "11" 32 H1)
string(REPEAT "22" 32 H2)
string(REPEAT "33" 32 H3)
string(REPEAT "44" 32 H4)
string(REPEAT "55" 32 H5)
string(REPEAT "66" 32 H6)
string(REPEAT "77" 32 T5)
string(REPEAT "88" 32 B5)
string(REPEAT "99" 32 I1)
string(REPEAT "aa" 32 I7)

set(HEADER "# Phase 61 boot-to-play trace. Sanitized: no ROM bytes, title, path, frame content or cycle count.\n# split_row 100\n# checkpoints title 120 start 360 stage 720 input 900 split 960 audio 1200\n# run 1s region=ntsc\n# run 1i region=ntsc\n# input 1s Start@300 Right@840; 1i none\n")

set(ROW_TITLE "1s\ttitle\t120\t0\t${H1}\t${H1}\t${H1}\t${H1}\t${H1}\t3000\t0\n")
set(ROW_START "1s\tstart\t360\t0\t${H2}\t${H2}\t${H2}\t${H2}\t${H2}\t3000\t100\n")
set(ROW_STAGE "1s\tstage\t720\t0\t${H3}\t${H3}\t${H3}\t${H3}\t${H3}\t3000\t4000\n")
set(ROW_INPUT "1s\tinput\t900\t0\t${H4}\t${H4}\t${H4}\t${H4}\t${H4}\t3000\t4000\n")
set(ROW_SPLIT "1s\tsplit\t960\t0\t${H5}\t${T5}\t${B5}\t${H5}\t${H5}\t3000\t0\n")
set(ROW_AUDIO "1s\taudio\t1200\t0\t${H6}\t${H6}\t${H6}\t${H6}\t${H6}\t3000\t0\n")
set(ROW_I_TITLE "1i\ttitle\t120\t0\t${I1}\t${I1}\t${I1}\t${I1}\t${I1}\t3000\t0\n")
set(ROW_I_START "1i\tstart\t360\t0\t${I1}\t${I1}\t${I1}\t${I1}\t${I1}\t3000\t0\n")
set(ROW_I_STAGE "1i\tstage\t720\t0\t${I1}\t${I1}\t${I1}\t${I1}\t${I1}\t3000\t0\n")
set(ROW_I_INPUT "1i\tinput\t900\t0\t${I7}\t${I7}\t${I7}\t${I7}\t${I7}\t3000\t0\n")
set(ROW_I_SPLIT "1i\tsplit\t960\t0\t${I1}\t${I1}\t${I1}\t${I1}\t${I1}\t3000\t0\n")
set(ROW_I_AUDIO "1i\taudio\t1200\t0\t${I1}\t${I1}\t${I1}\t${I1}\t${I1}\t3000\t0\n")

set(VALID "${HEADER}${ROW_TITLE}${ROW_START}${ROW_STAGE}${ROW_INPUT}${ROW_SPLIT}${ROW_AUDIO}${ROW_I_TITLE}${ROW_I_START}${ROW_I_STAGE}${ROW_I_INPUT}${ROW_I_SPLIT}${ROW_I_AUDIO}")

file(WRITE "${WORK}/valid.tsv" "${VALID}")

# Runs the checker and returns the exit status in out_status and stderr in out_err.
function(run_shape path out_status out_err)
  execute_process(
    COMMAND "${BOOT_TRACE}" --check-shape "${path}"
    RESULT_VARIABLE status
    OUTPUT_VARIABLE output
    ERROR_VARIABLE err)
  set(${out_status} "${status}" PARENT_SCOPE)
  set(${out_err} "${err}" PARENT_SCOPE)
endfunction()

function(expect_ok path label)
  run_shape("${path}" status err)
  if(NOT status EQUAL 0)
    message(FATAL_ERROR "boot_trace_shape: ${label}: valid trace rejected: ${err}")
  endif()
endfunction()

function(expect_fail path label reason)
  run_shape("${path}" status err)
  if(status EQUAL 0)
    message(FATAL_ERROR "boot_trace_shape: ${label}: mutation was accepted")
  endif()
  string(FIND "${err}" "${reason}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "boot_trace_shape: ${label}: expected reason '${reason}', got: ${err}")
  endif()
endfunction()

expect_ok("${WORK}/valid.tsv" "valid")

# A path separator anywhere.
file(WRITE "${WORK}/path.tsv" "${VALID}# a/b\n")
expect_fail("${WORK}/path.tsv" "path" "path separator")

# The word ticks anywhere.
file(WRITE "${WORK}/ticks.tsv" "${VALID}# ticks 42\n")
expect_fail("${WORK}/ticks.tsv" "ticks" "ticks token")

# A digest that is not 64 lowercase hex.
string(REPEAT "g" 64 G)
string(REPLACE "${H1}" "${G}" DIGEST "${VALID}")
file(WRITE "${WORK}/digest.tsv" "${DIGEST}")
expect_fail("${WORK}/digest.tsv" "digest" "digest")

# An empty file and a comments-only file: no scripted/idle pair at all.
file(WRITE "${WORK}/empty.tsv" "")
expect_fail("${WORK}/empty.tsv" "empty" "too few rows")
file(WRITE "${WORK}/comments.tsv" "${HEADER}")
expect_fail("${WORK}/comments.tsv" "comments" "too few rows")

# Every idle row removed: fewer rows than one scripted/idle pair.
set(I_ROWS "${ROW_I_TITLE}${ROW_I_START}${ROW_I_STAGE}${ROW_I_INPUT}${ROW_I_SPLIT}${ROW_I_AUDIO}")
string(REPLACE "${I_ROWS}" "" NO_IDLE "${VALID}")
file(WRITE "${WORK}/no_idle.tsv" "${NO_IDLE}")
expect_fail("${WORK}/no_idle.tsv" "no_idle" "too few rows")

# A missing # run header for a run that has rows.
string(REPLACE "# run 1i region=ntsc\n" "" NO_HEADER "${VALID}")
file(WRITE "${WORK}/no_header.tsv" "${NO_HEADER}")
expect_fail("${WORK}/no_header.tsv" "no_header" "run header missing or duplicated")

# A missing milestone, keeping the row count so the shape checks it.
string(REPLACE "1s\taudio\t1200" "1s\tsplit\t1200" MISSING "${VALID}")
file(WRITE "${WORK}/missing.tsv" "${MISSING}")
expect_fail("${WORK}/missing.tsv" "missing" "milestone missing or out of order")

# The idle start hash must equal the idle title hash in fixture mode.
string(REPLACE "${ROW_I_START}" "1i\tstart\t360\t0\t${I7}\t${I7}\t${I7}\t${I7}\t${I7}\t3000\t0\n"
  IDLE_START "${VALID}")
file(WRITE "${WORK}/idle_start.tsv" "${IDLE_START}")
expect_fail("${WORK}/idle_start.tsv" "idle_start" "idle start hash differs from idle title hash")

# The idle stage hash must differ from the scripted stage hash.
string(REPLACE "${ROW_I_STAGE}" "1i\tstage\t720\t0\t${H3}\t${H3}\t${H3}\t${H3}\t${H3}\t3000\t0\n"
  IDLE_STAGE "${VALID}")
file(WRITE "${WORK}/idle_stage.tsv" "${IDLE_STAGE}")
expect_fail("${WORK}/idle_stage.tsv" "idle_stage" "idle stage hash equals scripted stage hash")

# The scripted input hash must differ from the idle input hash.
string(REPLACE "${ROW_I_INPUT}" "1i\tinput\t900\t0\t${H4}\t${H4}\t${H4}\t${H4}\t${H4}\t3000\t0\n"
  IDLE_INPUT "${VALID}")
file(WRITE "${WORK}/idle_input.tsv" "${IDLE_INPUT}")
expect_fail("${WORK}/idle_input.tsv" "idle_input" "input hash equals idle input hash")

# Milestones out of order.
string(REPLACE "1s\tstart\t360" "1s\tstart\t9000" ORDER "${VALID}")
file(WRITE "${WORK}/order.tsv" "${ORDER}")
expect_fail("${WORK}/order.tsv" "order" "milestone missing or out of order")

# Equal split bands.
string(REPLACE "${B5}" "${T5}" SPLIT "${VALID}")
file(WRITE "${WORK}/split.tsv" "${SPLIT}")
expect_fail("${WORK}/split.tsv" "split" "split bands are equal")

# A p2p below the floor.
string(REPLACE "${ROW_TITLE}" "1s\ttitle\t120\t0\t${H1}\t${H1}\t${H1}\t${H1}\t${H1}\t1000\t0\n" FLOOR
  "${VALID}")
file(WRITE "${WORK}/floor.tsv" "${FLOOR}")
expect_fail("${WORK}/floor.tsv" "floor" "p2p below floor")

message(STATUS "boot_trace_shape: valid trace accepted; fourteen mutations rejected with their reasons")
