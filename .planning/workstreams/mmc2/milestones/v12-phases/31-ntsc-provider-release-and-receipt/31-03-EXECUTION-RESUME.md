# Phase 31 Plan 03 execution resume

Updated 2026-11-21 04:04 UTC; current execution and next steps are at the top. The exact reviewed Plan 31-03 and Plan 31-04
digests are recorded in `31-03-BLOCKER.md`; their release workflow completed.
The post-release reader stopped because GitHub's successful PR 76 run record
now has an empty `pull_requests` array. The reader-repair addendum
`31-04-READER-REPAIR.md` passed independent plan review at SHA-256
`6e90532cde7cfee6859719861528d910fd26036800b39f3c59e5d7ad75c9943f`. The
owner directly approved the exact scope by invoking `$gsd-autonomous --ws mmc2`
after the digest had been presented in the prior conversation. This authorizes
the documented evidence substitution, source repair, bounded checks,
conditional repair PR merge, one supplemental reader observation, and package
artifact checks. It does not cover the separate receipt/rights work.

## Current execution — updated 2026-11-21 04:04 UTC

- PR 77's corrected five-path body is saved; the body-only event triggered title run 44856675997, which passed. PR 77 merged at 02:48:33 UTC as `aafa16f62a06f5cdadd70e504e95639bb2f5f0c5`; its main tree exactly matches the qualified candidate tree.
- Release run 44857873483 passed at 02:48:48 UTC with Release Please successful and conditional CI/publish skipped. The tag and release inventories remained unchanged, with v0.1.15 latest and no draft.
- Main CI 44857873454 and Nightly 44857873458 both passed on the exact merge. Nightly completed 03:03:30 UTC; its longest job, `suite-flake`, took 886 seconds, while `session-controls` took 647 seconds. Complete timings are in `build/phase31-receipt-controls-02/postmerge-nightly-jobs.json`; terminal run data is in `postmerge-nightly-final.json`.
- The shared resulting-main window was 02:48:26–03:18:26 UTC and expired. The supplemental reader and archive checks did not start.
- Reader identity preflight passed: PR 76's run list has one exact CI run, 44763046537 attempt 2; all 17 effective jobs and matching checks succeeded before the PR merged at 16:10:48 UTC; the commit-associated PR list and current PR detail both identify PR 76 with the pinned head/base/merge/title.
- The final pre-merge input `build/phase31-evidence-repair-01/release-evidence.json` remains SHA-256 `5bb9efee974853b770211a65e0cc9e08d9ebab6877103f2569250f7bb972e5aa`. The earlier source-bound snapshot `release-evidence-before-main.json` is a separate file at SHA-256 `febffffa8e0c4b7540ca7051b7e6952a3c69bf85c413b1ef6aeb840e95dd3406`.
- The pinned checkout log `build/provider-ci-checkouts/job-136366665365.log` is absent. Its recorded digest is `3b1965d8b17f7556c6346e718d57d57e2bd008a8261a2ad3f4758f1eec174db3`; the current raw GitHub response is 193,502 bytes with digest `63f3f41943217bf8e24f8e7dac22de43aa7ec203886969e3a57e194bb0815805`. Both fetch attempts are preserved under `build/phase31-reader-repair-01/preflight/log-captures`; attempt 01 was empty because `gh` rejected terminal escapes, and attempt 02 used the project's raw-log option but did not match the pinned hash. The retained title log paths are also absent. The exact preflight inventory is `build/phase31-reader-repair-01/preflight/reader-preflight-summary.json`.
- Independent source, evidence and scope reviews agree that the one-shot must not run while its retained title/checkout proof paths fail their exact digests. Do not rewrite or substitute those bytes/hashes. No source change, CI rerun, reader invocation, archive download, receipt or rights action occurred in this continuation.

## Recovery discussion handled — updated 2026-11-21 04:04 UTC

The owner selected a bounded search for byte-identical copies first. If none are
available, prepare a separately reviewed route that treats current logs as new
evidence with new digests and independent run/job/check/PR/commit identity
checks. Keep the original `release-evidence.json`, all original log hashes and
the failed observation unchanged; store any recovered or newly captured bytes
in a separate supplemental record. The current captured checkout log parses
to the expected tested merge SHA, but its digest differs from the frozen pin.
Both title-log paths remain absent. See the new recovery decision in
`31-CONTEXT.md` and its decision record in `31-DISCUSSION-LOG.md`.

No exact-log refetch, reader, archive download, receipt, rights action, source
change or CI run started in this discussion. The 02:48:26–03:18:26 UTC window
remains expired, and run `44805689334` remains terminal. This discussion does
not renew any one-shot allowance or authorize execution. Plan 31-04 receipt,
rights and overlay remain separately gated.

## Next steps

