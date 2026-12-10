---
gsd_state_version: "1.0"
milestone: v14
milestone_name: Bounded OAM evaluation accuracy
current_phase: 33
current_phase_name: Bounded OAM evaluation accuracy
status: complete
stopped_at: "Phase 33 complete: v0.1.22 published and verified; milestone audit next"
last_updated: "2026-12-10T04:05:00.000Z"
last_activity: 2026-12-10
last_activity_desc: Plan 33-05 completed; exact candidate merged, allow entries removed, v0.1.22 published and verified
state_head: bc93e10
progress:
  total_phases: 1
  completed_phases: 1
  total_plans: 6
  completed_plans: 6
---

# Project State

## Project Reference

v14 plans RM-018's bounded OAM evaluation cluster: `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address`, plus the recurring bounded SEED-006 CI/documentation review. Phase 33 is the single planned phase.

v13 shipped and is archived: [v13 roadmap](milestones/v13-ROADMAP.md), [v13 requirements](milestones/v13-REQUIREMENTS.md) and [v13 audit](milestones/v13-MILESTONE-AUDIT.md).

See the [shared project](../../PROJECT.md), [v14 roadmap](ROADMAP.md), [v14 requirements](REQUIREMENTS.md) and [product roadmap](../../PRODUCT-ROADMAP.md).

**Core value:** Console behavior reproduced identically across platforms by a small MIT-licensed C core.
**Current focus:** Phase 33 — Bounded OAM evaluation accuracy

## Current Position

Phase: 33 (Bounded OAM evaluation accuracy) — COMPLETE
Plan: 6 of 6 (all plans complete)
Status: Decision R-33-04 isolated the perf self-test and phase20/21 recomputation from the production allow file. The exact candidate `c74e161` passed all 17 required hosted jobs (CI `48458792916`; `perf` `ALLOWED` under R-33-03), merged as `1a9d7079`, and the resulting-main CI `48460667430` passed all 16 required jobs. The three temporary allow entries were removed in PR #96 (merged `7f68c8e`). The normal release path published immutable `v0.1.22` at `bc93e10` with all 20 assets, `SHA256SUMS`, attestations and the provider receipt verified by the plan's exact check. Phase verification then passed 19/19 must-haves with one recorded R-33-03 override; the verifier's three bookkeeping findings are fixed (OAM-06 checked, roadmap 6/6 and 33-05 complete, and the release ledger binds the real main run `48460667430` / head `1a9d7079`, with a corrected check re-verifying every stage and all 20 assets). Code review and the milestone audit are next.
Last activity: 2026-12-10 — v14 audit passed 9/9 with one accepted performance override; code review and docs publication next

Progress: [██████████] 100%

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
| Phase 33 P06 | ~55m | 1 task | 3 files |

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
- [Phase 33]: Plan 33-05 task 1 passed the local hygiene, archive and install-line checks on exact candidate 2ef5c2a. The published candidate 9c5c0b9 (PR #94, CI run 48431868701 attempt 1) passed 15 of 17 required hosted jobs, including all six platform builds, hash equality and both no-FP lanes, but failed the required perf gate with +5.60% to +6.03% instructions per frame. The candidate was not merged and no release was attempted; a bounded hot-path optimization decision is pending.
- [Phase 33]: Plan 33-06 moved the OAM2 overflow-latch clear into the existing dot dispatch (dots 63/255 in `background_access` case 6, dot 339 in the dummy fetch), moved the dot-257 OAM2 address reset into fetch offset 0, and computed the X-byte re-test address only on the fourth copy. The measured regression fell from +5.60/5.98/6.03% to +2.82/3.02/3.01% instructions per frame, with the campaign digest and all 704 tests unchanged. The +1% gate is still not met: the `$2001` countdown test alone is about 268,000 Ir/frame (1.10%), so the measured floor is about 1.8%. No allow-list entry, gate change, test removal or identity change was used. Evidence: `33-PERF-OPTIMIZATION.md`, `33-06-SUMMARY.md`.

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

Last session: 2026-12-10T04:05:00.000Z
Stopped at: Phase 33 complete and released as `v0.1.22`; milestone audit next
Resume file: None

Working checkout: `docs/v14-evidence-and-advice`, based on remote `main` at `bc93e10` (the release commit), carrying the final phase evidence, the restored sanitized playtesting files, and the verified owner-supplied cross-project advice. PR #94 and the release PR #95 are merged, and PR #96 removed the temporary allow entries.

Next command: `$gsd-audit-milestone` to audit v14 against its requirements before milestone closeout. You can clear context first; the phase evidence is in `33-05-SUMMARY.md`, `33-HOSTED.md` and `33-RELEASE.md`, and the advice verdicts are in `.planning/preparation/EMULATOR-LESSONS.md`.

### Blockers

- None. R-33-04 resolved the allow-entry/test interaction; the exact candidate passed all required hosted gates, the temporary allow entries were removed in PR #96, and `v0.1.22` is published and verified. Evidence: `33-QUALIFICATION.md`, `33-HOSTED.md`, `33-RELEASE.md`, `33-05-SUMMARY.md`.
- Plan 33-04 remains complete: the complete current-source campaign passes all three v14 targets and all five retained v13 targets, all 22 protected-union keys pass, every non-target delta is dispositioned, and the exact candidate passed the full local workflow with FULL enabled (704/704, 401 s). The 19 re-pinned `state/*` rows remain the expected consequence of format 7 and the four appended PPU bytes, not a determinism regression.
