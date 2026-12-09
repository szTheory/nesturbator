---
phase: 31-ntsc-provider-release-and-receipt
plan: "11"
subsystem: release-evidence
tags: [provider-receipt, release, ci]
requires: []
provides:
  - Reconciled v0.1.20 release, receipt and exact linked CI evidence against v12 requirements
  - Superseded obsolete v0.1.15 reader/archive and manual-overlay routes without removing their history
affects: [v12-milestone-closeout, libfuturo-provider-handoff]
actuals:
  tokens: 6000
  tasks: 2
  commits: 0
tech-stack:
  added: []
  patterns: [release-asset receipt reconciled against live asset and workflow identities]
key-files:
  created:
    - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md
  modified:
    - .planning/workstreams/mmc2/REQUIREMENTS.md
    - .planning/workstreams/mmc2/ROADMAP.md
    - .planning/workstreams/mmc2/STATE.md
    - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-04-PLAN.md
    - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-09-PLAN.md
    - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-10-PLAN.md
    - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-CONTEXT.md
    - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-DISCUSSION-LOG.md
    - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/.continue-here.md
key-decisions:
  - "The owner-authorized normal release asset receipt satisfies the current publisher-side goal; the separate manual-overlay attempt was not used or claimed."
  - "The current v0.1.15 recovery plans are superseded for this goal; their stops remain historical."
requirements-completed: [PROVIDER-01, PROVIDER-02, PROVIDER-03, RECEIPT-01, BOUNDARY-01]
duration: not-measured
completed: 2026-12-07
status: complete
---

# Phase 31 Plan 11: Published receipt reconciliation

**Immutable v0.1.20 has the provider receipt and publisher-side evidence needed for the Nesturbator handoff.**

## Accomplishments

- Independently checked public v0.1.20 immutability, source, all 20 GitHub release assets, the published receipt digest and a macOS arm64 library archive.
- Matched all 19 receipt-listed release assets and all 18 archive checksum entries to live GitHub identities and digests. Recomputed the packaged profile, provider/gameplay guide, DABG license and notice hashes from the downloaded library package.
- Verified the receipt's DABG rights and scenario bindings, `linked_ci` run/attempt identities, and the live successful outcomes for candidate, main, release PR and tagged Release workflows.
- Confirmed that v0.1.15 remains immutable and has no receipt asset. It and all earlier drafts were left unchanged.
- Mapped all six v12 requirements to primary release, receipt, package and CI evidence. The follow-up phase verification found DELIVERY-01's exact later-candidate local workflow provenance was not retained; that requirement remains partial pending the owner's closeout decision. Marked Plans 31-04, 31-09 and 31-10 superseded in frontmatter only.
- Recorded measured Release CI bottlenecks. No safe reduction was found that preserved the required full workflows and controls; no source changes, tests or CI reruns were needed.

## Receipt boundary

The release asset is a schema-v3 `provider-release-asset`. Its `linked_ci`
records contain actual GitHub run IDs and attempt numbers. It has no separate
top-level receipt `attempt` object; the v0.1.20 `release_source` row was
captured while its workflow was producing the receipt, and live GitHub state
confirms that same run/attempt completed successfully. No standalone manual
post-publication invocation or its separate approval is claimed. This is the
normal release-asset path selected in D-30; preserve D-11 as a stop for any
future manual overlay.

The receipt establishes publisher-side Nesturbator evidence only. LibFuturo
installed-package, NES-host, gameplay and Playstead acceptance remain
consumer-owned.

## Verification

- The release API reported v0.1.20 as published and immutable at source `939bfbed1c72586fa101959794b60039f31754e8`.
- The receipt and macOS arm64 archive hashes matched their GitHub asset digests; all receipt asset and archive-checksum comparisons matched.
- Retained local full workflows passed on earlier candidate identities `5a0fea61da895aa19c6de6cc3da772aba531671c` and `cf70498ec7766ee5ccbf1523b269bf5597b70b61`; they do not establish a local full workflow on PR #79 head `5a1c028958d04bb4813a0ca0e32ddbe5b4e54f0c`. Candidate run `47706078755`, main run `47718850181`, Release PR run `47746577390`, and tagged Release run `47748491756` completed successfully on their recorded source identities. PR #87's metadata-verification CI and title checks also passed; it is not misrepresented as a `linked_ci` member.
- Required Release jobs passed; `ci / perf` was skipped under release policy. The separate optional Nightly run `47748491965` has a terminal same-port session-controls failure and was not restarted.
- The task-specific receipt/package downloads and baseline copies were removed. Their recorded hashes and comparisons remain in the reconciliation artifact.
- No tests, local CMake workflow or hosted CI were rerun during this reconciliation. Current release hosted gates and publication evidence are complete; exact-source local qualification for the later receipt candidate remains unverified.

## Issues and next gate

The GSD executor did not create a commit because its linked-worktree commit
guard accepts agent worktrees or an explicit sequential-execution path; it
made no staging or commit attempt. The reconciliation is present on the
phase branch, with inherited dirty work preserved. Phase verification is
`human_needed` because no retained local full-workflow record names later PR
#79's receipt candidate. The v0.1.20 publisher result remains valid and usable;
do not create another product release for this planning closeout.

## Closeout decision follow-up (2026-12-07)

The owner accepted an explicit closeout override: earlier source-bound local
qualification plus the exact successful hosted candidate/main/release checks
may close v12. DELIVERY-01 remains partial because no retained local full
workflow names PR #79's receipt candidate, and `31-VERIFICATION.md` remains
`human_needed`. This follow-up does not assert or create missing evidence. The
publisher result remains v0.1.20; the remaining package-pin update and player
qualification belong to LibFuturo.

---
*Phase: 31-ntsc-provider-release-and-receipt*
*Completed: 2026-12-07*
