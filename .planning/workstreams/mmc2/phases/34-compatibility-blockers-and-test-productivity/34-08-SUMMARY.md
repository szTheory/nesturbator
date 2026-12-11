---
phase: 34-compatibility-blockers-and-test-productivity
plan: "08"
subsystem: release-verification
tags: [ci, release, hosted, attestation, receipt, published]
status: complete

requires:
  - phase: 34-compatibility-blockers-and-test-productivity
    plan: "07"
    provides: exact local candidate eb5df66 (707/707) and the Game Genie evidence
provides:
  - Hosted candidate identity and timings for PR #99 / run 48692216615
  - Resulting-main CI identity and timings for run 48706487889
  - Release PR and release-source records for runs 48706726683 and 48727866130 (attempts 1-3)
  - Published immutable v0.1.23 with 20 verified assets, SHA256SUMS and a bound provider receipt
affects: [v15 closeout, release verification]

actuals:
  tokens: 12517
  tasks: 2
  commits: 6
  plan_head_before: 3f6210e
  plan_head_after: 16bda68

tech-stack:
  added: []
  patterns:
    - "Retry a partially failed release with gh run rerun --failed so the successful release-please job keeps its outputs"
    - "Verify a release by downloading the run's own archives-* artifacts and comparing bytes, not by trusting published hashes"

key-files:
  created:
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-HOSTED.md
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-RELEASE.md
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-08-SUMMARY.md
  modified:
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-QUALIFICATION.md
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-CI-TIMINGS.md
    - .planning/workstreams/mmc2/STATE.md

key-decisions:
  - "Use gh run rerun --failed, not a full re-run: attempt 1 moved PR #100 to autorelease: tagged, so release-please would report no created release and skip publish"
  - "Accept the owner's one targeted publish retry on 6d7ed21 after attempt 2's transparency-log 500; it published without re-running any CI job"
  - "Verify assets against the run's own archives-* artifacts and a reconstructed SHA256SUMS, never against the published hashes under test"

requirements-completed: [QUAL-04, TUNE-14]

coverage:
  - id: D1
    description: "Hosted candidate and resulting-main CI qualified the reviewed source"
    requirement: QUAL-04
    verification:
      - kind: other
        ref: "gh run view 48692216615 (candidate, 17/17 required jobs)"
        status: pass
      - kind: other
        ref: "gh run view 48706487889 (resulting main, 16/16 required jobs)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Published immutable v0.1.23 with 18 archives, SHA256SUMS and a provider receipt"
    requirement: QUAL-04
    verification:
      - kind: other
        ref: "gh release view v0.1.23 --json isDraft,isImmutable,assets (false, true, 20)"
        status: pass
      - kind: other
        ref: "byte compare of 20 downloaded assets vs run 48727866130 archives-* artifacts; 20 attestations at 6d7ed21; tampered copy rejected"
        status: pass
    human_judgment: false
  - id: D3
    description: "Hosted candidate, main and release timings recorded with no CI timing change"
    requirement: TUNE-14
    verification:
      - kind: other
        ref: "34-CI-TIMINGS.md records timing_change: none and the attempt-3 job/step timings"
        status: pass
    human_judgment: false

duration: 25 min
completed: 2026-12-11
---

# Phase 34 Plan 08: Hosted Release Qualification Summary

**The exact candidate passed the hosted candidate and resulting-main gates, and the normal release path published immutable `v0.1.23` with 18 archives, `SHA256SUMS` and a provider receipt whose every digest matches the workflow-derived expectation.**

## Performance

- **Duration:** 25 min (15 min before the halt, resumed to completion)
- **Started:** 2026-12-11T11:08:17Z
- **Completed:** 2026-12-11T11:33:15Z
- **Tasks:** 2 of 2 complete
- **Files modified:** 6

## Accomplishments

