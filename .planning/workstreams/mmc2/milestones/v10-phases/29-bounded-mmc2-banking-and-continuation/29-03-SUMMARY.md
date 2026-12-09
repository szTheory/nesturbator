---
phase: 29-bounded-mmc2-banking-and-continuation
plan: "03"
subsystem: testing
tags: [C, MMC2, state-continuation, libretro, runner, PCM]
requires:
  - phase: 29-01
    provides: strict mapper-9 profile, owned marker fixture, format-7 state visitor
  - phase: 29-02
    provides: actual PPU-read latches, full-row trigger behavior, shared fixture
provides:
  - Distinct-state MMC2 continuation and transactional corruption checks
  - Actual library, runner and libretro video/PCM parity with restore coverage
  - Final bounded acceptance evidence and explicit full-CI blocker record
affects: [mapper-9, state-format, libretro, runner, CI, v9-provider-boundary]
actuals:
  tokens: 20683
  tasks: 3
  commits: 5
tech-stack:
  added: []
  patterns: [uninterrupted state oracle, owned generated cross-client fixture, non-vacuous PCM checks]
key-files:
  created:
    - .planning/workstreams/mmc2/phases/29-bounded-mmc2-banking-and-continuation/29-ACCEPTANCE.md
    - .planning/workstreams/mmc2/phases/29-bounded-mmc2-banking-and-continuation/29-03-SUMMARY.md
  modified:
    - tests/core/test_mapper_mmc2.c
    - tests/mmc2_fixture.h
    - tests/libretro/libretro_host.c
    - tests/CMakeLists.txt
    - CMakePresets.json
    - README.md
    - include/nesturbator.h
key-decisions:
  - "Keep state-format 7 and behavior revision 18 with ABI 1; directly validate all eight serialized MMC2 bytes and rebuild derived maps."
  - "Treat the one full-CI failure set as a blocking phase gate; keep it bound to dce7467 and do not claim Plan 29-03 or Phase 29 complete."
patterns-established:
  - "Use an independent uninterrupted instance as the continuation oracle and mutate a peer asymmetrically."
  - "Assert frame counts and nonzero PCM alongside hashes so cross-client audio equality cannot pass vacuously."
requirements-completed: [MMC2-04, MMC2-05, MMC2-06]
coverage:
  - id: D1
    description: "MMC2 save/load preserves selector and latch state, rebuilds poisoned mappings, and rejects malformed fields transactionally."
    requirement: MMC2-04
    verification:
      - kind: unit
        ref: "core.mapper_mmc2 on source 1f5a510"
        status: pass
    human_judgment: false
  - id: D2
    description: "The generated MMC2 image has matching cold and restored video/nonzero PCM through library, runner, and actual libretro module."
    requirement: MMC2-05
    verification:
      - kind: integration
        ref: "libretro.mmc2.parity via dev-check on source 1f5a510"
        status: pass
    human_judgment: false
  - id: D3
    description: "Documentation and bounded claims match the owned fixture and preserved upstream/provider boundaries."
    requirement: MMC2-06
    verification:
      - kind: other
        ref: "Independent read-only code and documentation review; 29-ACCEPTANCE.md"
        status: pass
      - kind: other
        ref: "cmake --workflow --preset ci on dce7467: 725/728 tests; three protected/pre-existing failures; package step not run"
        status: fail
    human_judgment: false
metrics:
  duration: "~64min from recorded workstream handoff"
  completed: 2026-11-10
  status: halted
  commits: 5
  plan_head_before: 1da0af4c099704fd424d46f53cc3b4502fe5420d
  plan_head_after: 1f5a510646e0c05e03b9b9b5495003a4e513a4aa
---

# Phase 29 Plan 03: State Continuation and Client Parity Summary

MMC2 continuation and real library/runner/libretro video and nonzero PCM parity are verified; the required full-CI gate remains blocked by three protected or pre-existing inputs.

## Performance

- **Duration:** About 64 minutes from the Plan 29-02 workstream handoff; the executor start time was not separately persisted.
- **Started:** 2026-11-10T02:26:13Z (last recorded workstream handoff)
- **Completed:** 2026-11-10T03:29:53Z (final review and planning-artifact commit follow)
- **Tasks:** 3 task deliverables executed; Plan status remains halted at the failed full-CI acceptance gate.
- **Files modified:** 12 plan/code/evidence files, excluding unrelated dirty work.

## Accomplishments

