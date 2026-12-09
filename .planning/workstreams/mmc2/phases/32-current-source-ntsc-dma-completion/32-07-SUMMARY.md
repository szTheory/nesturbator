---
phase: 32-current-source-ntsc-dma-completion
plan: "07"
subsystem: core
tags: [nes, dmc, dma, apu, bus, state, accuracycoin]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "03"
    provides: "The split DMC sample-fetch decode and the current bus/APU seams this plan corrects."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "01"
    provides: "The cycle-stepped OAM/DMC arbiter and the write-retry path retained here."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "02"
    provides: "The serialized one-shot abort countdown, state format 5, and the continuation-test pattern."
provides:
  - "The DMC output unit clocks continuous silent eight-bit cycles; silence gates the DAC, not the bit counter."
  - "A fresh DMC get byte is buffered for the next byte cycle (dmc_sample_ready gating through the real bus)."
  - "Serialized latched silence meaning, state format 6, behaviour revision 14, ABI 1, no converter."
  - "An owned CPU-executed Test 9 oracle that passes with the four-cycle PUT-halt form and a final $4000 read of 0."
affects: [32-05, 32-08, 32-09, 32-10, 32-11, 32-12]

# Actuals (#2632) — chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 16538
  tasks: 2
  commits: 2
  plan_head_before: 0625abe
  plan_head_after: 0172184

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Continuous silent output cycles: an empty sample buffer starts an eight-bit cycle whose silence flag skips only the DAC step."
    - "Fresh-byte visibility is a synchronous bus argument, not serialized history; only the latched per-cycle silence meaning is saved."

key-files:
  created:
    - tests/cpu/dma_landing_sweep.h
  modified:
    - src/apu.c
    - src/bus.c
    - src/internal.h
    - src/state.c
    - tests/core/test_apu.c
    - tests/core/test_state.c
    - tests/core/test_state_reject.c
    - tests/cpu/test_bus.c
    - tests/header/header_c.c
    - tests/header/header_cxx.cpp
    - README.md
    - include/nesturbator.h

key-decisions:
  - "The qualification oracle is the pinned Test 9 guest driven through nesturbator__cpu_step and the ordinary bus entry points; the injected-state core.apu tests are mechanism controls only (R-01, R-03)."
  - "Silence is latched when an eight-bit cycle starts and applies to the whole cycle, so a save can land mid-byte and resume the same next action; it is serialized with bound 1 (D-04)."
  - "A GET's byte is unavailable to the immediately following output edge; dmc_sample_ready is 0 on the resumed read after a get and 1 everywhere else, including through an OAM transfer (R-02, R-04)."
  - "State format moves 5 -> 6 because serialized bytes and their meaning changed; behaviour revision moves 13 -> 14 because emulated output changes; ABI stays 1 and format 5 is refused without a converter."
  - "The write-retry (dma_halt_phase ^= 1) was retained: the pinned sequence still requires a write-blocked load to retry on the opposite phase."

patterns-established:
  - "Test-local observed copies of src/bus.c and src/cpu.c prove the oracle matches the linked production code and carry a named wrong model."
  - "Real-scheduler qualification oracles measure whole-instruction tick deltas and DMC state transitions instead of injecting counter/phase/bits."

requirements-completed: [DMA-05, DMA-06, DMA-08, DOC-01]

coverage:
  - id: D1
    description: "DMA Landing on Write (0x26, sub-check 9) reproduced through the real DMC scheduler: the one-write-delayed load halts on PUT, the final $4000 read takes the four-cycle PUT-halt form and returns 0, and the skip-silent wrong model fails it."
    requirement: DMA-05
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^bus[.]unit$"
        status: pass
    human_judgment: false
  - id: D2
    description: "Continuous silent cycles and fresh-byte gating through the real APU clock and bus seam."
    requirement: DMA-06
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]apu$"
        status: pass
    human_judgment: false
  - id: D3
    description: "Serialized latched silence meaning at format 6, with a reachable mid-byte save/load that continues identically and diverges when the field is dropped."
    requirement: DMA-08
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state_reject$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state_fork[.]stress$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state_runahead$"
        status: pass
    human_judgment: false
  - id: D4
    description: "README and the public header describe the silent-cycle and fresh-byte rule with the derived revision and format."
    requirement: DOC-01
    verification:
      - kind: unit
        ref: "ctest --preset dev -R ^header[.](c|cxx)$"
        status: pass
    human_judgment: false

