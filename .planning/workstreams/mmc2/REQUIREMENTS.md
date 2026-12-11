# Requirements: nesturbator

**Milestone:** v15 — Compatibility blockers and test productivity
**Defined:** 2026-12-10 (revised after the Steam Deck handoff)
**Workstream:** `mmc2`
**Core Value:** Console behavior is reproduced identically across platforms by a small MIT-licensed C core.

## Context

v14 shipped immutable v0.1.22 at source `bc93e10` with ABI 1, behaviour
revision 17 and state format 7. The current mainline is **NTSC-only**: the v8
PAL work was an unreleased branch, and the v11 MMC2 port explicitly refused
PAL/dual-region headers and did not import the region API.

The 2026-12-10 Steam Deck handoff identified two cartridge blockers, two
player-visible rendering issues with Mesen 0.9.9 comparisons, and a
testing-productivity gap:

- **StarTropics (Europe)**: MMC6 board; registration names vanish in the same
  session. The iNES 1 mapper 4 image is treated as MMC3, and the `$A001` RAM
  protect interpretation disables the MMC6 RAM.
- **Punch-Out!! (Europe)**: iNES 1 mapper 9 is refused by design; a NES 2.0
  NTSC header over the same payload boots. The owner wants the original ROM to
  load.
- **Shatterhand (USA)**: a horizontal seam drifts down when moving; Mesen is
  stable. The game is MMC3 NTSC, so this is a strong PPU rendering/split
  candidate.
- **R.C. Pro-Am II (Europe)**: the track jumps and strips flicker, and the
  Model Shop has a moving color break; Mesen is stable, but the comparison is
  not fully controlled (PAL timing, border presentation).
- **Game Genie**: `retro_cheat_reset`/`retro_cheat_set` are empty stubs. Faster
  scene access is the top testing-productivity request.

The AccuracyCoin PPU rendering rows and the self-proving performance gate move
to Future Requirements. They remain supporting evidence for the Shatterhand
work, not standalone acceptance targets.

## v1 Requirements

Requirements for the committed v15 scope. Each maps to Phase 34.

### Cartridge compatibility

- [x] **CART-01**: StarTropics (Europe) in-session registration names persist through the registration flow. The iNES 1 mapper 4 RAM protect behavior is corrected, or MMC6's 1 KiB RAM and protect register are implemented, so MMC6 writes/reads at `$7000-$73FF` survive the session.
- [x] **CART-02**: StarTropics battery-backed names persist across a clean exit and relaunch, verified separately from the in-session fix.
- [x] **CART-03**: The original Punch-Out!! (Europe) iNES 1 mapper 9 image loads and boots with the narrow 128 KiB PRG / 128 KiB CHR, no-trainer profile. Header acceptance is separate from region support; PAL remains out of scope.
- [x] **CART-04**: Each cartridge behavior has an owned regression test (a synthetic MMC6-like image and a legacy iNES mapper 9 image) and a documented support boundary. No commercial ROM bytes, saves or captures are committed.

### Test productivity

- [x] **CHEAT-01**: Game Genie codes are accepted through RetroArch's libretro cheat callbacks, applied to the intended ROM revision, and a known code is verified end to end: the enabled effect is observable, and disabling it restores ordinary behavior. Checkpoints are labeled by ROM revision and core build.
- [x] **CHEAT-02**: Cheat support is bounded. It requires no public API/ABI change, or any API change is explicitly scoped; unsupported code formats are refused with a clear reason.

### Rendering blockers

- [x] **RENDER-01**: Shatterhand Stage 1's drifting horizontal seam is reproduced in an owned or native fixture and either fixed or classified with evidence. The Mesen reference is the comparison; the AccuracyCoin PPU rendering rows are supporting evidence, not the only target.
- [x] **RENDER-02**: R.C. Pro-Am II (Europe) race/shop artifacts are triaged against a PAL-capable reference and a native-frame/core-timing comparison. The result either fixes the core or records a bounded PAL/timing decision; do not claim a PPU fix without isolating PAL from host presentation.

### Qualification, documentation and CI

- [x] **QUAL-04**: The exact reviewed candidate passes the source-bound `cmake --workflow --preset ci` workflow and package checks within the 30-minute ceiling and stricter configured caps; the new cartridge, cheat and rendering tests pass; required hosted candidate, resulting-main and release checks bind to the reviewed identities before the normal release path proceeds.
- [x] **DOC-04**: README, public-header comments and the libretro `.info` claims match the resulting support boundary (MMC6, legacy iNES MMC2, Game Genie, NTSC-only region).
- [x] **TUNE-14**: Required local and hosted CI job/step timings are measured and the critical path recorded. A timing change lands only with before/after evidence that preserves every required job, test, acceptance gate and configured cap.

## Future Requirements

- The AccuracyCoin PPU rendering rows (`$2007 Stress Test`, `Stale BG Shift Registers`, `ALE + Read`) remain supporting evidence for RENDER-01; committing them as standalone score targets moves to a later accuracy milestone.
- The self-proving performance gate (seeded regression, no-op twin, per-ROM frame/digest pins) moves to a later milestone.
- PAL region support is not in the current mainline; a PAL regional milestone is a separate owner decision.
- The remaining visual probes (Jurassic Park, Rad Racer, Little Nemo, Crystalis, Metal Storm) and the Journey to Silius audio gap are follow-up probes.
- The CPU bus cluster remains the next accuracy candidate after the rendering blockers.

## Out of Scope

| Feature | Reason |
|---------|--------|
| PAL/Dendy support in v15 | The current core is NTSC-only; PAL is a separate regional scope. |
| Broad commercial-title compatibility or a title-compatibility claim | v15 fixes named blockers and tests; it does not claim a compatibility percentage. |
| Public API/ABI changes beyond what cheat support strictly requires | Prefer adapter-level cheat handling; any API change needs its own decision. |
| New dependencies, CI lanes, or broad optimization | No demonstrated need; keep the scope bounded. |
| Commercial ROM bytes, saves or captures in Git | Use synthetic fixtures; keep private evidence local and ignored. |
| Restarting terminal historical CI, campaign, profiling or recovery attempts | Those stops remain in force. |

## Traceability

Which phases cover which requirements. Phase 34 is the single v15 phase.

| Requirement | Phase | Status |
|-------------|-------|--------|
| CART-01 | Phase 34 | Complete |
| CART-02 | Phase 34 | Complete |
| CART-03 | Phase 34 | Complete |
| CART-04 | Phase 34 | Complete |
| CHEAT-01 | Phase 34 | Complete |
| CHEAT-02 | Phase 34 | Complete |
| RENDER-01 | Phase 34 | Complete |
| RENDER-02 | Phase 34 | Complete |
| QUAL-04 | Phase 34 | Complete |
| DOC-04 | Phase 34 | Complete |
| TUNE-14 | Phase 34 | Complete |

**Coverage:**
- v1 requirements: 11 total
- Mapped to phases: 11
- Unmapped: 0 ✓

---
*Requirements defined: 2026-12-10*
*Last updated: 2026-12-10 after the Steam Deck handoff revision*
