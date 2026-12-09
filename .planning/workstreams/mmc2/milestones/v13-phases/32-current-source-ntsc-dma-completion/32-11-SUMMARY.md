---
phase: 32-current-source-ntsc-dma-completion
plan: "11"
subsystem: core
tags: [nes, dma, dmc, compatibility, provider, state, hashes]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "07"
    provides: "Continuous silent DMC cycles, fresh-byte gating, the serialized dmc.silence meaning and state format 6."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "08"
    provides: "The global-phase OAM arbiter and behaviour revision 15."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "09"
    provides: "The offset-7 PUT pre-arm, halt-delaying write rule and behaviour revision 16."
  - phase: 32-current-source-ntsc-dma-completion
    plan: "10"
    provides: "The real-scheduler implicit-abort oracle; no production change."
provides:
  - "One derived identity: ABI 1, behaviour revision 16, state format 6, recorded in README, the public header and all three guidance files."
  - "Corrected rules documented: continuous silent cycles, fresh-byte gate, global-phase OAM, offset-7 reload, implicit completion."
  - "Every owned mechanical pin consumer aligned to revision 16 / format 6 and regenerated exact-source hashes."
affects: [32-12]

# Actuals (#2632) — chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 6302
  tasks: 2
  commits: 2
  plan_head_before: abfe6053e198de06bb2ac30f42750abfa5265cfa
  plan_head_after: e74e9677fd4dac90f6bef56b28cf9d19ab536f5d

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Derive the compatibility revision from actual output-changing commits, not from a plan's nominal step count."
    - "Regenerate the runner hash inventory from the exact checkout and explain every changed row before repinning."

key-files:
  created: []
  modified:
    - README.md
    - include/nesturbator.h
    - docs/provider-ntsc.json
    - docs/provider-ntsc.md
    - docs/nrom-gameplay.md
    - tests/runner/hashes.txt
    - tests/core/test_api.c
    - tests/cmake/vector_api_policy.cmake
    - tests/cmake/provider_profile.cmake
    - tests/cmake/phase21_hosted_evidence_controls.cmake
    - tests/cmake/provider_receipt.cmake

key-decisions:
  - "The final behaviour revision is 16, not 17: Plans 32-07, 32-08 and 32-09 changed emulated output (13 -> 14 -> 15 -> 16), while Plan 32-10 made no production change and its oracle was green on unmodified source. Its 16 -> 17 bump was not justified by an output change."
  - "State format stays 6 because Plan 32-07 added the serialized dmc.silence byte and its mid-byte meaning; ABI stays 1."
  - "The implicit non-looping DMC completion and early-G ordering remain documented as behavior proved by the real-scheduler oracle, folded under revision 14's continuous-silent-cycle change rather than a new revision."
  - "No frame or audio hash changed: the pinned fixtures' emulated output is unaffected by the four DMA corrections. Only the state rows changed, explained by the format, layout and recorded revision."

patterns-established:
  - "The runner hash inventory is the exact-source artifact; its state rows track serialized-layout and format changes, while frame/audio rows track output changes."

requirements-completed: [DMA-07, DMA-08, DOC-01]

# Metrics
duration: ~20min
completed: 2026-12-08
status: complete
---

# Phase 32 Plan 11: Current-source NTSC DMA completion — Compatibility identity consolidation Summary

**Consolidated the post-correction compatibility identity to ABI 1, behaviour revision 16 and state format 6, and aligned every owned pin consumer, after deriving the revision from the three output-changing correction plans and excluding Plan 32-10's unjustified bump. No emulated behavior changed.**

## Performance

- **Duration:** about 20 min
- **Tasks:** 2 of 2 complete
- **Files modified:** 11
- **Commits:** 2 (measured `git rev-list --count abfe605..HEAD` = 2)

## Accomplishments

