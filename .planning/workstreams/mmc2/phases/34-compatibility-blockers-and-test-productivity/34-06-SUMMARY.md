---
phase: 34-compatibility-blockers-and-test-productivity
plan: "06"
subsystem: documentation
tags: [support-boundary, mmc2, mmc3, game-genie, revision-18, info-claims, ctest]

requires:
  - phase: 34-01
    provides: "iNES 1 mapper 9 acceptance and the iNES 1 mapper 4 always-enabled PRG RAM"
  - phase: 34-02
    provides: "the public read-time cheat API"
  - phase: 34-03
    provides: "the libretro Game Genie adapter and its warning on refusal"
  - phase: 34-05
    provides: "behaviour revision 18 as the pinned value"

provides:
  - "the mapper 9 clause stated as iNES 1 or NES 2.0 submapper 0 in the .info, README and header"
  - "the iNES 1 mapper 4 PRG RAM sentence in the README and public-header MMC3 prose"
  - "behaviour revision 18 and milestone v15 in the active README, header and docs/api.md prose"
  - "a Game Genie sentence in all four documentation carriers with no cheats capability key"

affects: [34-07 candidate qualification]

actuals:
  tokens: 5139
  tasks: 2
  commits: 2

tech-stack:
  added: []
  patterns:
    - "the localized support clause is the single source the info guard compares across the .info, README and header"

key-files:
  created: []
  modified:
    - libretro/nesturbator_libretro.info
    - README.md
    - include/nesturbator.h
    - tests/cmake/info_claims.cmake
    - runner/main.c
    - docs/api.md

key-decisions:
  - "The .info and README keep the NES 2.0 clause form while the header keeps its NES 2-format wording, so each carrier's guard expectation stays exact"
  - "The broad_mmc2_submapper mutation now replaces NES 2.0 submapper 0 with NES 2.0 submapper 0 or 1, because the old submapper 0 only literal no longer exists and the mutation would otherwise be a no-op"
  - "Game Genie is documented through the libretro cheat callbacks and adds no cheats capability key, because the info guard rejects unknown capability keys"
  - "The README status line names v15 and the milestone sentence describes the v15 deliverables; the revision-17 description stays under Revision 17"

requirements-completed: [DOC-04]

coverage:
  - id: D1
    description: "The localized MMC2 clause says mapper 9 is iNES 1 or NES 2.0 submapper 0 under the 128 KiB/128 KiB, no-trainer, no-RAM, no-four-screen profile and passes in the .info, README and header"
    requirement: DOC-04
    verification:
      - kind: integration
        ref: "libretro.info_claims, libretro.info_support and libretro.info_claims.self_test (pass)"
        status: pass
    human_judgment: false
  - id: D2
    description: "No active mapper 9 claim says NES 2.0-only or NES 2-format-only, and the runner usage says iNES 1 or NES 2.0"
    requirement: DOC-04
    verification:
      - kind: integration
        ref: "task 1 verify grep: no NES 2.0 mapper 9, limited to NES 2, mapper 9/submapper 0 only, NES 2.0 submapper 0 only or mapper 9 requires NES 2 remains"
        status: pass
    human_judgment: false
  - id: D3
    description: "README and header MMC3 prose record the iNES 1 always-enabled 8 KiB PRG RAM and keep MMC6 excluded"
    requirement: DOC-04
    verification:
      - kind: integration
        ref: "grep 'iNES 1 mapper 4' README.md include/nesturbator.h; libretro.info_claims MMC6=no controls"
        status: pass
    human_judgment: false
  - id: D4
    description: "Active revision prose says 18 in README, the header and docs/api.md, and the README status line says v15"
    requirement: DOC-04
    verification:
      - kind: integration
        ref: "task 1 verify grep: behaviour revision is 18, behavior revision is 18, Status: v15, behavior 18"
        status: pass
    human_judgment: false
  - id: D5
    description: "Game Genie is described through the libretro cheat callbacks in the .info, README, header and docs/api.md, with no cheats capability key"
    requirement: DOC-04
    verification:
      - kind: integration
        ref: "task 2 verify grep across the four carriers; ^cheats key absent; libretro.info_claims (pass)"
        status: pass
    human_judgment: false
  - id: D6
    description: "The full local dev workflow stays green with the revised documentation and guard expectations"
    requirement: DOC-04
    verification:
      - kind: integration
        ref: "cmake --workflow --preset dev: 706/706 passed in 634.52 s"
        status: pass
    human_judgment: false

