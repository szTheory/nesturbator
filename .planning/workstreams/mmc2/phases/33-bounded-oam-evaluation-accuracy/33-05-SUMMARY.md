---
phase: 33-bounded-oam-evaluation-accuracy
plan: "05"
subsystem: qualification
tags: [hosted-qualification, release, perf-gate, allow-list, r-33-04, v0.1.22]
requires:
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "04"
    provides: Exact-candidate campaign qualification and the f690adba report digest
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "06"
    provides: Behavior-preserving hot-path restructuring and the measured performance floor
provides:
  - Exact-candidate local release-facing qualification on the R-33-04 head
  - Hosted candidate, resulting-main, allow-entry removal and release evidence
  - Published, verified immutable v0.1.22
affects: [33-05, milestone-v14-audit]

status: complete
actuals:
  tokens: 16000
  tasks: 2
  commits: 6
  plan_head_before: f3f757e
  plan_head_after: 18616a4

tech-stack:
  added: []
  patterns:
    - "Isolate perf harnesses from mutable production review state with an empty fixture allow file"
    - "Build release expectations from authenticated workflow artifacts, never from the published assets under test"

key-files:
  created:
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-05-SUMMARY.md
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-RELEASE.md
  modified:
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-QUALIFICATION.md
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-HOSTED.md
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-CI-TIMINGS.md
    - .planning/workstreams/mmc2/STATE.md

key-decisions:
  - "R-33-04 (owner): the perf self-test and phase20/21 recomputation read an empty fixture allow file; the hosted perf job keeps reading the production file. No assertion, threshold, pin, hash or identity changed."
  - "The plan's exact release verification derives archive digests from the Release run's artifacts, SHA256SUMS from those digests in publish order, and the receipt digest from the workflow attestation; it never fills an expected hash from the published assets."

requirements-completed: [QUAL-02, OAM-05]
---

# Phase 33 Plan 05: Hosted Candidate, Merge and Release Summary

**One-liner:** R-33-04 isolated the perf harnesses from the production allow file; the exact candidate passed every required hosted gate, the allow entries were removed in a follow-up PR, and the normal release path published immutable `v0.1.22` with all 20 assets and the provider receipt verified.

## Local qualification on the exact head

| Check | Result |
|---|---|
| `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON && cmake --workflow --preset ci` | **exit 0, 704/704, 395 s** (and 527 s on the record commit) |
| Campaign report `build/ci/accuracycoin/full/report.tsv` | SHA-256 `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` |
| `cmake --workflow --preset hygiene` | exit 0, 15/15, 36 s |
| `cmake --workflow --preset nofp` | exit 8, 4/5; `abi.float_scan` passes; `abi.undefined_symbols` is the documented macOS Apple limitation |
| `cpack --preset ci` | three 0.1.21 macOS arm64 ZIPs |
| `check_archives.cmake` | all three `ok` |
| `check_install_line.cmake` | extracts the core and `.info`, exit 0 |

The first run on `f3f757e` was 693/704: the R-33-03 production allow entries were read by the perf self-tests and the phase20/21 recomputation. Decision R-33-04 gave both harnesses `tests/perf/fixtures/allow-empty.txt`; the hosted `perf` job still reads `tests/perf/allow.txt`. The 11 failures are gone and no assertion, threshold, pin, hash or identity changed. Full detail in `33-QUALIFICATION.md`.

## Hosted candidate and merge

- **Candidate head** `c74e161` (tree `b487a78e`, equal to the locally qualified `04a12cf` tree), base `eb32be8`, tested merge `e59a2a42`.
- **CI run `48458792916` attempt 1**: all 17 required jobs success, wall 680 s. `perf` (232 s) reported **`ALLOWED`** for nesteroids (+2.81%), runner (+3.02%) and M4_P256K_C256K (+3.01%) at the 3.50% cap, expiry 2027-02-01, `tests/perf/allow.txt` lines 9-11. `PR title` passed.
- **Merged** as squash commit `1a9d7079` at 2026-12-10T02:57:49Z.
- **Resulting-main CI `48460667430` attempt 1**: all 16 required jobs success; `perf` skipped by design; wall 1,050 s; six platform `hashes.txt` byte-identical.
- The non-required Nightly `session-controls` failed with `FAIL entry refusal: exec-unavailable` on intel; the same job also failed on base main `eb32be8`, and the required CI session-controls jobs passed. It is a pre-existing environment flake, not a candidate regression.

## Allow-entry removal

PR **#96** `test(perf): remove the temporary phase 33 allow entries` removed the three R-33-03 lines. CI `48461483712` attempt 1 succeeded (all 17 required jobs; `perf` neutral), and it merged as `7f68c8e`. The +1% gate applies to all future work.

## Release

- Release PR **#95** `chore(main): release 0.1.22` (head `11dfe36`, tested merge `f7df5f4c`) passed CI `48460713250` (17 required jobs incl. `perf`) and merged as `bc93e10` (parent `7f68c8e`).
- Release-source run **`48465471315` attempt 1** succeeded: `release-please` created the draft, the called CI passed 16 required jobs (`ci / perf` skipped), and `publish` (124 s) ran every existing gate. Wall 1,680 s.
- **`v0.1.22` is published and immutable**, 20 assets. The tag resolves to `bc93e10`.
- All 18 archive digests, `SHA256SUMS` (`e46dd346…`) and the receipt (`fd999f5d…`) match the workflow-derived expectations; the receipt attests ABI 1 / revision 17 / format 7 and binds candidate `48458792916`, main `48460667430`, release PR `48460713250` and release source `48465471315`.
- The plan's exact verification printed `release sources and exact published deliverables verified` (exit 0). Full detail in `33-RELEASE.md`.

## Deviations from Plan

- **R-33-04 (owner-authorized test change).** The only test change is the harness isolation described above; it does not weaken any assertion.
- **Release PR ordering.** The release-please PR was opened automatically after the phase merge; its auto-merge was paused so the allow-removal PR could merge first, then it merged manually when green. The release commit is correctly based on the latest main (`7f68c8e`).
- **Evidence-builder path fix.** The first release-evidence run failed because `gh run download` nests artifacts in subdirectories; the builder was corrected to map names to their real paths, then the exact verification passed. No published asset or workflow was changed.

## Known Stubs

None.

## Cleanup

The isolated publication clone under `/tmp`, the downloaded verification assets under `build/phase33-evidence/release-download`, and temporary scripts were task-owned scratch and were removed after verification. No test or build processes remain.

## Self-Check: PASSED

- `33-QUALIFICATION.md`, `33-HOSTED.md`, `33-CI-TIMINGS.md` and `33-RELEASE.md` record the exact sources, runs, digests and receipt identities.
- The campaign report digest is `f690adba…`; the full local workflow was 704/704.
- The plan's exact release verification passed on the published `v0.1.22`.
- No historical run was restarted and no historical record was modified.
