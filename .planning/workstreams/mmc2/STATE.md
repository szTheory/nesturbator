---
gsd_state_version: "1.0"
milestone: v13
milestone_name: Complete NTSC DMA accuracy
status: Awaiting next milestone
stopped_at: Phase 32 complete — all phases complete
last_updated: "2026-12-09T15:08:20.271Z"
last_activity: 2026-12-09
last_activity_desc: Milestone v13 completed and archived
state_head: c10079f06ebd272e3c48362f290ee9c1c6536d38
progress:
  total_phases: 1
  completed_phases: 1
  total_plans: 12
  completed_plans: 12
  percent: 100
current_phase: 32
---

# Project State

## Project Reference

v13 is complete and archived: [v13 roadmap](milestones/v13-ROADMAP.md), [v13 requirements](milestones/v13-REQUIREMENTS.md) and [v13 audit](milestones/v13-MILESTONE-AUDIT.md). Next milestone planning starts with fresh requirements.

See the [shared project](../../PROJECT.md), [archived v12 roadmap](milestones/v12-ROADMAP.md), [archived v12 requirements](milestones/v12-REQUIREMENTS.md), [v12 audit](milestones/v12-MILESTONE-AUDIT.md), [v12 product roadmap](milestones/v12-PRODUCT-ROADMAP.md), [v12 milestone context](milestones/v12-MILESTONE-CONTEXT.md), [archived v11 requirements](milestones/v11-REQUIREMENTS.md),
[archived v11 roadmap](milestones/v11-ROADMAP.md) and [v11 handoff](V11-HANDOFF.md).

**Core value:** Console behavior reproduced identically across platforms by a small MIT-licensed C core.
**Current focus:** Planning the next milestone

## Current Position

Phase: Milestone v13 complete
Plan: —
Status: Awaiting next milestone
Last activity: 2026-12-09 — Milestone v13 completed and archived

## Performance Metrics

v13 has twelve execution plans and no product measurements yet. The bounded timing
review belongs to Phase 32 and must preserve required gates and existing limits.

No new v12 performance budget or benchmark was established. The functional
release workflow remains bound to its exact candidate and does not establish a
performance claim; historical attempt records remain bound to their original
candidates.

## Prior recovery discussion that approved the reader repair

The original post-merge reader failure remains terminal and unchanged. The
retained run observation has an empty pull_requests array, and the pre-merge
evidence has no saved PR 76 run association. Read-only GitHub queries returned
one commit-associated PR 76 with the expected head, base, merge commit and title;
the separate PR detail reported merged: true. Using those records to link the
successful run is an evidence substitution, not a recovered pre-merge field.
The owner directly approved that substitution and exact repair scope by invoking
`$gsd-autonomous --ws mmc2` after the reviewed addendum was presented.

The [recovery addendum](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-04-READER-REPAIR.md)
passed independent review at SHA-256
6e90532cde7cfee6859719861528d910fd26036800b39f3c59e5d7ad75c9943f. It proposes
a strict release-only fallback, regression controls, a source PR, release-neutral
merge gates, bounded CI and one supplemental v0.1.15 reader observation plus
the outstanding asset checks. The original reader, tag, candidate, release
evidence and pre-merge proof remain immutable. Rights and receipt work still
require their existing separate approval.

The CI timing review found no safe hosted work to remove: Release took about
13.5 minutes, Nightly about 14 minutes, and the Nightly randomized suite was the
longest job. The CI/CD policy and project instructions now require timing
review and explain when local act replay is useful. No CI run, test, release
action or source change was started in this discussion.

## Accumulated Context

### Decisions