Next command: `$gsd-plan-phase 31 --ws mmc2`. It plans the exact-log search and the separately reviewed supplemental-evidence route if exact bytes remain unavailable; it does not authorize the reader, archive download, receipt or rights work. The owner acts next by starting planning. Context may be cleared first because the selected workstream STATE and this resume file contain the current stop and next action, and `31-CONTEXT.md` contains the decisions.

## Latest execution checkpoint — 2026-11-20 18:42 UTC

The approved repair is committed in `build/phase31-reader-repair-01/source`,
branch `phase/31-reader-repair-recovery`. Candidate commit/tree:
`40a648ca77771e8e4de3b5b34f9f3b20fc27d882` /
`619644f45115e0e1079b65a5c7b52e0be0b12e22`; reader SHA-256:
`33cc4e86b4e8090c015ff77e1f28c6a9cd45eb14440cbc439661cee1d43d230e`. The
only changed source paths are `tests/cmake/provider_receipt.cmake` and
`docs/releases.md`. The targeted `provider.receipt.controls` test passed 1/1 in
5.35 seconds with its 15-second cap. The configured suite contains 702 tests
with AccuracyCoin full campaign enabled. Final independent code and integrity
reviews found no remaining blocker.

The fixture now exercises the production hosted release writer for the empty
association fallback, preserves the original run/list/detail/title inputs,
persists the checked run creation time and response, rejects malformed and
ambiguous records, accepts unrelated unmerged PR rows with null merge fields,
preserves at-merge title proof after later metadata edits, removes stale
fallback linkage on a direct association, and checks a failed hosted stage
leaves its evidence input unchanged. Focused failure logs 01–08 and the final
passing log are retained under `build/phase31-reader-repair-01/`.

The original pre-merge evidence and post-merge observation hashes remain
`5bb9efee974853b770211a65e0cc9e08d9ebab6877103f2569250f7bb972e5aa` and
`d5bfec51a046088f3d52653eb5b749fa35a7deac0a1a0166a4899c6723ae2200`. The
one-shot full `cmake --workflow --preset ci` has not started. No push, PR,
hosted check, merge, supplemental reader, package download, receipt or rights
operation has started. The current 30-minute window has less time remaining
than the previously measured eight-minute local workflow, so the one-shot stays
unspent. The owner acts next by starting a fresh window with
`$gsd-autonomous --ws mmc2`; the reviewed addendum is still the only authorized
scope, and receipt/rights work remains separately gated.

## Latest checkpoint — 2026-11-20 19:20 UTC

In the fresh window started at 18:49:20 UTC, final review of the initial repair
found additional source issues. The isolated checkout remains at commit
`40a648ca77771e8e4de3b5b34f9f3b20fc27d882` with an uncommitted two-file diff
in `tests/cmake/provider_receipt.cmake` and `docs/releases.md`. The corrections
preserve exact retained log bytes, validate JSON run/release field types,
recheck run id/attempt/head after reading the effective jobs list, retain raw
merged-PR detail exactly, and constrain the child failure marker to its work
directory. The effective jobs list is intentional: the reviewed addendum allows
successful jobs carried forward across a rerun; the post-read identity check
guards against attempt drift.

The current diff passes `git diff --check`; `provider.receipt.controls` passes
1/1 in 2.67 seconds with its 15-second timeout. The original evidence hashes
still match `5bb9efee974853b770211a65e0cc9e08d9ebab6877103f2569250f7bb972e5aa`
and `d5bfec51a046088f3d52653eb5b749fa35a7deac0a1a0166a4899c6723ae2200`.
Scoped code review of the final diff found no remaining actionable blockers.
Updated independent integrity review is pending. The 30-minute window expired
at 19:19:20 UTC before the measured eight-minute full workflow could fit, so do
not start it in this window; the approved one-shot remains unspent.

Next actor is the owner, who starts a fresh window with
`$gsd-autonomous --ws mmc2` after this window ends. Re-entry should finish the
pending integrity review, commit the corrections once clear, then run the single approved
`cmake --workflow --preset ci` and continue only within the addendum. No push,
PR, hosted check, merge, supplemental observation, asset download, receipt or
rights action has started. Receipt/rights work remains separately gated.

## Latest checkpoint — 2026-11-20 19:27 UTC

The final reader repair is committed in the isolated checkout
`build/phase31-reader-repair-01/source`, branch
`phase/31-reader-repair-recovery`, at commit
`4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c`, tree
`92bb176edd20351c46c4ed45872a56e340946d38`. Only
`tests/cmake/provider_receipt.cmake` and `docs/releases.md` changed. Both the
scoped code review and independent integrity review found no remaining
blockers. The checkout is clean.

The final capture path writes raw job logs to a fresh temporary file, validates
the checkout, then promotes the bytes with `NO_REPLACE`; reused retained logs
must have an exact SHA-256 match. Typed run/release fields, run-attempt drift
checks around the effective jobs list, raw merged-PR detail preservation, and
contained child markers are also covered. The final focused
`provider.receipt.controls` run passed 1/1 in 3.23 seconds, and
`git diff HEAD^ --check` passed. The original pre-merge and post-merge
observation evidence hashes are unchanged.

