---
phase: 31-ntsc-provider-release-and-receipt
plan: "03"
status: halted
requirements-completed: []
---

# Phase 31 Plan 03 stopped at proof recovery

Nesturbator v0.1.15 is published. The candidate and release passed their
qualification gates. The later PR 77 reader repair merged, and the Release
no-publication check, main CI and Nightly passed on that merge commit.

The job log for the candidate's tested checkout and both PR title logs were
missing at preflight. The checkout log captured later had a different SHA-256
from the original. The 02:48:26–03:18:26 UTC window expired before the
supplemental reader or release archive download started. Plan 31-03 stopped at
Task 3 with both operations unstarted. Its published artifact verification
remains incomplete. The earlier reader failure and run `44805689334` remain
terminal. See the [execution resume](31-03-EXECUTION-RESUME.md) for the evidence
and the original pins.

Plan 31-05 can recover the remaining evidence without resuming or repeating
31-03. Plan 31-04 depends on 31-03 and stays blocked. After a successful
31-05 outcome, the orchestrator may close the outstanding delivery checks in
31-03 only against independently verified evidence and preserve this halt as
history. Keep the scheduler halt until the receipt preparation plan is reviewed
against that evidence. Its original reader instruction still points at the
stopped route. The receipt, rights and overlay retain their separate approval
gate.
