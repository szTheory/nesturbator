---
phase: 32-current-source-ntsc-dma-completion
plan: "12"
subsystem: testing
tags: [accuracycoin, qualification, ci-workflow, dma, watchdog, requalification]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "07"
    provides: "Continuous silent DMC cycles, fresh-byte gating, state format 6."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "08"
    provides: "Global-phase OAM arbiter and behaviour revision 15."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "09"
    provides: "Explicit-abort one-clock PUT pre-arm and revision 16."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "10"
    provides: "Real-scheduler implicit-abort oracle; no production change."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "11"
    provides: "One derived identity: ABI 1, revision 16, format 6, aligned pins."
provides:
  - "The exact corrected candidate 1ce3401 passes the full local CI workflow with the full AccuracyCoin campaign enabled under the 1800 s process-group watchdog."
  - "All five DMA targets pass and all 20 protected PASS keys remain passing; every non-target delta is dispositioned."
  - "The halted 32-05 attempt is preserved byte-for-byte; its evidence and candidate ac85db7 are untouched."
  - "Updated qualification and timing records; Plan 32-06 is unblocked by this local result."
affects: [32-06]

# Actuals (#2632) - chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 13132
  tasks: 2
  commits: 2
  plan_head_before: 1b0fa76676c3c06da9cb1dbb999fb9fc3d7d2c03
  plan_head_after: 1ce3401faf06bd6fd55384bb38082424ce015c43

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "A full qualification run starts from a committed, clean candidate; evidence-plumbing failures are repaired before the retest and the failed attempt is preserved."
    - "The candidate acceptance route is authoritative: only the fresh campaign target rows and protected union qualify the candidate."
    - "A stale injected-state mechanism control is repaired to set the real phase field; the real-scheduler oracle remains the qualification proof."

key-files:
  created:
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-05-HALTED-SUMMARY.md
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-12-SUMMARY.md
  modified:
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-QUALIFICATION.md
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-CI-TIMINGS.md
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-CANDIDATE-ACCEPTANCE.md
    - tests/ppu/test_sprites.c

key-decisions:
  - "Freeze the corrected candidate at 1ce3401 after the halted-summary copy and before the successful workflow; the source tree is clean before, during and after the run."
  - "The first workflow attempt failed on evidence plumbing, not product behavior: a stale ppu.sprites phase fixture and a semicolon-split dispositions file. Preserve the failure, repair both, then run one corrective retest."
  - "Repair the ppu.sprites control by setting bus.apu_get_put_phase, the field the 32-08 arbiter reads, instead of advancing ticks; the 24 * 516 expectation is unchanged and passes."
  - "Rewrite the dispositions file without semicolons because CMake file(STRINGS) splits on them; the file is build output, not a source or historical artifact."
  - "No product source changed between the failed attempt and the successful retest; only the stale test fixture was committed."

patterns-established:
  - "Qualification evidence: exact commit/tree/status, tool versions, immutable digests, preflight, watchdog-capped workflow, campaign rows and dispositions under build/phase32-evidence/plan-32-12/."
  - "A byte-identical halted-summary copy supersedes a failed attempt without rewriting its record."

requirements-completed: [DMA-05, DMA-06, DMA-07, DMA-08, TUNE-11, DOC-01, QUAL-01]

# Coverage metadata (#1602)
coverage:
  - id: D1
    description: "Byte-identical preservation of the halted 32-05 summary and its evidence."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "sha256sum 32-05-SUMMARY.md == 32-05-HALTED-SUMMARY.md (38cc3765...)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Cheap preflight on the frozen corrected candidate: focused DMA/state/format/pin/provider/receipt/fingerprint tests."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "ctest --preset ci -R '^(core[.]apu|bus[.]unit|core[.]state|core[.]state_reject|header[.](c|cxx)|core[.]api|state[.]format_pin|provider[.]profile([.]controls)?|provider[.]receipt[.]controls|accuracycoin[.]input_fingerprint)$'"
        status: pass
    human_judgment: false
  - id: D3
    description: "Full local CI workflow with the full campaign enabled, under the 1800 s watchdog."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "cmake --workflow --preset ci (FULL=ON, watchdog 1800 s): 702/702 pass, 365 s, exit 0"
        status: pass
    human_judgment: false
  - id: D4
    description: "All five AccuracyCoin DMA targets pass on the exact candidate."
    requirement: DMA-05
    verification:
      - kind: integration
        ref: "accuracycoin.campaign fresh report: 124 PASS / 22 FAIL; all five targets pass"
        status: pass
    human_judgment: false