The 30-minute window that started at 18:49:20 UTC ended at 19:19:20 UTC before
the measured eight-minute `cmake --workflow --preset ci` could fit. That
one-shot remains unspent. No push, PR, hosted check, merge, supplemental reader,
asset download, receipt or rights action has started. On re-entry, recheck the
candidate and protected inputs, then run the single approved full workflow
before continuing only within the addendum. The owner starts the fresh window
with `$gsd-autonomous --ws mmc2`; receipt/rights work remains separately gated.

## Latest checkpoint — 2026-11-20 20:06 UTC

The approved local `cmake --workflow --preset ci` passed all 702 tests with the
full AccuracyCoin campaign, and all three local archives passed their checks.
The repair candidate is commit `4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c`,
tree `92bb176edd20351c46c4ed45872a56e340946d38`. PR #77 is open at that exact
head, based on `9bc313fcf4e128fb1655ec2d68759f0f33a82734`; its title and
hygiene checks passed.

The sole authorized PR-head CI run, `44805689334`, did not pass. macOS Intel
test `provider.receipt.controls` hit its registered 15-second timeout and was
reported at 15.05 seconds before reaching the later hosted-control section.
The same test passed in 10.29 seconds on macOS ARM64 and 13.28 seconds on
Windows ARM64. At the active 30-minute deadline, macOS Intel was still running;
the exact workflow was canceled. GitHub recorded the Intel job as cancelled
and the `CI required` aggregate as failed. Logs and hashes are in
[the CI outcome record](31-03-REPAIR-PR-CI-FAILURE.md).

The PR-head allowance is spent. No retry, replacement dispatch, new-window
extension, merge, supplemental release observation, asset download, receipt
or rights operation is authorized by the existing addendum. Continue only
after a new reviewed recovery scope is approved. The next command is
`$gsd-discuss-phase 31 --ws mmc2`; it captures the runtime-fix decision before
planning another bounded attempt. The owner can clear context first; the
selected workstream STATE and this resume file contain the current status.
Pending discussion: define a runtime optimization for `provider.receipt.controls`
that preserves the 15-second CTest cap and all existing controls, then review
the exact new qualification scope.

Read-only recheck at 2026-11-20 21:48 UTC confirms PR #77 is still open and
blocked at the same head and base, with auto-merge disabled. The isolated
source checkout remains clean at commit
`4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c`; no new hosted action started.

## Recovery discussion and plan review — 2026-11-20 22:50 UTC

The pending `provider.receipt.controls` recovery discussion is complete. The
decision record is in [31-CONTEXT.md](31-CONTEXT.md), and its audit trail is in
[31-DISCUSSION-LOG.md](31-DISCUSSION-LOG.md). Keep the one CTest entry, its
15-second cap and every assertion. The reviewed recovery reduces duplicate
reader-control setup, keeps negative cases independent, uses the closed
transport and unchanged-input check, rejects timeout strings as child failures,
and serializes this CTest. Since `RUN_SERIAL` touches pinned control files, the
exact plan includes only the necessary hash-binding changes across four source
paths.

The residual-only [Plan 31-03](31-03-PLAN.md) passed independent review at
SHA-256 `9e59de539528851932daa6c5e504d54a5f810386d436d1d36da59a4beea3db92`.
The old publication plan is preserved byte-for-byte in
[31-03-PUBLICATION-HISTORY.md](31-03-PUBLICATION-HISTORY.md), and 31-04 remains
unchanged. Review found no blockers and one inherited warning in completed
Plan 31-01 about a dynamic `$PWD` path; that historical plan remains untouched.
The exact plan allows one new PR-head CI run only on a changed head, retains the
existing time caps, and keeps run `44805689334` and its elapsed window terminal.
It includes the already approved release-neutral merge and unspent resulting-
main/reader/archive checks; receipt and rights remain separately gated by
31-04. No source edit, test, build, push or hosted action occurred during this
discussion and planning pass.

**Stopped at:** awaiting direct owner approval of the exact Plan 31-03 digest.
Before that approval, do not edit source, run tests/builds, push, trigger hosted
CI, merge, or start receipt/rights work.

**Next actor:** the owner. Run `$gsd-autonomous --ws mmc2` to approve this exact
reviewed recovery scope and continue autonomously within its limits. It does
not restart run `44805689334` or its expired window, and it does not approve
the separate 31-04 receipt/rights operation. You may clear context before
running it; STATE and this resume file contain the plan digest, stop and next
action.



## Approved recovery execution — 2026-11-20 23:21 UTC

The owner invoked $gsd-autonomous --ws mmc2 after the reviewed Plan 31-03
digest was presented. This is direct approval of that exact plan only; its
15-second test cap, 10-second child cap, 1500-second full local workflow cap,
1800-second hosted ceilings and one-attempt limits remain binding. Run
44805689334 and its elapsed window remain terminal.

