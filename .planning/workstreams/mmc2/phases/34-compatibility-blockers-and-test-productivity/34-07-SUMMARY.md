---
phase: 34-compatibility-blockers-and-test-productivity
plan: "07"
subsystem: qualification
tags: [exact-candidate, accuracycoin, ci-timings, game-genie, hygiene, nofp, packaging, ctest]

requires:
  - phase: 34-01
    provides: "the cartridge compatibility fixes and their owned tests"
  - phase: 34-02
    provides: "the public read-time cheat API"
  - phase: 34-03
    provides: "the libretro Game Genie adapter and the private published-code evidence"
  - phase: 34-04
    provides: "the rendered-split guard and the confirmation that no PPU correction landed"
  - phase: 34-05
    provides: "behaviour revision 18, the inspected state-hash delta and the provider pins"
  - phase: 34-06
    provides: "the aligned support-boundary and Game Genie documentation"

provides:
  - "the exact reviewed candidate eb5df66 and its local qualification record"
  - "measured local stage and critical-path timings with timing_change: none"
  - "the exact-candidate NNOZAZPE Game Genie reconfirmation on revision 18"
  - "the empty non-target AccuracyCoin delta, so no disposition row changed"

affects: [34-08 hosted candidate/main/release qualification and publication]

actuals:
  tokens: 9206
  tasks: 1
  commits: 3

tech-stack:
  added: []
  patterns:
    - "one reviewed local identity (commit, clean tree, campaign digest and package digests) that hosted checks can bind to"

key-files:
  created:
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-QUALIFICATION.md
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-CI-TIMINGS.md
  modified:
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-CHEAT-EVIDENCE.md
    - tests/core/test_cheats.c
    - tests/ppu/test_irq_split.c
    - include/nesturbator.h
    - libretro/libretro.c
    - runner/main.c
    - src/internal.h
    - src/mapper_mmc3.c
    - tests/core/test_mapper_mmc2.c
    - tests/core/test_mapper_mmc3.c
    - tests/libretro/libretro_host.c

key-decisions:
  - "The exact candidate is eb5df66: the full local ci workflow with FULL=ON passes 707/707 in 400 s and the campaign report digest stays f690adba…"
  - "Plan 04 landed no PPU correction, so the non-target AccuracyCoin delta is empty and no disposition row changed"
  - "timing_change: none; the local critical path is the required retroarch-session coverage and no same-source safe saving exists"
  - "The macOS-only abi.undefined_symbols failure is the documented Apple stack-protector limitation; abi.float_scan passes and hosted Linux remains the authority"
  - "Two Rule 1 fixes were required: the oversized cheat-size test read past its struct, and earlier phase sources needed clang-format 18 plus NES 2-format comments"

requirements-completed: [QUAL-04, TUNE-14, CHEAT-01]

coverage:
  - id: D1
    description: "The exact candidate passes the full local ci workflow with FULL=ON under the 30-minute cap"
    requirement: QUAL-04
    verification:
      - kind: integration
        ref: "cmake --workflow --preset ci: 707/707 passed, exit 0, 400 s, test time 399.08 s"
        status: pass
    human_judgment: false
  - id: D2
    description: "Hygiene, archive and install-line checks pass; the no-FP requirement passes with the documented macOS-only symbol check recorded"
    requirement: TUNE-14
    verification:
      - kind: integration
        ref: "hygiene 15/15; check_archives all three ok; check_install_line ok; nofp abi.float_scan pass"
        status: pass
    human_judgment: false
  - id: D3
    description: "34-QUALIFICATION.md records the exact commit, clean tree, ABI, revision, state format, test counts, campaign, package digests and exit codes"
    requirement: QUAL-04
    verification:
      - kind: other
        ref: "34-QUALIFICATION.md; plan evidence predicates all pass"
        status: pass
    human_judgment: false
  - id: D4
    description: "34-CI-TIMINGS.md records configure, build, test and package times, the critical path and timing_change: none"
    requirement: TUNE-14
    verification:
      - kind: other
        ref: "grep -Eq '^timing_change: none$' 34-CI-TIMINGS.md; stage table from the timestamped workflow log"
        status: pass
    human_judgment: false
  - id: D5
    description: "The published NNOZAZPE Game Genie code is reconfirmed on the exact revision-18 candidate, with the enabled effect and disable restoration"
    requirement: CHEAT-01
    verification:
      - kind: other
        ref: "private harness on build/ci/libretro/nesturbator_libretro.dylib: RESULT PASS; 15,254 vs 0 non-black pixels at frame 120; disabled sequence matches control"
        status: pass
    human_judgment: false
  - id: D6
    description: "Any non-target AccuracyCoin row moved by a landed Plan 04 correction has an explicit disposition"
    requirement: QUAL-04
    verification:
      - kind: integration
        ref: "accuracycoin.activation passed with an empty non-target delta; dispositions.tsv unchanged"
        status: pass
    human_judgment: false

