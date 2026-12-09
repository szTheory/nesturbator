# Phase 31 Plan 03 execution blocker

Recorded 2026-11-20.

## Local acceptance did not start

The reviewed Plan 31-03 local command exited in 2.014 seconds before reserving
an attempt, launching its child workflow, or starting CTest. Its captured log is
`build/phase31-evidence/local-workflow.log`; the supervisor record is
`build/phase31-evidence/local-workflow-supervisor.json`. No acceptance JSON,
Markdown, or work directory was created.

The producer dispatches every `MODE=local` invocation through
`pr_reset_observe()` unless `RESET_OBSERVE_CHILD` is set. That observer calls
`pr_reset_load()`, which requires historical `RESET_BASE` and `RESET_ROUTE`
values. The reviewed Phase 31 command intentionally supplies neither. Do not
add Phase 28 reset/observer flags or reuse a historical route: that would
change the reviewed scope and risks crossing preserved stops.

The change needed to proceed is a new reviewed scope for an explicit Phase 31
fresh-acceptance route, including a control that proves the historical reset
routes still reject unapproved attempts. After review, any retry must use a new
evidence path and retain the 30-minute outer cap, 1,500-second child cap, and
all existing fixture limits.

## Push-hook scope finding

The installed pre-push hook first ran `scripts/hygiene.sh --history --branches
--not --remotes`; that scan passed. Its next command,
`scripts/check_push_format.py`, checks 578 commits reachable from every
local-only branch and failed on old C/C++ snapshots from unrelated branches.
The Phase 31 candidate is four commits ahead of v0.1.14 and changes no C, C++,
or header files. Keep those historical branches and worktrees intact, and do
not bypass the hook. When release delivery is eligible, push from a dedicated
clean Git directory containing the verified remote refs and this candidate;
install and run the repository hook there so it checks the actual outgoing
candidate commits.

## Revised plan review and next action

Revised Plans 31-03 and 31-04 passed independent review. Plan 31-03 adds
explicit Phase 31 local and hosted candidate/main routes with exact-base
validation, rejects historical reset/observer variables on those routes, and
requires hosted title proof. Offline controls exercise the new dispatch and
confirm the legacy routes still stop before writes or live reads. It preserves
the 30-minute outer workflow cap, 1,500-second child cap and tighter configured
limits; any new local attempt uses
`build/phase31-evidence-repair-01`, leaving the failed evidence path intact.
Delivery uses a separate clean Git directory with the normal push hook enabled
and checks that the hook-selected commit set equals the actual outgoing
candidate commits.

Plan 31-04 reuses the exact pre-merge main reader proof. It will not rerun that
reader after publication because its title proof requires the release PR to be
open; missing, stale or mismatched proof stops dossier preparation. The receipt
remains one invocation, one 30-minute window, one rights fetch capped at 60
seconds, and terminal on failure with no retry. It requires separate direct
approval after its exact post-release dossier exists.

Current reviewed digests:

- Plan 31-03: `09f3fc5cc580a2c6ddfd92523f6e58c31cae14aaf07d70973a4249d0299029aa`
- Plan 31-04: `b331c43ab171333074efa1df67514304dc3aaa7d55b95b7f5bc42a1a14672500`

The owner approved preparing this revised scope, but direct approval of these
exact revised plan contents is still required before source changes or local
acceptance. Next command: `$gsd-autonomous --ws mmc2`. Running it approves this
exact reviewed set and resumes implementation through the release gates; it
does not waive the later separate receipt approval. No receipt fetch, source
edit, acceptance retry, hosted read, push or release has occurred since the
dispatch failure.

## Resolution and continuation status

The previous approval wait is resolved. The owner invoked
`$gsd-autonomous --ws mmc2`, approving the exact reviewed Plans 31-03 and
31-04. The dispatch repair was committed as
`cf70498ec7766ee5ccbf1523b269bf5597b70b61`; the clean candidate passed the
full local workflow and all 702 tests, and its three local archives passed the
archive checker.

