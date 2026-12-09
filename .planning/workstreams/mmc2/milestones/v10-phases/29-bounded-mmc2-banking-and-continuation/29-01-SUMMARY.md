---
phase: 29-bounded-mmc2-banking-and-continuation
plan: "01"
subsystem: cartridge
tags: [C, NES-2.0, MMC2, mapper-9, state-format]
requires:
  - phase: existing-cartridge-mapper-state-core
    provides: transactional cartridge validation, page mappings, and mapper state visitor
provides:
  - Strict NES 2.0 mapper-9/submapper-0 admission for the declared ROM profile
  - Owned PRG-bank and CIRAM-mirroring tracer and rejection fixtures
  - Mapper-9 state fields, deterministic load initialization, and format-7 compatibility boundary
affects: [29-02, 29-03, cartridge-validation, state-format, runner-documentation]
actuals:
  tokens: 17066
  tasks: 3
  commits: 1
tech-stack:
  added: []
  patterns: [transactional board-profile validation, derived mapper page maps, bounded state visitor fields]
key-files:
  created:
    - src/mapper_mmc2.c
    - tests/core/test_mapper_mmc2.c
  modified:
    - src/cartridge.c
    - src/mapper.h
    - include/nesturbulator.h
    - README.md
    - docs/runner.md
    - docs/provider-ntsc.json
    - tests/runner/hashes.txt
key-decisions:
  - "Keep the declared mapper-9 shape and D-03 latch row unchanged; the full-row trigger model remains adopted T2 evidence, not hardware verified."
  - "Advance behavior revision to 18 and state format to 7 while retaining ABI 1."
patterns-established:
  - "Set mapper load defaults outside init/rebuild so reset and state restore preserve register values."
  - "Assert literal marker values independently from fixture builder arithmetic."
requirements-completed: [MMC2-01, MMC2-02, MMC2-04, MMC2-06]
coverage:
  - id: D1
    description: "The admitted NES 2.0 mapper-9 profile loads transactionally and unsupported variants leave the previous cartridge unchanged."
    requirement: MMC2-01
    verification:
      - kind: unit
        ref: tests/core/test_mapper_mmc2.c#profile and transactional rejection cases
        status: pass
    human_judgment: false
  - id: D2
    description: "All switchable PRG banks, fixed banks, and both CIRAM mirroring layouts are observable through owned marker fixtures."
    requirement: MMC2-02
    verification:
      - kind: unit
        ref: core.mapper_mmc2
        status: pass
      - kind: integration
        ref: core.mapper public-load tracer
        status: pass
    human_judgment: false
  - id: D3
    description: "Mapper-9 fields are serialized with legal bounds under state format 7 and documented as deterministic load policy."
    requirement: MMC2-04
    verification:
      - kind: unit
        ref: state.format_pin and core.state
        status: pass
      - kind: integration
        ref: runner.state tests
        status: pass
    human_judgment: false
  - id: D4
    description: "README and public-header documentation name the exact profile and evidence limits without broader game claims."
    requirement: MMC2-06
    verification:
      - kind: unit
        ref: runner.options.readme and header.c/header.cxx
        status: pass
    human_judgment: false
metrics:
  duration: 80min
  completed: 2026-11-09
  status: complete
plan_head_before: 8aea855b51882a20cfa8ff13728a9d78f86378a2
plan_head_after: ca761851f6d4b423e4d2bf16b6b0e775da3b1d76
---

# Phase 29 Plan 01: Bounded MMC2 PRG and Mirroring Summary

The library now admits only the selected mapper-9 profile, maps its switchable PRG bank and mirroring, and records all mapper state under behavior revision 18 and state format 7.

## Performance

- **Duration:** 80 minutes (wall-clock from the reconciled execution-resume checkpoint through verification)
- **Started:** 2026-11-09T19:26:29-05:00
- **Completed:** 2026-11-09T20:46:41-05:00
- **Tasks:** 3
- **Implementation files in the behavior commit:** 20

