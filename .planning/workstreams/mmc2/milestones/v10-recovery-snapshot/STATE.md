---
gsd_state_version: "1.0"
milestone: v10
milestone_name: Bounded MMC2 mapper 9
current_phase: 29
current_phase_name: Bounded MMC2 banking and continuation
status: "Stopped: Plan 29-04 supplied-root guard failure"
stopped_at: Plan 29-04 stopped after the supplied-root guard rejected the executor checkout
last_updated: "2026-11-17T17:22:17Z"
last_activity: 2026-11-17
last_activity_desc: Execute-phase request held at the existing Plan 29-04 root-pin stop; no dispatch or checks ran
state_head: 7849d319538cceadea053e1cf6f208278e95dfb8
progress:
  total_phases: 1
  completed_phases: 0
  total_plans: 4
  # Three plans have summary records; only 29-01 and 29-02 are accepted. 29-03's CI failure is not a pass.
  completed_plans: 3
  percent: 0
---

# Project State

## Project Reference

See: [shared project](../../../../PROJECT.md), [v10 requirements](../v10-REQUIREMENTS.md) and [v10 roadmap](../v10-ROADMAP.md).

**Core value:** Console behavior reproduced identically across platforms by a small MIT-licensed C core.
**Current focus:** Phase 29 — Bounded MMC2 banking and continuation

## Current Position

Phase: 29 (Bounded MMC2 banking and continuation) — execution stopped at the supplied-root guard
Plan: 3 of 4 plans have summaries; 29-04 remains incomplete
Status: Phase 29 is open; no focused checks or full CI ran in this attempt
Last activity: 2026-11-17 — preserved the initial read-only recovery snapshots

Progress: [░░░░░░░░░░] 0%

## Performance Metrics

- Total plans completed: 2
- Average duration / total execution time: 55.5 min / 111 min
- Recent trend: Plan 29-03 passed the 22-test dev-check in 0.95 seconds on `1f5a510`; full CI on `dce7467` passed 725/728 in 428.68 seconds and stopped at three protected/pre-existing residuals

| Phase | Plans | Total | Avg/Plan |
|-------|-------|-------|----------|
| 29 | 2/4 | 111 min | 55.5 min |
Plan 29-03 attempt: three task deliverables executed across five commits; not counted as a completed plan because the required full-CI gate is red.
Plan 29-04 is the sole remaining recovery plan. It passed independent plan review and is ready in computed wave 4; its focused preflights precede the single normal post-wave full-CI gate. This planning step did not run acceptance.
**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 29 P01 | 80min | 3 tasks | 20 files |
| Phase 29 P02 | 31min | 3 tasks | 8 files |
| Phase 29 P03 | 61min | 3 tasks | 12 files |

## Accumulated Context

### Decisions

