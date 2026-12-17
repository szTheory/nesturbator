cmake_minimum_required(VERSION 3.25)

# The docs-only classifier in ci.yml decides whether the heavy jobs run. This
# takes the script of the "Classify the diff" step from the workflow and runs it
# against scratch repositories. Inputs: CI_YML (the workflow), GIT and WORK (a
# scratch directory, emptied first).
#   1. A change that leaves a source path outside the docs paths is not docs-only.
#   2. Without --no-renames a source file moved into docs/ is missed, so the
#      moved-source case detects that bug.
foreach(var CI_YML GIT WORK)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "ci_docs_only: ${var} is not set")
  endif()
endforeach()
find_program(BASH bash REQUIRED)

# A git hook exports these; the scratch repositories must not inherit them.
foreach(var GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE GIT_COMMON_DIR GIT_OBJECT_DIRECTORY)
  unset(ENV{${var}})
endforeach()

# The script holds semicolons, square brackets and line-ending backslashes,
# which would break the CMake list of lines.
file(READ "${CI_YML}" yml)
string(ASCII 29 semicolon)
string(ASCII 30 open)
string(ASCII 31 close)
string(ASCII 28 backslash)
string(REPLACE "\r\n" "\n" yml "${yml}")
string(REPLACE ";" "${semicolon}" yml "${yml}")
string(REPLACE "[" "${open}" yml "${yml}")
string(REPLACE "]" "${close}" yml "${yml}")
string(REPLACE "\\" "${backslash}" yml "${yml}")
string(REPLACE "\n" ";" lines "${yml}")

set(state before)
set(script "")
foreach(line IN LISTS lines)
  if(state STREQUAL "before" AND line STREQUAL "      - name: Classify the diff")
    set(state step)
  elseif(state STREQUAL "step" AND line STREQUAL "        run: |")
    set(state run)
  elseif(state STREQUAL "step" AND line MATCHES "^      - ")
    break()
  elseif(state STREQUAL "run")
    if(line MATCHES "^          (.*)$")
      string(APPEND script "${CMAKE_MATCH_1}\n")
    elseif(NOT line STREQUAL "")
      break()
    endif()
  endif()
endforeach()
string(REPLACE "${semicolon}" ";" script "${script}")
string(REPLACE "${open}" "[" script "${script}")
string(REPLACE "${close}" "]" script "${script}")
string(REPLACE "${backslash}" "\\" script "${script}")

if(script STREQUAL "")
  message(FATAL_ERROR "ci_docs_only: no run block found for the 'Classify the diff' step")
endif()
set(base_expression [=[${{ github.event.pull_request.base.sha }}]=])
string(FIND "${script}" "${base_expression}" position)
if(position LESS 0)
  message(FATAL_ERROR "ci_docs_only: the classify script does not use ${base_expression}")
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/hooks")

function(git)
  execute_process(COMMAND "${GIT}" ${ARGN} WORKING_DIRECTORY "${repo}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "ci_docs_only: git ${ARGN} failed: ${out}${err}")
  endif()
  string(STRIP "${out}" out)
  set(git_output "${out}" PARENT_SCOPE)
endfunction()

function(write_and_add path text)
  file(WRITE "${repo}/${path}" "${text}\n")
  git(add -- "${path}")
endfunction()

function(set_pointer digit)
  string(REPEAT "${digit}" 40 commit)
  git(update-index --add --cacheinfo "160000,${commit},.planning")
endfunction()

# Build a base commit and a head commit for one change, run the script on the
# pair and compare its docs_only output.
function(expect name change classify_script want)
  set(repo "${WORK}/${name}")
  file(MAKE_DIRECTORY "${repo}/src" "${repo}/docs" "${repo}/.planning")
  git(init --quiet)
  git(config user.name "ci-docs-only")
  git(config user.email "0+ci-docs-only@users.noreply.github.com")
  git(config commit.gpgsign false)
  git(config core.hooksPath "${WORK}/hooks")
  git(config diff.renames true)
  write_and_add(src/core.c "int core(void) { return 0; }")
  write_and_add(docs/guide.md "guide")
  write_and_add(CHANGELOG.md "changes")
  if(change STREQUAL "pointer")
    set_pointer(1)
  endif()
  git(commit --quiet -m base)
  git(rev-parse HEAD)
  set(base "${git_output}")

  if(change STREQUAL "move-to-docs")
    git(mv src/core.c docs/core.c)
  elseif(change STREQUAL "move-to-planning")
    git(mv src/core.c .planning/core.c)
  elseif(change STREQUAL "docs")
    write_and_add(docs/guide.md "guide, edited")
  elseif(change STREQUAL "changelog")
    write_and_add(CHANGELOG.md "changes, edited")
  elseif(change STREQUAL "pointer")
    set_pointer(2)
  elseif(change STREQUAL "source-and-docs")
    write_and_add(src/core.c "int core(void) { return 1; }")
    write_and_add(docs/guide.md "guide, edited")
  elseif(change STREQUAL "look-alike")
    write_and_add(.planning-x "not the planning submodule")
  elseif(change MATCHES "^path:(.+)$")
    write_and_add("${CMAKE_MATCH_1}" "edited")
  else()
    message(FATAL_ERROR "ci_docs_only: unknown change ${change}")
  endif()
  git(commit --quiet -m head)

  string(REPLACE "${base_expression}" "${base}" classify_script "${classify_script}")
  file(WRITE "${WORK}/${name}.sh" "${classify_script}")
  file(WRITE "${WORK}/${name}.out" "")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env GITHUB_EVENT_NAME=pull_request
      "GITHUB_OUTPUT=${WORK}/${name}.out"
      "${BASH}" --noprofile --norc -eo pipefail "${WORK}/${name}.sh"
    WORKING_DIRECTORY "${repo}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  file(READ "${WORK}/${name}.out" output)
  string(STRIP "${output}" output)
  if(NOT rc EQUAL 0 OR NOT output STREQUAL "docs_only=${want}")
    message(SEND_ERROR
      "ci_docs_only: ${name}: expected docs_only=${want}, got '${output}' (exit ${rc}) ${err}")
  endif()
endfunction()

expect(moved-into-docs move-to-docs "${script}" false)
expect(moved-into-planning move-to-planning "${script}" false)
expect(docs-file docs "${script}" true)
expect(changelog changelog "${script}" true)
expect(planning-pointer pointer "${script}" true)
expect(source-and-docs source-and-docs "${script}" false)
expect(planning-look-alike look-alike "${script}" false)
# Tests read these docs, so a change to one runs them.
expect(provider-profile path:docs/provider-ntsc.json "${script}" false)
expect(provider-guide path:docs/provider-ntsc.md "${script}" false)
expect(gameplay-guide path:docs/nrom-gameplay.md "${script}" false)
expect(provider-evidence path:docs/provider-evidence/phase28/x.json "${script}" false)
expect(releases-doc path:docs/releases.md "${script}" true)

string(REPLACE " --no-renames" "" following_renames "${script}")
if(following_renames STREQUAL script)
  message(FATAL_ERROR "ci_docs_only: the classify script does not pass --no-renames")
endif()
expect(moved-into-docs-following-renames move-to-docs "${following_renames}" true)
