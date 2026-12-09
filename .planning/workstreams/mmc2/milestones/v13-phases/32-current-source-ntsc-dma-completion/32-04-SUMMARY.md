---
phase: 32-current-source-ntsc-dma-completion
plan: "04"
subsystem: testing
tags: [accuracycoin, cmake, candidate-acceptance, historical-evidence, dma]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "03"
    provides: "Final DMA behavior revision 13 on the current source; the candidate report now differs from the historical baseline."
provides:
  - "A separate AccuracyCoin candidate validator that authenticates immutable historical evidence by recorded digest and qualifies a fresh exact-source report without asserting current-equals-history."
  - "Closed positive/negative controls for history digests, binding closure, exact-source evidence, targets, protected PASS keys, non-target dispositions and the CTest caller shape."
  - "The existing accuracycoin.activation and accuracycoin.input_fingerprint entries carry the candidate route with names, fixtures, timeouts, campaign registration and collection arguments preserved."
affects: [32-05, 32-06]

# Actuals (#2632) - chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 23580
  tasks: 2
  commits: 2
  plan_head_before: a29e02d864fbed222b33c81edc0eeb7b9b7e44bc
  plan_head_after: ffe9ac29ab7411a897c2fd69c3e0a5ea74d9d6d4

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "History is authenticated by recorded digest and fixed internal claims, never by comparing the live candidate tree to historical hashes."
    - "Fresh candidate evidence binds the actual build-input fingerprint, the actual report digest and a clean full checkout identity; the full identity is retained separately from its metadata prefix."
    - "Every non-target status/raw/frame delta is enumerated and requires an explicit key-tab-disposition row; changed totals are never auto-accepted."

key-files:
  created:
    - tests/cmake/accuracycoin_candidate.cmake
    - tests/cmake/accuracycoin_candidate_controls.cmake
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-CANDIDATE-ACCEPTANCE.md
  modified:
    - tests/cmake/accuracycoin_input_fingerprint_controls.cmake
    - tests/CMakeLists.txt

key-decisions:
  - "The original historical validator stays byte-identical but is no longer applied to the live source tree; phase-32 product inputs legitimately differ, so that would be a false current-equals-history assertion. Its fixed claims are authenticated by digest and binding-internal checks instead."
  - "The candidate validator is a separate function library and production entry. Controls synthesize report/metadata text only; they never copy ROM bytes, use the network or run a campaign."
  - "Non-target deltas are compared per row, not by totals. The five targets and the union of 17 migration-mapped protected keys plus the three DMA guards must PASS."
  - "No emulated behavior changed: no behavior-revision or state-format bump. The plan is test/CMake-only."

patterns-established:
  - "Historical evidence: digest-authenticate retained bytes, then verify the binding's manifest closure, pin, counts, registration array and checker digests."
  - "Candidate evidence: fresh build fingerprint + actual report digest + clean 40-hex identity, with a 7-40 hex metadata prefix and separate full identity."
  - "Fail-closed controls cover stale, malformed, mismatched and undispositioned evidence before any campaign spending."

requirements-completed: [DMA-05, DMA-07, QUAL-01]

# Coverage metadata (#1602)
coverage:
  - id: D1
    description: "Separate candidate validator and closed controls authenticate immutable history and qualify a fresh exact-source report."
    requirement: DMA-05
    verification:
      - kind: integration
        ref: "cmake -DSOURCE_DIR=. -DWORK=build/phase32-evidence/candidate-controls -P tests/cmake/accuracycoin_candidate_controls.cmake"
        status: pass
    human_judgment: false
  - id: D2
    description: "Existing activation and fingerprint entries carry the candidate route while preserving names, fixtures, timeouts, campaign registration and collection arguments."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON && cmake --build --preset ci && ctest --preset ci -R '^accuracycoin[.](input_fingerprint|inventory|classifier|migration_source)$'"
        status: pass
      - kind: integration
        ref: "ctest --preset ci --show-only=json-v1 (activation requires accuracycoin_full_report; campaign sets it up at 370 s)"
        status: pass
    human_judgment: false

# Metrics
duration: 15min
completed: 2026-12-09
status: complete
---

# Phase 32 Plan 04: Current-source NTSC DMA completion - candidate acceptance Summary

**Separate candidate acceptance that authenticates immutable AccuracyCoin history by digest and qualifies only a fresh exact-source report with all five targets, every protected PASS and explicit non-target dispositions.**

## Performance

- **Duration:** 15 min
- **Started:** 2026-12-09T00:58:15Z
- **Completed:** 2026-12-09T01:13:05Z
- **Tasks:** 2 of 2
- **Files modified:** 5 (3 created, 2 modified)

## Accomplishments