duration: 31 min
completed: 2026-12-11
status: complete
plan_head_before: 1d454e181cf3a393121275576e1a5b11c0528895
plan_head_after: 7904a6279a5437a65534a2dde0bfe59b05b537af
commits: 3
---

# Phase 34 Plan 07: Exact-candidate qualification, timings and Game Genie reconfirmation Summary

**The exact candidate eb5df66 passes the full local ci workflow with FULL=ON in 400 s (707/707), the AccuracyCoin digest is unchanged with no non-target deltas, hygiene, archive and install-line checks pass, and the published NNOZAZPE code is reconfirmed on behaviour revision 18**

## Performance

- **Duration:** 31 min
- **Started:** 2026-12-11T00:55:57Z
- **Completed:** 2026-12-11T01:27:01Z
- **Tasks:** 1
- **Files modified:** 13

## Accomplishments

- `cmake --workflow --preset ci` with `NESTURBATOR_ACCURACYCOIN_FULL=ON` passed **707/707 tests, exit 0, in 400 s** (`Total Test time (real) = 399.08 sec`), under the 1800-second watchdog. The new `core.mapper_mmc3`, `core.mapper_mmc2`, `core.cartridge`, `core.cheats`, `libretro.cheats` and `ppu.irq_split` cases all pass.
- The full AccuracyCoin campaign ran 22/22 pages with 146 terminal scored rows (128 pass, 18 fail), five DRAW rows and no skip, not-run or timeout. The report SHA-256 is unchanged at `f690adba…`, `accuracycoin.activation` passed, and the non-target delta is empty, so no disposition row changed.
- `34-QUALIFICATION.md` records the exact commit `eb5df66dc824af03740bc9e63f1142c260293793`, tree `ffc3b048…`, clean checkout, ABI 1, behaviour revision 18, state format 7, library version 0.1.22, test counts, campaign identity, package digests and every check's exit code.
- `34-CI-TIMINGS.md` records the 400 s workflow, the 399 s test stage, the `retroarch-session` critical path and `timing_change: none` with its reason.
- `34-CHEAT-EVIDENCE.md` now carries a `## CHEAT-01 (exact candidate)` section: `NNOZAZPE` on the exact revision-18 candidate. At two seconds the enabled run has 15,254 non-black pixels and the title is visible while the control has 0 in the intro's black delay; clearing the code restores the exact 300-frame no-cheat sequence.
- The separate checks pass as far as the host allows: hygiene **15/15**, archive inventory **all three ok**, install line **extracts the core and .info**, and no-FP **`abi.float_scan` passes** with only the documented macOS Apple `stack_chk_fail`/`stack_chk_guard` symbol check failing.

## Task Commits

Each task was committed atomically:

1. **Task 1 (part 1): keep the oversized cheat-size refusal test in bounds** - `090d36c` (fix)
2. **Task 1 (part 2): pass the hygiene and integer-only gates** - `eb5df66` (fix)
3. **Task 1 (evidence): record exact-candidate qualification, timings and cheat reconfirmation** - `7904a62` (docs)

**Plan metadata:** committed separately with this SUMMARY (docs)

## Files Created/Modified