The selected source checkout remains clean at old head
4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c before this recovery patch. The
four reviewed paths are now modified in that isolated checkout, with exact
registration and AccuracyCoin fingerprint hashes matching the plan. Static
byte derivation, git diff --check, and comparison of production validation
and fixture-transport function bodies passed. Independent standards review
reported no documented-standard violations; a possible duplicate selector
guard was consolidated into one wrong_checkout_child flag and the reviewer
confirmed the selector behavior is unchanged. Independent spec review found no
missing requirements or scope creep. No test, configure, build, commit, push or
hosted action has started.

Next: finish source review; commit only the four reviewed paths with the normal
hook and noreply identity; create the fresh clean candidate clone; compare CTest
discovery before spending the single focused receipt and fingerprint checks.
Then run the one approved full local workflow. Receipt and rights remain
separately gated by Plan 31-04.

## CTest discovery guard and recovery handoff — 2026-11-20 23:40 UTC

The source candidate is committed and clean at
`4a678422a79a12f1402708278fccb2655e15cf89`, tree
`67d4cec8d6cdb66019221f2b435db2e567ad6169`. Its initial CTest discovery has
702 tests, but the strict preflight found one command mismatch in
`hygiene.push_format.controls`: the retained baseline selects
`/usr/bin/python3` (Python 3.9.6), while the fresh clone selected
`/opt/homebrew/bin/python3` (Python 3.14.4). All test names, remaining
commands, fixtures, caps and normalized discovery metadata match; the only
property difference is the planned `RUN_SERIAL TRUE` on
`provider.receipt.controls`. See
`build/phase31-receipt-controls-01/ctest-discovery-blocker.json` and the
preserved discovery captures. No focused test, build, full workflow, push, or
hosted action started. The Python 3.14 result must not be treated as equivalent
to the retained 3.9 command.

The original exact Plan 31-03 requires stopping when any CTest command changes.
The bounded correction plan therefore needs its own direct approval. It passed
independent plan review and CMake configuration review at SHA-256
`afb9964f168346d51b8388f783654df8d588fba2c198b5e3f03c5df3429bec67`. Its
scope is one configure of the owned candidate using
`-DNESTURBATOR_PYTHON=/usr/bin/python3` and one fresh discovery capture, with
60 seconds combined. It preserves the original capture and allows continuation
through the already approved Plan 31-03 checks only if the 702-test comparison
passes. It authorizes no tests/builds in the correction step and no additional
hosted attempt. Run `44805689334` and its elapsed window remain terminal.

**Stopped at:** awaiting direct approval of the exact interpreter recovery
plan above. No action is running automatically.

**Next actor:** the owner. Run `$gsd-autonomous --ws mmc2` to approve the
reviewed recovery plan, authorize its one local configure and discovery
capture, and resume the still-unspent approved Plan 31-03 checks only if the
guard passes. You may clear context first; the selected workstream STATE and
this resume file contain the decision, exact digest, limits, and next action.

## Focused receipt assertion recovery — 2026-11-21 01:04 UTC

The interpreter recovery configure/discovery passed in 0.218 seconds. Its
strict comparison passed all 702 names, commands, fixtures, caps and normalized
metadata, with only the planned `RUN_SERIAL TRUE` delta. The exact Python 3.9
CTest capture and comparison are in `build/phase31-receipt-controls-01/`.

The first focused `provider.receipt.controls` attempt on candidate
`4a678422a79a12f1402708278fccb2655e15cf89` failed in 1.248 seconds (CTest exit
8). Its child returned numeric exit 1 with the exact intended checkout
mismatch and both hashes; CMake wrapped the fatal diagnostic across lines, so
the parent assertion did not match. The logs and marker are preserved. Do not
rerun that candidate.

The owner approved the narrow whitespace-normalization fix and then explicitly
authorized bounded local tests and diagnosed retests without per-attempt
approval. The current reviewed recovery plan is
[31-03-ASSERTION-RECOVERY-PLAN.md](31-03-ASSERTION-RECOVERY-PLAN.md), SHA-256
`48609cd04537786223a151bf9dec66ee81fcbe61f8cebe639adcfa211ecc3476`. It has
finite recovery bounds: at most three focused receipt-control invocations
including the spent original; at most two attempts for each other local check;
and at most two full local workflows. Each retest requires preserving the
failure, a distinct diagnosis, a scoped fix and a cheap preflight. The exact
15-second CTest, 10-second child, 1500-second full-workflow, 90-second archive,
30-second provider-report and 1800-second hosted limits remain. No additional
hosted attempt is authorized; run `44805689334` and its elapsed window remain
terminal.

