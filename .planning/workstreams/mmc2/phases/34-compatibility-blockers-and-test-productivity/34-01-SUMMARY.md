---
phase: 34-compatibility-blockers-and-test-productivity
plan: "01"
subsystem: cartridge
tags: [mmc3, mmc6, mmc2, ines, battery-save, ctest]

requires:
  - phase: 33
    provides: "the v14 source baseline, bounded OAM evaluation accuracy and the existing cartridge tests"
provides:
  - "iNES 1 mapper 4 PRG RAM always enabled and writable, independent of $A001"
  - "legacy iNES 1 mapper 9 acceptance under the unchanged narrow profile"
  - "owned synthetic oracles for both blockers and the battery relaunch"
affects: [34-05 behaviour revision cascade, 34-06 documentation support boundary]

actuals:
  tokens: 4380
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - "format-selectable synthetic fixture builders that keep the NES 2.0 wrapper byte-identical"
    - "save-span copy through nesturbator_get_memory as the host persistence contract"

key-files:
  created: []
  modified:
    - src/mapper_mmc3.c
    - src/cartridge.c
    - tests/core/test_mapper_mmc3.c
    - tests/core/test_mapper_mmc2.c
    - tests/core/test_cartridge.c
    - tests/mmc2_fixture.h

key-decisions:
  - "iNES 1 mapper 4 maps the 8 KiB PRG RAM unconditionally; NES 2.0 MMC3 keeps exact $A001 enable and write-protect gating"
  - "Only the NES 2.0 term is removed from the mapper 9 trainer check; the 128 KiB PRG/CHR, no-RAM, submapper-0 profile is unchanged"
  - "The relaunch oracle transfers bytes only through nesturbator_get_memory, matching the host persistence contract"

requirements-completed: [CART-01, CART-02, CART-03, CART-04]

coverage:
  - id: D1
    description: "An iNES 1 mapper 4 image keeps $7000-$73FF enabled and writable for $A001 values $F0, $00 and $FF"
    requirement: CART-01
    verification:
      - kind: unit
        ref: "tests/core/test_mapper_mmc3.c#test_ines1_ram_always_enabled (core.mapper_mmc3)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Battery-backed name bytes survive a clean exit and relaunch through the save span"
    requirement: CART-02
    verification:
      - kind: unit
        ref: "tests/core/test_mapper_mmc3.c#test_ines1_battery_relaunch_round_trip (core.mapper_mmc3)"
        status: pass
    human_judgment: false
  - id: D3
    description: "A legacy iNES 1 mapper 9 image loads, boots and reports submapper 0 while every refusal still refuses"
    requirement: CART-03
    verification:
      - kind: unit
        ref: "tests/core/test_mapper_mmc2.c#test_legacy_ines_boots (core.mapper_mmc2)"
        status: pass
      - kind: unit
        ref: "tests/core/test_mapper_mmc2.c#test_legacy_ines_trainer_refused (core.mapper_mmc2)"
        status: pass
      - kind: unit
        ref: "tests/core/test_cartridge.c#mmc2-ines1-128k row (core.cartridge)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Owned synthetic regression coverage for both blockers, with no commercial ROM bytes, saves or captures"
    requirement: CART-04
    verification:
      - kind: unit
        ref: "cmake --workflow --preset dev: 703/703 passed"
        status: pass
    human_judgment: false

duration: 15 min
completed: 2026-12-10
status: complete
plan_head_before: 9530a11c18fae05e4317ec527e971f3639b5bec6
plan_head_after: d95118ef35853662f3fc5af580152e6906d5305d
commits: 3
---

# Phase 34 Plan 01: Cartridge compatibility blockers Summary

**StarTropics keeps $7000-$73FF RAM whatever $A001 holds, its names round-trip through the save span, and the legacy Punch-Out!! iNES 1 mapper 9 image loads and boots**

## Performance

- **Duration:** 15 min
- **Started:** 2026-12-10T22:08:21Z
- **Completed:** 2026-12-10T22:24:02Z
- **Tasks:** 3
- **Files modified:** 6

## Accomplishments

