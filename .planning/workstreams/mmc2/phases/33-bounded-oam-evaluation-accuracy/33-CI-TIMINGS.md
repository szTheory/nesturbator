# Phase 33 local CI timing review

**Measured on the exact reviewed candidate on macOS arm64. No CI timing change
is made or justified by this plan.**

This review measures the exact candidate's local configure/build/test/package
wall times, the CTest per-test and label totals, the campaign stage times and
the local critical path after the three OAM corrections and the `$2001` effect
delay. It applies no workflow, job, test, cap or lane change. The existing
hosted candidate and resulting-main timings from the Phase 32 record are
retained as the hosted baseline; Plan 33-05 appends the new hosted
candidate/main/release timings after its runs.

## Decision

```
timing_change: none
```

Reason: the local critical path remains the required `retroarch-session`
coverage, which is not safely shortenable inside this phase's scope, and no
same-source before/after measurement demonstrates a safe saving that retains
every required job, test, acceptance gate and configured cap. The
AccuracyCoin campaign, protected observation and candidate gate are a small
fraction of the run. Any future timing proposal must preserve every required
gate and be presented as a separate bounded addendum.

## Hosted baseline (Phase 32 record, unchanged)

| Item | Value |
|---|---|
| Candidate CI run | `48235232710`, attempt 1, 17 required jobs, all success |
| Candidate run wall (first job start to last job end) | 1,619 s |
| Candidate critical path | `build (macos-15-intel)` 1,056 s -> `hash-equality` 14 s -> `CI required` 5 s |
| Linux x64 candidate lane | 271 s including `accuracycoin.campaign` and `accuracycoin.activation` |
| Resulting-main CI run | `48238893694`, 16 required jobs, success |
| Resulting-main critical path | `build (macos-15-intel)` 684 s -> `hash-equality` 7 s -> `CI required` 6 s |
| Resulting-main wall | 981 s |
| Phase 32 local workflow | 365 s, 702/702 tests, dominated by `retroarch.session.controls` |

The hosted paths and their 39-minute per-build-job caps are unchanged. The
new hosted candidate/main/release timings belong to Plan 33-05.

## Local measurement (exact candidate)

Measured on `97f704c369ba` (macOS 26.6.2 arm64, Apple clang 21.0.0,
CMake/CTest 4.4.3, Ninja 1.13.2) with `NESTURBATOR_ACCURACYCOIN_FULL=ON`,
under the 1800-second process-group watchdog. Exit 0.

### Stage timings

| Stage | Wall time | Notes |
|---|---|---|
| Configure (`cmake --preset ci`, FULL preserved) | 0.1 s | cached tree; `Configuring done (0.1s)` |
| Build (`cmake --build --preset ci`) | about 0.3 s | incremental runner relink for the current source revision |
| Test (`ctest --preset ci`, 704 tests, jobs=4) | 400.20 s | 704 pass, 0 fail |
| Package (CPack, three ZIP components) | about 0.5 s | library, libretro and runner ZIPs |
| **Workflow total** | **401 s** | under the 1800 s cap; exit 0 |

The 1800-second watchdog was not triggered; the workflow used about 22% of the
cap. The test stage is 400.20 s of the 401 s wall, so configure, build and
package together took about 0.8 s on the already-built tree.

### Local critical path (slowest tests)

| Seconds | Test | Result |
|---|---|---|
| 249.25 | `retroarch.session.controls` | pass |
| 32.07 | `libretro.runahead` | pass |
| 29.12 | `core.state_runahead` | pass |
| 25.29 | `core.state_fork.stress` | pass |
| 18.09 | `phase21.hosted_evidence.controls` | pass |
| 17.75 | `retroarch.session.readiness` | pass |
| 15.60 | `phase20.hosted_evidence.controls` | pass |
| 12.38 | `core.state_fork.M4_P256K_C256K` | pass |
| 12.35 | `core.state_fork.runner` | pass |
| 12.21 | `core.state_fork.dabg` | pass |
| 11.94 | `runner.write_hashes` | pass |

### Label summary (from CTest)

| Label | Time (sec*proc) | Tests |
|---|---|---|
| `retroarch-session` | 272.52 | 3 |
| `vectors` | 2.14 | 258 |
| `perf` | 0.82 | 24 |
| `bench` | 0.79 | 4 |
| `exit_status` | 0.64 | 47 |

The three `retroarch-session` tests are 272.52 s of the 400.20 s total
(68.1%), and `retroarch.session.controls` alone is 249.25 s (62.3%). Removing
or shortening them would change required session-control coverage, so no safe
timing saving is available inside this plan's scope.

### AccuracyCoin stage timings

| Test | Seconds | Result |
|---|---|---|
| `accuracycoin.campaign` | 4.87 | pass |
| `accuracycoin.protected_observation` | 1.05 | pass |
| `accuracycoin.v5_targets` | 0.31 | pass |
| `accuracycoin.activation` | 0.14 | pass |
| `accuracycoin.nmi_targets` | 0.06 | pass |
| `accuracycoin.protected` | 0.00 | pass |
| `perf.roms_render` | 0.38 | pass |
| `runner.write_hashes.content` | 0.01 | pass |

The full campaign, the protected observation and the candidate activation
together are about 6 s, well off the critical path.

### Campaign and determinism

