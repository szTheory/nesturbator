# Focused admission, visible-output and snapshot continuation checks for the runner's
# explicitly selected FC-GMK profile.
#
#   cmake -DRUNNER=<nesturbator-run> -DFIXTURE=<runner.fc_gmk_fixture>
#         -DROM=<generated .nes> -DWORK=<scratch root> -DCASE=<case>
#         -P runner_fc_gmk.cmake

cmake_minimum_required(VERSION 3.25)

foreach(var RUNNER FIXTURE ROM WORK CASE)
  if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
    message(FATAL_ERROR "runner.fc_gmk: -D${var}=... is required")
  endif()
endforeach()

if(NOT EXISTS "${ROM}")
  message(FATAL_ERROR "runner.fc_gmk ${CASE}: generated fixture ROM is missing: ${ROM}")
endif()

set(CASE_WORK "${WORK}/${CASE}")
file(REMOVE_RECURSE "${CASE_WORK}")
file(MAKE_DIRECTORY "${CASE_WORK}")

function(run_runner)
  execute_process(COMMAND "${RUNNER}" ${ARGN}
    OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  string(REPLACE "\r" "" out "${out}")
  string(REPLACE "\r" "" err "${err}")
  set(run_exit "${rc}" PARENT_SCOPE)
  set(run_out "${out}" PARENT_SCOPE)
  set(run_err "${err}" PARENT_SCOPE)
endfunction()

function(run_fixture)
  execute_process(COMMAND "${FIXTURE}" ${ARGN}
    OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  string(REPLACE "\r" "" out "${out}")
  string(REPLACE "\r" "" err "${err}")
  set(fixture_exit "${rc}" PARENT_SCOPE)
  set(fixture_out "${out}" PARENT_SCOPE)
  set(fixture_err "${err}" PARENT_SCOPE)
endfunction()

function(expect_run_exit wanted)
  if(NOT "${run_exit}" STREQUAL "${wanted}")
    message(FATAL_ERROR
      "runner.fc_gmk ${CASE}: exit ${run_exit}, wanted ${wanted}\n${run_out}${run_err}")
  endif()
endfunction()

function(expect_run_err text)
  string(FIND "${run_err}" "${text}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "runner.fc_gmk ${CASE}: stderr lacks '${text}':\n${run_err}")
  endif()
endfunction()

function(expect_fixture_ok purpose)
  if(NOT "${fixture_exit}" STREQUAL "0")
    message(FATAL_ERROR
      "runner.fc_gmk ${CASE}: ${purpose} failed (exit ${fixture_exit})\n${fixture_out}${fixture_err}")
  endif()
endfunction()

function(frame_line source frame result)
  string(REGEX MATCH "frame ${frame} ticks [0-9]+ sha256 [0-9a-f]+" line "${source}")
  if("${line}" STREQUAL "")
    message(FATAL_ERROR "runner.fc_gmk ${CASE}: frame ${frame} oracle line is missing:\n${source}")
  endif()
  set(${result} "${line}" PARENT_SCOPE)
endfunction()

function(state_line source frame result)
  string(REGEX MATCH "state ${frame} ticks [0-9]+ size [0-9]+ sha256 [0-9a-f]+" line "${source}")
  if("${line}" STREQUAL "")
    message(FATAL_ERROR "runner.fc_gmk ${CASE}: state ${frame} oracle line is missing:\n${source}")
  endif()
  set(${result} "${line}" PARENT_SCOPE)
endfunction()

function(audio_lines source result)
  string(REGEX MATCH "audio transitions sha256 [0-9a-f]+\naudio pcm sha256 [0-9a-f]+" lines
    "${source}")
  if("${lines}" STREQUAL "")
    message(FATAL_ERROR "runner.fc_gmk ${CASE}: audio hashes are missing:\n${source}")
  endif()
  set(${result} "${lines}" PARENT_SCOPE)
endfunction()

if(CASE STREQUAL "selection")
  set(cut_state "${CASE_WORK}/frame1.state")
  set(straight_state "${CASE_WORK}/straight.state")
  set(resumed_state "${CASE_WORK}/resumed.state")
  run_runner(--board fc-gmk --rom "${ROM}" --frames 4
    --state-at-frame "1:${cut_state}" --state-at-frame "4:${straight_state}"
    --hash-frame 1 --hash-frame 4 --hash-state 1 --hash-state 4 --hash-audio)
  expect_run_exit(0)
  frame_line("${run_out}" 1 runner_frame1)
  state_line("${run_out}" 1 runner_state1)
  frame_line("${run_out}" 4 runner_frame4)
  state_line("${run_out}" 4 runner_state4)
  audio_lines("${run_out}" runner_audio_full)

  run_fixture(reference "${ROM}" 1 1)
  expect_fixture_ok("frame-1 native oracle")
  frame_line("${fixture_out}" 1 native_frame1)
  state_line("${fixture_out}" 1 native_state1)
  if(NOT "${runner_frame1}" STREQUAL "${native_frame1}" OR
     NOT "${runner_state1}" STREQUAL "${native_state1}")
    message(FATAL_ERROR
      "runner.fc_gmk selection: frame-1 state differs from uninterrupted native oracle\n${runner_frame1}\n${native_frame1}\n${runner_state1}\n${native_state1}")
  endif()
  run_fixture(verify "${ROM}" "${cut_state}" 1)
  expect_fixture_ok("frame-1 guest/IRQ/PSG snapshot check")

  run_fixture(reference "${ROM}" 1 4)
  expect_fixture_ok("uninterrupted native oracle")
  frame_line("${fixture_out}" 4 native_frame4)
  state_line("${fixture_out}" 4 native_state4)
  audio_lines("${fixture_out}" native_audio_full)
  if(NOT "${runner_frame4}" STREQUAL "${native_frame4}" OR
     NOT "${runner_state4}" STREQUAL "${native_state4}" OR
     NOT "${runner_audio_full}" STREQUAL "${native_audio_full}")
    message(FATAL_ERROR
      "runner.fc_gmk selection: uninterrupted frame/state/audio differs from native oracle\n${runner_frame4}\n${native_frame4}\n${runner_state4}\n${native_state4}\n${runner_audio_full}\n${native_audio_full}")
  endif()

  run_fixture(reference "${ROM}" 2 4)
  expect_fixture_ok("resumed-suffix native oracle")
  audio_lines("${fixture_out}" native_audio_suffix)
  run_runner(--board fc-gmk --rom "${ROM}" --load-state "${cut_state}" --frames 4
    --state-at-frame "4:${resumed_state}" --hash-frame 4 --hash-state 4 --hash-audio)
  expect_run_exit(0)
  frame_line("${run_out}" 4 resumed_frame4)
  state_line("${run_out}" 4 resumed_state4)
  audio_lines("${run_out}" resumed_audio)
  if(NOT "${resumed_frame4}" STREQUAL "${native_frame4}" OR
     NOT "${resumed_state4}" STREQUAL "${native_state4}" OR
     NOT "${resumed_audio}" STREQUAL "${native_audio_suffix}")
    message(FATAL_ERROR
      "runner.fc_gmk selection: loaded-state suffix differs from native oracle\n${resumed_frame4}\n${native_frame4}\n${resumed_state4}\n${native_state4}\n${resumed_audio}\n${native_audio_suffix}")
  endif()
  file(SHA256 "${straight_state}" straight_file_hash)
  file(SHA256 "${resumed_state}" resumed_file_hash)
  if(NOT "${straight_file_hash}" STREQUAL "${resumed_file_hash}")
    message(FATAL_ERROR "runner.fc_gmk selection: final uninterrupted and resumed state bytes differ")
  endif()
  message(STATUS "runner.fc_gmk selection: explicit admission and native video/audio/state continuation PASS")
elseif(CASE STREQUAL "default")
  run_runner(--rom "${ROM}" --frames 1)
  expect_run_exit(1)
  expect_run_err("mapper 69 is not supported")
  expect_run_err("by default; for the NTSC FC-GMK profile use --board fc-gmk")
  message(STATUS "runner.fc_gmk default: omitted selection retains the regional mapper refusal")
elseif(CASE STREQUAL "usage")
  run_runner(--board fc-gmk --frames 1)
  expect_run_exit(2)
  expect_run_err("--board fc-gmk requires --rom")
  run_runner(--board fc-gmk --board fc-gmk --rom "${ROM}" --frames 1)
  expect_run_exit(2)
  expect_run_err("--board needs one value")
  run_runner(--board unknown --rom "${ROM}" --frames 1)
  expect_run_exit(2)
  expect_run_err("--board must be fc-gmk")
  run_runner(--rom "${ROM}" --frames 1 --board)
  expect_run_exit(2)
  expect_run_err("--board needs one value")
  run_runner(--board --rom "${ROM}" --frames 1)
  expect_run_exit(2)
  if(NOT DEFINED ACCURACYCOIN_ROM OR "${ACCURACYCOIN_ROM}" STREQUAL "")
    message(FATAL_ERROR "runner.fc_gmk usage: -DACCURACYCOIN_ROM=<AccuracyCoin ROM> is required")
  endif()
  run_runner(--accuracycoin-inventory --rom "${ACCURACYCOIN_ROM}" --board fc-gmk)
  expect_run_exit(2)
  expect_run_err("--board cannot be combined with AccuracyCoin modes")
  message(STATUS "runner.fc_gmk usage: required ROM and duplicate/unknown/missing values are rejected")
elseif(CASE STREQUAL "refusal")
  run_runner(--board fc-gmk --region pal --rom "${ROM}" --frames 1)
  expect_run_exit(1)
  expect_run_err("FC-GMK profile refused")

  set(dual_rom "${CASE_WORK}/nes2-dual.nes")
  run_fixture(variant "${ROM}" "${dual_rom}" nes2-dual)
  expect_fixture_ok("dual-region header generation")
  run_runner(--board fc-gmk --rom "${dual_rom}" --frames 1)
  expect_run_exit(1)
  expect_run_err("FC-GMK profile refused")

  set(pal_rom "${CASE_WORK}/nes2-pal.nes")
  run_fixture(variant "${ROM}" "${pal_rom}" nes2-pal)
  expect_fixture_ok("PAL header generation")
  run_runner(--board fc-gmk --region ntsc --rom "${pal_rom}" --frames 1)
  expect_run_exit(1)
  expect_run_err("FC-GMK profile refused")

  set(trainer_rom "${CASE_WORK}/trainer.nes")
  run_fixture(variant "${ROM}" "${trainer_rom}" trainer)
  expect_fixture_ok("trainer header generation")
  run_runner(--board fc-gmk --rom "${trainer_rom}" --frames 1)
  expect_run_exit(1)
  expect_run_err("FC-GMK profile refused")

  run_runner(--board fc-gmk --region ntsc --rom "${dual_rom}" --frames 1 --hash-frame 1)
  expect_run_exit(0)
  if(NOT run_out MATCHES "frame 1 ticks [0-9]+ sha256 [0-9a-f]+")
    message(FATAL_ERROR "runner.fc_gmk refusal: explicit NTSC preference did not admit dual-region header:\n${run_out}${run_err}")
  endif()
  message(STATUS "runner.fc_gmk refusal: unsupported region/header profiles are refused; explicit NTSC dual timing is admitted")
else()
  message(FATAL_ERROR "runner.fc_gmk: unknown CASE '${CASE}'")
endif()