# Metrics
duration: 110min
completed: 2026-12-08
status: complete
---

# Phase 32 Plan 07: Current-source NTSC DMA completion — DMA Landing on Write Summary

**Restored the DMC output unit's continuous silent eight-bit cycles and fresh-byte gating, so the pinned AccuracyCoin Test 9 sequence takes the four-cycle PUT-halt form and the final `$4000` open-bus read is 0 through the real CPU/DMC scheduler.**

## Performance

- **Duration:** about 110 min
- **Tasks:** 2 of 2 complete
- **Files modified:** 12 (plus 1 created)
- **Commits:** 2 task commits (measured `git rev-list --count 0625abe..HEAD` = 2)

## Accomplishments

- **Task 1 (tracer, complete):** Added `tests/cpu/dma_landing_sweep.h`, an owned CPU-executed re-implementation of the pinned Test 9 guest. It drives only `nesturbator__cpu_step` and the ordinary bus read/write entry points, so the real DMC request scheduler, enable delay and GET/PUT phase produce the answer. Test-local observed copies of `src/bus.c` and `src/cpu.c` prove the oracle matches the linked production code and carry the named skip-silent-cycle wrong model. The run on unmodified source was RED.
- **Task 2 (auto, complete):** The output unit now starts an eight-bit cycle on every output clock; silence gates the DAC only. `dmc_sample_ready` is threaded from the bus through `cycle()` into `nesturbator__apu_clock`: 0 on the resumed read immediately after a memory get and 1 everywhere else, including through an OAM transfer. The latched silence meaning is serialized with its own bound.
- State format 5 -> 6 and behaviour revision 13 -> 14; ABI stays 1 and format 5 is refused without a converter.
- Added a reachable mid-byte save/load continuation in `core.state` that continues identically and diverges when `silence` is dropped. Relabelled the injected landing tests in `core.apu` as mechanism controls.
- The real-scheduler oracle is GREEN with the pinned form, and the skip-silent wrong model still fails it.

## Task Commits

1. **Task 1: add real-scheduler DMA landing oracle** — `b4c602e` (test)
2. **Task 2: restore continuous silent cycles and fresh-byte gating** — `0172184` (fix)

## Files Created/Modified

- `tests/cpu/dma_landing_sweep.h` — owned Test 9 guest emitter, observed production copies, wrong model, and result capture.
- `tests/cpu/test_bus.c` — wires the real-scheduler oracle into `bus.unit`; renamed the file-scope instance to avoid shadowing the included sources.
- `src/apu.c` — continuous silent cycles, latched silence, fresh-byte gating, `dmc_sample_ready` parameter.
- `src/bus.c` — `cycle()`/`bus_read_cycle()`/OAM helpers thread `dmc_sample_ready`; resumed read after a get passes 0; writes and OAM cycles pass 1.
- `src/internal.h` — `dmc.silence` field and the `nesturbator__apu_clock` contract.
- `src/state.c` — serializes `dmc.silence` with bound 1.
- `tests/core/test_state.c` — `dmc_silence_reachable_continuation`.
- `tests/core/test_state_reject.c` — format probes 0-5/7 and the `apu.dmc.silence` bound row.
- `tests/core/test_apu.c` — direct `apu_clock` calls pass 1; injected landing tests labelled mechanism controls.
- `tests/header/header_c.c`, `tests/header/header_cxx.cpp` — format-6 asserts.
- `README.md`, `include/nesturbator.h` — revision 14 / format 6 prose and the silent-cycle/fresh-byte rule.

