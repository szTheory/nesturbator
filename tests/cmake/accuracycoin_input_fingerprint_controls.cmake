cmake_minimum_required(VERSION 3.25)

foreach(required IN ITEMS SOURCE_DIR WORK)
  if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
    message(FATAL_ERROR "AccuracyCoin input fingerprint controls need ${required}")
  endif()
endforeach()

get_filename_component(SOURCE_DIR "${SOURCE_DIR}" ABSOLUTE)
get_filename_component(WORK "${WORK}" ABSOLUTE)
include("${SOURCE_DIR}/tests/cmake/accuracycoin_input_fingerprint.cmake")
include("${SOURCE_DIR}/tests/cmake/accuracycoin_candidate.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(header "#define NESTURBATOR_VERSION_MAJOR 0 /* x-release-please-major */\n#define NESTURBATOR_VERSION_MINOR 1 /* x-release-please-minor */\n#define NESTURBATOR_VERSION_PATCH 11 /* x-release-please-patch */\n#define NESTURBATOR_ABI_VERSION 1\n")
file(WRITE "${WORK}/header-v11.h" "${header}")
accuracycoin_compute_input_file_hash("include/nesturbator.h"
  "${WORK}/header-v11.h" header_v11_hash)
foreach(component IN ITEMS MAJOR MINOR PATCH)
  set(new_value 1)
  if(component STREQUAL "MINOR")
    set(new_value 2)
  elseif(component STREQUAL "PATCH")
    set(new_value 12)
  endif()
  set(versioned_header "${header}")
  string(REGEX REPLACE "(#define NESTURBATOR_VERSION_${component} )[0-9]+"
    "\\1${new_value}" versioned_header "${versioned_header}")
  set(versioned_path "${WORK}/header-${component}.h")
  file(WRITE "${versioned_path}" "${versioned_header}")
  accuracycoin_compute_input_file_hash("include/nesturbator.h"
    "${versioned_path}" versioned_hash)
  if(NOT header_v11_hash STREQUAL versioned_hash)
    message(FATAL_ERROR "release ${component} version changed the AccuracyCoin input hash")
  endif()
endforeach()

set(header_abi_v2 "${header}")
string(REPLACE "NESTURBATOR_ABI_VERSION 1" "NESTURBATOR_ABI_VERSION 2"
  header_abi_v2 "${header_abi_v2}")
file(WRITE "${WORK}/header-abi-v2.h" "${header_abi_v2}")
accuracycoin_compute_input_file_hash("include/nesturbator.h"
  "${WORK}/header-abi-v2.h" header_abi_v2_hash)
if(header_v11_hash STREQUAL header_abi_v2_hash)
  message(FATAL_ERROR "non-version public header change did not change its input hash")
endif()

# The live closure is a file-set pin: it must still hold the exact set of AccuracyCoin
# measurement inputs, so a file added or removed changes the count. It does not authenticate their
# contents; the candidate controls and the binding below do that.
accuracycoin_input_paths("${SOURCE_DIR}" current_inputs)
list(LENGTH current_inputs current_count)
file(STRINGS "${SOURCE_DIR}/tests/accuracy/baseline-metadata.txt" fingerprint_rows
  REGEX "^(build_inputs_sha256|build_inputs_count)=")
set(expected_hash "")
set(expected_count "")
foreach(row IN LISTS fingerprint_rows)
  if(row MATCHES "^build_inputs_sha256=([0-9a-f]+)$")
    if(NOT expected_hash STREQUAL "")
      message(FATAL_ERROR "baseline metadata repeats build_inputs_sha256")
    endif()
    set(expected_hash "${CMAKE_MATCH_1}")
  elseif(row MATCHES "^build_inputs_count=([0-9]+)$")
    if(NOT expected_count STREQUAL "")
      message(FATAL_ERROR "baseline metadata repeats build_inputs_count")
    endif()
    set(expected_count "${CMAKE_MATCH_1}")
  endif()
endforeach()
# The live file-set pin counts 71 inputs; the PAL lookup header, the FC-GMK mapper module, the
# MMC5 board module, the TC0190 mapper module, the VRC2/VRC4 mapper module, the Camerica mapper
# module, the FME-7 mapper module and the runner's scripted press module are among them.
if(NOT expected_hash STREQUAL "78822adfa35ac2b0e2f562cfb0067ae08db7e76c3e6e4027fa63d7bcca400de2" OR
   NOT expected_count STREQUAL "56" OR NOT current_count EQUAL 71)
  message(FATAL_ERROR
    "historical baseline identity is not pinned: ${expected_hash}/${expected_count}, current path count ${current_count}")
endif()

# The original historical validator stays byte-identical and keeps its strict
# semantics. It is not applied to the live source tree: the phase-32 candidate
# legitimately changes product inputs, and asserting current-equals-history
# would be false. Authenticate the immutable historical evidence instead, then
# run the closed candidate controls through this existing entry.
if(NOT COMMAND accuracycoin_candidate_authenticate_history)
  message(FATAL_ERROR "candidate validator is not defined")
endif()
accuracycoin_candidate_authenticate_history("${SOURCE_DIR}" candidate_history_error)
if(candidate_history_error)
  message(FATAL_ERROR "historical evidence authentication failed: ${candidate_history_error}")
endif()

execute_process(
  COMMAND ${CMAKE_COMMAND}
    "-DSOURCE_DIR=${SOURCE_DIR}"
    "-DWORK=${WORK}/candidate-controls"
    -P "${SOURCE_DIR}/tests/cmake/accuracycoin_candidate_controls.cmake"
  RESULT_VARIABLE candidate_controls_result
  OUTPUT_VARIABLE candidate_controls_output
  ERROR_VARIABLE candidate_controls_error)
if(NOT candidate_controls_result STREQUAL "0")
  message(FATAL_ERROR
    "candidate controls failed (${candidate_controls_result}): ${candidate_controls_error}${candidate_controls_output}")
endif()

set(binding_fixture "${WORK}/binding-fixture")
file(REMOVE_RECURSE "${binding_fixture}")
file(MAKE_DIRECTORY "${binding_fixture}")
accuracycoin_input_paths("${SOURCE_DIR}" fixture_inputs)
foreach(input_file IN LISTS fixture_inputs)
  file(RELATIVE_PATH relative_path "${SOURCE_DIR}" "${input_file}")
  get_filename_component(parent "${binding_fixture}/${relative_path}" DIRECTORY)
  file(MAKE_DIRECTORY "${parent}")
  configure_file("${input_file}" "${binding_fixture}/${relative_path}" COPYONLY)
endforeach()
foreach(relative_path IN ITEMS
    tests/accuracy/baseline-metadata.txt
    tests/accuracy/scoreboard.txt
    tests/accuracy/input-binding-v1.json)
  get_filename_component(parent "${binding_fixture}/${relative_path}" DIRECTORY)
  file(MAKE_DIRECTORY "${parent}")
  configure_file("${SOURCE_DIR}/${relative_path}" "${binding_fixture}/${relative_path}" COPYONLY)
endforeach()

# Owned metadata/report exercise freshness without invoking campaign activation.
file(WRITE "${WORK}/report.tsv" "owned freshness fixture\n")
file(SHA256 "${WORK}/report.tsv" report_hash)
accuracycoin_compute_input_fingerprint("${binding_fixture}" fixture_hash fixture_count)
set(fresh "build_inputs_sha256=${fixture_hash}\nbuild_inputs_count=${fixture_count}\ncampaign_report_sha256=${report_hash}\n")
function(freshness_expect label metadata should_pass)
  file(WRITE "${WORK}/metadata.txt" "${metadata}")
  accuracycoin_validate_campaign_metadata("${binding_fixture}" "${WORK}/metadata.txt"
    "${WORK}/report.tsv" "${report_hash}" error)
  if(should_pass AND error OR NOT should_pass AND NOT error)
    message(FATAL_ERROR "${label}: unexpected freshness verdict '${error}'")
  endif()
endfunction()
freshness_expect("fresh metadata" "${fresh}" TRUE)
freshness_expect("absent fields" "" FALSE)
freshness_expect("malformed row" "malformed metadata\n${fresh}" FALSE)
freshness_expect("duplicate hash" "${fresh}build_inputs_sha256=${fixture_hash}\n" FALSE)
string(REPLACE "build_inputs_count=${fixture_count}" "build_inputs_count=bogus" malformed "${fresh}")
freshness_expect("malformed count" "${malformed}" FALSE)
string(REPLACE "build_inputs_count=${fixture_count}" "build_inputs_count=56" stale "${fresh}")
freshness_expect("stale count" "${stale}" FALSE)
file(APPEND "${binding_fixture}/src/mapper_mmc2.c" "\n/* post-run mutation */\n")
freshness_expect("post-run source mutation" "${fresh}" FALSE)
configure_file("${SOURCE_DIR}/src/mapper_mmc2.c" "${binding_fixture}/src/mapper_mmc2.c" COPYONLY)
file(APPEND "${binding_fixture}/src/palette_pal.h" "\n/* post-run palette mutation */\n")
freshness_expect("post-run PAL table mutation" "${fresh}" FALSE)
configure_file("${SOURCE_DIR}/src/palette_pal.h" "${binding_fixture}/src/palette_pal.h" COPYONLY)
file(APPEND "${binding_fixture}/src/mapper_fc_gmk.c" "\n/* post-run mapper mutation */\n")
freshness_expect("post-run FC-GMK mapper mutation" "${fresh}" FALSE)
configure_file("${SOURCE_DIR}/src/mapper_fc_gmk.c" "${binding_fixture}/src/mapper_fc_gmk.c" COPYONLY)
file(APPEND "${WORK}/report.tsv" "changed\n")
freshness_expect("altered report" "${fresh}" FALSE)
message(STATUS
  "AccuracyCoin input fingerprint controls passed: history authenticated, candidate controls closed, fresh campaign negatives")