duration: 12 min
completed: 2026-12-11
status: complete
plan_head_before: 4b898b6ff2a1e1aee60b7987e8bc284734c9d10d
plan_head_after: 2fccf52843056ffc0d285fc5b2c23c8dfd37a1d1
commits: 2
---

# Phase 34 Plan 06: Support-boundary and Game Genie documentation Summary

**README, public header, libretro `.info`, `docs/api.md` and the runner usage now state mapper 9 as iNES 1 or NES 2.0 submapper 0, record the iNES 1 MMC3 PRG RAM rule, name behaviour revision 18 and milestone v15, and describe Game Genie through the libretro cheat callbacks**

## Performance

- **Duration:** 12 min
- **Started:** 2026-12-11T00:40:44Z
- **Completed:** 2026-12-11T00:52:51Z
- **Tasks:** 2
- **Files modified:** 6

## Accomplishments

- The localized MMC2 clause is `mapper 9, iNES 1 or NES 2.0 submapper 0` in the `.info` and README and `mapper 9, iNES 1 or NES 2-format submapper 0` in the header; the info guard passes in all three carriers.
- `tests/cmake/info_claims.cmake` carries both updated expectations, the updated `mmc2_clause` self-test constant and a `broad_mmc2_submapper` mutation that still rejects an unsupported submapper by replacing `NES 2.0 submapper 0` with `NES 2.0 submapper 0 or 1`.
- README and header MMC3 prose state that an iNES 1 mapper 4 image keeps its 8 KiB PRG RAM at `$6000-$7FFF` enabled and writable and ignores `$A001` bits 7 and 6, while a NES 2.0 MMC3 image keeps exact gating; MMC6 stays excluded.
- The README status line is `**Status: v15.**`, its milestone sentence describes the v15 deliverables, and the active revision prose is 18 in the README, the header and `docs/api.md`.
- The runner file comment and `--rom` usage say `mapper 9/submapper 0, iNES 1 or NES 2.0`.
- Game Genie 6- and 8-letter codes, the 16-code cap and the refusal warning are documented in the `.info` description, README, header cheat comment and `docs/api.md`, with no `cheats` capability key.
- `cmake --workflow --preset dev` passed 706/706 tests in 634.52 s.

## Task Commits

Each task was committed atomically:

1. **Task 1: Align the mapper 9/MMC3 boundary and revision-18 prose** - `db05db5` (docs)
2. **Task 2: Document Game Genie through the support boundary** - `2fccf52` (docs)

**Plan metadata:** committed separately with this SUMMARY (docs)

## Files Created/Modified

- `libretro/nesturbator_libretro.info` - iNES 1-or-NES 2.0 MMC2 clause and the Game Genie sentence
- `README.md` - v15 status, revision 18, corrected mapper 9 claims, MMC3 iNES 1 RAM sentence, localized clause and Game Genie sentence
- `include/nesturbator.h` - mapper 9 prose, MMC2 clause, MMC3 iNES 1 RAM sentence, Game Genie adapter note
- `tests/cmake/info_claims.cmake` - both expected MMC2 strings, the `mmc2_clause` constant and the retargeted `broad_mmc2_submapper` mutation
- `runner/main.c` - file comment and `--rom` usage
- `docs/api.md` - behavior revision 18 and the Game Genie sentence

## Decisions Made

- The `.info` and README keep the `NES 2.0` clause form while the header keeps `NES 2-format`, so each carrier's guard expectation remains exact.
- The `broad_mmc2_submapper` mutation was retargeted from the removed `submapper 0 only` literal to `NES 2.0 submapper 0`, so it still produces a clause the guard rejects.
- Game Genie is described through the libretro cheat callbacks with no `cheats` capability key; the info guard rejects unknown capability keys.
- Historical revision paragraphs, the state-format value (7) and the ABI value (1) were left unchanged.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 07 can run the candidate qualification and timing record against the now-aligned documentation and passing info guards.
- The full dev workflow result (706/706 in 634.52 s) is available as local evidence for Plan 07; it does not replace hosted CI.
- No commercial ROM bytes, saves, captures, hashes or personal paths were added.

## Self-Check: PASSED

- All six modified files exist.
- Commits `db05db5` and `2fccf52` are ancestors of HEAD.
- `cmake --workflow --preset dev` passed 706/706 tests in 634.52 s, including `libretro.info_claims`, `libretro.info_support` and `libretro.info_claims.self_test`.