- The owner approved all seven v13 requirements, skipped broad ecosystem research and approved the single Phase 32 roadmap. DMA-05 through DMA-08, TUNE-11, DOC-01 and QUAL-01 each map to Phase 32 exactly once. Revalidate live main and its saved-state layout during discussion and before source edits; do not inherit PR #63's compatibility version or passing results.
- After the AccuracyCoin activation/fingerprint gate was inspected, the owner approved a narrow candidate-acceptance addition within the existing checks. Preserve the historical binding record, pin, fixture bytes, scoreboard, report and campaign input procedure; bind the fresh candidate report to exact source, require complete row classification, all five DMA targets and all protected PASS keys, and surface any non-target row changes for disposition. This adds no CI lane, dependency or ROM bytes.
- The owner accepted the recommended DELIVERY-01 closeout override on 2026-12-07: earlier source-bound local qualification plus later exact hosted candidate/main/release evidence may close v12 while DELIVERY-01 remains partial. The raw `31-VERIFICATION.md` stays `human_needed`; this is not proof of a local full workflow on PR #79's receipt candidate.
- The owner approved v13 to re-derive and qualify RM-016's five failing DMA behaviors against current source. The exact v0.1.20 campaign (run 47748491756, source `939bfbed1c72586fa101959794b60039f31754e8`) has 119 PASS / 27 FAIL across 146 scored rows; all five target rows fail. PR #63 remains an open, 136-commits-behind candidate and its old passing rows do not qualify current source. Review current saved-state layout/version before implementation; preserve no-converter refusal, public APIs, protected passes and historical stops. SEED-003 accuracy and SEED-006's bounded review of measured, safe CI savings/docs are included.
- The v12 artifact audit acknowledged five open items as deferred: DELIVERY-01's verification gap, `entry-review-inhibition` (`verifying`), and three pending testing TODOs. Two items acknowledged at v11 remain carried forward. Source artifact contents and verdict statuses remain unchanged.
- v0.1.20 is the provider release for the v12 handoff. LibFuturo's current Phase 12 roadmap/addendum names v0.1.20, while `NesturbatorReleasePackage.cmake` still pins v0.1.15; package refresh and consumer qualification remain LibFuturo-owned. No LibFuturo files or shared Nesturbator source checkout are required, and routine provider facts do not warrant contacting its LLM/session.
- Historical v11 work completed Phase 30 and published v0.1.14; its next-step instructions are superseded by v12. The owner selected the provider-side RM-017 handoff for v12 and requested autonomous continuation through the workflow, subject to the exact-plan approval gate and preserved stops.
- v12 is limited to a coherent version-bound NTSC/DABG provider contract, the bounded MMC2 `.info` correction plus regression check, a patch release through normal gates, and a fresh post-publication provider receipt. Expect v0.1.15 from current v0.1.14, but let the release tooling establish the actual version.
- The latest exact Nesturbator main/release identity is `bf9aacb3244ea40b2c2afb62651ef063c7452c1f` / v0.1.14, with ABI 1, behavior revision 10, state format 4. Its machine profile is current, while the human-readable provider/gameplay guides are stale at v0.1.12/revision 9/state format 3 and `.info` omits MMC2.
- The existing DABG source/ROM route is the selected admitted Zlib-licensed scenario. Apply SEED-261009-zs2's gameplay predicates to that route without adding a LibFuturo host or Playstead claim.
- Build from freshly revalidated live main in a clean isolated Phase 31 worktree. Preserve the dirty Phase 28 checkout, existing candidate worktrees, Phase 29 prohibition, and all terminal Phase 28 receipt, D-39 and campaign attempts. The Plan 62/63 receipt authorization and identity are not reusable; the new receipt route needs exact bounds and a fresh identity in the reviewed plan.
- LibFuturo main `fa1908a9831354cb325f9480be0559d7c5dca687` has no relocated installed NES consumer, NES host or gameplay acceptance. Those remain downstream-owned. v12 supplies provider evidence only.
- Phase 31 owns all six v12 requirements. The release and its post-publication receipt form one deliverable. The receipt execution needs direct approval of its exact reviewed one-shot plan.
- The owner directly approved the reviewed Plan 31-03 and reader-repair addendum by invoking `$gsd-autonomous --ws mmc2`. The earlier CTest discovery and interpreter guards were resolved; the source repair merged and its Release/main CI/Nightly gates passed. The latest Plan 31-03 Task 3 preflight is now stopped because pinned proof logs are missing and a re-fetched log hash differs. See the latest checkpoint below. Plan 31-04 receipt/rights work remains separately gated and is not authorized by this recovery.
- The frozen Phase 31 candidate is `cf70498ec7766ee5ccbf1523b269bf5597b70b61` / tree `5ca9a3bd3dab854e88ba446aa57ca259ddb65d6a`. Local `cmake --workflow --preset ci` passed all 702 tests and all three local package checks.
- PR 75's source-bound candidate evidence snapshot is retained as build/phase31-evidence-repair-01/release-evidence-before-main.json (SHA-256 febffffa8e0c4b7540ca7051b7e6952a3c69bf85c413b1ef6aeb840e95dd3406). The later complete pre-merge release evidence is release-evidence.json (SHA-256 5bb9efee974853b770211a65e0cc9e08d9ebab6877103f2569250f7bb972e5aa). CI run 44759035464 attempt 1 and title run 44759036094 attempt 1 passed on the exact candidate; PR 75 merged as 59b458f2e0d1ed611571ba440fb0acecf3c4abe4 after an exact-head/base/check review.

