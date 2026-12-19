cmake_minimum_required(VERSION 3.25)

# Separate fresh-candidate acceptance for AccuracyCoin.
#
# This file is both a function library and, when run with `cmake -P`, the
# production entry for the registered accuracycoin.activation test. The
# historical validator in accuracycoin_input_fingerprint.cmake stays
# byte-identical and keeps its strict semantics. It is no longer applied to the
# live source tree, because the phase-32 candidate legitimately changes product
# inputs; instead the immutable historical evidence is authenticated here
# against recorded pre-edit digests, and a fresh candidate report is qualified
# separately.

include("${CMAKE_CURRENT_LIST_DIR}/accuracycoin_input_fingerprint.cmake")

# Recorded pre-edit digests of the immutable historical evidence. These were
# captured before Plan 32-04 edited any file. Nothing may repin them. The live
# tests/roms/manifest.txt is deliberately absent: it is an allowlist that gains
# a row whenever a manifest-listed test ROM is added, while the historical
# manifest it held at the baseline is authenticated inside
# tests/accuracy/input-binding-v1.json, which is itself pinned below and whose
# 56-row historical manifest is hashed and checked by the binding validator.
set(ACCURACYCOIN_IMMUTABLE_ARTIFACTS
  "tests/accuracy/input-binding-v1.json|f6c0632ac0e5c6f188718ec809803a359ea3a150aa35893f7604ff69fea5a0d2"
  "tests/accuracy/baseline-metadata.txt|e48e15e7203c0eef96281cb545f0f487f9b716168570918a5ba8d80209c0e65b"
  "tests/accuracy/scoreboard.txt|059d7c7558bd9f4785ab384c589f04e16f330ef3ba477393a8492b59e086dbbf"
  "tests/accuracy/migration.tsv|01f743da5015402ebb5e1d24110753cc0cb3e8d9db220c7c5c8209e811f197a7"
  "tests/accuracy/old-673ef-scoreboard.txt|7a394b78803770cbde2ff047c9bfe0b21226d1c97e8d378e0f322b8754b7b9a4"
  "tests/accuracy/old-673ef-metadata.txt|88196fb2fbf495761ba5060664e88f0ff8cef3f1cfbdc231ef6563fcf3d4dcb0"
  "tests/cmake/accuracycoin_activation.cmake|1aa7319a403e7accdca82c649c7c9f17a585fe93230a72a05e87c7cf3ed6d430"
  "tests/cmake/accuracycoin_input_fingerprint.cmake|67a45231e4538276f452ace4d925fa1d25480c460ac3ef0424c8fd579c31a8fe")

set(ACCURACYCOIN_PIN "6bee919529289c555803b612b8c9e4f7eaaeeabb")
set(ACCURACYCOIN_OLD_PIN "673ef550db296136d52229961e7d39366116882a")
set(ACCURACYCOIN_ROM_SHA256 "8ac8904a3cf26fbdfa6be501e414d45886ff4478d30dee8e58fa436cf5fd5adc")
set(ACCURACYCOIN_INVENTORY_SHA256 "7d022800d01ad81159109bf7457af94ab6f80e4a682fce716ec476f7c454a4a5")
set(ACCURACYCOIN_INPUT_START_POLICY "cold-boot;page-header-A;one-frame-A-press;one-frame-release")
set(ACCURACYCOIN_TARGET_KEYS
  "accuracycoin/DMA Landing on Write"
  "accuracycoin/DMC DMA + OAM DMA"
  "accuracycoin/DMC DMA Bus Conflicts"
  "accuracycoin/Explicit DMA Abort"
  "accuracycoin/Implicit DMA Abort"
  "accuracycoin/Misaligned OAM behavior"
  "accuracycoin/Frozen OAM2 Increment"
  "accuracycoin/Misaligned OAM2 Address"
  "accuracycoin/Open Bus"
  "accuracycoin/Internal Data Bus"
  "accuracycoin/Hybrid Addresses"
  "accuracycoin/APU Register Activation"
  "accuracycoin/Controller Strobing"
  "accuracycoin/$93   SHA indirect,Y"
  "accuracycoin/$9B   SHS absolute,Y"
  "accuracycoin/$9C   SHY absolute,X"
  "accuracycoin/$9E   SHX absolute,Y"
  "accuracycoin/$9F   SHA absolute,Y")
set(ACCURACYCOIN_PROTECTED_GUARD_KEYS
  "accuracycoin/DMA + \$4015 Read"
  "accuracycoin/Misaligned OAM DMA"
  "accuracycoin/INC \$4014"
  "accuracycoin/Sprite 0 Hit behavior"
  "accuracycoin/Arbitrary Sprite zero")

# A macro so the error is written into the caller's parent scope. A function
# would write into its own caller's local scope and lose the message across
# nested validators.
macro(accuracycoin_candidate_set_error out message)
  set(${out} "${message}" PARENT_SCOPE)
endmacro()

# Parse the canonical scoreboard into parallel key/row lists. A row is encoded
# as status|raw|frames. This is a parser, not an emulator campaign.
function(accuracycoin_candidate_parse_scoreboard scoreboard_file out_keys out_rows out_error)
  set(${out_keys} "" PARENT_SCOPE)
  set(${out_rows} "" PARENT_SCOPE)
  set(${out_error} "" PARENT_SCOPE)
  if(NOT EXISTS "${scoreboard_file}" OR IS_DIRECTORY "${scoreboard_file}" OR IS_SYMLINK "${scoreboard_file}")
    accuracycoin_candidate_set_error(${out_error} "canonical scoreboard is missing or not a regular file")
    return()
  endif()
  file(STRINGS "${scoreboard_file}" lines)
  string(ASCII 9 tab)
  set(keys)
  set(rows)
  set(previous_key "")
  foreach(line IN LISTS lines)
    string(REPLACE "\r" "" line "${line}")
    if(line STREQUAL "")
      continue()
    endif()
    string(REPLACE "${tab}" ";" fields "${line}")
    list(LENGTH fields field_count)
    if(NOT field_count EQUAL 5)
      accuracycoin_candidate_set_error(${out_error} "canonical scoreboard row must have five tab-separated fields")
      return()
    endif()
    list(GET fields 0 key)
    list(GET fields 1 status)
    list(GET fields 2 raw)
    list(GET fields 3 frames)
    list(GET fields 4 hash)
    if(NOT key MATCHES "^accuracycoin/" OR
       (NOT previous_key STREQUAL "" AND NOT previous_key STRLESS key) OR
       NOT raw MATCHES "^0x[0-9a-f][0-9a-f]$" OR
       NOT frames MATCHES "^[1-9][0-9]*$" OR NOT hash STREQUAL "-")
      accuracycoin_candidate_set_error(${out_error}
        "canonical scoreboard row is malformed, unsorted or unmeasured: ${line}")
      return()
    endif()
    list(APPEND keys "${key}")
    list(APPEND rows "${status}|${raw}|${frames}")
    set(previous_key "${key}")
  endforeach()
  set(${out_keys} "${keys}" PARENT_SCOPE)
  set(${out_rows} "${rows}" PARENT_SCOPE)
endfunction()

function(accuracycoin_candidate_check_scoreboard scoreboard_file out_error)
  set(${out_error} "" PARENT_SCOPE)
  accuracycoin_candidate_parse_scoreboard("${scoreboard_file}" keys rows error)
  if(error)
    accuracycoin_candidate_set_error(${out_error} "${error}")
    return()
  endif()
  list(LENGTH keys count)
  if(NOT count EQUAL 146)
    accuracycoin_candidate_set_error(${out_error} "canonical scoreboard must contain 146 scored rows")
    return()
  endif()
  set(pass_count 0)
  set(fail_count 0)
  set(skip_count 0)
  set(not_run_count 0)
  set(timeout_count 0)
  foreach(row IN LISTS rows)
    string(REPLACE "|" ";" fields "${row}")
    list(GET fields 0 status)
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
    else()
      accuracycoin_candidate_set_error(${out_error} "canonical scoreboard has unknown result status: ${status}")
      return()
    endif()
  endforeach()
  if(NOT pass_count EQUAL 119 OR NOT fail_count EQUAL 27 OR NOT skip_count EQUAL 0 OR
     NOT not_run_count EQUAL 0 OR NOT timeout_count EQUAL 0)
    accuracycoin_candidate_set_error(${out_error} "canonical scoreboard counts do not match the measured campaign")
    return()
  endif()
  foreach(target IN LISTS ACCURACYCOIN_TARGET_KEYS)
    list(FIND keys "${target}" index)
    if(index LESS 0)
      accuracycoin_candidate_set_error(${out_error} "canonical scoreboard is missing a target row: ${target}")
      return()
    endif()
    list(GET rows ${index} row)
    string(REPLACE "|" ";" fields "${row}")
    list(GET fields 0 status)
    if(NOT status STREQUAL "fail")
      accuracycoin_candidate_set_error(${out_error} "canonical target row is not a measured failure: ${target}")
      return()
    endif()
  endforeach()
  foreach(key IN LISTS ACCURACYCOIN_PROTECTED_GUARD_KEYS)
    list(FIND keys "${key}" index)
    if(index LESS 0)
      accuracycoin_candidate_set_error(${out_error} "canonical scoreboard is missing a protected row: ${key}")
      return()
    endif()
    list(GET rows ${index} row)
    string(REPLACE "|" ";" fields "${row}")
    list(GET fields 0 status)
    if(NOT status STREQUAL "pass")
      accuracycoin_candidate_set_error(${out_error} "canonical protected row is not passing: ${key}")
      return()
    endif()
  endforeach()
