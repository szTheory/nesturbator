cmake_minimum_required(VERSION 3.25)

# The one list of the job names GitHub gives the jobs in
# .github/workflows/ci.yml. provider_receipt.cmake includes this file; run as a
# script it compares the list with the workflow, both ways.
#   cmake -DROOT=<repository> [-DSELFTEST=ON] -P tests/cmake/ci_job_set.cmake
# A release call shows each name with a "ci / " prefix, which callers add.

set(NESTURBATOR_CI_ROLLUP_JOB "CI required")
set(NESTURBATOR_CI_PERF_JOB "perf")
set(NESTURBATOR_CI_LINUX_X64_JOB "build (ubuntu-24.04, ci, ci-build, linux, x64)")
set(NESTURBATOR_CI_INVENTORY_JOB "vector-inventory")
set(NESTURBATOR_CI_JOBS
  changes
  hygiene
  "${NESTURBATOR_CI_INVENTORY_JOB}"
  "session-controls (ubuntu-24.04)"
  "session-controls-hosts (macos-15)"
  "session-controls-hosts (macos-15-intel)"
  "${NESTURBATOR_CI_LINUX_X64_JOB}"
  "build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)"
  "build-hosts (macos-15, ci, ci-build, macos, arm64)"
  "build-hosts (macos-15-intel, ci, ci-build, macos, x64)"
  "build-hosts (windows-2025, ci-msvc, windows, x64)"
  "build-hosts (windows-11-arm, ci-msvc, windows, arm64)"
  asan
  "nofp (ubuntu-24.04)"
  "nofp (ubuntu-24.04-arm)"
  hash-equality
  hash-equality-hosts
  retroarch-e2e
  "${NESTURBATOR_CI_PERF_JOB}"
  "${NESTURBATOR_CI_ROLLUP_JOB}")

# The macOS and Windows jobs run only when ci.yml gets all_platforms. A pull
# request or main push lists each as one skipped job under its job id, so those
# runs neither need them nor count as proof for those platforms. A release run
# needs every expanded name above.
set(NESTURBATOR_CI_HOST_JOB_IDS
  build-hosts session-controls-hosts hash-equality-hosts retroarch-e2e)
set(NESTURBATOR_CI_HOST_JOBS ${NESTURBATOR_CI_JOBS})
list(FILTER NESTURBATOR_CI_HOST_JOBS INCLUDE REGEX "-hosts|^retroarch-e2e$")

# The display names of one parsed job, appended to the caller's `names`.
function(nesturbator_ci_job_finish id name shape values)
  if(id STREQUAL "")
    return()
  endif()
  set(base "${id}")
  if(NOT name STREQUAL "")
    set(base "${name}")
  endif()
  if(shape STREQUAL "")
    list(APPEND names "${base}")
  elseif(values STREQUAL "" OR NOT name STREQUAL "")
    set(error "unsupported matrix in ci.yml job ${id}" PARENT_SCOPE)
  else()
    foreach(value IN LISTS values)
      list(APPEND names "${base} (${value})")
    endforeach()
  endif()
  set(names "${names}" PARENT_SCOPE)
endfunction()

