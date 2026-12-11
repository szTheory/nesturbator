# Roadmap: nesturbator

## Milestones

- 🚧 **v15 Compatibility blockers and test productivity** — Phase 34 complete and shipped in v0.1.23 (8/8 plans); fix the StarTropics MMC6 in-session RAM loss, accept the legacy iNES MMC2 Punch-Out!! profile, add Game Genie/libretro cheat support, and triage or fix the Shatterhand and R.C. Pro-Am II rendering issues, with exact-candidate release. Milestone closeout pending. See [requirements](REQUIREMENTS.md).
- ✅ **v14 Bounded OAM evaluation accuracy** — Phase 33 shipped 2026-12-10 in v0.1.22; all three named OAM rows pass at the unchanged AccuracyCoin pin, every protected PASS and determinism gate holds, and the exact candidate and release are verified. See the [archive](milestones/v14-ROADMAP.md), [requirements](milestones/v14-REQUIREMENTS.md), [audit](milestones/v14-MILESTONE-AUDIT.md), and [phase evidence](milestones/v14-phases/33-bounded-oam-evaluation-accuracy/).
- ✅ **v13 Complete NTSC DMA accuracy** — Phase 32 shipped 2026-12-09 in v0.1.21; all five selected DMA behaviors pass with deterministic save/load and exact-candidate qualification. See the [v13 archive](milestones/v13-ROADMAP.md), [requirements](milestones/v13-REQUIREMENTS.md), [audit](milestones/v13-MILESTONE-AUDIT.md), and [phase evidence](milestones/v13-phases/32-current-source-ntsc-dma-completion/).
- ✅ **v12 Version-bound NTSC provider handoff** — Phase 31 published immutable v0.1.20 with its release-bound provider receipt. Closed under an owner-accepted DELIVERY-01 override; the raw phase verification remains `human_needed` and DELIVERY-01 remains partial. See the [v12 archive](milestones/v12-ROADMAP.md), [requirements](milestones/v12-REQUIREMENTS.md), [audit](milestones/v12-MILESTONE-AUDIT.md), and [phase evidence](milestones/v12-phases/31-ntsc-provider-release-and-receipt/).
- ✅ **v11 MMC2 mainline compatibility port** — Phase 30 shipped in v0.1.14; see [v11 archive](milestones/v11-ROADMAP.md) and [audit](milestones/v11-MILESTONE-AUDIT.md).
- ✅ **v10 Bounded MMC2 mapper 9** — Phase 29 delivered; see [v10 roadmap](milestones/v10-ROADMAP.md) and [handoff](V10-HANDOFF.md).

## Phases

- [x] **Phase 34: Compatibility blockers and test productivity** — Fix the StarTropics MMC6 in-session RAM loss, accept the legacy iNES MMC2 Punch-Out!! profile, add Game Genie/libretro cheat support, and triage or fix the Shatterhand seam and R.C. Pro-Am II artifacts without weakening determinism, the release path or the documented support boundary. Shipped 2026-12-11 in v0.1.23.

## Phase Details

### Phase 34: Compatibility blockers and test productivity

**Goal**: Players can register a StarTropics name that survives the session and a clean relaunch, the original Punch-Out!! iNES MMC2 image boots, Game Genie codes work through RetroArch, and the Shatterhand and R.C. Pro-Am II rendering issues are fixed or explicitly classified against a Mesen/native reference. The exact candidate is qualified and released.
**Depends on**: Nothing (first phase of v15; continues from v14 Phase 33)
**Requirements**: CART-01, CART-02, CART-03, CART-04, CHEAT-01, CHEAT-02, RENDER-01, RENDER-02, QUAL-04, DOC-04, TUNE-14
**Success Criteria** (what must be TRUE):
  1. StarTropics in-session registration names persist through the flow; the fix is covered by a synthetic MMC6-like fixture and the iNES 1 mapper 4 RAM behavior is documented.
  2. StarTropics battery-backed names survive a clean exit and relaunch, verified separately from the in-session fix.
  3. The original Punch-Out!! iNES 1 mapper 9 image loads and boots under the narrow 128 KiB/128 KiB profile; the legacy header acceptance is tested and kept distinct from PAL region support.
  4. Game Genie codes work end to end through RetroArch's libretro cheat callbacks: a known code has the expected effect, disabling it restores ordinary behavior, and checkpoints are labeled by ROM revision and core build.
  5. Shatterhand Stage 1's drifting seam and the R.C. Pro-Am II race/shop artifacts are reproduced in a native or reference comparison and either fixed or classified with evidence; no PPU fix is claimed without isolating PAL and host presentation.
  6. The exact reviewed candidate passes the source-bound workflow and package checks within the 30-minute ceiling; the new tests pass; required hosted candidate/main/release checks bind to the reviewed identities; README/header/.info claims match the support boundary; required CI timings are measured.
