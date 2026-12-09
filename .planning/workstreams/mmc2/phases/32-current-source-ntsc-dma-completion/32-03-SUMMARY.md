---
phase: 32-current-source-ntsc-dma-completion
plan: "03"
subsystem: core
tags: [nes, dma, dmc, bus-conflict, split-decode, provider, compatibility]

# Dependency graph
requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "02"
    provides: "The cycle-stepped DMC/OAM arbiter, the normal DMC halt path and the one-shot abort countdown on the current source."
provides:
  - "DMC sample fetches use the split register decode: fetch A4-A0 with the parked CPU's A15-A5, so a fetch ending $15-$17 hits $4015-$4017 while the CPU is parked in $4000-$401F."
  - "Owned bus.unit controls for the fetched byte, $4015 status/IRQ side effect, one controller clock, and internal/external open-bus behavior inside and outside the register window."
  - "Provider profile, provider guide, NROM gameplay guide and deterministic state pins agree with ABI 1, behavior revision 13 and state format 5."
affects: [32-04, 32-05, 32-06]

# Actuals (#2632) - chars/4 over the realized diff, not a harness token count.
actuals:
  tokens: 7479
  tasks: 2
  commits: 2
  plan_head_before: a5e4cd7
  plan_head_after: f2a95e1

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "One DMC memory get: the fetched byte comes from the external bus; register select is the parked CPU's A15-A5 with the fetch address's A4-A0."
    - "A $4015 conflict clears the frame IRQ without driving the external bus; $4016/$4017 reuse the ordinary controller read and merge the fetched byte's D5-D7 into the open bus."

key-files:
  created: []
  modified:
    - src/bus.c
    - tests/cpu/test_bus.c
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
  - "The DMC sample buffer keeps the external fetched byte, not the register value. AccuracyCoin's bus-conflict test explicitly cannot observe the APU shift-register input, so the external-byte reader model is retained."
  - "No new serialized state was needed. The split decode uses the existing parked address, open-bus latch and controller shift; the internal $4015 status read is consumed for its side effect only."
  - "Reading $4015 does not drive the external bus, so its open bus keeps the fetched byte. $4016/$4017 reuse bus_read_data once and then override D5-D7, rejecting duplicate controller-clock models."
  - "NESTURBATOR_BEHAVIOUR_REVISION moves 12 -> 13 because the conflict side effects change emulated output. State format stays 5 because no serialized field, order or meaning changed (D-04)."
  - "All revision/format pin consumers move to the final identities: ABI 1, behavior revision 13, state format 5. Unrelated hashes were not repinned."

patterns-established:
  - "DMC register conflicts are CPU-visible bus effects, not sample-buffer rewrites: the fetched byte and the register side effect are independent."
  - "The split decode is local to the standalone dmc_dma get; the 32-01 OAM-overlap arbiter and its three named DMA guards are unchanged."

requirements-completed: [DMA-05, DMA-06, DMA-07, DMA-08, DOC-01]

# Coverage metadata (#1602)
coverage:
  - id: D1
    description: "DMC sample fetches use the split register decode with independent fetched-byte, status/IRQ, controller-clock and open-bus controls inside and outside $4000-$401F."
    requirement: "DMA-05"
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^(bus[.]unit|core[.]apu|core[.]state)$"
        status: pass
    human_judgment: false
  - id: D2
    description: "Provider profile, provider guide and NROM gameplay guide agree with the actual header identity; deterministic state pins are regenerated from exact source output."
    requirement: "DOC-01"
    verification:
      - kind: integration
        ref: "ctest --preset ci -R ^(provider[.]profile([.]controls)?|runner[.]write_hashes([.]content)?)$"
        status: pass
    human_judgment: false
  - id: D3
    description: "Mechanical revision/format pin consumers pass at the final identities (core.api, vector API policy, state format pin, Phase 21 controls, provider receipt controls)."
    verification:
      - kind: integration
        ref: "ctest --preset dev -R ^(core[.]api|vectors[.]api_policy|state[.]format_pin|phase21[.]hosted_evidence[.]controls)$"
        status: pass
      - kind: integration
        ref: "ctest --preset dev -R ^provider[.]receipt[.]controls$"
        status: pass
    human_judgment: false