endfunction()

# Authenticate the retained historical binding's internal consistency. This
# deliberately does not compare the live source tree to historical hashes: the
# candidate legitimately differs, and history is proven by the recorded
# digests plus the binding's own fixed claims.
function(accuracycoin_candidate_check_binding binding_text source_dir out_error)
  set(${out_error} "" PARENT_SCOPE)
  if(binding_text MATCHES "\"[^\"]*\\\\[^\"]*\"[ \t\r\n]*:")
    accuracycoin_candidate_set_error(${out_error} "binding object member names must not contain escapes")
    return()
  endif()
  string(JSON root_type ERROR_VARIABLE root_error TYPE "${binding_text}")
  if(root_error OR NOT root_type STREQUAL "OBJECT")
    accuracycoin_candidate_set_error(${out_error} "historical/current binding must be a JSON object")
    return()
  endif()

  set(binding_keys
    schema_version source_revision source_dirty source_dirty_reason
    baseline_metadata_sha256 historical_input_sha256 historical_input_manifest historical_input_count
    campaign_report_sha256 scoreboard_sha256 original_tests_cmake_sha256
    current_tests_cmake_sha256 allowed_registration_names
    accuracycoin_activation_sha256 accuracycoin_input_fingerprint_sha256 current_input_hashes)
  list(LENGTH binding_keys expected_key_count)
  string(JSON actual_key_count ERROR_VARIABLE key_count_error LENGTH "${binding_text}")
  if(key_count_error OR NOT actual_key_count EQUAL expected_key_count)
    accuracycoin_candidate_set_error(${out_error} "binding has missing or unknown fields")
    return()
  endif()
  foreach(field IN LISTS binding_keys)
    string(REGEX MATCHALL "\"${field}\"[ \t\r\n]*:" occurrences "${binding_text}")
    list(LENGTH occurrences occurrence_count)
    if(NOT occurrence_count EQUAL 1)
      accuracycoin_candidate_set_error(${out_error} "binding field ${field} is missing or duplicated")
      return()
    endif()
  endforeach()
  math(EXPR last_key_index "${actual_key_count} - 1")
  foreach(index RANGE 0 ${last_key_index})
    string(JSON field ERROR_VARIABLE field_error MEMBER "${binding_text}" ${index})
    if(field_error OR NOT field IN_LIST binding_keys)
      accuracycoin_candidate_set_error(${out_error} "binding contains an unknown or malformed field")
      return()
    endif()
  endforeach()

  set(expectations
    "schema_version|NUMBER|1"
    "source_revision|STRING|d4802809ff41"
    "source_dirty|NUMBER|1"
    "baseline_metadata_sha256|STRING|e48e15e7203c0eef96281cb545f0f487f9b716168570918a5ba8d80209c0e65b"
    "historical_input_sha256|STRING|78822adfa35ac2b0e2f562cfb0067ae08db7e76c3e6e4027fa63d7bcca400de2"
    "historical_input_count|NUMBER|56"
    "campaign_report_sha256|STRING|56ebd01adb97b3916fde36f8739602284d951a1fd00d84285bb4ef441fb463a3"
    "scoreboard_sha256|STRING|059d7c7558bd9f4785ab384c589f04e16f330ef3ba477393a8492b59e086dbbf"
    "original_tests_cmake_sha256|STRING|c656956571e96aedbb75ffec6fa47a1035faa5a45767734f1c89888919ab06e7"
    "current_tests_cmake_sha256|STRING|1a56831cd87ef62d1ab6941ab7d40f8254a20093b1ecb393c771b0ec2cc06927")
  foreach(item IN LISTS expectations)
    string(REPLACE "|" ";" parts "${item}")
    list(GET parts 0 field)
    list(GET parts 1 expected_type)
    list(GET parts 2 expected_value)
    accuracycoin_binding_expect("${binding_text}" "${field}" "${expected_type}" "${expected_value}" field_error)
    if(field_error)
      accuracycoin_candidate_set_error(${out_error} "${field_error}")
      return()
    endif()
  endforeach()

  accuracycoin_binding_get("${binding_text}" historical_input_manifest STRING
    recorded_history_manifest manifest_error)
  if(manifest_error)
    accuracycoin_candidate_set_error(${out_error} "${manifest_error}")
    return()
  endif()

  set(expected_reason "Quick task 261029-sdj measured after explicit CI configuration at d4802809ff41 with a dirty working tree. CI inventory/hash reuse and paired public-header comments are present; the campaign retains 119 PASS and 27 FAIL with unchanged report digest. Earlier hosted acceptance keeps its original source identity.")
  accuracycoin_binding_expect("${binding_text}" source_dirty_reason STRING "${expected_reason}" field_error)
  if(field_error)
    accuracycoin_candidate_set_error(${out_error} "${field_error}")
    return()
  endif()

  string(JSON registration_type ERROR_VARIABLE registration_error
    TYPE "${binding_text}" allowed_registration_names)
  string(JSON registration_count ERROR_VARIABLE registration_count_error
    LENGTH "${binding_text}" allowed_registration_names)
  set(expected_registrations
    install.gameplay provider.profile provider.profile.controls provider.receipt.controls
    core.mapper_mmc2 libretro.mmc2.parity)
  if(registration_error OR registration_count_error OR
     NOT registration_type STREQUAL "ARRAY" OR NOT registration_count EQUAL 6)
    accuracycoin_candidate_set_error(${out_error} "binding registration names must be the exact six-entry array")
    return()
  endif()
  foreach(index RANGE 0 5)
    string(JSON registration_item_type ERROR_VARIABLE item_type_error
      TYPE "${binding_text}" allowed_registration_names ${index})
    string(JSON registration_item ERROR_VARIABLE item_error
      GET "${binding_text}" allowed_registration_names ${index})
    list(GET expected_registrations ${index} expected_registration)
    if(item_type_error OR item_error OR
       NOT registration_item_type STREQUAL "STRING" OR
       NOT registration_item STREQUAL expected_registration)
      accuracycoin_candidate_set_error(${out_error} "binding registration names differ from the exact reviewed delta")
      return()
    endif()
  endforeach()

  set(checker_hashes
    "accuracycoin_activation_sha256|tests/cmake/accuracycoin_activation.cmake"
    "accuracycoin_input_fingerprint_sha256|tests/cmake/accuracycoin_input_fingerprint.cmake")
  foreach(pair IN LISTS checker_hashes)
    string(REPLACE "|" ";" fields "${pair}")
    list(GET fields 0 binding_field)
    list(GET fields 1 relative_path)
    accuracycoin_binding_get("${binding_text}" "${binding_field}" STRING recorded_hash hash_error)
    if(hash_error)
      accuracycoin_candidate_set_error(${out_error} "${hash_error}")
      return()
    endif()
    file(SHA256 "${source_dir}/${relative_path}" actual_hash)
    if(NOT recorded_hash STREQUAL actual_hash)
      accuracycoin_candidate_set_error(${out_error} "reviewed checker bytes differ from the binding: ${relative_path}")
      return()
    endif()
  endforeach()

  string(SHA256 reconstructed_history_sha "${recorded_history_manifest}")
  if(NOT reconstructed_history_sha STREQUAL "78822adfa35ac2b0e2f562cfb0067ae08db7e76c3e6e4027fa63d7bcca400de2")
    accuracycoin_candidate_set_error(${out_error} "historical manifest differs from its pinned 56-input identity")
    return()
  endif()
  string(ASCII 9 tab)
  string(ASCII 10 newline)
  string(REGEX REPLACE "\n$" "" history_rows "${recorded_history_manifest}")
  string(REPLACE "${newline}" ";" history_rows "${history_rows}")
  list(LENGTH history_rows history_count)
  if(NOT history_count EQUAL 56)
    accuracycoin_candidate_set_error(${out_error} "historical manifest must contain exactly 56 rows")
    return()
  endif()
  set(expected_paths)
  set(previous_path "")
  foreach(row IN LISTS history_rows)
    string(REPLACE "${tab}" ";" fields "${row}")
    list(LENGTH fields field_count)
    if(NOT field_count EQUAL 2)
      accuracycoin_candidate_set_error(${out_error} "historical manifest row is malformed")
      return()
    endif()
    list(GET fields 0 path)
    list(GET fields 1 hash)
    string(LENGTH "${hash}" hash_length)
    if(NOT hash MATCHES "^[0-9a-f]+$" OR NOT hash_length EQUAL 64)
      accuracycoin_candidate_set_error(${out_error} "historical manifest hash is malformed for ${path}")
      return()
    endif()
    if(NOT previous_path STREQUAL "" AND NOT previous_path STRLESS path)
      accuracycoin_candidate_set_error(${out_error} "historical manifest is unsorted or repeats ${path}")
      return()
    endif()
    list(APPEND expected_paths "${path}")
    set("historical_${path}" "${hash}")
    set(previous_path "${path}")
  endforeach()
  list(APPEND expected_paths src/mapper_mmc2.c)
  list(SORT expected_paths)
  list(LENGTH expected_paths closure_count)
  if(NOT closure_count EQUAL 57)
    accuracycoin_candidate_set_error(${out_error} "historical manifest closure must contain exactly 57 paths")
    return()
  endif()
  foreach(pair IN ITEMS
      "tests/CMakeLists.txt|c656956571e96aedbb75ffec6fa47a1035faa5a45767734f1c89888919ab06e7"
      "tests/cmake/accuracycoin_activation.cmake|7eab8ba30497b48989389e973692ddd512a16aa89a6fee024b0672329f4da167"
      "tests/cmake/accuracycoin_input_fingerprint.cmake|50ee2b89232a852a2c8517ec449c91f00f2f089ea17aeadaf6c6fe497a7d5680"
      "src/bus.c|c1c4e370a9184a37c0c180e29197cb6019362eeca6df966253255a2f366c96d2"
      "src/apu.c|52411eb2c97a293d6248ebc9a4d50b1e460508fd1b9d3b9d0e82197b977e3637"
      "src/internal.h|b0ee18bfc3c44e95d7d6e566a538fbebb663026a79635eb6591ea33358d339c1"
      "src/state.c|ce8d679a07eb4ae2dc7598a5a04ab5a5361276e69c633620591d619610a72e8d"
      "include/nesturbator.h|b13e5eac6b059d2834d71d5a3e4bafb052081ed0d211e0b1a2a8d41a39247471")
    string(REPLACE "|" ";" fields "${pair}")
    list(GET fields 0 path)
    list(GET fields 1 expected)
    if(NOT historical_${path} STREQUAL expected)
      accuracycoin_candidate_set_error(${out_error} "historical manifest identity differs for ${path}")
      return()
    endif()
  endforeach()

  set(changed_paths CMakeLists.txt include/nesturbator.h runner/main.c
    src/cartridge.c src/mapper.h src/mapper_mmc2.c src/ppu.c)
  accuracycoin_binding_get("${binding_text}" current_input_hashes OBJECT hashes error)
  string(JSON hash_count ERROR_VARIABLE count_error LENGTH "${hashes}")
  if(error OR count_error OR NOT hash_count EQUAL 7)
    accuracycoin_candidate_set_error(${out_error} "current input hashes must have the exact seven reviewed paths")
    return()
  endif()
  foreach(path IN LISTS changed_paths)
    string(REPLACE "." "\\." key_pattern "${path}")
    string(REGEX MATCHALL "\"${key_pattern}\"[ \t\r\n]*:" occurrences "${binding_text}")
    list(LENGTH occurrences occurrence_count)
    accuracycoin_binding_get("${hashes}" "${path}" STRING hash error)
    string(LENGTH "${hash}" hash_length)
    if(error OR NOT occurrence_count EQUAL 1 OR NOT hash_length EQUAL 64 OR
       NOT hash MATCHES "^[0-9a-f]+$")
      accuracycoin_candidate_set_error(${out_error} "current input hash is missing, duplicated or malformed: ${path}")
      return()
    endif()
  endforeach()