## RED and GREEN evidence

Retained under `build/phase32-evidence/plan-32-07/` (ignored by Git).

### Task 1 RED on unmodified source

`./build/dev/tests/bus.unit` exited 1. First mismatch:

```
tests/cpu/test_bus.c:353: real.halt_pending_before == 1u failed: 0 != 1
tests/cpu/test_bus.c:356: real.final_cycles == 7u failed: 4 != 7
tests/cpu/test_bus.c:357: real.final_a == 0u failed: 0x40 != 0x0
tests/cpu/test_bus.c:360: real.address_after == 0xffc1u failed: 65472 != 65473
tests/cpu/test_bus.c:361: real.open_bus_after == 0u failed: 0x40 != 0x0
tests/cpu/test_bus.c:362: real.remaining_after == 0u failed: 1 != 0
```

The unmodified output unit skipped the silent cycle, so no pending request reached the landing boundary: the final `$4000` read cost four cycles and returned `$40`.

### Task 2 GREEN

The oracle's observation points were refined during Task 2 to the actual pinned form (the one-write-delayed load halts during the slide; the final `$4000` read is the reload's four-cycle PUT-halt form). Captured result on the corrected source:

```
landing real: reached=1 pretest=1 wait=30012 load_halt=1 phase=0 cycles=10 \
  final_cycles=8 A=00 pending=0 buffer=00 open=00
landing wrong: reached=1 load_halt=1 phase=0 final_cycles=4 A=40
```

- `phase=0` is PUT for the one-write-delayed load; its halted instruction cost 10 cycles (six ordinary JSR cycles plus the four DMA cycles).
- The final `$4000` read cost eight cycles (four ordinary LDA cycles plus the four PUT-halt DMA cycles) and returned 0.
- The skip-silent wrong model changes the observation (four cycles, `A=$40`), so the same oracle rejects it.

Exact command and result:

```
cmake --preset dev && cmake --build --preset dev --target core.apu bus.unit core.state \
  core.state_reject header.c header.cxx core.state_fork core.state_runahead && \
ctest --preset dev -R '^(core[.]apu|bus[.]unit|core[.]state|core[.]state_reject|header[.](c|cxx)|core[.]state_fork[.]stress|core[.]state_runahead)$' \
  --output-on-failure
```

8/8 passed in 61.22 s (core.state 4.86 s, core.apu 0.02 s, header.cxx 0.00 s, bus.unit 0.01 s, header.c 0.00 s, core.state_reject 7.15 s, core.state_fork.stress 52.12 s, core.state_runahead 61.21 s). Source identity at the GREEN run: `0172184` on `phase/31-v12-closeout`.

`runner.write_hashes` passed (30.26 s); the generated `tests/hashes.txt` differs from the committed file only in the `state_format` row. `state.format_pin` fails by design because it still pins format 5; that repin is reserved for 32-11, as are the `core.api` revision pin and the provider/vector/hosted revision consumers.

## Decisions Made

- The one-write-delayed load's halt and the final read's halt are both PUT-phase four-cycle forms. The oracle observes the load halt during the slide and the final read's extra four cycles, matching the pinned answer key rather than requiring a single halt at the final instruction.
- `dmc_sample_ready` is a synchronous bus argument and is not serialized. Only the latched per-cycle `silence` meaning crosses a save boundary, because a save can land mid-byte.
- The existing write-retry (`dma_halt_phase ^= 1`) was retained; the pinned sequence still needs it. The `$4015` disable pre-arm added by the reference branch belongs to the explicit-abort plan and was not ported here.

## Deviations from Plan

### Mechanical follow-through outside the declared Task 2 file set

