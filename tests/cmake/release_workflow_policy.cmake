cmake_minimum_required(VERSION 3.25)

# The release path's preflight, fail-closed rollup, and (from Task 2) the
# secret-free recovery entry. Inputs: ROOT, JQ, WORK (a scratch directory).
#
# This file checks .github/workflows/release.yml in this commit and grows to
# cover .github/workflows/release-recovery.yml in the next commit. Every check
# is exact: a weakened guard, a reordered job or a widened skip must fail.

foreach(var ROOT JQ WORK)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "release_workflow_policy: ${var} is not set")
  endif()
endforeach()

# Comment-stripping and job-slicing helpers copied from
# tests/cmake/ci_release_push_policy.cmake: a -P script cannot import another
# script's functions without executing its body.
function(strip_yaml_comments text out)
  string(REPLACE "\r\n" "\n" text "${text}")
  set(clean "")
  set(rest "${text}")
  while(NOT rest STREQUAL "")
    string(FIND "${rest}" "\n" newline_position)
    if(newline_position LESS 0)
      set(line "${rest}")
      set(rest "")
      set(has_newline FALSE)
    else()
      string(SUBSTRING "${rest}" 0 ${newline_position} line)
      math(EXPR next_position "${newline_position} + 1")
      string(SUBSTRING "${rest}" ${next_position} -1 rest)
      set(has_newline TRUE)
    endif()
    string(FIND "${line}" "#" hash_position)
    if(hash_position EQUAL 0)
      set(line "")
    elseif(hash_position GREATER 0)
      math(EXPR before_hash "${hash_position} - 1")
      string(SUBSTRING "${line}" ${before_hash} 1 before_hash_char)
      if(before_hash_char MATCHES "[ \t]")
        string(SUBSTRING "${line}" 0 ${hash_position} line)
      endif()
    endif()
    string(APPEND clean "${line}")
    if(has_newline)
      string(APPEND clean "\n")
    endif()
  endwhile()
  set(${out} "${clean}" PARENT_SCOPE)
endfunction()

function(extract_jobs workflow prefix out_names)
  string(FIND "${workflow}" "\njobs:\n" jobs_marker)
  if(jobs_marker LESS 0)
    set(${out_names} "" PARENT_SCOPE)
    return()
  endif()
  math(EXPR jobs_start "${jobs_marker} + 7")
  string(SUBSTRING "${workflow}" ${jobs_start} -1 jobs_text)
  set(jobs_text "\n${jobs_text}")
  string(REGEX MATCHALL "\n  [A-Za-z0-9_-]+:\n" headers "${jobs_text}")
  set(names "")
  foreach(header IN LISTS headers)
    string(REGEX REPLACE "^\n  |:\n$" "" id "${header}")
    string(FIND "${jobs_text}" "${header}" header_position)
    string(LENGTH "${header}" header_length)
    math(EXPR body_position "${header_position} + ${header_length}")
    string(SUBSTRING "${jobs_text}" ${body_position} -1 tail)
    string(REGEX MATCH "\n  [A-Za-z0-9_-]+:\n" next_header "${tail}")
    if(next_header STREQUAL "")
      set(job_text "\n${tail}")
    else()
      string(FIND "${tail}" "${next_header}" next_position)
      string(SUBSTRING "${tail}" 0 ${next_position} job_text)
      set(job_text "\n${job_text}")
    endif()
    list(APPEND names "${id}")
    set("${prefix}_${id}" "${job_text}" PARENT_SCOPE)
  endforeach()
  set(${out_names} "${names}" PARENT_SCOPE)
endfunction()

function(require_fragment text fragment label out_error)
  string(FIND "${text}" "${fragment}" position)
  if(position LESS 0)
    set(${out_error} "${label}: missing required live contract '${fragment}'\n" PARENT_SCOPE)
  else()
    set(${out_error} "" PARENT_SCOPE)
  endif()
endfunction()

