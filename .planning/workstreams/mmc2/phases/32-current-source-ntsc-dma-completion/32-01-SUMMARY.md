---
phase: 32-current-source-ntsc-dma-completion
plan: "01"
subsystem: core
tags: [nes, dma, dmc, oam, apu, bus]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    provides: "The execution contract (D-01 through D-07), pinned hardware reference (NES-HARDWARE-CPU-APU.md 2.2), and approved scope."
provides:
  - "Revalidated DMA Landing on Write with a strengthened owned cycle oracle through the real load/reload request paths."
  - "Corrected DMC DMA during OAM DMA: a DMC memory get takes an OAM get slot and OAM aligns on the next put, costing +2 in the interior and +1/+3 at the end while preserving all 256 OAM bytes in order."
affects: [32-02, 32-03, 32-05]

# Actuals (#2632) — chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 8117
  tasks: 2
  commits: 3
  plan_head_before: f9b76f3
  plan_head_after: c5a1a0e

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Cycle-stepped DMA arbitration: one cycle() per iteration, loop-local DMC states, the global APU get/put phase decides halt and get slots."

key-files:
  created: []
  modified:
    - src/bus.c
    - tests/cpu/test_bus.c
    - tests/core/test_apu.c
    - tests/state_test.h
    - README.md
    - include/nesturbator.h

key-decisions:
  - "DMA Landing on Write is already correct in the current source (the `dma_halt_phase` retry toggle); Task 1 revalidated it through the real load/reload paths and strengthened the oracle, with no behaviour-revision bump for that task alone."
  - "DMC DMA during OAM DMA now runs as a cycle-stepped arbiter: halt, dummy and alignment no-ops overlap OAM's own bus cycles; only the DMC memory get takes a slot; OAM idles the following put to realign. Interior overlap costs +2, a terminal overlap costs +1 or +3."
  - "The owned stress fixture's gap constant moved from ST_STRESS_G=9 to 3 so the corrected timing still reaches pending OAM on both NROM and MMC3 while preserving pending DMC and IRQ polls."
  - "Emulated output changes, so NESTURBATOR_BEHAVIOUR_REVISION moves 10 -> 11 (D-04). The state format stays 4 because no serialized bytes or meanings changed."

patterns-established:
  - "OAM DMA arbitration is loop-local and not serialized; idle/no-op cycles repeat the parked CPU read, never the OAM source."

requirements-completed: [DMA-05, DMA-06, DMA-07, DMA-08, DOC-01]

# Coverage metadata (#1602)
coverage:
  - id: D1
    description: "DMA Landing on Write revalidated through the real DMC request paths, with independent cycle oracles and wrong-model rejection."
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]apu$"
        status: pass
    human_judgment: false
  - id: D2
    description: "DMC DMA + OAM DMA overlap: interior +2 (load and reload), terminal +1 and +3, 256 OAM bytes preserved in order, and wrong-model rejection."
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^bus[.]unit$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^core[.]state_fork[.]stress$"
        status: pass
    human_judgment: false

# Metrics
duration: 121min
completed: 2026-12-08
status: complete
---

# Phase 32 Plan 01: Current-source NTSC DMA completion — write-landing and OAM overlap Summary

**Revalidated the DMC write-landing retry path and corrected DMC DMA during OAM DMA so the overlap costs two cycles in the interior and one or three at the end while every OAM byte still transfers once and in order.**

## Performance

- **Duration:** 121 min (96 min Task 1 + 25 min Task 2 continuation)
- **Tasks:** 2 of 2 complete
- **Files modified:** 6 (src/bus.c, tests/cpu/test_bus.c, tests/core/test_apu.c, tests/state_test.h, README.md, include/nesturbator.h)

## Accomplishments

