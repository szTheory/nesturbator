---
status: independently reviewed; wording clarified; exact preflight complete
workstream: mmc2
phase: 31
plan: 03
created_at: 2026-11-21T02:09:00Z
source_head: 5a0fea61da895aa19c6de6cc3da772aba531671c
base_head: 9bc313fcf4e128fb1655ec2d68759f0f33a82734
tested_merge: 2d549a1f33e1dde9d63289ef7ed19cf9f465a29c
---

# Plan 31-03 PR description reconciliation

## Why this follow-up is needed

The exact source head and tested merge passed the single approved PR-head CI
run (44852120216) and PR title run (44852120175). The live ruleset checks
both contexts, and both are green. However, PR 77's description says the
change touches only tests/cmake/provider_receipt.cmake and docs/releases.md;
the exact diff touches five files. The reviewed Plan 31-03 treats that false
scope statement as a pre-merge stop.

The exact candidate's .github/workflows/ci.yml explicitly lists only opened,
synchronize and reopened for pull requests, and comments that metadata edits
must not restart expensive CI. The separate .github/workflows/pr-title.yml
does include edited, so the body correction triggers only a lightweight title
recheck. Nightly has no edited activity type and will not rerun. This is a
small, metadata-only adjustment to the original no-edit stop; it does not
renew the spent CI allowance or change source validation.

## Proposed exact PR body

> This repair restores the hosted release evidence reader when GitHub returns a typed empty PR association for an already-merged release PR run.
>
> - The release-stage reader validates the exact associated merged PR through the commit and PR detail records.
> - Closed-transport controls cover the successful writer path and malformed, mismatched, ambiguous, and time-ordering failures.
> - Candidate CI remains strict and release evidence responses stay unchanged.
> - The receipt control is serialized, and its registration fingerprint bindings match the current test inventory.
>
> Changed files:
>
> - docs/releases.md
> - tests/CMakeLists.txt
> - tests/accuracy/input-binding-v1.json
> - tests/cmake/accuracycoin_input_fingerprint.cmake
> - tests/cmake/provider_receipt.cmake
>
> Exact-source local qualification passed all 702 tests, the full AccuracyCoin campaign, and all three package archive checks. The exact PR head passed required CI and the PR title check.

## Bounded execution scope

1. Re-read the live PR 77, exact five-file list, base, head, tested merge, active
   ruleset and required-check status. Stop before editing if any identity or
   content differs from the pinned values above.
2. Run a cheap local consistency check that the proposed body lists exactly
   the live changed paths, with no duplicates or omissions.
3. Update only the PR body once. Do not push, force-push, edit the title, alter
   source, touch release metadata, or start Docker resources.
4. Bind exactly one attempt-1 PR title run to PR 77, the pinned source
   head/base/merge identity and the edited event. The title job retains its
   five-minute cap; do not open a fresh full-CI window. Confirm the existing
   successful CI required check remains attached to the same exact source and
   tested merge. If the title check fails, is canceled, times out, is missing,
   or has ambiguous identity, stop; do not retry or edit again. If an
   unexpected full CI or Nightly run appears, preserve it, diagnose the trigger
   and stop before merge rather than spending another workflow allowance.
5. Inspect the title-check timing and preserve its exact run record. Once it
   passes, refresh the live PR, ruleset, base/head/merge, existing CI required
   check and release state. Resume the original reviewed Plan 31-03 at its
   protected merge checks, subject to its still-current conditions and fresh
   per-operation windows.

This disposition supersedes only the original plan's no-edit clause for one
accurate PR body update and its required lightweight title check. The earlier
push window ended at 02:16:11 UTC; no body edit or title check was started in
that window. On fresh autonomous re-entry, use one new 300-second operation
window for the body edit and title-check queue/completion, bounded by the
project's 30-minute full-workflow cap and the title job's existing 5-minute
cap. If the exact bound title run is still active at that deadline, cancel only
that run after validating its PR/head/event/attempt identity; do not cancel an
ambiguous run. Do not reopen run 44805689334, rerun or renew the PR-head CI
allowance, waive the original resulting-main or publication gates, authorize a
source change, or authorize the separately gated receipt, rights lookup, or
public receipt overlay.

## Current evidence and recommendation

The completed PR-head CI took 10m49s; its three platform receipt controls took
5.88s (Intel macOS), 3.17s (Apple Silicon macOS) and 10.64s (Windows ARM64),
all below the unchanged 15-second cap. The separately triggered non-required
Nightly passed in 21m20s. Both runs are terminal; the prior 30-minute push
window ends at 02:16:11 UTC.

**Recommendation:** on fresh autonomous re-entry, apply this one PR-body-only
update and require its fresh title check to pass. The owner has explicitly
authorized routine plan adjustments and autonomous continuation through the
milestone; this metadata-only correction is within that direction. It retains
the already-green source CI on the unchanged head. No PR mutation or new
workflow is active now, and the current turn stopped at its 30-minute limit.

## Fresh re-entry review and exact preflight — 2026-11-21

Two independent reviewers passed the bounded body-only follow-up. The plan
review found no missing merge or resulting-main gates. The live-evidence review
confirmed PR 77 remains open at the pinned head and base, and its five changed
paths exactly match the body list. That reviewer caught one wording issue:
archive checks ran after the CTest workflow, so the body now says the complete
local qualification passed them rather than attributing them to the workflow.

At the pinned candidate, CI's pull-request activities are opened, synchronize,
and reopened; PR-title also includes edited. Nightly has a matching path filter
for `tests/CMakeLists.txt` but its default pull-request activities exclude
edited. GitHub documents that unspecified `pull_request` activity types default
to opened, synchronize, and reopened ([workflow event documentation](https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows#pull_request)). Thus only PR-title should start from the one body update. The active
main ruleset requires `CI required` and `PR title`, requires zero approvals,
and allows squash. Both existing required checks are green on the unchanged
candidate. No PR mutation or new run has started. This clears review and exact
preflight; the next action is the single authorized body update followed by
one edited-event title check inside a fresh 300-second window.
