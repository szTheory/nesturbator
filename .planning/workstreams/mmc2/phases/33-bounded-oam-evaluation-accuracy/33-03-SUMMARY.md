---
phase: 33-bounded-oam-evaluation-accuracy
plan: "03"
subsystem: state
tags: [save-state, oam, secondary-oam, ppumask, compatibility-identity, hash-pins]

requires:
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "02"
    provides: In-flight oam2_addr/oam2_overflow and mask_pending/mask_delay fields plus the dots-321-340 readback and $2001 effect delay
  - phase: 32-current-source-ntsc-dma-completion
    provides: v0.1.21 baseline identity (ABI 1, revision 16, format 6)
provides:
  - Serialized oam2_addr, oam2_overflow, mask_pending and mask_delay with bounds and cross-field checks
  - Derived identity ABI 1 / behaviour revision 17 / state format 7, refused formats 1-6
  - In-flight save/load continuation proof across eight OAM-evaluation and $2001-transition cutpoints
  - Re-pinned state hash inventory (19 state rows) and aligned identity documentation
affects: [33-04]

actuals:
  tokens: 12801
  tasks: 2
  commits: 2
  plan_head_before: 456e9fe6f43ab13f9c1ce80d9d644869433cd1fa
  plan_head_after: 3f06a11896b46670af26ef54103d82cf9f817523

tech-stack:
  added: []
  patterns:
    - "Serialize every in-flight PPU field with an explicit bound and a cross-field rule"
    - "Prove save/load continuation by loading into a poisoned twin and comparing full bytes plus A/V digests"
    - "Assert serialized fields directly after load; use a behavioral omission control only for a field that changes a rendered pixel in the window"

key-files:
  created:
    - tests/core/test_state_oam.c
  modified:
    - src/state.c
    - src/internal.h
    - src/ppu.c
    - include/nesturbator.h
    - tests/core/test_state_reject.c
    - tests/core/test_api.c
    - tests/core/test_state.c
    - tests/ppu/test_mmc3.c
    - tests/header/header_c.c
    - tests/header/header_cxx.cpp
    - tests/cmake/vector_api_policy.cmake
    - tests/cmake/phase21_hosted_evidence_controls.cmake
    - tests/cmake/provider_profile.cmake
    - tests/runner/hashes.txt
    - tests/CMakeLists.txt
    - README.md
    - docs/api.md
    - docs/provider-ntsc.md
    - docs/provider-ntsc.json
    - docs/nrom-gameplay.md
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-OAM-EVIDENCE.md

key-decisions:
  - "State format 7 and behaviour revision 17 are derived from the revalidated source baseline (ABI 1 / revision 16 / format 6); ABI stays 1 and formats 1-6 are refused with NESTURBATOR_ERR_STATE_FORMAT."
  - "oam2_addr (0-31), oam2_overflow (0-1), mask_pending (0-255) and mask_delay (0-3) are serialized with cross-field rules: a latched counter leaves the address at 0, and a zero delay leaves the pending mask equal to the applied mask."
  - "The plan-33-02 load-path rebuild of mask_pending/mask_delay is removed now that both fields round-trip; two hand-built fixture states set mask_pending = mask to stay canonical."
  - "A direct oam2_addr zeroing omission control does not diverge within the bounded two-frame window because the address is observable only in the $2004 window (frozen to 0 by the latch there) and the fetch-counter wrap; all four fields are therefore asserted equal after load, and the behavioral omission control uses mask_delay, whose removal changes the resumed frame."
  - "All 19 state hash rows move from the format-7/revision-17 header and four appended PPU bytes; no frame, transition or PCM row changes, confirming determinism."

requirements-completed: [OAM-05, OAM-06, DOC-02]

coverage:
  - id: D1
    description: "New in-flight fields serialize with bounds/cross-field checks and the previous formats are refused"
    requirement: OAM-05
    verification:
      - kind: unit
        ref: "core.state_reject (formats 0-6 and future probe 8 refuse; case_oam2 cross-field rules)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Save/load at every named OAM-evaluation cutpoint resumes to identical state bytes and A/V digests"
    requirement: OAM-06
    verification:
      - kind: assertion
        ref: "core.state_oam (eight cutpoints incl. pending $2001)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Header, companions and documentation agree on ABI 1 / revision 17 / format 7"
    requirement: DOC-02
    verification:
      - kind: unit
        ref: "core.api, header.c, header.cxx, vectors.api_policy, phase21.hosted_evidence.controls, state.format_pin, provider.profile[.controls], runner.write_hashes.content"
        status: pass
    human_judgment: false

metrics:
  duration: "~40m recovery"
  completed: "2026-12-09"
status: complete
---

# Phase 33 Plan 03: Serialized In-Flight OAM State, Derived Identity and Continuation Summary

Serialize the in-flight OAM-evaluation and `$2001`-transition state, derive the compatibility identity atomically across every companion, prove deterministic save/load at the OAM cutpoints, and re-pin the state hash inventory, with no ABI change and no converter.

## What Was Built

