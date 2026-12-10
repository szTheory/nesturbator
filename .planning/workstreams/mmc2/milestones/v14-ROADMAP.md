# Roadmap: nesturbator

## Milestones

- ✅ **v14 Bounded OAM evaluation accuracy** — Phase 33 shipped 2026-12-10 in v0.1.22; all three named OAM rows pass at the unchanged AccuracyCoin pin, every protected PASS and determinism gate holds, and the exact candidate and release are verified.
- ✅ **v13 Complete NTSC DMA accuracy** — Phase 32 shipped 2026-12-09 in v0.1.21; all five selected DMA behaviors pass with deterministic save/load and exact-candidate qualification. See the [v13 archive](milestones/v13-ROADMAP.md), [requirements](milestones/v13-REQUIREMENTS.md), [audit](milestones/v13-MILESTONE-AUDIT.md), and [phase evidence](milestones/v13-phases/32-current-source-ntsc-dma-completion/).
- ✅ **v12 Version-bound NTSC provider handoff** — Phase 31 published immutable v0.1.20 with its release-bound provider receipt. Closed under an owner-accepted DELIVERY-01 override; the raw phase verification remains `human_needed` and DELIVERY-01 remains partial. See the [v12 archive](milestones/v12-ROADMAP.md), [requirements](milestones/v12-REQUIREMENTS.md), [audit](milestones/v12-MILESTONE-AUDIT.md), and [phase evidence](milestones/v12-phases/31-ntsc-provider-release-and-receipt/).
- ✅ **v11 MMC2 mainline compatibility port** — Phase 30 shipped in v0.1.14; see [v11 archive](milestones/v11-ROADMAP.md) and [audit](milestones/v11-MILESTONE-AUDIT.md).
- ✅ **v10 Bounded MMC2 mapper 9** — Phase 29 delivered; see [v10 roadmap](milestones/v10-ROADMAP.md) and [handoff](V10-HANDOFF.md).

## Phases

- [x] **Phase 33: Bounded OAM evaluation accuracy** - Pass `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address` at the unchanged AccuracyCoin pin while every protected PASS, deterministic output and qualification gate stays intact. **Complete: v0.1.22.**

## Phase Details

### Phase 33: Bounded OAM evaluation accuracy

**Goal**: Hosts and players get console-accurate OAM evaluation: the three named AccuracyCoin rows pass at the unchanged pin without losing any protected PASS, changing ABI 1, or weakening determinism, save/load or the release qualification path.
**Depends on**: Nothing (first phase of v14; continues from v13 Phase 32)
**Requirements**: OAM-01, OAM-02, OAM-03, OAM-04, OAM-05, OAM-06, TUNE-12, DOC-02, QUAL-02
**Success Criteria** (what must be TRUE):
  1. At the unchanged AccuracyCoin pin and campaign input procedure, a complete current-source campaign passes `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address`, records its exact source identity and classifies every scored row.
  2. Each distinct corrected behavior is backed by source-backed cycle-level evidence and an owned wrong-model control that fails when the correction is removed, with hardware behavior, AccuracyCoin expectation and observed core behavior recorded separately and no common cause claimed without evidence.
  3. All previously protected AccuracyCoin PASS keys — including `DMA + $4015 Read`, `Misaligned OAM DMA`, `INC $4014`, `Sprite 0 Hit behavior` and `Arbitrary Sprite zero` — still pass at the same pin; six-platform frame/audio determinism and the existing performance limit stay intact, and any intentional hash change is limited to the necessary state/behavior change, explained and re-pinned.
  4. Save/load during affected in-flight OAM evaluation state resumes deterministically; ABI 1 is retained, behavior revision and state format are derived from the revalidated source baseline, and incompatible earlier states are still refused under the existing no-converter policy.
  5. The exact reviewed candidate passes the source-bound `cmake --workflow --preset ci` workflow and package checks within the 30-minute ceiling and stricter configured caps; required hosted candidate, resulting-main and release checks bind to the reviewed source/package identities and pass before the normal release path proceeds; the bounded CI/documentation review records measured job/step timings and critical path, landing only evidence-backed safe changes, and README/public-header/release guidance matches the resulting behavior and compatibility identity.

**Plans**: 6/6 plans executed
- [x] 33-01-PLAN.md
- [x] 33-02-PLAN.md
- [x] 33-03-PLAN.md
- [x] 33-04-PLAN.md
- [x] 33-05-PLAN.md
- [x] 33-06-PLAN.md

Plan notes:
- Run `$gsd-discuss-phase 33` before planning. In that step, revalidate live `main` and the current saved-state layout/version; do not inherit earlier candidates' revision or passing results.
- Use only the pinned MIT AccuracyCoin ROM and owned fixtures under the repository's provenance rules. Do not move the pin, campaign input/run rules, historical scoreboard/report or fixture provenance, and do not add protected fixture bytes or unlicensed/unmanifested ROMs.
- Keep the correction bounded to the three named rows. No public API/ABI change, new dependency, CI lane, general PPU/OAM pipeline rewrite or broad optimization.
- Pair HWP.18's decap-based OAM counter analysis (source evidence, not a hardware measurement) with AccuracyCoin expectations and owned wrong-model fixtures.
- Preserve every historical stop: do not restart terminal CI, campaign, profiling or recovery attempts.
- After v14, the PPU rendering reads cluster is the preferred next accuracy scope before the CPU bus cluster; RM-015 stays conditional on native-vs-host triage.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 33. Bounded OAM evaluation accuracy | 5/6 | In Progress | - |

## Archived milestones

<details>
<summary>✅ v13 Complete NTSC DMA accuracy (Phase 32) — SHIPPED 2026-12-09</summary>

Phase 32: Current-source NTSC DMA completion — 12/12 plans; released in v0.1.21. Archive: [roadmap](milestones/v13-ROADMAP.md), [requirements](milestones/v13-REQUIREMENTS.md), [audit](milestones/v13-MILESTONE-AUDIT.md), [phase evidence](milestones/v13-phases/32-current-source-ntsc-dma-completion/).

</details>

<details>
<summary>✅ v12 Version-bound NTSC provider handoff — completed 2026-12-07</summary>

Phase 31: NTSC provider release and receipt — v0.1.20 receipt and release verified. DELIVERY-01 is partial under the recorded closeout override. Archive: [roadmap](milestones/v12-ROADMAP.md), [requirements](milestones/v12-REQUIREMENTS.md), [audit](milestones/v12-MILESTONE-AUDIT.md).

</details>

<details>
<summary>✅ v11 MMC2 mainline compatibility port — completed 2026-11-19</summary>

Phase 30: MMC2 mainline compatibility and delivery — released in v0.1.14. Archive: [roadmap](milestones/v11-ROADMAP.md), [audit](milestones/v11-MILESTONE-AUDIT.md).

</details>

<details>
<summary>✅ v10 Bounded MMC2 mapper 9 — completed 2026-11-19</summary>

Phase 29: Bounded MMC2 mapper 9 profile. Archive: [roadmap](milestones/v10-ROADMAP.md), [handoff](V10-HANDOFF.md).

</details>
