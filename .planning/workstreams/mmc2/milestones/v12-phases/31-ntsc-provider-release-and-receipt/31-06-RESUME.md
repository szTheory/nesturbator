# Phase 31 recovery resume

Updated 2026-11-21 after the recovery discussion.

Plan [31-06](31-06-PLAN.md) passed independent [review](31-06-REVIEW.md) at
SHA-256 `d03c7e702b56205a06e781d66287b0ae8bf29316675f6f39510fa627c7e89423`.
The owner approved Task 1 with `$gsd-execute-phase 31 --ws mmc2`. Plan
31-06 was the only ready plan at dispatch. It is now halted alongside 31-03
and 31-05. Plan 31-04 is still blocked by 31-03.

The two-attempt synthetic session ended without an overall pass. The first
attempt exposed a journal mismatch between the canonical Python executable
and its Homebrew alias. That was corrected. The retest passed all inventory
cases and failed overall because its capability probe reused an already
created directory. The [summary](31-06-SUMMARY.md) binds both results.

The real evidence window never opened. v0.1.15 is published and delivery
proof is incomplete. Keep all prior stops and the separate reader, archive,
receipt, rights and overlay gates. Preserve the two saved control attempts.

The owner invoked the recovery discussion. The scoped recommendation is
recorded in [D-20 through D-22](31-CONTEXT.md#synthetic-preflight-recovery).
Keep the inventory evaluator, correct the attempt-local capability setup, and
check the real initial and retest path bindings before a new bounded synthetic
session. The discussion supplies planning scope. Fresh execution and any
later reader, archive or receipt operations still need their applicable exact
approval.

The owner acts next by running `$gsd-plan-phase 31 --ws mmc2` from the
original planning checkout. This drafts and reviews the fresh recovery plan.
There is no automatic continuation. Context can be cleared before that
command. The [workstream state](../../STATE.md) records the same handoff.
