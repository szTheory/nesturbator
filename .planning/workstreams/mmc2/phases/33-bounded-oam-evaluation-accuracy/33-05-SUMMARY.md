---
phase: 33-bounded-oam-evaluation-accuracy
plan: "05"
subsystem: qualification
tags: [hosted-qualification, release, perf-gate, allow-list, r-33-04]
requires:
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "04"
    provides: Exact-candidate campaign qualification and the f690adba report digest
  - phase: 33-bounded-oam-evaluation-accuracy
    plan: "06"
    provides: Behavior-preserving hot-path restructuring and the measured performance floor
provides:
  - Exact-candidate local release-facing qualification on the R-33-04 head
  - Hosted candidate, resulting-main and release evidence (in progress)
affects: [33-05, milestone-v14-audit]

status: in_progress
actuals:
  tokens: 12000
  tasks: 1
  commits: 2
  plan_head_before: f3f757e
  plan_head_after: 8a73630

tech-stack:
  added: []
  patterns:
    - "Isolate perf harnesses from mutable production review state with an empty fixture allow file"

key-files:
  created:
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-05-SUMMARY.md
  modified:
    - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-QUALIFICATION.md
    - .planning/workstreams/mmc2/STATE.md

key-decisions:
  - "R-33-04 (owner): the perf self-test and phase20/21 recomputation read an empty fixture allow file; the hosted perf job keeps reading the production file. No assertion, threshold, pin, hash or identity changed."

requirements-completed: []
---

# Phase 33 Plan 05: Hosted Candidate, Merge and Release Summary

**One-liner:** R-33-04 isolated the perf harnesses from the production allow file; the exact head `8a73630` passes the full local workflow 704/704 with campaign digest `f690adba…`, and the hosted candidate, merge and release follow.

## Local qualification on the exact head

| Check | Result |
|---|---|
| `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON && cmake --workflow --preset ci` | **exit 0, 704/704, 395 s** |
| Campaign report `build/ci/accuracycoin/full/report.tsv` | SHA-256 `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` |
| `cmake --workflow --preset hygiene` | exit 0, 15/15, 36 s |
| `cmake --workflow --preset nofp` | exit 8, 4/5; `abi.float_scan` passes; `abi.undefined_symbols` is the documented macOS Apple limitation |
| `cpack --preset ci` | three 0.1.21 macOS arm64 ZIPs |
| `check_archives.cmake` | all three `ok` |
| `check_install_line.cmake` | extracts the core and `.info`, exit 0 |

Package digests: library `6d16e77c4ea4081ec25333ae7b4f625d5cdb8a222ea977f7c45c6efc814f565f`; libretro `ddb26845696705b68a91b73f98275bc83a2fc4673618f699cb578c38addcfe2b`; runner `d8962ca0bba90b7b843eb519782506195603d0177e374c2d3effa7216d526ddc`.

## Resolution of the allow-entry/test interaction

The first run on `f3f757e` was 693/704: the R-33-03 production allow entries were read by the perf self-tests (frozen `TODAY=2026-10-12`) and the phase20/21 recomputation (3.50% caps allowed synthetic +1.01%/+1.33% regressions). Decision R-33-04 gives both harnesses `tests/perf/fixtures/allow-empty.txt`; the hosted `perf` job still reads `tests/perf/allow.txt`. The 11 failures are gone and no assertion, threshold, pin, hash or identity changed. Full detail in `33-QUALIFICATION.md`.

## Hosted candidate, merge and release

Pending. This section will record the phase PR, hosted candidate run/attempt and `perf` `ALLOWED` lines, resulting-main CI, the follow-up allow-entry removal PR, the release PR and release-source run, tag/version, archive digests, `SHA256SUMS`, attestations and the provider receipt.

## Deviations from Plan

- **R-33-04 (owner-authorized test change).** The only test change is the harness isolation described above; it does not weaken any assertion.

## Known Stubs

None.

## Cleanup

Task-owned logs are under `build/phase33-evidence/`; temporary scratch is removed.

## Self-Check: PENDING

Filled after the hosted and release stages.
