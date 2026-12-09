# Phase 32 local CI timing review

**Measured on the exact qualified candidate
`1ce3401faf06bd6fd55384bb38082424ce015c43` (macOS 26.6.2 arm64, Apple clang
21.0.0, CMake/CTest 4.4.3, Ninja 1.13.2). No CI timing change is made or
justified by this plan.**

This plan measured the local critical path to record actual stage and test
durations after the four DMA corrections. It applies no workflow, job, test,
cap or lane change. The successful corrective retest ran configure, build, all
702 tests and the package step to completion.

## Stage timings

| Stage | Wall time | Notes |
|---|---|---|
| Configure (`cmake --preset ci`, FULL preserved) | 0.1 s | cached tree; `Configuring done (0.1s)` |
| Build (`cmake --build --preset ci`) | about 1 s | 13 runner objects relinked |
| Test (`ctest --preset ci`, 702 tests, jobs=4) | 363.58 s | 702 pass, 0 fail |
| Package (CPack, three ZIP components) | about 1 s | library, libretro and runner ZIPs |
| **Workflow total** | **365 s** | under the 1800 s cap; exit 0 |

The 1800-second process-group watchdog was not triggered. The workflow used
about 20% of the cap. The failed first attempt was 363 s; the successful retest
was 365 s, so the timing is stable.

## Local critical path (slowest tests)

| Seconds | Test | Result |
|---|---|---|
| 220.80 | `retroarch.session.controls` | pass |
| 28.85 | `libretro.runahead` | pass |
| 26.95 | `core.state_runahead` | pass |
| 23.61 | `core.state_fork.stress` | pass |
| 17.87 | `retroarch.session.readiness` | pass |
| 17.49 | `phase21.hosted_evidence.controls` | pass |
| 15.84 | `phase20.hosted_evidence.controls` | pass |
| 11.91 | `runner.write_hashes` | pass |
| 11.31 | `core.state_fork.dabg` | pass |
| 10.87 | `core.state_fork.runner` | pass |

The critical path is dominated by the three `retroarch-session` tests:
**243.75 s of the 363.58 s total (67.0%)**, and `retroarch.session.controls`
alone is 220.80 s (60.7%). Removing or shortening them would change required
session-control coverage, so no safe timing saving is available inside this
plan's scope.

## Label summary (from CTest)

| Label | Time (sec*proc) | Tests |
|---|---|---|
| `retroarch-session` | 243.75 | 3 |
| `vectors` | 2.09 | 258 |
| `perf` | 0.82 | 24 |
| `bench` | 0.76 | 4 |
| `exit_status` | 0.60 | 47 |

## AccuracyCoin stage timings

| Test | Seconds | Result |
|---|---|---|
| `accuracycoin.regression_controls` | 5.41 | pass |
| `accuracycoin.campaign` | 4.91 | pass |
| `accuracycoin.outer_failure` | 1.13 | pass |
| `accuracycoin.baseline_fetch` | 1.13 | pass |
| `accuracycoin.protected_observation` | 1.06 | pass |
| `accuracycoin.driver` | 0.79 | pass |
| `accuracycoin.report` | 0.33 | pass |
| `accuracycoin.input_fingerprint` | 0.32 | pass |
| `accuracycoin.activation` | 0.08 | pass |
| `accuracycoin.protected` | 0.01 | pass |

The full campaign is cheap (4.91 s) and is not the critical path. The candidate
activation gate adds 0.08 s. The full campaign, all protected observation and
the candidate gate together are about 12 s.

## Comparison with the halted 32-05 measurement

The halted attempt measured 372 s at revision 13. The qualified candidate
measures 365 s at revision 16. The difference is run-to-run variance in the
`retroarch-session` tests, not a workflow change: the same presets, jobs, tests
and caps ran. The candidate's local critical path is unchanged in character.

## Comparison with the historical release timings

The v12 release recorded Windows x64 571 s, macOS x64 540 s, macOS session
controls 457 s, and publish 108 s (68 s archive verification, 14 s receipt
generation). Those are hosted, six-platform jobs; this local arm64 measurement
is not a substitute and is not compared as a saving. The hosted paths remain
required and unchanged.

## Conclusion

- No CI timing edit is made. No candidate-specific before/after evidence
  demonstrates a safe saving with every gate preserved.
- The local critical path is the required `retroarch-session` coverage; the
  AccuracyCoin campaign, protected observation and candidate gate add about
  12 s.
- Any future timing proposal must preserve all required jobs, tests,
  acceptance gates and caps, and must be presented as a separate bounded
  addendum for review.
