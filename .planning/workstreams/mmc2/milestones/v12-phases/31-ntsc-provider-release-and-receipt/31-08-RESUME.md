# Plan 31-08 execution stop

Plan 31-08 was directly approved at its reviewed SHA-256, but stopped in the
first Task 1 development check. The check's saved terminal records a failed
control admission case. The disposable control root did not include the four
regular owned source files that `validate_control_admission` checks:
`inventory.py`, `control.py`, `supervisor.py` and `owned-launch.py`. The mock
layout overlooked all four files.

The inventory parent and nested worker admission checks passed. The control
child reached the actual entry reader and was reaped; its scope terminal and
the inventory scope both report verified cleanup. The source package did not
drift during the attempt. The saved development verifier returned nonzero
because the terminal was failed. The selected workstream STATE marks the
shared 60-second allowance spent before a correction and retest could run.
The saved child result separately reports 0.592 seconds of checker time and
`deadline_met: true`; do not interpret that child clock as remaining approval.
The next plan must distinguish the supervising allowance clock from child
elapsed time. Do not retry or reopen the old allowance.

No formal launch preflight, synthetic session, writer preflight, evidence
reservation, inventory intake, reader/archive work, receipt, rights or overlay
operation started. The real recovery directory remains unopened. Plan 31-08
and the phase remain halted, and the prior approval does not authorize another
timed check.

The recovery discussion is complete. The owner selected context update and
replanning, requested broad role-based review, and instructed the orchestrator
to follow the resulting recommendations. Three read-only reviews agreed that
the disposable root must be populated with exactly `inventory.py`,
`control.py`, `supervisor.py`, and `owned-launch.py` from the hash-verified
package. Before any new timed scope, cheaply verify the materialized root,
regular owned non-symlink files, and exact hashes; then exercise the actual
admission reader on initial and retest paths. A name-only manifest or dummy
files do not prove the reader's inputs. Keep wrapper changes local and retain
the remaining rejection, cleanup and saved-verifier coverage.

Next command: `$gsd-plan-phase 31 --ws mmc2`. It drafts a fresh bounded recovery
plan from the updated context; it does not authorize a timed check. The old
60-second allowance stays terminal. The new exact plan must pass independent
review and direct approval before any timed work. Context can be cleared
because the selected workstream STATE and this resume file preserve the stop
and next action, and `31-CONTEXT.md` records the decisions.
