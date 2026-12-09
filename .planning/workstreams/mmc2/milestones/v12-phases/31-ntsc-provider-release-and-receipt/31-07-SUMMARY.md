---
phase: 31-ntsc-provider-release-and-receipt
plan: "07"
status: halted
subsystem: release-evidence
tags: [provider-release, evidence-recovery]
requires:
  - phase: 31-02
    provides: receipt reader and provider contract
requirements-completed: []
completed: 2026-11-21
---

# Phase 31 Plan 31-07 Summary

The owner invoked `$gsd-execute-phase 31 --ws mmc2` after independent review
of [Plan 31-07](31-07-PLAN.md). The plan SHA-256 matched
`32667f7d80d445a21fe367cb15e7991f435fd566598922a009f38186b81291ea`.
The inherited 31-06 plan matched its reviewed digest. The workstream index
admitted only 31-07, in wave 3 after 31-02.

## Terminal result

The single disposable launch preflight ran in its own background session.
It started at 15:43:33.797 UTC and stopped at 15:43:34.022 UTC, after 0.224
seconds of the 20-second limit. Five layout checks passed. The first child
used for the inherited-output admission check registered its pending PID
and process group, then entered through the launch guard. The child exited
1 when control admission found that its `owned-launches` directory was mode
`0755`. The reader required that directory to be private. The producer
used `mkdir(parents=True, mode=0o700)` for the launch-ID directory, so mode
`0700` applied to the child directory and the intermediate directory received
the default mode. The scope registry recorded the child reaped and its
group clean. A separate PID and process-group check confirmed they were gone.

The remaining disposable cases, the synthetic inventory session, the
writer preflight and the real preparation window did not start. The fresh
recovery root is absent. No original release evidence was read during
execution. No GitHub request, source fetch, reader, archive, receipt, rights,
or overlay operation started. v0.1.15 remains published with delivery proof
incomplete. Plan 31-04 remains blocked by halted 31-03.

## Saved evidence

The original failure, exact harness sources and prepared but unexecuted
writer code are retained in the private disposable directory
`nesturbator-31-07.iQR6glRO`. The retained evaluator logic and 24 case
definitions matched the prior retest before launch.

| Artifact relative to the disposable directory | SHA-256 |
| --- | --- |
| `preflight.json` | `3ecadd4b0d044c495fa47f96e3cd0207d0042d16d71c4b0237ca1af7d357f479` |
| `preflight-launch.json` | `00f8f1e7798ee5106acbd27665308e6dfda427929e323da4c9ecaeade3103488` |
| `preflight-smoke/layout-admission-root/initial/control.stderr` | `01ca956256ab94954edc2217d6ccb84167eefb98d427c586683250820b45c24f` |
| `preflight-smoke/layout-admission/owned-process-registry.jsonl` | `9d31aaf2b007ce0820b75e20501ec2c6cab248337ae9b5d32a3dbecd7ae7535d` |

## Next step

Use `$gsd-discuss-phase 31 --ws mmc2` to review the smallest correction.
Create `owned-launches` explicitly with mode `0700`, verify its owner, type
and permissions before reuse, and independently compare the producer's
actual directory chain with the reader's admission rules before authorizing
another attempt. The reviewed 31-07 one-shot is spent. The agent stops here
and the owner can clear context before starting the discussion.