- **Task 1:** Added `tests/cmake/accuracycoin_candidate.cmake`, a function library and production entry that:
  - authenticates nine immutable historical artifacts against recorded pre-edit SHA-256 digests;
  - verifies the historical binding's manifest digest `78822a…`, 56-row/57-path closure, schema, pin, counts, registration array and checker digests;
  - verifies the baseline metadata's schema, pin, inventory/scoreboard counts, page/frame budgets and behaviour revision 9;
  - verifies the canonical scoreboard's 146 rows, 119/27/0/0/0 status split, five baseline target failures and protected guard PASSes;
  - verifies the 17-row migration mapping and protected union;
  - qualifies a fresh report/metadata pair against the actual build-input fingerprint, the actual report digest, a clean full checkout identity, exact pin/ROM/inventory, all 22 pages, 146 scored + 5 DRAW rows, unchanged navigation/frame/time policy, all five targets, every protected PASS, and explicit dispositions for every non-target delta.
- Added `tests/cmake/accuracycoin_candidate_controls.cmake` with closed controls for each positive and negative case, including the real CTest caller argument shape and full/non-full selection.
- Documented inputs, fields, failure modes, immutable digests and the parser-versus-campaign distinction in `32-CANDIDATE-ACCEPTANCE.md`.
- **Task 2:** Pointed the registered `accuracycoin.activation` command at the candidate entry with the same fixture/historical/full-enabled paths plus candidate identity and disposition inputs. Rewrote `accuracycoin.input_fingerprint` to authenticate history and run the candidate controls while preserving the header-normalization and freshness checks. Kept `accuracycoin_activation.cmake`, `accuracycoin_input_fingerprint.cmake`, `input-binding-v1.json` and every historical artifact byte-identical.

## Task Commits

1. **Task 1: separate candidate acceptance with closed controls** - `419a4d1` (test)
2. **Task 2: wire candidate qualification into existing checks** - `ffe9ac2` (test)

## Verification

Commands run from the phase worktree root on the exact checkout:

| Command | Result |
|---|---|
| `cmake -DSOURCE_DIR=. -DWORK=build/phase32-evidence/candidate-controls -P tests/cmake/accuracycoin_candidate_controls.cmake` | pass (history digests, binding closure, evidence, targets, protected union, dispositions, caller shape) |
| `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON` | configure pass |
| `cmake --build --preset ci` | build pass |
| `ctest --preset ci -R '^accuracycoin[.](input_fingerprint\|inventory\|classifier\|migration_source)$' --output-on-failure` | 4/4 pass (0.31 s) |
| Non-full candidate entry with the real argument shape | pass: "history authenticated; full campaign not requested (no qualification claimed)" |
| `ctest --preset ci --show-only=json-v1` | `accuracycoin.activation` requires `accuracycoin_full_report`; `accuracycoin.campaign` sets it up at 370 s; activation points at `accuracycoin_candidate.cmake` |
| `git diff --stat` over `tests/accuracy`, `tests/roms`, activation and fingerprint validators | empty (byte-identical) |

The real AccuracyCoin campaign was **not** run in this plan; that is Plan 32-05. The full-enabled production path was exercised through its fail-closed absent-report control and the shared evidence validator.

## Files Created/Modified

- `tests/cmake/accuracycoin_candidate.cmake` - historical authentication, candidate evidence validation and production entry.
- `tests/cmake/accuracycoin_candidate_controls.cmake` - closed positive/negative controls and CTest caller-shape checks.
- `tests/cmake/accuracycoin_input_fingerprint_controls.cmake` - authenticates history and runs the candidate controls in the existing entry; keeps header and freshness controls.
- `tests/CMakeLists.txt` - activation wiring to the candidate entry with identity/disposition inputs.
- `.planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-CANDIDATE-ACCEPTANCE.md` - acceptance contract and digests.

## Decisions Made

- The historical validator is retained byte-identical but not applied to the live tree; the phase-32 candidate legitimately differs, so history is proven by digest and fixed binding claims instead.
- The candidate route requires the actual report digest, never the historical `56ebd0…` digest, and never accepts changed totals without per-row dispositions.
- `CONFORMANCE` parser cross-checks run in production; the closed caller-shape control omits the binary and relies on the authenticated scoreboard/migration evidence.
- No behavior revision or state-format change; this plan is test/CMake-only.

## Deviations from Plan

None - the plan's separation, wiring, controls and preserved limits were implemented as specified. The `accuracycoin_input_fingerprint_controls.cmake` rewrite is the plan's required "adapt historical test setup" step, not unplanned scope.

## Issues Encountered

- The CMake error helper initially used `PARENT_SCOPE` inside a function, which lost nested error messages. Converted it to a macro so errors propagate to the validator's caller.
- The historical binding's `schema` field collided with `report_schema`/`inventory_schema` under the old substring lookup. The candidate validator parses baseline metadata line-anchored instead.
- Migration rows contain semicolons in their source-reference text; the validator splits only the first nine tab fields so CMake list semantics cannot corrupt the row.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 32-05 can run the full local workflow with `NESTURBATOR_ACCURACYCOIN_FULL=ON` on a clean checkout, record non-target dispositions at `build/ci/accuracycoin/full/dispositions.tsv`, and rerun the cheap validator against the retained report.
- The full-enabled path requires a clean exact checkout; a dirty tree or stale report fails closed by design.

---
*Phase: 32-current-source-ntsc-dma-completion*
*Completed: 2026-12-09*

## Self-Check: PASSED
