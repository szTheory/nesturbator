# Roadmap: nesturbator

## Milestones

- ✅ **v10 Bounded MMC2 mapper 9** — Phase 29 delivered the bounded profile; the transfer status and preserved limits are recorded in [V10-HANDOFF.md](../V10-HANDOFF.md).
- ✅ **v11 MMC2 mainline compatibility port** — Phase 30 was verified and published as v0.1.14. See the [roadmap archive](v11-ROADMAP.md), [requirements](v11-REQUIREMENTS.md), [audit](v11-MILESTONE-AUDIT.md), [product-direction snapshot](v11-PRODUCT-ROADMAP.md), and [phase evidence](v11-phases/30-mmc2-mainline-compatibility-and-delivery/).
- ✅ **v12 Version-bound NTSC provider handoff** — Phase 31 delivered the Nesturbator provider package and receipt in v0.1.20; DELIVERY-01's local-workflow provenance gap was accepted as a closeout override. See the [v12 audit](v12-MILESTONE-AUDIT.md).

## v12 — Version-bound NTSC provider handoff

The provider guides, licensed gameplay scenario, libretro metadata and receipt
belong to the same release. One phase delivers the corrected patch package and
the evidence downstream integrators need to verify it. See the [requirements](v12-REQUIREMENTS.md)
and [milestone context](v12-MILESTONE-CONTEXT.md).

## Phases

- [x] **Phase 31: NTSC provider release and receipt** - Published immutable v0.1.20 and verified its package, profile, licensed scenario, rights/notices and release-bound receipt. The owner accepted a closeout override for DELIVERY-01: retained local full-workflow evidence names earlier candidates, while exact hosted candidate/main/release gates passed. The raw phase verification remains `human_needed`; see the [audit](v12-MILESTONE-AUDIT.md) and [reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md).

## Phase Details

### Phase 31: NTSC provider release and receipt

**Goal**: Downstream integrators can verify the published NTSC provider contract, licensed DABG scenario and bounded MMC2 support against one exact Nesturbator release and its receipt.

**Depends on**: Shipped Phase 30 (v0.1.14), freshly revalidated live Nesturbator main, and the existing provider profile, admitted DABG scenario and release workflow.

**Requirements**: PROVIDER-01, PROVIDER-02, PROVIDER-03, DELIVERY-01, RECEIPT-01, BOUNDARY-01

**Success Criteria** (what must be TRUE):

1. The published provider and gameplay guides agree with the machine profile and exact release identity. They identify ABI 1, behavior revision 10, state format 4, NTSC region and content limits, frame and input behavior, native video, PCM cadence, load/refusal/reset behavior and the battery-memory boundary.
2. An integrator can reproduce the admitted DABG scenario from the pinned Zlib-licensed source and ROM identity, with the required notices and permitted-use terms. The bounded replay reaches meaningful gameplay, shows right-input-caused movement and a visible native-pixel response, and produces non-silent gameplay PCM.
3. The packaged libretro `.info` describes the supported board set and identifies MMC2 as NES 2.0 mapper 9/submapper 0 within its supported profile. The focused automated check passes on the correct metadata and detects both omission and unsupported broadening.
4. The public patch release can be traced to a qualified candidate built in a clean isolated worktree from freshly revalidated live main. The source-bound local workflow, required candidate and resulting-main CI, and release gates passed on the corresponding source identities. The published library, runner and libretro package archives have verified contents, checksums and exact source identity.
5. The normal release workflow generates and publishes a fresh receipt bound to the exact tag and source, archive identities/checksums and attestations, profile and guide digests, DABG source/ROM identity and rights/notices, and required candidate, main and release CI run/attempt identities. The receipt and release state the Nesturbator provider scope, with LibFuturo installed-consumer, NES-host, gameplay and Playstead acceptance remaining downstream-owned and broader mapper, hardware or compatibility claims outside the evidence. A separate manual post-publication overlay and attempt are not required for this release-asset route.

**Plans**: Plan 31-11 reconciles the six requirements against the published
v0.1.20 receipt and release evidence. Plans 31-04, 31-09 and 31-10 are
superseded for this provider goal; their bodies, failed attempts, expired
limits and separate manual-overlay gate remain historical. Earlier halted
plans and their evidence are preserved. The [31-11 reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md)
records the complete publisher-side evidence matrix. Goal-backward phase
verification is still required before milestone audit.

The v0.1.15 reader/archive recovery and manual-overlay route is not current
readiness. Plans 31-04, 31-09 and 31-10 are marked `superseded` by 31-11; their
historical stop records and D-11 remain unchanged. The optional Nightly failure
is terminal and outside required release CI. Do not restart it.

### Execution boundaries

The opening release and live-main baseline is `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`
/ v0.1.14. Revalidate it before planning and before source work. Use a new
isolated worktree pinned to the verified main and preserve the dirty Phase 28
checkout and all existing candidate worktrees. The patch retains the existing
public API, ABI, emulation behavior and state format. The release tooling sets
the actual patch version.

Run cheap source-bound checks before the standard local workflow, with the
30-minute ceiling and all stricter configured limits. Publish through the
normal PR, resulting-main and release gates; the normal release workflow
generates and attaches the release-bound receipt with exact CI run/attempt
identities. The separately reviewed manual-overlay route and its direct
approval gate remain applicable only if a future task explicitly requires
that route. The prior Plan 62/63 receipt attempt, D-39, the old campaign and
archived Phase 29 retain their terminal stops. The project verification policy
is described in `AGENTS.md`; its referenced `VERIFICATION-POLICY.md` is not
present in this checkout.

The recorded LibFuturo main is `fa1908a9831354cb325f9480be0559d7c5dca687`.
Its project owns installed-consumer, NES-host and gameplay acceptance. See the
[integration context](../../../../docs/coordination/milestone-context-2026-11-03.md).

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 31. NTSC provider release and receipt | 10/10 plans summarized; 3 superseded | Completed under `override_closeout`. v0.1.20 and its receipt are verified; the accepted DELIVERY-01 exception preserves the exact-candidate local-workflow provenance gap. The raw phase verification remains `human_needed`. Optional terminal Nightly failure is outside required Release CI. | 2026-12-07 |

All six v12 requirements map to Phase 31. See the [traceability table](v12-REQUIREMENTS.md#traceability).