endfunction()

function(accuracycoin_candidate_check_baseline_metadata source_dir out_error)
  set(${out_error} "" PARENT_SCOPE)
  set(metadata_file "${source_dir}/tests/accuracy/baseline-metadata.txt")
  if(NOT EXISTS "${metadata_file}" OR IS_DIRECTORY "${metadata_file}" OR IS_SYMLINK "${metadata_file}")
    accuracycoin_candidate_set_error(${out_error} "historical baseline metadata is missing or not regular")
    return()
  endif()
  # Parse line-anchored keys. A substring search would confuse `schema` with
  # `report_schema`/`inventory_schema`/`scoreboard_schema`.
  file(STRINGS "${metadata_file}" metadata_rows)
  set(seen_keys)
  foreach(row IN LISTS metadata_rows)
    string(REPLACE "\r" "" row "${row}")
    if(row STREQUAL "")
      continue()
    endif()
    if(NOT row MATCHES "^([a-z][a-z0-9_]*)=(.*)$")
      accuracycoin_candidate_set_error(${out_error} "historical baseline metadata row is malformed: ${row}")
      return()
    endif()
    set(name "${CMAKE_MATCH_1}")
    set(value "${CMAKE_MATCH_2}")
    if(name IN_LIST seen_keys)
      accuracycoin_candidate_set_error(${out_error} "historical baseline metadata repeats ${name}")
      return()
    endif()
    list(APPEND seen_keys "${name}")
    set("historical_meta_${name}" "${value}")
  endforeach()

  set(expected_values
    "schema|1"
    "report_schema|1"
    "inventory_schema|1"
    "rom_pin|${ACCURACYCOIN_PIN}"
    "rom_sha256|${ACCURACYCOIN_ROM_SHA256}"
    "license|MIT"
    "inventory_sha256|${ACCURACYCOIN_INVENTORY_SHA256}"
    "inventory_rows|151"
    "inventory_scored_rows|146"
    "inventory_draw_rows|5"
    "scoreboard_schema|2"
    "scoreboard_rows|146"
    "scoreboard_sha256|059d7c7558bd9f4785ab384c589f04e16f330ef3ba477393a8492b59e086dbbf"
    "pass|119"
    "fail|27"
    "skip|0"
    "not_run|0"
    "timeout|0"
    "draw|5"
    "attempted_scored_rows|146"
    "observed_scored_rows|146"
    "terminal_scored_rows|146"
    "pages_launched|22"
    "pages_start_attributed|22"
    "pages_completed|22"
    "boot_frame_budget|32"
    "navigation_frame_budget_per_page|5"
    "execution_frame_budget|1800"
    "total_frame_budget|41503"
    "behaviour_revision|9"
    "build_inputs_sha256|78822adfa35ac2b0e2f562cfb0067ae08db7e76c3e6e4027fa63d7bcca400de2"
    "build_inputs_count|56"
    "campaign_report_sha256|56ebd01adb97b3916fde36f8739602284d951a1fd00d84285bb4ef441fb463a3"
    "source_revision|d4802809ff41"
    "source_dirty|1")
  foreach(item IN LISTS expected_values)
    string(REPLACE "|" ";" parts "${item}")
    list(GET parts 0 name)
    list(GET parts 1 expected)
    if(NOT DEFINED historical_meta_${name} OR
       NOT historical_meta_${name} STREQUAL expected)
      accuracycoin_candidate_set_error(${out_error}
        "historical baseline metadata ${name} changed or is malformed")
      return()
    endif()
  endforeach()
  if(NOT DEFINED historical_meta_input_policy OR
     NOT historical_meta_input_policy STREQUAL ACCURACYCOIN_INPUT_START_POLICY)
    accuracycoin_candidate_set_error(${out_error} "historical input policy changed or is malformed")
    return()
  endif()
endfunction()

# Split the first `count` tab-separated fields without letting a later field's
# semicolons become CMake list separators. Migration rows carry semicolons in
# their source-reference text.
function(accuracycoin_candidate_tab_fields line count out_fields out_error)
  string(ASCII 9 tab)
  set(fields)
  set(remaining "${line}")
  math(EXPR last_index "${count} - 1")
  foreach(index RANGE 0 ${last_index})
    string(FIND "${remaining}" "${tab}" tab_index)
    if(tab_index LESS 0)
      set(${out_error} "row has fewer than ${count} tab-separated fields" PARENT_SCOPE)
      return()
    endif()
    string(SUBSTRING "${remaining}" 0 ${tab_index} field)
    list(APPEND fields "${field}")
    math(EXPR next_index "${tab_index} + 1")
    string(SUBSTRING "${remaining}" ${next_index} -1 remaining)
  endforeach()
  set(${out_fields} "${fields}" PARENT_SCOPE)
  set(${out_error} "" PARENT_SCOPE)
