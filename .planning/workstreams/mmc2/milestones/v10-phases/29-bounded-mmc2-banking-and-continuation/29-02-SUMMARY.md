---
phase: 29-bounded-mmc2-banking-and-continuation
plan: "02"
subsystem: ppu-mapper
tags: [C, MMC2, PPU, pattern-read, T2]
requires:
  - phase: 29-01
    provides: bounded mapper-9 profile, state fields and owned marker fixture
provides:
  - Watch-gated MMC2 latch transitions on actual PPU pattern reads
  - Exhaustive literal trigger, boundary, renderer and buffered $2007 coverage
  - Shared generated MMC2 fixture for core and client tests
affects: [29-03, ppu-pattern-read, mapper-9, dev-check]
actuals:
  tokens: 7271.25
  tasks: 3
  commits: 2
tech-stack:
  added: []
  patterns: [watch-gated PPU read callback, literal marker oracles, shared owned fixture]
key-files:
  created:
    - tests/mmc2_fixture.h
  modified:
    - src/mapper.h
    - src/mapper_mmc2.c
    - src/ppu.c
    - tests/core/test_mapper_mmc2.c
    - CMakePresets.json
    - README.md
    - include/nesturbator.h
key-decisions:
  - "Retain all four full 16-byte trigger rows as the adopted T2/reference profile, not hardware-verified behavior."
  - "Sample the currently mapped CHR byte before changing the matching latch; rebuild derived pages only when the latch changes."
  - "Keep selectors at zero, latches at FE and header mirroring at load; soft reset still preserves mapper state."
requirements-completed: [MMC2-02, MMC2-03, MMC2-06]
metrics:
  duration: 30m47s
  completed: 2026-11-09
  status: complete
plan_head_before: 1259d5912fe3204ddff174dc1a8d105e9627e576
plan_head_after: 55a724c5d3869ecbe049507157ea6955ab639d72
commits: 2
---

# Phase 29 Plan 02: MMC2 PPU Pattern Latch Reads Summary

Actual renderer, CPU `$2007`, and direct PPU pattern reads now return the byte from the current CHR bank before updating the matching MMC2 latch for later reads. The implementation follows the adopted full-row T2 profile and keeps its source-confidence limit explicit.

**Started:** 2026-11-09T20:55:26-05:00  
**Completed:** 2026-11-09T21:26:13-05:00  
**Duration:** 30m47s

## Accomplishments

- Enabled the existing `ppu_read` callback only for mapper 9. The common PPU reader calls it for normalized pattern-memory reads; nametable, palette, writes, address setup and unwatched boards keep their existing paths.
- Added all four 16-byte ranges, with the trigger byte sampled before latch change and derived CHR pages rebuilt only when the matching latch changes.
- Covered all 64 trigger addresses, adjacent non-trigger controls, row adjacency, each of the 32 selector values, register aliases and ignored high selector bits with fixed literal marker tables.
- Exercised both actual access paths: rendering fetches produce the expected low/high markers and a marker-derived pixel; buffered `$2007` reads verify old-byte/new-bank order in both pattern-table halves.
- Checked inactive and active selector writes, independent latch halves and instances, ignored CHR writes, side-effect-free page inspection, nametable/palette accesses, reset preservation, and the direct page-read path for an unwatched NROM board.
- Extracted the fixture builder into one shared definition at `tests/mmc2_fixture.h` and added `core.mapper_mmc2` to both the `dev-check` build target list and test filter.
- Updated README and public-header comments with the four rows, read order, trigger/non-trigger accesses, load/reset policy and evidence boundary. ABI 1, behavior revision 18 and state format 7 are unchanged.

## Source Confidence

Plan 29-01's bounded preflight remains the source record: the captured NESdev MMC2 revision-22483 excerpt names `$0FD8` but does not establish whether it is exclusive or the complete row width. The full pinned page was not accessible, and no primary Nintendo latch specification or silicon measurement is available. The `$0FD0-$0FDF`, `$0FE0-$0FEF`, `$1FD0-$1FDF` and `$1FE0-$1FEF` rows remain adopted secondary-reference (T2) policy, not hardware verification. No further source requests were made.