## Accomplishments

- Admission accepts NES 2.0 mapper 9/submapper 0 with exactly 128 KiB PRG-ROM and 128 KiB CHR-ROM, no declared RAM, battery, trainer, or four-screen mode, and either horizontal or vertical header mirroring. Validation precedes allocation and replacement.
- `$A000` selects each 8 KiB bank at `$8000-$9FFF`; the final three banks remain fixed. `$F000` selects horizontal or vertical CIRAM mirroring. Generated marker tests cover all selectors, fixed regions, mirroring, initialization, reset preservation, and rejected replacements.
- State format 7 adds the eight MMC2 fields (PRG selector, four CHR selectors, mirroring, and two latch positions). Load initializes selectors to zero, latches to FE, and mirroring from the header. Soft reset preserves these fields. ABI remains 1.
- README, runner documentation, the public header, and the current candidate-only NTSC profile identify behavior revision 18/state format 7. The provider profile remains `candidate-only` with `release_binding: pending`; this does not satisfy RM-017 or unblock LibFuturo.
- The behavior, tests, version change, and documentation were committed together. The original red tracer commit was amended to honor the plan's indivisible Task 1–3 closure.

## Task Commits

1. **Tasks 1–3: bounded mapper-9 admission, PRG/mirroring, and compatibility closure** — `ca76185` (`feat(29-01)`). This single commit contains the tracer, implementation, tests, state/version change, and documentation required by the plan's commit closure.

## Source and Parser Preflight

On 2026-11-09, two read-only attempts, each capped at 30 seconds, fetched pinned NESdev MMC2 revision 22483. The captured excerpt reads: `PPU reads $0FD8: latch 0 is set to $FD`. It names one address within D-03's adopted `$0FD0-$0FDF` row and does not say that address is exclusive. The excerpt therefore does not contradict the selected full-row profile, and it does not establish the row's complete width. D-03 remains adopted secondary-reference (T2) policy, not hardware verification. One later browser-adapter open failed without content; no additional source requests were made.

Before assertions, `src/cartridge.c` parsing was checked for NES 2.0 detection, mapper/submapper bits, linear and exponent ROM sizes, all four RAM-size nibbles, trainer/battery/four-screen flags, mirroring, region metadata, and exact payload length. Existing validation and mapper probing occur before allocation or replacement.

## Verification

- `cmake --preset dev && cmake --build --preset dev --target core.mapper && ctest --test-dir build/dev --output-on-failure --no-tests=error -R '^core[.]mapper$'` — passed.
- `cmake --preset dev && cmake --build --preset dev --target core.mapper_mmc2 && ctest --test-dir build/dev --output-on-failure --no-tests=error -R '^core[.]mapper_mmc2$' && cmake --workflow --preset dev-check` — passed; the focused mapper test and all 20 dev-check tests passed.
- `cmake --preset dev && cmake --build --preset dev && ctest --test-dir build/dev --output-on-failure --no-tests=error -R '^(state[.]format_pin|core[.]state.*|runner[.]state.*|core[.]mapper_mmc2)$'` — 40/40 passed.
- Focused CI regressions for runner refusal diagnostics, cartridge profile/board count, provider profile, and the Phase 21 wrapper literal — 6/6 passed.
- `cmake --workflow --preset ci` — test phase completed in 445.20 seconds; 724/727 tests passed. The workflow stopped before its package step because these three unrelated/protected inputs remain unresolved:
  - `accuracycoin.input_fingerprint`: the protected baseline records 56 inputs/hash `9461d786...`; current source has 57 inputs/hash `13eb42d5...` after the new mapper source. The baseline was not re-anchored.
  - `accuracycoin.activation`: the same protected input fingerprint does not match the current source. Baseline metadata and AccuracyCoin campaign evidence were not changed.
  - `provider.receipt.controls`: the pre-existing working-tree deletion of `.planning/phases/28-qualified-nes-gameplay-package/28-09-BASELINE.json` makes its accepted inventory incomplete. The deletion and provider receipt gate were preserved.