# Metrics
duration: 45min
completed: 2026-12-08
status: complete
---

# Phase 32 Plan 03: Current-source NTSC DMA completion - bus conflicts and compatibility Summary

**DMC sample fetches now use the documented split register decode, so a fetch ending `$15`-`$17` hits `$4015`-`$4017` while the CPU is parked in `$4000`-`$401F`, with independent bus.unit controls and provider metadata repinned to ABI 1, behavior revision 13 and state format 5.**

## Performance

- **Duration:** 45 min
- **Tasks:** 2 of 2 complete
- **Files modified:** 13 (4 in Task 1, 9 in Task 2)
- **Commits:** 2 (measured `git rev-list --count a5e4cd7..HEAD`)

## Accomplishments

- **Task 1 (split decode):** `dmc_dma` now computes the register-select address as `(parked_read & 0xFFE0) | (dmc->address & 0x001F)`. A fetch ending `$15`/`$16`/`$17` while the CPU is parked in `$4000`-`$401F` reaches `$4015`/`$4016`/`$4017`. `$4015` clears the frame IRQ without driving the external bus; `$4016`/`$4017` clock exactly one controller through the ordinary read path and merge the fetched byte's D5-D7 into the open bus. The sample buffer keeps the external fetched byte.
- **Task 1 (tests):** `bus.unit` gains a standalone DMC request helper and independent controls for the fetched byte, frame-IRQ clear, controller shifts, and internal/external open bus both inside and outside the register window. The RED run failed on the old mapper-only fetch (no status clear, no controller clock, wrong open bus); the GREEN run passes.
- **Task 2 (compatibility):** Provider JSON, provider guide and NROM gameplay guide now state ABI 1, behavior revision 13 and state format 5. The gameplay guide digest moved with its bytes. Mechanical revision/format consumers were repinned to the same identities. `runner/hashes.txt` was regenerated from exact output.
- **Audit:** `docs/releases.md` was read and left unchanged; its revision 9 / state format 3 references are historical D-44/D-42 records, not the current identity.

## Task Commits

1. **Task 1: apply the DMC sample-fetch split register decode** - `c72e9a0` (fix)
2. **Task 2: align provider guidance and compatibility pins** - `f2a95e1` (docs)

## Files Created/Modified

- `src/bus.c` - split register select on the DMC memory get; `$4015` external-bus preservation and `$4016`/`$4017` conflict composition.
- `tests/cpu/test_bus.c` - `set_fetch_bytes`, `arm_fetch`, `test_dmc_fetch_split_decode` with inside/outside controls and wrong-model rejection.
- `README.md` - behavior revision 13 and the conflict rule beside the DMC timing prose; current profile line.
- `include/nesturbator.h` - revision 13 documentation and macro; state format remains 5.
- `docs/provider-ntsc.json` - compatibility 13/5 and the new gameplay guide digest.
- `docs/provider-ntsc.md` - compatibility 13/5.
- `docs/nrom-gameplay.md` - compatibility 13/5.
- `tests/runner/hashes.txt` - state sizes and hashes regenerated; `state_format 5`.
- `tests/core/test_api.c` - revision pin 10 -> 13.
- `tests/cmake/vector_api_policy.cmake` - normalized public-declaration SHA for revision 13.
- `tests/cmake/provider_profile.cmake` - synthetic runtime fixture 10/4 -> 13/5.
- `tests/cmake/phase21_hosted_evidence_controls.cmake` - expected revision 10 -> 13.
- `tests/cmake/provider_receipt.cmake` - synthetic positive fixtures and expected triples 17/6 -> 13/5.

## Decisions Made

