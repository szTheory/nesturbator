---
phase: 32-current-source-ntsc-dma-completion
plan: "08"
subsystem: core
tags: [nes, dmc, dma, oam, apu, bus, accuracycoin]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "07"
    provides: "The continuous silent output cycles and fresh-byte gating the DMC sample path relies on."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "01"
    provides: "The cycle-stepped OAM/DMC arbiter and the overlap mechanism controls retained here."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "03"
    provides: "The standalone split DMC fetch decode preserved unchanged."
provides:
  - "OAM source and destination slots derive from the global apu_get_put_phase; the local oam_get alternation and (ticks/24)&1 alignment are removed."
  - "An owned 32-offset real-scheduler oracle for the pinned DMC DMA + OAM DMA key, with a named pre-correction wrong model."
  - "Behaviour revision 15, ABI 1, state format 6."
affects: [32-05, 32-12]

# Actuals (#2632) — chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 11038
  tasks: 2
  commits: 2
  plan_head_before: f8f073e
  plan_head_after: 7baec3c

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "The OAM arbiter takes each upcoming cycle's slot from the global APU phase; a DMC halt and dummy ride OAM bus cycles and only the memory get steals a GET."

key-files:
  created:
    - tests/cpu/dma_oam_duration_sweep.h
  modified:
    - src/bus.c
    - include/nesturbator.h
    - README.md
    - tests/cpu/test_bus.c
    - tests/cpu/dma_landing_sweep.h

key-decisions:
  - "The qualification oracle is the pinned DMC DMA + OAM DMA guest driven through nesturbator__cpu_step and the ordinary bus entry points; the injected-state overlap tests remain mechanism controls only (R-01, R-03)."
  - "oam_dma reads the global apu_get_put_phase every cycle. The one-cycle OAM halt is explicit, and a DMC halt/dummy rides OAM's own cycles; only the DMC memory get steals a GET, with the following PUT idle to realign (R-02, R-03)."
  - "The arbiter is loop-local and not serialized, so state format stays 6. Emulated output changes, so behaviour revision moves 14 -> 15; ABI stays 1 (D-04)."
  - "The 32-03 standalone split fetch decode and the existing OAM-path get semantics are untouched; the standalone and OAM DMC fetch paths remain separate."

patterns-established:
  - "A real-scheduler 32-offset duration sweep reproduces the pinned key and rejects the pre-correction arbiter at the exact offset where the half-cycle alignment shifts the transfer."
  - "The observed bus copy exposes an opt-in read hook so a later test header can install a named wrong arbiter without a second include of src/bus.c."

requirements-completed: [DMA-05, DMA-06, DMA-07, DOC-01]

coverage:
  - id: D1
    description: "DMC DMA + OAM DMA (0x0a, sub-check 2) reproduces the pinned 32-entry key through the real CPU, bus, DMC scheduler and output unit; the pre-correction wrong model fails at offset 19."
    requirement: DMA-05
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^bus[.]unit$"
        status: pass
    human_judgment: false
  - id: D2
    description: "The 32-03 standalone split fetch decode and the overlap mechanism controls still pass unchanged."
    requirement: DMA-06
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^bus[.]unit$"
        status: pass
    human_judgment: false
  - id: D3
    description: "The OAM transfer still transfers every byte once and in order, and the stress/runahead continuation checks pass."
    requirement: DMA-07
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state_fork[.]stress$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state_runahead$"
        status: pass
    human_judgment: false
  - id: D4
    description: "README and the public header describe the global-phase rule with behaviour revision 15."
    requirement: DOC-01
    verification:
      - kind: unit
        ref: "cmake --build --preset dev --target bus.unit (README/header reviewed in the same commit)"
        status: pass
    human_judgment: false

# Metrics
duration: 95min
completed: 2026-12-08
status: complete
---

# Phase 32 Plan 08: Current-source NTSC DMA completion — DMC DMA + OAM DMA Summary

**Drove the OAM DMA arbiter from the global APU get/put phase, so the pinned DMC DMA + OAM DMA duration key `4,3,4,3,4,3,2,1,…,2,0,1,2,3,3,4,3,4,3,4,3` now reproduces through the real CPU, bus, DMC scheduler and output unit at all 32 offsets.**

## Performance

- **Duration:** about 95 min
- **Tasks:** 2 of 2 complete
- **Files changed:** 6 (1 created, 5 modified)
- **Commits:** 2 task commits (measured `git rev-list --count f8f073e..HEAD` = 2)

## Accomplishments

