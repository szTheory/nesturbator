# Roadmap: nesturbator

## Milestones

- 🚧 **v10 Bounded MMC2 mapper 9** — Phase 29, independent `mmc2` workstream; roadmap reviewed and plans verified.
- ⛔ **v9 LibFuturo NES gameplay handoff** — Phase 28 remains blocked; see the [provider handoff context](../../../../../docs/coordination/milestone-context-2026-11-03.md).

## v10 — Bounded MMC2 mapper 9

Deliver one explicitly supported mapper 9 cartridge profile through the existing C library, headless runner and libretro adapter. An owned generated fixture supplies direct banking/latch evidence, deterministic native-state continuation, and matching video/audio across all three deliverables. These are one coherent capability, so all six [requirements](../v10-REQUIREMENTS.md) belong to one phase under the configured coarse granularity. Phase 29 keeps project-wide numbering unique; Phase 28 remains owned by v9.

Phase discussion selected the strict image profile and the adopted full-range MMC2 reference model. The [phase research](../../phases/29-bounded-mmc2-banking-and-continuation/29-RESEARCH.md) records its T2/secondary-source limits: the pinned revision was inaccessible and no primary Nintendo register/timing specification was found. Plan 29-01 requires a bounded source/parser preflight before assertions; if the reference remains inaccessible, implementation follows the locked model without a hardware-verification claim. Contradictory accessible evidence stops for owner review.

## Phases

- [ ] **Phase 29: Bounded MMC2 banking and continuation** — Use one declared mapper 9 profile with owned banking/latch evidence, native-state continuation and library/runner/libretro parity.

## Phase Details

### Phase 29: Bounded MMC2 banking and continuation

**Goal**: A core user can load the declared mapper 9 profile, observe PRG/CHR banking and mirroring under the adopted reference profile, and resume the same generated fixture deterministically through the library, runner and libretro adapter.
**Depends on**: Existing cartridge validation, mapper/PPU-read hooks, native-state visitor and client test facilities; the MMC2 source/profile decision below must precede implementation assertions. No dependency on Phase 28 publication or LibFuturo host completion.
**Requirements**: MMC2-01, MMC2-02, MMC2-03, MMC2-04, MMC2-05, MMC2-06
**Success Criteria** (what must be TRUE):
  1. A user can load the declared mapper 9 cartridge profile; unsupported metadata, sizes, RAM and submapper variants are refused without changing the active cartridge or its continued operation.
  2. The owned marker fixture exposes each selectable PRG bank, the fixed PRG region and supported mirroring with literal expected values derived independently from the agreed profile.
  3. Actual PPU pattern reads select each of the two independent CHR latch pairs according to the resolved MMC2 trigger ranges and read/update order. Triggering and subsequent bytes, non-trigger boundaries, rendering and applicable `$2007` accesses distinguish the expected behavior; initialization follows the documented deterministic policy without claiming an unverified hardware power-on value.
  4. Saving and restoring distinct MMC2 register/latch combinations preserves every mutable selector and both latches, rebuilds derived mappings, and continues the owned fixture identically. Incompatible prior state formats are refused.
  5. The same generated fixture and input sequence produce matching video under the documented pixel interpretation and matching audio through the public library, headless runner and actual libretro adapter, including continuation after restore. README and public API comments state the supported profile and state compatibility boundary without claiming Punch-Out!! or broader game compatibility.
**Plans**: 2/4 plans accepted; Plan 29-03's full-CI gate remains spent, and Plan 29-04 execution stopped at its supplied-root guard before tests

Plans:
**Wave 1**
- [x] 29-01-PLAN.md — Strict admission, PRG/mirroring tracer, state compatibility and owned marker coverage.

**Wave 2** *(complete; Plan 29-02 is complete)*
- [x] 29-02-PLAN.md — Actual PPU-read latch model, complete range/order controls and documented reference limits.

**Wave 3** *(executed; acceptance gate blocked)*
- [ ] 29-03-PLAN.md — Native continuation, real three-client video/PCM parity and bounded automated acceptance. Its tasks and evidence are recorded; do not close the plan or phase while the required full-CI gate is red.

**Wave 4** *(stopped; a fresh reviewed recovery scope is required)*
- [ ] 29-04-PLAN.md — Execution stopped at the supplied-root guard before focused preflights; do not re-dispatch under the current reviewed scope.

### Required decision and implementation order