- One cohesive Phase 29 owns MMC2-01 through MMC2-06; Phase 28 remains v9-owned. Granularity: coarse; sequential project-wide IDs.
- D-01 through D-05 define the accepted profile and adopted MMC2 reference model. The full 16-byte trigger ranges and read-before-update order remain T2/secondary-reference evidence, not hardware verification. Execute the bounded source/parser preflight before assertions; if the pinned source remains unavailable, follow the locked model, and stop for owner review if accessible evidence contradicts it. See [phase research dispositions](../../phases/29-bounded-mmc2-banking-and-continuation/29-RESEARCH.md#research-question-dispositions).
- Use owned generated markers, native-state continuation and matching video/audio across library, runner and libretro. Frame-only adapter parity does not prove audio parity.
- No Punch-Out!! compatibility, LibFuturo/Playstead unblock claim, new dependency, maintained CI lane, public ABI change or performance route is selected.
- [Phase 29]: Admit only NES 2.0 mapper 9/submapper 0 with exact 128 KiB PRG/CHR ROM and no declared RAM, trainer, battery, or four-screen.
- [Phase 29]: Record mapper state with behavior revision 18 and state format 7 while retaining ABI 1 and the adopted T2 evidence limit.

### Pending Todos

None added by roadmap creation.

### Blockers/Concerns

- Plan 29-04 stopped at the supplied-root guard: the executor ran its guard from a different checkout than the pinned Phase 29 worktree, so the root comparison failed before any CMake control. No source files changed; no focused test, build, full CI, or package step ran. Preserve the initial read-only snapshots under ignored build/phase29-ci-recovery/ and do not resume this reviewed execution. source-before.json SHA-256: 4c34ec01afde22679a07a635f5164872d256abf8ad69223ed2769c69c9acbd8c; original-fingerprint.cmake: 50ee2b89232a852a2c8517ec449c91f00f2f089ea17aeadaf6c6fe497a7d5680; protected snapshots match their planned digests: 29-ACCEPTANCE.before 0fc295e7d3125cc3a6c227d07dec142aab3aacf29a5e104eb79d7ab89fc0b387, 29-03-SUMMARY.before 57f2651038e4a23278166bdaee7a6abb1ab4156adfd394243540baae780b581b, and baseline-metadata.before 45e3681656a5a0fee6cb4d67a78d6c24790042cfa2f59a7942990447e6a0d239. A fresh reviewed recovery scope is required; the spent dce7467 result remains unchanged.

- Plan 29-01's bounded source/parser preflight and implementation are complete. Keep D-03's full `$0FD0-$0FDF` row as adopted T2 evidence, not hardware verified; no additional source requests are authorized or needed.
- RM-017 remains Immediate and blocked in [coordination context](../../../../../docs/coordination/milestone-context-2026-11-03.md). D-39/28-18 is terminal, 28-06 stays blocked, capture-3 is spent and capture-4 is untouched/candidate-only. The retired APU route and older interrupted campaign remain stopped. No action is needed to preserve these stops.
- Existing required acceptance and release gates remain; this workstream provides no substitute evidence or retry authority for v9.
- 29-01 source/parser preflight: two bounded GETs returned NESdev MMC2 revision 22483. The captured excerpt names $0FD8 as a latch-0 trigger without saying it is exclusive; this does not contradict D-03's adopted $0FD0-$0FDF row and does not establish its full width. Keep D-03 as T2 profile evidence, not hardware verification. A further browser-adapter open failed without content and is recorded in the execution resume; make no more source requests.
- 29-02: the watched callback and direct marker tests passed; `cmake --workflow --preset dev-check` selected 21 tests and completed in 6.04 seconds. The full CI was not repeated; retain its three known failures below.
- Full CI: accuracycoin.input_fingerprint rejects the protected baseline (56 inputs/hash 9461d786...) against the current 57-input source (hash 0afa4a1e...). Keep the baseline and campaign evidence unchanged; this is not an MMC2 implementation failure.
- Full CI: accuracycoin.activation rejects the same protected source fingerprint. Do not re-anchor AccuracyCoin metadata or campaign evidence within Phase 29.
- Full CI: provider.receipt.controls requires the pre-existing deleted .planning/phases/28-qualified-nes-gameplay-package/28-09-BASELINE.json. Preserve that unrelated deletion and the v9 receipt gate; this is not an MMC2 implementation failure.
- Plan 29-03's one required full `cmake --workflow --preset ci` ran on `dce74670807cda51d813f0219df78816a08d6144`: configure/build passed; CTest passed 725/728 in 428.68 seconds. It failed `accuracycoin.input_fingerprint` and `accuracycoin.activation` because the protected baseline is 56 inputs/hash `9461d786...` while current source is 57 inputs/hash `0afa4a1e...`, and failed `provider.receipt.controls` because the preserved Phase 28 `28-09-BASELINE.json` deletion leaves its accepted inventory incomplete. The package step did not run. Do not re-anchor protected metadata, restore the unrelated deletion, retry full CI, or mark Plan 29-03/Phase 29 complete.
- All six MMC2 requirement-specific tests and documentation checks are marked complete from Plans 29-01/02 and final focused Plan 29-03 checks. This requirement-level status does not close the halted Plan 29-03 or Phase 29: the separate required full-CI gate is still red.
- Plan 29-04 preserves the historical full-CI attempt, fixes the AccuracyCoin current-source binding and owned receipt selector control, then hands exactly one fresh `cmake --workflow --preset ci` to execute-phase Step 5.6 after its focused preflights. The plan checker passed all 17 trackable decisions; the scheduler reports only 29-04 runnable. No tests, builds, or CI ran during planning.
- Post-CI commits `cef3adc` and `1f5a510` add the visible FE tile/header revision note and correct the marker explanation. Final source `1f5a510646e0c05e03b9b9b5495003a4e513a4aa` passed `dev-check` 22/22 in 0.95 seconds, including `core.mapper_mmc2`, `libretro.mmc2.parity`, and C/C++ header checks. This focused evidence does not replace full CI on the final source.
- RM-017 remains Immediate and blocked pending the authorized package-only release route. D-42 authorizes one separate candidate from base `b25146c6efaac41c58f60555f59f0fe79a90ca68`; it does not reopen terminal D-39 or change MMC2's full-CI stop. Nesturbator owns the package/source/build identity, truthful NTSC profile, DABG evidence and provider checks; exact-candidate and resulting-main CI must pass. LibFuturo owns the relocated installed-consumer proof, NES host and gameplay acceptance. MMC2/Nightly does not unblock the route or establish Playstead acceptance.

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| Inherited | Existing project audit debt and evidence limits | Preserved in [product roadmap](../../../../PRODUCT-ROADMAP.md#unresolved-debt-and-delivered-tune-up); not re-scoped here | 2026-11-09 | v10 |

## Session Continuity

Last session: 2026-11-17T17:22:17Z
Stopped at: Plan 29-04 remains halted at the supplied-root guard; this execute-phase invocation preserved the stop and ran no checks

Next command: $gsd-discuss-phase 29 --ws mmc2
Next actor: Owner
Next action: Start a fresh, bounded recovery discussion for the executor root-binding failure. Do not re-dispatch Plan 29-04 under the current reviewed scope. Preserve the ignored snapshots in build/phase29-ci-recovery/; their hashes are recorded above. The historical dce7467 full-CI result remains spent, and no new full-CI attempt was launched.
Context may be cleared before that discussion; read this state, 29-CONTEXT.md, 29-04-PLAN.md, 29-03-SUMMARY.md, and 29-ACCEPTANCE.md.
Resume file: .planning/workstreams/mmc2/phases/29-bounded-mmc2-banking-and-continuation/29-CONTEXT.md