**Plans:** 8/8 plans executed

Plans:
**Wave 1**
- [x] 34-01-PLAN.md — Cartridge compatibility: iNES 1 MMC3 RAM, legacy mapper 9 acceptance, battery relaunch
- [x] 34-04-PLAN.md — Rendering triage: synthetic MMC3 IRQ split guard and native/reference classification

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 34-02-PLAN.md — Cheat core API: read-time substitution, validation and lifecycle

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 34-03-PLAN.md — Cheat libretro adapter: Game Genie decode, callbacks, refusal and ordering

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 34-05-PLAN.md — Revision 18 cascade: header, hashes, API policy and provider pins

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 34-06-PLAN.md — Support-boundary documentation, Game Genie prose and info guards

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 34-07-PLAN.md — Full local qualification, timings and exact-candidate cheat reconfirmation

**Wave 7** *(blocked on Wave 6 completion)*
- [x] 34-08-PLAN.md — Hosted candidate/main qualification and release with verified artifacts

Plan notes:
- Run `$gsd-discuss-phase 34` before planning. In that step, revalidate live `main`, the current state format/revision and the two cartridge headers; do not inherit earlier candidates' results.
- StarTropics: the immediate fix is the iNES 1 mapper 4 RAM protect behavior (keep RAM enabled) or an explicit MMC6 profile; the known workaround is documented in the investigation note. Keep Low G Man's opposite protect case visible.
- Punch-Out!!: accept the legacy iNES mapper 9 shape only (128 KiB/128 KiB, no trainer); PAL MMC2 remains out of scope. Do not move the AccuracyCoin pin or protected inputs.
- Game Genie: prefer adapter-level parsing/patching with no public API/ABI change; verify a known code and its disabled state. Do not commit commercial ROM bytes, saves or captures.
- Shatterhand/R.C. Pro-Am II: use the Mesen 0.9.9 captures as references, but separate core timing from frontend presentation and PAL from NTSC. The AccuracyCoin PPU rows are supporting evidence, not the only target.
- Preserve every historical stop: do not restart terminal CI, campaign, profiling or recovery attempts.
- After v15, the CPU bus cluster and the deferred AccuracyCoin PPU rows remain candidates; RM-015 stays conditional on native-vs-host triage.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 34. Compatibility blockers and test productivity | 8/8 | Complete | 2026-12-11 |

## Archived milestones

<details>
<summary>✅ v14 Bounded OAM evaluation accuracy (Phase 33) — SHIPPED 2026-12-10</summary>

Phase 33: Bounded OAM evaluation accuracy — 6/6 plans; released in v0.1.22. All three named AccuracyCoin rows pass at the unchanged pin; all 22 protected-union keys and six-platform determinism hold; ABI 1 / behaviour revision 17 / state format 7. The owner-approved R-33-03 performance exception was removed in PR #96, restoring the +1% gate. Archive: [roadmap](milestones/v14-ROADMAP.md), [requirements](milestones/v14-REQUIREMENTS.md), [audit](milestones/v14-MILESTONE-AUDIT.md), [phase evidence](milestones/v14-phases/33-bounded-oam-evaluation-accuracy/).

</details>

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