1. Run `$gsd-discuss-phase 29` before planning. The discussion has selected D-01/D-02 and the adopted D-03/D-04 T2 reference model; it also distinguishes D-05 initialization policy from hardware power-on behavior. At execution, Plan 29-01 rechecks pinned MMC2 revision 22483 and the exact local format/submapper/profile parsing before assertions. If the pinned page remains unavailable, retain the adopted model and evidence label; contradictory accessible evidence stops for owner review. Never substitute MMC4 rules.
2. Use the locked decisions and finish the bounded source/parser preflight before freezing independently authored expected markers. Reuse the existing mapper and real PPU-read paths. Address setup alone must not be treated as a pattern read; include controls for irrelevant accesses and latch independence. Do not describe T2 reference behavior as hardware verification.
3. Establish profile refusal, PRG/mirroring and CHR behavior before native-state tests depend on them. Record every mutable MMC2 field and mapping rebuild obligation, then apply the existing state compatibility/version policy and document any required state-format/behavior-revision change. No public ABI change is selected.
4. Prove native continuation before comparing the same fixture through all three clients. Define an explicit PCM assertion in the existing harness: its documented frame-only libretro parity mode alone cannot satisfy audio parity. Complete README/public API comments and the existing automated workflow alongside the behavior change.

### Verification and scope boundary

Use generated owned bytes with distinct PRG/CHR markers and independent expected values. Direct marker assertions prove banking/latch behavior; hashes supplement them for integration and repeatability. Add useful recurring checks to existing CMake/CTest targets, reuse current helper patterns, and retain existing regression coverage. Apply the [verification policy](../../../../VERIFICATION-POLICY.md), including bounded local CI within the standing 30-minute workflow ceiling and any stricter existing limits. Review available CI timing evidence for justified low-cost improvements; do not invent a new lane, dependency or performance route. Deterministic mapper acceptance needs no human UAT.

Punch-Out!! and all commercial-title compatibility, MMC4/mapper 10, unsupported mapper 9 variants, unrelated PPU work and new public APIs remain outside this phase. This roadmap authorizes no new profiling diagnostic, candidate optimization, campaign restart or relaxation of required acceptance. Existing shipping/release gates remain in force for any later publication; mapper evidence cannot substitute for v9's package/profile/scenario evidence.

RM-017 stays Immediate and blocked pending release. The [coordination context](../../../../../docs/coordination/milestone-context-2026-11-03.md) leaves D-39 terminal, Plan 28-06 blocked, capture-3 spent, capture-4 untouched and candidate-only, and the retired APU-table route and older interrupted campaign stopped. The owner separately authorized D-42's one package-only candidate from base `b25146c6efaac41c58f60555f59f0fe79a90ca68`; its new Phase 28 plan follows this discussion. Phase 29 neither reopens the performance stops nor claims to unblock LibFuturo Phase 9 or establish Playstead acceptance.

## Progress

Execution order within this workstream: Phase 29 only. Plans 29-01 and 29-02 are complete. Plan 29-03's continuation tests, actual client parity, README/header updates, and acceptance record are executed, but the plan remains unclosed because its required full CI failed. The run on `dce7467` passed 725/728 tests in 428.68 seconds, including both MMC2 tests; it failed the protected AccuracyCoin fingerprint and activation gates and the preserved Phase 28 provider-receipt baseline gate. The later final source at `1f5a510` passes the 22-test `dev-check`, but the full-CI result does not cover that post-CI correction. Do not mark Phase 29 complete. Plan 29-01 completed the bounded source/parser preflight. Plan 29-02 wired actual PPU pattern reads and added direct latch, renderer and buffered `$2007` marker coverage. D-03's full row stays adopted T2 evidence, not hardware verified.

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 29. Bounded MMC2 banking and continuation | 2/4 accepted | In Progress; Plan 29-03's full-CI attempt failed and Plan 29-04 is ready | 29-01, 29-02 |

**Coverage:** All 6/6 v1 requirements map exactly once to Phase 29; no orphaned or duplicate assignments. See [traceability](../v10-REQUIREMENTS.md#traceability).

All six requirement-specific checks are marked complete, but Plan 29-03 is
halted and Phase 29 remains incomplete. Plan 29-04 passed independent plan
review, then its executor root-pin guard stopped before focused tests; no new
acceptance command ran. A fresh reviewed recovery scope is required. This
workstream is not release-ready on focused tests alone.

The next command for this MMC2 workstream is $gsd-discuss-phase 29 --ws mmc2.
It starts a fresh recovery discussion after the executor root-pin stop; it does
not re-run Plan 29-04. The separate v9 route retains
`$gsd-discuss-phase 28 --ws libfuturo-nes-gameplay-handoff` as its next step; it does not release v9. An
eligible exact package and source/build identity, bound profile and licensed
scenario, passing candidate and resulting-main CI, and LibFuturo's installed-
consumer proof are still required. MMC2 evidence remains independent of that
route.