The source correction is only whitespace folding before the existing exact
mismatch match. `git diff --check`, production-function byte identity, a
one-file diff review and an offline CMake matcher preflight passed. A fresh
candidate and configure/discovery capture are next; then run the focused check.
If it passes, continue the unspent fingerprint, full local qualification and
release route. Before push, complete every supported local check on the exact
commit. Plan 31-04 receipt and rights work remains separately gated.

**Current status at this historical checkpoint:** the assertion fix and changed-candidate test had not started; the later checkpoint below supersedes this status.


## Changed-candidate local checks — 2026-11-21T01:21:48Z

The whitespace-normalization correction is committed in the isolated checkout
at `5a0fea61da895aa19c6de6cc3da772aba531671c`, tree
`a671365b61d0b4937880379dd7a7183d83bd4db9`, with a clean working tree. The
three planned registration/fingerprint bindings match their exact reviewed
SHA-256 values. Full AccuracyCoin is enabled and `/usr/bin/python3` (3.9.6) is
pinned. Fresh configure/discovery completed in 1.179 seconds; the strict
comparison passed all 702 tests, matching commands, fixture closure, caps and
metadata with only the planned receipt `RUN_SERIAL TRUE` change.

On this exact candidate, `provider.receipt.controls` passed 1/1 in 2.433
seconds under its 15-second CTest and 10-second child caps. All receipt
self-test stages completed, including hosted controls; the scratch directory
was cleaned. `accuracycoin.input_fingerprint` passed 1/1 in 0.233 seconds under
its 30-second test cap. Source and evidence reviews independently passed; a
separate plan preflight reviewer confirmed the full local workflow is authorized
and no technical precheck remains. The retained comparison report records the
baseline digest and PASS; the raw baseline discovery is not duplicated in this
new evidence root, and the review did not recompute it from raw baseline bytes.
These are offline structural controls and do not establish live provider
integration.

Evidence: `build/phase31-receipt-controls-02/focused-provider-receipt.json`,
`build/phase31-receipt-controls-02/accuracycoin-input-fingerprint.json`,
`build/phase31-receipt-controls-02/fingerprint-preflight.json`,
`build/phase31-receipt-controls-02/ctest-discovery-python39-comparison.json`,
and `build/phase31-receipt-controls-02/source-identity.json`.

**Next:** start the one remaining full `CMAKE_BUILD_PARALLEL_LEVEL=4 cmake
--workflow --preset ci` qualification on this exact candidate, with full
AccuracyCoin enabled and a 1500-second cap. If it passes, run the existing
three-archive and moved-prefix profile checks (90- and 30-second caps), then
revalidate PR 77 and continue through the one approved changed-head CI route.
Keep run `44805689334` terminal. Do not start receipt/rights work outside its
separate exact-plan gate.


## Full local workflow started — 2026-11-21 01:22 UTC

The exact-candidate local workflow started at 01:22:29.985752 UTC on head
`5a0fea61da895aa19c6de6cc3da772aba531671c` / tree
`a671365b61d0b4937880379dd7a7183d83bd4db9`. It runs
`CMAKE_BUILD_PARALLEL_LEVEL=4 cmake --workflow --preset ci` with full
AccuracyCoin enabled. Supervisor PID/process group is 91194; the strict
1500-second deadline is 01:47:29.985752 UTC. stdout and stderr are captured
under `build/phase31-receipt-controls-02/full-ci-workflow.*.log`, with live
metadata in `full-ci-workflow.json`. At the last observation, build completed
and CTest had started, with 26 of 702 entries already passing.

Do not start another workflow or any Docker resources. Inspect job/test timing
and failures at completion. If it passes, run the existing archive (90-second)
and moved-prefix provider-report (30-second) checks on this exact source/build,
then continue the approved PR route while keeping run `44805689334` terminal.


## Exact-candidate local qualification complete — 2026-11-21T01:42:06Z

The bounded workflow finished PASS at 01:29:44 UTC in 434.663 seconds, well
under its 1500-second limit. It ran `CMAKE_BUILD_PARALLEL_LEVEL=4 cmake
--workflow --preset ci` on commit
`5a0fea61da895aa19c6de6cc3da772aba531671c` / tree
`a671365b61d0b4937880379dd7a7183d83bd4db9`, with full AccuracyCoin enabled.
All 702 tests passed; CTest took 428.17 seconds and
`accuracycoin.campaign` took 7.58 seconds. The serialized
`provider.receipt.controls` took 2.66 seconds in the suite (2.433 seconds in
the focused run). The full-suite log's slowest test was the existing
`retroarch.session.controls` at 245.47 seconds. The trace establishes the
receipt test's actual time, but does not isolate a counterfactual scheduling
penalty from a parallel run; no separate avoidable CI work was found in the
approved scope.