- The AccuracyCoin campaign test in the existing CI selection passed in 4.55 seconds. No benchmark, ACT/Cachegrind capture, candidate measurement, or performance route was run.
- State inventory regeneration changed only the existing state-format and state-digest rows. The runner hash inventory comparison confirmed all old frame/audio rows remained byte-identical. `git diff --check` and the normal commit hygiene hook passed.

## Review

Manual source review covered profile validation order, mapper dispatch, PRG/CHR page mapping, load defaults, reset behavior, and the state visitor bounds. No remaining MMC2 implementation issue was found. The three full-CI failures above are preserved as explicit external/protected blockers, not reported as MMC2 test failures.

## Files Created/Modified

- `src/mapper_mmc2.c` — mapper-9 register decode, PRG/CHR derived maps, mirroring, and bounded state visitor.
- `tests/core/test_mapper_mmc2.c` and `tests/core/test_mapper.c` — owned profile/marker coverage and public-load execution tracer.
- `src/cartridge.c`, `src/mapper.h`, `CMakeLists.txt`, `tests/CMakeLists.txt` — exact admission, dispatch, source registration, and normal CTest registration.
- `include/nesturbulator.h`, `README.md`, `docs/runner.md`, `docs/provider-ntsc.json` — current compatibility and supported-profile documentation. The provider profile remains candidate-only.
- `tests/runner/hashes.txt` — state format and state digest rows only; prior frame/audio rows are unchanged.
- `tests/cmake/phase21_hosted_evidence_controls.cmake` — its one current-source behavior-revision self-test literal.

## Decisions Made

- Keep the full `$0FD0-$0FDF` latch row as the adopted T2 profile despite the captured source naming `$0FD8`; the excerpt does not establish exclusivity or full width.
- Use deterministic zero selectors, FE latches, and header-derived mirroring at load. This does not claim MMC2 power-on state.
- Keep ABI 1. Use behavior revision 18/state format 7 to record the new serialized mapper state.

## Issues Encountered

The first full CI run exposed stale current-source expectations in runner diagnostics, the mapper board count, provider profile compatibility fields, and the Phase 21 wrapper control. The narrow corrections are listed under deviations and passed all targeted regressions. The second full CI run retained only the three protected/pre-existing failures listed above; no protected inputs were changed or retried.

## User Setup Required

None.

## Deviations from Plan

### Auto-fixed CI consistency issues

1. Updated the runner's generic refusal diagnostic and its expected supported-mapper list to include mapper 9.
2. Updated the cartridge test's mapper-board count to seven.
3. Updated `docs/provider-ntsc.json` compatibility fields to current source revisions while preserving `candidate-only` and `release_binding: pending`.
4. Updated the Phase 21 wrapper-selection self-test's single current-source behavior literal from 17 to 18, as authorized. No Phase 21 campaign, baseline, threshold, candidate, capture, or performance record was changed.

These narrow fixes followed the first full CI run. The same affected tests passed in the targeted rerun and all four corrected failure classes passed in the bounded full CI rerun.

## Next Phase Readiness

Plan 29-01 is complete. Phase 29 remains open: Plan 29-02 must add actual PPU-read latch transitions and boundary controls; Plan 29-03 must prove native continuation and library/runner/libretro parity. Preserve the D-03 evidence limit and the three unresolved CI inputs above.

The current `mmc2` state and roadmap hold the exact next command: `$gsd-execute-phase 29 --auto --ws mmc2`.

## Self-Check: PASSED

- `29-01-SUMMARY.md` exists at the planned workstream path.
- Behavior commit `ca761851f6d4b423e4d2bf16b6b0e775da3b1d76` is an ancestor of the current phase branch.
- The task commit count is measured as one commit from plan base `8aea855b51882a20cfa8ff13728a9d78f86378a2` through behavior commit `ca761851f6d4b423e4d2bf16b6b0e775da3b1d76`.
