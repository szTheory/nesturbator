cmake_minimum_required(VERSION 3.25)
# Builds the runner for wasm32 with Emscripten and compares its output, save states and battery
# saves with a native runner. Needs Docker.
#
#   cmake -DNATIVE=<native nesturbator-run> -P tests/cmake/wasm32_check.cmake
#
# NATIVE may be relative to the repository root. build/wasm32 is recreated on every run.

set(IMAGE "emscripten/emsdk:7.0.0@sha256:6bd7aef93408b10bf7b36642cb7c91119b302f720b9ec2d20439f73cf07fe894")

if(NOT DEFINED NATIVE OR "${NATIVE}" STREQUAL "")
  message(FATAL_ERROR "wasm32_check: -DNATIVE=<nesturbator-run> is required")
endif()
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
get_filename_component(NATIVE "${NATIVE}" ABSOLUTE BASE_DIR "${ROOT}")
find_program(DOCKER docker REQUIRED)

# Every path below is relative to the repository root, so the same arguments work natively and in
# the container, where the root is mounted at /src.
set(WORK build/wasm32)
set(JS ${WORK}/nesturbator-run.js)
file(REMOVE_RECURSE "${ROOT}/${WORK}")
file(MAKE_DIRECTORY "${ROOT}/${WORK}/native" "${ROOT}/${WORK}/wasm")

# Runs ARGN from the repository root and sets ${var} to its stdout.
function(run var)
  execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${ROOT}"
    OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
  if(NOT "${rc}" STREQUAL "0")
    list(JOIN ARGN " " command)
    message(FATAL_ERROR "wasm32_check: exit ${rc}: ${command}\n${out}${err}")
  endif()
  set(${var} "${out}" PARENT_SCOPE)
endfunction()

function(in_container var)
  string(RANDOM LENGTH 8 ALPHABET abcdefghijklmnopqrstuvwxyz0123456789 suffix)
  run(out "${DOCKER}" run --rm --network none --name nesturbator-wasm32-${suffix}
    --label nesturbator.task=wasm32 --volume "${ROOT}:/src" --workdir /src ${IMAGE} ${ARGN})
  set(${var} "${out}" PARENT_SCOPE)
endfunction()

function(expect_same what a b)
  if(NOT "${a}" STREQUAL "${b}")
    message(FATAL_ERROR "wasm32_check: ${what} differs:\n${a}\n---\n${b}")
  endif()
endfunction()

function(expect_same_file a b)
  execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files "${ROOT}/${a}" "${ROOT}/${b}"
    RESULT_VARIABLE rc)
  if(NOT "${rc}" STREQUAL "0")
    message(FATAL_ERROR "wasm32_check: ${a} and ${b} differ or are missing")
  endif()
endfunction()

file(GLOB sources RELATIVE "${ROOT}" "${ROOT}/src/*.c" "${ROOT}/host/*.c" "${ROOT}/runner/*.c")
# The default Emscripten stack is 64 KiB.
in_container(ignored emcc -std=c17 -O2 -Wall -Wextra -Werror -Iinclude -Isrc -Ihost ${sources}
  -sNODERAWFS=1 -sEXIT_RUNTIME=1 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 -o ${JS})

# (a) A run with video, audio and state hashes, then a resume from the wasm build's own state.
set(args --rom tests/roms/nesteroids.nes --frames 120 --hash-frame 120 --hash-state 120)
run(native_out "${NATIVE}" ${args} --hash-audio --state-at-frame 60:${WORK}/native/s60)
in_container(wasm_out node ${JS} ${args} --hash-audio --state-at-frame 60:${WORK}/wasm/s60)
expect_same("nesteroids output" "${native_out}" "${wasm_out}")
expect_same_file(${WORK}/native/s60 ${WORK}/wasm/s60)

in_container(resumed node ${JS} ${args} --load-state ${WORK}/wasm/s60)
foreach(line "frame 120 [^\n]+" "state 120 [^\n]+")
  string(REGEX MATCH "${line}" straight_line "${wasm_out}")
  string(REGEX MATCH "${line}" resumed_line "${resumed}")
  if("${straight_line}" STREQUAL "")
    message(FATAL_ERROR "wasm32_check: no '${line}' line in:\n${wasm_out}")
  endif()
  expect_same("resumed run" "${straight_line}" "${resumed_line}")
endforeach()

# (b) A cartridge with 32 KiB of battery RAM.
set(args --rom tests/roms/hm/M1_P512K_CR8K_S32K.nes)
set(sav M1_P512K_CR8K_S32K.sav)

# The save must exist at the battery RAM's size, so an absent or empty one cannot pass.
function(expect_same_save a b)
  expect_same_file(${a}/${sav} ${b}/${sav})
  file(SIZE "${ROOT}/${a}/${sav}" size)
  if(NOT size EQUAL 32768)
    message(FATAL_ERROR "wasm32_check: ${a}/${sav} is ${size} bytes, wanted 32768")
  endif()
endfunction()

foreach(dir native/save wasm/save native/cross wasm/cross)
  file(MAKE_DIRECTORY "${ROOT}/${WORK}/${dir}")
endforeach()
run(native_out "${NATIVE}" ${args} --frames 400 --hash-state 400 --save-dir ${WORK}/native/save
  --state-at-frame 400:${WORK}/native/s400)
in_container(wasm_out node ${JS} ${args} --frames 400 --hash-state 400 --save-dir ${WORK}/wasm/save
  --state-at-frame 400:${WORK}/wasm/s400)
expect_same("battery game output" "${native_out}" "${wasm_out}")
expect_same_file(${WORK}/native/s400 ${WORK}/wasm/s400)
expect_same_save(${WORK}/native/save ${WORK}/wasm/save)

# Both builds load the native state and run one more frame, each into an empty save directory.
# The audio hash covers only the frames this run played, so a load that did nothing would differ.
set(args ${args} --frames 401 --hash-audio --hash-frame 401 --hash-state 401
  --load-state ${WORK}/native/s400)
run(native_out "${NATIVE}" ${args} --save-dir ${WORK}/native/cross)
in_container(wasm_out node ${JS} ${args} --save-dir ${WORK}/wasm/cross)
expect_same("cross-loaded output" "${native_out}" "${wasm_out}")
expect_same_save(${WORK}/native/cross ${WORK}/wasm/cross)

message(STATUS "wasm32_check: wasm32 and native output, states and battery saves match")