<details>
<summary>Historical v11 decisions and verification</summary>

- One cohesive Phase 30 owns MMC2-07 through MMC2-12. Continue project-wide numbering; Phase 28 remains v9-owned and Phase 29 remains the archived v10 outcome.
- The read-only opening review observed live GitHub `main` at `8923b66cca16739c5b402643798515cf5537ae22`, release 0.1.13, behavior revision 9, state format 3, ABI 1. Local `origin/main` was stale. Revalidate the live head before planning the source delta and before source work.
- For that reviewed baseline, the minimal compatibility result is behavior revision 10 and state format 4 with ABI 1. Re-evaluate if main moves; never copy v10's revision 18/format 7 blindly.
- Port only the owned MMC2 implementation, fixtures, necessary integration/compatibility changes and matching public documentation. Use a clean exact-main phase worktree, preserve unrelated dirty work, and carry the selected planning records deliberately. `--ws mmc2` chooses state relative to the current checkout; it does not switch Git checkouts.
- Retain the v10 exact profile and adopted secondary-reference latch model. Use direct markers, native continuation and actual video/PCM parity through all three deliverables. No title, silicon or broad mapper claim is selected.
- Use cheap source-bound consistency and focused checks before the standard full workflow. Preserve required coverage, test/resource caps and protected AccuracyCoin evidence. Inspect available CI timing for useful improvements; no new dependency, lane or general optimization is selected.
- Phase 30 discussion revalidated live `main` at `8923b66cca16739c5b402643798515cf5537ae22` with the expected rev9/state3/ABI1 compatibility contract; the isolated branch is pinned to that exact head. The selected minimal port remains rev10/state4/ABI1.
- Phase 30 plan review passed for three sequential plans in waves 1–3, with all six requirements covered, no human checkpoint, under-15-file plan scopes, and one full CI workflow after all implementation/evidence edits. See [30-01](milestones/v11-phases/30-mmc2-mainline-compatibility-and-delivery/30-01-PLAN.md), [30-02](milestones/v11-phases/30-mmc2-mainline-compatibility-and-delivery/30-02-PLAN.md), and [30-03](milestones/v11-phases/30-mmc2-mainline-compatibility-and-delivery/30-03-PLAN.md).
- The current local CI preset does not enable the target's full AccuracyCoin campaign by default. Configure it on before running the unchanged standard workflow, and adapt only the exact source-closure admission needed for MMC2 while preserving historical evidence and same-run source fingerprinting.
- Plans 30-01 and 30-02 are implemented and summarized in [30-01](milestones/v11-phases/30-mmc2-mainline-compatibility-and-delivery/30-01-SUMMARY.md) and [30-02](milestones/v11-phases/30-mmc2-mainline-compatibility-and-delivery/30-02-SUMMARY.md). Focused core tests, three-client parity, provider controls and state-format checks passed. Existing-board state payloads matched after a version/revision/CRC transform; other pinned output rows stayed unchanged. No full workflow had run at the time Plan 30-02 completed.
- The initial Plan 30-03 `cmake --workflow --preset ci` ran on 2026-11-19 and failed during build in 0.971 seconds: `tests/header/header_c.c` and `tests/header/header_cxx.cpp` asserted state format 3 while the public contract is format 4. No full CTest or package stage ran. Evidence is retained in the [30-03 checkpoint](milestones/v11-phases/30-mmc2-mainline-compatibility-and-delivery/30-03-SUMMARY.md).
- The owner authorized one follow-on full workflow. It completed 702 CTest entries in 388.8 seconds, with `accuracycoin.campaign` passing and seven compatibility tests failing: Phase 21 revision pin 9 vs 10; public declaration digest for old macros; and README/header MMC2 facts miscounted as duplicate MMC3 clauses, including one self-test expecting the old error. Those test-only causes were fixed; the eight directly affected checks passed 8/8 and the expanded focused set passed 24/24. The owner then authorized one third full workflow after independent plan/preflight review. It passed all 702 CTest entries and AccuracyCoin campaign/activation checks, then generated all three packages in 460.358 seconds. Frozen source commit `48f6f054ed363ea50b5da0bfe96f960230f673b7` and source fingerprint `d45734c098d790da3aad63eb25d1cba37e388e62b7e7f5d00aea5ec7525bbb01` (57 inputs) matched before and after. Package hashes and contents are recorded in the Plan 30-03 summary and local ignored manifest. Final source review covered the 27-file product scope with no blockers or warnings. The one-run authorization is spent; do not retry local full CI without new owner authorization.
- A fresh public LibFuturo check found no current NES consumer/playback acceptance; its main remains a synthetic-v1 proof and older rev9/state3 create/destroy seam. The 2026-11-19 publisher receipt is still missing and remains a separate gate.