- **Task 1 (tracer, complete):** Added `tests/cpu/dma_oam_duration_sweep.h`, an owned CPU-executed re-implementation of the pinned `DMC DMA + OAM DMA` guest. It enables a real looping DMC sample through `$4015`/`$4010`/`$4012`/`$4013`, starts `$4014` at the pinned 32 successive phase offsets, and measures each transfer with the pinned `CalculateDMADuration` open-bus `$4000` loop. It asserts the exact 32-entry key and records the first differing offset. The RED run on unmodified source is retained.
- **Task 2 (auto, TDD, complete):** Rewrote `oam_dma` in `src/bus.c` so every source, destination and DMC-get decision reads the global `apu_get_put_phase`. The loop-local `oam_get` start and the `(ticks/24)&1` alignment are gone. The one-cycle OAM halt, the DMC-get-steals-an-OAM-get rule and the realigning idle put remain. `oam_dma` returns the fresh-byte ready state for the resumed bus read.
- The real-scheduler oracle is GREEN with the exact key, and the named pre-correction wrong model still fails at offset 19.
- Behaviour revision 14 -> 15; ABI stays 1; state format stays 6 because the arbiter is loop-local and not serialized. README and the public header describe the global-phase rule in the same commit.

## Task Commits

1. **Task 1: add real-scheduler DMC+OAM duration oracle** — `d0ec92b` (test)
2. **Task 2: drive OAM DMA slots from the global APU phase** — `7baec3c` (fix)

## Files Created/Modified

- `tests/cpu/dma_oam_duration_sweep.h` — owned 32-offset guest, pinned helper emitters, key, wrong-model arbiter, run harness.
- `tests/cpu/test_bus.c` — wires the real-scheduler sweep into `bus.unit`; prints the real/key/wrong arrays and first mismatches.
- `tests/cpu/dma_landing_sweep.h` — mechanical follow-through: the observed bus copy exposes an opt-in read hook (`test_observed_bus_read_hook`) so the new header can install the wrong arbiter without a second include of `src/bus.c`.
- `src/bus.c` — global-phase `oam_dma`; removed the local alternation and tick-parity alignment; preserved the one-cycle halt, DMC-get steal and realigning idle put.
- `include/nesturbator.h` — revision 15 comment and macro.
- `README.md` — revision 15 prose and the global-phase OAM DMA rule.

## RED and GREEN evidence

Retained under `build/phase32-evidence/plan-32-08/` (ignored by Git).

### Task 1 RED on unmodified source

Source identity `f8f073ef57748a414cc00c731acb6211a7aac131` on `phase/31-v12-closeout`. `./build/dev/tests/bus.unit` exited 1. First mismatch:

```
tests/cpu/test_bus.c:416: real.first_mismatch == 0xffu failed: 19 != 255
tests/cpu/test_bus.c:418: real.values[i] == dma_oam_key[i] failed: 0 != 1
tests/cpu/test_bus.c:418: real.values[i] == dma_oam_key[i] failed: 1 != 2
tests/cpu/test_bus.c:418: real.values[i] == dma_oam_key[i] failed: 2 != 0
...
dmc+oam real: reached=1 check=4 pretest=1 steps=45586 cycles=148575
dmc+oam real first=19 values: 4 3 4 3 4 3 2 1 2 1 2 1 2 1 2 1 2 1 2 0 1 2 3 3 4 3 4 3 4 3 4 3
dmc+oam key:  values: 4 3 4 3 4 3 2 1 2 1 2 1 2 1 2 1 2 1 2 1 2 0 1 2 3 3 4 3 4 3 4 3
```

The unmodified arbiter's locally started alternation and half-cycle alignment shift the late-transfer durations starting at offset 19.

### Task 2 GREEN

Exact command and result on `7baec3c`:

```
cmake --preset dev && cmake --build --preset dev --target bus.unit core.apu core.state_fork core.state_runahead && \
ctest --preset dev -R '^(bus[.]unit|core[.]apu|core[.]state_fork[.]stress|core[.]state_runahead)$' --output-on-failure
```

4/4 passed in 61.28 s (`bus.unit` 0.03 s, `core.apu` 0.02 s, `core.state_fork.stress` 51.83 s, `core.state_runahead` 61.27 s). Captured sweep:

```
dmc+oam real: reached=1 check=4 pretest=1 steps=44710 cycles=146271
dmc+oam real first=255 values: 4 3 4 3 4 3 2 1 2 1 2 1 2 1 2 1 2 1 2 1 2 0 1 2 3 3 4 3 4 3 4 3
dmc+oam key:  values: 4 3 4 3 4 3 2 1 2 1 2 1 2 1 2 1 2 1 2 1 2 0 1 2 3 3 4 3 4 3 4 3
dmc+oam wrong first=19 values: 4 3 4 3 4 3 2 1 2 1 2 1 2 1 2 1 2 1 2 0 1 2 3 3 4 3 4 3 4 3 4 3
```

`first=255` is the sentinel for an exact match. `CheckDMATiming` returns 4 and the open-bus pretest result is 1, confirming the measurement method itself is calibrated.

The wrong model is a test-local copy of the pre-correction arbiter, compiled in by default under `DMA_OAM_SWEEP_WRONG_MODEL` and selectable at runtime for the assertion. It fails the key at the same offset as the RED run.

### Mechanism controls

