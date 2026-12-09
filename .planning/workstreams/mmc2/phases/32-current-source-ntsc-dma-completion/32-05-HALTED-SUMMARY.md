---
phase: 32-current-source-ntsc-dma-completion
plan: "05"
subsystem: testing
tags: [accuracycoin, qualification, ci-workflow, dma, blocked, halted]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "04"
    provides: "The separate candidate acceptance route and its closed controls."
provides:
  - "An exact-candidate qualification attempt that froze ac85db7, passed the cheap preflight and ran the full CI workflow under the 1800 s process-group watchdog."
  - "Definitive evidence that the candidate acceptance route correctly rejects the candidate: four of five required DMA targets still fail."
  - "Measured local stage/test timings and a no-change CI timing conclusion."
affects: [32-06]

# Actuals (#2632) - chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 8400
  tasks: 1
  commits: 1
  plan_head_before: 1807fe5c85761420c35fd20c2798cefafa97fcba
  plan_head_after: ac85db7c42f60749bdd18d854bd81803022f84f4

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Exact-candidate qualification freezes a clean commit, verifies the FULL cache option and campaign registration, runs the cheap preflight, then runs the full workflow under a verified process-group watchdog."
    - "The candidate gate is authoritative: a passing owned-test suite does not qualify a candidate; only the fresh campaign target rows and protected union do."
    - "A target failure is a product blocker, not a parser defect; the acceptance route fails closed and no retest is justified without a corrected source."

key-files:
  created:
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-QUALIFICATION.md
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-CI-TIMINGS.md
  modified:
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-CANDIDATE-ACCEPTANCE.md
    - .gitignore

key-decisions:
  - "Freeze the candidate at ac85db7 after adding local GSD session state to .gitignore; the activation gate requires a genuinely clean checkout, and the change touches no AccuracyCoin build input."
  - "Run the campaign once as a discovery step before the full workflow so the six non-target frame deltas could be dispositioned; the report was byte-identical in the full-workflow rerun, proving determinism."
  - "Do not attempt a source repair in this qualification plan. Four failing targets require changing DMA behavior owned by Plans 32-01/02/03 and their paired tests/docs; that is material new correction scope, which the contract returns for review."
  - "Do not run a second full workflow: the campaign target gate is deterministic and already fails, so a retest cannot pass without a source change. This is a reassessment stop, not a flaky-check retry."
  - "Apply no CI timing change; the local critical path is required retroarch-session coverage."

patterns-established:
  - "Qualification evidence: exact commit/tree/status, tool versions, macros, immutable digests, preflight, watchdog-capped workflow, campaign rows and dispositions all retained under build/phase32-evidence/plan-32-05/."
  - "A blocked qualification records the failure and recommended next action rather than claiming completion or silently widening scope."

requirements-completed: []  # DMA-05 and QUAL-01 are NOT met; no requirement is completed by this plan.

# Coverage metadata (#1602)
coverage:
  - id: D1
    description: "Cheap preflight on the frozen exact candidate: focused DMA/state/provider/receipt/fingerprint tests."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "ctest --preset ci -R '^(core[.]apu|bus[.]unit|core[.]state|provider[.]profile([.]controls)?|provider[.]receipt[.]controls|accuracycoin[.]input_fingerprint)$'"
        status: pass
    human_judgment: false
  - id: D2
    description: "Full local CI workflow with the full campaign enabled, under the 1800 s watchdog."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "cmake --workflow --preset ci (FULL=ON, watchdog 1800 s)"
        status: fail
    human_judgment: false
  - id: D3
    description: "All five AccuracyCoin DMA targets pass on the exact candidate."
    requirement: DMA-05
    verification:
      - kind: integration
        ref: "accuracycoin.campaign fresh report: 120 PASS / 26 FAIL; only DMC DMA Bus Conflicts passes"
        status: fail
    human_judgment: false

# Metrics
duration: 13min
completed: 2026-12-09
status: halted
---

# Phase 32 Plan 05: Current-source NTSC DMA completion - qualification Summary

**Frozen candidate `ac85db7` passed the cheap preflight and ran the full CI workflow under the 1800 s watchdog, but only 1 of 5 AccuracyCoin DMA targets passes, so qualification is blocked and no requirement is claimed.**

## Performance

- **Duration:** 13 min
- **Started:** 2026-12-09T01:19:03Z
- **Completed:** 2026-12-09T01:31:47Z
- **Tasks:** 1 of 2 completed; Task 2 halted at the target gate
- **Files modified:** 4 (2 created, 2 modified) plus the `.gitignore` hygiene fix

## Accomplishments

