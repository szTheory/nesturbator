---
phase: 31-ntsc-provider-release-and-receipt
plan: 31-03-ASSERTION-RECOVERY
status: complete
completed: 2026-11-21
requirements-completed: []
---

# Phase 31 Plan 31-03 assertion recovery summary

The approved assertion recovery completed on a changed candidate. The parent
control now normalizes wrapped child-output whitespace before checking the
existing exact wrong-checkout diagnostic and both checkout identities. The
original failed attempt on `4a678422a79a12f1402708278fccb2655e15cf89` remains
preserved and terminal.

## Evidence

- The initial corrected local candidate was
  `cf70498ec7766ee5ccbf1523b269bf5597b70b61`. The later exact PR 77 candidate
  was `5a0fea61da895aa19c6de6cc3da772aba531671c` and merged as
  `aafa16f62a06f5cdadd70e504e95639bb2f5f0c5`.
- The corrected receipt control, 702-test local workflow, and package checks
  passed; PR 77's required checks also passed on its exact candidate.
- Detailed outcomes and the preserved failed output are recorded in
  [the execution resume](31-03-EXECUTION-RESUME.md) and
  [the blocker record](31-03-BLOCKER.md), with raw evidence under
  `build/phase31-receipt-controls-02/`.

This closes only the assertion-recovery plan. It does not close canonical Plan
31-03 or authorize another test, hosted run, reader, archive download, receipt,
or rights action.
