---
phase: 33-bounded-oam-evaluation-accuracy
plan: "02"
subsystem: ppu
tags: [oam, secondary-oam, sprite-evaluation, accuracycoin, 2c02, cycle-accuracy, ppumask]

requires:
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "01"
    provides: Pinned primary OAM address walk and the owned correct/wrong evaluation model
  - phase: 32-current-source-ntsc-dma-completion
    provides: v0.1.21 baseline (ABI 1, revision 16, format 6) and the pinned AccuracyCoin campaign
provides:
  - 5-bit secondary-OAM address counter, overflow latch and clear points
  - Dots-321-340 `$2004` readback with the documented first-empty-slot fallback
  - Documented `$2001` render-enable effect delay, bounded to the rendering transition
  - Page-22 `Frozen OAM2 Increment` and `Misaligned OAM2 Address` passing at raw 0x01
  - Separated per-behavior evidence tables and protected-row reobservation
affects: [33-03, 33-04]

actuals:
  tokens: 9143
  tasks: 2
  commits: 6
  plan_head_before: 67dd40ffbc993cd7d144bcd107c6e3594421a10e
  plan_head_after: 853937ece856a2766c589d8e3c84dfde4eab472a

tech-stack:
  added: []
  patterns:
    - "Literal per-dot counters and latches in the PPU instance, no derived timing"
    - "Pending register value plus dot countdown for a documented register effect delay"
    - "Owned correct/wrong model headers for cycle-level controls"

key-files:
  created:
    - tests/ppu/test_oam2.c
  modified:
    - src/internal.h
    - src/ppu.c
    - src/state.c
    - tests/ppu/test_registers.c
    - tests/core/test_reset.c
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-OAM-EVIDENCE.md

key-decisions:
  - "The counter advances four times per copied sprite and at fetch offsets 0, 1, 2 and 7; a step past 31 wraps to 0 and raises the latch, which inhibits increments and freezes fetches on OAM2[0]."
  - "Only oam2_addr resets at evaluation start and dot 257; the latch clears only at dots 63, 255 and 339 while rendering is enabled and stays distinct from the $2002 sprite-overflow bit."
  - "The first-empty-slot fallback (sprite 63's Y then three $FF bytes) is added after the address-model-only observation returned $FF at the dot-324 cutpoint."
  - "The documented $2001 render-enable effect delay is three dots, the low end of HWP.04's three-to-four-dot range; it is bounded to writes that change bits 4-3 on a visible or pre-render line."
  - "No state format or behaviour revision bump here; 33-03 owns serializing mask_pending/mask_delay, the format/revision, and the companion hash pins."
  - "nesturbator_load_state rebuilds the un-serialized pending fields from the saved mask so a resumed state never inherits a stale transition."

requirements-completed: [OAM-02, OAM-03, OAM-04]

coverage:
  - id: D1
    description: "Page-22 `Frozen OAM2 Increment` and `Misaligned OAM2 Address` both pass raw 0x01 at the unchanged pin"
    requirement: OAM-02
    verification:
      - kind: integration
        ref: "build/ci/runner/nesturbator-run --accuracycoin-observe 22 ... (report.tsv both rows status pass, raw 0x01, frames 216)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Focused $2001 effect-delay control with a wrong-model that applies the write immediately"
    requirement: OAM-03
    verification:
      - kind: unit
        ref: "ppu.registers test_ppumask_render_enable_effect_delay"
        status: pass
    human_judgment: false
  - id: D3
    description: "Protected PASS rows and determinism rechecked; only the known 60-tick state pins move"
    requirement: OAM-04
    verification:
      - kind: integration
        ref: "pages 13/19/20 five-key protected gate exit 0; ctest --preset ci 701/702 with only runner.write_hashes.content on the four known state pins"
        status: pass
    human_judgment: false

metrics:
  duration: "~80m"
  completed: "2026-12-09"
status: complete
---

# Phase 33 Plan 02: Secondary-OAM counter, latch, readback and the `$2001` effect delay Summary

Secondary-OAM evaluation state (a 5-bit address counter, an overflow latch and the dots-321-340 `$2004` readback) plus the documented mid-line `$2001` render-enable effect delay, so `Frozen OAM2 Increment` and `Misaligned OAM2 Address` both reach raw `0x01` at the unchanged AccuracyCoin pin.

## What Was Built

