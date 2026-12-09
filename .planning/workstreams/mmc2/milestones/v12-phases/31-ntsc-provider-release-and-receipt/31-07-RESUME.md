# Phase 31 recovery execution handoff

[Plan 31-07](31-07-PLAN.md) halted in its one-shot disposable launch
preflight. The launcher created the intermediate `owned-launches` directory
with mode `0755`. The child rejected it because the control requires private
permissions. Its process was reaped and its group exited. The [terminal
summary](31-07-SUMMARY.md) links the failure to the saved checks and source.

The synthetic session, evidence-writer preflight and real evidence window
are unstarted. v0.1.15 is published with delivery proof incomplete. Reader
and archive checks still require approval of a separate exact dossier.
Receipt, rights and overlay keep their separate gates. Plan 31-04 remains
blocked by halted 31-03. Keep 31-03, 31-05, 31-06 and 31-07 terminal.

The recommended correction is to create the private intermediate directory
explicitly, validate its owner, type and permissions on reuse, and check the
exact parent-and-child path before a new reviewed one-shot. Preserve the
failed package and evidence for review.

The owner invoked the recovery discussion. The [phase context](31-CONTEXT.md)
records the reviewed planning choices. The owner acts next from the original
planning checkout with `$gsd-plan-phase 31 --ws mmc2` to add a fresh recovery
plan. Context can be cleared first. Execution requires direct approval after
the exact plan is reviewed. See the [selected workstream state](../../STATE.md).

If the delivery route stays blocked, the [product roadmap](../../../../PRODUCT-ROADMAP.md)
identifies independent emulator work. Its scene-accuracy proposal still
needs a bounded native-versus-host comparison and a reproducible core
fault. Scoped maintenance remains the fallback when those are missing.
