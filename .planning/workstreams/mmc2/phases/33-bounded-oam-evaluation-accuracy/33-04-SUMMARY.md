---
phase: 33-bounded-oam-evaluation-accuracy
plan: "04"
subsystem: qualification
tags: [accuracycoin, campaign, candidate-gate, protected-keys, determinism, ci-timing, documentation, qualification]

requires:
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "01"
    provides: Corrected primary OAM address walk and page-19 pass
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "02"
    provides: Secondary-OAM counter/latch, $2004 readback and the $2001 render-enable effect delay
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "03"
    provides: Serialized in-flight OAM state and the ABI 1 / revision 17 / format 7 identity
provides:
  - Eight required AccuracyCoin targets (three v14 plus five retained v13) passing in one complete current-source campaign
  - Twenty-two protected-union keys passing, with every non-target delta dispositioned
  - Exact-candidate full local CI workflow pass with FULL enabled and the timing review recorded
  - Aligned README, public-header and release-facing identity guidance
affects: [33-05]

actuals:
  tokens: 97
  tasks: 2
  commits: 5
  plan_head_before: ff72dadef82ca91af280c5851bbd2683e0329ef8
  plan_head_after: bcfdd0412651bdc7b7d05cb5729605e60a4d1901

tech-stack:
  added: []
  patterns:
    - "Mutable candidate gate carries the current target and guard sets while the canonical baseline stays immutable"
    - "Every non-target campaign delta gets one tab-separated, source-backed disposition"
    - "Timing review defaults to no change unless same-source before/after evidence proves a safe saving"

key-files:
  created:
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-QUALIFICATION.md
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-CI-TIMINGS.md
  modified:
    - tests/cmake/accuracycoin_candidate.cmake
    - tests/cmake/accuracycoin_candidate_dispositions.tsv
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-OAM-EVIDENCE.md

key-decisions:
  - "Append the three v14 target keys to the existing five v13 keys rather than replacing them, and add Sprite 0 Hit behavior and Arbitrary Sprite zero to the protected guard keys."
  - "The $2001 render-enable effect delay also fixes the non-target BG Serial In row, whose pinned test explicitly requires a two-to-five-dot write delay; the row is dispositioned as a source-backed behavior improvement, not suppressed."
  - "Every page-21 and page-22 frame delta is a page-level consequence of a status change or the corrected target pass path; no non-target row regressed from pass to fail."
  - "Reconfigure and re-run the campaign after the dispositions commit because the runner's source revision is a configure-time define and the activation gate binds the fresh report metadata to the exact checkout HEAD."
  - "No CI timing change: the critical path is the required retroarch-session coverage (272.52 s of 400.20 s), and no same-source before/after evidence shows a safe saving."

requirements-completed: [OAM-01, OAM-02, OAM-03, OAM-05, TUNE-12, DOC-02, QUAL-02]

coverage:
  - id: D1
    description: "One complete current-source campaign passes all three v14 targets and all five retained v13 targets, covers 146 scored plus 5 DRAW rows across 22/22 pages, and dispositions every non-target delta"
    requirement: OAM-01
    verification:
      - kind: integration
        ref: "accuracycoin.campaign on exact source f5d46a141fe1 (report.tsv: 128 pass / 18 fail / 5 draw, digest f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c)"
        status: pass
    human_judgment: false
  - id: D2
    description: "All 22 protected-union keys remain passing and the candidate activation gate accepts the fresh report"
    requirement: OAM-05
    verification:
      - kind: integration
        ref: "ctest --preset ci -R '^accuracycoin[.](campaign|activation|protected_observation|protected)$' (activation validates 146 rows, eight targets, 22 protected keys and all dispositions)"
        status: pass
    human_judgment: false
  - id: D3
    description: "The exact clean candidate passes the full local workflow with FULL enabled within the 1800-second cap, and the timing review records no change with the critical path"
    requirement: TUNE-12
    verification:
      - kind: integration
        ref: "cmake --workflow --preset ci with NESTURBATOR_ACCURACYCOIN_FULL=ON on 97f704c369ba (exit 0, 401 s, 704/704 tests, package complete)"
        status: pass
    human_judgment: false
  - id: D4
    description: "README, public-header comments and release-facing docs state ABI 1 / behaviour revision 17 / state format 7 with no stale current identity"
    requirement: DOC-02
    verification:
      - kind: unit
        ref: "grep scan of README.md, include/nesturbator.h, docs/api.md, docs/provider-ntsc.md, docs/provider-ntsc.json and docs/nrom-gameplay.md (no revision-16 or format-6 current text)"
        status: pass
    human_judgment: false

metrics:
  duration: "~14m"
  completed: "2026-12-09"
status: complete
---

# Phase 33 Plan 04: Complete Campaign Qualification and Timing Review Summary

A complete current-source AccuracyCoin campaign with all eight required targets passing, all 22 protected-union keys intact, every non-target delta dispositioned, and the exact candidate passing the full local CI workflow in 401 s with no CI timing change.

## What Was Done