The exact one fresh moved-prefix gameplay report passed
`provider_profile.cmake` contract mode in 0.040 seconds. The three v0.1.15
library, libretro and runner archives passed `check_archives.cmake` in 4.217
seconds; their recorded hashes remained unchanged. Source stayed clean at the
qualified commit. Two independent post-run reviewers confirmed the workflow,
protected campaign, report and archive evidence. `act` 0.2.87 is present, but
its Docker Linux jobs cannot reproduce the failed macOS Intel lane or hosted
Windows/macOS variants. No Docker replay was started and no containers, images
or volumes were created. A local act replay would duplicate the full suite
without covering the unresolved platform-specific risk.

Evidence: `build/phase31-receipt-controls-02/full-ci-workflow.json`,
`full-ci-workflow.stdout.log`, `post-workflow-preflight.json`,
`post-workflow-checks.json`, `archive-check.stdout.log`,
`moved-prefix-provider-profile.stdout.log`, and the three archive hashes in
`post-workflow-preflight.json`.

Read-only PR recheck reports PR 77 open, not draft, mergeable, auto-merge off,
base `9bc313fcf4e128fb1655ec2d68759f0f33a82734`, title
`chore(ci): recover merged release PR evidence`, and old head
`4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c`. The candidate adds exactly two
commits and four approved test paths over that head; no C/C++ implementation
path changed. Before push, the isolated clone must replace its local-source
origin with the canonical remote, fetch only main and this PR branch, verify
the exact diff, and set `core.hooksPath=.githooks` so the normal hygiene/format
push hook runs. The old PR CI run `44805689334` stays terminal.

The current PR description still names only the original two reader files;
the newly approved test-binding edits add three paths. Editing PR metadata would
trigger the workflow's `edited` event, conflicting with the approved single
changed-head CI attempt. A bounded plan review is checking whether this
pre-existing description is a merge blocker; do not edit the PR or create an
extra hosted run while resolving that check.


## Pre-push decision — 2026-11-21T01:45:42Z

The dedicated push clone passed the final read-only guard. Canonical GitHub
`origin` is configured, and its fetched `main` and PR branch match the live PR
base `9bc313fcf4e128fb1655ec2d68759f0f33a82734` and old head
`4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c`. `NEW_HEAD` is the exact clean
commit `5a0fea61da895aa19c6de6cc3da772aba531671c`, tree
`a671365b61d0b4937880379dd7a7183d83bd4db9`; the old head is its ancestor.
The two unpublished commits are exactly `4a678422...` and `5a0fea6...`; their
diff contains only the four approved test paths and no C/C++ implementation.
`git diff --check` passes. `core.hooksPath=.githooks` and the generic noreply
identity are set in this isolated clone so the normal hygiene/format hook runs
on the push. Details are in `build/phase31-receipt-controls-02/pre-push-identity.json`.

An independent plan review found the existing PR body states that the PR
touches only `tests/cmake/provider_receipt.cmake` and `docs/releases.md`; the
approved recovery adds three test-binding/registration paths. The one approved
push is still in scope, but merging with that materially inaccurate sentence is
a hard stop. Editing the body fires the workflow's `pull_request.edited` event
and risks using an extra hosted run; no trigger-free correction is in the
approved scope. Preserve the single changed-head CI allowance, do not edit the
PR now, and do not merge unless a new disposition resolves the body. The user
need not act before the approved push and CI proceed.

The repository skill's `scripts/ci_monitor.cjs` is absent from both the
checkout and installed skill roots. Use the connected GitHub integration for
read-only run/job monitoring as the available fallback; do not dispatch or
retry. Run `44805689334` remains terminal.


## Exact-head hosted checks complete; metadata correction queued — 2026-11-21T02:20:03Z

The single authorized push updated PR 77 to exact head
`5a0fea61da895aa19c6de6cc3da772aba531671c`, tree
`a671365b61d0b4937880379dd7a7183d83bd4db9`, over base
`9bc313fcf4e128fb1655ec2d68759f0f33a82734`. All three triggered hosted runs
are terminal success: required CI `44852120216` (started 01:46:18, completed
01:57:07 UTC, 10m49s), PR title `44852120175` (7 seconds), and path-filtered
non-required Nightly `44852120170` (completed 02:07:38 UTC, 21m20s). The CI
run tested merge commit `2d549a1f33e1dde9d63289ef7ed19cf9f465a29c`. The live
main ruleset requires `CI required` and `PR title`; both checks passed. It
requires no review approvals and allows squash only.

The receipt control passed on Intel macOS in 5.88 seconds, Apple Silicon macOS
in 3.17 seconds, and Windows ARM64 in 10.64 seconds, below the unchanged
15-second cap. Complete job logs are saved under
`build/phase31-receipt-controls-02/hosted-logs/`; their SHA-256 values, all run
job timings, the live ruleset and release snapshot are in
`build/phase31-receipt-controls-02/hosted-run-review.json`. Evidence integrity
preflight passed. Nightly's randomized three-pass suite took 21m18s and its
Intel session job took 9m21s; all Nightly lanes succeeded. No Docker resources
were created.

