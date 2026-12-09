---
phase: 32-current-source-ntsc-dma-completion
plan: "02"
subsystem: core
tags: [nes, dma, dmc, abort, apu, bus, state]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "01"
    provides: "Cycle-stepped DMC/OAM arbiter and the normal DMC halt path on the current source."
provides:
  - "A serialized one-shot DMC abort countdown (0 inactive, 1..3 future CPU clocks), state format 5."
  - "Explicit $4015 disable and implicit non-looping last-byte aborts: one halted read with no sample fetch, suppressed by a CPU write."
  - "Owned core.apu wrong-model controls and a reachable core.state abort continuation."
affects: [32-03, 32-05]

# Actuals (#2632) - chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 10208
  tasks: 2
  commits: 2
  plan_head_before: 83c4df0
  plan_head_after: 72cc0e3

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "One-shot abort countdown in the instance: scheduled by an APU stop, captured by the bus before its own APU clock expires it, consumed as a single halted read."
    - "A stop two or three CPU clocks before the output boundary that would arm the reload is the only abort window; writes and OAM cycles expire it without retrying."

key-files:
  created: []
  modified:
    - src/internal.h
    - src/state.c
    - tests/core/test_state.c
    - README.md
    - include/nesturbator.h
    - src/apu.c
    - src/bus.c
    - tests/core/test_apu.c
    - tests/core/test_state_reject.c
    - tests/header/header_c.c
    - tests/header/header_cxx.cpp

key-decisions:
  - "The existing serialized DMC fields cannot represent a future-dated one-shot halt distinct from a normal request that retries on writes, so one bounded byte (abort_delay 0..3) was added."
  - "State format moves 4 -> 5 because serialized bytes changed; there is no converter, and format 4 is refused. Behaviour revision moves 11 -> 12 because the abort halt changes timing/output (D-04)."
  - "The abort window is exactly two or three CPU clocks before the output boundary that would arm the reload; earlier stops leave no halt and a write suppresses it instead of deferring it."
  - "An already armed request still finishes after a disable, so a zero remaining count is not treated as proof that no request was outstanding."

patterns-established:
  - "Abort scheduling is shared by explicit $4015 disable and implicit non-looping last-byte completion through nesturbator__dmc_stop_window."
  - "The bus captures abort_delay == 1 before its own APU clock so a write or OAM cycle expires the countdown without a retry or sample fetch."

requirements-completed: [DMA-05, DMA-06, DMA-08, DOC-01]

# Coverage metadata (#1602)
coverage:
  - id: D1
    description: "Serialized abort countdown round-trips every reachable value, continues identically, and refuses invalid and previous-format encodings."
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state$"
        status: pass
    human_judgment: false
  - id: D2
    description: "Explicit and implicit aborts: one halted read, no sample fetch, write suppression, IRQ and loop preservation, wrong-model rejection."
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^(core[.]apu|core[.]state|bus[.]unit)$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state_fork[.]"
        status: pass
    human_judgment: false

# Metrics
duration: 58min
completed: 2026-12-08
status: complete
---

# Phase 32 Plan 02: Current-source NTSC DMA completion — explicit and implicit aborts Summary

**Added a bounded one-shot DMC abort countdown and made explicit disable and implicit last-byte stops leave exactly one halted read with no sample fetch, while a CPU write suppresses the halt and loop/IRQ/enable behavior is preserved.**

## Performance

- **Duration:** 58 min
- **Tasks:** 2 of 2 complete
- **Files modified:** 11 (8 in the declared task sets plus three mechanical version/bound consumers)
- **Commits:** 2 (measured `git rev-list --count 83c4df0..HEAD`)

## Transition table and serialized representation

### Inventory before the change

The existing serialized bus/DMC fields are `bus.apu_get_put_phase` (0/1), `bus.oam_dma_pending` (0/1), `bus.oam_dma_page` (0..255), and `dmc.irq`, `dmc.dma_pending`, `dmc.dma_halt_phase`, `dmc.dma_load_waiting`, `dmc.enable_delay` (0..4), plus the sample and timer fields. `dma_pending` is a normal sample request that retries after a CPU write (`dma_halt_phase ^= 1`). None of these can record "a one-shot halt due in 1..3 future CPU clocks that a write must suppress rather than retry", so the existing representation does not suffice.

### Added distinction