- Appended `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address` to the existing five `ACCURACYCOIN_TARGET_KEYS`, retaining the v13 DMA targets, and added `Sprite 0 Hit behavior` and `Arbitrary Sprite zero` to `ACCURACYCOIN_PROTECTED_GUARD_KEYS`. The immutable canonical scoreboard, report, metadata, activation digests and fixture provenance were not edited.
- Ran the complete campaign on the clean `f5d46a1` tree: 128 PASS / 18 FAIL / 5 DRAW, 146 terminal scored rows, 22/22 pages, report digest `f690adba…`, build inputs `3937609d…` (57), `source_dirty=0`, behaviour revision 17.
- Dispositioned all 23 non-target deltas: 16 retained v13 entries still matched, and 7 new page-21/page-22 entries were added with source-backed causes.
- Passed nine focused gates on the clean tree, including `accuracycoin.activation`, which authenticates the immutable history, exact identity, build-input fingerprint, all rows, all eight targets, the protected union and every disposition.
- Ran the full `cmake --workflow --preset ci` with `NESTURBATOR_ACCURACYCOIN_FULL=ON` on clean `97f704c369ba`: exit 0, 401 s, 704/704 tests, package step complete. Recorded the stage, per-test, label and campaign timings and the critical path.
- Confirmed README, public-header comments, `docs/api.md`, `docs/provider-ntsc.md`, `docs/provider-ntsc.json` and `docs/nrom-gameplay.md` already match ABI 1 / revision 17 / format 7 with no stale current identity.

## Task Commits

1. **Task 1 gate change** - `de72f39` (test): require the v14 targets and guard keys
2. **Task 1 dispositions** - `f5d46a1` (test): disposition every non-target delta
3. **Task 1 evidence** - `1df6d6c` (docs): record the complete campaign qualification
4. **Task 2 timing decision** - `97f704c` (docs): record the timing decision and hosted baseline
5. **Task 2 workflow evidence** - `bcfdd04` (docs): record the full local workflow result and timings

## Campaign Result

| Field | Value |
|---|---|
| Target rows | 3 v14 + 5 v13, all pass |
| Protected-union keys | 22/22 pass |
| Scored / DRAW rows | 146 / 5 |
| Pages | 22/22 |
| Status totals | 128 pass / 18 fail / 0 skip / 0 not-run / 0 timeout |
| Report SHA-256 | `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` |

The report digest is identical across the pre-dispositions run (`de72f39`), the post-dispositions run (`f5d46a1`) and the full workflow (`97f704c`), so the evidence and timing commits change no emulated output.

### The three v14 targets

| Target | Baseline | Fresh |
|---|---|---|
| `Misaligned OAM behavior` | fail / 0x16 / 537 | pass / 0x01 / 593 |
| `Frozen OAM2 Increment` | fail / 0x0a / 122 | pass / 0x01 / 216 |
| `Misaligned OAM2 Address` | fail / 0x0e / 122 | pass / 0x01 / 216 |

### Non-target deltas

Twenty-three rows differ from the canonical baseline; all are dispositioned in `tests/cmake/accuracycoin_candidate_dispositions.tsv`. Sixteen are the v13 page-12, page-13 and page-19 shifts. Seven are new: `BG Serial In` now passes because the pinned test requires the documented `$2001` render-enable effect delay (the core applies three dots within the stated two-to-five-dot range); the other six are page-21 and page-22 terminal-frame shifts with unchanged status and raw result. No non-target row changed from pass to fail.

## Full Local Workflow

| Item | Value |
|---|---|
| Candidate | `97f704c369ba`, clean |
| Result | exit 0, 401 s wall, 704/704 tests, package complete |
| CTest total | 400.20 s |
| Critical path | `retroarch-session` 272.52 s (68.1%), `retroarch.session.controls` 249.25 s (62.3%) |
| AccuracyCoin stages | campaign 4.87 s, protected observation 1.05 s, activation 0.14 s |
| `timing_change` | none |

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Reconfigure and re-run the campaign after the dispositions commit**
- **Found during:** Task 1, before `accuracycoin.activation`
- **Issue:** The runner's source revision is a configure-time `git rev-parse --short=12 HEAD` define, and `accuracycoin.activation` binds the fresh report metadata to the exact checkout HEAD. Committing the dispositions moved HEAD, so the existing report's `source_revision` no longer matched the clean checkout the activation gate compares.
- **Fix:** Reconfigured and rebuilt so the runner carried the current identity, then re-ran `accuracycoin.campaign` before the activation gate. The report digest was unchanged; only `source_revision` moved.
- **Files modified:** none beyond the already-committed dispositions.
- **Verification:** Nine focused gates passed, including `accuracycoin.activation`.
- **Committed in:** `1df6d6c` (evidence records the sequencing).

### Environment Note

The plan's task-2 verify body uses bash job-control (`set -m`) and was executed under `bash`; the default interactive shell is zsh, which rejects `set -m`. The workflow itself ran unchanged under the 1800-second watchdog and exited 0.

---

**Total deviations:** 1 auto-fixed (Rule 3)
**Impact on plan:** The sequencing change was required for the exact-identity gate to accept the fresh report. No scope expansion and no product source change.

## Known Stubs

None.

## Threat Flags

None.

## Issues Encountered

- macOS restricts `setpgid` for the background process group, so the watchdog's `set -m` printed "Operation not permitted"; the process still ran to completion and the outer elapsed check reported 401 s, well under the cap.

## Next Phase Readiness

Plan 33-05 is unblocked for hosted candidate/main/release qualification and publication. The exact local candidate evidence is complete; hosted checks remain required and no inference is made from the local run. No stubs were added; the historical scoreboard, report, metadata, activation digests and fixture provenance were not edited.

## Self-Check: PASSED

- `33-QUALIFICATION.md`, `33-CI-TIMINGS.md` and the updated `33-OAM-EVIDENCE.md` exist.
- Commits `de72f39`, `f5d46a1`, `1df6d6c`, `97f704c` and `bcfdd04` are ancestors of HEAD.
- The full workflow log ends with the package step and 704/704 tests passed.
