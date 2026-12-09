---
phase: 32-current-source-ntsc-dma-completion
plan: "10"
subsystem: core
tags: [nes, dmc, dma, abort, apu, bus, accuracycoin]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "07"
    provides: "Continuous silent DMC output cycles and the dmc_sample_ready fresh-byte gate; the implicit path's boundary was already supplied here."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "08"
    provides: "The global-phase OAM arbiter and the real-scheduler sweep harness this oracle reuses."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "09"
    provides: "The re-derived stop window and the real-scheduler abort harness pattern."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "02"
    provides: "The serialized one-shot abort countdown and the injected implicit control corrected here."
provides:
  - "The three pinned pre-1990 implicit-abort 16-entry keys through the real CPU, bus, DMC timer, output unit and non-looping completion path."
  - "A named immediate-fresh-byte wrong model that first differs at Loop3 offset 8, rejecting the later RP2A03G/H key."
  - "Behaviour revision 17, ABI 1, state format 6 (unchanged layout)."
affects: [32-05, 32-11, 32-12]

# Actuals (#2632) — chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 5410
  tasks: 2
  commits: 2
  plan_head_before: 83dc9f0
  plan_head_after: ae24c02

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "A real-scheduler 16-offset implicit sweep reproduces the three pre-1990 keys and rejects the immediate-fresh-byte model at Loop3 offsets 8/9."
    - "The owned oracle, not the injected-state control, is the qualification proof; injected controls are labeled mechanism controls."

key-files:
  created: []
  modified:
    - tests/cpu/dma_abort_sweep.h
    - tests/cpu/test_bus.c
    - tests/core/test_apu.c
    - README.md
    - include/nesturbator.h

key-decisions:
  - "The qualification oracle is the pinned Implicit DMAAbort guest driven through nesturbator__cpu_step and the ordinary bus entry points; the injected core.apu implicit control is a mechanism control only (R-01, R-03)."
  - "The oracle was GREEN on unmodified production: Plan 32-07's continuous silent cycles plus the dmc_sample_ready fresh-byte gate already supplied the real completion boundary, and both the standalone get and the OAM-overlap get already call nesturbator__dmc_stop_window. No production edit was required."
  - "The immediate-fresh-byte wrong model first differs at Loop3 offset 8 (4,4) and reproduces the later RP2A03G/H key, so the owned oracle rejects that profile and selects the pre-1990 early-G keys."
  - "Behaviour revision moves 16 -> 17 to record the now-pinned implicit contract; state format stays 6 and ABI stays 1 because no serialized bytes or their meaning changed."

patterns-established:
  - "An implicit-abort oracle measures the non-looping completion through the same real CPU/bus/DMC path as the explicit oracle and asserts the pinned keys directly."
  - "A wrong model that forces immediate fresh-byte visibility is the rejection point for the early-G ordering at Loop3 offsets 8/9."

requirements-completed: [DMA-05, DMA-06, DMA-08, DOC-01]

coverage:
  - id: D1
    description: "Implicit DMA Abort (0x0a, sub-check 2) reproduces the three pinned pre-1990 16-entry keys through the real CPU, bus, DMC scheduler, output unit and non-looping completion path; the immediate-fresh-byte wrong model first differs at Loop3 offset 8."
    requirement: DMA-05
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^bus[.]unit$"
        status: pass
    human_judgment: false
  - id: D2
    description: "The injected implicit control agrees with the real path and is labeled a mechanism control; the explicit key from Plan 32-09 still passes."
    requirement: DMA-06
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]apu$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^bus[.]unit$"
        status: pass
    human_judgment: false
  - id: D3
    description: "Looping/IRQ behavior and the DMA landing, DMC+OAM and explicit-abort oracles are not regressed; the stress and runahead continuation checks pass without retuning."
    requirement: DMA-08
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^(core[.]state_fork[.]stress|core[.]state_runahead)$"
        status: pass
    human_judgment: false
  - id: D4
    description: "README and the public header describe the implicit completion and early-G ordering rule with behaviour revision 17, ABI 1 and state format 6."
    requirement: DOC-01
    verification:
      - kind: unit
        ref: "ctest --preset dev -R ^header[.](c|cxx)$"
        status: pass
    human_judgment: false

# Metrics
duration: 15min
completed: 2026-12-09
status: complete
---

# Phase 32 Plan 10: Current-source NTSC DMA completion — Implicit DMA Abort Summary

**The three pinned pre-1990 implicit-abort keys (0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0 / 0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0 / 0,0,0,0,0,0,0,0,0,0,4,4,4,4,4,4) reproduce through the real CPU, bus, DMC timer, output unit and non-looping completion path; the immediate-fresh-byte wrong model first differs at Loop3 offset 8, so the owned oracle rejects the later RP2A03G/H profile.**

## Performance

