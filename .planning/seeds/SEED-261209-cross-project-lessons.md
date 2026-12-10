---
id: SEED-261209-cross-project-lessons
status: dormant
planted: 2026-12-09
planted_during: Phase 33 (v14), after a three-survey sibling-project review
trigger_when: at the next milestone selection, or before changing the performance gate, the public capability/API surface, save/state persistence, or release verification
scope: medium
---

# SEED-261209-cross-project-lessons: Adopt the strongest practices from sibling emulator and host projects

## Why This Matters

A 2026-12-09 survey of nine sibling emulator cores and two host projects found a small set of practices that repeatedly separated projects with trustworthy accuracy and release evidence from projects that drifted. The full, source-cited synthesis is [EMULATOR-LESSONS.md](../preparation/EMULATOR-LESSONS.md). Nesturbator already does several of them; four consumer-visible gaps are worth turning into scoped work.

## When to Surface

**Trigger:** at the next milestone selection, or before changing the performance gate, the public capability/API surface, save/state persistence, or release verification.

Review this seed at `$gsd-new-milestone` alongside the product roadmap and current release evidence.

## Scope Estimate

**Medium** — each candidate is one phase or less:

1. A machine-readable capability/profile contract, typed refusal sub-reasons, and documented mutation postconditions (takeaways 4 and 8).
2. Length-checked save-RAM import/export and a runner replay/conformance contract (takeaways 5 and 6), which directly unblocks host-side continuation evidence.
3. A self-proving instructions-per-frame gate and a CI discriminating-power/budget audit (takeaways 1 and 9).
4. Release verification from downloaded bytes plus a Libretro "run reached" smoke (takeaway 7), which closes the consumer-side `release_binding=pending` gap.

## Breadcrumbs

- `.planning/preparation/EMULATOR-LESSONS.md`: ranked takeaways, footgun catalogue and sources.
- `.planning/PRODUCT-ROADMAP.md`: where an approved candidate becomes Immediate.
- `.planning/seeds/SEED-002-save-states-and-runner-contract.md` and `SEED-004-robustness-and-speed.md`: overlapping earlier scope.

## Notes

These are proposals, not approved scope. The survey deliberately excluded unlicensed sibling source and named only public projects.

On 2026-12-09 the owner supplied a further cross-project advice block. It was verified read-only by five lenses; the verdict table and the expanded candidate set are in the "Owner-supplied cross-project advice (2026-12-09)" section of `EMULATOR-LESSONS.md`, and the roadmap candidates are recorded under Near in `.planning/PRODUCT-ROADMAP.md`.
