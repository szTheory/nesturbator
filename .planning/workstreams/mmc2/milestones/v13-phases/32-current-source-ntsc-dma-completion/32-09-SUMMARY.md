---
phase: 32-current-source-ntsc-dma-completion
plan: "09"
subsystem: core
tags: [nes, dmc, dma, abort, apu, bus, accuracycoin]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "07"
    provides: "Continuous silent DMC output cycles and fresh-byte gating, from which the stop window is re-derived."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "08"
    provides: "The global-phase OAM arbiter and the real-scheduler sweep harness this oracle reuses."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "02"
    provides: "The serialized one-shot abort countdown, state format 5, and the abort mechanism controls corrected here."
provides:
  - "The pinned Explicit DMA Abort 16-entry key 4,4,4,4,4,4,3,4,1,1,0,0,0,0,0,0 through the real CPU, bus, DMC timer, output unit and $4015 decode."
  - "A one-clock PUT pre-arm at the reader stop; only a write whose own cycle is the halt clock suppresses the abort."
  - "Behaviour revision 16, ABI 1, state format 6."
affects: [32-05, 32-10, 32-12]

# Actuals (#2632) — chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 9431
  tasks: 2
  commits: 2
  plan_head_before: 6ba6218
  plan_head_after: f123786

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "A reader stop one CPU clock before the output boundary pre-arms the ordinary PUT reload; two or three clocks before leaves the one-shot aborted halt."
    - "A CPU write suppresses the aborted halt only when its own APU clock is the halt clock; earlier writes leave the countdown to expire on the later read."

key-files:
  created:
    - tests/cpu/dma_abort_sweep.h
  modified:
    - src/apu.c
    - src/bus.c
    - tests/core/test_apu.c
    - tests/cpu/test_bus.c
    - tests/cpu/dma_landing_sweep.h
    - README.md
    - include/nesturbator.h

key-decisions:
  - "The qualification oracle is the pinned Explicit DMA Abort guest driven through nesturbator__cpu_step and the ordinary bus entry points; the injected-state core.apu abort tests remain mechanism controls only (R-01, R-03)."
  - "The stop window is re-derived from the continuous-silent-cycle output unit: 2*max(counter,1) - (phase != 0) CPU clocks to the next output boundary, valid on GET and PUT. The two-or-three-clock abort window is retained."
  - "The offset-7 pre-arm schedules the ordinary four-cycle PUT reload in the existing fields (dma_pending, dma_halt_phase); it is not a second abort and needs no new serialized state."
  - "bus_write no longer clears the countdown unconditionally; its own APU clock decrements it, so only the halt-delaying write suppresses the abort and an already armed request still completes."
  - "Behaviour revision moves 15 -> 16 because emulated output changes; ABI stays 1 and state format stays 6 because the existing abort_delay field already carries the meaning (D-04)."

patterns-established:
  - "A real-scheduler 16-offset duration sweep reproduces the pinned explicit-abort key and rejects named wrong models at exact offsets."
  - "The observed bus copy exposes read and write hooks so a test header can install a wrong model without a second include of src/bus.c."

requirements-completed: [DMA-05, DMA-06, DMA-08, DOC-01]

coverage:
  - id: D1
    description: "Explicit DMA Abort (0x0a, sub-check 2) reproduces the pinned 16-entry key through the real CPU, bus, DMC scheduler and output unit; the missing-pre-arm wrong model fails at offset 7 and the unconditional armed-request cancel at offset 6."
    requirement: DMA-05
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^bus[.]unit$"
        status: pass
    human_judgment: false
  - id: D2
    description: "The corrected injected-state abort controls agree: the two-or-three-clock window leaves one halted read, the one-clock stop pre-arms a PUT reload, and an earlier write does not cancel the countdown."
    requirement: DMA-06
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]apu$"
        status: pass
    human_judgment: false
  - id: D3
    description: "The DMA landing and DMC+OAM real-scheduler oracles and the 32-03 split decode are not regressed; the stress and runahead continuation checks pass without retuning."
    requirement: DMA-08
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^(core[.]state_fork[.]stress|core[.]state_runahead)$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^bus[.]unit$"
        status: pass
    human_judgment: false
  - id: D4
    description: "README and the public header describe the offset-7 PUT reload and the halt-delaying write rule with behaviour revision 16, ABI 1 and state format 6."
    requirement: DOC-01
    verification:
      - kind: unit
        ref: "ctest --preset dev -R ^header[.](c|cxx)$"
        status: pass
    human_judgment: false