# Metrics
duration: 17min
completed: 2026-12-09
status: complete
---

# Phase 32 Plan 12: Current-source NTSC DMA completion — requalification Summary

**The exact corrected candidate `1ce3401` passes the full local CI workflow with the full AccuracyCoin campaign enabled: 702/702 tests and package in 365 s under the 1800 s watchdog, all five DMA targets pass, all 20 protected PASS keys remain passing, and the halted 32-05 attempt is preserved byte-for-byte.**

## Performance

- **Duration:** about 17 min
- **Started:** 2026-12-09T04:14Z
- **Completed:** 2026-12-09T04:32Z
- **Tasks:** 2 of 2 complete
- **Files modified:** 6 (2 created, 4 modified) plus build-output evidence
- **Commits:** 2 task commits (measured `git rev-list --count 1b0fa76..1ce3401`)

## Accomplishments

- **Task 1 (preserve and freeze):** Created `32-05-HALTED-SUMMARY.md` as a
  byte-identical copy of the halted `32-05-SUMMARY.md`; both SHA-256 are
  `38cc3765…3ddc`. The original, candidate `ac85db7` and the 344-file
  `build/phase32-evidence/plan-32-05/` evidence are untouched. Recorded the
  exact candidate identity (commit `1ce3401`, tree `b5af30d`, clean status,
  ABI 1 / revision 16 / format 6, tool versions, 702-test inventory) and
  re-verified every immutable digest before and after the run. Configured
  `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON`, verified the cache
  value and campaign registration, built, and passed the focused preflight
  **12/12 in 8.12 s**.
- **Task 2 (full workflow and campaign):** The first full workflow attempt
  failed at 363 s with two evidence-plumbing failures: `ppu.sprites` (a stale
  phase fixture) and `accuracycoin.activation` (a semicolon-split dispositions
  file). Preserved the failure, diagnosed both, repaired the test fixture and
  the build-output dispositions file, and ran one corrective retest. The
  retest passed **702/702 in 363.58 s (365 s total), exit 0**, with the package
  step complete.
- **Campaign:** 146 terminal scored rows, five distinct DRAW rows, 22/22 pages,
  `source_dirty=0`, `behaviour_revision=16`, build inputs `7bdda14b…` (count
  57), report digest `6b8a8b82…` identical across both attempts. Totals
  **124 PASS / 22 FAIL** (baseline 119/27).
- **Targets:** all five pass — DMA Landing on Write `pass/0x01/128`, DMC DMA +
  OAM DMA `pass/0x01/46`, DMC DMA Bus Conflicts `pass/0x01/46`, Explicit DMA
  Abort `pass/0x01/46`, Implicit DMA Abort `pass/0x09/46`.
- **Protected:** 20/20 pass (17 migration-mapped plus `DMA + $4015 Read`,
  `Misaligned OAM DMA`, `INC $4014`).
- **Non-target deltas:** nine frame-only changes, status and raw unchanged;
  all dispositioned. No unexplained or unrelated behavior change.
- **Records:** rewrote `32-QUALIFICATION.md` and `32-CI-TIMINGS.md` for the
  new identity and results; appended the Plan 32-12 result to
  `32-CANDIDATE-ACCEPTANCE.md`.
- **HEAD consistency check:** after the metadata commit, rebuilt `215ffa0` and
  reran `accuracycoin.campaign` plus `accuracycoin.activation`; both passed
  with the same report digest and build-input fingerprint. The official
  full-workflow evidence remains the `1ce3401` run.

## Task Commits

1. **Task 1: preserve halted summary** — `e64247f` (docs)
2. **Task 2 repair: set the real APU phase in the OAM DMA control** — `1ce3401` (test)

The qualification, timing, acceptance and summary updates are committed as the
plan metadata commit after this file is written.

## Files Created/Modified

- `32-05-HALTED-SUMMARY.md` — byte-identical copy of the halted summary.
- `32-QUALIFICATION.md` — exact corrected-candidate identity, immutable
  digests, preflight, the failed attempt and its repairs, the passing workflow,
  campaign rows, target results, protected union, deltas, preservation and
  conclusion.
- `32-CI-TIMINGS.md` — measured stage and test timings after the corrections,
  local critical path, AccuracyCoin timings and the no-change conclusion.