The full-workflow campaign ran on clean source `97f704c369ba`
(`source_dirty=0`, behaviour revision 17) with 146 terminal scored rows, five
DRAW rows and 22/22 pages. Its report SHA-256
`f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` is
identical to the two pre-workflow campaign runs (`de72f39` and `f5d46a1`), so
the dispositions and timing-document commits change no emulated output. The
package step generated the library, libretro and runner ZIPs.

### Comparison with the Phase 32 baseline

The Phase 32 local workflow measured 365 s. This candidate measures 401 s. The
difference is run-to-run variance in the `retroarch-session` tests (Phase 32
recorded 243.75 s for that label; this run 272.52 s), not a workflow change:
the same presets, jobs, tests and caps ran. The candidate's local critical path
is unchanged in character. The hosted candidate (1,619 s) and resulting-main
(981 s) baselines above are unchanged and remain the authority for hosted
timing.

## Conclusion

- No CI timing edit is made. No candidate-specific before/after evidence
  demonstrates a safe saving with every gate preserved.
- The local critical path is the required `retroarch-session` coverage; the
  AccuracyCoin campaign, protected observation and candidate gate add about
  6 s.
- The existing hosted baseline is retained above; Plan 33-05 appends the new
  hosted candidate/main/release timings.
- Any future timing proposal must preserve all required jobs, tests,
  acceptance gates and caps, and must be presented as a separate bounded
  addendum for review.

## Plan 33-05 hosted candidate measurement (failed perf gate)

`timing_change: none` is unchanged. The exact candidate `9c5c0b9` ran as CI
`48431868701` attempt 1 on `pull_request`. The run is terminal: 15 required
jobs passed, the PR-only `perf` gate failed, and `CI required` therefore
failed. No workflow, job, test, cap or lane was changed.

| Item | Value |
|---|---|
| Run wall (first job start to last job end) | 662 s |
| Critical path | `build (macos-15-intel)` 634 s -> `hash-equality` 8 s -> `CI required` 6 s |
| Longest job | `build (macos-15-intel)` 634 s |
| Second longest | `build (windows-2025)` 588 s |
| `session-controls (macos-15)` | 511 s |
| `perf` | 226 s (failed on the unchanged +1% gate) |
| `asan` | 378 s |
| `retroarch-e2e` | 309 s |
| Linux x64 build (full campaign) | 297 s |
| PR title | 8 s, success |

The measured `perf` result was a uniform +5.60% (nesteroids), +5.98% (runner)
and +6.03% (M4_P256K_C256K) instructions-per-frame regression. The 662 s run
wall is well inside the 30-minute ceiling; the failure is a real source
regression, not a timing or queue problem. The diagnosis and decision needed
are in [`33-HOSTED.md`](33-HOSTED.md). No timing edit is justified by this
failed candidate.

## Plan 33-05 qualified candidate, resulting main and follow-up measurement

`timing_change: none` is unchanged. The qualified candidate `c74e161` (tree
`b487a78e`), its squash merge `1a9d7079`, the follow-up allow-removal PR #96
(head `aee7d50`, merged `7f68c8e`) and release PR #95 were measured from their
actual GitHub runs. No workflow, job, test, cap or lane was changed.

### Hosted candidate CI `48458792916` attempt 1

| Item | Value |
|---|---|
| Run wall (first job start to last job end) | 680 s |
| Critical path | `build (macos-15)` 275 s after an arm64 queue -> `hash-equality` 5 s -> `CI required` 4 s |
| Longest execution | `build (windows-2025)` 588 s |
| `perf` | 232 s, `ALLOWED` (+2.81% / +3.02% / +3.01%) |
| `PR title` | 4 s, success |

### Resulting-main CI `48460667430` attempt 1

| Item | Value |
|---|---|
| Run wall (first job start to last job end) | 1,050 s |
| Critical path | `build (macos-15)` 275 s after an arm64 queue -> `hash-equality` 6 s -> `CI required` 3 s |
| Longest execution | `build (macos-15-intel)` 625 s |
| `perf` | skipped by design on a push |

### Follow-up allow-entry removal PR #96 CI `48461483712` attempt 1

| Item | Value |
|---|---|
| Run wall (first job start to last job end) | 1,783 s |
| Critical path | `build (macos-15-intel)` 864 s after a queue -> `hash-equality` 11 s -> `CI required` 5 s |
| `perf` | 278 s, pass (neutral: emulation source unchanged) |

### Release PR #95 CI `48460713250` attempt 1

All 17 required jobs succeeded, including `perf` on the unchanged +1% gate; the
`PR title` run `48460713334` succeeded.

### Release-source run `48465471315` attempt 1

| Item | Value |
|---|---|
| Run wall (first job start to last job end) | 1,680 s |
| Critical path | `ci / build (macos-15-intel)` 703 s after a queue -> `ci / hash-equality` 8 s -> `ci / CI required` 2 s -> `publish` 124 s |
| Longest execution | `ci / build (macos-15-intel)` 703 s |
| `release-please` | 12 s, success |
| `publish` | 124 s, success |
| `ci / perf` | skipped by design on a push |

### Interpretation

The macOS arm64 and Intel runner queues dominate each wall, not the test work.
The critical path is the last-finishing macOS build plus the 5-11 s
`hash-equality` and 2-5 s `CI required` rollups; publication adds about 124 s.
No gate, cap or lane change is justified; every existing cap remains.