</details>

### Pending Todos

The MMC2 delivery gates are complete: PR #73 and release PR #74 are merged; main CI, Nightly, release-commit CI and the publish workflow passed. The v11 archive and current MMC2 state have been reconciled into the original checkout. That checkout remains on its Phase 28 branch; unrelated planning/evidence changes and pre-existing candidate worktrees are preserved. The four v11 local full-workflow outcomes are terminal for their original candidate; v12's newly reviewed candidate has its own acceptance scope, still subject to the 30-minute ceiling and configured caps. The published libretro `.info` description omits MMC2, and the provider prose is stale; v12 carries these as explicit provider-release work. Library headers and package metadata identify v0.1.14 / ABI 1 / revision 10 / state format 4. The four v11 audit-open items remain acknowledged and unchanged.

### Blockers and Preserved Stops

- The first two full-workflow failures remain terminal. The third local full workflow passed on `48f6f054ed363ea50b5da0bfe96f960230f673b7`; the fourth authorized workflow passed on `b1dfcd347aaa8fbbdb8d88f77b30d9249777ecf4`. No further local full workflow is authorized or needed. PR #73 exact-head CI/Nightly and merged-main CI/Nightly passed. PR #74 and release v0.1.14 passed required CI and publication verification. Preserve the project's 30-minute limit and all historical stops.
- The five inherited v10 unverified-prohibition flags remain visible and unwaived; v10 WR-01 remains historical documentation debt. Technical checks may be assessed under the verification policy without converting an old flag into a waiver. Their completed disposition and limits are summarized in the [v10 handoff](V10-HANDOFF.md).
- Phase 29 CI is complete and must not be repeated for this port. Attempts 01–08 and halted recovery scopes remain terminal; no attempt-09, recovery-wrapper reuse or allowance renewal is authorized.
- Protected AccuracyCoin baselines, source/evidence bindings and acceptance rules cannot be re-anchored to hide a port mismatch. Diagnose a mismatch before long acceptance; a new material consequence requires its concrete scope decision.
- RM-017's publisher receipt/profile/scenario are v12 provider work; LibFuturo installed-consumer, NES-host and gameplay gates remain separate. D-39/28-18, spent capture-3, untouched candidate-only capture-4, the retired APU route, old Plan 62/63 receipt attempt, and older interrupted campaign retain their stops. This milestone supplies no substitute consumer or performance evidence.
- Project-owned dirty worktrees remain preserved. The MMC2 archive and current state now live in the original checkout. Its unrelated Phase 28 planning/evidence files and pre-existing candidate worktrees remain intact; no source or test files were changed during reconciliation.
- The original `~/projects/nesturbator` checkout remains on branch `phase/28-d58-cycle07-recovery`. The v10 recovery snapshot and final v11 archive are both retained there, with the v10 handoff establishing the later closeout outcome. No branch switch was made, and no MMC2 planning overlap remains to reconcile.
- The progress index had treated the archived Plan 29-04 as runnable because it lacked `status: superseded`; that marker now matches the v10 closeout. The progress initializer still detects Phase 29 as current with verification missing, so do not follow its Phase 29 verification route. The archived v10 roadmap and handoff record the completed outcome and preserved stop.
- The original Plan 31-03 local-reader failure and pre-push formatter scan issue were resolved by the revised, independently reviewed plan and dedicated clean Git directory. The local workflow passed all 702 tests; the normal enabled push hook passed. Preserve the original failure record in [the Plan 31-03 blocker](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-03-BLOCKER.md); its cause is resolved.
- Revised Plans 31-03 and 31-04 passed independent plan review. Plan 31-03 added explicit hosted candidate/main routes, offline regression controls, a fresh evidence root and a dedicated clean Git directory for the normal enabled push hook. Plan 31-04 reuses exact pre-merge main proof and requires a post-publication release-stage reader. Digests: 31-03 `09f3fc5cc580a2c6ddfd92523f6e58c31cae14aaf07d70973a4249d0299029aa`; 31-04 `b331c43ab171333074efa1df67514304dc3aaa7d55b95b7f5bc42a1a14672500`. The owner approved these exact plans by invoking `$gsd-autonomous --ws mmc2`. The release gates passed; the post-publication reader is now blocked as described below. Receipt execution remains a separate one-shot requiring direct approval of its exact dossier.

