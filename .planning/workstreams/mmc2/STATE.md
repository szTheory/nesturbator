---
gsd_state_version: "1.0"
milestone: v15
milestone_name: Compatibility blockers and test productivity
current_phase: 34
current_phase_name: Compatibility blockers and test productivity
status: ready_for_verification
stopped_at: Completed 34-08-PLAN.md; v0.1.23 published and verified
last_updated: "2026-12-11T13:24:16.314Z"
last_activity: 2026-12-11
last_activity_desc: v0.1.23 published immutable with 20 verified assets; Phase 34 is 8/8 plans complete
state_head: fdbadc6af056ff334a73a41ae04d53af2ffdd4af
progress:
  total_phases: 1
  completed_phases: 1
  total_plans: 8
  completed_plans: 8
---

# Project State

## Project Reference

v14 shipped as v0.1.22 and is archived: [v14 roadmap](milestones/v14-ROADMAP.md), [v14 requirements](milestones/v14-REQUIREMENTS.md) and [v14 audit](milestones/v14-MILESTONE-AUDIT.md). v13 is archived too: [v13 roadmap](milestones/v13-ROADMAP.md), [v13 requirements](milestones/v13-REQUIREMENTS.md) and [v13 audit](milestones/v13-MILESTONE-AUDIT.md).

See the [shared project](../../PROJECT.md), [roadmap](ROADMAP.md) and [product roadmap](../../PRODUCT-ROADMAP.md).

**Core value:** Console behavior reproduced identically across platforms by a small MIT-licensed C core.
**Current focus:** Phase 34 — Compatibility blockers and test productivity

## Current Position

Phase: 34 (Compatibility blockers and test productivity) — COMPLETE, released v0.1.23
Plan: 8 of 8 — both tasks complete
Status: Ready for verification
Last activity: 2026-12-11 — Completed quick task 261211-ajz: CI docs-only fast path, Intel hash-only PR lane with nightly full suite, and bounded release attestation retries

Progress: [██████████] 100%

## Performance Metrics

v15 has no execution plans or product measurements yet. The new cartridge,
cheat and rendering tests must preserve every required gate and existing limit.
The deferred self-proving performance gate is not part of this scope.

**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| *(none yet)* | | | |
| Phase 34 P01 | 15 min | 3 tasks | 6 files |
| Phase 34 P04 | 51 min | 3 tasks | 3 files |
| Phase 34 P02 | 17 min | 3 tasks | 10 files |
| Phase 34 P03 | 21 min | 3 tasks | 4 files |
| Phase 34 P05 | 21 min | 1 tasks | 10 files |
| Phase 34 P06 | 12 min | 2 tasks | 6 files |
| Phase 34 P07 | 31 min | 1 tasks | 13 files |
| Phase 34 P08 | 25 min | 2 tasks | 6 files |

## Accumulated Context

### Decisions