# Metrics
duration: 13min
completed: 2026-12-09
status: complete
---

# Phase 32 Plan 09: Current-source NTSC DMA completion — Explicit DMA Abort Summary

**The DMC reader stop now arms from the real next output boundary: a one-clock stop pre-arms the ordinary four-cycle PUT reload, a two-or-three-clock stop leaves the one-shot aborted halt, and only a write whose own cycle is the halt clock suppresses it, so the pinned Explicit DMA Abort key `4,4,4,4,4,4,3,4,1,1,0,0,0,0,0,0` reproduces through the real CPU, bus, DMC timer, output unit and `$4015` decode.**

## Performance

- **Duration:** about 13 min
- **Started:** 2026-12-09T03:33:19Z
- **Completed:** 2026-12-09T03:45:46Z
- **Tasks:** 2 of 2 complete
- **Files changed:** 8 (1 created, 7 modified)
- **Commits:** 2 (measured `git rev-list --count 6ba6218..HEAD`)

## Accomplishments

- **Task 1 (tracer, complete):** Added `tests/cpu/dma_abort_sweep.h`, an owned CPU-executed re-implementation of the pinned AccuracyCoin `Explicit DMA Abort` guest. It runs only through `nesturbator__cpu_step` and the ordinary bus entry points: the real DMC request scheduler, output unit and GET/PUT phase produce the answer. It disables the reader through `$4015` at 16 successive phase offsets and measures each duration with the pinned `CalculateDMADuration` open-bus loop. It asserts the key exactly and retains the first differing offset. The RED run on unmodified source is retained below.
- **Task 2 (auto, TDD, complete):** `$4015` disable now pre-arms the ordinary PUT reload when the stop is one clock before the output boundary with a full buffer, `bits == 0` and `counter == 1`; the two-or-three-clock aborted halt is retained and an already armed request still completes. `nesturbator__dmc_stop_window` is re-derived from the continuous-silent-cycle output unit. `nesturbator__bus_write` no longer clears the countdown unconditionally.
- Corrected and relabelled the injected-state abort controls in `core.apu`; the earlier-write case now proves the countdown survives to the later read.
- Behaviour revision 15 -> 16; state format stays 6 and ABI stays 1. README and the public header document the offset-7 reload and the halt-delaying write rule in the same commit.

## Task Commits

1. **Task 1: add real-scheduler explicit-abort sweep** — `4500616` (test)
2. **Task 2: arm the DMC abort from the real next-halt boundary** — `f123786` (fix)

## Files Created/Modified

- `tests/cpu/dma_abort_sweep.h` — owned 16-offset guest, key, named wrong models, and run harness.
- `tests/cpu/test_bus.c` — wires the abort sweep into `bus.unit`; prints the real/key/wrong arrays and first mismatches.
- `tests/cpu/dma_landing_sweep.h` — mechanical follow-through: the observed bus copy exposes a write hook so the abort wrong models run through the same production code.
- `src/apu.c` — one-clock PUT pre-arm, retained two-or-three-clock abort, cancelled-only-in-enable-delay rule, and the re-derived stop window.
- `src/bus.c` — removed the unconditional countdown clear; the write's own APU clock consumes it.
- `tests/core/test_apu.c` — corrected explicit-window and write-suppression mechanism controls, relabelled as mechanism controls.
- `README.md`, `include/nesturbator.h` — behaviour revision 16 prose and the offset-7 reload / halt-delaying write rule.

## RED and GREEN evidence

Retained under `build/phase32-evidence/plan-32-09/` (ignored by Git).