- PR 76 merged as `9bc313fcf4e128fb1655ec2d68759f0f33a82734`; release workflow `44770737538` passed CI and publication, Nightly `44770737380` passed, and v0.1.15 is published with 18 archives plus `SHA256SUMS`. The original post-release reader failure remains terminal: CI run `44763046537` attempt 2 has the exact workflow/head but an empty `pull_requests` array after merge. Its observation remains at `build/phase31-evidence-repair-01/release-pr-run-postmerge-observation.json` (SHA-256 `d5bfec51a046088f3d52653eb5b749fa35a7deac0a1a0166a4899c6723ae2200`); final pre-merge evidence remains `5bb9efee974853b770211a65e0cc9e08d9ebab6877103f2569250f7bb972e5aa`. PR 77 is now merged at `aafa16f62a06f5cdadd70e504e95639bb2f5f0c5`; its Release no-publication, main CI and Nightly gates passed. Its approved supplemental reader was not invoked because required retained proof logs are absent and the current GitHub log bytes do not match the pinned hash. See the latest [execution resume](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-03-EXECUTION-RESUME.md). Keep run `44805689334` terminal. No archive download, receipt or rights action has started.


## Deferred Items

Items acknowledged and deferred at milestone close, most recent first:

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | 21/deferred-items.md: WINDOWS.md ledger counts 18 frontmatter entries vs 17 JSON/table records; append refused; deferred to planning-health work | acknowledged | 2026-12-09 | v13 |
| deferred_items | 21/deferred-items.md: local macOS arm64 nofp rejected Apple stack-protector symbols; hosted nofp is Linux-only; keep gate, await Linux CI | acknowledged | 2026-12-09 | v13 |
| verification_gaps | 31/31-VERIFICATION.md | human_needed | 2026-12-07 | v12 |
| debug_sessions | entry-review-inhibition | verifying | 2026-12-07 | v12 |
| todos | 2026-10-26-add-reproducible-owned-property-tests.md | presence-only | 2026-12-07 | v12 |
| todos | 2026-10-26-evaluate-scoped-nightly-mutation-testing.md | presence-only | 2026-12-07 | v12 |
| todos | 2026-10-26-make-runner-signal-checks-deterministic.md | presence-only | 2026-12-07 | v12 |
| debug_sessions | entry-review-inhibition | verifying | 2026-11-19 | v11 |
| todos | 2026-10-26-add-reproducible-owned-property-tests.md | presence-only | 2026-11-19 | v11 |
| todos | 2026-10-26-evaluate-scoped-nightly-mutation-testing.md | presence-only | 2026-11-19 | v11 |
| todos | 2026-10-26-make-runner-signal-checks-deterministic.md | presence-only | 2026-11-19 | v11 |