`bus.unit` also passed the existing baseline 514-cycle, interior +2, terminal +1/+3, 256-byte ordered content, and DMC fetch/address controls, plus the 32-03 standalone split-decode controls (`$4015`/`$4016`/`$4017`, parked `$4020`). These are mechanism controls, not qualification oracles.

## Decisions Made

- The OAM halt is explicit and phase-independent; every later slot comes from the global phase. A DMC halt/dummy is not a separate cycle: it rides OAM's own bus cycle, and only the memory get steals a GET. This matches the pinned `[DMC put (Halt), OAM put]` / `[DMC get (Halt), OAM get]` description.
- The `remaining != 0` halt guard from the superseded arbiter was dropped. `dma_pending` is the authoritative request flag, and an already-armed request must still run after a `$4015` disable, matching the standalone `dmc_dma` path.
- The wrong model is the pre-correction code, not a synthetic phase tweak, so the oracle rejects the exact regression that the campaign exposed.
- `ST_STRESS_G` stayed 3: the corrected arbiter preserves the two-cycle interior overlap, and the stress straddle still reaches pending OAM on both boards.

## Deviations from Plan

### Mechanical follow-through outside the declared Task 2 file set

**1. Extended `tests/cpu/dma_landing_sweep.h` with an opt-in observed-bus hook.**
- **Found during:** Task 1 oracle wiring.
- **Issue:** The observed copy already includes `src/bus.c`; a second include for a test-local wrong arbiter would duplicate every static helper.
- **Fix:** The bus include now renames the production read to `test_observed_bus_read_production` and exposes `test_observed_bus_read`, which delegates through `test_observed_bus_read_hook`. The new header installs the pre-correction arbiter for the wrong-model run only. With no hook installed the landing oracle behaves exactly as before.
- **Verification:** `bus.unit` passes, including the landing oracle's observed-vs-real equality check.

### Termination bug found during Task 2

**2. The first corrected draft did not terminate on the 256th OAM byte.**
- **Found during:** the first GREEN attempt, which hung in `test_oam_dma_baseline`.
- **Issue:** `offset` advances on the source read, so after the 256th read `offset == 256` while the last byte was still latched. The destination condition also required `offset < 256`, so the final write never happened.
- **Fix:** The destination condition now depends only on a latched byte, and the source condition waits while a byte is latched. A stack sample located the loop; the temporary guard and debug include were removed before the commit.
- **Verification:** baseline and overlap controls pass, and the full sweep terminates at 44,710 steps.

### No retune needed

- `ST_STRESS_G` stayed 3. `core.state_fork.stress` reached the pending OAM/DMC/IRQ straddle and passed in 51.83 s; `core.state_runahead` passed in 61.27 s. The authorized `tests/state_test.h` deviation was not used.

### Reserved pins

- `state.format_pin`, `runner.write_hashes.content`, `core.api`, `provider.profile`, `vector.api_policy` and the docs/provider revision literals remain red until Plan 32-11 repins them. They were not edited here, per the hard constraints. State format stayed 6, so `runner.write_hashes.content` is unaffected by this change.

## Issues Encountered

- The pinned guest's `CalculateDMADuration` and clockslide helpers were ported from the pinned MIT assembly shape and the `a12a79a` diagnostic branch. The exact key passing at all 32 offsets, with `CheckDMATiming = 4` and pretest = 1, independently validates the port.
- The first RED run crashed with SIGBUS because the test helper wrote `$FFC0` at an unmasked PRG offset; the helper now masks with `0x3FFF` for the 16 KiB NROM mirror.

## Known Stubs

None. No placeholder data, skipped tests or unrun focused verification remains in the changed paths.

## Threat Flags

None. The change is internal DMA cycle arbitration and paired documentation; it adds no network endpoint, auth path, file access pattern or trust-boundary schema.

## Cleanup

- Task-owned logs are under `build/phase32-evidence/plan-32-08/`; no test or build processes remain.
- `STATE.md` and `ROADMAP.md` were intentionally not modified (sequential dispatch instruction).

## Next Phase Readiness

- DMC DMA + OAM DMA (0x0a, sub-check 2) is reproduced by the real-scheduler oracle and the focused suite is green on `7baec3c`.
- Plan 32-05 requalification can rerun the full workflow and campaign once the remaining correction plans (Explicit DMA Abort, Implicit DMA Abort) land, or confirm this target alone in a bounded run.
- The reserved format/revision repins remain Plan 32-11 scope; full qualification remains Plan 32-12.

## Self-Check: PASSED

- `tests/cpu/dma_oam_duration_sweep.h` exists and is committed in `d0ec92b`.
- Task 1 RED captured on unmodified source at `f8f073e`; Task 2 GREEN captured at `7baec3c`.
- `bus.unit`, `core.apu`, `core.state_fork.stress` and `core.state_runahead` all pass on the exact checkout.
- The exact 32-entry key passes at every offset; the wrong model fails at offset 19.
- Behaviour revision 15, ABI 1, state format 6; `state.format_pin` and `runner.write_hashes.content` were not edited.