- **Task 1 (identity and prose):** Read the live macros and serialized layout. Confirmed ABI 1 and state format 6 (Plan 32-07's serialized `dmc.silence` with its mid-byte meaning). Derived the behaviour revision from actual output: 32-07, 32-08 and 32-09 changed emulated output, while 32-10 changed only the header/docs and its oracle was green on unmodified source, so the final revision is **16**, not 17. Updated `README.md`, `include/nesturbator.h`, `docs/provider-ntsc.json`, `docs/provider-ntsc.md` and `docs/nrom-gameplay.md` to the same identity and to the corrected silent-cycle, fresh-byte, global-phase OAM, offset-7 reload and implicit-completion rules. Replaced the out-of-order "Revision 17" clause by folding the implicit completion into revision 14's continuous-silent-cycle description. Recomputed the gameplay-guide digest.
- **Task 2 (mechanical pins):** Regenerated `tests/runner/hashes.txt` from exact source output. Repinned `tests/core/test_api.c` to revision 16; refreshed the normalized public-declaration SHA in `tests/cmake/vector_api_policy.cmake`; moved the provider-profile and provider-receipt synthetic fixtures and expected triples to 16/6; updated the Phase 21 expected revision to 16. Every selected pin consumer and every focused correction oracle passes.

## Derived identity

| Field | Value | Basis |
|---|---|---|
| ABI | 1 | Unchanged; no breaking header change |
| Behaviour revision | 16 | 32-07 (14), 32-08 (15), 32-09 (16) changed output; 32-10 changed none |
| State format | 6 | 32-07 added serialized `dmc.silence` and its mid-byte meaning |

## Task Commits

1. **Task 1: consolidate the derived compatibility identity** — `d01676c` (docs)
2. **Task 2: align mechanical pin consumers with the derived identity** — `e74e967` (test)

## Files Created/Modified

- `README.md` — revision 16 prose and the D-44 current-profile line; implicit completion folded into revision 14.
- `include/nesturbator.h` — `NESTURBATOR_BEHAVIOUR_REVISION 16` and the revision history comment; format stays 6.
- `docs/provider-ntsc.json` — compatibility 16/6 and the refreshed gameplay-guide digest.
- `docs/provider-ntsc.md` — compatibility 16/6.
- `docs/nrom-gameplay.md` — compatibility 16/6.
- `tests/runner/hashes.txt` — regenerated exact-source inventory.
- `tests/core/test_api.c` — revision pin 13 -> 16.
- `tests/cmake/vector_api_policy.cmake` — normalized public-declaration SHA refreshed; comment 16/6.
- `tests/cmake/provider_profile.cmake` — synthetic runtime fixture 13/5 -> 16/6.
- `tests/cmake/phase21_hosted_evidence_controls.cmake` — expected revision 13 -> 16.
- `tests/cmake/provider_receipt.cmake` — synthetic positive fixture and expected triples 13/5 -> 16/6.

## Hash-inventory change explanation

The regenerated `tests/runner/hashes.txt` differs from the previously committed file only in the state rows:

- `state_format 5` -> `state_format 6` (Plan 32-07's format change).
- Every `state/<board>/size` row grew by one byte (the serialized `dmc.silence` byte).
- Every `state/<board>` frame 0/60 hash changed because the state bytes, format version and recorded behaviour revision all changed.
- **No** `dabg`, `nesrunner`, `nesteroids`, `rhde` or `holymapperel` frame or audio hash changed, so the pinned fixtures' emulated output is unchanged by the four DMA corrections.

The previously committed inventory was stale since Plan 32-03 (it still recorded format 5 and the pre-silence sizes), so the regeneration updated every state row rather than only the format row.

## Decisions Made

- Behaviour revision 16 is derived from actual output-changing commits. Plan 32-10's 16 -> 17 bump was a contract-recording bump with no production change; it is not an output revision. The implicit completion and early-G ordering remain documented and are proven by the real-scheduler oracle.
- State format 6 reflects Plan 32-07's serialized silence meaning; ABI 1 is unchanged.
- No protected evidence, fixture, baseline, scoreboard, migration mapping or manifest byte was touched, and no unrelated hash was repinned.

## Deviations from Plan

### Behaviour revision derived from output, not from the nominal four corrections

- **Found during:** Task 1 identity derivation.
- **Issue:** The plan's objective names "the four behavior corrections", but Plan 32-10 changed no emulated output; its oracle passed on unmodified source and its only production edit was the revision macro/comment.
- **Resolution:** Set the final revision to 16, justified by 32-07/08/09, and folded the implicit-completion rule into revision 14's prose. This follows the orchestrator's critical revision guidance and the header's own definition of `NESTURBATOR_BEHAVIOUR_REVISION`.
- **Verification:** Header, README, provider profile and all pin consumers agree on 16/6; focused oracles pass.

### Stale hash inventory

- **Found during:** Task 2 regeneration.
- **Issue:** `tests/runner/hashes.txt` had not been regenerated since Plan 32-03, so it still recorded format 5 and the pre-silence state sizes.
- **Fix:** Regenerated from the exact checkout and explained every changed row above. No frame or audio row changed.

## Issues Encountered

- The 32-07 summary stated the generated inventory differed only in the `state_format` row. The exact-source diff shows the state sizes also grew by one byte and every state hash changed, which the serialized `dmc.silence` field explains. The regenerated file is the authoritative result.

## Verification

- Task 1: `cmake --preset dev && cmake --build --preset dev --target core.api` — passed.
- Task 2 build: `cmake --preset ci && cmake --build --preset ci` — passed.
- Pin-consumer set (`core.api`, `vectors.api_policy`, `state.format_pin`, `phase21.hosted_evidence.controls`, `provider.receipt.controls`, `provider.profile`, `provider.profile.controls`, `runner.write_hashes`, `runner.write_hashes.content`): **9/9 passed in 30.32 s**.
- Focused correction oracles (`core.state`, `core.apu`, `bus.unit`, `header.c`, `header.cxx`, `core.state_reject`, `core.state_fork.stress`, `core.state_runahead`): **8/8 passed in 23.91 s**.
- Source identity at the GREEN runs: `e74e967` on `phase/31-v12-closeout`.

## Threat Flags

None. The change is compatibility metadata, prose and test pins; it adds no network endpoint, auth path, file access pattern or trust-boundary schema, and changes no emulated behavior.

## Known Stubs

None. No placeholder data, skipped tests or unrun verification remains in the changed paths.

## Cleanup

- No task-owned build or test processes remain.
- `STATE.md` and `ROADMAP.md` were intentionally not modified (sequential dispatch instruction).
- `build/ci` and `build/dev` are ignored build outputs.

## Next Phase Readiness

- The final identity is ABI 1 / behaviour revision 16 / state format 6, and every owned pin consumer agrees.
- The four correction plans' real-scheduler oracles still pass on the final checkout.
- Plan 32-12 can run the full local workflow and AccuracyCoin campaign on this identity.

## Self-Check: PASSED

- Task 1 commit `d01676c` contains README.md, include/nesturbator.h, docs/provider-ntsc.json, docs/provider-ntsc.md and docs/nrom-gameplay.md.
- Task 2 commit `e74e967` contains tests/runner/hashes.txt and the five pin consumers.
- All 9 selected pin consumers and all 8 focused oracles pass on `e74e967`.
- No STATE.md or ROADMAP.md edit was made.
