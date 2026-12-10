---
phase: 33-bounded-oam-evaluation-accuracy
plan: "01"
subsystem: ppu
tags: [oam, sprite-evaluation, accuracycoin, 2c02, cycle-accuracy]

requires:
  - phase: 32-current-source-ntsc-dma-completion
    provides: v0.1.21 baseline (ABI 1, revision 16, format 6) and the pinned AccuracyCoin campaign
provides:
  - Pinned primary OAM address walk (Y +4/&$FC, full-OAM2 +5, X +1/&$FC)
  - Page-19 `Misaligned OAM behavior` passing at raw 0x01 at the unchanged pin
  - Owned correct/wrong OAM evaluation model and exact-dot controls
  - Separated evidence table and protected-row observations
affects: [33-02, 33-03, 33-04, 33-05]

actuals:
  tokens: 6597
  tasks: 2
  commits: 3
  plan_head_before: bf191753d88f5f65432e14be2f78ab81087937ed
  plan_head_after: caf272ecb5d382af108302d316945f30eac4c646

tech-stack:
  added: []
  patterns:
    - "Shared range predicate used by both the Y read and the copied X re-test"
    - "Owned correct/wrong step model header for cycle-level controls"

key-files:
  created:
    - tests/ppu/oam_eval_model.h
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-OAM-EVIDENCE.md
  modified:
    - src/ppu.c
    - tests/ppu/test_sprites.c

key-decisions:
  - "X re-test advances one byte from the X byte's own address then masks with $FC; the pinned traces give $1C -> $1C, $20 -> $20, $21 -> $20 and $22 -> $20."
  - "Full-OAM2 Y miss uses the exact +5 address advance, so byte offset 3 carries the sprite index by two; results past $FF set the existing 64 sentinel instead of wrapping."
  - "No ABI, state-format or identity bump in this plan; 33-03 owns the atomic revision and format update."
  - "The existing diagonal-overflow control was updated to the corrected +5 walk (entry 13 replaces entry 12); the protected rows themselves were not touched."

requirements-completed: [OAM-01, OAM-04]

coverage:
  - id: D1
    description: "`Misaligned OAM behavior` (page 19, row 7) passes at raw 0x01 at the unchanged AccuracyCoin pin"
    requirement: OAM-01
    verification:
      - kind: integration
        ref: "build/ci/runner/nesturbator-run --accuracycoin-observe 19 ... (report.tsv row status pass, raw 0x01)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Cycle-level primary address-walk controls and the owned correct/wrong model reject a removed correction"
    requirement: OAM-04
    verification:
      - kind: unit
        ref: "ctest --preset ci -R '^ppu[.]sprites$' (tests/ppu/test_sprites.c)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Five named protected rows still pass on pages 13, 19 and 20"
    requirement: OAM-04
    verification:
      - kind: integration
        ref: "three --accuracycoin-observe runs with the awk five-key status gate (exit 0)"
        status: pass
    human_judgment: false

duration: 24min
completed: 2026-12-09
status: complete
---

# Phase 33 Plan 01: Bounded OAM evaluation address walk Summary

Primary OAM evaluation now follows the pinned address rules: page 19 `Misaligned OAM behavior` reaches raw `0x01`, with an owned correct/wrong model and protected rows intact.

## Performance

- **Duration:** 24 min
- **Started:** 2026-12-09T19:47Z (approx.)
- **Completed:** 2026-12-09T20:11Z
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- `src/ppu.c` now re-tests the copied X byte with the same scanline range predicate as Y: an X miss advances one byte from the X byte's own address and masks with `$FC`, whatever secondary OAM holds.
- A full-OAM2 Y miss advances exactly 5 with no mask, so byte offset 3 carries the sprite index by two; the end-of-OAM walk still stops at the existing 64 sentinel.
- Added six exact-dot address-walk controls (offset 1, 2 and 3, secondary OAM not full and full), the `oam_eval_model.h` correct/wrong step model, and a dedicated offset-3 carry case.
- Page 19 row 7 passes at the unchanged pin (raw `0x01`, 707 observed frames); the five named protected rows on pages 13, 19 and 20 still pass.

## Task Commits

1. **Task 1 (RED): add failing primary OAM address-walk controls** - `bdcc117` (test)
2. **Task 1 (GREEN): correct primary OAM address walk** - `043c09d` (fix)
3. **Task 2: add owned OAM address-walk model and protected observations** - `caf272e` (test)

## Files Created/Modified

- `src/ppu.c` - shared `sprite_in_range`, X re-test, exact +5 full-OAM2 miss, `set_eval_address` sentinel.
- `tests/ppu/test_sprites.c` - six named address-walk cases, model cross-checks, corrected diagonal walk.
- `tests/ppu/oam_eval_model.h` - owned correct/wrong step model.
- `33-OAM-EVIDENCE.md` - opening identity, separated evidence, RED/GREEN and protected observations.

## Decisions Made

- Followed the plan's exact rules as read from the pinned assembly and LUTs. The X rule is applied from the X byte's own address (`+1`, then `$FC`); this matches every pinned trace (`$1C/$20/$21/$22`).
- Kept the 64 sentinel for a walk past `$FF` rather than wrapping the 8-bit address, preserving the existing end-of-OAM stop.
- Left identity and documentation to 33-03 as the plan/context assign; no header, README or state-format change here.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Existing diagonal-overflow control encoded the superseded +4 carry**
- **Found during:** Task 1
- **Issue:** The old test expected the full-OAM2 walk to reach entry 12 byte 0 (`$30`) after a byte-offset-3 miss. The corrected exact `+5` advance from `$2F` reaches `$34` and skips `$30`.
- **Fix:** Updated the compared entries to `{9,10,11,13}` and the walk table to `$20,$25,$2A,$2F,$34`, preserving the test's intent to compare non-Y bytes.
- **Files modified:** `tests/ppu/test_sprites.c`
- **Verification:** `ppu.sprites` passes; RED run against the old source fails the new expectations.
- **Committed in:** `bdcc117`

**2. [Rule 1 - Bug] X-rule address origin was refined against the pinned traces**
- **Found during:** Task 1
- **Issue:** An intermediate implementation applied the X mask after the copy advance; the pinned comments (`$1C -> $1C`, `$20 -> $20`, `$21 -> $20`, `$22 -> $20`) show the mask is applied to the X byte's own address plus one.
- **Fix:** Compute the X byte address before the copy advance, add one, then mask.
- **Files modified:** `src/ppu.c`
- **Verification:** All six named cases and the model cross-checks pass.
- **Committed in:** `043c09d`

---

**Total deviations:** 2 auto-fixed (both Rule 1)
**Impact on plan:** Both were necessary for the correction to match the pinned traces; no scope expansion.

## Issues Encountered

The walk past `$FF` must not wrap into sprite 0. The solution keeps the core's existing 64 sentinel by detecting an address above `$FF` before masking.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

The page-19 row and its controls are ready. The full campaign, determinism, identity bump and documentation remain with plans 33-03 to 33-05. No stubs were added; the historical scoreboard/report/metadata were not edited.

## Self-Check: PASSED

- All created/modified files exist.
- Commits bdcc117, 043c09d and caf272e are ancestors of HEAD.
