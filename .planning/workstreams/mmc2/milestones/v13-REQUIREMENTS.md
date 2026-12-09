# Requirements Archive: v13 Complete NTSC DMA accuracy

**Archived:** 2026-12-09
**Status:** SHIPPED

For current requirements, see `.planning/workstreams/mmc2/REQUIREMENTS.md`.

---

# Requirements: nesturbator

**Milestone:** v13 — Complete NTSC DMA accuracy  
**Defined:** 2026-12-07  
**Workstream:** `mmc2`  
**Core Value:** Console behavior is reproduced identically across platforms by a small MIT-licensed C core.

## Context

The exact v0.1.20 release-source AccuracyCoin campaign, run
[47748491756](https://github.com/szTheory/nesturbator/actions/runs/47748491756),
binds 119 PASS / 27 FAIL across 146 scored rows to clean source
`939bfbed1c72586fa101959794b60039f31754e8`. The five selected RM-016 rows
still fail there: `DMA Landing on Write`, `DMC DMA + OAM DMA`,
`DMC DMA Bus Conflicts`, `Explicit DMA Abort` and `Implicit DMA Abort`.
The run's Linux x64 evidence artifact `16029610994`
(`sha256:265ed011202821e17f8daf9cee931c9740ebd9d54af8aa2330355e83e404e1bb`)
contains the fresh report and metadata bound to that source.

The earlier Phase 24 candidate passed these rows, but PR #63 remains open and
its source is 136 commits behind current main. Those results and its state
format 6 / behavior revision 14 decision are reference evidence only. At this
milestone opening the current published baseline is ABI 1, behavior revision
10 and state format 4. Phase discussion and source work must revalidate live
main and derive the exact serialized layout/version from the actual target
source. Preserve the existing refusal policy for incompatible states; no
converter is authorized. See the [product roadmap](../../PRODUCT-ROADMAP.md)
and [coordination context](../../../docs/coordination/milestone-context-2026-11-03.md).

The owner selected SEED-003's current-source accuracy work and SEED-006's
bounded review of CI timings and relevant documentation. Seed files remain
unchanged.

## v1 Requirements

Requirements for the committed v13 scope.

### NTSC DMA accuracy

- [x] **DMA-05**: At the unchanged AccuracyCoin pin and campaign input procedure, a complete campaign on the exact current-source candidate passes `DMA Landing on Write`, `DMC DMA + OAM DMA`, `DMC DMA Bus Conflicts`, `Explicit DMA Abort` and `Implicit DMA Abort`; the campaign records its exact source identity and classifies every scored row. Candidate acceptance is separated from immutable historical-report validation, and every non-target row change is surfaced for disposition.
- [x] **DMA-06**: Each distinct corrected behavior has source-backed cycle-level evidence and an owned wrong-model control; hardware behavior, AccuracyCoin expectation and observed core behavior are recorded separately, and no common cause is claimed unless evidence demonstrates it.
- [x] **DMA-07**: All previously protected AccuracyCoin PASS keys, including `DMA + $4015 Read`, `Misaligned OAM DMA` and `INC $4014`, remain passing at the same pin; deterministic cross-platform outputs and the existing performance limit remain intact. Any intentional hash change is limited to the necessary state/behavior change and is explained and re-pinned.
- [x] **DMA-08**: Save/load during affected in-flight DMA state resumes deterministically. Behavior revision and serialized-state format are derived from the revalidated source baseline, ABI 1 is retained, and incompatible earlier states continue to be refused under the existing no-converter policy.

### CI and documentation review

- [x] **TUNE-11**: Required local and hosted CI job/step timings are measured and the critical path is recorded. A timing change lands only when before/after evidence demonstrates a safe saving while retaining every required job, test, acceptance gate and configured cap; otherwise the review records why no change is justified.
- [x] **DOC-01**: README, public-header comments and relevant release-facing behavior guidance are checked against the resulting behavior and compatibility identity. Correct concrete drift caused or exposed by this work without adding unsupported title, hardware or consumer claims.

### Exact-candidate qualification

- [x] **QUAL-01**: The exact reviewed candidate passes the source-bound `cmake --workflow --preset ci` workflow and its package checks within the 30-minute workflow ceiling and stricter configured caps. Existing AccuracyCoin checks separately verify the unchanged historical evidence and the fresh candidate report, binding candidate results to the exact source while requiring complete row coverage, all five target passes and all protected PASS keys. Required hosted candidate, resulting-main and release checks bind to the reviewed source/package identities and pass before the normal release path proceeds.

## Future Requirements

- Other AccuracyCoin failure clusters, including the proposed OAM cluster, remain separate scopes.
- PAL and Dendy timing, broader commercial-title compatibility, new host integration and additional hardware qualification require their own evidence and approval.
- AccuracyCoin pin migration is a separate change.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Wholesale merge or cherry-pick of PR #63 / Phase 24 | The candidate is stale and its passing evidence does not qualify current source; reuse only diagnostic material that is independently re-derived and requalified. |
| Changing the AccuracyCoin pin, protected inputs, historical scoreboard/report, fixture provenance, or campaign input/run rules | The current exact-source campaign is the governing historical baseline; moving those records or inputs would make the comparison ambiguous. A separate exact-candidate acceptance path inside existing checks is authorized, with non-target row changes surfaced for disposition. |
| Public API/ABI change, new dependency, general scheduler rewrite, new CI lane, or broad optimization | No demonstrated need exists; revisit only through a separately scoped decision if implementation exposes a concrete gap. |
| PAL/Dendy, OAM/sprite evaluation, unrelated AccuracyCoin failures, broad commercial playtesting, or a title-compatibility claim | v13 is the five-row NTSC DMA outcome only. |
| LibFuturo repository changes or consumer/playback acceptance | Package refresh, installed-consumer proof and player qualification remain LibFuturo-owned. |
| Protected fixture bytes or unlicensed/unmanifested ROMs | Use existing admitted AccuracyCoin evidence and owned fixtures under repository provenance and permitted-use rules. |
| Restarting terminal historical CI, campaign, profiling or recovery attempts | Those stops remain in force and are not renewed by v13 approval. |

## Evidence and verification policy

Before source work, revalidate live `main` and use a clean isolated worktree
pinned to that exact commit; do not modify unrelated dirty worktrees. The
release-source campaign above identifies the present failures but is not
candidate acceptance. PR #63's branch, local results and compatibility decision
do not transfer to the current candidate.

Use source-backed hardware references, the unchanged AccuracyCoin pin and
owned wrong-model controls. Keep historical evidence and its binding immutable;
the existing checks may add a candidate-specific acceptance path that binds the
fresh report to exact source and pin, checks every scored row, requires all five
targets and all protected PASS keys, and surfaces other row changes. Do not
change campaign collection inputs, the baseline, or the fixture bytes. Run the
cheapest useful source-bound consistency
checks before focused checks and the accepted full workflow. Preserve every
required gate, protected PASS key, test/resource cap and historic stop. Diagnose
any failure before a bounded retest. Record job/step timings and make no CI
change without measured benefit and unchanged coverage. Keep behavior, public
header and README documentation together; do not claim a title, physical
hardware verification or LibFuturo acceptance without separate evidence.

The selected seeds are [SEED-003](../../seeds/SEED-003-accuracy-and-pal.md)
and [SEED-006](../../seeds/SEED-006-milestone-tune-up.md). They inform this
bounded scope but are not edited.

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| DMA-05 | Phase 32 | Complete |
| DMA-06 | Phase 32 | Complete |
| DMA-07 | Phase 32 | Complete |
| DMA-08 | Phase 32 | Complete |
| TUNE-11 | Phase 32 | Complete |
| DOC-01 | Phase 32 | Complete |
| QUAL-01 | Phase 32 | Complete |

**Coverage:** Seven approved requirements map to Phase 32 exactly once; zero are unmapped.

---
*Requirements defined: 2026-12-07*
*Last updated: 2026-12-07 for the owner-approved candidate-acceptance path*