- **Duration:** about 15 min
- **Started:** 2026-12-08T22:52Z (approximate, baseline configure)
- **Completed:** 2026-12-09T04:04Z
- **Tasks:** 2 of 2 complete
- **Files modified:** 5 (0 created, 5 modified)
- **Commits:** 2 (measured `git rev-list --count 83dc9f0..HEAD`)

## Accomplishments

- **Task 1 (tracer, complete):** Extended `tests/cpu/dma_abort_sweep.h` with the three pinned non-looping implicit sweeps. They drive only `nesturbator__cpu_step` and the ordinary bus entry points, so the real DMC request scheduler, output unit and GET/PUT phase produce each duration. The oracle asserts the three pre-1990 16-entry keys exactly and retains the first differing offset per sweep. A named wrong model forces the fresh byte visible at the immediate output edge; it first differs at Loop3 offset 8 with values `4,4`, rejecting the later RP2A03G/H key. Wired into `bus.unit`.
- **Task 2 (auto, TDD, complete):** Verified the non-looping last-byte completion in both the standalone get (`dmc_dma`) and the OAM-overlap get (`oam_dmc_get`) already calls `nesturbator__dmc_stop_window` from the real next output boundary supplied by Plan 32-07; no production edit was required. Relabeled the injected implicit control in `core.apu` as a mechanism control. Raised behaviour revision 16 -> 17; state format stays 6 and ABI stays 1. Documented the implicit completion and early-G ordering in `README.md` and `include/nesturbator.h` in the same commit.
- Confirmed the explicit-abort key from Plan 32-09, the DMA landing oracle, the DMC+OAM oracle, the looping/IRQ controls and the stress/runahead continuation checks all still pass.

## Task Commits

1. **Task 1: add real-scheduler implicit-abort sweep** — `0421f0e` (test)
2. **Task 2: pin the implicit DMC completion and early-G ordering** — `ae24c02` (docs)

## Files Created/Modified

- `tests/cpu/dma_abort_sweep.h` — three implicit sweep emitters, the early/late keys, the implicit result struct and run harness, and the immediate-fresh-byte wrong model.
- `tests/cpu/test_bus.c` — wires `test_dma_abort_implicit_real_scheduler` into `bus.unit`; prints the real/key/wrong arrays and the per-sweep first mismatch.
- `tests/core/test_apu.c` — relabels the injected implicit control as a mechanism control and points to the real-scheduler oracle.
- `README.md` — revision 17 prose, the implicit completion / early-G ordering rule, and the current-profile revision literal.
- `include/nesturbator.h` — `NESTURBATOR_BEHAVIOUR_REVISION 17` and the revision-17 description.

## RED and GREEN evidence

Retained under `build/phase32-evidence/plan-32-10/` (ignored by Git).

### Task 1 run on unmodified production: GREEN, not RED

The plan expected a RED run with a pinned-key mismatch. On the unmodified production source the owned oracle already matched all three keys and the wrong model behaved as required:

```
dma implicit real: reached=1 check=4 pretest=1 steps=74406 cycles=232391
dma implicit real1 first=255 values: 0 0 0 0 0 0 0 0 0 0 1 1 0 0 0 0
dma implicit real2 first=255 values: 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0
dma implicit real3 first=255 values: 0 0 0 0 0 0 0 0 0 0 4 4 4 4 4 4
dma implicit key1: values: 0 0 0 0 0 0 0 0 0 0 1 1 0 0 0 0
dma implicit key2: values: 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0
dma implicit key3: values: 0 0 0 0 0 0 0 0 0 0 4 4 4 4 4 4
dma implicit wrong-immediate1 first=255 values: 0 0 0 0 0 0 0 0 0 0 1 1 0 0 0 0
dma implicit wrong-immediate2 first=255 values: 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0
dma implicit wrong-immediate3 first=8 values: 0 0 0 0 0 0 0 0 4 4 4 4 4 4 4 4
```

`first=255` is the sentinel for an exact match. The oracle is sensitive to both mechanisms the plan names: the wrong model changes Loop3 offsets 8/9 from `0,0` to `4,4` (fresh-byte ordering), and Loop1/2 offsets 10/11 are `1,1`/`1,0` (the non-looping aborted halt) rather than zero. This is the same run shape as the reference diagnostic branch `a12a79a`, re-derived on current source.

### Task 2 GREEN

Exact command and result on `ae24c02`:

```
cmake --preset dev && cmake --build --preset dev --target bus.unit core.apu core.state_fork core.state_runahead && \
ctest --preset dev -R '^(bus[.]unit|core[.]apu|core[.]state_fork[.]stress|core[.]state_runahead)$' --output-on-failure
```

4/4 passed in 61.53 s (`core.apu` 0.02 s, `bus.unit` 0.09 s, `core.state_fork.stress` 52.42 s, `core.state_runahead` 61.52 s).