# The two-space job header spans: start at the newline before the header and
# end at the newline before the next header.
function(job_span workflow job out_start out_end)
  string(FIND "${workflow}" "\n  ${job}:\n" start)
  if(start LESS 0)
    set(${out_start} -1 PARENT_SCOPE)
    set(${out_end} -1 PARENT_SCOPE)
    return()
  endif()
  math(EXPR body "${start} + 1")
  string(SUBSTRING "${workflow}" ${body} -1 tail)
  string(REGEX MATCH "\n  [A-Za-z0-9_-]+:\n" next_header "${tail}")
  if(next_header STREQUAL "")
    string(LENGTH "${workflow}" end)
  else()
    string(FIND "${tail}" "${next_header}" next_position)
    math(EXPR end "${body} + ${next_position}")
  endif()
  set(${out_start} "${start}" PARENT_SCOPE)
  set(${out_end} "${end}" PARENT_SCOPE)
endfunction()

# Move one job block to sit after another, for the ordering self-test.
function(move_job workflow from_job after_job out)
  job_span("${workflow}" "${from_job}" from_start from_end)
  if(from_start LESS 0 OR from_end LESS 0)
    message(FATAL_ERROR "release_workflow_policy self-test: cannot find ${from_job} to move")
  endif()
  math(EXPR from_length "${from_end} - ${from_start}")
  string(SUBSTRING "${workflow}" ${from_start} ${from_length} block)
  string(SUBSTRING "${workflow}" 0 ${from_start} head)
  string(SUBSTRING "${workflow}" ${from_end} -1 tail_after)
  set(reduced "${head}${tail_after}")
  job_span("${reduced}" "${after_job}" after_start after_end)
  if(after_start LESS 0 OR after_end LESS 0)
    message(FATAL_ERROR "release_workflow_policy self-test: cannot find ${after_job} to insert after")
  endif()
  string(SUBSTRING "${reduced}" 0 ${after_end} before)
  string(SUBSTRING "${reduced}" ${after_end} -1 after)
  set(${out} "${before}${block}${after}" PARENT_SCOPE)
endfunction()

# Canonical release.yml lines. Edit together with the workflow; the checks are
# exact so any reformatting or extra condition fails on purpose.
set(PREFLIGHT_NEEDS [=[    needs: release-please]=])
set(PREFLIGHT_OUTPUT [=[      release_created: ${{ steps.gate.outputs.release_created }}]=])
set(CI_GATE [=[    needs: [release-please, preflight]
    if: needs.preflight.outputs.release_created == 'true']=])
set(PUBLISH_GATE [=[    needs: [release-please, preflight, ci]
    if: needs.preflight.outputs.release_created == 'true']=])
set(ROLLUP_IF [=[    if: always()]=])
set(ROLLUP_NEEDS [=[    needs: [release-please, preflight, ci, publish]]=])
set(ROLLUP_PERMISSIONS [=[    permissions: {}]=])
set(ROLLUP_PROGRAM [=[to_entries | all(.value.result == "success" or (.value.result == "skipped" and $release_created != "true" and (.key | IN("ci", "publish"))))]=])
set(ROLLUP_RUN [=[        run: echo "$NEEDS" | jq -e --arg release_created "$RELEASE_CREATED" 'to_entries | all(.value.result == "success" or (.value.result == "skipped" and $release_created != "true" and (.key | IN("ci", "publish"))))']=])

set(rollup_jobs release-please preflight ci publish)

function(rollup_needs_json out)
  set(json "{")
  set(first TRUE)
  foreach(n IN LISTS rollup_jobs)
    set(result success)
    foreach(ov IN LISTS ARGN)
      if(ov MATCHES "^${n}=(.*)$")
        set(result "${CMAKE_MATCH_1}")
      endif()
    endforeach()
    if(NOT first)
      string(APPEND json ",")
    endif()
    if(result STREQUAL "null")
      string(APPEND json "\"${n}\":{\"result\":null}")
    else()
      string(APPEND json "\"${n}\":{\"result\":\"${result}\"}")
    endif()
    set(first FALSE)
  endforeach()
  string(APPEND json "}")
  set(${out} "${json}" PARENT_SCOPE)