- `src/state.c` serializes `oam2_addr` (0-31), `oam2_overflow` (0-1), `mask_pending` (0-255) and `mask_delay` (0-3) inside the `ppu_io` block with bounds and cross-field checks: a latched counter must read address 0, and a zero delay must leave the pending mask equal to the applied mask. The plan-33-02 load-path rebuild of the pending fields is removed now that both round-trip.
- `include/nesturbator.h` raises `NESTURBATOR_STATE_FORMAT_VERSION` 6 to 7 and `NESTURBATOR_BEHAVIOUR_REVISION` 16 to 17, keeping `NESTURBATOR_ABI_VERSION` at 1. The format comment records the new counter/latch and pending-mask fields and refuses formats 1-6; the revision comment describes the corrected primary OAM walk, the secondary-OAM counter/latch and readback, and the three-dot `$2001` render-enable delay.
- `tests/core/test_state_oam.c` saves at dot 66 (first found), dot 70 (copy), dot 130 (address walk), dots 258 and 262 (fetch slot), dot 324 (`$2004` read window), dot 140 (frozen overflow latch) and dot 200 (pending `$2001` transition). Each state loads into a poisoned twin with the same cartridge and resumes through two frames to identical full state bytes, video digests and audio digests. All four new fields are asserted equal to the saved instance right after load.
- Companions move atomically with the header: header C/C++ `_Static_assert` format literals, `core.api` revision expectation, the declaration-stream hash in `vector_api_policy.cmake`, the Phase 21 current-source revision contract, the provider-profile positive fixture and its negative mutations (now 18 and 8), `docs/provider-ntsc.json`, README identity lines, and the `state_format` hash row.
- `tests/core/test_state_reject.c` extends the invalid-format set to 0 through 6, moves both future-format probes to 8, and adds `case_oam2` for the counter/latch and pending-mask cross-field rules.
- `docs/api.md`, `docs/provider-ntsc.md` and `docs/nrom-gameplay.md` state ABI 1 / behaviour revision 17 / state format 7; dated historical records are unchanged.

## Commands And Results

Task 1 focused (commit `694cd81`): `core.state_reject`, `core.api`, `header.c`, `header.cxx`, `vectors.api_policy`, `phase21.hosted_evidence.controls`, `state.format_pin`, `provider.profile`, `provider.profile.controls` all pass.

Task 2 focused: `core.state_oam`, `core.state_reject`, `state.format_pin`, `provider.profile`, `provider.profile.controls`, `runner.write_hashes.content` — 7/7 pass.

Full local suite (`ctest --preset ci`, FULL campaign off): **703/703 pass** (exit 0, 377 s). This is the 702-test baseline plus the new `core.state_oam`; the previous plan's single `runner.write_hashes.content` failure is now green because the state pins were re-pinned. `retroarch-session` was the slowest label at 249 s.

## Identity And Hash Changes

- Derived identity: **ABI 1, behaviour revision 17, state format 7**.
- Exactly the 19 state rows changed (`state/dabg`, `state/dabg 60`, `state/dabg/size`, `state/m1sxrom`, `state/m2`, `state/m3`, `state/m4tkrom`, `state/m7`, their 60-tick rows and their `/size` rows, plus `state_format`). Sizes grow by 4 bytes. No frame, transition or PCM row changed. Every changed key and its cause is recorded in `33-OAM-EVIDENCE.md`.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1/3 - Fixture consistency] Two hand-built PPU fixtures set `mask_pending`**
- **Found during:** Post-task-1 full suite
- **Issue:** `tests/ppu/test_mmc3.c` and `tests/core/test_state.c` set `ppu.mask` by hand, then save/load. With `mask_pending` now serialized, the load invariant `mask_delay != 0 || mask_pending == mask` rejects `mask_pending = 0` against a nonzero mask.
- **Fix:** set `mask_pending = mask` in each fixture (no transition pending).
- **Files modified:** `tests/ppu/test_mmc3.c`, `tests/core/test_state.c`
- **Commit:** `3f06a11`

**2. [Rule 1 - Plan instruction not reproducible] `oam2_addr` omission control**
- **Found during:** Task 2
- **Issue:** The plan asked for a behavioral omission control that zeroes `oam2_addr` and diverges. Empirically it does not diverge within the bounded two-frame window at any cutpoint: the address is read only by the dots-321-340 `$2004` window (where the overflow latch has already frozen it to 0) and by the fetch-counter wrap, which changes no visible fixture pixel.
- **Fix:** assert all four serialized fields equal immediately after load (direct round-trip), and keep the behavioral omission control on `mask_delay`, whose removal changes the resumed frame and final state. Rationale and the failed-first attempt are recorded in `33-OAM-EVIDENCE.md`.
- **Files modified:** `tests/core/test_state_oam.c`
- **Commit:** `3f06a11`

## Known Stubs

None.

## Limitations For Later Plans

- Plan 33-04 owns classifying the resulting AccuracyCoin row/hash dispositions from the derived identity. The full AccuracyCoin campaign and package qualification remain for the campaign plan.
- `state/*` hashes are re-pinned only for the identity change; any campaign row movement must still be classified in 33-04.

## Self-Check: PASSED

All key files exist and commits `694cd81` and `3f06a11` are ancestors of HEAD.