- `mmc3_rebuild` now branches on the validated header format: an iNES 1 mapper 4 image maps its 8 KiB PRG RAM unconditionally, so the MMC6 high-nibble `$A001 = $F0` write no longer write-protects the window; NES 2.0 MMC3 keeps the exact enable/protect gating and the existing `test_ram_gating` oracle.
- A synthetic iNES 1 mapper 4 battery image writes `$A001 = $F0`, fills `$7000-$73FF` through the CPU, reads it back and stores a checksum; the same RAM stays writable after `$A001 = $00` and `$FF`. The oracle was confirmed to fail against the old gating (writes dropped) before the fix was restored.
- A relaunch oracle copies the 8 KiB save span between two instances on the same image and reads the name bytes back; an uncopied control instance reads erased RAM, so the test cannot pass by sharing memory.
- Mapper 9 validation now drops only the NES 2.0 term from the trainer check. A legacy iNES 1 mapper 9 image loads, boots and reports submapper 0, while a legacy trainer image and every wrong-size, CHR, RAM, battery and four-screen refusal still refuses.
- The mapper 9 fixture builder is format-selectable (`mmc2_fixture_build_format`), and `mmc2_fixture_build` remains the NES 2.0 wrapper, so existing tests are untouched.

## Task Commits

Each task was committed atomically:

1. **Task 1: Prove iNES 1 mapper 4 PRG RAM survives $A001 through the real CPU** - `9d5aedb` (feat)
2. **Task 2: Accept the legacy iNES 1 mapper 9 image and keep every narrow-profile refusal** - `4b401e0` (feat)
3. **Task 3: Prove battery-backed names survive a clean exit and relaunch** - `d95118e` (test)

**Plan metadata:** committed separately with this SUMMARY (docs)

## Files Created/Modified

- `src/mapper_mmc3.c` - iNES 1 mapper 4 always-enabled 8 KiB PRG RAM branch in `mmc3_rebuild`
- `src/cartridge.c` - mapper 9 trainer check without the NES 2.0 term; case-9 profile comment
- `tests/core/test_mapper_mmc3.c` - format-aware builder, `test_ines1_ram_always_enabled`, `test_ines1_battery_relaunch_round_trip`
- `tests/core/test_mapper_mmc2.c` - `test_legacy_ines_boots`, `test_legacy_ines_trainer_refused`; removed the obsolete `INVALID_INES` row
- `tests/core/test_cartridge.c` - `mmc2-ines1-128k` accept row
- `tests/mmc2_fixture.h` - `mmc2_fixture_build_format(out, cap, vertical, nes2)` with the NES 2.0 wrapper

## Decisions Made

- The iNES 1 workaround is independent of the written `$A001` value, as the owner decided; no `$0F` special case and no MMC6 register model.
- The mapper 9 change removes only `!nes2`; the profile predicate, no-RAM gate, iNES 1 reserved-byte loop and MMC2 init block are unchanged.
- The relaunch test uses the public save-span API as the only transfer, matching the host persistence contract rather than an in-process shortcut.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] New mapper 9 boot assertion read the fixed MMC2 window**
- **Found during:** Task 2 (`core.mapper_mmc2` verification)
- **Issue:** the new `test_legacy_ines_boots` asserted the selected PRG bank at `$A000`, which is MMC2's fixed bank-13 window; the value read was `0x78` (bank 13's marker) instead of the selected bank 12.
- **Fix:** read the switchable `$8000` window, where the boot code's bank-12 selection lands.
- **Files modified:** `tests/core/test_mapper_mmc2.c`
- **Verification:** `core.mapper_mmc2` passes; the register assertions (`mapper.reg.mmc2.prg == 12`) are unchanged.
- **Committed in:** `4b401e0` (Task 2 commit)

---

**Total deviations:** 1 auto-fixed (1 bug)
**Impact on plan:** The fix corrects a test address only; production behaviour and scope are unchanged.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 05 owns the behaviour revision 17 to 18 cascade and its hash and policy pins; this plan deliberately left them untouched.
- Plan 06 owns the README, public-header and `.info` support-boundary prose; until then the documented mapper 9 clause still says NES 2.0-only.
- All new coverage is synthetic and owned; no commercial ROM bytes, saves, captures or personal paths were added.

## Self-Check: PASSED

- `src/mapper_mmc3.c`, `src/cartridge.c`, `tests/core/test_mapper_mmc3.c`, `tests/core/test_mapper_mmc2.c`, `tests/core/test_cartridge.c` and `tests/mmc2_fixture.h` exist.
- Commits `9d5aedb`, `4b401e0` and `d95118e` are ancestors of HEAD.
- `cmake --workflow --preset dev` passed 703/703 tests, including `core.mapper_mmc3`, `core.mapper_mmc2`, `core.cartridge` and `core.save`.
