# Roadmap: nesturbator

## Milestones

- ✅ **v14 Bounded OAM evaluation accuracy** — Phase 33 shipped 2026-12-10 in v0.1.22; all three named OAM rows pass at the unchanged AccuracyCoin pin, every protected PASS and determinism gate holds, and the exact candidate and release are verified. See the [archive](milestones/v14-ROADMAP.md), [requirements](milestones/v14-REQUIREMENTS.md), [audit](milestones/v14-MILESTONE-AUDIT.md), and [phase evidence](milestones/v14-phases/33-bounded-oam-evaluation-accuracy/).
- ✅ **v13 Complete NTSC DMA accuracy** — Phase 32 shipped 2026-12-09 in v0.1.21; all five selected DMA behaviors pass with deterministic save/load and exact-candidate qualification. See the [v13 archive](milestones/v13-ROADMAP.md), [requirements](milestones/v13-REQUIREMENTS.md), [audit](milestones/v13-MILESTONE-AUDIT.md), and [phase evidence](milestones/v13-phases/32-current-source-ntsc-dma-completion/).
- ✅ **v12 Version-bound NTSC provider handoff** — Phase 31 published immutable v0.1.20 with its release-bound provider receipt. Closed under an owner-accepted DELIVERY-01 override; the raw phase verification remains `human_needed` and DELIVERY-01 remains partial. See the [v12 archive](milestones/v12-ROADMAP.md), [requirements](milestones/v12-REQUIREMENTS.md), [audit](milestones/v12-MILESTONE-AUDIT.md), and [phase evidence](milestones/v12-phases/31-ntsc-provider-release-and-receipt/).
- ✅ **v11 MMC2 mainline compatibility port** — Phase 30 shipped in v0.1.14; see [v11 archive](milestones/v11-ROADMAP.md) and [audit](milestones/v11-MILESTONE-AUDIT.md).
- ✅ **v10 Bounded MMC2 mapper 9** — Phase 29 delivered; see [v10 roadmap](milestones/v10-ROADMAP.md) and [handoff](V10-HANDOFF.md).

## Phases

- [x] **Phase 33: Bounded OAM evaluation accuracy** — Pass `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address` at the unchanged AccuracyCoin pin while every protected PASS, deterministic output and qualification gate stays intact. **Complete: v0.1.22.**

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
