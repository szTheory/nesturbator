# Roadmap: nesturbator

## Milestones

- 🚧 **v13 Complete NTSC DMA accuracy** — Phase 32 approved and discussed; all seven requirements map to the phase. Planning is next.
- ✅ **v10 Bounded MMC2 mapper 9** — Phase 29 delivered; see [v10 roadmap](milestones/v10-ROADMAP.md) and [handoff](V10-HANDOFF.md).
- ✅ **v11 MMC2 mainline compatibility port** — Phase 30 shipped in v0.1.14; see [v11 archive](milestones/v11-ROADMAP.md) and [audit](milestones/v11-MILESTONE-AUDIT.md).
- ✅ **v12 Version-bound NTSC provider handoff** — Phase 31 published immutable v0.1.20 with its release-bound provider receipt. Closed under an owner-accepted DELIVERY-01 override; the raw phase verification remains `human_needed` and DELIVERY-01 remains partial. See the [v12 archive](milestones/v12-ROADMAP.md), [requirements](milestones/v12-REQUIREMENTS.md), [audit](milestones/v12-MILESTONE-AUDIT.md), and [phase evidence](milestones/v12-phases/31-ntsc-provider-release-and-receipt/).

## Phases

- [ ] **Phase 32: Current-source NTSC DMA completion** — Correct the five selected DMA behaviors on current mainline, preserve state/regression contracts, and qualify the exact candidate through existing gates.

<details>
<summary>✅ v10 Bounded MMC2 mapper 9</summary>

- [x] Phase 29: Bounded MMC2 mapper 9 profile — completed 2026-11-19.

</details>

<details>
<summary>✅ v11 MMC2 mainline compatibility port</summary>

- [x] Phase 30: MMC2 mainline compatibility and delivery — completed 2026-11-19; released in v0.1.14.

</details>

<details>
<summary>✅ v12 Version-bound NTSC provider handoff — completed 2026-12-07</summary>

- [x] Phase 31: NTSC provider release and receipt — 10/10 plans summarized; v0.1.20 receipt and release verified. DELIVERY-01 is partial under the recorded closeout override; the exact PR #79 local full-workflow run was not retained.

</details>

## v13 — Complete NTSC DMA accuracy

**Roadmap status:** Owner-approved on 2026-12-07; Phase 32 discussion is complete, including the candidate acceptance path. Planning is next.

The [seven requirements](REQUIREMENTS.md) complete RM-016 on current source.
The v0.1.20 campaign still fails all five targets; the open PR #63 candidate's
passing results do not qualify the current mainline. This is one cohesive phase:
the DMA correction is incomplete without native continuation, regression
protection and qualification. CI timing and relevant documentation review belong
to that same deliverable and do not justify separate maintenance phases.

The [product roadmap](../../PRODUCT-ROADMAP.md) retains OAM and other accuracy
clusters as future proposals. LibFuturo owns its package refresh and consumer
qualification. No consumer or broad title/hardware acceptance is added here.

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

**Plans**: 4 of the original 6 complete; 32-05 halted at the AccuracyCoin
- [x] 32-05-PLAN.md

target gate (only DMC DMA Bus Conflicts passed). A recovery discussion
(decisions R-01..R-05 in 32-CONTEXT.md) opened a bounded correction cycle:
- [x] 32-01-PLAN.md
- [x] 32-02-PLAN.md
- [x] 32-03-PLAN.md
- [x] 32-04-PLAN.md
- [~] 32-05-PLAN.md — halted; preserved as historical evidence (`32-05-HALTED-SUMMARY.md`), superseded by 32-12
- [x] 32-06-PLAN.md — blocked until 32-12 requalifies
- [x] 32-07-PLAN.md — DMA Landing on Write (0x26 sub-check 9), gap closure
- [x] 32-08-PLAN.md — DMC DMA + OAM DMA (0x0a, 32-entry key), gap closure
- [x] 32-09-PLAN.md — Explicit DMA Abort (0x0a, 16-entry key), gap closure
- [x] 32-10-PLAN.md — Implicit DMA Abort (0x0a), gap closure
- [x] 32-11-PLAN.md — final identity/pin alignment
- [x] 32-12-PLAN.md — requalification and supersession of halted 32-05

### Entry and scope boundaries

- Revalidate live main during discussion and before source work, then derive the exact current serialized layout and compatibility changes. The opening ABI 1 / behavior revision 10 / state format 4 is a baseline observation, not a prescribed final format.
- Treat PR #63 and Phase 24 as diagnostic references only. Do not merge the stale branch wholesale or transfer its passing results or format decisions.
- Use a clean isolated phase worktree and preserve unrelated work. Keep the AccuracyCoin pin, protected inputs, historical scoreboard/report/provenance, no-converter policy and every terminal historical stop intact. Add only the approved candidate acceptance path to existing checks; keep campaign input/run rules unchanged and surface non-target row changes for disposition.
- Use cheap source consistency checks and focused controls before the full workflow. Apply the standing bounded local verification authority; it does not restart stopped hosted or historical campaigns.
- OAM, PAL/Dendy, unrelated AccuracyCoin rows, new public APIs/dependencies, protected fixture bytes and consumer/title claims remain outside this phase.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 32. Current-source NTSC DMA completion | 13/12 | Complete    | 2026-12-09 |

**Coverage:** Seven of seven requirements map to Phase 32 exactly once; zero unmapped requirements.

Next: `$gsd-plan-phase 32 --skip-research --ws mmc2` to create the exact Phase 32 execution plan without broad research.