- v15 commits the two cartridge blockers (StarTropics MMC6 in-session RAM and legacy iNES MMC2 Punch-Out!!), Game Genie/libretro cheat support, and the Shatterhand and R.C. Pro-Am II rendering triage, plus qualification, documentation and CI timing. All eleven requirements (CART-01..04, CHEAT-01..02, RENDER-01..02, QUAL-04, DOC-04, TUNE-14) map to Phase 34 exactly once.
- Preserve the AccuracyCoin pin (`6bee919529289c555803b612b8c9e4f7eaaeeabb`) and historical campaign records as supporting evidence; do not move the pin or protected inputs. Use owned fixtures only; no protected fixture bytes and no unlicensed/unmanifested ROMs.
- Retain ABI 1 and the no-converter refusal policy. Derive behaviour revision and state format from the revalidated source baseline; do not inherit earlier candidates' identity.
- No new dependency, CI lane, API/ABI change or broad optimization. Prefer adapter-level cheat handling; any intentional hash change must be explained and re-pinned.
- StarTropics: the immediate MMC6 fix is the iNES 1 mapper 4 RAM protect behavior (keep RAM enabled) or an explicit MMC6 profile; the in-session loss is separate from battery persistence. Punch-Out!!: accept the legacy iNES mapper 9 shape only; PAL remains out of scope. Game Genie: verify a known code end to end, including disabled restoration.
- v14 shipped v0.1.22 at `bc93e10` with ABI 1, behaviour revision 17 and state format 7; the 128 PASS / 18 FAIL / 5 DRAW campaign at the pinned ROM is the governing baseline.
- After v15, the CPU bus cluster and the deferred AccuracyCoin PPU rows remain candidates; RM-015 remains conditional on native-vs-host triage.
- 2026-12-10 smoke: the owner reports Marble Madness timer fonts render correctly on the released v0.1.22 core via Steam Deck/ES-DE. Recorded in `playtesting/2026-12-10-marble-madness-timer-smoke.md`; this is a positive named-scene signal, not a causal attribution.
- 2026-12-10 smoke: the owner still sees Mega Man 3 crowded/damage slowdown; a public longplay shows the same, so it is classified as likely original game-side slowdown, not a core fault. The longplay is a reference, not a hardware oracle.
- 2026-12-10 investigation: the current mainline is NTSC-only. v8 PAL was an unreleased branch; the v11 MMC2 port refused PAL/dual-region headers and did not import the region API. RM-005 is parked in the product roadmap. StarTropics name loss is the MMC3 `$A001` RAM-protect interpretation of MMC6's enable value. The owner wants the original Punch-Out!! iNES mapper 9 image accepted; legacy header acceptance is separate from PAL. R.C. Pro-Am II artifacts need a PAL/native-frame comparison. See `playtesting/2026-12-10-rc-pro-am-ii-and-punch-out-investigation.md` and `playtesting/2026-12-10-steam-deck-handoff-investigation.md`.
- [Phase 34]: iNES 1 mapper 4 maps its 8 KiB PRG RAM unconditionally; NES 2.0 MMC3 keeps exact $A001 enable and write-protect gating
- [Phase 34]: Mapper 9 validation removes only the NES 2.0 term from the trainer check; the 128 KiB PRG/CHR, no-RAM, submapper-0 profile is unchanged
- [Phase 34]: The battery relaunch oracle transfers bytes only through nesturbator_get_memory, matching the host persistence contract
- [Phase 34]: The IRQ split fixture starts on the pre-render line so the shifters prefetch; the $C000 latch fires on line L-1 and the split lands on L+1
- [Phase 34]: Shatterhand Stage 1 is host presentation: native frames show no fixed or drifting split while the host clip tears
- [Phase 34]: R.C. Pro-Am II is PAL timing: Mesen2 2.1.1 forced NTSC matches the Nesturbator HUD boundary and forced PAL moves it; the Model Shop was not reachable from reset
- [Phase 34]: The cheat table is host configuration, not save-state content: reset and state load keep it, a successful load and unload clear it, and setting it moves no state byte
- [Phase 34]: nesturbator_set_rom_cheats validates the whole table before writing any state, so a refused call leaves the previous table in force
- [Phase 34]: The substitution covers the three CPU read-cycle sites only; the mapper write-cycle bus-conflict read and the raw page-table read stay original
- [Phase 34]: The libretro adapter parses Game Genie text and the core substitutes: the adapter includes only the public header and rebuilds the compact table in ascending index order
- [Phase 34]: A refused cheat logs exactly one RETRO_LOG_WARN line naming the frontend index and leaves the previous slot and output unchanged
- [Phase 34]: The private real-ROM confirmation used the published NNOZAZPE Punch-Out!! code on the Punch-Out!! (Europe) image: the title screen appears immediately and clearing the code restores the exact no-cheat sequence
- [Phase 34]: Behaviour revision 18 records the iNES 1 mapper 4 always-enabled 8 KiB PRG RAM; state format stays 7 and ABI stays 1
- [Phase 34]: Plan 04 landed no PPU correction, so the revision bump moved only the twelve state/* hash rows; no frame or audio row changed
- [Phase 34]: Provider wrong-value controls moved from 18 to 19 so each still detects its intended mismatch
- [Phase 34]: The .info and README keep the NES 2.0 MMC2 clause form while the header keeps NES 2-format, so each carrier's info-guard expectation stays exact
- [Phase 34]: The broad_mmc2_submapper self-test mutation now replaces NES 2.0 submapper 0 with NES 2.0 submapper 0 or 1, because the old submapper 0 only literal no longer exists
- [Phase 34]: Game Genie is documented through the libretro cheat callbacks with no cheats capability key, because the info guard rejects unknown capability keys
- [Phase 34]: The exact candidate is eb5df66: the full local ci workflow with FULL=ON passes 707/707 in 400 s and the AccuracyCoin report digest stays f690adba
- [Phase 34]: Plan 04 landed no PPU correction, so the non-target AccuracyCoin delta is empty and no disposition row changed
- [Phase 34]: timing_change: none; the local critical path is the required retroarch-session coverage and no same-source safe saving exists
- [Phase 34]: The macOS-only abi.undefined_symbols failure is the documented Apple stack-protector limitation; abi.float_scan passes and hosted Linux remains the authority
- [Phase 34]: Two Rule 1 fixes: the oversized cheat-size test now uses an in-bounds buffer, and earlier phase sources were formatted with clang-format 18 with NES 2-format comments
- [Phase 34]: v0.1.23 published immutable from 6d7ed21 on release-source attempt 3: 18 archives, SHA256SUMS and the provider receipt all match workflow-derived digests; ABI 1, revision 18, state format 7

### Pending Todos

- Three proposed testing TODOs remain deferred and presence-only: reproducible owned property tests, scoped nightly mutation testing, deterministic runner signal checks.

### Blockers and Preserved Stops

- No historical CI, campaign, profiling or recovery attempt may be restarted. D-39/28-18, spent capture-3, candidate-only capture-4, the retired APU route, the old Plan 62/63 receipt attempt and the interrupted campaign retain their stops.
- The v14 R-33-03 3.50% performance exception was removed in PR #96; the +1% gate applies to v15 work. The v13 closeout acknowledged two historical Phase 21 deferred items; 15 earlier acknowledgements remain carried forward.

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

Last session: 2026-12-11T11:34:21.779Z
Stopped at: Completed 34-08-PLAN.md; v0.1.23 published and verified
Resume file: None

Working checkout: `gsd/phase-34-compatibility-blockers-and-test-productivity` at `16bda68`. Phase 34 plans are `34-01` through `34-08`; all eight are complete and `v0.1.23` is published. The phase branch is not on `main` (PR #99 was squash-merged), so the phase evidence lands on `main` through a docs-only PR.

Next command: `$gsd-verify-work 34` to validate the phase against the published release and the recorded evidence. You can clear context first; the evidence is in `phases/34-compatibility-blockers-and-test-productivity/34-RELEASE.md` and `34-HOSTED.md`.

## Operator Next Steps

- Run `$gsd-verify-work 34`, then `$gsd-complete-milestone` to close v15. Recommendation: verify first, then close the milestone; the release itself is published and immutable.
- Land the Phase 34 evidence on `main` through a docs-only PR if it has not merged yet; no source change is needed because PR #99 already squash-merged the implementation.

### Blockers

- None. The release-source transparency-log `500` was resolved by the authorized targeted `publish` retry, which published `v0.1.23` on attempt 3 with all 20 assets verified.

### Quick Tasks Completed

| # | Description | Date | Commit | Directory |
|---|-------------|------|--------|-----------|
| 261211-ajz | CI efficiency: docs-only fast path, Intel hash-only PR lane with nightly full suite, bounded release attestation retries | 2026-12-11 | fdbadc6 | [261211-ajz-ci-efficiency-add-a-docs-only-fast-path-](./quick/261211-ajz-ci-efficiency-add-a-docs-only-fast-path-/) |