endfunction()

# Protected same-pin PASS keys are the migration-mapped old-pin protected rows
# plus the three named DMA regression guards.
function(accuracycoin_candidate_protected_keys source_dir out_keys out_error)
  set(${out_keys} "" PARENT_SCOPE)
  set(${out_error} "" PARENT_SCOPE)
  set(migration_file "${source_dir}/tests/accuracy/migration.tsv")
  if(NOT EXISTS "${migration_file}" OR IS_DIRECTORY "${migration_file}" OR IS_SYMLINK "${migration_file}")
    accuracycoin_candidate_set_error(${out_error} "historical migration mapping is missing or not regular")
    return()
  endif()
  file(STRINGS "${migration_file}" lines)
  set(keys)
  set(index 0)
  foreach(line IN LISTS lines)
    string(REPLACE "\r" "" line "${line}")
    if(index EQUAL 0)
      set(index 1)
      continue()
    endif()
    if(line STREQUAL "")
      continue()
    endif()
    accuracycoin_candidate_tab_fields("${line}" 9 fields field_error)
    if(field_error)
      accuracycoin_candidate_set_error(${out_error} "historical migration row is malformed: ${field_error}")
      return()
    endif()
    list(GET fields 5 new_key)
    if(new_key STREQUAL "")
      accuracycoin_candidate_set_error(${out_error} "historical migration row lacks a same-pin key")
      return()
    endif()
    if(new_key IN_LIST keys)
      accuracycoin_candidate_set_error(${out_error} "historical migration repeats a same-pin key: ${new_key}")
      return()
    endif()
    list(APPEND keys "${new_key}")
  endforeach()
  foreach(key IN LISTS ACCURACYCOIN_PROTECTED_GUARD_KEYS)
    if(key IN_LIST keys)
      accuracycoin_candidate_set_error(${out_error} "protected key is duplicated: ${key}")
      return()
    endif()
    list(APPEND keys "${key}")
  endforeach()
  set(${out_keys} "${keys}" PARENT_SCOPE)
endfunction()

function(accuracycoin_candidate_check_migration source_dir out_error)
  set(${out_error} "" PARENT_SCOPE)
  accuracycoin_candidate_parse_scoreboard("${source_dir}/tests/accuracy/scoreboard.txt"
    scoreboard_keys scoreboard_rows scoreboard_error)
  if(scoreboard_error)
    accuracycoin_candidate_set_error(${out_error} "${scoreboard_error}")
    return()
  endif()
  accuracycoin_candidate_protected_keys("${source_dir}" protected_keys protected_error)
  if(protected_error)
    accuracycoin_candidate_set_error(${out_error} "${protected_error}")
    return()
  endif()

  set(old_file "${source_dir}/tests/accuracy/old-673ef-scoreboard.txt")
  if(NOT EXISTS "${old_file}" OR IS_DIRECTORY "${old_file}" OR IS_SYMLINK "${old_file}")
    accuracycoin_candidate_set_error(${out_error} "historical old-pin scoreboard is missing or not regular")
    return()
  endif()
  file(STRINGS "${old_file}" old_lines)
  string(ASCII 9 tab)
  set(old_keys)
  set(previous_key "")
  foreach(line IN LISTS old_lines)
    string(REPLACE "\r" "" line "${line}")
    if(line STREQUAL "")
      continue()
    endif()
    string(REPLACE "${tab}" ";" fields "${line}")
    list(LENGTH fields field_count)
    if(NOT field_count EQUAL 5)
      accuracycoin_candidate_set_error(${out_error} "old-pin scoreboard row must have five fields")
      return()
    endif()
    list(GET fields 0 key)
    list(GET fields 1 status)
    list(GET fields 2 raw)
    list(GET fields 3 frames)
    if(NOT key MATCHES "^accuracycoin/" OR
       (NOT previous_key STREQUAL "" AND NOT previous_key STRLESS key) OR
       NOT status STREQUAL "pass" OR NOT raw MATCHES "^0x[0-9a-f][0-9a-f]$" OR
       NOT frames STREQUAL "-")
      accuracycoin_candidate_set_error(${out_error} "old-pin scoreboard row is malformed or not passing: ${line}")
      return()
    endif()
    list(APPEND old_keys "${key}")
    set(previous_key "${key}")
  endforeach()
  list(LENGTH old_keys old_count)
  if(NOT old_count EQUAL 17)
    accuracycoin_candidate_set_error(${out_error} "old-pin protected scoreboard must contain 17 passing rows")
    return()
  endif()

  set(migration_file "${source_dir}/tests/accuracy/migration.tsv")
  file(STRINGS "${migration_file}" migration_lines)
  list(LENGTH migration_lines migration_line_count)
  if(NOT migration_line_count EQUAL 18)
    accuracycoin_candidate_set_error(${out_error} "historical migration mapping must contain a header and 17 rows")
    return()
  endif()
  set(index 0)
  set(migration_old_keys)
  set(migration_new_keys)
  foreach(line IN LISTS migration_lines)
    string(REPLACE "\r" "" line "${line}")
    if(index EQUAL 0)
      set(index 1)
      continue()
    endif()
    accuracycoin_candidate_tab_fields("${line}" 9 fields field_error)
    if(field_error)
      accuracycoin_candidate_set_error(${out_error} "historical migration row is malformed: ${field_error}")
      return()
    endif()
    list(GET fields 0 old_pin)
    list(GET fields 1 old_key)
    list(GET fields 4 new_pin)
    list(GET fields 5 new_key)
    list(GET fields 8 disposition)
    if(NOT old_pin STREQUAL ACCURACYCOIN_OLD_PIN OR NOT new_pin STREQUAL ACCURACYCOIN_PIN OR
       NOT disposition MATCHES "^(unchanged|changed-meaning)$")
      accuracycoin_candidate_set_error(${out_error} "historical migration pins or disposition are malformed")
      return()
    endif()
    list(FIND old_keys "${old_key}" old_index)
    if(old_index LESS 0)
      accuracycoin_candidate_set_error(${out_error} "historical migration old key is not in the old scoreboard: ${old_key}")
      return()
    endif()
    list(FIND scoreboard_keys "${new_key}" new_index)
    if(new_index LESS 0)
      accuracycoin_candidate_set_error(${out_error} "historical migration new key is not in the canonical scoreboard: ${new_key}")
      return()
    endif()
    list(GET scoreboard_rows ${new_index} new_row)
    string(REPLACE "|" ";" new_fields "${new_row}")
    list(GET new_fields 0 new_status)
    if(NOT new_status STREQUAL "pass")
      accuracycoin_candidate_set_error(${out_error} "protected same-pin key is not passing: ${new_key}")
      return()
    endif()
    list(APPEND migration_old_keys "${old_key}")
    list(APPEND migration_new_keys "${new_key}")
  endforeach()
  list(LENGTH migration_old_keys old_mapped)
  list(LENGTH migration_new_keys new_mapped)
  if(NOT old_mapped EQUAL 17 OR NOT new_mapped EQUAL 17)
    accuracycoin_candidate_set_error(${out_error} "historical migration must map 17 protected keys")
    return()
  endif()
  list(SORT migration_old_keys)
  list(SORT migration_new_keys)
  list(REMOVE_DUPLICATES migration_old_keys)
  list(REMOVE_DUPLICATES migration_new_keys)
  list(LENGTH migration_old_keys unique_old)
  list(LENGTH migration_new_keys unique_new)
  if(NOT unique_old EQUAL 17 OR NOT unique_new EQUAL 17)
    accuracycoin_candidate_set_error(${out_error} "historical migration repeats a protected key")
    return()
  endif()
  # The protected guard keys are part of the required union.
  foreach(key IN LISTS ACCURACYCOIN_PROTECTED_GUARD_KEYS)
    if(NOT key IN_LIST protected_keys)
      accuracycoin_candidate_set_error(${out_error} "protected guard key is missing from the union: ${key}")
      return()
    endif()
  endforeach()
endfunction()

