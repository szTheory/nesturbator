---
phase: 33-bounded-oam-evaluation-accuracy
plan: "06"
subsystem: performance
tags: [ppu, hot-path, cachegrind, instructions-per-frame, oam2, 2001-effect-delay, performance-floor]
requires:
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "01"
    provides: Corrected primary OAM address walk
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "02"
    provides: Secondary-OAM counter/latch and the $2001 render-enable effect delay
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "03"
    provides: Serialized in-flight OAM state and the ABI 1 / revision 17 / format 7 identity
provides:
  - Behavior-preserving hot-path restructuring that halves the instructions-per-frame regression
  - Recorded before/after Cachegrind evidence and a measured floor above the +1% gate
affects: [33-05]

actuals:
  tokens: 4904
  tasks: 1
  commits: 1
  plan_head_before: 1f0896c
  plan_head_after: a665b0c

tech-stack:
  added: []
  patterns:
    - "Move rare OAM2 state work into the existing per-dot fetch dispatch instead of adding a test to every dot"
    - "Reproduce the hosted Cachegrind gate locally with the cached gcc-14/valgrind container before touching the hot path"

key-files:
  created:
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-PERF-OPTIMIZATION.md
  modified:
    - src/ppu.c

key-decisions:
  - "Move the OAM2 overflow-latch clear into the existing background_access case-6 and dummy-fetch dot dispatch, gated on a set latch, instead of testing three dots on every rendering dot."
  - "Move the dot-257 OAM2 address reset into sprite_access case 0 (fetch offset 0) and compute the X-byte re-test address only on the fourth copy."
  - "Reject the loop-local mask_delay hoist: it regressed codegen by increasing register pressure across the inlined loop."
  - "The +1% gate is not reachable with exact behavior: the pending $2001 countdown test alone is three instructions per dot (about 268,000 Ir/frame, 1.10% of base), above the 243,012 Ir/frame budget; the measured floor is about 1.8% and the attempt stops."

requirements-completed: []

coverage:
  - id: D1
    description: "Behavior is bit-exact: the complete campaign report digest is unchanged and the full local suite passes"
    requirement: OAM-05
    verification: "cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON && cmake --workflow --preset ci"
  - id: D2
    description: "The bounded restructuring halves the instructions-per-frame regression but does not meet the +1% gate; the measured floor is recorded"
    requirement: OAM-05
    verification: "Cachegrind base/after runs on all three perf ROMs; see 33-PERF-OPTIMIZATION.md"
---

# Phase 33 Plan 06: Bounded OAM hot-path optimization Summary

**One-liner:** Behavior-preserving restructuring of the inlined PPU loop cut the OAM instructions-per-frame regression from about +5.6-6.0% to +2.8-3.0%, but the remaining `$2001` countdown and OAM2 work cost more than the +1% budget, so the bounded attempt reports a measured floor of about 1.8% and stops.

## What changed

`src/ppu.c` only:

- The OAM2 overflow-latch clear at dots 63 and 255 now runs inside `background_access` case 6 (the background pattern-high address dot), and the dot-339 clear runs in `fetch_step`'s odd dummy-fetch arm. Both paths already run only while rendering is active on a visible or pre-render line, which is exactly the required gating. Each is gated on `oam2_overflow != 0`, so the common dot pays one predictable check instead of a three-dot comparison on every rendering dot. No OAM2 state is read between the old and new clear points within a dot, so the move is bit-exact.
- The dot-257 OAM2 address reset moved into `sprite_access` case 0 (fetch offset 0), removing a comparison from the other 63 sprite-fetch dots.
- The X-byte re-test address arithmetic is computed only on the fourth copy, not on all four copy bytes.
- A loop-local `mask_delay` hoist was tried and reverted: it regressed codegen to +3.91%.

No compiler attribute, public API/ABI change, state/identity change, test change, gate change, allow-list entry or hash re-pin.

## Measurements

The hosted perf job's Cachegrind command was reproduced locally with the cached `nesturbator-act-perf:24.04` image (gcc-14 14.2.0, valgrind 3.22.0); the local base/head run matched the hosted artifact exactly. Full detail in `33-PERF-OPTIMIZATION.md`.

| ROM | base Ir/frame | before Ir/frame | before % | after Ir/frame | after % |
|---|---|---|---|---|---|
| nesteroids | 24,301,160 | 25,663,623 | +5.60% | 24,986,329 | +2.82% |
| runner | 22,588,596 | 23,941,390 | +5.98% | 23,271,010 | +3.02% |
| M4_P256K_C256K | 22,402,601 | 23,754,746 | +6.03% | 23,077,337 | +3.01% |

## Floor and stop

The pending `$2001` countdown test is three instructions per dot in the generated code (about 268,000 Ir/frame, 1.10% of base), already above the +1% budget of 243,012 Ir/frame, and cannot be removed without changing the documented effect delay or its serialized state. Even a two-instruction combined test would leave only about 0.26% for every other added instruction, which is not achievable while keeping the OAM2 counter, latch, fetch offsets and X re-test exact. Per Decision R-33-02 and the plan, the attempt stops and reports the floor; no regression is accepted and no criterion is revised. Plan 33-05 remains blocked pending an owner decision.

## Behavior proof

The exact plan verify command on the clean source commit `a665b0c`:

```
cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON && cmake --workflow --preset ci
```

Exit 0, **704/704 tests passed**, 421.49 s total (within the 30-minute cap),
package step complete. The campaign report SHA-256 is
`f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c`, identical
to the required digest, so the restructuring changes no emulated output.

## Deviations from Plan

- The plan's verify command first failed only `accuracycoin.activation` with "candidate checkout is not clean" because the source edit was uncommitted; the campaign report digest already matched `f690adba…` and the other 703 tests passed. The source change was committed and the workflow re-ran on the clean tree to get the full pass.
- The `mask_delay` loop-local hoist was attempted and reverted; it is documented in `33-PERF-OPTIMIZATION.md` as a measured regression.

## Known Stubs

None.

## Self-Check: PASSED

- `33-PERF-OPTIMIZATION.md` exists.
- `33-06-SUMMARY.md` exists.
- Task commit `a665b0c` exists and is an ancestor of HEAD.
- Clean-tree workflow exit 0, 704/704 tests, campaign digest
  `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c`.