- Confirmed the candidate identity (PR #99, head `b7809c0`, tree `091615ab`) and all 17 required hosted candidate jobs green, including the PR-only `perf` gate at +0.68% / +0.74% / +0.76% under the +1% limit.
- Confirmed the tested merge `851ece19` and resulting-main CI run `48706487889` green (16 required jobs; `perf` skipped by design).
- Merged the phase PR as `c65bbb7` and release PR #100 as `6d7ed21`; tag `v0.1.23` resolves to `6d7ed21`.
- Published `v0.1.23` at 2026-12-11T11:28:51Z on release-source attempt 3 (targeted `publish` retry). The release is immutable with exactly 20 assets.
- Verified all 18 archives byte-identical to the run's own `archives-*` artifacts, `SHA256SUMS` byte-identical to the reconstruction from those digests, all 20 API digests and sizes, every archive attestation and the receipt attestation at `6d7ed21`, and that a byte-flipped copy is rejected.
- Recorded every identity and digest in `34-RELEASE.md` and the hosted attempt-3 timings in `34-CI-TIMINGS.md`, preserving `timing_change: none`.

## Task Commits

1. **Task 1: Push the candidate and pass the required hosted candidate checks** - `d68d6d7` (docs)
2. **Task 2: Merge, publish and verify the release artifacts and receipt** - `16bda68` (docs), after the earlier halt commits `03399cf`, `5ad9935`, `7d2acb6`, `a72b114`

**Plan metadata:** this commit (docs: complete 34-08)

## Files Created/Modified

- `34-HOSTED.md` - Candidate, resulting-main, release-source attempt records and the successful attempt 3.
- `34-RELEASE.md` - Release source, all three publication attempts, the 20 published asset digests, receipt identities and verification.
- `34-CI-TIMINGS.md` - Appended hosted candidate, main, attempt-1 and attempt-3 timings; `timing_change: none`.
- `34-QUALIFICATION.md` - Hosted candidate and hosted release identities.
- `34-08-SUMMARY.md` - This summary.
- `STATE.md` - Completed position and next action.

## Decisions Made

- Use `gh run rerun --failed` rather than a full re-run. A full re-run would have skipped `publish`: attempt 1 moved PR #100 to `autorelease: tagged`, so release-please would report no created release. The failed-job retry preserves the successful `release-please` output.
- Accept the owner's single targeted `publish` retry on `6d7ed21`. Attempt 2's failure was external infrastructure (transparency-log `500`), all CI was already green, and attempt 3 re-ran no CI job.
- Build the release expectation from the run's own `archives-*` artifacts and a reconstructed `SHA256SUMS`, so the verification does not prove itself from the published assets.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Retried failed jobs instead of the full run**
- **Found during:** Task 2 (release publication)
- **Issue:** The resume instruction named `gh run rerun 48727866130`, but a full re-run would not publish: attempt 1 had moved PR #100 from `autorelease: pending` to `autorelease: tagged`, so release-please would report no created release and `ci`/`publish` would be skipped.
- **Fix:** Used `gh run rerun 48727866130 --failed`, which re-runs the failed job and its dependents while retaining the successful `release-please` job and its outputs.
- **Verification:** Attempt 2 re-ran exactly the Intel build, `hash-equality`, `CI required` and `publish`; attempt 3 re-ran only `publish` and its dependents.
- **Committed in:** `7d2acb6` and `16bda68`

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** The change was necessary to make the retries capable of publishing. It did not weaken any gate; every required CI job stayed green on the same head.

## Issues Encountered

- **Release-source attempt 1:** `ci / build (macos-15-intel)` timed out `phase20.hosted_evidence.controls` at 120 s on a slow runner; `ci / CI required` failed and `publish` was skipped.
- **Release-source attempt 2:** every called-CI job passed, but `publish` failed in `actions/attest` with `(500) unexpected result from transparency log` while attesting `SHA256SUMS`, before any upload.
- **Release-source attempt 3:** the authorized targeted `publish` retry succeeded (121 s) and published the release. `SHA256SUMS` carries a checksums-based attestation of the 18 archives rather than an attestation of the `SHA256SUMS` file itself; each archive's attestation and the receipt's attestation were verified individually.

## Known Stubs

None.

## Threat Flags

None. No new endpoint, auth path, file-access pattern or schema change was introduced; this plan only recorded and verified the existing release path.

## Next Phase Readiness

- Hosted candidate, resulting-main and release qualification are complete and bound to the reviewed source.
- `v0.1.23` is published and immutable with 20 verified assets; Phase 34 is 8/8 plans complete.
- Phase 34 is ready for milestone closeout.

## Self-Check: PASSED

- `34-HOSTED.md`, `34-RELEASE.md` and `34-08-SUMMARY.md` exist.
- Plan commits `d68d6d7`, `03399cf`, `5ad9935`, `7d2acb6`, `a72b114` and `16bda68` are ancestors of HEAD.
- `ROADMAP.md` records 8/8 plans, Complete.
