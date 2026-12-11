---
phase: 34-compatibility-blockers-and-test-productivity
plan: "02"
subsystem: cartridge
tags: [cheats, game-genie, rom-substitution, dmc, bus-conflict, api-policy, ctest]

requires:
  - phase: 34-01
    provides: "the cartridge compatibility baseline and the current build"
provides:
  - "an additive public read-time ROM substitution table (NESTURBATOR_CHEAT_MAX, nesturbator_cheat, nesturbator_set_rom_cheats)"
  - "CPU read-cycle substitution at the ordinary read and both DMC fetch sites"
  - "core.cheats oracles for substitution, refusal atomicity, lifecycle and write-cycle exclusion"

affects: [34-03 libretro adapter wiring, 34-05 behaviour revision cascade, 34-06 documentation support boundary]

actuals:
  tokens: 7201
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - "host-configuration tables that are validated whole before any state write"
    - "one fast-path helper wrapping the mapped read so only CPU read cycles are substituted"

key-files:
  created:
    - src/cheat.c
    - tests/core/test_cheats.c
  modified:
    - include/nesturbator.h
    - src/internal.h
    - src/bus.c
    - src/cartridge.c
    - CMakeLists.txt
    - tests/CMakeLists.txt
    - tests/cmake/vector_api_policy.cmake
    - tests/cmake/accuracycoin_input_fingerprint_controls.cmake

key-decisions:
  - "The cheat table is host configuration, not save-state content: reset and state load keep it, a successful load and unload clear it, and no state byte moves when it is set."
  - "nesturbator_set_rom_cheats validates the whole table before writing any state, so a refused call leaves the previous table in force."
  - "The substitution covers the three CPU read-cycle sites only; the mapper's write-cycle bus-conflict read and the raw page-table read stay original."

patterns-established:
  - "Read-time substitution: wrap the mapped byte, never patch cartridge bytes, so ROM identity and saves are unaffected"

requirements-completed: [CHEAT-01, CHEAT-02]

coverage:
  - id: D1
    description: "The public header declares NESTURBATOR_CHEAT_MAX, nesturbator_cheat and nesturbator_set_rom_cheats with documented semantics"
    requirement: CHEAT-01
    verification:
      - kind: unit
        ref: "include/nesturbator.h declarations checked by tests/cmake/vector_api_policy.cmake"
        status: pass
    human_judgment: false
  - id: D2
    description: "A matching CPU read returns the substituted byte through the real bus, and clearing restores the original"
    requirement: CHEAT-01
    verification:
      - kind: unit
        ref: "tests/core/test_cheats.c#test_tracer_substitution (core.cheats)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Every invalid argument is refused atomically and the previous table still applies"
    requirement: CHEAT-02
    verification:
      - kind: unit
        ref: "tests/core/test_cheats.c#test_validation_and_refusal (core.cheats)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Reset and state load keep the table, load and unload clear it, a refused load does not, and the table is not serialized"
    requirement: CHEAT-02
    verification:
      - kind: unit
        ref: "tests/core/test_cheats.c#test_lifecycle (core.cheats)"
        status: pass
    human_judgment: false
  - id: D5
    description: "The eight-letter compare form substitutes only on a matching original byte"
    requirement: CHEAT-01
    verification:
      - kind: unit
        ref: "tests/core/test_cheats.c#test_dmc_fetch (core.cheats)"
        status: pass
    human_judgment: false
  - id: D6
    description: "Both DMC fetch sites substitute, and the write-cycle bus-conflict read and raw page read stay original"
    requirement: CHEAT-01
    verification:
      - kind: unit
        ref: "tests/core/test_cheats.c#test_oam_overlap_dmc_fetch, test_write_cycle_exclusion (core.cheats)"
        status: pass
    human_judgment: false
  - id: D7
    description: "The full local dev workflow is green with the refreshed API-policy hash and the AccuracyCoin live count at 58"
    verification:
      - kind: integration
        ref: "cmake --workflow --preset dev: 705/705 passed in 12:08"
        status: pass
    human_judgment: false

duration: 17 min
completed: 2026-12-10
status: complete
plan_head_before: 2cdadfb3f7cd5d44df66bce0e20db9c6651ff124
plan_head_after: f5ebc049ac55b71969b5eaf8d0a6ed4aef2f7902
commits: 3
---

# Phase 34 Plan 02: Read-time cheat API Summary

**One additive public function drives a 16-entry read-time ROM substitution table at the ordinary CPU read and both DMC fetch sites, with atomic refusal, a host-configuration lifecycle and no saved-state change**

## Performance

- **Duration:** 17 min
- **Started:** 2026-12-10T23:34:21Z
- **Completed:** 2026-12-10T23:51:17Z
- **Tasks:** 3
- **Files modified:** 10

## Accomplishments

- `include/nesturbator.h` declares `NESTURBATOR_CHEAT_MAX` (16), the size-tagged `nesturbator_cheat` and `nesturbator_set_rom_cheats`, documenting the `$8000-$FFFF` address range, the eight-letter compare form, the read-cycle-only scope, the host-configuration lifecycle, the empty-table no-op and the recorded owner approval that supersedes the earlier "prefer no public API change" note.
- `src/cheat.c` validates the whole table before writing any state: NULL instance, NULL table with nonzero count, count above 16, an address below `$8000`, `has_compare` above 1 and a bad entry size tag are all refused, leaving the previous table in force.
- `nesturbator__cheat_read` wraps the mapped byte in `src/bus.c` at the ordinary `$4020-$FFFF` read, the standalone DMC memory get and the OAM-overlap DMC get. The write-cycle bus-conflict read and the raw page-table read are untouched.
- A successful cartridge load and unload clear the table; reset and state load keep it; the table is absent from the saved bytes.
- `core.cheats` proves the substitution through the real bus with a looping synthetic NROM fixture whose backdrop is the read byte: `$16` with an empty table, `$2D` after a cheat at `$91D9`, `$16` again after clearing.
- The API-policy declaration hash is refreshed and the AccuracyCoin live input count moves from 57 to 58 for the new `src/cheat.c` build input; the historical 56-input baseline is untouched.