- `src/internal.h` gains `oam2_addr`/`oam2_overflow` and `mask_pending`/`mask_delay`. All four are in-flight PPU state, integer-only and per-instance; none is serialized in this plan.
- `src/ppu.c` advances the OAM2 counter four times per copied sprite and at fetch offsets 0, 1, 2 and 7, wraps past 31 while raising the latch, inhibits increments while latched, clears the latch only at dots 63/255/339 with rendering enabled, resets only the address at evaluation start and dot 257, and returns the OAM2 byte (with the documented first-empty-slot fallback) for `$2004` reads in dots 321-340.
- `src/ppu.c` also holds a `$2001` write that changes rendering-enable bits 4-3 on an active line for three dots (`PPU_MASK_EFFECT_DELAY`), applying it before that dot's evaluation and fetch. Writes outside the active lines, and non-rendering `$2001` changes, apply immediately.
- `src/state.c` rebuilds the un-serialized pending fields from the saved mask on load (`mask_pending = mask`, `mask_delay = 0`), matching the existing `sprite_zero_slots` derived-field pattern.
- `tests/ppu/test_oam2.c` holds counter, latch, clear-point, disable/enable persistence, readback-window and distinct-overflow controls, each comparing against the owned correct/wrong model.
- `tests/ppu/test_registers.c` gains the focused effect-delay control with an owned `wrong_mask_delay_step` immediate model; `tests/core/test_reset.c` now asserts the documented delay for a `$2001` write at pre-render dot 3.

## Commands And Results

Task 1 focused: `ppu.oam2`, `ppu.sprites`, `ppu.registers` all pass.

Page-22 observation (exact plan command, exit 0, 345 observed frames, inventory digest `7d022800d01ad81159109bf7457af94ab6f80e4a682fce716ec476f7c454a4a5`):

```
build/ci/runner/nesturbator-run --accuracycoin-observe 22 \
  --rom tests/roms/accuracycoin.nes --frames 1950 \
  --accuracycoin-boot-cap 32 --accuracycoin-navigation-cap 5 \
  --accuracycoin-execution-cap 1800 --accuracycoin-output build/phase33-oam2
```

`Frozen OAM2 Increment` pass `0x01` (frame 216); `Misaligned OAM2 Address` pass `0x01` (frame 216). The two-key awk gate exited 0.

Protected reobservation (pages 13, 19, 20; caps 32/5/1800): `DMA + $4015 Read`, `Sprite 0 Hit behavior`, `Arbitrary Sprite zero`, `Misaligned OAM DMA` and `INC $4014` all pass `0x01`; the five-key gate exited 0. `Misaligned OAM behavior` stays pass.

Full local suite (`ctest --preset ci`, FULL campaign off): 701/702. The only failure is `runner.write_hashes.content`, differing exactly on the 60-tick serialized-state pins for `state/m1sxrom`, `state/m2`, `state/m4tkrom` and `state/m7`, which plan 33-03 owns. No frame or audio boot hash changed.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Load path leaked un-serialized pending fields**
- **Found during:** Full-suite run after the delay was added
- **Issue:** `core.state_fork.*`, `core.state_fork.stress`, `core.mapper_mmc2` and `core.dabg` diverged because a resumed instance kept its own `mask_pending`/`mask_delay` from unrelated pre-load execution instead of the saved state.
- **Fix:** `nesturbator_load_state` rebuilds both fields from the saved mask, the same derived-field pattern as `sprite_zero_slots`. No format/revision change.
- **Files modified:** `src/state.c`
- **Commit:** `853937e`

**2. [Rule 1 - Bug] Existing `core.reset` control asserted the superseded immediate timing**
- **Found during:** Full-suite run after the delay was added
- **Issue:** `tests/core/test_reset.c` checked that a `$2001` write at pre-render dot 3 set the mask immediately; the documented effect delay makes it pending for three dots.
- **Fix:** the control now asserts the write is accepted at once, the mask stays at the old value, and takes the new value three dots later.
- **Files modified:** `tests/core/test_reset.c`
- **Commit:** `853937e`

### Scope

Decision R-33-01 (recorded in `33-CONTEXT.md`) authorized the documented `$2001` render-enable effect delay within plan 33-02's committed outcome. The delay is bounded to the rendering-enable transition; no row-specific hack, pin move, general PPU rewrite or identity change was made.

## Known Stubs

None.

## Limitations For Later Plans

- `mask_pending`, `mask_delay`, `oam2_addr` and `oam2_overflow` are not serialized. Plan 33-03 must serialize the in-flight fields that affect continuation, derive the state format and behaviour revision, and move `tests/runner/hashes.txt`; plan 33-04 classifies the resulting row/hash dispositions.
- The full suite's one failure is the known serialized-state pin set, not a determinism regression.

## Self-Check: PASSED

All key files exist and commit `853937e` is an ancestor of HEAD.

<!-- gsd:actuals -->