Read-only pre-merge checks confirmed the latest immutable release is v0.1.15
at the current base/tag commit. No Release Please PR is open. PR 77 remains
open and mergeable, but its body says only `tests/cmake/provider_receipt.cmake`
and `docs/releases.md`, while the live diff has five files. No source,
workflow, tag or release content changed in this recovery.

The initial blocker analysis assumed the body edit would trigger full CI. A
cheap exact-candidate workflow check corrected that: `.github/workflows/ci.yml`
triggers only on opened/synchronize/reopened and explicitly says metadata edits
must not restart full CI; `.github/workflows/pr-title.yml` includes edited;
Nightly does not include edited in its default pull-request event types. The
proposed exact body in
`31-03-PR-BODY-RECONCILIATION.md` lists precisely the five live changed paths.
The owner authorized small plan adjustments and autonomous continuation, so
the follow-up is limited to this body-only correction and one fresh PR-title
check. The old `44805689334` failure stays terminal; do not rerun source CI or
Nightly. Independent review of the corrected follow-up is pending because the
reviewers found that the old 30-minute window had already expired.

The push window ended at 02:16:11 UTC with no PR edit or title check active.
Start a new autonomous turn with the command below. It must first complete
independent review and exact identity preflight, then use one fresh 300-second
window (including title-check queue time), also bounded by the five-minute job
cap and 30-minute full-workflow limit. If that exact title run remains active
at its deadline, cancel only that run after verifying PR/head/event/attempt;
never cancel an ambiguous run. On success, continue the original reviewed
Plan 31-03 merge, resulting-main CI and Release no-publication checks. Plan
31-04 receipt, rights and overlay remain separately gated.

**Next actor:** the owner, by starting a fresh autonomous continuation. No
additional approval is needed for this body-only correction or its short title
check under the owner's current direction.


## Post-push changed-head runs — 2026-11-21T01:50:17Z

The single approved push completed at 01:46:11 UTC; the branch head is still
exactly `5a0fea61da895aa19c6de6cc3da772aba531671c`. PR title run
`44852120175` passed. Required CI run `44852120216` is in progress at
01:50:17 UTC and matches the exact PR head, attempt 1, PR 77 and base
`9bc313fcf4e128fb1655ec2d68759f0f33a82734`. Its Linux vector inventory,
performance, hygiene, and both no-FP jobs passed. The six build lanes, ASan,
RetroArch E2E, and Linux/macOS session-control jobs remain active. Started
steps are progressing; there is no observed failed job.

The same push also triggered Nightly run `44852120170` because the approved
diff touches paths listed in `.github/workflows/nightly.yml`. That workflow
states its PR-triggered nightly lanes are outside `CI required`; ROM-loader,
state-loader and execution fuzz, MMC3 oracle, and full-vector jobs passed.
Suite-flake and session-control jobs remain active. Do not retry either run.
The original 30-minute operation window ends at 02:16:11 UTC.

After both records are terminal or the approved window closes, inspect exact
job and step timings, required-context status, artifacts, and any failures.
Then refresh PR identity and evaluate merge gates. Do not edit the materially
inaccurate PR body or merge while that scope mismatch remains unresolved; an
edit triggers another workflow event outside the single-run scope. Plan 31-04
receipt and rights actions remain separately gated.


## Body correction and updated no-publication review — 2026-11-21 02:40 UTC

The fresh follow-up was independently reviewed by a plan reviewer and a live
evidence reviewer. Both passed. The evidence reviewer corrected one wording
detail: archive checks ran after the CTest workflow, so the exact body now says
the complete local qualification passed all 702 tests, the AccuracyCoin
campaign, and all three archives.

Before mutation, PR 77 was rechecked at exact head
5a0fea61da895aa19c6de6cc3da772aba531671c, base
9bc313fcf4e128fb1655ec2d68759f0f33a82734, title
chore(ci): recover merged release PR evidence, tested merge
2d549a1f33e1dde9d63289ef7ed19cf9f465a29c, and the exact five-path diff. The
active main ruleset required CI required and PR title, zero approvals and
squash. Both required checks were green. The v0.1.15 tag is a lightweight ref
pointing directly to the unchanged published source commit.

The one PR-body update began at 02:34:48 UTC. Its only new workflow was title
run 44856675997, attempt 1, on the pinned PR head; created 02:34:55 and
completed success at 02:35:03 UTC. The job ran about four seconds and the run
completed eight seconds after creation, inside the fresh 300-second cap. No CI
or Nightly run was triggered; existing required CI remains green. The corrected
body and PR identity are captured in
build/phase31-receipt-controls-02/body-update-preflight.json.