- The fetched byte and the register side effect are independent: the sample buffer keeps the external byte, while the CPU-visible open bus and register state reflect the conflict. This follows the pinned AccuracyCoin test comment, which explicitly cannot check the APU shift-register input.
- No new serialized field was required. The split decode reuses the parked address, the existing open-bus latch, and the ordinary controller read, so state format stays 5.
- `$4015` does not update the external bus; `$4016`/`$4017` reuse `bus_read_data` once and then override D5-D7, which also rejects a duplicate controller-clock model.
- Behavior revision 12 -> 13 follows D-04 because the conflict changes emulated output. ABI stays 1.

## Deviations from Plan

### Authorized compatibility-pin updates outside the declared task sets

The 32-01/32-02 bumps left several owned revision/format consumers red, and Task 1 added one more revision step. These files are not in the plan's declared lists but are mechanical pinning consequences, authorized by the orchestrator:

1. **`tests/core/test_api.c`** - revision pin 10 -> 13. `core.api` now passes.
2. **`tests/cmake/vector_api_policy.cmake`** - normalized public-declaration SHA refreshed after the header comment and `NESTURBATOR_BEHAVIOUR_REVISION` change. `vectors.api_policy` passes.
3. **`tests/cmake/provider_profile.cmake`** - synthetic runtime fixture 10/4 -> 13/5. `provider.profile.controls` passes; negative controls still use wrong values.
4. **`tests/cmake/phase21_hosted_evidence_controls.cmake`** - expected revision 10 -> 13. `phase21.hosted_evidence.controls` passes.
5. **`tests/cmake/provider_receipt.cmake`** - synthetic positive fixture and its expected triples 17/6 -> 13/5. `provider.receipt.controls` passes.

No unrelated hash was repinned.

### D-04 identities

- Behavior revision 12 -> 13 (the conflict changes emulated output). ABI stays 1.
- State format stays 5 (no serialized bytes or meanings changed).

### `runner/hashes.txt` change explanation

The 32-02 summary expected only the `state_format` row to change. The exact generated output shows every `state/*/size` row grew by one byte and every `state/*` frame 0/60 hash changed:

- The `+1` byte is the DMC `abort_delay` countdown added by 32-02.
- The frame 0/60 hashes cover the whole serialized state, including the header's format and behavior revision; format 4 -> 5 (32-02) and revision 12 -> 13 (this plan) change every hash.
- No `dabg`, `nesrunner`, `nesteroids`, `rhde` or `holymapperel` frame/audio hash changed, so these fixtures' emulated output is unchanged.

## Issues Encountered

- The first `provider.receipt.controls` run still expected the old 17/6 triples in its positive fixtures after the profile moved to 13/5. Updated all 13 `1 17 6` expected triples to `1 13 5`; the control then passed.
- No emulation expectation changed outside the DMC conflict path.

## Threat Flags

None. The change is internal bus decode and compatibility metadata; it adds no network endpoint, auth path, file access pattern or trust-boundary schema.

## Known Stubs

None. No placeholder data, skipped tests or unrun verification remains in the changed paths.

## Next Phase Readiness

- Task 1 and Task 2 are complete on `phase/31-v12-closeout` at `f2a95e1`.
- The focused split-decode, provider/hash and revision/format pin checks are green. Full AccuracyCoin qualification remains Plan 32-05; hosted six-platform hash equality, sanitizer/integer-only and performance gates remain Plan 32-06.
- No task-owned processes or scratch artifacts remain. The only untracked path is the pre-existing `.planning/sessions/` directory, which was not committed.

## Self-Check: PASSED

- `src/bus.c`, `tests/cpu/test_bus.c`, `README.md` and `include/nesturbator.h` committed in `c72e9a0`.
- Provider docs, `tests/runner/hashes.txt` and the five pin consumers committed in `f2a95e1`.
- `bus.unit`, `core.apu`, `core.state`, `provider.profile`, `provider.profile.controls`, `runner.write_hashes`, `runner.write_hashes.content`, `core.api`, `vectors.api_policy`, `state.format_pin`, `phase21.hosted_evidence.controls`, `provider.receipt.controls`, `header.c`, `header.cxx` and `core.state_reject` all pass on the exact checkout.