The candidate was pushed with the normal pre-push hook and opened as PR 75
with the reviewed title, exact head and pinned `main` base. Its title workflow
and CI run `44759035464` attempt 1 passed; `CI required` completed at
15:11:46 UTC. The 30-minute workflow window ended at 15:11:09 UTC, so the
source-bound hosted candidate reader and merge have not run. Old overlapping
PRs 65 and 68 were closed as superseded, while their branches and all Phase 28
worktrees were preserved. No rights lookup or receipt attempt has occurred.

Continue from [the execution resume](31-03-EXECUTION-RESUME.md) and the
selected workstream state. The external local evidence is under
`build/phase31-evidence-repair-01`.

## Windows ARM64 CI diagnosis and targeted retry

Read-only diagnosis completed 2026-11-20. The retained run 44763046537 attempt
1 log has SHA-256
`00ed9b4ff6dded10df41e4c937b3adaa3f543c4a0fb8ff91b4f281231285c587`. Its
only non-aggregator failure was `provider.receipt.controls`, which hit its
registered CTest timeout of 15 seconds. The output shows the offline checks
continuing through the hosted-record controls and entering the final identity
checks when CTest stopped it; no assertion failure or product error was
reported. The other 685 of 686 tests passed.

The same unchanged test passed on the same Windows 11 ARM64 runner in candidate
CI run 44759035464 attempt 1, taking 11.71 seconds. The failure therefore
matches runner-time variance against a tight 15-second test cap, rather than a
source or assertion regression. PR 76 remains open at head
`682389e75fe248256f70e23cf98d26f044e232df`, with auto-merge disabled. After
this diagnosis, only the failed Windows ARM64 job and its `CI required`
aggregator were rerun on the exact same head; the new ARM64 job is
`136399490942`. No source change, local acceptance rerun, rights lookup or
receipt attempt was made. Preserve attempt 1 as a failed result and wait for
the targeted rerun before merging.

The targeted retry passed on run 44763046537 attempt 2 at the same PR head.
All 686 CTest entries passed, and `provider.receipt.controls` completed in
14.37 seconds against its existing 15-second cap. PR 76's exact title and
required checks were green before merge; it was squash-merged at 16:10:48 UTC
as `9bc313fcf4e128fb1655ec2d68759f0f33a82734` with the Conventional Commit
title `chore(main): release 0.1.15`. The ordinary CI workflow skipped this
generated release push as documented in `docs/releases.md`; the Nightly run
44770737380 is in progress and the Release workflow run 44770737538 is queued.
The Release workflow owns the required full CI on the exact release commit
and the gated publication job. No receipt or rights fetch was run.

## Current exact-head recovery and remaining handoff — 2026-11-21

This later recovery supersedes the earlier PR 77 failure state above. The
whitespace matcher was corrected, the candidate passed all local checks and
the single approved PR-head CI run 44852120216 plus PR-title run 44852120175
passed. The non-required Nightly run 44852120170 also passed. The complete
platform logs and timings are in `build/phase31-receipt-controls-02/`.

PR 77 still has a materially inaccurate body: it claims only two files, while
the exact approved delta has five. A first trigger assumption said a body edit
would start full CI. Exact candidate source inspection corrected that: CI
excludes `pull_request.edited`, the metadata-only title workflow includes it,
and Nightly's default activity types exclude it. Thus a body correction needs
only one new title check; it does not require a CI retry. The owner authorized
small plan adjustments and autonomous continuation, so the proposed body-only
correction is recorded at
`31-03-PR-BODY-RECONCILIATION.md`.

The original 30-minute push window expired at 02:16:11 UTC before the body edit
or title check began. The corrected follow-up awaits independent review on a
fresh autonomous re-entry. Use one fresh 300-second title-only operation
window, including queue time, with the existing five-minute job cap. Do not
rerun CI/Nightly, reopen run 44805689334 or cross the separately gated 31-04
receipt/rights boundary. The selected workstream STATE and execution-resume
record specify the exact next command and actor.

