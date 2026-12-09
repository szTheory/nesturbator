---
gsd_state_version: "1.0"
milestone: v14
milestone_name: Bounded OAM evaluation accuracy
current_phase: 33
current_phase_name: Bounded OAM evaluation accuracy
status: executing
stopped_at: Completed 33-04-PLAN.md
last_updated: "2026-12-09T23:22:37.297Z"
last_activity: 2026-12-09
last_activity_desc: Phase 33 plan 04 complete
state_head: bcfdd0412651bdc7b7d05cb5729605e60a4d1901
progress:
  total_phases: 1
  completed_phases: 0
  total_plans: 5
  completed_plans: 4
---

# Project State

## Project Reference

v14 plans RM-018's bounded OAM evaluation cluster: `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address`, plus the recurring bounded SEED-006 CI/documentation review. Phase 33 is the single planned phase.

v13 shipped and is archived: [v13 roadmap](milestones/v13-ROADMAP.md), [v13 requirements](milestones/v13-REQUIREMENTS.md) and [v13 audit](milestones/v13-MILESTONE-AUDIT.md).

See the [shared project](../../PROJECT.md), [v14 roadmap](ROADMAP.md), [v14 requirements](REQUIREMENTS.md) and [product roadmap](../../PRODUCT-ROADMAP.md).

**Core value:** Console behavior reproduced identically across platforms by a small MIT-licensed C core.
**Current focus:** Phase 33 — Bounded OAM evaluation accuracy

## Current Position

Phase: 33 (Bounded OAM evaluation accuracy) — EXECUTING
Plan: 5 of 5
Status: Ready to execute plan 33-05 (hosted qualification and release)
Last activity: 2026-12-09 — Phase 33 plan 04 complete

Progress: [████████░░] 80%

## Performance Metrics

v14 has no execution plans or product measurements yet. The bounded SEED-006
timing review must preserve every required gate and existing limit, and lands a
change only with before/after evidence.

The v13 release workflow remains bound to its exact candidate and does not
establish a new performance claim; historical attempt records remain bound to
their original candidates.
**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 33 P01 | 24 | 2 tasks | 4 files |
| Phase 33 P02 | 80m | 2 tasks | 6 files |
| Phase 33 P03 | ~40m (recovery) | 2 tasks | 21 files |
| Phase 33 P04 | 14m | 2 tasks | 5 files |

## Accumulated Context

### Decisions

- v14 commits RM-018's bounded three-row OAM cluster plus the recurring bounded SEED-006 CI/documentation review. All nine requirements (OAM-01..06, TUNE-12, DOC-02, QUAL-02) map to Phase 33 exactly once.
- Preserve the AccuracyCoin pin and historical campaign records. Use the pinned MIT AccuracyCoin ROM and owned fixtures only; no protected fixture bytes and no unlicensed/unmanifested ROMs.
- Retain ABI 1 and the no-converter refusal policy. Derive behavior revision and state format from the revalidated source baseline; do not inherit earlier candidates' identity.
- No new dependency, CI lane, API/ABI change or broad optimization. Any intentional hash change must be explained and re-pinned.
- v13 shipped RM-016 in immutable v0.1.21 at `846317f` with ABI 1, behavior revision 16 and state format 6; the 124 PASS / 22 FAIL campaign at `6bee919` is the governing baseline.
- After v14, prefer the PPU rendering reads cluster before the CPU bus cluster; RM-015 remains conditional on native-vs-host triage.
- [Phase 33]: Plan 33-01 corrected the primary OAM address walk: X re-test +1 then $FC from the X byte address, full-OAM2 Y miss +5 exact carry, 64 sentinel past $FF. Page 19 row 7 passes at 0x01; identity unchanged (33-03 owns it).
- [Phase 33]: Plan 33-02 added the secondary-OAM counter/latch, dots-321-340 readback with the first-empty-slot fallback, and the documented 3-dot $2001 render-enable effect delay (R-33-01). Page-22 rows 3-4 pass 0x01; 33-03 must serialize mask_pending/mask_delay and derive the format/revision.
- [Phase 33]: Plan 33-03 serialized oam2_addr/oam2_overflow and mask_pending/mask_delay with bounds and cross-field rules, removed the 33-02 load-path rebuild, and derived ABI 1 / behaviour revision 17 / state format 7 (formats 1-6 refused). In-flight save/load is proven at eight cutpoints including a pending $2001 transition; the 19 state hash rows were re-pinned with no frame/audio row change; the full local suite is 703/703. Plan 33-04 classifies the resulting AccuracyCoin row/hash dispositions.
- [Phase 33]: Plan 33-04 appended the three v14 targets and two guard keys to the mutable candidate gate and ran one complete campaign: 128 PASS / 18 FAIL / 5 DRAW, 22/22 pages, all eight targets and all 22 protected-union keys pass at source f5d46a1.
- [Phase 33]: The documented $2001 render-enable effect delay also fixes the non-target BG Serial In row, whose pinned test requires a 2-5 dot write delay; 23 non-target deltas are dispositioned with source-backed causes and no non-target pass-to-fail regression.
- [Phase 33]: The exact candidate 97f704c passed the full local workflow with FULL enabled (exit 0, 401 s, 704/704 tests, package complete); timing_change is none with the required retroarch-session critical path (272.52 s of 400.20 s).

