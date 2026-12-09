# Milestones

## v12 Version-bound NTSC provider handoff (Shipped: 2026-12-07)

**Phases completed:** 1 phase, 10 plans; task count is not recorded in the plan summaries.

**Closeout:** `override_closeout`; DELIVERY-01 remains partial because retained local full-workflow results identify earlier candidates, not PR #79's receipt candidate. The owner accepted the exception for milestone closeout; the raw phase verification remains `human_needed`.
**Known verification overrides:** 5 newly acknowledged, 2 carried forward from a prior close (see STATE.md Deferred Items).
**Archived:** [roadmap](milestones/v12-ROADMAP.md), [requirements](milestones/v12-REQUIREMENTS.md), [audit](milestones/v12-MILESTONE-AUDIT.md), [product direction](milestones/v12-PRODUCT-ROADMAP.md), and [phase evidence](milestones/v12-phases/31-ntsc-provider-release-and-receipt/).

**Key accomplishments:**
- Published immutable v0.1.20 with the release-bound provider receipt, package identities, provider profile, licensed DABG scenario, rights/notices, and linked passing candidate/main/release CI identities.
- Verified all 19 receipt asset records and 18 archive checksums against the live release; v0.1.20 is usable by release URL and SHA-256. v0.1.15 remains unchanged and receipt-less.
- The retained local 702-test workflow records bind earlier candidate identities; no local full workflow on PR #79 is claimed. Exact hosted candidate/main/Release PR/release-source gates passed.
- Reviewed CI timing; long platform and session-control jobs already run in parallel and no safe coverage-preserving reduction was identified. The optional terminal Nightly failure was not restarted.
- Refreshed the product roadmap and LibFuturo context. Its Phase 12 package pin remains consumer-owned and still needs updating to v0.1.20 before execution.

---

## v12 — Version-bound NTSC provider handoff (Planning: 2026-11-19)

**Scope:** 1 phase; six requirements
**Status:** Phase 31 roadmap created; required discussion and exact planning remain.

**Selected direction:** Complete the Nesturbator-owned provider slice of RM-017:
align the NTSC/DABG human-readable guides with the current ABI 1 / behavior
revision 10 / state format 4 profile, correct the bounded MMC2 `.info`
description with a focused contract check, ship a patch release through the
normal gates, and create a fresh post-publication receipt. Current LibFuturo
main still has no installed NES consumer, host, or gameplay acceptance; those
remain downstream-owned. Do not run Phase 29 or reuse the terminal Plan 62/63,
D-39, campaign, or prior full-workflow attempts.

**Requirements and phase:** [archived requirements](milestones/v12-REQUIREMENTS.md), [Phase 31
roadmap](milestones/v12-ROADMAP.md#phase-31-ntsc-provider-release-and-receipt), [milestone
context](milestones/v12-MILESTONE-CONTEXT.md).

---

## v11 MMC2 mainline compatibility port (Shipped: 2026-11-19)

**Phases completed:** 1 phases, 3 plans, 2 tasks

**Closeout:** `override_closeout`; one non-blocking libretro `.info` metadata warning carried as debt.
**Known verification overrides:** 4 newly acknowledged, 2 carried forward from a prior close (see STATE.md Deferred Items).

**Key accomplishments:**
- The exact-main core now loads the bounded MMC2 profile, switches CHR banks on watched pattern reads and restores all eight mapper bytes deterministically.
- The owned MMC2 image now passes cold and restored parity through the runner and dynamically loaded libretro module, and the current provider/state metadata is pinned to rev10/state4.
- The source-bound workflow passed 702/702 CTest entries, the AccuracyCoin campaign and activation, and generated the library, runner and libretro packages on the reviewed candidate.
- PR #73 merged after required main CI and Nightly passed; release PR #74 merged after its required CI passed.
- v0.1.14 was published after exact tagged-commit checks; all 18 archives and SHA256SUMS were verified.

---

## v11 — MMC2 mainline compatibility port (Opening record: 2026-11-19)

**Scope:** 1 phase; six requirements

**Approved direction:** Carry the verified bounded mapper 9/submapper 0 profile
onto the exact revalidated live Nesturbator `main`, through the C library,
runner and libretro adapter. At this planning boundary the live head was
`8923b66cca16739c5b402643798515cf5537ae22` (v0.1.13; behavior revision 9,
state format 3, ABI 1); local `origin/main` was stale. If that base remains
current, derive behavior revision 10 and state format 4 while retaining ABI 1.
The next phase discussion must recheck main and set up a clean isolated source
worktree. The port excludes whole-branch cherry-picks, Phase 29 recovery
scaffolding, AccuracyCoin re-anchoring, new dependencies, consumer acceptance,
and broad hardware/title claims.

**Requirements and phase:** [archived v11 requirements](milestones/v11-REQUIREMENTS.md),
[archived roadmap and Phase 30 contract](milestones/v11-ROADMAP.md), [handoff](V11-HANDOFF.md).
At this opening boundary, Phase 30 had not started; no v11 implementation,
test, CI run, package or release was claimed. The shipped closeout entry is
recorded above this opening snapshot.

## v10 — Bounded MMC2 mapper 9 (Planning milestone complete: 2026-11-19)

**Scope:** 1 phase; 10 indexed plans; 11 summarized task records

**Key accomplishments:**
- Phase 29 met all six requirements, passed goal verification 12/12, and traced 8/8 integration handoffs and 6/6 end-to-end flows; see [V10-HANDOFF.md](V10-HANDOFF.md) for its transfer status and preserved limits.
- The final [v10 roadmap](milestones/v10-ROADMAP.md) and [requirements](milestones/v10-REQUIREMENTS.md) are retained; the superseded Phase 29 recovery state is preserved in [the pre-closeout snapshot](milestones/v10-recovery-snapshot/RECONCILIATION.md).
- One source-bound `cmake --workflow --preset ci` run passed 728/728 tests and generated the library, runner, and libretro packages. No new dependency, maintained CI lane, or public ABI change was added.
- Five inherited prohibitions remain unverified with human review recommended; WR-01 remains an open documentation/comment warning. No waiver, public package release, or v10 tag is claimed.
- A later transfer audit found the MMC2 product files already present on the local Phase 28 branch. Current GitHub `main` was a separate, older release baseline and needed a new reviewed port scope. Dirty checkout ownership remained unrelated and all edits were preserved.

## Lessons carried forward

- `--ws mmc2` selects planning state, not a Git checkout. Check the repository root and branch before executing a phase command.
- Run the smallest source-bound preflight and focused controls first, then use the standard full workflow once. Avoid custom recovery wrappers that reinterpret CTest registration metadata or turn an unrelated recorder mismatch into a false acceptance failure.
- A stopped attempt stays terminal. Diagnose the cause, preserve its record, and create a separately reviewed scope only when new runtime work is justified; never quietly retry it under another label.
- Refresh phase verification after editing covered acceptance or summary records. This metadata-only refresh does not require rerunning CI when the code candidate is unchanged.
- The provider receipt ties a published package/source/build to its versioned profile and licensed scenario/use terms. It is not itself a license or an AccuracyCoin test; those gates remain separate from MMC2 acceptance.
- Verify the actual upstream release target as well as the local primary branch before transferring work. A local branch containing the feature does not mean GitHub `main` contains it; do not port across compatibility baselines by wholesale cherry-pick or disturb unrelated dirty work.

---
