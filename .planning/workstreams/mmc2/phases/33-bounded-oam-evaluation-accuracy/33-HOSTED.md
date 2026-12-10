# Phase 33 hosted qualification

**Result: BLOCKED at the required candidate `perf` gate. The exact candidate
`9c5c0b9` passed 15 of the 17 required candidate jobs, including all six
platform builds, cross-platform hash equality and both no-FP lanes, but the
required Cachegrind gate measured a uniform +5.60% to +6.03% instructions-per-
frame regression on all three ROMs. `CI required` therefore failed. The
candidate was not merged and no release was attempted.**

## Candidate identity

| Item | Value |
|---|---|
| Pull request | #94 `feat(oam): correct bounded OAM evaluation accuracy` |
| Candidate head | `9c5c0b99c36a06a5102d7abf55553f88b8f42146` |
| Base | `eb32be85c78e1ed64b7ab476189fbfd823aea93c` |
| Candidate tree | `89b472a0567c1b794c9efe791b42ed9e3dedcaf0` |
| Tested merge checkout | `257058905e7f25d8e1bcab98dc5034fef50746dc` (`refs/pull/94/merge`) |
| Candidate CI run | `48431868701`, attempt 1, event `pull_request` |
| PR title run | `48431868584`, attempt 1, success |
| Identity | ABI 1, behaviour revision 17, state format 7 |
| Local qualification | `33-QUALIFICATION.md`, exact source `2ef5c2a`, clean |

The candidate head is a publication commit whose tree equals the locally
qualified tree. The never-pushed execution history remains on the local
`phase/33-oam-evaluation-alignment` branch; the isolated publication checkout
used the repository hooks with no bypass.

## Local release-facing qualification (task 1)

- Hygiene: 15/15 pass, including `hygiene.format` and
  `hygiene.release_version_format` (57.40 s).
- No-FP: `abi.float_scan` passes; `abi.undefined_symbols` reports only the
  documented Apple `stack_chk_fail`/`stack_chk_guard` symbols. Hosted Linux is
  the authority for that job, and both hosted no-FP lanes passed.
- Package: three ZIP components generated; archive inventory and Apple Silicon
  install-line checks pass. Digests are in `33-QUALIFICATION.md`.
- The full local workflow with FULL enabled was already recorded on the same
  source tree in `33-QUALIFICATION.md` (exit 0, 704/704, 401 s).

## Hosted candidate CI (`48431868701`, attempt 1)

Run wall from first job start to last job end: **662 s**, within the
30-minute ceiling. The critical path was
`build (macos-15-intel)` 634 s -> `hash-equality` 8 s -> `CI required` 6 s.

| Job | Seconds | Result |
|---|---|---|
| `build (macos-15-intel, ci, ci-build, macos, x64)` | 634 | success |
| `build (windows-2025, ci-msvc, windows, x64)` | 588 | success |
| `session-controls (macos-15)` | 511 | success |
| `build (windows-11-arm, ci-msvc, windows, arm64)` | 399 | success |
| `build (macos-15, ci, ci-build, macos, arm64)` | 393 | success |
| `asan` | 378 | success |
| `retroarch-e2e` | 309 | success |
| `build (ubuntu-24.04, ci, ci-build, linux, x64)` | 297 | success |
| `session-controls (ubuntu-24.04)` | 276 | success |
| `perf` | 226 | **failure** |
| `build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)` | 184 | success |
| `hygiene` | 38 | success |
| `nofp (ubuntu-24.04)` | 31 | success |
| `nofp (ubuntu-24.04-arm)` | 22 | success |
| `hash-equality` | 8 | success |
| `vector-inventory` | 6 | success |
| `CI required` | 6 | **failure** |

`PR title` passed in 8 s on the same head. `hash-equality` compared the six
platform `hashes.txt` artifacts byte-identical, so determinism and
cross-platform equality hold. The Linux x64 lane ran the full AccuracyCoin
campaign and `accuracycoin.activation` with the tracked dispositions.

## Required perf failure

The perf artifact `phase20-perf-48431868701-1` records:

| ROM | mapper | base Ir/frame | head Ir/frame | delta | delta % | status |
|---|---|---|---|---|---|---|
| nesteroids | 0 | 24,301,160 | 25,663,623 | +1,362,463 | +5.60% | FAIL |
| runner | 1 | 22,588,596 | 23,941,390 | +1,352,794 | +5.98% | FAIL |
| M4_P256K_C256K | 4 | 22,402,601 | 23,754,746 | +1,352,145 | +6.03% | FAIL |

Base `eb32be8`, tested merge `2570589`, Valgrind 3.22.0, GCC 14.2.0. The
unchanged gate fails when a ROM rises by more than 1.00% and
`tests/perf/allow.txt` has no valid line; no allow-list entry was added.

### Diagnosis

The delta is a constant per-frame overhead, not data-dependent behavior: the
three ROMs differ by less than 0.5% of the added cost. Aggregating the
Cachegrind outputs by function attributes the entire material delta to the
inlined PPU loop:

| Function | Base Ir (360 frames) | Head Ir (360 frames) | Delta |
|---|---|---|---|
| `nesturbator__ppu_run_until` | 5,945,340,304 | 6,429,606,535 | +484,266,231 |
| `nesturbator__sio_u8` | 464,968 | 515,508 | +50,540 |
| `ppu_io` | 241,160 | 263,542 | +22,382 |
| `nesturbator__ppu_register_write` | 1,915,662 | 1,918,888 | +3,226 |

+484,266,231 over 360 frames is about +1,345,184 instructions per frame, or
about 15 instructions for each of the 89,342 PPU dots. The added per-dot work
is the pending `$2001` countdown, the OAM2 overflow-latch clear and address
reset, the OAM2 fetch increments, and the expanded inlined sprite-evaluation
path. Static comparison of the base and head `nesturbator__ppu_run_until`
confirms the function grew from 1,411 to 1,579 instructions.

The 1% budget is about 225,000 instructions per frame (about 2.5 per dot). The
single pending-mask countdown check is about 2 instructions per dot (about
0.8%), and the remaining OAM2 state checks and evaluation work exceed the
budget. Restoring the gate therefore requires a bounded hot-path optimization,
not an allow-list entry: the phase success criterion requires the existing
performance limit to stay intact.

## Triage and cleanliness

- PR #64 (`feat(package): qualify NTSC provider package`) and PR #78
  (dependabot action bump) are unrelated and were preserved open.
- The candidate PR #94 remains open with the failed `perf` and `CI required`
  checks. It was not merged, no release PR was created and nothing was
  published.
- The isolated publication checkout is task-owned scratch under
  `build/phase33-publication`; the retained evidence is under
  `build/phase33-evidence/`.

## Preserved stops and decision needed

Run `48431868701` is terminal and is preserved as failed qualification; it was
not restarted, cancelled or re-run. No historical CI, campaign, profiling or
recovery run was restarted. A fresh candidate would be a new head and a new
hosted run, not a restart of this run.

Decision needed before the release path can continue:

1. **Recommended:** authorize a bounded optimization of the OAM evaluation hot
   path that moves the new per-dot state work off the common path or reduces
   it below the 1% budget, keep every behavior and gate unchanged, then run the
   required local checks and a fresh candidate CI on a new head.
2. Accept the measured regression with `tests/perf/allow.txt` entries for the
   three ROMs. This contradicts the phase's "existing performance limit stays
   intact" success criterion and needs explicit owner acceptance.
3. Revise the phase/milestone success criterion. This is the widest change and
   is not recommended while a bounded optimization is plausible.

No merge, release, or historical-record change is authorized by this evidence.
