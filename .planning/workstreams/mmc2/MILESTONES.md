# Milestones

## v14 Bounded OAM evaluation accuracy (Shipped: 2026-12-10)

**Phases completed:** 1 phases, 6 plans, 2 tasks

**Key accomplishments:**
- R-33-04 isolated the perf harnesses from the production allow file; the exact candidate passed every required hosted gate, the allow entries were removed in a follow-up PR, and the normal release path published immutable `v0.1.22` with all 20 assets and the provider receipt verified.
- Behavior-preserving restructuring of the inlined PPU loop cut the OAM instructions-per-frame regression from about +5.6-6.0% to +2.8-3.0%, but the remaining `$2001` countdown and OAM2 work cost more than the +1% budget, so the bounded attempt reports a measured floor of about 1.8% and stops.

---

## v13 Complete NTSC DMA accuracy (Shipped: 2026-12-09)

**Phases completed:** 1 phases, 12 plans, 24 tasks

**Closeout:** `override_closeout`; two historical Phase 21 deferred items were acknowledged at this close (a WINDOWS.md ledger count mismatch and a local macOS nofp stack-protector note). Phase 32 verification passed 8/8 and the milestone audit passed 7/7 with integration INTEGRATED.
**Known verification overrides:** 2 newly acknowledged, 15 carried forward from a prior close (see STATE.md Deferred Items).

**Key accomplishments:**
- Revalidated the DMC write-landing retry path and corrected DMC DMA during OAM DMA so the overlap costs two cycles in the interior and one or three at the end while every OAM byte still transfers once and in order.
- Added a bounded one-shot DMC abort countdown and made explicit disable and implicit last-byte stops leave exactly one halted read with no sample fetch, while a CPU write suppresses the halt and loop/IRQ/enable behavior is preserved.
- DMC sample fetches now use the documented split register decode, so a fetch ending `$15`-`$17` hits `$4015`-`$4017` while the CPU is parked in `$4000`-`$401F`, with independent bus.unit controls and provider metadata repinned to ABI 1, behavior revision 13 and state format 5.
- Separate candidate acceptance that authenticates immutable AccuracyCoin history by digest and qualifies only a fresh exact-source report with all five targets, every protected PASS and explicit non-target dispositions.
- Frozen candidate `ac85db7` passed the cheap preflight and ran the full CI workflow under the 1800 s watchdog, but only 1 of 5 AccuracyCoin DMA targets passes, so qualification is blocked and no requirement is claimed.
- The corrected current-source candidate passed the full local workflow, the complete 17-job hosted candidate CI and the resulting-main CI, then the normal release-please path published immutable `v0.1.21` with 18 verified archives, `SHA256SUMS` and an attested provider receipt.
- Restored the DMC output unit's continuous silent eight-bit cycles and fresh-byte gating, so the pinned AccuracyCoin Test 9 sequence takes the four-cycle PUT-halt form and the final `$4000` open-bus read is 0 through the real CPU/DMC scheduler.
- Drove the OAM DMA arbiter from the global APU get/put phase, so the pinned DMC DMA + OAM DMA duration key `4,3,4,3,4,3,2,1,…,2,0,1,2,3,3,4,3,4,3,4,3` now reproduces through the real CPU, bus, DMC scheduler and output unit at all 32 offsets.
- The DMC reader stop now arms from the real next output boundary: a one-clock stop pre-arms the ordinary four-cycle PUT reload, a two-or-three-clock stop leaves the one-shot aborted halt, and only a write whose own cycle is the halt clock suppresses it, so the pinned Explicit DMA Abort key `4,4,4,4,4,4,3,4,1,1,0,0,0,0,0,0` reproduces through the real CPU, bus, DMC timer, output unit and `$4015` decode.
- The three pinned pre-1990 implicit-abort keys (0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0 / 0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0 / 0,0,0,0,0,0,0,0,0,0,4,4,4,4,4,4) reproduce through the real CPU, bus, DMC timer, output unit and non-looping completion path; the immediate-fresh-byte wrong model first differs at Loop3 offset 8, so the owned oracle rejects the later RP2A03G/H profile.
- Consolidated the post-correction compatibility identity to ABI 1, behaviour revision 16 and state format 6, and aligned every owned pin consumer, after deriving the revision from the three output-changing correction plans and excluding Plan 32-10's unjustified bump. No emulated behavior changed.
- The exact corrected candidate `1ce3401` passes the full local CI workflow with the full AccuracyCoin campaign enabled: 702/702 tests and package in 365 s under the 1800 s watchdog, all five DMA targets pass, all 20 protected PASS keys remain passing, and the halted 32-05 attempt is preserved byte-for-byte.

---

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