- **Task 1 (tracer, complete):** Traced the current `nesturbator__bus_write` → `dmc_dma` request retry through the real load (`$4015` bus write) and reload (output-unit) paths for one, two and three consecutive writes across both GET/PUT halt phases. The existing `dma_halt_phase ^= 1u` retry produces the independently expected cycle counts and rejects an early halt, a delayed same-phase retry and a duplicate fetch. No production change was needed; `core.apu` gained a real-request-path oracle and the README wording was tightened.
- **Task 2 (auto, complete):** Replaced the per-byte `bus_read_cycle` loop in `oam_dma` with a single cycle-stepped arbiter. The DMC halt, dummy and alignment no-ops overlap OAM's own bus cycles; the DMC memory get takes a get slot and OAM idles the following put to realign. The transfer keeps the baseline 513/514-cycle OAM stall and preserves all 256 OAM bytes in order. `bus.unit` now has independent cycle oracles for the baseline, interior load/reload, and terminal overlaps, plus content-order and wrong-model rejection.
- The previously blocked Task 2 is resolved by the corrected arbitration plus the authorized stress-fixture retune.

## Task Commits

1. **Task 1: revalidate DMA landing-on-write through real request paths** — `41f6c96` (test)
2. **Task 1 summary** — `8d36659` (docs)
3. **Task 2: correct DMC DMA during OAM DMA arbitration** — `c5a1a0e` (fix)

## Files Created/Modified

- `src/bus.c` — new `oam_bus_read`, `oam_bus_put`, `oam_dmc_get` helpers and the loop-local OAM/DMC arbiter in `oam_dma`; `dmc_dma` and `bus_read_cycle` are unchanged for the normal CPU read path.
- `tests/cpu/test_bus.c` — NROM harness with a $C040 sample byte; output-unit scheduling helper; baseline 514-cycle oracle; interior load/reload +2; terminal last-get-load +1, second-to-last-put +1, last-put +3; 256-byte ordered content check; DMC fetch/address checks.
- `tests/core/test_apu.c` — Task 1 real load/reload request-path oracle (from `41f6c96`).
- `tests/state_test.h` — authorized deviation: `ST_STRESS_G` retuned from 9 to 3 with the timing rationale.
- `README.md` — behaviour revision 11, the DMC-during-OAM overlap rule in both the DMC and OAM paragraphs, and the state/revision profile lines.
- `include/nesturbator.h` — revision 11 comment and macro.

## Verification

Commands run from the phase worktree root on the exact checkout:

| Command | Result |
|---|---|
| `cmake --preset dev` | configure pass |
| `cmake --build --preset dev --target bus.unit core.apu core.state_fork ppu.sprites core.state_runahead` | build pass |
| `ctest --preset dev -R '^(bus[.]unit\|core[.]apu)$' --output-on-failure` | 2/2 pass (bus.unit 0.01 s, core.apu 0.03 s) |
| `ctest --preset dev -R '^core[.]state_fork[.]stress$' --output-on-failure` | pass, 84.12 s |
| `ctest --preset dev -R '(sprites\|state_runahead)' --output-on-failure` | 2/2 pass (ppu.sprites 0.01 s, core.state_runahead 66.43 s) |
| `ctest --preset dev -R '^core[.]state_fork[.]' -E 'stress'` | 10/10 pass, 51.63 s |
| `ctest --preset dev -R '^runner[.]write_hashes'` | 2/2 pass, 29.79 s; no runner hash changes |

Full-stress straddle evidence (91 boundaries per board):

```
straddle stress-nrom: oam_dma_pending 2 (first 46), dmc.dma_pending 4 (first 28), poll_latch 27 (first 1) of 91 boundaries
straddle stress-mmc3: oam_dma_pending 2 (first 34), dmc.dma_pending 5 (first 17), poll_latch 16 (first 1) of 91 boundaries
```

Overlap oracles in `bus.unit` (each read call includes the transfer plus the resumed CPU read):