- `struct nesturbator__dmc.abort_delay` (u8): 0 inactive, otherwise the number of future CPU clocks (1..3) until a single halted read. It is scheduled by `nesturbator__dmc_stop_window`, decremented once per APU clock, captured by the bus before that clock, and consumed by a write or an OAM cycle without a retry.
- Serialized DMC payload grows 22 -> 23 bytes; `abort_delay` is the last DMC byte (DMC-local offset 22, state byte 2234 in the current dabg/NROM layout, measured by diffing two saves).
- `sizeof(struct nesturbator__dmc)` is 24 (23 plus the struct's two-byte alignment); the APU visitor offsets move accordingly (`sample_phase` 96, `sample_output` 104).

### Transition table

| Event | `bits`/buffer at stop | Clocks to boundary | Result |
|---|---|---|---|
| `$4015` DMC bit cleared | `bits == 0`, buffer full | 2 or 3 | `abort_delay = 2/3`; one halted read, no fetch |
| `$4015` DMC bit cleared | `bits == 0`, buffer full | <= 1 or >= 4 | no aborted halt |
| `$4015` DMC bit cleared | `bits != 0` or buffer empty | any | no aborted halt |
| Non-looping last byte fetched | `bits == 0`, buffer full | 2 or 3 | same one-shot halt; DMC IRQ preserved |
| Looping last byte fetched | any | any | normal reload; no abort |
| CPU write during countdown | any | any | countdown cleared; no halt, no retry |
| OAM DMA cycle during countdown | any | any | countdown expires; no halt, no stolen sample slot |

### Compatible and refused formats

- Current format 5 loads; format 5 saves round-trip every value 0..3.
- Format 4 (previous) is refused with `NESTURBATOR_ERR_STATE_FORMAT`, no converter.
- A countdown byte of 4 or more is refused with `NESTURBATOR_ERR_STATE_INVALID`; a refused load leaves the instance and `save_generation` unchanged.
- ABI stays 1.

## Abort derivation and wrong-model rejection

- **Hardware model:** the pinned NESdev DMA revision 23450 "Bugs" note and the preparation reference (`NES-HARDWARE-CPU-APU.md` 2.2, HWC.01/HWC.19) describe a stop just before a reload as a one-cycle aborted DMA; a CPU write at that halt suppresses it rather than deferring an ordinary request.
- **Explicit (`core.apu`):** a looping one-byte sample with a full buffer is stopped through the real `$4015` decode at boundaries 2 and 3 clocks away. The read at the named clock costs exactly two CPU cycles (24 ticks each) instead of one, the parked read value repeats, and `sample_buffer`/`address`/`remaining` show no fetch. Boundaries 4 and 1 clocks away leave no halt.
- **Write suppression (`core.apu`):** a write before the halt clock and a write on the halt clock both clear the countdown; the following reads are all one cycle.
- **Implicit (`core.apu`):** a non-looping one-byte sample's final fetch costs the documented four-cycle GET halt, raises the DMC IRQ, and leaves a countdown in the two-or-three-clock window; exactly one later read is the halted read and no second sample byte is fetched. A looping control reloads the address/length, raises no IRQ, and performs a real second fetch.
- **Wrong models rejected:** an unconditional cancel fails the two-cycle halt read; an unconditional full fetch changes `sample_buffer`/`address` and costs 3/4 cycles; a two-cycle abort costs 72 ticks. The tests assert the exact 48-tick halt read and the unchanged sample/address.
- **Continuation (`core.state`):** a reachable `$4015` stop schedules the countdown, saves and loads into a twin, and both perform identical reads (same ticks and value) and identical final state bytes. Zeroing the restored countdown changes the continuation, proving the field's next-action meaning.

## Task Commits

1. **Task 1: serialize the DMC one-shot abort countdown** — `3a075c5` (feat)
2. **Task 2: implement explicit and implicit DMC DMA aborts** — `72cc0e3` (fix)

## Files Created/Modified

- `src/internal.h` — `abort_delay` field, its semantics, and the shared `nesturbator__dmc_stop_window` declaration.
- `src/state.c` — DMC visitor byte with bound 3; struct-size/offset tripwires updated.
- `tests/core/test_state.c` — `dmc_abort_round_trip` (every value, layout, invalid/previous format) and `dmc_abort_reachable_continuation` (reachable stop, identical continuation, dropped-field divergence).
- `README.md` — format 5/behaviour 12 profile, the abort rule beside the existing DMA timing, and the state-format prose.
- `include/nesturbator.h` — format 5 and revision 12 documentation and macros.
- `src/apu.c` — `nesturbator__dmc_stop_window`, countdown decrement, reset clear, and the explicit disable schedule.
- `src/bus.c` — abort capture/consumption in `bus_read_cycle`, write suppression, non-looping completion schedule in `dmc_dma`/`oam_dmc_get`, and the armed-request-after-disable fetch.
- `tests/core/test_apu.c` — explicit window, write suppression, and implicit completion controls with wrong-model rejection.
- `tests/core/test_state_reject.c`, `tests/header/header_c.c`, `tests/header/header_cxx.cpp` — mechanical format-5 version/bound consumers (see Deviations).

## Verification

Commands run from the phase worktree root on the exact checkout:

| Command | Result |
|---|---|
| `cmake --build --preset dev --target core.state && ctest --preset dev -R '^core[.]state$'` | 1/1 pass, 4.77 s |
| `cmake --build --preset dev --target core.apu core.state bus.unit && ctest --preset dev -R '^(core[.]apu\|core[.]state\|bus[.]unit)$'` | 3/3 pass (bus.unit 0.00 s, core.apu 0.02 s, core.state 4.74 s) |
| `ctest --preset dev -R '^core[.]state_reject$'` | pass, 7.01 s (short ROM set) |
| `ctest --preset dev -R '^(header[.]c\|header[.]cxx)$'` | 2/2 pass |
| `ctest --preset dev -R '^core[.]state_fork[.]'` | 11/11 pass, 67.98 s (includes stress 52.98 s) |
| `ctest --preset dev -R '^runner[.]write_hashes$'` | pass, 29.93 s; frame/audio hashes unchanged |
| `ctest --preset dev -R '^(core[.]api\|core[.]mapper_mmc2)$'` | core.mapper_mmc2 pass; core.api fails only the revision-10 pin (32-03) |

The generated `tests/hashes.txt` differs from the committed file in exactly one row: `state_format 5` vs `state_format 4`. No frame or audio hash changed.

## Deviations from Plan

### Routine consistency updates outside the declared task files

**1. Header version asserts and the state-reject bound/version table**
- **Found during:** Task 1 verification.
- **Issue:** Bumping the state format to 5 breaks the `_Static_assert(... == 4)` in `tests/header/header_c.c`/`header_cxx.cpp`, and `core.state_reject` hardcodes format 5 as an incompatible version and requires a bound row for every recorded field.
- **Fix:** Updated the two header asserts to 5, added `ROW(apu.dmc.abort_delay, 3)`, and moved the incompatible-version probes to 4 (previous) and 6 (future).
- **Scope:** Mechanical version/bound consumers only; no emulation expectation changed. These files are not in the plan's declared task sets but are required for the focused targets and full CI to build/pass.

### D-04 version identities

- State format 4 -> 5 (serialized bytes changed).
- Behaviour revision 11 -> 12 (the abort halt changes emulated timing/output). ABI stays 1.

## Forward dependencies (Plan 32-03)

- `tests/runner/hashes.txt` still pins `state_format 4`; `state.format_pin` and `runner.write_hashes.content` are red until 32-03 repins it. The task rules reserve that file for 32-03, so it was not edited here.
- `core.api` still expects behaviour revision 10 and the provider/vector/hosted-control pins remain red from the 32-01 bump; 32-03 owns those.
- `docs/provider-ntsc.json`, `docs/provider-ntsc.md`, `docs/nrom-gameplay.md` still state format 4 / revision 11; 32-03 owns them.
- Full AccuracyCoin qualification (including the complete explicit-abort offset table) remains Plan 32-05. This plan's owned tests prove the documented two-or-three-clock window, write suppression, implicit completion, loop/IRQ preservation and deterministic continuation; they do not claim a campaign result.

## Issues Encountered

- The first test draft asserted the DMC IRQ for a looping sample; the implementation correctly raises it only for a non-looping end, so the test was corrected to preserve the existing loop/IRQ behavior.
- The first explicit-window condition included the one-clock case; it was narrowed to the documented two-or-three-clock window.

## Known Stubs

None. No placeholder data, skipped tests or unrun verification remains in the changed paths.

## Threat Flags

None. The change is internal DMA cycle arbitration and saved-state layout; it adds no network endpoint, auth path, file access pattern or trust-boundary schema.

## Self-Check: PASSED

- `src/internal.h`, `src/state.c`, `tests/core/test_state.c`, `README.md`, `include/nesturbator.h`, `src/apu.c`, `src/bus.c`, `tests/core/test_apu.c` modified and committed in `3a075c5` and `72cc0e3`.
- `core.state`, `core.apu`, `bus.unit`, `core.state_reject`, the header tests and all 11 `core.state_fork` tests pass on the exact checkout.
- `state.format_pin` and `runner.write_hashes.content` are the only new reds; both are the reserved 32-03 `hashes.txt` repin.