- **Task 1 complete:** Bounded read-only review of serialized fields, refusal
  policy, paired docs, five cycle oracles, wrong-model controls and in-flight
  continuation. All immutable fixture/baseline/checker digests match their
  pre-edit inventory; the release baseline is authenticated by recorded digest.
  The candidate identity, clean status, tool versions, macros and test
  inventory/caps are recorded. Cheap preflight passed 7/7 in 3.45 s.
- **Task 2 run, blocked:** Configured with `NESTURBATOR_ACCURACYCOIN_FULL=ON`
  (cache verified), confirmed campaign registration, and ran
  `cmake --workflow --preset ci` under a verified process-group watchdog.
  Result: exit 8, 372 s, 701/702 tests passed. The only failure is
  `accuracycoin.activation`, which correctly refused the candidate.
- **Campaign evidence:** 146 terminal scored rows, five distinct DRAW rows,
  22/22 pages, `source_dirty=0`, behaviour revision 13. Totals 120 PASS /
  26 FAIL (baseline 119/27). All 20 protected keys pass.
- **Targets:** `DMC DMA Bus Conflicts` passes; `DMA Landing on Write` (0x26),
  `DMC DMA + OAM DMA` (0x0a), `Explicit DMA Abort` (0x0a) and
  `Implicit DMA Abort` (0x0a) still fail.
- **Non-target deltas:** six page-13 frame-only deltas (526 → 515) with
  explicit dispositions; no non-target status or raw change.

## Task Commits

1. **Task 1 prerequisite: ignore local GSD session state** — `ac85db7` (chore)
2. **Plan artifacts: qualification, timing and summary** — docs commit (this file)

## Files Created/Modified

- `32-QUALIFICATION.md` — exact-candidate identity, review, immutable digests,
  preflight, workflow failure, campaign rows, target results, deltas,
  conclusion and recommended next action.
- `32-CI-TIMINGS.md` — stage timings, local critical path, label summary,
  AccuracyCoin timings, and the no-change conclusion.
- `32-CANDIDATE-ACCEPTANCE.md` — appended the Plan 32-05 result: the route
  correctly rejected the under-qualified candidate.
- `.gitignore` — added `/.planning/sessions/` beside the other machine-local
  GSD state so the activation clean-checkout gate can be satisfied.

## Decisions Made

- The candidate acceptance route is validated by rejection, not acceptance:
  it refused a candidate whose fresh report fails four target rows.
- A passing owned-test suite does not prove AccuracyCoin conformance. The four
  failing rows need a source correction, which is material new scope.
- No second full workflow was run: the failure is deterministic and cannot
  pass without a source change.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Added `/.planning/sessions/` to `.gitignore`**
- **Found during:** Task 1 (freeze source).
- **Issue:** The checkout had an untracked local GSD session directory. The
  production activation entry requires `git status --porcelain` to be empty, so
  the exact candidate could never qualify while the directory was untracked.
- **Fix:** Added `/.planning/sessions/` to the existing "GSD and agent state
  that is local to one machine" block. The file is not an AccuracyCoin build
  input, so the fingerprint and history are unaffected.
- **Files modified:** `.gitignore`.
- **Verification:** `git status --porcelain` empty before and after the run;
  the activation test reached the target check (not a cleanliness error).
- **Committed in:** `ac85db7`.

### Deliberate halt

Task 2 did not proceed to a corrective source repair or a second full
workflow. The plan's finite recovery permits a *scoped* repair through the
owning plan; here the repair is material new correction scope across the DMA
engine and its paired tests/docs, so the contract returns it for review. The
failure is preserved and reported instead of being retried unchanged.

## Issues Encountered

- Four of five required DMA targets still fail on the exact candidate. The
  owned cycle tests pass but encode expectations that differ from AccuracyCoin's
  checks, so they do not prove the target. This invalidates the phase's
  qualification and must be corrected before Plan 32-06.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- **Plan 32-06 is blocked.** Do not start hosted candidate/main/release gates,
  the release path or the timing addendum on this candidate.
- Recommended next action: reopen Plans 32-01/32-02/32-03 with a reviewed
  correction plan for the four failing DMA behaviors, re-derive their tests and
  docs, then rerun Plan 32-05.
- `STATE.md` and `ROADMAP.md` were intentionally not modified by this executor
  per the dispatch instruction; the orchestrator should record the halt.

---
*Phase: 32-current-source-ntsc-dma-completion*
*Completed: 2026-12-09 (halted)*

## Self-Check: PASSED

- All four artifacts exist on disk.
- Commit `ac85db7` exists and is an ancestor of HEAD.
- `STATE.md` and `ROADMAP.md` are unchanged.
- Evidence is retained under `build/phase32-evidence/plan-32-05/`.