- `34-QUALIFICATION.md` - exact candidate identity, check results, campaign, package digests, hash delta and corrections
- `34-CI-TIMINGS.md` - stage times, critical path, label summary, phase-test and AccuracyCoin times, `timing_change: none`
- `34-CHEAT-EVIDENCE.md` - the exact-candidate `NNOZAZPE` reconfirmation
- `tests/core/test_cheats.c` - oversized size-tag case now uses an in-bounds union buffer
- `tests/ppu/test_irq_split.c` - clang-format 18 formatting
- `include/nesturbator.h` - comments say `NES 2-format` instead of `NES 2.0`
- `libretro/libretro.c`, `runner/main.c`, `src/internal.h`, `src/mapper_mmc3.c`, `tests/core/test_mapper_mmc2.c`, `tests/core/test_mapper_mmc3.c`, `tests/libretro/libretro_host.c` - clang-format 18 formatting only

## Decisions Made

- The exact candidate is `eb5df66`; every hosted check in Plan 08 should bind to that commit and its clean tree.
- The AccuracyCoin non-target delta is empty because Plan 04 landed no PPU correction; changing a disposition row would have been incorrect.
- `timing_change: none`: the required `retroarch-session` tests dominate the local path, and no same-source before/after measurement shows a safe saving that keeps every gate.
- The no-FP requirement passes; the macOS-only undefined-symbol check is the carried v13 host limitation and hosted Linux remains its authority.
- The two corrections are test and formatting changes only. They change no production behaviour, declaration, hash or test expectation.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] The oversized cheat-size refusal test read past its struct**
- **Found during:** Task 1 (first full workflow)
- **Issue:** `tests/core/test_cheats.c` set `size` four bytes past the 12-byte struct and wrote `reserved[0]`, so `nesturbator__check_size_in` read undefined stack bytes past the object. Debug passed by accident; the Release `ci` build read zero and `core.cheats` failed.
- **Fix:** The case now uses a union-sized buffer so the nonzero tail byte is in bounds.
- **Files modified:** `tests/core/test_cheats.c`
- **Verification:** `core.cheats` passes focused and in the full workflow.
- **Committed in:** `090d36c`

**2. [Rule 1 - Gate] Hygiene formatting and the integer-only scan**
- **Found during:** Task 1 (separate hygiene and no-FP checks)
- **Issue:** `tests/ppu/test_irq_split.c` and eight earlier-phase sources were not formatted with clang-format 18, and three comments wrote `NES 2.0`, which the integer-only scan counts as a decimal floating literal.
- **Fix:** Formatted exactly those files with the project's clang-format 18 and reworded the comments to `NES 2-format`.
- **Files modified:** the ten files listed above.
- **Verification:** `hygiene.format`, `abi.float_scan`, `vectors.api_policy` and the focused phase tests pass; the full workflow passes 707/707.
- **Committed in:** `eb5df66`

---

**Total deviations:** 2 auto-fixed (1 bug, 1 gate)
**Impact on plan:** Both fixes are test, comment and whitespace changes; no production behaviour, public declaration, hash or test expectation changed, and no scope was added.

## Issues Encountered

- The first full workflow failed one test (`core.cheats`), and the separate hygiene/no-FP checks then exposed formatting and comment debt from earlier plans. Each failure was diagnosed before its bounded retest; the original failed log is preserved in `build/phase34-full-workflow-failed-1.log`.
- The macOS `abi.undefined_symbols` failure is the documented Apple stack-protector limitation, not a phase regression. `abi.float_scan` passes and hosted Linux remains the authority for that check.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 08 can bind the hosted candidate, resulting-main and release checks to `eb5df66dc824af03740bc9e63f1142c260293793` and the clean tree `ffc3b048…`, then follow the normal release path.
- The local pass does not replace the required hosted checks; the candidate must not be pushed red and no historical CI run is restarted.
- No commercial ROM bytes, saves, captures, output hashes or personal paths were added.

## Self-Check: PASSED

- `34-QUALIFICATION.md`, `34-CI-TIMINGS.md` and `34-CHEAT-EVIDENCE.md` exist; the timing record contains `timing_change: none` and the cheat record contains `## CHEAT-01 (exact candidate)`.
- Commits `090d36c`, `eb5df66` and `7904a62` are ancestors of HEAD.
- The exact candidate passed `cmake --workflow --preset ci` 707/707 in 400 s, hygiene 15/15, the archive check, the install-line check and the no-FP integer scan; the only no-FP failure is the documented macOS symbol check.
- The AccuracyCoin campaign report digest is `f690adba…`, activation passed, and the non-target delta is empty.