function(accuracycoin_candidate_authenticate_history source_dir out_error)
  set(${out_error} "" PARENT_SCOPE)
  get_filename_component(root "${source_dir}" ABSOLUTE)
  foreach(entry IN LISTS ACCURACYCOIN_IMMUTABLE_ARTIFACTS)
    string(REPLACE "|" ";" parts "${entry}")
    list(GET parts 0 relative_path)
    list(GET parts 1 expected_hash)
    set(path "${root}/${relative_path}")
    if(NOT EXISTS "${path}" OR IS_DIRECTORY "${path}" OR IS_SYMLINK "${path}")
      accuracycoin_candidate_set_error(${out_error}
        "immutable historical artifact is missing or not regular: ${relative_path}")
      return()
    endif()
    file(SHA256 "${path}" actual_hash)
    if(NOT actual_hash STREQUAL expected_hash)
      accuracycoin_candidate_set_error(${out_error}
        "immutable historical artifact bytes changed: ${relative_path}")
      return()
    endif()
  endforeach()

  file(READ "${root}/tests/accuracy/input-binding-v1.json" binding_text)
  accuracycoin_candidate_check_binding("${binding_text}" "${root}" binding_error)
  if(binding_error)
    accuracycoin_candidate_set_error(${out_error} "${binding_error}")
    return()
  endif()
  accuracycoin_candidate_check_scoreboard("${root}/tests/accuracy/scoreboard.txt" scoreboard_error)
  if(scoreboard_error)
    accuracycoin_candidate_set_error(${out_error} "${scoreboard_error}")
    return()
  endif()
  accuracycoin_candidate_check_baseline_metadata("${root}" metadata_error)
  if(metadata_error)
    accuracycoin_candidate_set_error(${out_error} "${metadata_error}")
    return()
  endif()
  accuracycoin_candidate_check_migration("${root}" migration_error)
  if(migration_error)
    accuracycoin_candidate_set_error(${out_error} "${migration_error}")
    return()
  endif()
endfunction()