| Scenario | Cycles | Delta |
|---|---|---|
| Baseline, no DMC request | 514 | 0 |
| Interior load, halt on OAM GET 101 | 516 | +2 |
| Interior reload, halt on OAM PUT 102 | 516 | +2 |
| Terminal load, halt on last OAM GET 511 | 515 | +1 |
| Terminal reload, halt on second-to-last PUT 510 | 515 | +1 |
| Terminal reload, halt on last PUT 512 | 517 | +3 |

Each scenario also checks that `ppu.oam[i]` equals the unique source byte `i*7+3` in order, `ppu.oam_addr` wraps to 0, and the DMC sample is fetched once from `$C040` (address becomes `$C041`, `remaining` 0, `dma_pending` 0). The old independent-steal model would cost +3 on a GET halt and +4 on a PUT halt, so the +2 oracle rejects it.

## Deviations from Plan

### Authorized deviation

**1. Retuned the owned stress fixture gap (`tests/state_test.h`)**
- **Found during:** Task 2 verification.
- **Issue:** The corrected +2 DMC-during-OAM timing moved the stress program's `$4014` write off the frame-boundary straddle, so `core.state_fork.stress` reported `g_seen.oam == 0` for NROM.
- **Fix:** `ST_STRESS_G` 9 → 3. A short-mode sweep confirmed G=3 reaches pending OAM on both boards while preserving pending DMC and IRQ polls; the full run reports oam=2 on both.
- **Scope:** Owned C test program only; no protected ROM, baseline, scoreboard, migration mapping or manifest bytes were touched (D-05). This retune was authorized by the orchestrator and two independent reviewers.

### D-04 behaviour revision

- `NESTURBATOR_BEHAVIOUR_REVISION` 10 → 11 because the DMC-during-OAM timing changes emulated output. The state format stays 4: no serialized field, order or meaning changed. README and the public header describe revision 11.

## Issues Encountered

The prior Task 2 blocker is resolved. Section 2.2's "inside OAM DMA it costs 2, or 1 or 3 at the end" is implemented as the cycle-stepped arbiter above, with the stress fixture retuned to keep the protected straddle coverage.

## Forward dependencies (Plan 32-03 and later)

The revision bump intentionally leaves these revision-pin expectations for the plan that owns compatibility-facing documentation; they were not edited here:

- `tests/core/test_api.c:96` still expects behaviour revision 10 → `core.api` fails until repinned.
- `tests/cmake/vector_api_policy.cmake` public-declaration SHA → `vectors.api_policy` fails until refreshed.
- `tests/cmake/provider_profile.cmake` fixtures expect 10 → `provider.profile` and `provider.profile.controls` fail until updated.
- `tests/cmake/phase21_hosted_evidence_controls.cmake` expects 10 → `phase21.hosted_evidence.controls` fails until updated.
- `docs/provider-ntsc.json`, `docs/provider-ntsc.md` and `docs/nrom-gameplay.md` still state revision 10.
- `tests/runner/hashes.txt` is unchanged and needs no repin from this change: `runner.write_hashes` and `runner.write_hashes.content` pass on the exact checkout.

## Known Stubs

None. No placeholder data, skipped tests or unrun verification remains in the changed paths.

## Threat Flags

None. The change is internal DMA cycle arbitration; it adds no network endpoint, auth path, file access pattern or trust-boundary schema.

## Next Phase Readiness

- Task 1 and Task 2 are complete on `phase/31-v12-closeout` at `c5a1a0e`.
- The focused Task 2 checks are green; full qualification remains Plan 32-05, and the compatibility/revision pins above remain Plan 32-03.
- No task-owned processes or scratch artifacts remain; the only untracked path is the pre-existing `.planning/sessions/` directory, which was not committed.

## Self-Check: PASSED

- `src/bus.c`, `tests/cpu/test_bus.c`, `tests/state_test.h`, `README.md`, `include/nesturbator.h` modified and committed in `c5a1a0e`.
- `tests/core/test_apu.c` committed in `41f6c96`.
- `bus.unit`, `core.apu`, `core.state_fork.stress`, `ppu.sprites` and `core.state_runahead` all pass on the exact checkout.
