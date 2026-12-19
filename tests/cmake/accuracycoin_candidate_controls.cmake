cmake_minimum_required(VERSION 3.25)

# Standalone closed controls for the separate AccuracyCoin candidate validator.
# These synthesize report/metadata text only and reach the production
# validation functions. They never copy ROM bytes, use the network, or run a
# campaign.

foreach(required IN ITEMS SOURCE_DIR WORK)
  if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
    message(FATAL_ERROR "AccuracyCoin candidate controls need ${required}")
  endif()
endforeach()
get_filename_component(SOURCE_DIR "${SOURCE_DIR}" ABSOLUTE)
get_filename_component(WORK "${WORK}" ABSOLUTE)
include("${SOURCE_DIR}/tests/cmake/accuracycoin_candidate.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(identity "0123456789abcdef0123456789abcdef01234567")
set(prefix "0123456789ab")
set(build_hash "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")
set(build_count "57")
set(other_hash "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb")
set(third_hash "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc")
set(zeros_hash "0000000000000000000000000000000000000000000000000000000000000000")

# ---------------------------------------------------------------------------
# History authentication: positive and per-artifact rejection controls.
# ---------------------------------------------------------------------------
accuracycoin_candidate_authenticate_history("${SOURCE_DIR}" history_error)
if(history_error)
  message(FATAL_ERROR "valid historical evidence was rejected: ${history_error}")
endif()

set(history_fixture "${WORK}/history-fixture")
file(REMOVE_RECURSE "${history_fixture}")
foreach(entry IN LISTS ACCURACYCOIN_IMMUTABLE_ARTIFACTS)
  string(REPLACE "|" ";" parts "${entry}")
  list(GET parts 0 relative_path)
  get_filename_component(parent "${history_fixture}/${relative_path}" DIRECTORY)
  file(MAKE_DIRECTORY "${parent}")
  configure_file("${SOURCE_DIR}/${relative_path}" "${history_fixture}/${relative_path}" COPYONLY)
endforeach()
accuracycoin_candidate_authenticate_history("${history_fixture}" fixture_error)
if(fixture_error)
  message(FATAL_ERROR "copied historical fixture was rejected: ${fixture_error}")
endif()

function(history_expect_rejection label expected_pattern)
  accuracycoin_candidate_authenticate_history("${history_fixture}" rejection)
  if(rejection STREQUAL "" OR NOT rejection MATCHES "${expected_pattern}")
    message(FATAL_ERROR "${label}: unexpected historical verdict '${rejection}'")
  endif()
endfunction()

# tests/roms/manifest.txt is not here: it is a live allowlist, and its
# historical 56-row content is covered by the input-binding-v1.json control
# below, which pins that file and checks the recorded historical manifest.
foreach(relative_path IN ITEMS
    tests/accuracy/input-binding-v1.json
    tests/accuracy/baseline-metadata.txt
    tests/accuracy/scoreboard.txt
    tests/accuracy/migration.tsv
    tests/accuracy/old-673ef-scoreboard.txt
    tests/accuracy/old-673ef-metadata.txt
    tests/cmake/accuracycoin_activation.cmake
    tests/cmake/accuracycoin_input_fingerprint.cmake)
  file(APPEND "${history_fixture}/${relative_path}" "\n")
  history_expect_rejection("altered ${relative_path}" "immutable historical artifact bytes changed")
  configure_file("${SOURCE_DIR}/${relative_path}" "${history_fixture}/${relative_path}" COPYONLY)
endforeach()

# Binding-internal controls: these reach the fixed historical claims without
# pretending the live source equals history.
file(READ "${SOURCE_DIR}/tests/accuracy/input-binding-v1.json" original_binding)

function(binding_expect_rejection label binding_text expected_pattern)
  accuracycoin_candidate_check_binding("${binding_text}" "${SOURCE_DIR}" rejection)
  if(rejection STREQUAL "" OR NOT rejection MATCHES "${expected_pattern}")
    message(FATAL_ERROR "${label}: unexpected binding verdict '${rejection}'")
  endif()
endfunction()

string(REGEX REPLACE "\"schema_version\"[ \t\r\n]*:[ \t\r\n]*1"
  "\"schema_version\":1,\"schema_version\":1" duplicate_binding "${original_binding}")
if(duplicate_binding STREQUAL original_binding)
  message(FATAL_ERROR "duplicate binding field control did not alter its fixture")
endif()
binding_expect_rejection("duplicate binding field" "${duplicate_binding}" "binding")

string(JSON missing_binding REMOVE "${original_binding}" historical_input_count)
binding_expect_rejection("missing binding field" "${missing_binding}" "missing or unknown fields")

string(JSON unknown_binding SET "${original_binding}" caller_exemptions "[\"src/instance.c\"]")
binding_expect_rejection("unknown binding field" "${unknown_binding}" "missing or unknown fields")

string(REPLACE "\"schema_version\":" "\"\\u0073chema_version\":1,\"schema_version\":"
  escaped_binding "${original_binding}")
if(escaped_binding STREQUAL original_binding)
  message(FATAL_ERROR "escaped member control did not alter its fixture")
endif()
binding_expect_rejection("escaped binding member" "${escaped_binding}" "member names must not contain escapes")

string(JSON reordered_binding SET "${original_binding}" allowed_registration_names 0 "\"provider.profile\"")
binding_expect_rejection("reordered registrations" "${reordered_binding}" "registration names differ")

string(JSON short_binding REMOVE "${original_binding}" allowed_registration_names 5)
binding_expect_rejection("short registration array" "${short_binding}" "exact six-entry array")

string(JSON missing_hash_binding REMOVE "${original_binding}" current_input_hashes "src/mapper_mmc2.c")
binding_expect_rejection("missing current hash" "${missing_hash_binding}" "exact seven reviewed paths")

string(JSON malformed_hash_binding SET "${original_binding}" current_input_hashes "src/mapper_mmc2.c" "\"bad\"")
binding_expect_rejection("malformed current hash" "${malformed_hash_binding}" "malformed")

string(REPLACE "tests/CMakeLists.txt\\tc656956571e96aedbb75ffec6fa47a1035faa5a45767734f1c89888919ab06e7"
  "tests/CMakeLists.txt\\tc656956571e96aedbb75ffec6fa47a1035faa5a45767734f1c89888919ab06e7\\ntests/extra.c\\t${zeros_hash}"
  extra_closure_binding "${original_binding}")
if(extra_closure_binding STREQUAL original_binding)
  message(FATAL_ERROR "source closure control did not alter its fixture")
endif()
binding_expect_rejection("source closure extra row" "${extra_closure_binding}"
  "historical manifest differs from its pinned 56-input identity")

# ---------------------------------------------------------------------------
# Fresh report/metadata controls.
# ---------------------------------------------------------------------------
accuracycoin_candidate_parse_scoreboard("${SOURCE_DIR}/tests/accuracy/scoreboard.txt"
  base_keys base_rows base_error)
if(base_error)
  message(FATAL_ERROR "cannot read the canonical scoreboard for controls: ${base_error}")
endif()
string(ASCII 9 tab)

function(candidate_write_lines lines_name out_path)
  set(text "")
  set(first TRUE)
  foreach(line IN LISTS ${lines_name})
    if(first)
      set(text "${line}")
      set(first FALSE)
    else()
      string(APPEND text "\n${line}")
    endif()
  endforeach()
  file(WRITE "${out_path}" "${text}\n")
endfunction()

function(candidate_metadata_text out_var report_hash pass_count fail_count skip_count not_run_count timeout_count)
  set(text "report_schema=1\ninventory_schema=1\nrom_pin=${ACCURACYCOIN_PIN}\nrom_sha256=${ACCURACYCOIN_ROM_SHA256}\ninventory_sha256=${ACCURACYCOIN_INVENTORY_SHA256}\nsource_revision=${prefix}\nsource_dirty=0\nlibrary_version=0.1.13\nbehaviour_revision=13\nmode=campaign\ninput_start_policy=${ACCURACYCOIN_INPUT_START_POLICY}\nboot_frame_budget=32\nnavigation_frame_budget_per_page=5\nexecution_frame_budget=1800\ntotal_frame_budget=41503\npages_launched=22\npages_start_attributed=22\nattempted_scored_rows=146\npages_completed=22\nscored_total=146\npass=${pass_count}\nfail=${fail_count}\nskip=${skip_count}\nnot_run=${not_run_count}\ntimeout=${timeout_count}\ndraw=5\nobserved_scored_rows=146\nterminal_scored_rows=146\nhost_elapsed_guest_ns=1\ntrustworthy_observation=1\ninfrastructure_verdict=complete\nbuild_inputs_sha256=${build_hash}\nbuild_inputs_count=${build_count}\ncampaign_report_sha256=${report_hash}\n")
  set(${out_var} "${text}" PARENT_SCOPE)
endfunction()

function(candidate_metadata_for_report report_path report_hash out_var)
  file(STRINGS "${report_path}" lines)
  set(pass_count 0)
  set(fail_count 0)
  set(skip_count 0)
  set(not_run_count 0)
  set(timeout_count 0)
  foreach(line IN LISTS lines)
    if(line MATCHES "^key\t")
      continue()
    endif()
    string(REPLACE "${tab}" ";" fields "${line}")
    list(LENGTH fields field_count)
    if(NOT field_count EQUAL 10)
      continue()
    endif()
    list(GET fields 3 kind)
    if(NOT kind STREQUAL "test")
      continue()
    endif()
    list(GET fields 4 status)
    if(status STREQUAL "pass")
      math(EXPR pass_count "${pass_count} + 1")
    elseif(status STREQUAL "fail")
      math(EXPR fail_count "${fail_count} + 1")
    elseif(status STREQUAL "skip")
      math(EXPR skip_count "${skip_count} + 1")
    elseif(status STREQUAL "not-run")
      math(EXPR not_run_count "${not_run_count} + 1")
    elseif(status STREQUAL "timeout")
      math(EXPR timeout_count "${timeout_count} + 1")
    endif()
  endforeach()
  candidate_metadata_text(meta "${report_hash}" "${pass_count}" "${fail_count}"
    "${skip_count}" "${not_run_count}" "${timeout_count}")
  set(${out_var} "${meta}" PARENT_SCOPE)
endfunction()

function(candidate_check label dispositions expect_accept expected_pattern)
  accuracycoin_candidate_validate_evidence("${SOURCE_DIR}" "${WORK}/report.tsv" "${WORK}/metadata.txt"
    "${SOURCE_DIR}/tests/accuracy/scoreboard.txt" "${dispositions}" "${identity}"
    "${build_hash}" "${build_count}" verdict delta)
  if(expect_accept)
    if(NOT verdict STREQUAL "")
      message(FATAL_ERROR "${label}: expected acceptance, got '${verdict}'")
    endif()
  else()
    if(verdict STREQUAL "" OR NOT verdict MATCHES "${expected_pattern}")
      message(FATAL_ERROR "${label}: unexpected verdict '${verdict}'")
    endif()
  endif()
endfunction()

function(candidate_report_negative label lines_name expected_pattern)
  candidate_write_lines(${lines_name} "${WORK}/report.tsv")
  file(SHA256 "${WORK}/report.tsv" variant_hash)
  candidate_metadata_for_report("${WORK}/report.tsv" "${variant_hash}" variant_metadata)
  file(WRITE "${WORK}/metadata.txt" "${variant_metadata}")
  candidate_check("${label}" "" FALSE "${expected_pattern}")
  candidate_write_lines(report_lines "${WORK}/report.tsv")
  file(WRITE "${WORK}/metadata.txt" "${base_metadata}")
endfunction()

# Build the positive owned candidate report: baseline tuples with the five
# targets flipped to PASS, every page attributed, and five separate DRAW rows.
set(report_lines)
list(APPEND report_lines "key${tab}page${tab}row${tab}kind${tab}status${tab}observed${tab}raw${tab}frames${tab}cause${tab}attempt_id")
set(report_pass 0)
set(report_fail 0)
set(index 0)
foreach(key IN LISTS base_keys)
  list(GET base_rows ${index} row)
  string(REPLACE "|" ";" fields "${row}")
  list(GET fields 0 status)
  list(GET fields 1 raw)
  list(GET fields 2 frames)
  if(key IN_LIST ACCURACYCOIN_TARGET_KEYS)
    set(status "pass")
    set(raw "0x01")
    set(frames "500")
  endif()
  if(status STREQUAL "pass")
    math(EXPR report_pass "${report_pass} + 1")
  elseif(status STREQUAL "fail")
    math(EXPR report_fail "${report_fail} + 1")
  endif()
  math(EXPR page "(${index} % 22) + 1")
  math(EXPR row_number "${index} + 1")
  list(APPEND report_lines
    "${key}${tab}${page}${tab}${row_number}${tab}test${tab}${status}${tab}1${tab}${raw}${tab}${frames}${tab}-${tab}attempt-${row_number}")
  math(EXPR index "${index} + 1")
endforeach()
foreach(draw RANGE 1 5)
  math(EXPR page "((${draw} - 1) % 22) + 1")
  list(APPEND report_lines
    "accuracycoin/DRAW inventory ${draw}${tab}${page}${tab}${draw}${tab}draw${tab}draw${tab}0${tab}-${tab}-${tab}-${tab}-")
endforeach()

candidate_write_lines(report_lines "${WORK}/report.tsv")
file(SHA256 "${WORK}/report.tsv" base_report_hash)
candidate_metadata_text(base_metadata "${base_report_hash}" "${report_pass}" "${report_fail}" 0 0 0)
file(WRITE "${WORK}/metadata.txt" "${base_metadata}")

candidate_check("positive owned candidate" "" TRUE "")

# Metadata negatives: each keeps the valid report and changes one field.
function(candidate_metadata_negative label from to expected_pattern)
  string(REPLACE "${from}" "${to}" mutated_metadata "${base_metadata}")
  if(mutated_metadata STREQUAL base_metadata)
    message(FATAL_ERROR "${label}: mutation did not change metadata")
  endif()
  file(WRITE "${WORK}/metadata.txt" "${mutated_metadata}")
  candidate_check("${label}" "" FALSE "${expected_pattern}")
  file(WRITE "${WORK}/metadata.txt" "${base_metadata}")
endfunction()

candidate_metadata_negative("wrong pin" "rom_pin=${ACCURACYCOIN_PIN}"
  "rom_pin=${zeros_hash}" "rom_pin")
candidate_metadata_negative("wrong ROM digest" "rom_sha256=${ACCURACYCOIN_ROM_SHA256}"
  "rom_sha256=${other_hash}" "rom_sha256")
candidate_metadata_negative("wrong inventory digest" "inventory_sha256=${ACCURACYCOIN_INVENTORY_SHA256}"
  "inventory_sha256=${other_hash}" "inventory_sha256")
candidate_metadata_negative("wrong build fingerprint" "build_inputs_sha256=${build_hash}"
  "build_inputs_sha256=${third_hash}" "build inputs")
candidate_metadata_negative("dirty source" "source_dirty=0" "source_dirty=1" "source_dirty")
candidate_metadata_negative("mismatched report digest" "campaign_report_sha256=${base_report_hash}"
  "campaign_report_sha256=${other_hash}" "report bytes")
candidate_metadata_negative("mismatched source prefix" "source_revision=${prefix}"
  "source_revision=fedcba987654" "source prefix")
candidate_metadata_negative("ambiguous source prefix" "source_revision=${prefix}"
  "source_revision=012345" "ambiguous")
candidate_metadata_negative("changed frame policy" "execution_frame_budget=1800"
  "execution_frame_budget=1801" "execution_frame_budget")
candidate_metadata_negative("changed navigation policy" "navigation_frame_budget_per_page=5"
  "navigation_frame_budget_per_page=6" "navigation_frame_budget_per_page")

# Report negatives. Each rewrites the report, rebinds the fresh digest and
# regenerates matching counts so the intended check is the one that fires.
set(duplicate_lines "${report_lines}")
list(GET report_lines 1 duplicate_line)
list(APPEND duplicate_lines "${duplicate_line}")
# Remove a different passing row so the scored total stays 146 and the
# duplicate-key check is the one that fires.
list(REMOVE_AT duplicate_lines 2)
candidate_report_negative("duplicate row" duplicate_lines "repeats a row")

set(missing_lines "${report_lines}")
list(REMOVE_AT missing_lines 1)
candidate_report_negative("missing row" missing_lines "sum to 146|coverage is 145")

set(unknown_lines "${report_lines}")
list(GET report_lines 1 unknown_line)
string(REPLACE "accuracycoin/" "accuracycoin/Unknown " unknown_line "${unknown_line}")
list(REMOVE_AT unknown_lines 1)
list(INSERT unknown_lines 1 "${unknown_line}")
candidate_report_negative("unknown row" unknown_lines "not in the canonical baseline")

set(no_page_lines)
list(APPEND no_page_lines "key${tab}page${tab}row${tab}kind${tab}status${tab}observed${tab}raw${tab}frames${tab}cause${tab}attempt_id")
set(index 0)
foreach(key IN LISTS base_keys)
  list(GET base_rows ${index} row)
  string(REPLACE "|" ";" fields "${row}")
  list(GET fields 0 status)
  list(GET fields 1 raw)
  list(GET fields 2 frames)
  if(key IN_LIST ACCURACYCOIN_TARGET_KEYS)
    set(status "pass")
    set(raw "0x01")
    set(frames "500")
  endif()
  math(EXPR page "(${index} % 21) + 1")
  math(EXPR row_number "${index} + 1")
  list(APPEND no_page_lines
    "${key}${tab}${page}${tab}${row_number}${tab}test${tab}${status}${tab}1${tab}${raw}${tab}${frames}${tab}-${tab}attempt-${row_number}")
  math(EXPR index "${index} + 1")
endforeach()
foreach(draw RANGE 1 5)
  math(EXPR page "((${draw} - 1) % 21) + 1")
  list(APPEND no_page_lines
    "accuracycoin/DRAW inventory ${draw}${tab}${page}${tab}${draw}${tab}draw${tab}draw${tab}0${tab}-${tab}-${tab}-${tab}-")
endforeach()
candidate_report_negative("missing page provenance" no_page_lines "does not attribute page 22")

set(timeout_lines "${report_lines}")
list(FIND base_keys "accuracycoin/Absolute Indexed" timeout_index)
math(EXPR timeout_line_index "${timeout_index} + 1")
list(GET report_lines ${timeout_line_index} timeout_line)
string(REPLACE "${tab}test${tab}pass${tab}" "${tab}test${tab}timeout${tab}" timeout_line "${timeout_line}")
list(REMOVE_AT timeout_lines ${timeout_line_index})
list(INSERT timeout_lines ${timeout_line_index} "${timeout_line}")
candidate_report_negative("timeout scored row" timeout_lines "timeout|timed out")

set(target_lines "${report_lines}")
list(FIND base_keys "accuracycoin/DMA Landing on Write" target_index)
math(EXPR target_line_index "${target_index} + 1")
list(GET report_lines ${target_line_index} target_line)
string(REPLACE "${tab}test${tab}pass${tab}1${tab}0x01${tab}500${tab}"
  "${tab}test${tab}fail${tab}1${tab}0x26${tab}128${tab}" target_line "${target_line}")
list(REMOVE_AT target_lines ${target_line_index})
list(INSERT target_lines ${target_line_index} "${target_line}")
candidate_report_negative("target failure" target_lines "target did not pass")

set(protected_lines "${report_lines}")
list(FIND base_keys "accuracycoin/INC \$4014" protected_index)
math(EXPR protected_line_index "${protected_index} + 1")
list(GET report_lines ${protected_line_index} protected_line)
string(REPLACE "${tab}test${tab}pass${tab}1${tab}0x01${tab}"
  "${tab}test${tab}fail${tab}1${tab}0x0a${tab}" protected_line "${protected_line}")
list(REMOVE_AT protected_lines ${protected_line_index})
list(INSERT protected_lines ${protected_line_index} "${protected_line}")
candidate_report_negative("lost protected PASS" protected_lines "protected same-pin key lost its PASS")

# Non-target delta: change only frames so status totals stay intact.
set(delta_lines "${report_lines}")
list(FIND base_keys "accuracycoin/Absolute Indexed" delta_index)
math(EXPR delta_line_index "${delta_index} + 1")
list(GET report_lines ${delta_line_index} delta_line)
set(delta_original "${delta_line}")
string(REPLACE "${tab}pass${tab}1${tab}0x01${tab}12${tab}" "${tab}pass${tab}1${tab}0x01${tab}13${tab}" delta_line "${delta_line}")
if(delta_line STREQUAL delta_original)
  message(FATAL_ERROR "non-target delta control could not alter its row")
endif()
list(REMOVE_AT delta_lines ${delta_line_index})
list(INSERT delta_lines ${delta_line_index} "${delta_line}")
candidate_write_lines(delta_lines "${WORK}/report.tsv")
file(SHA256 "${WORK}/report.tsv" delta_report_hash)
candidate_metadata_for_report("${WORK}/report.tsv" "${delta_report_hash}" delta_metadata)
file(WRITE "${WORK}/metadata.txt" "${delta_metadata}")
candidate_check("undispositioned non-target change" "" FALSE "lacks an explicit disposition")

set(dispositions_file "${WORK}/dispositions.tsv")
file(WRITE "${dispositions_file}" "accuracycoin/Absolute Indexed${tab}frame-count re-measured in the candidate campaign\n")
candidate_check("dispositioned non-target change" "${dispositions_file}" TRUE "")
candidate_write_lines(report_lines "${WORK}/report.tsv")
file(WRITE "${WORK}/metadata.txt" "${base_metadata}")

# ---------------------------------------------------------------------------
# Protected-pass list controls: the two production checks against a list
# derived from the owned candidate report.
# ---------------------------------------------------------------------------
set(list_lines)
foreach(line IN LISTS report_lines)
  if(line MATCHES "^([^${tab}]+)${tab}[0-9]+${tab}[0-9]+${tab}test${tab}pass${tab}1${tab}(0x[0-9a-f][0-9a-f])${tab}")
    list(APPEND list_lines "${CMAKE_MATCH_1}${tab}${CMAKE_MATCH_2}")
  endif()
endforeach()
set(protected_list "${WORK}/protected-pass.txt")

function(list_parse lines_name)
  candidate_write_lines(${lines_name} "${protected_list}")
  accuracycoin_candidate_parse_protected_list("${protected_list}"
    "${SOURCE_DIR}/tests/accuracy/scoreboard.txt" keys bytes error)
  set(parsed_keys "${keys}" PARENT_SCOPE)
  set(parsed_bytes "${bytes}" PARENT_SCOPE)
  set(parsed_error "${error}" PARENT_SCOPE)
endfunction()

function(results_expect label report_name list_name expected)
  list_parse(${list_name})
  if(parsed_error)
    message(FATAL_ERROR "${label}: control list did not parse: ${parsed_error}")
  endif()
  candidate_write_lines(${report_name} "${WORK}/protected-report.tsv")
  accuracycoin_candidate_check_protected_results("${WORK}/protected-report.tsv"
    "${parsed_keys}" "${parsed_bytes}" rejection)
  if(NOT rejection STREQUAL expected)
    message(FATAL_ERROR "${label}: expected '${expected}', got '${rejection}'")
  endif()
endfunction()

results_expect("matching report and list" report_lines list_lines "")

# Rewrite one row of the owned report, and require that the rewrite happened.
function(report_row_mutation out_name key from to)
  list(FIND base_keys "${key}" index)
  math(EXPR line_index "${index} + 1")
  list(GET report_lines ${line_index} line)
  string(REPLACE "${from}" "${to}" mutated "${line}")
  if(index LESS 0 OR mutated STREQUAL line)
    message(FATAL_ERROR "protected control could not alter the row for ${key}")
  endif()
  set(lines "${report_lines}")
  list(REMOVE_AT lines ${line_index})
  list(INSERT lines ${line_index} "${mutated}")
  set(${out_name} "${lines}" PARENT_SCOPE)
endfunction()

set(plain_key "accuracycoin/Absolute Indexed")
report_row_mutation(lost_lines "${plain_key}"
  "${tab}pass${tab}1${tab}0x01${tab}" "${tab}fail${tab}1${tab}0x0a${tab}")
results_expect("listed row turned to fail" lost_lines list_lines
  "protected row lost its PASS: '${plain_key}'")

set(variant_line "${list_lines}")
list(FILTER variant_line INCLUDE REGEX "${tab}0x05$")
if(variant_line STREQUAL "")
  message(FATAL_ERROR "no listed 0x05 variant pass for the changed-code control")
endif()
list(GET variant_line 0 variant_line)
string(REPLACE "${tab}0x05" "" variant_key "${variant_line}")
report_row_mutation(code_lines "${variant_key}" "${tab}0x05${tab}" "${tab}0x09${tab}")
results_expect("listed pass with another byte" code_lines list_lines
  "protected row changed result code: '${variant_key}' expected 0x05, actual 0x09")

set(unrecorded_list "${list_lines}")
list(REMOVE_ITEM unrecorded_list "${plain_key}${tab}0x01")
if(unrecorded_list STREQUAL list_lines)
  message(FATAL_ERROR "unrecorded-pass control did not alter its list")
endif()
results_expect("passing row absent from the list" report_lines unrecorded_list
  "passing row is not recorded in the protected list: '${plain_key}' 0x01")

set(absent_lines "${report_lines}")
list(FIND base_keys "${plain_key}" absent_index)
math(EXPR absent_index "${absent_index} + 1")
list(REMOVE_AT absent_lines ${absent_index})
results_expect("listed key missing from the report" absent_lines list_lines
  "protected row lost its PASS: '${plain_key}'")

function(list_expect_rejection label lines_name expected)
  list_parse(${lines_name})
  if(NOT parsed_error STREQUAL expected)
    message(FATAL_ERROR "${label}: expected '${expected}', got '${parsed_error}'")
  endif()
endfunction()

set(empty_list "")
list_expect_rejection("empty list" empty_list "protected list is empty")

list(GET list_lines 0 first_line)
list(GET list_lines 1 second_line)
string(REGEX REPLACE "${tab}.*" "" first_key "${first_line}")

set(unsorted_list "${second_line}" "${first_line}")
list_expect_rejection("unsorted list" unsorted_list
  "protected list keys are not strictly ascending: ${first_key}")

set(duplicate_list "${first_line}" "${first_line}")
list_expect_rejection("duplicated key" duplicate_list
  "protected list keys are not strictly ascending: ${first_key}")

set(unknown_list "accuracycoin/Unknown row${tab}0x01")
list_expect_rejection("unknown key" unknown_list
  "protected list names an unknown key: accuracycoin/Unknown row")

foreach(bad_line IN ITEMS "${plain_key}${tab}0x1" "${plain_key}${tab}0x0A"
    "${plain_key} 0x01" "${plain_key}${tab}0x01${tab}extra")
  set(malformed_list "${bad_line}")
  list_expect_rejection("malformed row" malformed_list "protected list row is malformed: ${bad_line}")
endforeach()

accuracycoin_candidate_parse_protected_list("${WORK}/absent-list.txt"
  "${SOURCE_DIR}/tests/accuracy/scoreboard.txt" absent_keys absent_bytes absent_error)
if(NOT absent_error STREQUAL "protected list is missing or not a regular file")
  message(FATAL_ERROR "absent list: unexpected verdict '${absent_error}'")
endif()

accuracycoin_candidate_parse_protected_list("${SOURCE_DIR}/tests/accuracy/protected-pass.txt"
  "${SOURCE_DIR}/tests/accuracy/scoreboard.txt" tracked_keys tracked_bytes tracked_error)
if(tracked_error)
  message(FATAL_ERROR "tracked protected list was rejected: ${tracked_error}")
endif()

# CTest caller-shape control: invoke the production entry with the registered
# argument names. Non-full selection authenticates history and claims no
# qualification; full selection fails closed when the fresh report is absent.
set(caller_shape_args
  "-DSOURCE_DIR=${SOURCE_DIR}"
  "-DRUNNER="
  "-DCONFORMANCE="
  "-DNEW_ROM=${SOURCE_DIR}/tests/roms/accuracycoin.nes"
  "-DOLD_ROM=${SOURCE_DIR}/tests/roms/accuracycoin-673ef.nes"
  "-DSCOREBOARD=${SOURCE_DIR}/tests/accuracy/scoreboard.txt"
  "-DBASELINE_METADATA=${SOURCE_DIR}/tests/accuracy/baseline-metadata.txt"
  "-DOLD_SCOREBOARD=${SOURCE_DIR}/tests/accuracy/old-673ef-scoreboard.txt"
  "-DMIGRATION=${SOURCE_DIR}/tests/accuracy/migration.tsv"
  "-DFULL_REPORT=${WORK}/absent-report.tsv"
  "-DCANDIDATE_IDENTITY="
  "-DCANDIDATE_DISPOSITIONS="
  "-DPROTECTED_LIST=${SOURCE_DIR}/tests/accuracy/protected-pass.txt"
  "-DREMOVED_LIST=${SOURCE_DIR}/tests/accuracy/protected-removed.txt")

# The entry compares with main according to the environment, so every control
# sets or unsets all three variables itself.
set(no_ci_env ${CMAKE_COMMAND} -E env --unset=CI --unset=GITHUB_EVENT_NAME
  --unset=NESTURBATOR_SCOREBOARD_BASELINE_REVISION)

execute_process(
  COMMAND ${no_ci_env} ${CMAKE_COMMAND} ${caller_shape_args} "-DFULL_ENABLED=OFF"
    -P "${SOURCE_DIR}/tests/cmake/accuracycoin_candidate.cmake"
  RESULT_VARIABLE nonfull_result OUTPUT_VARIABLE nonfull_output ERROR_VARIABLE nonfull_error)
if(NOT nonfull_result STREQUAL "0")
  message(FATAL_ERROR "non-full CTest caller shape failed: ${nonfull_error}${nonfull_output}")
endif()
if(NOT nonfull_output MATCHES "no qualification claimed")
  message(FATAL_ERROR "non-full CTest caller shape did not state its limitation")
endif()

execute_process(
  COMMAND ${no_ci_env} ${CMAKE_COMMAND} ${caller_shape_args} "-DFULL_ENABLED=ON"
    -P "${SOURCE_DIR}/tests/cmake/accuracycoin_candidate.cmake"
  RESULT_VARIABLE full_result OUTPUT_VARIABLE full_output ERROR_VARIABLE full_error)
if(full_result STREQUAL "0")
  message(FATAL_ERROR "full CTest caller shape accepted an absent fresh report")
endif()
if(NOT full_error MATCHES "did not retain report.tsv")
  message(FATAL_ERROR "full CTest caller shape failed for the wrong reason: ${full_error}${full_output}")
endif()

# ---------------------------------------------------------------------------
# Comparison with main, function level, on synthetic lists and removal files.
# ---------------------------------------------------------------------------
function(main_expect label main_name change_name removed_name expected)
  candidate_write_lines(${main_name} "${WORK}/main-list.txt")
  set(change_keys)
  set(change_bytes)
  foreach(line IN LISTS ${change_name})
    string(REGEX REPLACE "${tab}.*" "" key "${line}")
    string(REGEX REPLACE ".*${tab}" "" byte "${line}")
    list(APPEND change_keys "${key}")
    list(APPEND change_bytes "${byte}")
  endforeach()
  candidate_write_lines(${removed_name} "${WORK}/removed.txt")
  accuracycoin_candidate_check_against_main("${WORK}/main-list.txt" "${change_keys}"
    "${change_bytes}" "${WORK}/removed.txt" rejection)
  if(NOT rejection STREQUAL expected)
    message(FATAL_ERROR "${label}: expected '${expected}', got '${rejection}'")
  endif()
endfunction()

set(key_a "accuracycoin/$93   SHA indirect,Y")
set(key_b "accuracycoin/DMA + $4015 Read")
set(row_a "${key_a}${tab}0x01")
set(row_b "${key_b}${tab}0x05")
set(row_b_changed "${key_b}${tab}0x09")
set(both "${row_a}" "${row_b}")
set(only_a "${row_a}")
set(changed "${row_a}" "${row_b_changed}")
set(comment_only "# nothing removed")
set(record_b "${row_b}${tab}control reason")
set(record_b_other "${row_b_changed}${tab}control reason")
set(advice "; update the branch from main, or record key, tab, old byte, tab, reason in tests/accuracy/protected-removed.txt")
set(missing_b "main's protected row is missing: '${key_b}' 0x05${advice}")
set(contradicts_b "protected removal record contradicts the protected list, delete the record: '${key_b}' 0x05")

main_expect("identical lists" both both comment_only "")
main_expect("dropped row" both only_a comment_only "${missing_b}")
main_expect("recorded removal" both only_a record_b "")
main_expect("changed byte" both changed comment_only
  "main's protected row changed result code: '${key_b}' main 0x05, here 0x09${advice}")
main_expect("recorded byte change" both changed record_b "")
main_expect("record with another byte" both only_a record_b_other "${missing_b}")
main_expect("contradictory record, row on main" both both record_b "${contradicts_b}")
main_expect("contradictory record, row not on main" only_a both record_b "${contradicts_b}")
main_expect("record matching neither list" only_a only_a record_b "")
# Written directly: a CMake list cannot carry this reason.
file(WRITE "${WORK}/main-list.txt" "${row_a}\n${row_b}\n")
file(WRITE "${WORK}/free-text-removed.txt"
  "accuracycoin/Gone row${tab}0x01${tab}kept as [history; old\\\n${row_b}${tab}control reason\n")
accuracycoin_candidate_check_against_main("${WORK}/main-list.txt" "${key_a}" "0x01"
  "${WORK}/free-text-removed.txt" rejection)
if(rejection)
  message(FATAL_ERROR "free text swallowed the next record: ${rejection}")
endif()
foreach(reason IN ITEMS "" "   ")
  set(record_blank "${row_b}${tab}${reason}")
  main_expect("blank reason" both only_a record_blank
    "protected removal record has no reason: ${key_b}")
endforeach()
set(record_short "${row_b}")
main_expect("record missing a field" both only_a record_short
  "protected removal row is malformed: ${row_b}")
set(no_rows "")
main_expect("empty main list" no_rows only_a comment_only
  "main's protected list: protected list is empty")
# A key scoreboard.txt does not know is still held against main.
set(unknown_key "accuracycoin/Retired row")
set(with_unknown "${row_a}" "${unknown_key}${tab}0x01")
main_expect("key unknown to the scoreboard" with_unknown only_a comment_only
  "main's protected row is missing: '${unknown_key}' 0x01${advice}")
accuracycoin_candidate_check_against_main("${WORK}/main-list.txt" "${key_a}" "0x01"
  "${WORK}/absent-removed.txt" rejection)
if(NOT rejection STREQUAL "protected removal file is missing or not a regular file")
  message(FATAL_ERROR "absent removal file: unexpected verdict '${rejection}'")
endif()

# ---------------------------------------------------------------------------
# Comparison with main through the production entry. ci, revision and the
# optional trailing GitHub event name are set as given, or left unset when empty
# or absent. want is TRUE when the entry must succeed.
# ---------------------------------------------------------------------------
function(main_gate_run label ci revision list_file removed_file want fragment)
  set(env_command ${no_ci_env})
  if(NOT ci STREQUAL "")
    list(APPEND env_command "CI=${ci}")
  endif()
  if(NOT revision STREQUAL "")
    list(APPEND env_command "NESTURBATOR_SCOREBOARD_BASELINE_REVISION=${revision}")
  endif()
  if(NOT "${ARGN}" STREQUAL "")
    list(APPEND env_command "GITHUB_EVENT_NAME=${ARGN}")
  endif()
  set(args ${caller_shape_args})
  list(FILTER args EXCLUDE REGEX "^-D(PROTECTED_LIST|REMOVED_LIST|FULL_REPORT)=")
  execute_process(
    COMMAND ${env_command} ${CMAKE_COMMAND} ${args} "-DFULL_ENABLED=OFF"
      "-DFULL_REPORT=${WORK}/main-gate/report.tsv"
      "-DPROTECTED_LIST=${list_file}" "-DREMOVED_LIST=${removed_file}"
      -P "${SOURCE_DIR}/tests/cmake/accuracycoin_candidate.cmake"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
  set(accepted FALSE)
  if(result STREQUAL "0")
    set(accepted TRUE)
  endif()
  # CMake re-wraps long error text, and keys hold "$" and repeated spaces.
  string(REGEX REPLACE "[ \t\r\n]+" " " text "${output} ${error}")
  string(REGEX REPLACE "[ \t\r\n]+" " " fragment "${fragment}")
  string(FIND "${text}" "${fragment}" found)
  if((want AND NOT accepted) OR (NOT want AND accepted) OR found LESS 0)
    message(FATAL_ERROR
      "${label}: expected success=${want} with '${fragment}', got exit ${result}: ${text}")
  endif()
endfunction()

execute_process(COMMAND git -C "${SOURCE_DIR}" rev-parse HEAD
  RESULT_VARIABLE head_result OUTPUT_VARIABLE head ERROR_VARIABLE head_error
  OUTPUT_STRIP_TRAILING_WHITESPACE)
set(head_list "${WORK}/head-protected-pass.txt")
execute_process(COMMAND git -C "${SOURCE_DIR}" show "HEAD:tests/accuracy/protected-pass.txt"
  RESULT_VARIABLE show_result OUTPUT_FILE "${head_list}" ERROR_VARIABLE show_error)
if(NOT head_result STREQUAL "0" OR NOT show_result STREQUAL "0")
  message(FATAL_ERROR "cannot read HEAD's protected list: ${head_error}${show_error}")
endif()
file(STRINGS "${head_list}" head_lines)
list(POP_FRONT head_lines head_first)
set(short_list "${WORK}/short-list.txt")
candidate_write_lines(head_lines "${short_list}")
string(REGEX REPLACE "${tab}.*" "" dropped_key "${head_first}")
string(REGEX REPLACE ".*${tab}" "" dropped_byte "${head_first}")
string(STRIP "${dropped_byte}" dropped_byte)

set(no_removals "${WORK}/no-removals.txt")
file(WRITE "${no_removals}" "# nothing removed\n")
set(recorded_removals "${WORK}/recorded-removals.txt")
file(WRITE "${recorded_removals}" "${dropped_key}${tab}${dropped_byte}${tab}control removal\n")
main_gate_run("dropped row" true "${head}" "${short_list}" "${no_removals}" FALSE
  "main's protected row is missing: '${dropped_key}' ${dropped_byte}")
main_gate_run("recorded removal" true "${head}" "${short_list}" "${recorded_removals}" TRUE
  "protected list checked against main")
foreach(event IN ITEMS pull_request workflow_dispatch)
  main_gate_run("dropped row on ${event}" true "${head}" "${short_list}" "${no_removals}" FALSE
    "main's protected row is missing: '${dropped_key}' ${dropped_byte}" ${event})
endforeach()
set(tracked_list "${SOURCE_DIR}/tests/accuracy/protected-pass.txt")
foreach(event IN ITEMS push schedule)
  main_gate_run("dropped row on ${event}" true "${head}" "${short_list}" "${no_removals}" TRUE
    "comparison with main skipped: a ${event} run" ${event})
  main_gate_run("CI without a revision on ${event}" true "" "${tracked_list}" "${no_removals}" FALSE
    "CI needs NESTURBATOR_SCOREBOARD_BASELINE_REVISION" ${event})
endforeach()
main_gate_run("CI without a revision" true "" "${tracked_list}" "${no_removals}" FALSE
  "CI needs NESTURBATOR_SCOREBOARD_BASELINE_REVISION")
foreach(ci IN ITEMS "" false)
  main_gate_run("local run without a revision" "${ci}" "" "${tracked_list}" "${no_removals}" TRUE
    "comparison with main skipped")
endforeach()
main_gate_run("malformed revision" true "HEAD" "${tracked_list}" "${no_removals}" FALSE
  "revision is not a full commit id")
string(REPEAT "0" 40 absent_revision)
main_gate_run("absent revision" true "${absent_revision}" "${tracked_list}" "${no_removals}" FALSE
  "cannot read main's protected list")

message(STATUS
  "AccuracyCoin candidate controls passed: history digests, binding closure, exact-source evidence, targets, protected union, non-target dispositions, protected-pass list, comparison with main and CTest caller shape")