# Qualify one fresh report/metadata pair. The caller supplies the exact
# checkout identity and the freshly computed build-input fingerprint, so the
# same function serves production and the closed controls.
function(accuracycoin_candidate_validate_evidence source_dir report_file metadata_file
    baseline_scoreboard dispositions_file expected_identity
    expected_build_inputs_sha256 expected_build_inputs_count out_error out_delta)
  set(${out_error} "" PARENT_SCOPE)
  set(${out_delta} "" PARENT_SCOPE)
  foreach(path IN ITEMS "${report_file}" "${metadata_file}" "${baseline_scoreboard}")
    if(NOT EXISTS "${path}" OR IS_DIRECTORY "${path}" OR IS_SYMLINK "${path}")
      accuracycoin_candidate_set_error(${out_error} "candidate evidence is missing or not regular: ${path}")
      return()
    endif()
  endforeach()

  file(STRINGS "${metadata_file}" metadata_rows)
  set(meta_keys)
  foreach(row IN LISTS metadata_rows)
    string(REPLACE "\r" "" row "${row}")
    if(row STREQUAL "")
      continue()
    endif()
    if(NOT row MATCHES "^([a-z][a-z0-9_]*)=(.*)$")
      accuracycoin_candidate_set_error(${out_error} "candidate metadata row is malformed: ${row}")
      return()
    endif()
    set(name "${CMAKE_MATCH_1}")
    set(value "${CMAKE_MATCH_2}")
    if(name IN_LIST meta_keys)
      accuracycoin_candidate_set_error(${out_error} "candidate metadata repeats ${name}")
      return()
    endif()
    list(APPEND meta_keys "${name}")
    set("meta_${name}" "${value}")
  endforeach()

  set(required_metadata
    report_schema inventory_schema rom_pin rom_sha256 inventory_sha256 source_revision
    source_dirty mode input_start_policy boot_frame_budget navigation_frame_budget_per_page
    execution_frame_budget total_frame_budget pages_launched pages_start_attributed
    pages_completed scored_total pass fail skip not_run timeout draw attempted_scored_rows
    observed_scored_rows terminal_scored_rows trustworthy_observation infrastructure_verdict
    build_inputs_sha256 build_inputs_count campaign_report_sha256)
  foreach(field IN LISTS required_metadata)
    if(NOT DEFINED meta_${field})
      accuracycoin_candidate_set_error(${out_error} "candidate metadata is missing ${field}")
      return()
    endif()
  endforeach()

  set(expected_values
    "report_schema|1"
    "inventory_schema|1"
    "mode|campaign"
    "rom_pin|${ACCURACYCOIN_PIN}"
    "rom_sha256|${ACCURACYCOIN_ROM_SHA256}"
    "inventory_sha256|${ACCURACYCOIN_INVENTORY_SHA256}"
    "source_dirty|0"
    "boot_frame_budget|32"
    "navigation_frame_budget_per_page|5"
    "execution_frame_budget|1800"
    "total_frame_budget|41503"
    "pages_launched|22"
    "pages_start_attributed|22"
    "pages_completed|22"
    "scored_total|146"
    "draw|5"
    "attempted_scored_rows|146"
    "observed_scored_rows|146"
    "terminal_scored_rows|146"
    "skip|0"
    "not_run|0"
    "timeout|0"
    "trustworthy_observation|1"
    "infrastructure_verdict|complete")
  foreach(item IN LISTS expected_values)
    string(REPLACE "|" ";" parts "${item}")
    list(GET parts 0 name)
    list(GET parts 1 expected)
    if(NOT meta_${name} STREQUAL expected)
      accuracycoin_candidate_set_error(${out_error}
        "candidate metadata ${name} is '${meta_${name}}', expected '${expected}'")
      return()
    endif()
  endforeach()
  if(NOT meta_input_start_policy STREQUAL ACCURACYCOIN_INPUT_START_POLICY)
    accuracycoin_candidate_set_error(${out_error} "candidate navigation/input policy changed")
    return()
  endif()

  if(NOT meta_source_revision MATCHES "^[0-9a-f]+$")
    accuracycoin_candidate_set_error(${out_error} "candidate metadata source revision is malformed")
    return()
  endif()
  string(LENGTH "${meta_source_revision}" prefix_length)
  if(prefix_length LESS 7 OR prefix_length GREATER 40)
    accuracycoin_candidate_set_error(${out_error} "candidate metadata source prefix is ambiguous")
    return()
  endif()
  string(LENGTH "${expected_identity}" identity_length)
  if(NOT identity_length EQUAL 40 OR NOT expected_identity MATCHES "^[0-9a-f]+$")
    accuracycoin_candidate_set_error(${out_error} "full checkout identity is not a 40-hex commit")
    return()
  endif()
  string(SUBSTRING "${expected_identity}" 0 ${prefix_length} identity_prefix)
  if(NOT meta_source_revision STREQUAL identity_prefix)
    accuracycoin_candidate_set_error(${out_error}
      "candidate metadata source prefix does not match the exact checkout identity")
    return()
  endif()

  if(NOT meta_build_inputs_sha256 STREQUAL expected_build_inputs_sha256 OR
     NOT meta_build_inputs_count STREQUAL expected_build_inputs_count)
    accuracycoin_candidate_set_error(${out_error}
      "candidate metadata does not bind the actual build inputs")
    return()
  endif()
  file(SHA256 "${report_file}" actual_report_sha256)
  if(NOT meta_campaign_report_sha256 STREQUAL actual_report_sha256)
    accuracycoin_candidate_set_error(${out_error}
      "candidate metadata does not bind the actual report bytes")
    return()
  endif()

  foreach(field IN ITEMS scored_total pass fail skip not_run timeout draw attempted_scored_rows
      observed_scored_rows terminal_scored_rows pages_launched pages_start_attributed
      pages_completed boot_frame_budget navigation_frame_budget_per_page execution_frame_budget
      total_frame_budget)
    if(NOT meta_${field} MATCHES "^[0-9]+$")
      accuracycoin_candidate_set_error(${out_error} "candidate metadata ${field} is not numeric")
      return()
    endif()
  endforeach()
  math(EXPR classified "${meta_pass}+${meta_fail}+${meta_skip}+${meta_not_run}+${meta_timeout}")
  if(NOT classified EQUAL 146)
    accuracycoin_candidate_set_error(${out_error} "candidate status totals do not sum to 146")
    return()
  endif()

  file(STRINGS "${report_file}" report_lines)
  string(ASCII 9 tab)
  set(expected_header "key${tab}page${tab}row${tab}kind${tab}status${tab}observed${tab}raw${tab}frames${tab}cause${tab}attempt_id")
  set(header_seen FALSE)
  set(report_keys)
  set(report_pages)
  set(scored_keys)
  set(scored_rows)
  set(draw_count 0)
  set(report_pass 0)
  set(report_fail 0)
  set(report_skip 0)
  set(report_not_run 0)
  set(report_timeout 0)
  foreach(line IN LISTS report_lines)
    string(REPLACE "\r" "" line "${line}")
    if(line STREQUAL "")
      continue()
    endif()
    if(line STREQUAL expected_header)
      set(header_seen TRUE)
      continue()
    endif()
    string(REPLACE "${tab}" ";" fields "${line}")
    list(LENGTH fields field_count)
    if(NOT field_count EQUAL 10)
      accuracycoin_candidate_set_error(${out_error} "candidate report row is malformed: ${line}")
      return()
    endif()
    list(GET fields 0 key)
    list(GET fields 1 page)
    list(GET fields 2 row)
    list(GET fields 3 kind)
    list(GET fields 4 status)
    list(GET fields 5 observed)
    list(GET fields 6 raw)
    list(GET fields 7 frames)
    list(GET fields 9 attempt_id)
    if(NOT key MATCHES "^accuracycoin/")
      accuracycoin_candidate_set_error(${out_error} "candidate report key is malformed: ${key}")
      return()
    endif()
    if(key IN_LIST report_keys)
      accuracycoin_candidate_set_error(${out_error} "candidate report repeats a row: ${key}")
      return()
    endif()
    list(APPEND report_keys "${key}")
    if(NOT page MATCHES "^[0-9]+$")
      accuracycoin_candidate_set_error(${out_error} "candidate report page is malformed for ${key}")
      return()
    endif()
    if(page LESS 1 OR page GREATER 22)
      accuracycoin_candidate_set_error(${out_error} "candidate report page is out of range for ${key}")
      return()
    endif()
    list(APPEND report_pages "${page}")
    if(kind STREQUAL "draw")
      if(NOT status STREQUAL "draw")
        accuracycoin_candidate_set_error(${out_error} "DRAW inventory row entered the scored status protocol")
        return()
      endif()
      math(EXPR draw_count "${draw_count} + 1")
      continue()
    elseif(NOT kind STREQUAL "test")
      accuracycoin_candidate_set_error(${out_error} "candidate report has an unknown row kind: ${kind}")
      return()
    endif()
    if(NOT observed STREQUAL "1" OR attempt_id STREQUAL "")
      accuracycoin_candidate_set_error(${out_error} "scored row lacks attempted raw provenance: ${key}")
      return()
    endif()
    set(valid_statuses pass fail skip not-run timeout)
    if(NOT status IN_LIST valid_statuses)
      accuracycoin_candidate_set_error(${out_error} "candidate report has an unknown status: ${status}")
      return()
    endif()
    if(status STREQUAL "timeout")
      accuracycoin_candidate_set_error(${out_error} "scored row timed out: ${key}")
      return()
    endif()
    if(NOT raw MATCHES "^0x[0-9a-f][0-9a-f]$")
      accuracycoin_candidate_set_error(${out_error} "scored row raw value is malformed: ${key}")
      return()
    endif()
    if(NOT frames MATCHES "^[1-9][0-9]*$")
      accuracycoin_candidate_set_error(${out_error} "scored row frame count is malformed: ${key}")
      return()
    endif()
    if(status STREQUAL "pass")
      math(EXPR report_pass "${report_pass} + 1")
    elseif(status STREQUAL "fail")
      math(EXPR report_fail "${report_fail} + 1")
    elseif(status STREQUAL "skip")
      math(EXPR report_skip "${report_skip} + 1")
    elseif(status STREQUAL "not-run")
      math(EXPR report_not_run "${report_not_run} + 1")
    endif()
    list(APPEND scored_keys "${key}")
    list(APPEND scored_rows "${key}|${status}|${raw}|${frames}")
  endforeach()
  if(NOT header_seen)
    accuracycoin_candidate_set_error(${out_error} "candidate report header is missing")
    return()
  endif()
  list(LENGTH scored_keys scored_count)
  if(NOT scored_count EQUAL 146 OR NOT draw_count EQUAL 5)
    accuracycoin_candidate_set_error(${out_error}
      "candidate report coverage is ${scored_count} scored/${draw_count} DRAW")
    return()
  endif()
  foreach(page RANGE 1 22)
    if(NOT page IN_LIST report_pages)
      accuracycoin_candidate_set_error(${out_error} "candidate report does not attribute page ${page}")
      return()
    endif()
  endforeach()
  if(NOT meta_pass EQUAL report_pass OR NOT meta_fail EQUAL report_fail OR
     NOT meta_skip EQUAL report_skip OR NOT meta_not_run EQUAL report_not_run OR
     NOT meta_timeout EQUAL report_timeout)
    accuracycoin_candidate_set_error(${out_error} "candidate metadata counts do not match the report")
    return()
  endif()

  accuracycoin_candidate_parse_scoreboard("${baseline_scoreboard}" baseline_keys baseline_rows baseline_error)
  if(baseline_error)
    accuracycoin_candidate_set_error(${out_error} "${baseline_error}")
    return()
  endif()
  foreach(key IN LISTS scored_keys)
    if(NOT key IN_LIST baseline_keys)
      accuracycoin_candidate_set_error(${out_error}
        "scored report row is not in the canonical baseline: ${key}")
      return()
    endif()
  endforeach()

  foreach(target IN LISTS ACCURACYCOIN_TARGET_KEYS)
    list(FIND scored_keys "${target}" index)
    if(index LESS 0)
      accuracycoin_candidate_set_error(${out_error} "candidate report is missing a target row: ${target}")
      return()
    endif()
    list(GET scored_rows ${index} entry)
    string(REPLACE "|" ";" parts "${entry}")
    list(GET parts 1 status)
    if(NOT status STREQUAL "pass")
      accuracycoin_candidate_set_error(${out_error} "candidate target did not pass: ${target}")
      return()
    endif()
  endforeach()

  accuracycoin_candidate_protected_keys("${source_dir}" protected_keys protected_error)
  if(protected_error)
    accuracycoin_candidate_set_error(${out_error} "${protected_error}")
    return()
  endif()
  foreach(key IN LISTS protected_keys)
    list(FIND scored_keys "${key}" index)
    if(index LESS 0)
      accuracycoin_candidate_set_error(${out_error} "candidate report is missing a protected row: ${key}")
      return()
    endif()
    list(GET scored_rows ${index} entry)
    string(REPLACE "|" ";" parts "${entry}")
    list(GET parts 1 status)
    if(NOT status STREQUAL "pass")
      accuracycoin_candidate_set_error(${out_error} "protected same-pin key lost its PASS: ${key}")
      return()
    endif()
  endforeach()

  set(dispositions)
  if(NOT dispositions_file STREQUAL "" AND EXISTS "${dispositions_file}")
    file(STRINGS "${dispositions_file}" disposition_lines)
    foreach(line IN LISTS disposition_lines)
      string(REPLACE "\r" "" line "${line}")
      if(line STREQUAL "")
        continue()
      endif()
      string(REPLACE "${tab}" ";" fields "${line}")
      list(LENGTH fields field_count)
      if(NOT field_count EQUAL 2)
        accuracycoin_candidate_set_error(${out_error} "candidate disposition row is malformed: ${line}")
        return()
      endif()
      list(GET fields 0 disposition_key)
      list(GET fields 1 disposition_value)
      if(disposition_key STREQUAL "" OR disposition_value STREQUAL "")
        accuracycoin_candidate_set_error(${out_error} "candidate disposition row is empty")
        return()
      endif()
      if(disposition_key IN_LIST dispositions)
        accuracycoin_candidate_set_error(${out_error} "candidate disposition repeats ${disposition_key}")
        return()
      endif()
      list(APPEND dispositions "${disposition_key}")
    endforeach()
  endif()

  set(delta "")
  foreach(entry IN LISTS scored_rows)
    string(REPLACE "|" ";" parts "${entry}")
    list(GET parts 0 key)
    list(GET parts 1 status)
    list(GET parts 2 raw)
    list(GET parts 3 frames)
    if(key IN_LIST ACCURACYCOIN_TARGET_KEYS)
      continue()
    endif()
    list(FIND baseline_keys "${key}" baseline_index)
    list(GET baseline_rows ${baseline_index} baseline_entry)
    string(REPLACE "|" ";" baseline_parts "${baseline_entry}")
    list(GET baseline_parts 0 baseline_status)
    list(GET baseline_parts 1 baseline_raw)
    list(GET baseline_parts 2 baseline_frames)
    if(NOT status STREQUAL baseline_status OR NOT raw STREQUAL baseline_raw OR
       NOT frames STREQUAL baseline_frames)
      string(APPEND delta
        "${key}\t${baseline_status}/${baseline_raw}/${baseline_frames}\t${status}/${raw}/${frames}\n")
      if(NOT key IN_LIST dispositions)
        accuracycoin_candidate_set_error(${out_error}
          "non-target row change lacks an explicit disposition: ${key}")
        return()
      endif()
    endif()
  endforeach()
  set(${out_delta} "${delta}" PARENT_SCOPE)