### Task 1 RED on unmodified production

Production reverted to `6ba6218`; the oracle and test infrastructure were unchanged. `./build/dev/tests/bus.unit` exited 1. The first pinned-key mismatch was offset 7:

```
dma abort real: reached=1 check=4 pretest=1 steps=26196 cycles=77285
dma abort real first=7 values: 4 4 4 4 4 4 3 0 1 1 0 0 0 0 0 0
dma abort key:  values: 4 4 4 4 4 4 3 4 1 1 0 0 0 0 0 0
```

`CheckDMATiming` returned 4 and the open-bus pretest returned 1, so the measurement method was calibrated; the only mismatch was the missing one-clock pre-arm at offset 7.

### Task 2 GREEN

Exact command and result on `f123786`:

```
cmake --preset dev && cmake --build --preset dev --target bus.unit core.apu core.state_fork core.state_runahead && \
ctest --preset dev -R '^(bus[.]unit|core[.]apu|core[.]state_fork[.]stress|core[.]state_runahead)$' --output-on-failure
```

4/4 passed in 63.64 s (`bus.unit` 0.05 s, `core.apu` 0.02 s, `core.state_fork.stress` 54.16 s, `core.state_runahead` 63.63 s). Captured sweep:

```
dma abort real: reached=1 check=4 pretest=1 steps=27072 cycles=79589
dma abort real first=255 values: 4 4 4 4 4 4 3 4 1 1 0 0 0 0 0 0
dma abort key:  values: 4 4 4 4 4 4 3 4 1 1 0 0 0 0 0 0
dma abort wrong-uncond-cancel first=6 values: 4 4 4 4 4 4 0 0 1 1 0 0 0 0 0 0
dma abort wrong-no-prearm first=7 values: 4 4 4 4 4 4 3 0 1 1 0 0 0 0 0 0
dma abort wrong-any-write first=255 values: 4 4 4 4 4 4 3 4 1 1 0 0 0 0 0 0
```

`first=255` is the sentinel for an exact match. The observed copy (same sources, no wrong model) agrees with the linked production run, so the wrong models are installed on the same production path.

### Wrong models

- **Unconditional cancel of an already-armed request** (wrong model 3): fails at offset 6, where an armed GET load must still complete. This directly rejects the plan's "an already armed request still completes" truth.
- **Missing offset-7 pre-arm** (wrong model 2): fails at offset 7.
- **Superseded any-write countdown clear** (wrong model 1): compiled and probed, but the pinned explicit sweep places no CPU write inside the two-or-three-clock window, so it reproduces the key. The corrected `core.apu` write-suppression control is the rejection point for that rule (see Deviations).

### Mechanism controls

`core.apu` passes the corrected explicit-abort window (2/3-clock abort, 1-clock pre-arm PUT reload, 4-clock no halt), the write-suppression control (an earlier write leaves the countdown; a halt-clock write consumes it), and the implicit abort window. `header.c`/`header.cxx` and `core.state_reject` pass, confirming state format 6 is unchanged.

## Decisions Made

- The one-clock stop does not cancel the refill; the disable pre-arms `dma_pending = 1, dma_halt_phase = 0` so the imminent output clock's ordinary PUT reload still happens. It reuses existing serialized fields, so state format stays 6.
- The stop window is expressed as `2*max(counter,1) - (phase != 0)` CPU clocks from the post-clock phase, which is the real distance to the next output boundary for the continuous-silent-cycle output unit on both GET and PUT.
- A disable cancels a request only while it is still waiting out its enable delay; an already armed request finishes. This matches the pinned offset-6 GET load (duration 3).
- The real-scheduler oracle, not the injected-state controls, is the qualification oracle (R-01). The injected controls are mechanism controls.

## Deviations from Plan

### Wrong-model coverage of the any-write countdown clear

