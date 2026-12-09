---
phase: 32-current-source-ntsc-dma-completion
plan: "06"
subsystem: release
tags: [hosted-ci, release-please, publication, verification, dma]

requires:
  - phase: 32-current-source-ntsc-dma-completion
    plan: "12"
    provides: "Local full-campaign qualification of the corrected candidate."
provides:
  - "Hosted candidate and resulting-main qualification tied to their exact tested checkouts."
  - "The normal release path published v0.1.21 with 18 verified archives, SHA256SUMS and an attested provider receipt."
affects: []

actuals:
  tokens: 13235
  tasks: 2
  commits: 3
  plan_head_before: b2419eee500ad25e35d273f899c825d289b63909
  plan_head_after: a22f2d0b8177b851123aceffeffc7fd55c267761

tech-stack:
  added: []
  patterns:
    - "A never-pushed execution branch is published through an isolated clean publication commit with the repository hooks enabled; the execution history stays local evidence."
    - "Hosted expectations are frozen from the workflow's own artifacts before the published assets are compared."
    - "A candidate-gate input that existed only as build output becomes a tracked input so the same gate runs in hosted CI."

key-files:
  created:
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-HOSTED.md
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-RELEASE.md
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-06-SUMMARY.md
    - tests/cmake/accuracycoin_candidate_dispositions.tsv
  modified:
    - tests/CMakeLists.txt
    - include/nesturbator.h
    - src/apu.c
    - src/bus.c
    - tests/core/test_apu.c
    - tests/cpu/dma_abort_sweep.h
    - tests/cpu/dma_landing_sweep.h
    - tests/cpu/dma_oam_duration_sweep.h
    - tests/cpu/test_bus.c
    - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-CI-TIMINGS.md

key-decisions:
  - "The nine reviewed non-target frame deltas are a tracked input to the unchanged candidate gate; the Linux x64 hosted lane then passes accuracycoin.activation."
  - "The phase-32 sources are formatted with clang-format 18 and the APU DMA citation avoids a float-like token; both were required-gate failures, not product regressions."
  - "The corrected tree is published as one clean publication commit from an isolated clone with hooks enabled, preserving the never-pushed execution history locally."
  - "Hosted expectations are derived from the candidate and release workflow artifacts before comparing the published assets; the v0.1.20 method was validated first."
  - "The release PR's exact head is locally qualified and its hosted CI is green before merge; publication waits on the exact release-source CI."

requirements-completed: [DMA-07, TUNE-11, DOC-01, QUAL-01]

# Metrics
duration: 1h55m
completed: 2026-12-09
status: complete
---

# Phase 32 Plan 06: Hosted qualification and release Summary

**The corrected current-source candidate passed the full local workflow, the complete 17-job hosted candidate CI and the resulting-main CI, then the normal release-please path published immutable `v0.1.21` with 18 verified archives, `SHA256SUMS` and an attested provider receipt.**

## Performance

- **Duration:** about 1 h 55 min (04:40–06:35 UTC)
- **Tasks:** 2 of 2 complete
- **Task commits:** 3 on the execution branch plus the publication commit
- **Hosted runs:** candidate `48235232710`, main `48238893694`, release PR `48238941707`, release `48242250952`

## Accomplishments

### Task 1 — candidate and resulting-main qualification

- Opened PR #90 `fix(dma): complete current-source NTSC DMA behavior`.
- The first publication attempt exposed two required-gate failures in the
  never-pushed execution history: eight unformatted owned sources and a
  float-like comment citation that the `nofp` scan counts. Both were repaired
  with no behavior change.
- The corrected tree was published as clean commit `82d0593` from an isolated
  clone with the repository hooks enabled; the execution history remains local.
- Local exact-source checks: hygiene 15/15, `abi.float_scan` pass, full CI
  702/702 in 394.39 s with the full campaign, all five targets, 20/20 protected
  keys, `source_dirty=0`.
- Hosted candidate CI `48235232710`: all 17 required jobs pass, including six
  platform hashes compared byte-identical and the unchanged +1% Cachegrind gate
  (nesteroids +0.20%, runner +0.21%, M4 +0.17%, no allow-file edit).
- PR #90 merged as `2a2ee4a`; resulting-main CI `48238893694` passed all 16
  required jobs.
- Task 1 verification printed `candidate and main identities verified`, using
  the authenticated tested merge checkout `7ab08fc` and its parents.

### Task 2 — release source and publication

- Release-please chose `0.1.21` and opened PR #91 with exactly six generated
  version files.
- The exact release head `97dbe98` passed local hygiene 15/15, `abi.float_scan`
  and the full CI workflow 702/702 in 368.20 s with `library_version=0.1.21`.
- Release PR CI `48238941707` passed all 17 required jobs; the PR merged as
  `846317f`.
- Release run `48242250952` created the draft `v0.1.21`, ran the called CI on
  `846317f`, and published after the 18-archive, checksum, attestation,
  tamper-rejection and receipt gates.
- The published release is immutable with 20 assets. Every published digest and
  downloaded byte matches the workflow-derived hashes, and the receipt records
  ABI 1 / revision 16 / format 6 plus the exact candidate, main, release-PR and
  release identities.
- Task 2 verification printed
  `release sources and exact published deliverables verified`.

## Task Commits

1. **Tracked campaign dispositions** — `b6a8421` (test)
2. **clang-format 18 over the phase-32 sources** — `5886d3c` (style)
3. **Float-safe APU DMA citation** — `a22f2d0` (fix)
4. **Publication commit (pushed, merged)** — `82d0593` (branch), squash-merged
   as `2a2ee4a` (main)

The plan evidence documents are committed as the metadata commit after this
file is written.

