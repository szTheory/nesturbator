---
phase: 33
review: 33-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: deferred
    title: "$2002 sprite-overflow status test moved ahead of the dot-65 evaluation reset"
  - id: WR-02
    severity: warning
    disposition: deferred
    title: "eval_target is not refreshed when rendering is disabled at dot 65"
  - id: IN-01
    severity: info
    disposition: deferred
    title: "mask_delay/mask_pending serialized in reverse of struct order"
  - id: IN-02
    severity: info
    disposition: open
    title: "Disabled-line OAM2 test assertion runs before the fetch it claims to check"
  - id: IN-03
    severity: info
    disposition: deferred
    title: "$2001 effect-delay countdown skips the idle dot 0 at a line wrap"
open: 1
total: 5
recorded: "2026-12-10T04:30:00Z"
---

# Phase 33: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | deferred | Needs a hardware-backed dot-64/65/66 `$2002` oracle before any source change. A focused executable showed the simple disable-after-overflow case is not a new set: the flag is already set and persists. The stale-pre-render path remains unproven. |
| WR-02 | warning | deferred | Same bounded hardware triage; the mid-line re-enable path is untested and `eval_target` is correct for ordinary visible lines by construction. |
| IN-01 | info | deferred | Serialization order is cosmetic; reorder only with a future state-format bump. |
| IN-02 | info | open | Test assertion should run to dot 264+ with distinct OAM2 values; fix in the next test-hardening pass. |
| IN-03 | info | deferred | The boundary off-by-one stays within the documented three-to-four-dot effect delay; revisit with the same hardware triage. |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