- Added public save/load continuation across all four latch pairs and pre/post-trigger states. A fresh uninterrupted instance supplies each suffix oracle; destination maps are poisoned before restore, a peer is perturbed asymmetrically, and state bytes are compared before marker reads can mutate latches.
- Added checksummed invalid-state mutations for all eight mapper-owned bytes, incompatible formats, truncated/extra states, and ROM identity mismatch with transactional rejection.
- Extended the single generated fixture with authored FD/FE tile content and pulse audio. The host compares every frame and stereo PCM sample across the public library, actual runner, and loaded libretro module, including repeated restore from frame 3. Pixel x=6 of the visible FE tile is asserted as palette marker `$27`; remaining FD tiles leave latch 0 on FD.
- Registered `libretro.mmc2.parity` in CTest and the fast `dev-check` build/test selection. README and public-header comments identify the strict profile, format 7, behavior revision 18, ABI 1, T2 limits, and actual continuation/client evidence.
- Added [29-ACCEPTANCE.md](29-ACCEPTANCE.md) with requirement mapping, negative controls, source limits, reviewer disposition, CI timing and v9/performance boundaries.

## Verification Results

- Focused `core.mapper_mmc2`, `libretro.mmc2.parity`, and C/C++ header checks passed after the fixture/header correction.
- Final `cmake --workflow --preset dev-check` on `1f5a510646e0c05e03b9b9b5495003a4e513a4aa` passed 22/22 in 0.95 seconds.
- Three temporary negative controls each failed as intended: a shifted expected PCM sample, an empty-PCM expectation, and a one-bit pixel mismatch. All mutations were removed before commit.
- The single full `cmake --workflow --preset ci` run was on `dce74670807cda51d813f0219df78816a08d6144`, before the later fixture/header correction commits. Configure and build passed; CTest ran 428.68 seconds and passed 725/728. The direct MMC2 and three-client parity tests passed. It failed only `accuracycoin.input_fingerprint`, `accuracycoin.activation`, and `provider.receipt.controls`. The first two still point at protected 56-input hash `9461d786…`, while current source has 57 inputs/hash `0afa4a1e…`; the third requires the preserved pre-existing deleted Phase 28 `28-09-BASELINE.json`. CMake stopped at the test step, so packaging did not run. No retry or protected-evidence change occurred.
- After the independent review fixes, the final local source at `1f5a510` passed `dev-check`; the full-CI result remains bound to `dce7467` and does not cover the post-CI correction. This plan and Phase 29 are not marked complete.

## Independent Review

The read-only reviewer first identified that the fixture lacked a visible FE tile and the header omitted behavior revision 18. Commit `cef3adc` added both. Follow-up review corrected a bank explanation: with PPUCTRL selecting table `$0000`, latch 0 uses FD bank 5 (`$A5`) for the low plane and FE bank 3 (`$A3`) for the high plane, producing palette `$27`. Commit `1f5a510` corrected the comment. The final review found no unresolved findings.

## CI Efficiency

Available CTest timing records the new parity case at about 1.17 seconds over its first three runs; the final 22-test `dev-check` took 0.95 seconds. Plan 29-01 recorded a prior full-CI test phase of 445.20 seconds; this run took 428.68 seconds. The shorter run is observed timing, not a guaranteed improvement. No safe redundant lane or check was found, and no existing test, platform or CI lane was changed for speed.

## Decisions and Boundaries

- Keep the adopted MMC2 trigger rows labelled T2, not hardware verified; do not claim Punch-Out!! or broad MMC2 compatibility.
- Keep RM-017 Immediate and blocked. Nesturbator still owns package, profile, scenario/use-notice and provider evidence. LibFuturo owns the relocated installed-consumer proof, NES host and gameplay acceptance. MMC2 does not unblock that route or establish Playstead acceptance.
- Preserve D-37/D-38/D-39, the retired APU-table attempt, spent capture-3, untouched candidate-only capture-4, and all campaign/performance stops. No candidate, capture, tuning or performance measurement was performed.

## Issues and Deviations

The first parity run exposed an empty pulse stream: the fixture wrote its length register before enabling the channel, so the core correctly left the length counter at zero. The fixture now enables pulse 1 before writing its length. The nonzero-sample assertion caught the issue; the corrected focused parity run passed. Review also found and corrected the missing visible FE tile and inaccurate marker explanation, as recorded above.

## Next Phase Readiness

Plan 29-03's test and documentation tasks are recorded as executed, but its required full-CI gate failed on the three residual inputs above. Keep Phase 29 open and do not advance its completed-plan count. The next useful command is `$gsd-discuss-phase 28 --ws libfuturo-nes-gameplay-handoff`, a separate discussion to select a bounded v9 recovery route; it does not authorize candidate, measurement, CI retry or release work, or make a package, LibFuturo consumer or Playstead acceptance appear.

**User action:** None is needed for the MMC2 checks. The full-CI failure is recorded and was not retried; the orchestrator can proceed to the separate v9 recovery discussion.

## Self-Check: PASSED

- Summary and acceptance files exist at the linked paths.
- All five Plan 29-03 implementation commits are ancestors of the recorded final source `1f5a510646e0c05e03b9b9b5495003a4e513a4aa`; the plan commit count from its recorded base is 5.
- The failed full-CI result remains bound to `dce74670807cda51d813f0219df78816a08d6144`; the final review and focused checks are recorded separately.

---
*Phase: 29-bounded-mmc2-banking-and-continuation*
*Status: halted at full-CI gate; Phase 29 remains in progress*
