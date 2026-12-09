---
phase: 31-ntsc-provider-release-and-receipt
plan: "06"
status: halted
subsystem: release-evidence
tags: [provider-release, evidence-recovery]
requires:
  - phase: 31-02
    provides: receipt reader and provider contract
provides:
  - terminal synthetic control result and recovery handoff
affects: [31-03, 31-04, 31-05]
requirements-completed: []
completed: 2026-11-21
---

# Phase 31 Plan 31-06 Summary

Plan 31-06 halted at its synthetic preflight. The execution command approved
the independently reviewed preparation scope. The workstream index matched
the review before dispatch. Plan 31-04 remained blocked by 31-03.

The first synthetic run exited 1. The inventory journal used the Homebrew
symlink alias reported by Python in place of the canonical interpreter path
used to launch the command. A saved-output comparison found the other case
assertions passed after resolving that path. The journal was corrected to
record the canonical interpreter path.

The single allowed retest ran within the same 120-second synthetic session.
All 24 inventory cases passed, including the cap crossings and the timeout
terminal record. The overall retest exited 1 because its capability probe tried
to create the first run's `capability-probe` directory again. That setup error
was missed before the retest. The supervisor recorded a terminal inconclusive
result at 13:59:11 UTC. Both original results and command journals are retained.

The recovery root `build/phase31-proof-recovery-02` was never reserved. No
original evidence or proof-log bytes were opened. No real inventory, GitHub
request, source fetch, reader, archive, receipt, rights, or overlay operation
started. v0.1.15 is published and its delivery proof remains incomplete.

## Saved evidence

Both results, their side-by-side journals and `synthetic-terminal.json` are in
the owned disposable directory `nesturbator-31-06-controls.5yUHWwKp`. The
saved-file verifier checked both journal intervals and exit records. The
filesystem check confirmed the real recovery root remained absent.

| Saved artifact | SHA-256 |
| --- | --- |
| `control-result.json` | `0cc6cdc09e3f8c1fe51e273f29f475cc6ba24ef658d85b408dc28630906c72eb` |
| `retest/control-result.json` | `53396abd5ba4a58ca036b75ea9d2d7e211d740e18b8d3f63340c43ed43539925` |
| `synthetic-terminal.json` | `f10dbbdc2fce981e4ea3ca224a86cf30514e4ab56770c17f1a41825cf86a692f` |

## Next step

Use `$gsd-discuss-phase 31 --ws mmc2` to scope a fresh recovery. Keep the
capability probe under each attempt's result directory and check the initial
and retest paths together before a new bounded run. Reuse saved synthetic
case evidence for diagnosis. The new scope must preserve the closed 31-06
session and the separate reader, archive, and receipt approvals.
