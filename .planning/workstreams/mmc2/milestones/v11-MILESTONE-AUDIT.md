---
milestone: v11
audited: 2026-11-20T01:58:14Z
status: tech_debt
scores:
  requirements: 6/6
  phases: 1/1
  integration: 6/6
  flows: 5/5
gaps:
  requirements: []
  integration: []
  flows: []
tech_debt:
  - phase: 30
    items:
      - "The published libretro .info description omits the newly supported bounded MMC2 profile. This understates support but does not affect core loading or runtime behavior."
nyquist:
  overall: inactive
  compliant_phases: []
  partial_phases: []
  not_validated_phases: []
  missing_phases: []
---

# v11 Milestone Audit: MMC2 mainline compatibility port

## Result

All six requirements and the single phase are verified. Cross-phase wiring and
all five end-to-end paths pass. The audit records one non-blocking metadata
debt: the published libretro `.info` description omits MMC2. The separate
RM-017 publisher receipt/profile/scenario and LibFuturo/Playstead consumer
gates remain explicitly out of scope and unsatisfied; they are not blockers for
this milestone.

## Requirements coverage

| Requirement | Status | Evidence |
|---|---|---|
| MMC2-07 | Satisfied | Phase 30 verification R1/P1/P4 and integration checker confirm bounded mapper selection, actual PPU latch reads, and library/runner/libretro parity. |
| MMC2-08 | Satisfied | Phase 30 verification R2/P2/P5 and integration checker confirm state serialization, old-format refusal, map rebuild and resumed parity. |
| MMC2-09 | Satisfied | Phase 30 verification R3/P6-P8 confirms immutable AccuracyCoin history, current-source admission, unchanged report pin and state-hash-only explanation. |
| MMC2-10 | Satisfied | Phase 30 verification P3 confirms README/public-header support and ABI/revision/format boundaries; the package `.info` omission is tracked as non-blocking debt. |
| MMC2-11 | Satisfied | Phase 30 verification R4/P7-P8 confirms preflight, focused controls, full 702-test workflow and three package outputs. |
| MMC2-12 | Satisfied | Phase 30 verification R5/P9 confirms reviewed PRs, exact merge/tag identity, required checks, release publication, archive contents and checksums. |

All six traceability entries are checked complete in the selected workstream
requirements, and the plan summaries list all six across Plans 30-01 through
30-03. No requirement is orphaned or unsatisfied.

## Phase status

| Phase | Goal | Verification | Status |
|---|---|---|---|
| 30 | Bounded MMC2 support through library, runner and libretro with compatible state and verified delivery | [30-VERIFICATION.md](v11-phases/30-mmc2-mainline-compatibility-and-delivery/30-VERIFICATION.md), passed, 14/14 truths | Complete |

## Integration and end-to-end flows

The read-only integration check found no broken links or blockers. It verified
all six requirement paths and confirmed that the separate RM-017 gates do not
belong to this phase.

| Flow | Status | Evidence |
|---|---|---|
| Load the bounded marker image, exercise mapper banking/mirroring/latch reads, and refuse unsupported variants | Passed | Core mapper/cartridge tests and exact tagged-commit CI. |
| Save/load and continue with selectors/latches restored and maps rebuilt | Passed | Native state/rejection tests and resumed parity path. |
| Compare video, PCM and state continuation across library, runner and actual libretro module | Passed | Registered `libretro.mmc2.parity`, full local workflow and release-commit CI. |
| Admit exact current source while preserving historical AccuracyCoin evidence, then run the full campaign | Passed | Source-bound preflight, negative controls, stable 57-input fingerprint and unchanged report pin; local 702/702 CTest run. |
| Deliver through reviewed PR, merged main, release tag and verified platform archives | Passed | PR #73 merge `73f686fd80f231e6cf03c03bfa29068401219ab3`; PR #74/tag `v0.1.14` commit `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`; release workflow [44650587864](https://github.com/szTheory/nesturbator/actions/runs/44650587864); all 18 archives and SHA256SUMS independently verified. |

## Tech debt and separate outcomes

- **Phase 30 metadata warning:** the packaged libretro `.info` description still
  lists the earlier board set and omits MMC2. The core module works and the
  README/public header document the bounded profile, so this is an underclaim,
  not a false hardware claim or a runtime blocker. Correct it in a later
  scoped metadata/package update if the owner chooses.
- **RM-017 remains separate:** Nesturbator's publisher receipt, licensed
  profile/scenario and LibFuturo's installed consumer/NES-host/gameplay proof
  are still absent. The current LibFuturo main README describes a synthetic
  source-tree fixture; its seam map still cites the older revision-9/state-3
  package. This v0.1.14 release does not create consumer acceptance.
- **Preserved history:** inherited v10 audit flags, v10 WR-01, and the stopped
  Phase 29 CI/recovery attempts remain unchanged. No hardware, silicon,
  commercial-title, broad mapper-9, MMC4 or Punch-Out!! qualification is made.

Nyquist validation is inactive for this project (`workflow.nyquist_validation`
is false and there are no active verify-post validation hooks), so no
`VALIDATION.md` coverage gap is counted.