## Verification

| Check | Result |
| --- | --- |
| TDD RED: focused `core.mapper_mmc2` target | Expected failure: the first `$0FD0` read returned literal FE marker `0xA3`, while the following read still returned `0xA3` and latch 0 stayed FE. The JUnit evidence classifier returned `RED_EVIDENCE_OK` for the executed target assertion. |
| `cmake --preset dev && cmake --build --preset dev --target header.c header.cxx core.mapper_mmc2 && ctest --test-dir build/dev --output-on-failure --no-tests=error -R '^(header[.](c|cxx)|core[.]mapper_mmc2|state[.]format_pin)$'` | Passed 4/4, including the final public-header C/C++ compile, mapper tests and state-format pin. |
| `cmake --workflow --preset dev-check` | Passed 21/21 in 6.04 seconds. The new mapper test was selected. |
| Post-commit `cmake --preset dev && cmake --build --preset dev --target core.mapper_mmc2 && ctest --test-dir build/dev --output-on-failure --no-tests=error -R '^core[.]mapper_mmc2$'` | Passed 1/1. |
| `git diff --check` on Plan 29-02 implementation files | Passed. |

The workstream's prior full CI result was not repeated. Plan 29-01 recorded 724/727 tests passing before the package step stopped on three protected or pre-existing inputs: the AccuracyCoin input fingerprint, AccuracyCoin activation fingerprint, and the deleted Phase 28 provider-receipt baseline. This plan left those baselines, reports, fingerprints, and the Phase 28 deletion untouched.

### CI Efficiency

Adding the mapper behavior test to the existing four-job `dev-check` path gives a fast recurring direct oracle; the complete selected suite finished in 6.04 seconds. No separate lane or duplicate harness was added, and no existing assertion was weakened. The previous full-CI timing remains the 445.20-second test phase recorded by Plan 29-01; no full-CI run was started for this plan because the same three known blockers remain.

## TDD Gate Compliance

| Gate | Commit | Evidence |
| --- | --- | --- |
| RED | `1489df4` | `core.mapper_mmc2` failed on the planned post-trigger literal marker and latch assertions; CTest JUnit classification returned `RED_EVIDENCE_OK`. |
| GREEN | `55a724c` | The actual-read callback and full test/documentation closure passed focused checks and `dev-check`. |
| REFACTOR | Not needed | The implementation remained a small local callback and reused the existing mapper/PPU interfaces. |

## Task Commits

1. `1489df4` — `test(29-02): add failing MMC2 read-order assertion`
2. `55a724c` — `feat(29-02): add MMC2 PPU latch read behavior`

## Deviations from Plan

No scope deviations. Compilation caught an incorrect callback struct tag, which was corrected before the focused test passed. An intermediate negative-control expectation also exposed that the test had left the latch on FD; the control now explicitly places the latch on FE before checking that inspection and non-pattern operations preserve it.

## Known Stubs

None found in the files created or modified by this plan.

## Threat Flags

None. The change adds no external endpoint, file access path, state field, or public ABI surface.

## Next Phase Readiness

Plan 29-02 is complete. Plan 29-03 can reuse `tests/mmc2_fixture.h` for native-state continuation and actual library, runner and libretro video/PCM parity. Keep the full-row trigger model labelled T2, and preserve the three known full-CI blockers and all v9/performance stops.

## Self-Check: PASSED

- `29-02-SUMMARY.md` and `tests/mmc2_fixture.h` exist.
- RED commit `1489df4` and behavior commit `55a724c` are ancestors of the current phase branch.
- The measured Plan 29-02 task commit count is 2 from `1259d5912fe3204ddff174dc1a8d105e9627e576` through `55a724c5d3869ecbe049507157ea6955ab639d72`.