**1. Updated `tests/cpu/test_bus.c` and `tests/cpu/dma_landing_sweep.h` for the new `nesturbator__apu_clock` signature.**
- **Found during:** Task 2 build.
- **Issue:** Task 2 adds the `dmc_sample_ready` parameter, but the Task 1 oracle's observed copy defined a one-argument wrapper.
- **Fix:** The wrapper now takes and forwards `dmc_sample_ready`; the wrong model forces immediate visibility as a second named switch.
- **Files modified:** `tests/cpu/dma_landing_sweep.h`, `tests/cpu/test_bus.c`.
- **Verification:** `bus.unit` passes with the corrected oracle and rejects the wrong model.

### Oracle observation correction

**2. Refined the Task 1 oracle to the actual pinned halt points.**
- **Found during:** Task 2 GREEN run.
- **Issue:** The Task 1 oracle assumed the halt was pending before the final LDA and that the final read cost seven cycles. The pinned sequence arms the reload at the output boundary and the final read takes four ordinary plus four DMA cycles (eight total); the one-write-delayed load halts earlier in the slide.
- **Fix:** The oracle now records the one-write-delayed load's halt phase and cycle cost, and the final read's eight-cycle form and value. The RED log from `b4c602e` is retained unchanged.
- **Verification:** The corrected oracle passes and the wrong model changes the final observation.

**3. On unmodified source the production output unit already was the skip-silent wrong model.**
- **Issue:** The Task 1 wrong-model switch could not change the observation before the correction, because production and the wrong model were the same behavior.
- **Resolution:** After the correction the switch is meaningful: the real model gives `final_cycles=8, A=0`; the wrong model gives `final_cycles=4, A=$40`. This is recorded as the Task 2 wrong-model rejection.

### No retune needed

- `ST_STRESS_G` stayed 3. `core.state_fork.stress` reached pending OAM, DMC and IRQ on both boards and passed in 52.12 s.

## Issues Encountered

- The first oracle draft zeroed the emitted program after emitting the DMASync helper, so the guest jumped into empty memory and never reached Test 9. Moving the clear before the helper emission fixed it.
- The initial cycle-count expectation (seven) was one cycle short: the PUT-halt form is four extra cycles on a four-cycle absolute read. The corrected oracle asserts eight.
- `state.format_pin`, `core.api`, `provider.profile`, `provider.receipt`, `vector.api_policy` and the `docs/provider-*`/`docs/nrom-gameplay.md` revision literals remain red until 32-11 repins them. They were not edited here, per the hard constraints.

## Known Stubs

None. No placeholder data, skipped tests or unrun focused verification remains in the changed paths.

## Threat Flags

None. The change is internal APU/DMC cycle behavior and saved-state layout; it adds no network endpoint, auth path, file access pattern or trust-boundary schema.

## Cleanup

- Task-owned logs are under `build/phase32-evidence/plan-32-07/`; no build processes remain.
- `STATE.md` and `ROADMAP.md` were intentionally not modified (sequential dispatch instruction).

## Next Phase Readiness

- The DMA Landing on Write correction is complete and independently reproduced by the real-scheduler oracle.
- Plan 32-05 requalification can rerun the full workflow and campaign once the remaining correction plans (DMC DMA + OAM DMA, Explicit DMA Abort, Implicit DMA Abort) land, or it can confirm this target alone in a bounded run.
- The reserved format/revision repins remain Plan 32-11 scope; full qualification remains Plan 32-12.

## Self-Check: PASSED

- `tests/cpu/dma_landing_sweep.h` exists and is committed in `b4c602e`.
- Task 1 RED captured on unmodified source; Task 2 GREEN captured at `0172184`.
- `core.apu`, `bus.unit`, `core.state`, `core.state_reject`, `header.c`, `header.cxx`, `core.state_fork.stress` and `core.state_runahead` all pass on the exact checkout.
- `state.format_pin` and `runner.write_hashes.content` were not edited.