# Workflow text to display names. Only the shapes ci.yml uses are read; a matrix
# written any other way is an error, so it cannot pass unnoticed.
function(nesturbator_ci_job_parse text out_names out_error)
  # Semicolons and square brackets would break the CMake list of lines.
  string(ASCII 29 semicolon)
  string(ASCII 30 open)
  string(ASCII 31 close)
  string(REPLACE "\r\n" "\n" text "${text}")
  string(REPLACE ";" "${semicolon}" text "${text}")
  string(REPLACE "[" "${open}" text "${text}")
  string(REPLACE "]" "${close}" text "${text}")
  string(REPLACE "\n" ";" lines "${text}")

  set(names "")
  set(error "")
  set(in_jobs FALSE)
  set(id "")
  foreach(line IN LISTS lines)
    string(REGEX REPLACE "(^|[ \t])#.*$" "\\1" line "${line}")
    string(REGEX REPLACE "[ \t]+$" "" line "${line}")
    if(line STREQUAL "")
      continue()
    endif()
    if(NOT in_jobs)
      if(line STREQUAL "jobs:")
        set(in_jobs TRUE)
      endif()
      continue()
    endif()
    if(line MATCHES "^[^ ]")
      break()
    endif()
    if(line MATCHES "^  [^ ]")
      nesturbator_ci_job_finish("${id}" "${name}" "${shape}" "${values}")
      if(NOT line MATCHES "^  ([A-Za-z0-9_-]+):$")
        set(error "unreadable job line in ci.yml: ${line}")
        set(id "")
        break()
      endif()
      set(id "${CMAKE_MATCH_1}")
      set(name "")
      set(shape "")
      set(values "")
      set(in_strategy FALSE)
      set(in_matrix FALSE)
    elseif(line MATCHES "^    [^ ]")
      set(in_matrix FALSE)
      set(in_strategy FALSE)
      if(line MATCHES "^    name: (.+)$")
        set(name "${CMAKE_MATCH_1}")
      elseif(line STREQUAL "    strategy:")
        # A strategy whose matrix is not read below is an error at the job's end.
        set(in_strategy TRUE)
        set(shape "unread")
      elseif(line MATCHES "^    uses:")
        set(error "unsupported called workflow in ci.yml job ${id}")
      elseif(line MATCHES "^    strategy:")
        set(error "unsupported matrix in ci.yml job ${id}")
      endif()
    elseif(in_strategy AND line MATCHES "^      [^ ]")
      set(in_matrix FALSE)
      if(line STREQUAL "      matrix:")
        set(in_matrix TRUE)
        set(shape "unread")
      elseif(line MATCHES "^      matrix:")
        set(error "unsupported matrix in ci.yml job ${id}")
      endif()
    elseif(in_matrix)
      if(shape STREQUAL "unread" AND line STREQUAL "        include:")
        set(shape "include")
      elseif(shape STREQUAL "unread" AND
             line MATCHES "^        [A-Za-z0-9_-]+: ${open}(.+)${close}$")
        set(shape "list")
        string(REPLACE ", " ";" values "${CMAKE_MATCH_1}")
      elseif(shape STREQUAL "include" AND line MATCHES "^          - { (.+) }$")
        string(REPLACE ", " ";" pairs "${CMAKE_MATCH_1}")
        set(row "")
        foreach(pair IN LISTS pairs)
          if(NOT pair MATCHES "^[A-Za-z0-9_-]+: (.+)$")
            set(error "unsupported matrix in ci.yml job ${id}")
          endif()
          list(APPEND row "${CMAKE_MATCH_1}")
        endforeach()
        list(JOIN row ", " row)
        list(APPEND values "${row}")
      else()
        set(error "unsupported matrix in ci.yml job ${id}")
      endif()
    endif()
    if(NOT error STREQUAL "")
      break()
    endif()
  endforeach()
  if(error STREQUAL "")
    nesturbator_ci_job_finish("${id}" "${name}" "${shape}" "${values}")
  endif()
  set(${out_names} "${names}" PARENT_SCOPE)
  set(${out_error} "${error}" PARENT_SCOPE)
endfunction()

# Empty error when the workflow and NESTURBATOR_CI_JOBS name the same jobs.
function(nesturbator_ci_job_check text out_error)
  nesturbator_ci_job_parse("${text}" names error)
  if(error STREQUAL "")
    foreach(name IN LISTS names)
      if(NOT name IN_LIST NESTURBATOR_CI_JOBS)
        set(error "ci.yml job is not in the job list: ${name}")
        break()
      endif()
    endforeach()
  endif()
  if(error STREQUAL "")
    foreach(name IN LISTS NESTURBATOR_CI_JOBS)
      if(NOT name IN_LIST names)
        set(error "listed job is absent from ci.yml: ${name}")
        break()
      endif()
    endforeach()
  endif()
  set(${out_error} "${error}" PARENT_SCOPE)
endfunction()