The v12 release `.info` includes the bounded MMC2 mapper 9/submapper 0 claim with omission and broadening controls. The audit writer acknowledged the verification gap, open debug record and three proposed testing TODOs without changing their contents or verdict statuses; two previously acknowledged items remain carried forward. Inherited audit debt and future direction remain in the [product roadmap](../../PRODUCT-ROADMAP.md#unresolved-debt-and-delivered-tune-up). The [v10 handoff](V10-HANDOFF.md) records its completed outcome, transfer audit and preserved limits; detailed historical records remain in the originating workstream.

## Session Continuity

Last session: 2026-12-08 — autonomous execution of the approved Phase 32 plan set
Stopped at: Phase 32 complete — all phases complete
Resume file: .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-05-SUMMARY.md and 32-QUALIFICATION.md

Candidate: `ac85db7c42f60749bdd18d854bd81803022f84f4`, tree `36322f15ee4f2883bb4cc800351f9bc460d07cd4`, branch `phase/31-v12-closeout`, ABI 1, behavior revision 13, state format 5. Preserve the halted result and evidence under `build/phase32-evidence/plan-32-05/`.

Target result: DMC DMA Bus Conflicts now passes (fixed by the 32-03 split decode). DMA Landing on Write (0x26), DMC DMA + OAM DMA (0x0a), Explicit DMA Abort (0x0a) and Implicit DMA Abort (0x0a) still fail. All 20 protected PASS keys pass; 120 PASS / 26 FAIL vs the 119/27 baseline; six page-13 rows changed frames only and are dispositioned.

Recovery discussion: complete (2026-12-08). Decisions R-01..R-05 are appended to `32-CONTEXT.md` and `32-DISCUSSION-LOG.md`; committed at `804ee9d`. The pinned AccuracyCoin answer keys are the acceptance oracle, driven through the real DMC scheduler. Keep the split decode, OAM overlap structure and abort concept; re-derive the output-unit silent cycles, the OAM arbiter phase source, and the abort windows. Reference branch `a12a79a` (with `tests/cpu/dma_abort_sweep.h`) is a stronger oracle, not proof.

Next command: `$gsd-execute-phase 32 --gaps-only --ws mmc2` — runs the four gap-closure corrections (32-07..32-10), then 32-11 and 32-12 requalification. Do not start 32-06 until 32-12 requalifies. The owner authorized this correction cycle on 2026-12-08.

Correction plan set (independently plan-checked; pinned keys verified against AccuracyCoin.asm at 6bee919): 32-07 DMA Landing (0x26 sub-check 9), 32-08 DMC+OAM (0x0a, 32-entry key), 32-09 Explicit Abort (16-entry key), 32-10 Implicit Abort (three keys), 32-11 final identity/pins, 32-12 requalification preserving the halted 32-05 evidence. Each correction plan uses a real-scheduler oracle, not injected state.

Next actor: The owner decides whether to authorize that fresh correction cycle (or pause v13). Autonomous mode stopped here because the plan set changed materially and the retry bound does not cover a new correction scope.

Automatic continuation now: No. Preserve the halted candidate, the qualification evidence and every historical stop. Older chronological notes below remain historical and do not replace this current handoff.

## Plan 31-08 execution authorization

Execution authorization recorded 2026-11-21. The independent review of Plan
31-08 pinned SHA-256
`e1e43371d9c8110fcf93ab0617e236ad38ed11b34cd1112b8811b9eb538139fc`.
The owner subsequently invoked `$gsd-execute-phase 31 --ws mmc2` after independent review of Plan 31-08.
The command directly approves the exact reviewed development check, formal
preflights, synthetic session and conditional preparation window. The initial
index admitted only 31-08 in wave 3 after 31-02. Plan 31-04 remains blocked
by halted 31-03. The reader and archive checks require a separate decision
on the exact dossier. Receipt, rights and overlay keep their separate gates.

## Prior Plan 31-07 execution and stop

Historical execution authorization recorded 2026-11-21. The owner invoked
`$gsd-execute-phase 31 --ws mmc2` after independent review of Plan 31-07 at
SHA-256 `32667f7d80d445a21fe367cb15e7991f435fd566598922a009f38186b81291ea`.
This directly approves the reviewed Task 1 and conditional Task 2 scope.
The initial index check found 31-07 solely ready in wave 3 after completed
31-02, with 31-03, 31-05 and 31-06 halted and 31-04 blocked by 31-03.

The [31-07 summary](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-07-SUMMARY.md)
records the terminal stop. The producer implicitly created the intermediate
`owned-launches` directory at mode `0755`, while the reader required private
permissions. The synthetic session, writer preflight and real preparation
window are unstarted. Plan 31-08 addresses the directory mismatch with an
independent disposable check of the actual producer and reader paths. The
spent 31-07 preflight remains terminal.

The earlier [31-06 stop](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-06-SUMMARY.md)
and resumed [recovery discussion](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-06-RESUME.md)
remain historical evidence. Plan 31-04 stays blocked until independently
verified delivery evidence supports a reviewed dependency update. Reader and
archive checks require separate approval of the exact dossier. Receipt, rights
and overlay retain their separate gates.

## Plan 31-05 execution authorization — 2026-11-21

The owner invoked `$gsd-execute-phase 31 --ws mmc2`, directly approving the reviewed Plan 31-05 (SHA-256 `9eba622f73fb65d22a798bee5d0441266944f0756916754ba0dbbc666cb5087c`). Task 1 only is authorized: the bounded 900-second evidence-preparation window recorded at `build/phase31-proof-recovery-01/preparation-window.json`. The release reader/archive route, receipt, rights and overlay remain stopped pending separate exact approval.


## Prior execution stop — Plan 31-05, 2026-11-21

Plan 31-05 Task 1 halted at 2026-11-21T12:38:20.233787Z after the broad scanner enumerated 10,401 candidate-like files (122,083,413 bytes) before checking the 1,024-item cap. It did not stop at candidate 1,025; traversal issues and missing per-command timing also prevent a complete raw-log claim. No original JSON or raw logs were hashed, no GitHub request or source fetch ran, and no reader, archive, receipt or rights operation started. Details: [31-05 summary](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-05-SUMMARY.md) and ignored local stop record `build/phase31-proof-recovery-01/preparation-stop.json` (inventory SHA-256 `a6560bdad412fa11c86c7616639e36433bda489625571608c3f2bd290f0a134b`; stop record SHA-256 `a62deea96e396dbee6ebad65f33f97b0d926556bde47e67f1a08a9b244557c62`). Plan 31-03 remains halted; 31-04 remains blocked.

The terminal stop led to the recovery discussion and Plan 31-06. The
[31-05 resume](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-05-RESUME.md) preserves the earlier handoff.
Follow Session Continuity above for the current command.

## Plan 31-09 execution authorization

The independent review recorded in [31-REVIEW.md](milestones/v12-phases/31-ntsc-provider-release-and-receipt/31-REVIEW.md)
covers Plan 31-09 SHA-256
`f064b0d3502a3527d211e42779f80f549c27405863f700d7a670dd529578a9ca` and
Plan 31-10 SHA-256
`f2b85ac58dea52b903acb670ec0b583e4ad5b0ddd833ad9a7c6f66339d4e0b9f`.
The review artifact was saved at 2026-11-21T20:34:54Z. The owner subsequently
invoked `$gsd-execute-phase 31 --ws mmc2` at 2026-11-21T20:41:24Z, directly
approving those exact reviewed plan scopes. The phase-plan index confirms
31-09 as the sole ready plan in wave 3; 31-04 remains blocked, and the earlier
recovery plans remain halted. This authorization admits only Plan 31-09's
bounded development, formal preflight, synthetic session and conditional
preparation stages. Plan 31-10 cannot start reader or archive checks until the
prepared dossier has its own independent review and subsequent direct approval.
Receipt, rights and overlay work remain outside this authorization.

## Plan 31-09 execution stop

The 30-minute workflow beginning with the direct command at 2026-11-21T20:41:24Z
expired at 21:11:24Z. Execution stopped at 21:20:45Z before the approved
20-second checker invocation. No timed attempt was consumed. Task 1's private
working copy remains under `$TMPDIR/nesturbator-31-09.hySjKDTW`; its staged
package and baseline are preserved. Static parsing passed, but `development.py`
contains over-escaped newline literals at source lines 65, 551 and 565, so its
runtime record and marker bytes are wrong. The formal preflight, synthetic
session, writer preflight and 900-second preparation reservation remain
unstarted, and `build/phase31-proof-recovery-05` was never reserved. No repo
files were staged or committed. The next action is a fresh discussion of a
bounded repair/review scope; the prior authorization cannot extend the expired
workflow window.

## Publisher receipt follow-up — 2026-12-07

Published immutable v0.1.20 at source commit
`939bfbed1c72586fa101959794b60039f31754e8`. Release PR #88 and its required
checks passed; exact-source release run
[47748491756](https://github.com/szTheory/nesturbator/actions/runs/47748491756)
passed CI, all 18 archive checks, receipt generation, attestation and published
metadata validation. The release contains the 18 component archives,
`SHA256SUMS`, and `provider-ntsc-release.json` (receipt SHA-256
`1cc746f36378156af9a089072b8bf90c4846c04b8f77ac19dea926f0bedd8a66`). The
receipt binds the tag/source, archive digests, provider profile, scenario,
rights/notices and real passing CI job identities. The `release_source` record
is intentionally captured while the enclosing Release workflow is in progress;
its exact-source CI jobs were complete and passing, and the live Release run
later completed successfully on the same source and attempt.

This closes the publisher-side receipt blocker for a new release. v0.1.15
remains unchanged and immutable; drafts v0.1.16 through v0.1.19 remain
untouched. The provider profile's `candidate-only`/`pending` fields are
prepublication metadata; the separately attached receipt is the publisher
binding. No LibFuturo files were changed, and this does not establish LibFuturo
host or gameplay acceptance.

Nightly run
[47748491965](https://github.com/szTheory/nesturbator/actions/runs/47748491965)
on the release commit completed with one failure in macOS
`retroarch.session.controls`: its same-port contender check did not observe
refusal before host/transport launch. Read-only diagnosis found a one-second
child timeout followed by TERM and no readiness handshake; this makes a timing
flaw in the test harness more likely, but the failed assertion does not prove
which predicate failed. The same session check passed in required Release CI.
This is outside that release gate and does not invalidate the receipt. Preserve
the terminal run; the project's standing authority does not authorize
restarting hosted Nightly.

Phase 31 remains open. The old Plan 31-09 window is still expired and its
unspent checker remains unspent. Next, refresh the phase decisions against the
new release, reconcile 31-09/31-10 readiness with the current goal and evidence,
and create a fresh reviewed plan before any timed execution.

## Operator Next Steps

- Start the next milestone with $gsd-new-milestone

## Milestone closeout status — 2026-12-09

**v13 is delivered and verified; only the archival step remains.**

- Release **v0.1.21** is published immutable at `846317f` (18 archives + `SHA256SUMS` + `provider-ntsc-release.json`, receipt sha256 `938c41a0…0a69`). All five DMA targets pass; 20/20 protected keys; campaign 124 PASS / 22 FAIL; 702/702 local workflow with the full campaign under the 1800 s cap. Candidate PR #90 and release PR #91 passed required hosted checks; six-platform hashes identical.
- Phase 32 verification: **passed 8/8** (`32-VERIFICATION.md`). One DOC-01 README drift (revision 17 vs 16) was corrected on main; the verifier confirmed no component archive ever contained the stale line.
- Milestone audit: **passed 7/7 requirements**, integration **INTEGRATED**, no blockers (`v13-MILESTONE-AUDIT.md`, commit `838ab1e`). Two acknowledged non-blocking tech-debt items: a dated historical coordination note still says revision 17; hosts hardcode state-header offsets without a compile-time binding.
- This closeout branch `phase/v13-closeout` (from `origin/main` at `846317f`) holds commits `dd4da70` (phase closeout: README fix, VERIFICATION, 32-06/HOSTED/RELEASE docs, phase-complete tracking) and `838ab1e` (audit). It is **not yet pushed or merged**.

**Next step (blocked by the permission classifier in this session):** `$gsd-complete-milestone v13 --ws mmc2` archives v13 and refreshes the product roadmap per the rolling-direction rule. Then push/merge the `phase/v13-closeout` docs PR. The user must run that command or grant the Skill permission.