endfunction()

# tests/accuracy/protected-pass.txt records every passing scored row as key,
# tab, result byte. These two checks stay outside validate_evidence because its
# controls build synthetic reports that the recorded list does not describe.
function(accuracycoin_candidate_parse_protected_list list_file scoreboard_file
    out_keys out_bytes out_error)
  set(${out_keys} "" PARENT_SCOPE)
  set(${out_bytes} "" PARENT_SCOPE)
  set(${out_error} "" PARENT_SCOPE)
  if(NOT EXISTS "${list_file}" OR IS_DIRECTORY "${list_file}" OR IS_SYMLINK "${list_file}")
    accuracycoin_candidate_set_error(${out_error} "protected list is missing or not a regular file")
    return()
  endif()
  # An empty scoreboard_file skips the known-key check. Main's copy is read that
  # way, so a key renamed or retired here still reaches the removal check.
  if(NOT scoreboard_file STREQUAL "")
    accuracycoin_candidate_parse_scoreboard("${scoreboard_file}" known_keys known_rows known_error)
    if(known_error)
      accuracycoin_candidate_set_error(${out_error} "${known_error}")
      return()
    endif()
  endif()
  file(STRINGS "${list_file}" lines)
  string(ASCII 9 tab)
  set(keys)
  set(bytes)
  set(previous_key "")
  foreach(line IN LISTS lines)
    string(REPLACE "\r" "" line "${line}")
    if(line STREQUAL "")
      continue()
    endif()
    if(NOT line MATCHES "^([^${tab}]+)${tab}(0x[0-9a-f][0-9a-f])$")
      accuracycoin_candidate_set_error(${out_error} "protected list row is malformed: ${line}")
      return()
    endif()
    set(key "${CMAKE_MATCH_1}")
    set(byte "${CMAKE_MATCH_2}")
    if(NOT previous_key STREQUAL "" AND NOT previous_key STRLESS key)
      accuracycoin_candidate_set_error(${out_error}
        "protected list keys are not strictly ascending: ${key}")
      return()
    endif()
    if(NOT scoreboard_file STREQUAL "" AND NOT key IN_LIST known_keys)
      accuracycoin_candidate_set_error(${out_error} "protected list names an unknown key: ${key}")
      return()
    endif()
    list(APPEND keys "${key}")
    list(APPEND bytes "${byte}")
    set(previous_key "${key}")
  endforeach()
  if(previous_key STREQUAL "")
    accuracycoin_candidate_set_error(${out_error} "protected list is empty")
    return()
  endif()
  set(${out_keys} "${keys}" PARENT_SCOPE)
  set(${out_bytes} "${bytes}" PARENT_SCOPE)
endfunction()

# The list and the report's passing scored rows must be equal, byte for byte.
function(accuracycoin_candidate_check_protected_results report_file list_keys list_bytes out_error)
  set(${out_error} "" PARENT_SCOPE)
  file(STRINGS "${report_file}" lines)
  string(ASCII 9 tab)
  set(passed_keys)
  set(passed_bytes)
  foreach(line IN LISTS lines)
    string(REPLACE "\r" "" line "${line}")
    string(REPLACE "${tab}" ";" fields "${line}")
    list(LENGTH fields field_count)
    if(NOT field_count EQUAL 10)
      continue()
    endif()
    list(GET fields 0 key)
    list(GET fields 3 kind)
    list(GET fields 4 status)
    list(GET fields 6 raw)
    if(kind STREQUAL "test" AND status STREQUAL "pass")
      list(APPEND passed_keys "${key}")
      list(APPEND passed_bytes "${raw}")
    endif()
  endforeach()

  set(index 0)
  foreach(key IN LISTS list_keys)
    list(GET list_bytes ${index} expected)
    math(EXPR index "${index} + 1")
    list(FIND passed_keys "${key}" passed_index)
    if(passed_index LESS 0)
      accuracycoin_candidate_set_error(${out_error} "protected row lost its PASS: '${key}'")
      return()
    endif()
    list(GET passed_bytes ${passed_index} actual)
    if(NOT actual STREQUAL expected)
      accuracycoin_candidate_set_error(${out_error}
        "protected row changed result code: '${key}' expected ${expected}, actual ${actual}")
      return()
    endif()
  endforeach()

  set(index 0)
  foreach(key IN LISTS passed_keys)
    list(GET passed_bytes ${index} actual)
    math(EXPR index "${index} + 1")
    if(NOT key IN_LIST list_keys)
      accuracycoin_candidate_set_error(${out_error}
        "passing row is not recorded in the protected list: '${key}' ${actual}")
      return()
    endif()
  endforeach()
endfunction()

# Compare the change's protected list with main's copy. A row main has may only
# be dropped, or change its result byte, when removed_file records key, main's
# byte and a reason, tab-separated.
function(accuracycoin_candidate_check_against_main main_list_file list_keys
    list_bytes removed_file out_error)
  set(${out_error} "" PARENT_SCOPE)
  if(NOT EXISTS "${removed_file}" OR IS_DIRECTORY "${removed_file}" OR IS_SYMLINK "${removed_file}")
    accuracycoin_candidate_set_error(${out_error}
      "protected removal file is missing or not a regular file")
    return()
  endif()
  string(ASCII 9 tab)
  # A reason is free text. Replace what CMake's list splitting would act on, so
  # one reason cannot swallow the records after it.
  file(READ "${removed_file}" content)
  string(REPLACE "\r" "" content "${content}")
  string(REPLACE "\\" "/" content "${content}")
  string(REPLACE ";" "," content "${content}")
  string(REPLACE "[" "(" content "${content}")
  string(REPLACE "]" ")" content "${content}")
  string(REPLACE "\n" ";" lines "${content}")
  set(records)
  foreach(line IN LISTS lines)
    if(line STREQUAL "" OR line MATCHES "^#")
      continue()
    endif()
    if(NOT line MATCHES "^([^${tab}]+)${tab}(0x[0-9a-f][0-9a-f])${tab}(.*)$")
      accuracycoin_candidate_set_error(${out_error} "protected removal row is malformed: ${line}")
      return()
    endif()
    set(key "${CMAKE_MATCH_1}")
    set(byte "${CMAKE_MATCH_2}")
    string(STRIP "${CMAKE_MATCH_3}" reason)
    if(reason STREQUAL "")
      accuracycoin_candidate_set_error(${out_error} "protected removal record has no reason: ${key}")
      return()
    endif()
    # A record for a row the change still lists would pass here and leave main
    # failing after the merge.
    list(FIND list_keys "${key}" index)
    if(index GREATER_EQUAL 0)
      list(GET list_bytes ${index} listed)
      if(listed STREQUAL byte)
        accuracycoin_candidate_set_error(${out_error}
          "protected removal record contradicts the protected list, delete the record: '${key}' ${byte}")
        return()
      endif()
    endif()
    list(APPEND records "${key}${tab}${byte}")
  endforeach()

  accuracycoin_candidate_parse_protected_list("${main_list_file}" "" main_keys main_bytes main_error)
  if(main_error)
    accuracycoin_candidate_set_error(${out_error} "main's protected list: ${main_error}")
    return()
  endif()
  set(advice "update the branch from main, or record key, tab, old byte, tab, reason in tests/accuracy/protected-removed.txt")
  set(main_index 0)
  foreach(key IN LISTS main_keys)
    list(GET main_bytes ${main_index} byte)
    math(EXPR main_index "${main_index} + 1")
    list(FIND list_keys "${key}" index)
    set(listed "")
    if(index GREATER_EQUAL 0)
      list(GET list_bytes ${index} listed)
    endif()
    if(listed STREQUAL byte OR "${key}${tab}${byte}" IN_LIST records)
      continue()
    endif()
    if(listed STREQUAL "")
      accuracycoin_candidate_set_error(${out_error}
        "main's protected row is missing: '${key}' ${byte}; ${advice}")
    else()
      accuracycoin_candidate_set_error(${out_error}
        "main's protected row changed result code: '${key}' main ${byte}, here ${listed}; ${advice}")
    endif()
    return()
  endforeach()
endfunction()