Supporting checks also passed: `header.c`, `header.cxx` and `core.state_reject` (3/3, 7.13 s), confirming state format 6 and ABI 1 are unchanged. `bus.unit` also reproduced the Plan 32-09 explicit key `4,4,4,4,4,4,3,4,1,1,0,0,0,0,0,0` and rejected its wrong models at offsets 6 and 7.

## Decisions Made

- The qualification oracle is the CPU-executed sweep, not the injected control (R-01). The injected `core.apu` implicit test is a mechanism control.
- No production change was made because none was needed: Plan 32-07's silent-cycle and fresh-byte changes already produced the correct completion boundary, and both get paths already call the stop window.
- The behaviour revision moved to 17 to record the now-pinned implicit contract per the plan's instruction. Because no emulated output changed, this is a contract/revision identity bump rather than a code delta; state format and ABI are untouched.

## Deviations from Plan

### The plan premise was falsified: the implicit path already met the pinned keys

- **Found during:** Task 1 (real-scheduler oracle on unmodified production).
- **Issue:** The plan expected the oracle to be RED on unmodified production and Task 2 to correct the implicit completion boundary. The oracle was GREEN: all three pre-1990 keys matched exactly, and the immediate-fresh-byte wrong model first differed at Loop3 offset 8. Plan 32-07's continuous silent cycles plus the `dmc_sample_ready` fresh-byte gate already supplied the required boundary, and `src/bus.c` already calls `nesturbator__dmc_stop_window` from both the standalone get (`dmc_dma`) and the OAM-overlap get (`oam_dmc_get`).
- **Fix:** No production edit was made. The oracle was committed as the qualification proof; the injected implicit control was relabeled as a mechanism control; the implicit completion and early-G ordering were documented; and the behaviour revision was raised 16 -> 17 as the plan directs.
- **Files modified:** `tests/cpu/dma_abort_sweep.h`, `tests/cpu/test_bus.c`, `tests/core/test_apu.c`, `README.md`, `include/nesturbator.h`.
- **Verification:** `bus.unit`, `core.apu`, `core.state_fork.stress`, `core.state_runahead`, `header.c`, `header.cxx` and `core.state_reject` all pass.
- **Impact:** The plan's acceptance oracle is satisfied and the implicit target is proven; the only unfulfilled letter of the plan is that `src/apu.c`/`src/bus.c` needed no change. This avoids unnecessary production churn and a behavior claim the code does not make.

### Revision bump without a code delta

- Because the production behavior was already correct, revision 17 records the verified implicit contract rather than changed output. Per `include/nesturbator.h`, raising the revision is not a breaking change and a state load does not enforce it, so the mechanical effect is nil. `state.format_pin` and `runner.write_hashes.content` were not edited (reserved for 32-11), and `core.api` still pins revision 13 until 32-11 repins it.

### No retune needed

- `ST_STRESS_G` stayed 3. `core.state_fork.stress` passed in 52.42 s and `core.state_runahead` in 61.52 s; the authorized owned-fixture retune was not used.

## Issues Encountered

- None beyond the falsified plan premise above. The oracle required no diagnostic iteration on current source because the reference guest shape transferred directly onto the existing `dma_oam_emit_*` helpers.

## Known Stubs

None. No placeholder data, skipped tests or unrun focused verification remains in the changed paths.

## Threat Flags

None. The change is test coverage and paired documentation; it adds no network endpoint, auth path, file access pattern or trust-boundary schema.

## Cleanup

- Task-owned logs are under `build/phase32-evidence/plan-32-10/`; no test or build processes remain.
- `STATE.md` and `ROADMAP.md` were intentionally not modified (sequential dispatch instruction).

## Next Phase Readiness

- Implicit DMA Abort (0x0a, sub-check 2) is proven by the real-scheduler oracle; the focused suite is green on `ae24c02`.
- Plan 32-05 requalification can rerun the full workflow and campaign now that all five correction plans have landed.
- Plan 32-11 should repin `core.api` and `state.format_pin` to behaviour revision 17 and state format 6. If the qualification route prefers to keep revision 16 because the implicit code delta was zero, only the revision literal and its prose need reverting; the oracle and documentation stand independently.
- Full qualification remains Plan 32-12.

## Self-Check: PASSED

- `tests/cpu/dma_abort_sweep.h`, `tests/cpu/test_bus.c`, `tests/core/test_apu.c`, `README.md` and `include/nesturbator.h` are modified and committed in `0421f0e` and `ae24c02`.
- Task 1 run on unmodified production is GREEN with the three keys exact; the wrong model first differs at Loop3 offset 8.
- Task 2 focused run: `bus.unit`, `core.apu`, `core.state_fork.stress` and `core.state_runahead` pass on the exact checkout; `header.c`, `header.cxx` and `core.state_reject` also pass.
- Behaviour revision 17, ABI 1, state format 6; `state.format_pin` and `runner.write_hashes.content` were not edited.
- `STATE.md` and `ROADMAP.md` were not modified.
