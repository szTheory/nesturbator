# Roadmap: nesturbator

## Milestones

- ✅ **v13 Complete NTSC DMA accuracy** — Phase 32 delivered the five selected NTSC DMA behaviors in v0.1.21; all seven requirements are complete and the milestone audit passed. See the [audit](v13-MILESTONE-AUDIT.md) and [requirements](v13-REQUIREMENTS.md).
- ✅ **v12 Version-bound NTSC provider handoff** — Phase 31 published immutable v0.1.20 with its release-bound provider receipt. Closed under an owner-accepted DELIVERY-01 override; the raw phase verification remains `human_needed` and DELIVERY-01 remains partial. See the [v12 archive](v12-ROADMAP.md), [requirements](v12-REQUIREMENTS.md), [audit](v12-MILESTONE-AUDIT.md), and [phase evidence](v12-phases/31-ntsc-provider-release-and-receipt/).
- ✅ **v11 MMC2 mainline compatibility port** — Phase 30 shipped in v0.1.14; see [v11 archive](v11-ROADMAP.md) and [audit](v11-MILESTONE-AUDIT.md).
- ✅ **v10 Bounded MMC2 mapper 9** — Phase 29 delivered; see [v10 roadmap](v10-ROADMAP.md) and [handoff](../V10-HANDOFF.md).

## v13 — Complete NTSC DMA accuracy

The [seven requirements](v13-REQUIREMENTS.md) completed RM-016 on current source.
The v0.1.20 campaign failed all five targets; v13 re-derived the correction on
current mainline and shipped it in immutable v0.1.21 with deterministic
save/load, preserved protected PASS keys and exact-candidate qualification. CI
timing and relevant documentation review were part of the same deliverable.

The [product roadmap](../../../PRODUCT-ROADMAP.md) retains OAM and other accuracy
clusters as future proposals. LibFuturo owns its package refresh and consumer
qualification. No consumer or broad title/hardware acceptance is claimed here.

## Phases

- [x] **Phase 32: Current-source NTSC DMA completion** — Corrected the five selected DMA behaviors on current mainline, preserved state/regression contracts, and qualified the exact candidate through existing gates; shipped in v0.1.21.

## Phase Details

### Phase 32: Current-source NTSC DMA completion

**Goal**: Hosts using the current-mainline core receive the five selected NTSC DMA behaviors with deterministic save/load, preserved existing accuracy, accurate compatibility documentation and qualification tied to the actual candidate.
**Depends on**: Nothing
**Requirements**: DMA-05, DMA-06, DMA-07, DMA-08, TUNE-11, DOC-01, QUAL-01
**Success Criteria** (what must be TRUE):
  1. A complete AccuracyCoin campaign at the unchanged pin and input procedure identifies the tested source, classifies every scored row and passes `DMA Landing on Write`, `DMC DMA + OAM DMA`, `DMC DMA Bus Conflicts`, `Explicit DMA Abort` and `Implicit DMA Abort`. Candidate qualification is separate from immutable historical-report validation; non-target row changes are surfaced for disposition.
  2. Each distinct correction has an owned cycle-level fixture that rejects its wrong model, with hardware sources, test expectations and core observations distinguishable. Every protected PASS key, including the three passing DMA guards, stays passing; cross-platform output remains deterministic, intentional hash changes are explained, and the existing performance limit passes.
  3. A host can save and restore affected in-flight DMA state and get the same continuation. The compatibility identity is derived from revalidated current source, ABI 1 remains, incompatible prior states are refused without conversion, and README, public-header comments and relevant release-facing guidance accurately describe the result without unsupported claims.
  4. The reviewed candidate has a passing full local CMake workflow and package checks within the 30-minute ceiling and stricter configured caps. The existing AccuracyCoin checks retain historical evidence validation and separately bind the fresh candidate report to the exact source, unchanged pin, complete row inventory, five target passes and protected PASS keys. Required hosted candidate, resulting-main and release checks identify the actual tested source/packages and pass before the normal release path proceeds.
  5. Required local and hosted job/step timings identify the critical path. Any timing improvement has before/after evidence and preserves every required job, test, gate and cap; if none is safe, the record explains why no timing change was made.

**Plans**: Twelve plan records (32-01..32-12). 32-05 halted at the AccuracyCoin
target gate with only DMC DMA Bus Conflicts passing; its evidence is preserved
and it was superseded by 32-12. A recovery discussion (R-01..R-05 in
`32-CONTEXT.md`) opened the correction cycle: 32-07 (DMA Landing on Write),
32-08 (DMC DMA + OAM DMA), 32-09 (Explicit DMA Abort) and 32-10 (Implicit DMA
Abort) each reproduced a pinned key through the real CPU/bus/DMC scheduler;
32-11 consolidated the compatibility identity; 32-12 requalified the exact
candidate. See the [phase evidence](v13-phases/32-current-source-ntsc-dma-completion/).

### Entry and scope boundaries

- Revalidate live main during discussion and before source work, then derive the exact current serialized layout and compatibility changes. The opening ABI 1 / behavior revision 10 / state format 4 is a baseline observation, not a prescribed final format.
- Treat PR #63 and Phase 24 as diagnostic references only. Do not merge the stale branch wholesale or transfer its passing results or format decisions.
- Use a clean isolated phase worktree and preserve unrelated work. Keep the AccuracyCoin pin, protected inputs, historical scoreboard/report/provenance, no-converter policy and every terminal historical stop intact. Add only the approved candidate acceptance path to existing checks; keep campaign input/run rules unchanged and surface non-target row changes for disposition.
- Use cheap source consistency checks and focused controls before the full workflow. Apply the standing bounded local verification authority; it does not restart stopped hosted or historical campaigns.
- OAM, PAL/Dendy, unrelated AccuracyCoin rows, new public APIs/dependencies, protected fixture bytes and consumer/title claims remain outside this phase.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 32. Current-source NTSC DMA completion | 12/12 | Complete in v0.1.21 — 702/702 full local workflow in 365 s; all five targets and 20/20 protected keys pass; audit 7/7. | 2026-12-09 |

All seven v13 requirements map to Phase 32. See the [traceability table](v13-REQUIREMENTS.md#traceability).