### Pending Todos

- Three proposed testing TODOs remain deferred and presence-only: reproducible owned property tests, scoped nightly mutation testing, deterministic runner signal checks.

### Blockers and Preserved Stops

- No historical CI, campaign, profiling or recovery attempt may be restarted. D-39/28-18, spent capture-3, candidate-only capture-4, the retired APU route, the old Plan 62/63 receipt attempt and the interrupted campaign retain their stops.
- The v13 closeout acknowledged two historical Phase 21 deferred items; 15 earlier acknowledgements remain carried forward. Phase 32 carries two non-blocking tech-debt items: a dated coordination note says revision 17, and hosts hardcode state-header offsets without a compile-time binding.

## Deferred Items

Items acknowledged and deferred at milestone close, most recent first:

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | 21/deferred-items.md: WINDOWS.md ledger counts 18 frontmatter entries vs 17 JSON/table records; append refused | acknowledged | 2026-12-09 | v13 |
| deferred_items | 21/deferred-items.md: local macOS arm64 nofp rejected Apple stack-protector symbols; hosted nofp is Linux-only | acknowledged | 2026-12-09 | v13 |
| verification_gaps | 31/31-VERIFICATION.md | human_needed | 2026-12-07 | v12 |
| debug_sessions | entry-review-inhibition | verifying | 2026-12-07 | v12 |
| todos | 2026-10-26-add-reproducible-owned-property-tests.md | presence-only | 2026-12-07 | v12 |
| todos | 2026-10-26-evaluate-scoped-nightly-mutation-testing.md | presence-only | 2026-12-07 | v12 |
| todos | 2026-10-26-make-runner-signal-checks-deterministic.md | presence-only | 2026-12-07 | v12 |

## Session Continuity

Last session: 2026-12-09T23:22:37.281Z
Stopped at: Completed 33-04-PLAN.md
Resume file: None

Working checkout: primary checkout on `phase/33-oam-evaluation-alignment`; clean, with no extra worktrees.

Next command: `$gsd-autonomous --ws mmc2` — continues Phase 33 at plan 33-05, the hosted candidate/main/release qualification and publication step for the exact local candidate recorded in 33-QUALIFICATION.md.

### Blockers

- None blocking. Plan 33-04 is complete: the complete current-source campaign passes all three v14 targets and all five retained v13 targets, all 22 protected-union keys pass, every non-target delta is dispositioned, and the exact candidate passed the full local workflow with FULL enabled (704/704, 401 s). Plan 33-05 owns the required hosted candidate/main/release checks and publication; no hosted inference is made from the local pass. The 19 re-pinned `state/*` rows remain the expected consequence of format 7 and the four appended PPU bytes, not a determinism regression.
