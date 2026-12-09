# Phase 31 Plan 31-03 focused receipt assertion recovery

Status: Executing. The owner approved digest
`da54f07552b234a089ad59fae56c8612c55907839c33823d4d47d43610ab285b` and then
authorized bounded local retests without per-attempt approval.

Owner update 2026-11-21: after approving this plan, the owner authorized
bounded local test attempts and diagnosed retests in this task without another
per-attempt approval. This supersedes the local-attempt count below only; the
15-second CTest cap, 10-second child cap and 1500-second workflow cap remain.
It does not authorize another hosted run or restart any terminal remote run.
Bound this recovery to at most three receipt-control invocations total,
including the already-failed run on `4a678422...`; each new attempt needs a
distinct diagnosis, scoped fix and cheap preflight. Stop after the third
failure, a repeated identical failure, or a material scope change. Other local
check commands may have at most two attempts each (initial plus one diagnosed
retest); a full workflow remains capped at 1500 seconds per attempt and has at
most one diagnosed retest.

## Objective

Correct one test-only diagnostic matcher so it accepts CMake's documented
line-wrapped error text while still requiring the exact wrong-checkout
diagnostic and both checkout hashes. Qualify one new clean candidate. Continue
the already approved Plan 31-03 only if the new focused control passes.

## Evidence

The approved candidate `4a678422a79a12f1402708278fccb2655e15cf89` (tree
`67d4cec8d6cdb66019221f2b435db2e567ad6169`) is clean. Its corrected Python
3.9.6 CTest discovery passed with all 702 test names, commands, fixture
closures, caps and normalized metadata matching the retained baseline; the
only property difference is the planned `RUN_SERIAL TRUE` on
`provider.receipt.controls`.

The sole focused receipt-control invocation on that candidate completed in
1.248 seconds with CTest exit 8. Its child returned numeric exit `1` and
reported actual checkout
`aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa` versus expected merge
`82848618e4c5d0fbe376e39bfdd0886533848be3`. CMake wrapped the fatal diagnostic
across lines, so the parent control's contiguous full-sentence match failed.
The production guard and its expected values were correct. Preserve the
failed logs and child marker under `build/phase31-receipt-controls-01/`; do not
rerun this candidate.

CMake 3.25 documents that non-indented warning/error paragraphs are line
wrapped and that regex character classes can include the `\t`, `\r`, and `\n`
escape sequences: [message](https://cmake.org/cmake/help/v3.25/command/message.html),
[string](https://cmake.org/cmake/help/v3.25/command/string.html).

## Exact scope and limits

1. Confirm the current candidate is clean at commit
   `4a678422a79a12f1402708278fccb2655e15cf89`, preserve its failed focused
   result and confirm PR 77 remains open at its existing remote head
   `4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c` with auto-merge disabled.
2. Change only the parent diagnostic assertion in
   `tests/cmake/provider_receipt.cmake`: normalize child-output whitespace
   before matching the existing full `expected_checkout_error` string using
   this exact form:

   ```cmake
   string(REGEX REPLACE "[ \t\r\n]+" " " child_output_single_line "${child_output}")
   if(NOT child_result MATCHES "^[1-9][0-9]*$" OR
      NOT child_output_single_line MATCHES "${expected_checkout_error}")
   ```

   Keep the 10-second child timeout, full expected message with actual and
   expected hashes, closed transport, marker validation, unchanged input SHA,
   owned scratch cleanup, all other assertions, and production functions
   byte-identical. Make no registration, fingerprint binding, fixture,
   dependency, README or public-header changes.
3. Run `git diff --check` and independent review of the exact one-file diff.
   Commit only that file as a new child of the existing candidate commit, using
   the normal hook and noreply identity. Keep both commits and the failed
   candidate evidence.
4. Create a fresh local single-branch clone at the new commit under
   `build/phase31-receipt-controls-02/source` with separate evidence under
   `build/phase31-receipt-controls-02/`. Configure once with
   `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON
   -DNESTURBATOR_PYTHON=/usr/bin/python3`, capture CTest discovery once, and
   compare strictly with the retained baseline. The configure and discovery
   share a 60-second limit. Require 702 tests and only the planned
   `RUN_SERIAL TRUE` difference. Preserve all previous captures.
5. Run the focused receipt-control check on the new candidate using
   `ctest --test-dir build/ci -R '^provider\.receipt\.controls$'
   --no-tests=error --output-on-failure --verbose`. Preserve its registered
   15-second CTest cap and 10-second child cap. Require a numeric nonzero child
   result, the exact mismatch diagnostic after whitespace normalization, the
   marker, unchanged evidence SHA and clean scratch cleanup. This is a fresh
   attempt on changed source; the failed invocation on `4a678422...` remains
   spent and terminal. If this check fails or times out, preserve its exact
   evidence, fan out bounded source/test/scope diagnosis, make only the
   smallest task-scoped correction, run the cheap whitespace matcher
   consistency check and fresh discovery preflight, then make another bounded
   local attempt without asking the owner, up to the three-attempt recovery
   limit including the original failure. Use a new commit and clean candidate
   clone for each corrected attempt; number additional evidence roots
   `phase31-receipt-controls-03`, `-04`, and so on. Do not run the fingerprint
   or full workflow until this control passes. Keep each CTest and child cap;
   do not repeat an unchanged candidate or re-run the original failed
   invocation.
6. If it passes, resume the still-unspent checks in approved Plan 31-03:
   the `accuracycoin.input_fingerprint` check; the full
   `CMAKE_BUILD_PARALLEL_LEVEL=4 cmake --workflow --preset ci` with full
   AccuracyCoin enabled, capped at 1500 seconds; existing archive and moved-prefix report
   checks with their 90-second and 30-second caps; one normal fast-forward push;
   and one changed-head PR 77 CI attempt within its 1800-second ceiling.
   Continue the plan's conditional merge and resulting-main/release evidence
   checks only when their original gates pass. These are the existing unspent
   allowances and are not increased by this correction. If a local check fails,
   apply the owner's standing authority for one diagnosed local retest of that
   command; preserve every original failure and all per-attempt limits. The
   full workflow may run at most twice total. Do not retry a hosted run or
   expand the single approved changed-head CI allowance.

Run `44805689334`, its elapsed window, and the failed focused attempt on
`4a678422...` remain terminal. This plan adds no new hosted attempt, release,
receipt, rights or artifact-download authority. Plan 31-04 remains separately
gated.

## Required result

Record the exact changed commit/tree, one-file diff review, fresh discovery
comparison, every focused result and elapsed time. Continue the original
Plan 31-03 only after the changed-candidate control passes. Keep each failed
local attempt visible; continue only after diagnosis, a scoped fix and the
cheap preflight pass, within the stated finite retry bounds. Hosted CI stops
remain terminal.