- **Found during:** Task 1/2 oracle work.
- **Issue:** The plan asked both wrong-model switches to fail the 16-entry key. The literal superseded 32-02 rule (clear the countdown on any write in the window) does not change this pinned sweep, because the guest executes no CPU write inside the two-or-three-clock window (the next instruction is `TXA`, then a `JSR` whose stack pushes land about six cycles later).
- **Fix:** Added a third wrong model that the key does reject: unconditional cancellation of an already-armed request, which fails at offset 6 and exercises the plan's "an already armed request still completes" truth. Kept the literal any-write clear as a compiled probe that reproduces the key, and documented that the corrected `core.apu` write-suppression mechanism control rejects it. This avoids claiming key-level coverage the pinned sweep does not provide.
- **Files modified:** `tests/cpu/dma_abort_sweep.h`, `tests/cpu/test_bus.c`, `tests/core/test_apu.c`.
- **Verification:** `bus.unit` and `core.apu` pass; the missing-pre-arm and unconditional-cancel wrong models fail at offsets 7 and 6.

### Mechanical test-infrastructure change outside the declared file set

**1. Added a write hook to the observed bus copy.**
- **Found during:** Task 1 oracle wiring.
- **Issue:** The wrong models live at the write seam, but the observed copy only exposed a read hook.
- **Fix:** `tests/cpu/dma_landing_sweep.h` now renames the production write to `test_observed_bus_write_production` and exposes `test_observed_bus_write` through a hook, mirroring the read hook. With no hook installed the observed copy is byte-for-byte production behavior.
- **Verification:** The observed run agrees with the linked production run.

### No retune needed

- `ST_STRESS_G` stayed 3. `core.state_fork.stress` passed in 54.16 s and `core.state_runahead` in 63.63 s; the authorized owned-fixture retune was not used.

### Reserved pins

- `core.api` still expects behaviour revision 13, and `state.format_pin`/`runner.write_hashes.content` are repinned by Plan 32-11. They were not edited here. State format stayed 6, so no serialized layout changed.

## Issues Encountered

- The first oracle draft omitted the Clockslide table emission, so the guest jumped into `$EA` filler and never reached the sweep; adding `dma_oam_emit_clock_table()` before the measurement helpers fixed it.
- The observed-bus write rename collided with an existing non-static forward declaration; the declaration was updated to the renamed production symbol.
- `bus_write` previously captured `abort_pending` and cleared it after the clock; removing that capture is what lets the write's own clock decide, matching the reference model.

## Known Stubs

None. No placeholder data, skipped tests or unrun focused verification remains in the changed paths.

## Threat Flags

None. The change is internal DMC/APU cycle behavior and paired documentation; it adds no network endpoint, auth path, file access pattern or trust-boundary schema.

## Cleanup

- Task-owned logs are under `build/phase32-evidence/plan-32-09/`; no test or build processes remain.
- `STATE.md` and `ROADMAP.md` were intentionally not modified (sequential dispatch instruction).

## Next Phase Readiness

- Explicit DMA Abort (0x0a, sub-check 2) is reproduced by the real-scheduler oracle and the focused suite is green on `f123786`.
- Plan 32-05 requalification can rerun the full workflow and campaign once the remaining correction plan (Implicit DMA Abort) lands, or confirm this target alone in a bounded run.
- The write-suppression rule is verified at mechanism level here; the implicit-abort plan (32-10) is expected to exercise a halt-on-write case in its own key.
- The reserved format/revision repins remain Plan 32-11 scope; full qualification remains Plan 32-12.

## Self-Check: PASSED

- `tests/cpu/dma_abort_sweep.h` exists and is committed in `4500616`.
- Task 1 RED captured on unmodified production at `6ba6218` (first mismatch offset 7); Task 2 GREEN captured at `f123786`.
- `bus.unit`, `core.apu`, `core.state_fork.stress` and `core.state_runahead` all pass on the exact checkout; `header.c`, `header.cxx` and `core.state_reject` also pass.
- The exact 16-entry key passes at every offset; the missing-pre-arm wrong model fails at offset 7 and the unconditional armed-request cancel at offset 6.
- Behaviour revision 16, ABI 1, state format 6; `state.format_pin` and `runner.write_hashes.content` were not edited.