## Task Commits

Each task was committed atomically:

1. **Task 1: Substitute a matching CPU read end to end through the public API** - `ef6290b` (feat)
2. **Task 2: Enforce validation, refusal atomicity and the table lifecycle** - `ddbc4bf` (feat)
3. **Task 3: Cover the DMC fetch sites and prove the write-cycle read is excluded** - `f5ebc04` (test)

**Plan metadata:** committed separately with this SUMMARY (docs)

## Files Created/Modified

- `include/nesturbator.h` - `NESTURBATOR_CHEAT_MAX`, `nesturbator_cheat`, `nesturbator_set_rom_cheats` and their documented semantics
- `src/cheat.c` - the public setter: whole-table validation, then a copy and `cheat_count`
- `src/internal.h` - `NESTURBATOR_CHEAT_SIZE_V1`, `struct nesturbator__cheat_entry`, the instance table and `nesturbator__cheat_read`
- `src/bus.c` - substitution at `bus_read_data`, `dmc_dma` and `oam_dmc_get`
- `src/cartridge.c` - `cheat_count = 0` on a successful load and on unload
- `CMakeLists.txt` - `src/cheat.c` joins the library sources
- `tests/core/test_cheats.c` - the looping NROM fixture and the substitution, refusal, lifecycle, DMC and write-cycle oracles
- `tests/CMakeLists.txt` - `core.cheats` registration with the `src` include directory
- `tests/cmake/vector_api_policy.cmake` - refreshed `PHASE8_DECLARATIONS_SHA256`
- `tests/cmake/accuracycoin_input_fingerprint_controls.cmake` - live input count 57 to 58

## Decisions Made

- The table is host configuration, not machine state. It is not serialized, reset and state load keep it, and a successful load or unload clears it because the substitutions belong to the image they were written for.
- Validation is atomic: every entry is checked before `cheat_count` or any entry changes, matching the header's "a refused call leaves the previous table unchanged".
- The substitution wraps the mapped byte at the three CPU read-cycle sites only. The mapper write hook still ANDs with the original ROM byte, and the raw page-table read stays original, so bus conflicts and ROM identity are unaffected.
- The behaviour revision stays 17: an empty table changes no output, so no frame or audio hash moves.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] The test image buffer was too small for the AxROM fixture**
- **Found during:** Task 3 (`core.cheats` verification)
- **Issue:** `IMAGE_CAP` was sized for the 16 KiB NROM fixture, so `ines_build` returned 0 for the 128 KiB mapper 7 image and the write-cycle test failed its first check.
- **Fix:** Sized `IMAGE_CAP` for the largest fixture (8 PRG banks plus CHR) and noted that the NROM fixtures use less.
- **Files modified:** `tests/core/test_cheats.c`
- **Verification:** `core.cheats` and `core.apu` pass; the full dev workflow passes 705/705.
- **Committed in:** `f5ebc04` (Task 3 commit)

### Sequencing Adjustment

**2. [Sequencing] The two DMC fetch call sites were wrapped in Task 1**
- **Found during:** Task 1 implementation
- **Issue:** The plan assigned the `dmc_dma` and `oam_dmc_get` call-site edits to Task 3, but they share the helper and the header contract added in Task 1; leaving them out of Task 1 would have left the read path half-wrapped.
- **Fix:** Wrapped all three read-cycle sites in Task 1; Task 3 adds their coverage. The final code is exactly what the plan describes.
- **Files modified:** `src/bus.c`
- **Verification:** Task 1 and Task 3 verifies both pass; the full workflow passes.
- **Committed in:** `ef6290b` (Task 1 commit)

---

**Total deviations:** 1 auto-fixed (1 bug) and 1 sequencing adjustment
**Impact on plan:** No scope change. The bug was confined to the new test fixture; the sequencing adjustment moved two planned edits one task earlier with no behavioural difference.

## Issues Encountered

- The tracer fixture runs its palette write during scanline 0, so the test runs two frames before reading the pixel; by then the looping program has repainted the backdrop with the substituted byte.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 03 can call `nesturbator_set_rom_cheats` from the libretro adapter; the table is cleared by load and unload, so the adapter must re-apply Game Genie codes after a cartridge load.
- Plan 05 owns the behaviour-revision cascade and re-refreshes the API-policy hash after the revision bump; this plan deliberately left the revision at 17.
- Plan 06 owns the README and `.info` support-boundary prose. The header documents the new API now.
- No commercial ROM bytes, saves, captures or personal paths were added; every fixture is synthetic and owned.

## Self-Check: PASSED

- `include/nesturbator.h`, `src/internal.h`, `src/bus.c`, `src/cartridge.c`, `src/cheat.c`, `CMakeLists.txt`, `tests/core/test_cheats.c`, `tests/CMakeLists.txt`, `tests/cmake/vector_api_policy.cmake` and `tests/cmake/accuracycoin_input_fingerprint_controls.cmake` exist.
- Commits `ef6290b`, `ddbc4bf` and `f5ebc04` are ancestors of HEAD.
- `cmake --workflow --preset dev` passed 705/705 tests in 12:08, including `core.cheats`, `core.apu`, `core.state`, `core.reset`, `core.save`, `vectors.api_policy`, `vectors.api_policy.self_test` and `accuracycoin.input_fingerprint`.