- `32-CANDIDATE-ACCEPTANCE.md` — appended the Plan 32-12 acceptance result.
- `tests/ppu/test_sprites.c` — one scoped fixture repair: set
  `bus.apu_get_put_phase` for the one-CPU-cycle phase case.
- `32-12-SUMMARY.md` — this file.

## Decisions Made

- The first workflow failure was evidence plumbing, not a product regression.
  `ppu.sprites` modelled a phase offset by advancing `ticks`, but the Plan
  32-08 arbiter reads `bus.apu_get_put_phase`; setting the real field makes the
  unchanged `24 * 516` expectation pass. The dispositions file used semicolons,
  which CMake's `file(STRINGS)` splits into list items; rewriting it with one
  tab per row fixed the parse.
- One corrective retest was run, within the plan's finite recovery bound. No
  product source changed between the failed attempt and the successful retest.
- The campaign report is byte-identical across attempts, which demonstrates
  deterministic emulated output on the frozen candidate.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Repaired the stale `ppu.sprites` OAM DMA phase fixture**
- **Found during:** Task 2, first full workflow attempt.
- **Issue:** `test_oam_dma_copies_page_and_wraps_destination` advanced
  `nes.ticks` to model a one-CPU-cycle phase offset. The Plan 32-08 arbiter
  reads `bus.apu_get_put_phase` directly, so the fixture produced 24x515
  instead of the expected 24x516.
- **Fix:** Set `nes.bus.apu_get_put_phase = 1u` alongside the existing tick
  values, with a comment explaining the arbiter's phase source. The expectation
  is unchanged.
- **Files modified:** `tests/ppu/test_sprites.c`.
- **Verification:** `ppu.sprites` passes; the full retest is 702/702.
- **Committed in:** `1ce3401`.

**2. [Rule 3 - Blocking] Rewrote the dispositions file without semicolons**
- **Found during:** Task 2, first full workflow attempt.
- **Issue:** The retained dispositions file's description text contained
  semicolons. CMake's `file(STRINGS)` splits on semicolons, so the activation
  parser saw a row with more than two tab fields and rejected it as malformed.
- **Fix:** Rewrote `build/ci/accuracycoin/full/dispositions.tsv` with one tab
  per row and no semicolons; the disposition meaning is unchanged. This is
  build output, not a source or historical artifact.
- **Verification:** `accuracycoin.activation` passes in the retest.
- **Committed in:** not committed (build output under `build/`, ignored).

### Scope note

The `tests/ppu/test_sprites.c` repair is outside the plan's declared
`files_modified` list. It is the plan's authorized scoped repair for the
owning Plan 32-08 behavior: a test-fixture correction that restores the
intended mechanism control without changing product behavior. It is recorded
here and in `32-QUALIFICATION.md`.

## Issues Encountered

- The first full workflow attempt failed 2/702. Both failures were diagnosed
  as evidence plumbing and repaired before the single corrective retest.
- The failed attempt is preserved as `full-workflow-attempt1-failed.log` and
  `.status`; the successful retest is `full-workflow-attempt2.log` and
  `.status`.

## Known Stubs

None. No placeholder data, skipped tests or unrun verification remains.

## Threat Flags

None. The change is qualification evidence, a test fixture and documentation;
it adds no network endpoint, auth path, file access pattern or trust-boundary
schema.

## Cleanup

- Task-owned logs, campaign outputs, CTest results and package digests are
  under `build/phase32-evidence/plan-32-12/`; no test or build processes remain.
- The 1800-second watchdog terminated normally; no process group was killed.
- `STATE.md` and `ROADMAP.md` were intentionally not modified (sequential
  dispatch instruction).

## Next Phase Readiness

- Plan 32-06 is unblocked by this local result. Its hosted candidate/main/
  release gates still need their own exact-source checks; this local pass is
  not a substitute for them.
- The halted 32-05 record and evidence remain available for audit.

## Self-Check: PASSED

- `32-05-HALTED-SUMMARY.md` exists and its SHA-256 equals `32-05-SUMMARY.md`.
- Commit `e64247f` (halted copy) and `1ce3401` (test repair) exist and are
  ancestors of HEAD.
- The successful workflow is 702/702 with all five targets and 20/20 protected
  keys passing.
- `STATE.md` and `ROADMAP.md` are unchanged.
- Evidence is retained under `build/phase32-evidence/plan-32-12/`.