# Production entry used by the registered accuracycoin.activation test.
function(accuracycoin_candidate_entry)
  foreach(required IN ITEMS SOURCE_DIR RUNNER CONFORMANCE NEW_ROM OLD_ROM SCOREBOARD
      BASELINE_METADATA OLD_SCOREBOARD MIGRATION FULL_ENABLED FULL_REPORT PROTECTED_LIST
      REMOVED_LIST)
    if(NOT DEFINED ${required})
      message(FATAL_ERROR "AccuracyCoin candidate activation needs ${required}")
    endif()
  endforeach()

  # CI requires this marker, so a stale one must never survive into this run.
  get_filename_component(full_dir "${FULL_REPORT}" DIRECTORY)
  set(protected_marker "${full_dir}/protected-pass.ok")
  file(REMOVE "${protected_marker}")

  accuracycoin_candidate_authenticate_history("${SOURCE_DIR}" history_error)
  if(history_error)
    message(FATAL_ERROR "AccuracyCoin historical evidence failed: ${history_error}")
  endif()

  foreach(path IN ITEMS "${NEW_ROM}" "${OLD_ROM}" "${SCOREBOARD}" "${BASELINE_METADATA}"
      "${OLD_SCOREBOARD}" "${MIGRATION}")
    if(NOT EXISTS "${path}" OR IS_DIRECTORY "${path}")
      message(FATAL_ERROR "AccuracyCoin activation input is missing: ${path}")
    endif()
  endforeach()

  # The registered CTest caller always supplies the parser binary. The closed
  # caller-shape control omits it and relies on the authenticated scoreboard and
  # migration evidence instead.
  if(DEFINED CONFORMANCE AND NOT CONFORMANCE STREQUAL "" AND EXISTS "${CONFORMANCE}")
    execute_process(COMMAND "${CONFORMANCE}" inventory "${NEW_ROM}" "${OLD_ROM}"
      RESULT_VARIABLE inventory_result OUTPUT_VARIABLE inventory_output ERROR_VARIABLE inventory_error)
    if(NOT "${inventory_result}" STREQUAL "0")
      message(FATAL_ERROR "parser-derived old/new inventories disagree: ${inventory_error}${inventory_output}")
    endif()
    execute_process(COMMAND "${CONFORMANCE}" migration "${MIGRATION}" "${OLD_SCOREBOARD}"
      RESULT_VARIABLE migration_result OUTPUT_VARIABLE migration_output ERROR_VARIABLE migration_error)
    if(NOT "${migration_result}" STREQUAL "0")
      message(FATAL_ERROR "old protected coverage or migration endpoints disagree: ${migration_error}${migration_output}")
    endif()
  endif()

  accuracycoin_candidate_parse_protected_list("${PROTECTED_LIST}" "${SCOREBOARD}"
    protected_list_keys protected_list_bytes protected_list_error)
  if(protected_list_error)
    message(FATAL_ERROR "AccuracyCoin protected-pass list failed: ${protected_list_error}")
  endif()

  # Compared in every lane, full campaign or not. A push or scheduled run tests a
  # commit already on main: main would be compared with itself, and an older
  # commit would fail for rows main has gained since.
  set(event "$ENV{GITHUB_EVENT_NAME}")
  set(revision "$ENV{NESTURBATOR_SCOREBOARD_BASELINE_REVISION}")
  if(revision STREQUAL "")
    set(ci "$ENV{CI}")
    if(NOT ci STREQUAL "" AND NOT ci STREQUAL "0" AND NOT ci STREQUAL "false")
      message(FATAL_ERROR
        "AccuracyCoin comparison with main failed: CI needs NESTURBATOR_SCOREBOARD_BASELINE_REVISION")
    endif()
    message(STATUS
      "AccuracyCoin comparison with main skipped: NESTURBATOR_SCOREBOARD_BASELINE_REVISION is not set")
  elseif(event STREQUAL "push" OR event STREQUAL "schedule")
    message(STATUS
      "AccuracyCoin comparison with main skipped: a ${event} run tests a commit already on main")
  else()
    string(LENGTH "${revision}" revision_length)
    if(NOT revision_length EQUAL 40 OR NOT revision MATCHES "^[0-9a-f]+$")
      message(FATAL_ERROR
        "AccuracyCoin comparison with main failed: revision is not a full commit id: ${revision}")
    endif()
    file(MAKE_DIRECTORY "${full_dir}")
    set(main_list "${full_dir}/main-protected-pass.txt")
    execute_process(
      COMMAND git -C "${SOURCE_DIR}" show "${revision}:tests/accuracy/protected-pass.txt"
      RESULT_VARIABLE show_result OUTPUT_FILE "${main_list}" ERROR_VARIABLE show_error)
    if(NOT show_result STREQUAL "0")
      message(FATAL_ERROR
        "AccuracyCoin comparison with main failed: cannot read main's protected list at ${revision}: ${show_error}")
    endif()
    accuracycoin_candidate_check_against_main("${main_list}" "${protected_list_keys}"
      "${protected_list_bytes}" "${REMOVED_LIST}" against_main_error)
    if(against_main_error)
      message(FATAL_ERROR "AccuracyCoin comparison with main failed: ${against_main_error}")
    endif()
    message(STATUS "AccuracyCoin protected list checked against main at ${revision}")
  endif()

  accuracycoin_compute_input_fingerprint("${SOURCE_DIR}" fresh_build_inputs_sha256 fresh_build_inputs_count)

  if(FULL_ENABLED)
    if(NOT EXISTS "${FULL_REPORT}" OR IS_DIRECTORY "${FULL_REPORT}")
      message(FATAL_ERROR "full-enabled accuracycoin.campaign did not retain report.tsv")
    endif()
    set(full_metadata "${full_dir}/metadata.txt")

    execute_process(COMMAND git -C "${SOURCE_DIR}" rev-parse HEAD
      RESULT_VARIABLE identity_result OUTPUT_VARIABLE full_identity
      ERROR_VARIABLE identity_error OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT identity_result EQUAL 0 OR NOT full_identity MATCHES "^[0-9a-f]+$")
      message(FATAL_ERROR "cannot establish the exact checkout identity: ${identity_error}")
    endif()
    execute_process(COMMAND git -C "${SOURCE_DIR}" status --porcelain
      RESULT_VARIABLE status_result OUTPUT_VARIABLE status_output
      ERROR_VARIABLE status_error OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT status_result EQUAL 0)
      message(FATAL_ERROR "cannot establish the candidate checkout status: ${status_error}")
    endif()
    if(NOT status_output STREQUAL "")
      message(FATAL_ERROR "candidate checkout is not clean; full qualification needs an exact clean identity")
    endif()
    if(DEFINED CANDIDATE_IDENTITY AND NOT CANDIDATE_IDENTITY STREQUAL "" AND
       NOT CANDIDATE_IDENTITY STREQUAL full_identity)
      message(FATAL_ERROR "supplied candidate identity does not match the checkout")
    endif()

    set(dispositions_file "")
    if(DEFINED CANDIDATE_DISPOSITIONS AND NOT CANDIDATE_DISPOSITIONS STREQUAL "")
      set(dispositions_file "${CANDIDATE_DISPOSITIONS}")
    endif()
    accuracycoin_candidate_validate_evidence("${SOURCE_DIR}" "${FULL_REPORT}" "${full_metadata}"
      "${SCOREBOARD}" "${dispositions_file}" "${full_identity}"
      "${fresh_build_inputs_sha256}" "${fresh_build_inputs_count}" evidence_error delta_table)
    if(evidence_error)
      message(FATAL_ERROR "AccuracyCoin candidate report failed qualification: ${evidence_error}")
    endif()
    if(NOT delta_table STREQUAL "")
      message(STATUS "AccuracyCoin dispositioned non-target deltas:\n${delta_table}")
    endif()
    accuracycoin_candidate_check_protected_results("${FULL_REPORT}" "${protected_list_keys}"
      "${protected_list_bytes}" protected_result_error)
    if(protected_result_error)
      message(FATAL_ERROR "AccuracyCoin protected-pass check failed: ${protected_result_error}")
    endif()
    file(SHA256 "${PROTECTED_LIST}" protected_list_sha256)
    file(WRITE "${protected_marker}"
      "identity=${full_identity}\nprotected_list_sha256=${protected_list_sha256}\n")
    message(STATUS
      "AccuracyCoin candidate PASS: exact-source 146-row report, the target union, protected union, identity=${full_identity}")
  else()
    # Development/sanitizer lanes authenticate history and the current build
    # inputs, but must not claim full campaign qualification.
    message(STATUS
      "AccuracyCoin candidate history authenticated; full campaign not requested (no qualification claimed)")
  endif()
endfunction()

if(CMAKE_SCRIPT_MODE_FILE AND CMAKE_CURRENT_LIST_FILE STREQUAL CMAKE_SCRIPT_MODE_FILE)
  accuracycoin_candidate_entry()
endif()