endfunction()

# A macro, not a function, so a failed case appends to the caller's `errors`
# and a mutation is reported instead of aborting the whole self-test.
macro(run_rollup_case name program json release_created want_zero)
  file(WRITE "${WORK}/needs.json" "${json}")
  execute_process(
    COMMAND "${JQ}" -e --arg release_created "${release_created}" "${program}"
    INPUT_FILE "${WORK}/needs.json"
    RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
  if(${want_zero} AND NOT rc EQUAL 0)
    string(APPEND errors "release-rollup-case: ${name}: expected exit 0, got ${rc}\n")
  endif()
  if(NOT ${want_zero} AND rc EQUAL 0)
    string(APPEND errors "release-rollup-case: ${name}: expected a failure, got exit 0\n")
  endif()
endmacro()

function(check_release workflow out_errors)
  set(errors "")
  strip_yaml_comments("${workflow}" clean)
  extract_jobs("${clean}" rel rel_jobs)

  foreach(job IN ITEMS preflight ci publish release-required)
    if(NOT job IN_LIST rel_jobs)
      string(APPEND errors "release-jobs: missing ${job} job\n")
    endif()
  endforeach()

  # preflight must run before the matrix, publication and the rollup.
  set(previous_position -1)
  foreach(job IN ITEMS preflight ci publish release-required)
    string(FIND "${clean}" "\n  ${job}:\n" position)
    if(position LESS 0)
      string(APPEND errors "release-order: cannot find ${job}\n")
    elseif(position LESS previous_position)
      string(APPEND errors "release-order: ${job} must follow the previous job\n")
    endif()
    set(previous_position "${position}")
  endforeach()

  require_fragment("${rel_preflight}" "${PREFLIGHT_NEEDS}" "release-preflight-needs" missing)
  string(APPEND errors "${missing}")
  if(rel_preflight MATCHES "\n    if:")
    string(APPEND errors "release-preflight-if: preflight must always run and report a decision\n")
  endif()
  require_fragment("${rel_preflight}" "${PREFLIGHT_OUTPUT}" "release-preflight-output" missing)
  string(APPEND errors "${missing}")

  require_fragment("${rel_ci}" "${CI_GATE}" "release-ci-gate" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rel_publish}" "${PUBLISH_GATE}" "release-publish-gate" missing)
  string(APPEND errors "${missing}")

  require_fragment("${rel_release-required}" "${ROLLUP_IF}" "release-rollup-if" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rel_release-required}" "${ROLLUP_NEEDS}" "release-rollup-needs" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rel_release-required}" "${ROLLUP_PERMISSIONS}" "release-rollup-permissions" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rel_release-required}" "${ROLLUP_RUN}" "release-rollup-run" missing)
  string(APPEND errors "${missing}")

  # The program the test runs is the program the workflow runs.
  string(FIND "${ROLLUP_RUN}" "${ROLLUP_PROGRAM}" program_in_run)
  if(program_in_run LESS 0)
    string(APPEND errors "release-rollup-program: pinned program is not inside the pinned run line\n")
  endif()
  string(REGEX MATCH [=[jq -e --arg release_created "[^"]*" '([^']*)']=] extracted "${clean}")
  if(extracted STREQUAL "")
    string(APPEND errors "release-rollup-program: cannot extract the jq program\n")
    set(program "")
  else()
    set(program "${CMAKE_MATCH_1}")
  endif()

  # The rollup must depend on every other job, so no job can be added unseen.
  set(rollup_needs_value [=[release-please, preflight, ci, publish]=])
  string(REPLACE "," ";" rollup_need_list "${rollup_needs_value}")
  set(rollup_need_clean "")
  foreach(n IN LISTS rollup_need_list)
    string(STRIP "${n}" n)
    list(APPEND rollup_need_clean "${n}")
  endforeach()
  foreach(job IN LISTS rel_jobs)
    if(NOT job STREQUAL "release-required" AND NOT job IN_LIST rollup_need_clean)
      string(APPEND errors "release-rollup-needs: missing ${job}\n")
    endif()
  endforeach()

  # Run the workflow's program on synthetic needs.
  if(NOT program STREQUAL "")
    file(MAKE_DIRECTORY "${WORK}")
    foreach(created IN ITEMS "" false true)
      rollup_needs_json(json)
      run_rollup_case("all success, release_created='${created}'" "${program}" "${json}" "${created}" TRUE)
    endforeach()
    foreach(created IN ITEMS "" false)
      rollup_needs_json(json ci=skipped publish=skipped)
      run_rollup_case("both skipped, release_created='${created}'" "${program}" "${json}" "${created}" TRUE)
    endforeach()
    foreach(created IN ITEMS true)
      rollup_needs_json(json ci=skipped)
      run_rollup_case("ci skipped, release_created='${created}'" "${program}" "${json}" "${created}" FALSE)
      rollup_needs_json(json publish=skipped)
      run_rollup_case("publish skipped, release_created='${created}'" "${program}" "${json}" "${created}" FALSE)
    endforeach()
    foreach(job IN LISTS rollup_jobs)
      foreach(result IN ITEMS failure cancelled)
        rollup_needs_json(json "${job}=${result}")
        run_rollup_case("${job} ${result}" "${program}" "${json}" "" FALSE)
      endforeach()
    endforeach()
    foreach(job IN ITEMS release-please preflight)
      rollup_needs_json(json "${job}=skipped")
      run_rollup_case("${job} skipped" "${program}" "${json}" "" FALSE)
    endforeach()
    rollup_needs_json(json ci=null)
    run_rollup_case("ci null result" "${program}" "${json}" "" FALSE)
  endif()

  set(${out_errors} "${errors}" PARENT_SCOPE)
endfunction()

set(RECOVERY_ROLLUP_PROGRAM [=[to_entries | all(.value.result == "success")]=])
set(RECOVERY_ROLLUP_RUN [=[        run: echo "$NEEDS" | jq -e 'to_entries | all(.value.result == "success")']=])
set(RECOVERY_PUBLISH_STEP [=[      - name: Publish the draft release
        if: inputs.rehearse != true
        run: gh release edit "$TAG" --draft=false --repo "$GITHUB_REPOSITORY"]=])

set(recovery_jobs preflight publish)

function(recovery_needs_json out)
  set(json "{")
  set(first TRUE)
  foreach(n IN LISTS recovery_jobs)
    set(result success)
    foreach(ov IN LISTS ARGN)
      if(ov MATCHES "^${n}=(.*)$")
        set(result "${CMAKE_MATCH_1}")
      endif()
    endforeach()
    if(NOT first)
      string(APPEND json ",")
    endif()
    if(result STREQUAL "null")
      string(APPEND json "\"${n}\":{\"result\":null}")
    else()
      string(APPEND json "\"${n}\":{\"result\":\"${result}\"}")
    endif()
    set(first FALSE)
  endforeach()
  string(APPEND json "}")
  set(${out} "${json}" PARENT_SCOPE)
endfunction()

function(check_recovery workflow out_errors)
  set(errors "")
  strip_yaml_comments("${workflow}" clean)

  # Only workflow_dispatch may trigger this entry.
  string(FIND "${clean}" "\non:\n" on_marker)
  string(FIND "${clean}" "\npermissions:" permissions_marker)
  if(on_marker LESS 0 OR permissions_marker LESS_EQUAL on_marker)
    string(APPEND errors "recovery-events: cannot isolate the top-level on block\n")
    set(on_block "")
  else()
    math(EXPR on_start "${on_marker} + 1")
    math(EXPR on_length "${permissions_marker} - ${on_start}")
    string(SUBSTRING "${clean}" ${on_start} ${on_length} on_block)
    string(REGEX MATCHALL "\n  [A-Za-z0-9_-]+:" triggers "${on_block}")
    list(LENGTH triggers trigger_count)
    if(NOT trigger_count EQUAL 1 OR NOT on_block MATCHES "\n  workflow_dispatch:")
      string(APPEND errors "recovery-events: workflow_dispatch must be the only trigger\n")
    endif()
    require_fragment("${on_block}" [=[      tag:
        description: "release tag to finish, for example vX.Y.Z"
        type: string
        required: true]=] "recovery-tag-input" missing)
    string(APPEND errors "${missing}")
    require_fragment("${on_block}" [=[      rehearse:
        description: "verify the release and publish nothing"
        type: boolean
        default: false]=] "recovery-rehearse-input" missing)
    string(APPEND errors "${missing}")
  endif()

  # Secret-free: no App token, no attestation, no receipt, no upload.
  foreach(fragment IN ITEMS
      "secrets."
      "actions/create-github-app-token"
      "release-please"
      "actions/attest"
      "gh release upload"
      "gh release create"
      "gh release delete"
      "provider_receipt.cmake")
    string(FIND "${clean}" "${fragment}" forbidden_position)
    if(NOT forbidden_position LESS 0)
      string(APPEND errors "recovery-secret-free: must not contain '${fragment}'\n")
    endif()
  endforeach()

  require_fragment("${clean}" "\npermissions: {}\n" "recovery-root-permissions" missing)
  string(APPEND errors "${missing}")

  extract_jobs("${clean}" rec rec_jobs)
  foreach(job IN ITEMS preflight publish release-required)
    if(NOT job IN_LIST rec_jobs)
      string(APPEND errors "recovery-jobs: missing ${job} job\n")
    endif()
  endforeach()

  set(previous_position -1)
  foreach(job IN ITEMS preflight publish release-required)
    string(FIND "${clean}" "\n  ${job}:\n" position)
    if(position LESS 0)
      string(APPEND errors "recovery-order: cannot find ${job}\n")
    elseif(position LESS previous_position)
      string(APPEND errors "recovery-order: ${job} must follow the previous job\n")
    endif()
    set(previous_position "${position}")
  endforeach()

  require_fragment("${rec_preflight}" [=[    permissions:
      contents: write]=] "recovery-preflight-permissions" missing)
  string(APPEND errors "${missing}")

  require_fragment("${rec_publish}" [=[    needs: preflight]=] "recovery-publish-needs" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rec_publish}" [=[    permissions:
      contents: write
      attestations: read]=] "recovery-publish-permissions" missing)
  string(APPEND errors "${missing}")
  if(rec_publish MATCHES "id-token" OR rec_publish MATCHES "attestations: write")
    string(APPEND errors "recovery-publish-permissions: recovery must not write attestations or mint a token\n")
  endif()

  require_fragment("${rec_release-required}" [=[    if: always()]=] "recovery-rollup-if" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rec_release-required}" [=[    needs: [preflight, publish]]=] "recovery-rollup-needs" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rec_release-required}" [=[    permissions: {}]=] "recovery-rollup-permissions" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rec_release-required}" "${RECOVERY_ROLLUP_RUN}" "recovery-rollup-run" missing)
  string(APPEND errors "${missing}")

  string(FIND "${RECOVERY_ROLLUP_RUN}" "${RECOVERY_ROLLUP_PROGRAM}" program_in_run)
  if(program_in_run LESS 0)
    string(APPEND errors "recovery-rollup-program: pinned program is not inside the pinned run line\n")
  endif()
  string(REGEX MATCH [=[echo "\$NEEDS" \| jq -e '([^']*)']=] extracted "${clean}")
  if(extracted STREQUAL "")
    string(APPEND errors "recovery-rollup-program: cannot extract the jq program\n")
    set(program "")
  else()
    set(program "${CMAKE_MATCH_1}")
  endif()

  # Exactly one publication, and it is guarded by the rehearsal flag.
  string(REGEX MATCHALL "[-][-]draft=false" draft_flags "${clean}")
  list(LENGTH draft_flags draft_flag_count)
  if(NOT draft_flag_count EQUAL 1)
    string(APPEND errors "recovery-publish-unique: exactly one --draft=false is allowed\n")
  endif()
  require_fragment("${rec_publish}" "${RECOVERY_PUBLISH_STEP}" "recovery-publish-step" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rec_publish}" [=[      - name: Verify the published release
        if: inputs.rehearse != true]=] "recovery-published-verify" missing)
  string(APPEND errors "${missing}")
  require_fragment("${rec_publish}" [=[      - name: Report the rehearsal
        if: inputs.rehearse == true]=] "recovery-rehearsal-report" missing)
  string(APPEND errors "${missing}")

  # No step other than the three guarded ones may carry a condition.
  string(REGEX MATCHALL "\n        if: [^\n]+" publish_ifs "${rec_publish}")
  list(LENGTH publish_ifs publish_if_count)
  string(REGEX MATCHALL "\n        if: inputs[.]rehearse != true\n" not_rehearse "${rec_publish}")
  list(LENGTH not_rehearse not_rehearse_count)
  string(REGEX MATCHALL "\n        if: inputs[.]rehearse == true\n" rehearse "${rec_publish}")
  list(LENGTH rehearse rehearse_count)
  if(NOT publish_if_count EQUAL 3 OR NOT not_rehearse_count EQUAL 2 OR NOT rehearse_count EQUAL 1)
    string(APPEND errors "recovery-step-if: only the publish, published-verify and rehearsal-report steps may carry a condition\n")
  endif()

  if(NOT program STREQUAL "")
    file(MAKE_DIRECTORY "${WORK}")
    recovery_needs_json(json)
    run_rollup_case("recovery all success" "${program}" "${json}" "" TRUE)
    foreach(job IN LISTS recovery_jobs)
      foreach(result IN ITEMS failure cancelled skipped null)
        recovery_needs_json(json "${job}=${result}")
        run_rollup_case("recovery ${job} ${result}" "${program}" "${json}" "" FALSE)
      endforeach()
    endforeach()
  endif()

  set(${out_errors} "${errors}" PARENT_SCOPE)
