# Requirements Archive: v14 Bounded OAM evaluation accuracy

**Archived:** 2026-12-10
**Status:** SHIPPED

For current requirements, see `.planning/workstreams/mmc2/REQUIREMENTS.md`.

---

# Requirements: nesturbator

**Milestone:** v14 — Bounded OAM evaluation accuracy
**Defined:** 2026-12-09
**Workstream:** `mmc2`
**Core Value:** Console behavior is reproduced identically across platforms by a small MIT-licensed C core.

## Context

The v13 milestone shipped immutable v0.1.21 at source `846317f` with ABI 1,
behavior revision 16 and state format 6. Its AccuracyCoin campaign is the
governing baseline: 124 PASS / 22 FAIL across the pinned
`6bee919529289c555803b612b8c9e4f7eaaeeabb` ROM.

Three OAM rows still fail there and form the approved v14 scope:

- `Misaligned OAM behavior` (expected result byte `0x16`, page 537)
- `Frozen OAM2 Increment` (expected result byte `0x0a`, page 122)
- `Misaligned OAM2 Address` (expected result byte `0x0e`, page 122)

HWP.18's pinned 2C02G decap analysis documents the main and temporary OAM
counters. That is source evidence, not a hardware measurement, and it must be
paired with the AccuracyCoin expectations and owned wrong-model fixtures. The
scope is limited to behaviors whose expected result is justified without
protected fixture bytes; unlicensed or unmanifested `oamtest3` bytes stay out.

The owner approved RM-018's bounded cluster plus the recurring bounded SEED-006
CI/documentation review at the 2026-12-09 milestone opening. Seed files remain
unchanged. RM-015 stays conditional on native-vs-host triage, and the PPU
rendering reads cluster is preferred before the CPU bus cluster after v14.

## v1 Requirements

Requirements for the committed v14 scope. Each maps to Phase 33.

### OAM accuracy

- [x] **OAM-01**: At the unchanged AccuracyCoin pin and campaign input procedure, a complete current-source campaign passes `Misaligned OAM behavior`; the campaign records its exact source identity and classifies every scored row.
- [x] **OAM-02**: The same campaign passes `Frozen OAM2 Increment`, with the primary and temporary OAM counter behavior recorded separately from the observed core behavior.
- [x] **OAM-03**: The same campaign passes `Misaligned OAM2 Address`, with the address-alignment behavior recorded separately from the observed core behavior.
- [x] **OAM-04**: Each distinct corrected behavior has source-backed cycle-level evidence and an owned wrong-model control. Hardware behavior (HWP.18), AccuracyCoin expectation and observed core behavior are recorded separately, and no common cause is claimed unless evidence demonstrates it.
- [x] **OAM-05**: All previously protected AccuracyCoin PASS keys, including `DMA + $4015 Read`, `Misaligned OAM DMA`, `INC $4014`, `Sprite 0 Hit behavior` and `Arbitrary Sprite zero`, remain passing at the same pin; deterministic cross-platform outputs and the existing performance limit remain intact. Any intentional hash change is limited to the necessary state/behavior change and is explained and re-pinned.
- [x] **OAM-06**: Save/load during affected in-flight OAM evaluation state resumes deterministically. Behavior revision and serialized-state format are derived from the revalidated source baseline, ABI 1 is retained, and incompatible earlier states continue to be refused under the existing no-converter policy.

### CI and documentation review

- [x] **TUNE-12**: Required local and hosted CI job/step timings are measured and the critical path is recorded. A timing change lands only when before/after evidence demonstrates a safe saving while retaining every required job, test, acceptance gate and configured cap; otherwise the review records why no change is justified.
- [x] **DOC-02**: README, public-header comments and relevant release-facing behavior guidance are checked against the resulting behavior and compatibility identity. Correct concrete drift caused or exposed by this work without adding unsupported title, hardware or consumer claims.

### Exact-candidate qualification

- [x] **QUAL-02**: The exact reviewed candidate passes the source-bound `cmake --workflow --preset ci` workflow and its package checks within the 30-minute workflow ceiling and stricter configured caps. Existing AccuracyCoin checks separately verify the unchanged historical evidence and the fresh candidate report, binding candidate results to the exact source while requiring complete row coverage, all three target passes and all protected PASS keys. Required hosted candidate, resulting-main and release checks bind to the reviewed source/package identities and pass before the normal release path proceeds.

## Future Requirements

- The remaining OAM rows (`Sprites On Scanline 0`, `Stale Sprite Shift Regs`, the `$2004` rows and `OAM Corruption`) stay separate scopes.
- The PPU rendering reads cluster and the CPU bus cluster are the next preferred accuracy candidates after v14.
- RM-015 scene investigation remains conditional on native-vs-host triage confirming a player-visible core fault.
- PAL/Dendy timing, broader commercial-title compatibility, new host integration and additional hardware qualification require their own evidence and approval.
- AccuracyCoin pin migration is a separate change.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Remaining OAM rows and other AccuracyCoin clusters | v14 is the three named OAM behaviors only; each other cluster or row needs its own approval. |
| Protected fixture bytes or unlicensed/unmanifested ROMs | Use the pinned MIT AccuracyCoin ROM and owned fixtures under repository provenance and permitted-use rules. |
| Moving the AccuracyCoin pin, protected inputs, historical scoreboard/report, fixture provenance, or campaign input/run rules | The current exact-source campaign is the governing historical baseline; moving those records or inputs would make the comparison ambiguous. |
| Public API/ABI change, new dependency, general PPU/OAM pipeline rewrite, new CI lane, or broad optimization | No demonstrated need exists; revisit only through a separately scoped decision if implementation exposes a concrete gap. |
| PAL/Dendy, broader title compatibility, broad commercial playtesting, or a title-compatibility claim | v14 is the three-row OAM outcome only. |
| LibFuturo repository changes or consumer/playback acceptance | Package refresh, installed-consumer proof and player qualification remain LibFuturo-owned. |
| Restarting terminal historical CI, campaign, profiling or recovery attempts | Those stops remain in force and are not renewed by v14 approval. |

## Traceability

Which phases cover which requirements. Phase 33 is the single v14 phase.

| Requirement | Phase | Status |
|-------------|-------|--------|
| OAM-01 | Phase 33 | Complete |
| OAM-02 | Phase 33 | Complete |
| OAM-03 | Phase 33 | Complete |
| OAM-04 | Phase 33 | Complete |
| OAM-05 | Phase 33 | Complete |
| OAM-06 | Phase 33 | Complete |
| TUNE-12 | Phase 33 | Complete |
| DOC-02 | Phase 33 | Complete |
| QUAL-02 | Phase 33 | Complete |

**Coverage:**
- v1 requirements: 9 total
- Mapped to phases: 9
- Unmapped: 0 ✓

---
*Requirements defined: 2026-12-09*
*Last updated: 2026-12-09 after Phase 33 roadmap creation*