## Files Created/Modified

- `32-HOSTED.md` — candidate/main identities, failed attempt, hosted job
  evidence, determinism/performance and deviations.
- `32-RELEASE.md` — release source, generated changes, exact-head checks,
  publication gates, asset digests, receipt identities and cleanup.
- `32-CI-TIMINGS.md` — rewritten with local, candidate, main, failed-attempt,
  release-PR and release timings and critical paths.
- `tests/cmake/accuracycoin_candidate_dispositions.tsv` — the nine reviewed
  non-target frame dispositions as a tracked input.
- `tests/CMakeLists.txt` — points `CANDIDATE_DISPOSITIONS` at the tracked file.
- `include/nesturbator.h`, `src/apu.c`, `src/bus.c`, four test sources — pure
  clang-format line wrapping, and the APU DMA citation reworded.

## Decisions Made

- **Tracked dispositions.** Without them the hosted full-campaign lane fails on
  undispositioned rows. They are the same nine reviewed deltas, and the gate is
  unchanged.
- **Isolated publication commit.** The pre-push hook checks every outgoing
  committed blob, so a never-pushed history with intermediate unformatted
  blobs cannot be published directly. The phase 21 route keeps the hooks and
  thresholds intact.
- **Workflow-derived expectations.** Archive digests come from the release
  run's `archives-*` artifacts, `SHA256SUMS` is reconstructed with the
  workflow's own command, and the receipt digest comes from the publish log.
  The method was validated against v0.1.20 before use.
- **Release PR exact-head checks.** Auto-merge was not relied on; the release
  PR's exact head was locally qualified and its hosted CI was green before the
  manual squash merge.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Tracked the campaign dispositions input**
- **Found during:** Task 1 planning, before the first push.
- **Issue:** `CANDIDATE_DISPOSITIONS` pointed at build output that hosted CI
  never produces, so the Linux x64 full-campaign lane would fail on the nine
  non-target frame deltas.
- **Fix:** Added `tests/cmake/accuracycoin_candidate_dispositions.tsv` and
  pointed the existing test at it.
- **Files:** `tests/CMakeLists.txt`, the new TSV.
- **Commit:** `b6a8421`.

**2. [Rule 1 - Bug] Formatted the phase-32 sources**
- **Found during:** the first push, rejected by the pre-push formatter.
- **Issue:** Eight owned sources were not clang-format 18 clean; the local `ci`
  preset does not run the hygiene lane.
- **Fix:** `clang-format -i` over the owned sources; line wrapping only.
- **Files:** the eight source/test files.
- **Commit:** `5886d3c`.

**3. [Rule 1 - Bug] Removed the float-like comment token**
- **Found during:** the first hosted candidate run; both `nofp` jobs failed
  `abi.float_scan`.
- **Issue:** The APU DMA citation `NES-HARDWARE-CPU-APU 2.2` matched the float
  scan's decimal-literal pattern because the scan counts comments.
- **Fix:** Cited "section 2, part 2", matching the file's existing convention.
- **Files:** `src/bus.c`.
- **Commit:** `a22f2d0`.

**4. [Rule 3 - Blocking] Published through an isolated checkout**
- **Found during:** the first push.
- **Issue:** The pre-push hook scans every outgoing committed C/C++ blob,
  including intermediate local commits, so the accumulated execution history
  could not be pushed unchanged.
- **Fix:** A fresh clone with `core.hooksPath=.githooks`, carrying one clean
  publication commit whose tree equals the qualified source. No hook or
  threshold was bypassed; the execution branch remains local.
- **Commit:** publication `82d0593`, merged as `2a2ee4a`.

### Scope note

The formatting and citation repairs are outside the plan's declared
`files_modified` list but are required-gate fixes with no behavior change; they
are recorded in `32-HOSTED.md` and `32-RELEASE.md`.

## Issues Encountered

- The first candidate head `03ffbe5` failed hosted `nofp` `abi.float_scan`; the
  failed run `48233353436` is preserved, and the corrected head superseded it.
  Its remaining macOS legs were cancelled by the corrected push; that
  cancellation is failed qualification, not an observed emulator failure.
- The local `abi.undefined_symbols` test rejects Apple `stack_chk_fail` and
  `stack_chk_guard`; this is the documented macOS-only limitation and the
  hosted Linux lane passed.
- The pre-push hook's branch-wide scope also scans unrelated local branches;
  the isolated clone avoids that scope without changing the hook.

## Known Stubs

None. No placeholder data, skipped tests or unrun verification remains.

## Threat Flags

None. The changes are evidence, test wiring and formatting; they add no network
endpoint, auth path, file access pattern or trust-boundary schema.

## Cleanup

- The isolated publication clone under `build/phase32-publication` was removed.
- Downloaded verification assets were held in a temporary directory and
  removed; retained evidence is the hash ledger, receipt, asset list and run
  identities under `build/phase32-evidence/`.
- No test or build processes remain.

## Next Phase Readiness

- The phase's hosted and release gates are complete; the published release is
  `v0.1.21` and immutable.
- Lifecycle archival and the next milestone decision remain orchestrator-owned.
- LibFuturo package refresh, installed-consumer validation, hardware and title
  acceptance remain downstream-owned.

## Self-Check: PASSED

- `32-HOSTED.md`, `32-RELEASE.md` and `32-CI-TIMINGS.md` exist.
- Commits `b6a8421`, `5886d3c` and `a22f2d0` exist and are ancestors of HEAD;
  publication `82d0593` is merged as `2a2ee4a`.
- Task 1 and Task 2 verification commands passed.
- `STATE.md` and `ROADMAP.md` were intentionally not modified.