A refreshed release-neutral proof at
build/phase31-receipt-controls-02/premerge-release-review.json confirms the PR
delta, unchanged main/tag/release config, no commit after v0.1.15, no open
Release Please/autorelease PR, no active Release workflow, no draft release,
and the current exact required checks. An initial cheap guard stopped because
it expected an annotated tag's peeled ref; GitHub reports v0.1.15 as a
lightweight tag. The failed guard is retained in
premerge-guard-attempt-01.json; its corrected direct-ref check passed.
Independent review of the refreshed proof is pending before merge. No merge,
main workflow, new publication, supplemental observation, asset download,
receipt or rights action has started. The old run 44805689334 remains terminal.

Next action on re-entry: finish independent review, perform the immediate
pre-merge refresh, then use one new 1800-second window for the exact squash
merge and resulting-main CI/Release no-publication gates. Continue only through
the Plan 31-03 evidence already approved; the separate Plan 31-04 receipt,
rights lookup and overlay remain gated.


## Independent no-publication review passed — 2026-11-21 02:43 UTC

Two independent reviewers passed build/phase31-receipt-controls-02/
premerge-release-review.json. They confirmed its current PR identity and body
hash, exact five-path PR delta and exact four-path extension from the old PR
head, merge-ref parents, active ruleset and green required checks. They also
confirmed the direct lightweight v0.1.15 tag and main match, release config
blobs are unchanged, there are 16 published releases with no drafts, and no
Release Please/autorelease PR or active Release workflow exists. No publication
risk or missing Plan 31-03 merge gate was found.

The ruleset enables extra approval for unattributed Copilot PRs but sets the
required approval count to zero. GitHub documents that this extra approval only
applies when the required count is nonzero
(https://docs.github.com/en/rest/repos/rules). The current PR therefore needs
no approval.

The body update and title operation evidence is in
build/phase31-receipt-controls-02/body-update-preflight.json; the title run
44856675997 passed in eight seconds after creation. Full pre-merge tag refs and
release inventory digests are recorded in
build/phase31-receipt-controls-02/premerge-release-review.json.

Next step: perform the immediate exact identity, check, ruleset, base/tag,
release workflow, Release Please and tag/release inventory refresh. If those
conditions still match, use one fresh 1800-second window for the guarded
squash merge and the resulting-main CI and Release no-publication checks.


## Final pre-merge refresh passed — 2026-11-21 02:48 UTC

The plan and live-evidence reviewers both passed the release-neutral merge
proof. GitHub's active main ruleset allows squash, requires CI required and PR
title, and specifies zero approvals. It also has the extra-approval flag for
unattributed Copilot changes; GitHub documents that this only adds an approval
when the configured approval count is nonzero
(https://docs.github.com/en/rest/repos/rules), so zero remains no approval
requirement.

The immediate final snapshot is
build/phase31-receipt-controls-02/premerge-final-recheck.json. At 02:47:45 UTC
it revalidated PR 77's exact body hash, five paths, candidate head, base,
tested-merge SHA and parents; the four-path test delta; the green CI required
and new title checks; active rules; main and lightweight v0.1.15 tag; all 16
tag refs and 16 published release records; release-config/workflow/manifest
blobs; manifest version 0.1.15; pinned Release Please action; no new
Release workflow run; and no Release Please/autorelease PR. Main and tag
inventories match the separately reviewed snapshot. No pre-merge condition
drifted.

Next: begin one fresh maximum-1800-second operation window at the normal
expected-head squash merge, using subject chore(ci): recover merged release PR
evidence and body Repair post-merge CI evidence collection. Then verify the
resulting tree and observe only the exact main CI and Release no-publication
runs within that window. The supplemental reader and archive checks retain
their distinct original caps. Receipt, rights and public overlay work remain
gated.


## Protected merge and Release no-publication result — 2026-11-21 02:52 UTC

The exact-head squash merge succeeded at 02:48:33 UTC. PR 77 merged as
aafa16f62a06f5cdadd70e504e95639bb2f5f0c5 with the planned subject and body,
one parent at the pinned main base, and tree
a671365b61d0b4937880379dd7a7183d83bd4db9. The resulting tree exactly matches
the fully qualified source candidate.

Release run 44857873483 passed at 02:48:48 UTC on the exact resulting commit.
The release-please job passed; auto-merge, conditional ci and publish jobs
skipped. The complete tag inventory and release inventory match the
pre-merge snapshots: 16 refs and 16 published releases, latest v0.1.15, no
drafts, no new tag or Release Please PR. Details and the exact pre/post hashes
are in build/phase31-receipt-controls-02/postmerge-release.json.

Main CI run 44857873454 and automatically triggered main Nightly run
44857873458 are active on the exact merge commit. The shared approved
resulting-main window began at 02:48:26 UTC and expires at 03:18:26 UTC.
No manual workflow dispatch or retry occurred.

Next: monitor both exact runs and inspect their step timing. After required
main CI passes and Nightly is terminal, perform only the already approved
Plan 31-03 supplemental v0.1.15 observation and archive/attestation checks
within their one-shot and per-operation limits. Stop before separately gated
Plan 31-04 receipt, rights and overlay operations.