endfunction()

function(expect_rejected label workflow)
  check_release("${workflow}" mutation_errors)
  if(mutation_errors STREQUAL "")
    message(FATAL_ERROR "release_workflow_policy self-test: accepted ${label}")
  endif()
endfunction()

function(expect_rejected_recovery label workflow)
  check_recovery("${workflow}" mutation_errors)
  if(mutation_errors STREQUAL "")
    message(FATAL_ERROR "release_workflow_policy self-test: accepted ${label}")
  endif()
endfunction()

# A mutation that changes nothing would pass the self-test silently.
function(mutate out label find replace)
  string(REPLACE "${find}" "${replace}" result "${workflow}")
  if(result STREQUAL workflow)
    message(FATAL_ERROR "release_workflow_policy self-test: mutation '${label}' changed nothing")
  endif()
  set(${out} "${result}" PARENT_SCOPE)
endfunction()

function(mutate_recovery out label find replace)
  string(REPLACE "${find}" "${replace}" result "${recovery}")
  if(result STREQUAL recovery)
    message(FATAL_ERROR "release_workflow_policy self-test: mutation '${label}' changed nothing")
  endif()
  set(${out} "${result}" PARENT_SCOPE)
endfunction()

file(READ "${ROOT}/.github/workflows/release.yml" workflow)
check_release("${workflow}" errors)
file(READ "${ROOT}/.github/workflows/release-recovery.yml" recovery)
check_recovery("${recovery}" recovery_errors)
string(APPEND errors "${recovery_errors}")

