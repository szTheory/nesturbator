# Requirements Archive: v12 Version-bound NTSC provider handoff

**Archived:** 2026-12-07
**Status:** SHIPPED

For current requirements, see `.planning/workstreams/mmc2/REQUIREMENTS.md`.

---

# Requirements: nesturbator

**Milestone:** v12 — Version-bound NTSC provider handoff  
**Defined:** 2026-11-19  
**Workstream:** `mmc2`  
**Core Value:** Console behavior is reproduced identically across platforms by a small MIT-licensed C core.

## Phase opening context (historical)

The latest public main and release are v0.1.14 at
[`bf9aacb`](https://github.com/szTheory/nesturbator/commit/bf9aacb3244ea40b2c2afb62651ef063c7452c1f).
Its machine-readable provider profile records ABI 1, behavior revision 10,
state format 4 and the licensed DABG scenario. The human-readable provider
and gameplay guides still describe v0.1.12 / revision 9 / format 3, the
published libretro `.info` omits MMC2, and the publisher receipt is missing.
The current LibFuturo main is
[`fa1908a`](https://github.com/szTheory/libfuturo/commit/fa1908a9831354cb325f9480be0559d7c5dca687);
its installed consumer, NES host and gameplay acceptance remain its own work.
See the [milestone context](v12-MILESTONE-CONTEXT.md) and
[integration context](../../../../docs/coordination/milestone-context-2026-11-03.md).

## Current closeout context

The latest published package is immutable v0.1.20 at source commit
`939bfbed1c72586fa101959794b60039f31754e8`; it includes the release-bound
provider receipt. v0.1.15 remains immutable and has no receipt asset. The
published v0.1.20 receipt, package identities, profile and guide digests,
DABG rights/notices and linked CI run/attempt records are reconciled in
[31-11](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md).
LibFuturo owns its installed-consumer, NES-host, gameplay and Playstead
acceptance; publisher evidence does not establish those downstream outcomes.

For milestone closeout, the owner accepted a documented override for DELIVERY-01:
the required hosted candidate/main/release gates and immutable release pass,
but retained local full-workflow evidence identifies earlier candidates rather
than PR #79's receipt candidate. This exception permits archiving v12; it does
not make DELIVERY-01 complete or change the raw Phase 31 `human_needed`
verification. See the [v12 audit](v12-MILESTONE-AUDIT.md).

## v1 Requirements

### Published provider contract

- [x] **PROVIDER-01**: The published human-readable NTSC provider and gameplay guides agree with the machine profile and the exact release identity, including ABI 1, behavior revision 10, state format 4, region/content limits, frame/input behavior, native video, PCM cadence, load/refusal/reset behavior, and battery-memory boundary.
- [x] **PROVIDER-02**: The existing admitted DABG scenario is reproducible from the pinned Zlib-licensed source and ROM identity, demonstrates a meaningful gameplay state, right-input-caused player movement, visible native-pixel response, and non-silent gameplay PCM, and includes required notices and permitted-use terms.
- [x] **PROVIDER-03**: The libretro `.info` metadata describes the supported board set and explicitly includes only the bounded MMC2 mapper 9/submapper 0 claim; an automated contract check detects future omission or unsupported broadening.

### Receipt and delivery

- [x] **RECEIPT-01**: The normal release workflow generates and publishes a fresh provider receipt bound to the exact release tag/source, package archives and checksums/attestations, current profile and guide digests, DABG source/ROM/rights/notices, and the required candidate, main and release CI run/attempt identities. This release-asset route does not require a separate manual overlay attempt; terminal Plan 62/63 authorizations and artifacts remain unusable.
- [ ] **DELIVERY-01**: The provider correction is built from freshly revalidated live Nesturbator main in a clean isolated phase worktree, passes the reviewed source-bound local workflow within project limits, and ships through the normal PR, required CI, resulting-main and release gates with exact package identity and verified artifacts. The publisher release and hosted gates pass, but retained local-workflow records do not name the later PR #79 receipt candidate; see [31-VERIFICATION.md](v12-phases/31-ntsc-provider-release-and-receipt/31-VERIFICATION.md#remaining-decision).
- [x] **BOUNDARY-01**: Release and receipt documentation identify these as Nesturbator provider-side results only; they make no LibFuturo installed-consumer, NES-host, gameplay, Playstead, hardware, broad mapper, ABI, state-format, or emulation-behavior claim.

## Future Requirements

- LibFuturo installed-consumer qualification, NES host, gameplay acceptance, and Playstead integration; these remain consumer-owned.
- Any additional mapper variants, hardware qualification, or performance route; require independent demand/evidence and a fresh scope.

## Out of Scope

| Feature | Reason |
|---------|--------|
| LibFuturo checkout changes or tests | The current consumer, host and gameplay gates belong to LibFuturo's own workstream. |
| Emulation behavior, public API/ABI, or native-state format changes | No provider gap requiring runtime or compatibility changes has been demonstrated. |
| Reusing Plan 62/63 or any terminal Phase 28 receipt, D-39, campaign or Phase 29 attempt | These attempts remain stopped; v12 needs a separately reviewed route and fresh receipt identity. |
| New game, commercial content, private captures, or a broad mapper/hardware claim | DABG is already admitted and source-mapped; no broader claim is supported by this scope. |
| Performance profiling, D-39 retry, or restarting the older interrupted campaign | Existing no-retry and terminal stops remain in force. |

## Evidence and verification policy

Revalidate the live main identity before planning and source work. Keep all
implementation and evidence on a clean worktree based on that exact main; do
not edit the current dirty Phase 28 checkout or existing candidate worktrees.
Use the existing profile, scenario, receipt and package checks, adding only a
focused `.info` consistency regression check. Run cheap source-bound checks
before the standard local workflow. Keep the full workflow within the 30-minute
ceiling and every configured test/resource cap. If a check fails, diagnose it
before any retry. The normal tagged-release workflow generates the
release-bound provider receipt. Any separately requested manual overlay still
needs its exact invocation, identity, bounds, and stop behavior in a reviewed
plan before execution.

The matching seed is [SEED-261009-zs2](../../../seeds/SEED-261009-zs2-single-game-playability-check.md).
Its meaningful-start, game-progress, responsive-input, visible-output and audio
predicates apply to the existing DABG route. No seed file changes.

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| PROVIDER-01 | Phase 31 | Complete — [31-11 reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md#requirement-evidence-matrix) |
| PROVIDER-02 | Phase 31 | Complete — [31-11 reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md#requirement-evidence-matrix) |
| PROVIDER-03 | Phase 31 | Complete — [31-11 reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md#requirement-evidence-matrix) |
| RECEIPT-01 | Phase 31 | Complete — [31-11 reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md#requirement-evidence-matrix) |
| DELIVERY-01 | Phase 31 | Partial; milestone closeout override accepted — [v12 audit](v12-MILESTONE-AUDIT.md#owner-decision-and-closeout-override), [31-11 reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md#requirement-evidence-matrix), and [phase verification](v12-phases/31-ntsc-provider-release-and-receipt/31-VERIFICATION.md#remaining-decision) |
| BOUNDARY-01 | Phase 31 | Complete — [31-11 reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md#requirement-evidence-matrix) |

**Coverage:** All six requirements map to [Phase 31](v12-ROADMAP.md#phase-31-ntsc-provider-release-and-receipt).

---
*Requirements defined: 2026-11-19*
*Last updated: 2026-11-19 for v12 roadmap traceability*