# A changed copy of the workflow text must be rejected for the given reason.
function(nesturbator_ci_job_expect_rejection label original changed reason)
  if(changed STREQUAL original)
    message(FATAL_ERROR "ci_job_set: self-test '${label}' did not change the workflow text")
  endif()
  nesturbator_ci_job_check("${changed}" error)
  string(FIND "${error}" "${reason}" position)
  if(NOT position EQUAL 0)
    message(FATAL_ERROR "ci_job_set: self-test '${label}' expected '${reason}', got '${error}'")
  endif()
endfunction()

function(nesturbator_ci_job_selftest text)
  set(absent "listed job is absent from ci.yml: ")
  set(unlisted "ci.yml job is not in the job list: ")

  string(REPLACE "\n  asan:\n" "\n  asan-renamed:\n" changed "${text}")
  nesturbator_ci_job_expect_rejection("renamed job id" "${text}" "${changed}"
    "${unlisted}asan-renamed")

  set(changed "${text}\n  extra-job:\n    runs-on: ubuntu-24.04\n")
  nesturbator_ci_job_expect_rejection("added job" "${text}" "${changed}"
    "${unlisted}extra-job")

  string(REPLACE "runner: [ubuntu-24.04, ubuntu-24.04-arm]"
    "runner: [ubuntu-24.04, ubuntu-26.04-arm]" changed "${text}")
  nesturbator_ci_job_expect_rejection("changed nofp runner" "${text}" "${changed}"
    "${unlisted}nofp (ubuntu-26.04-arm)")

  string(REPLACE "\n        include:\n"
    "\n        include:\n          - { runner: extra-runner, preset: ci }\n" changed "${text}")
  nesturbator_ci_job_expect_rejection("added build row" "${text}" "${changed}"
    "${unlisted}build (extra-runner, ci)")

  string(FIND "${text}" "\n  asan:\n" first)
  string(FIND "${text}" "\n  nofp:\n" next)
  if(first LESS 0 OR next LESS first)
    message(FATAL_ERROR "ci_job_set: self-test cannot find the asan job before nofp")
  endif()
  string(SUBSTRING "${text}" 0 ${first} head)
  string(SUBSTRING "${text}" ${next} -1 tail)
  nesturbator_ci_job_expect_rejection("removed job" "${text}" "${head}${tail}" "${absent}asan")

  string(REPLACE "\n    name: CI required\n" "\n    name: CI needed\n" changed "${text}")
  nesturbator_ci_job_expect_rejection("changed name override" "${text}" "${changed}"
    "${unlisted}CI needed")

  string(REPLACE "        runner: [ubuntu-24.04, ubuntu-24.04-arm]\n"
    "        runner: [ubuntu-24.04, ubuntu-24.04-arm]\n        extra: [one]\n" changed "${text}")
  nesturbator_ci_job_expect_rejection("two-key matrix" "${text}" "${changed}"
    "unsupported matrix in ci.yml job nofp")

  string(REPLACE "\n  asan:\n"
    "\n  asan:\n    strategy:\n        matrix:\n          runner: [a]\n" changed "${text}")
  nesturbator_ci_job_expect_rejection("unread strategy" "${text}" "${changed}"
    "unsupported matrix in ci.yml job asan")

  string(REPLACE "\n  asan:\n" "\n  asan:\n    uses: ./other.yml\n" changed "${text}")
  nesturbator_ci_job_expect_rejection("called workflow" "${text}" "${changed}"
    "unsupported called workflow in ci.yml job asan")
endfunction()

function(nesturbator_ci_job_entry)
  if(NOT DEFINED ROOT)
    message(FATAL_ERROR "ci_job_set: ROOT is not set")
  endif()
  file(READ "${ROOT}/.github/workflows/ci.yml" text)
  string(REPLACE "\r\n" "\n" text "${text}")
  nesturbator_ci_job_check("${text}" error)
  if(NOT error STREQUAL "")
    message(FATAL_ERROR "ci_job_set: ${error}")
  endif()
  if(SELFTEST)
    nesturbator_ci_job_selftest("${text}")
  endif()
endfunction()

if(CMAKE_SCRIPT_MODE_FILE AND CMAKE_CURRENT_LIST_FILE STREQUAL CMAKE_SCRIPT_MODE_FILE)
  nesturbator_ci_job_entry()
endif()