if(SELFTEST)
  if(NOT errors STREQUAL "")
    message(FATAL_ERROR "release_workflow_policy self-test: current workflows rejected:\n${errors}")
  endif()

  move_job("${workflow}" preflight ci moved)
  expect_rejected("preflight moved after ci" "${moved}")

  mutate(m "preflight dropped from ci needs"
    "  ci:\n    needs: [release-please, preflight]"
    "  ci:\n    needs: release-please")
  expect_rejected("ci needs without preflight" "${m}")

  mutate(m "ci if keyed on release-please"
    "    if: needs.preflight.outputs.release_created == 'true'\n    uses: ./.github/workflows/ci.yml"
    "    if: needs.release-please.outputs.release_created == 'true'\n    uses: ./.github/workflows/ci.yml")
  expect_rejected("a ci gate keyed on release-please" "${m}")

  mutate(m "publish if keyed on release-please"
    "  publish:\n    needs: [release-please, preflight, ci]\n    if: needs.preflight.outputs.release_created == 'true'"
    "  publish:\n    needs: [release-please, preflight, ci]\n    if: needs.release-please.outputs.release_created == 'true'")
  expect_rejected("a publish gate keyed on release-please" "${m}")

  mutate(m "always removed" "    if: always()\n" "")
  expect_rejected("a rollup without always()" "${m}")

  mutate(m "rollup widened to any skip"
    [=[and $release_created != "true" and (.key | IN("ci", "publish"))]=]
    "")
  expect_rejected("a rollup that accepts any skip" "${m}")

  mutate(m "rollup needs missing a job"
    [=[    needs: [release-please, preflight, ci, publish]]=]
    [=[    needs: [release-please, preflight, publish]]=])
  expect_rejected("a rollup that omits ci" "${m}")

  mutate(m "rollup accepts a skip while release_created is true"
    [=[and $release_created != "true"]=]
    [=[and $release_created != "never"]=])
  expect_rejected("a rollup that accepts a skip when a release was created" "${m}")

  mutate_recovery(m "an extra push trigger"
    "on:\n  workflow_dispatch:"
    "on:\n  push:\n  workflow_dispatch:")
  expect_rejected_recovery("a recovery entry that also runs on push" "${m}")

  mutate_recovery(m "a secrets reference"
    [=[      TAG: ${{ needs.preflight.outputs.tag }}]=]
    [=[      TAG: ${{ needs.preflight.outputs.tag }}
      EXTRA: ${{ secrets.SOMETHING }}]=])
  expect_rejected_recovery("a recovery entry that reads a secret" "${m}")

  mutate_recovery(m "rehearsal guard removed"
    [=[        if: inputs.rehearse != true
        run: gh release edit]=]
    [=[        run: gh release edit]=])
  expect_rejected_recovery("a publish step without the rehearsal guard" "${m}")

  mutate_recovery(m "a second publisher"
    "      - name: Report the rehearsal"
    "      - name: Extra publish\n        run: gh release edit \"$TAG\" --draft=false\n      - name: Report the rehearsal")
  expect_rejected_recovery("a second --draft=false" "${m}")

  mutate_recovery(m "an upload step"
    "      - name: Check SHA256SUMS"
    "      - name: Upload\n        run: gh release upload \"$TAG\" dist/*.zip\n      - name: Check SHA256SUMS")
  expect_rejected_recovery("a recovery entry that uploads" "${m}")

  mutate_recovery(m "rollup widened to accept a skip"
    [=[all(.value.result == "success")]=]
    [=[all(.value.result == "success" or .value.result == "skipped")]=])
  expect_rejected_recovery("a recovery rollup that accepts a skip" "${m}")

  mutate_recovery(m "recovery always removed" "    if: always()\n" "")
  expect_rejected_recovery("a recovery rollup without always()" "${m}")

  message(STATUS "release_workflow_policy: preflight, rollup and secret-free recovery are intact")
elseif(NOT errors STREQUAL "")
  message(FATAL_ERROR "release_workflow_policy:${errors}")
else()
  message(STATUS "release_workflow_policy: preflight, rollup and secret-free recovery are intact")
endif()
