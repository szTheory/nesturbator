# Phase 34 local CI timing review

**Measured on the exact reviewed candidate `eb5df66` on macOS arm64. No CI
timing change is made or justified by this plan.**

This review measures the exact candidate's local configure, build, test and
package wall times, the CTest per-test and label totals, and the local critical
path after the phase's cartridge, cheat and rendering work. It applies no
workflow, job, test, cap or lane change. The existing hosted candidate and
resulting-main timings from the Phase 33 record are retained as the hosted
baseline; Plan 34-08 owns the new hosted candidate/main/release timings.

## Decision

```
timing_change: none
```

Reason: the local critical path remains the required `retroarch-session`
coverage, which is not safely shortenable inside this phase's scope, and no
same-source before/after measurement demonstrates a safe saving that retains
every required job, test, acceptance gate and configured cap. The AccuracyCoin
campaign, protected observation and candidate activation together are about
5.5 s, well off the critical path. Any future timing proposal must preserve
every required gate and be presented as a separate bounded addendum.

## Hosted baseline (Phase 33 record, unchanged)

| Item | Value |
|---|---|
| Candidate CI run | `48458792916`, attempt 1, 17 required jobs, success |
| Candidate run wall | 680 s |
| Candidate critical path | `build (macos-15)` 275 s after an arm64 queue -> `hash-equality` 5 s -> `CI required` 4 s |
| Resulting-main CI run | `48460667430`, attempt 1, 16 required jobs, success |
| Resulting-main critical path | `build (macos-15)` 275 s after an arm64 queue -> `hash-equality` 6 s -> `CI required` 3 s |
| Resulting-main wall | 1,050 s |
| Phase 33 local workflow | 401 s, 704/704 tests |

The hosted paths and their 39-minute per-build-job caps are unchanged. The new
hosted candidate/main/release timings belong to Plan 34-08.

## Local measurement (exact candidate)

Measured on `eb5df66dc824` (macOS arm64, Apple clang, CMake/CTest 4.4.3,
Ninja 1.13.2) with `NESTURBATOR_ACCURACYCOIN_FULL=ON`, under the 1800-second
process-group watchdog. Exit 0.

The build tree had already been compiled by the qualification preflight, so
configure, build and package are incremental; the test stage dominates the
workflow.

### Stage timings

| Stage | Wall time | Notes |
|---|---|---|
| Configure (`cmake --preset ci`, FULL preserved) | under 1 s | cached tree; `Configuring done (0.0s)` |
| Build (`cmake --build --preset ci`) | 1 s | incremental relink for the current source revision |
| Test (`ctest --preset ci`, 707 tests, jobs=4) | 399 s | 707 pass, 0 fail; `Total Test time (real) = 399.08 sec` |
| Package (CPack, three ZIP components) | under 1 s | library, libretro and runner ZIPs |
| **Workflow total** | **400 s** | under the 1800 s cap; exit 0 |

The 1800-second watchdog was not triggered; the workflow used about 22% of the
cap.

### Local critical path (slowest tests)

| Seconds | Test | Result |
|---|---|---|
| 234.03 | `retroarch.session.controls` | pass |
| 29.87 | `libretro.runahead` | pass |
| 28.05 | `core.state_fork.stress` | pass |
| 27.61 | `core.state_runahead` | pass |
| 22.69 | `phase21.hosted_evidence.controls` | pass |
| 17.66 | `retroarch.session.readiness` | pass |
| 17.31 | `phase20.hosted_evidence.controls` | pass |
| 16.23 | `phase20.hosted_evidence.adapter` | pass |
| 13.28 | `retroarch.marker.qualify` | pass |
| 12.13 | `core.state_fork.dabg` | pass |
| 11.69 | `vectors.registration_policy` | pass |
| 11.23 | `core.state_fork.runner` | pass |
| 11.09 | `runner.write_hashes` | pass |
| 10.28 | `phase20.hosted_evidence.availability` | pass |

### Label summary (from CTest)

| Label | Time (sec*proc) | Tests |
|---|---|---|
| `retroarch-session` | 258.36 | 3 |
| `vectors` | 2.10 | 258 |
| `perf` | 0.91 | 24 |
| `bench` | 0.76 | 4 |
| `exit_status` | 0.60 | 47 |

The three `retroarch-session` tests are 258.36 s of the 399 s test total
(64.7%), and `retroarch.session.controls` alone is 234.03 s (58.7%). Removing
or shortening them would change required session-control coverage, so no safe
timing saving is available inside this plan's scope.

### Phase tests

| Test | Seconds | Result |
|---|---|---|
| `core.mapper_mmc3` | 0.01 | pass |
| `core.mapper_mmc2` | 0.14 | pass |
| `core.cartridge` | 0.06 | pass |
| `core.cheats` | 0.02 | pass |
| `libretro.cheats` | 0.04 | pass |
| `ppu.irq_split` | 0.01 | pass |

### AccuracyCoin stage timings

| Test | Seconds | Result |
|---|---|---|
| `accuracycoin.campaign` | 4.49 | pass |
| `accuracycoin.protected_observation` | 0.97 | pass |
| `accuracycoin.v5_targets` | 0.25 | pass |
| `accuracycoin.activation` | 0.09 | pass |
| `accuracycoin.nmi_targets` | 0.04 | pass |
| `accuracycoin.protected` | 0.00 | pass |

The full campaign, the protected observation and the candidate activation
together are about 5.5 s, well off the critical path.

### Campaign and determinism

The full-workflow campaign ran on clean source `eb5df66dc824`
(`source_dirty=0`, behaviour revision 18) with 146 terminal scored rows, five
DRAW rows and 22/22 pages. Its report SHA-256
`f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` is
identical to the Phase 33 and earlier Phase 34 runs, so the revision-18 pins
and this plan's formatting and comment corrections change no emulated output.
The package step generated the library, libretro and runner ZIPs.

### Comparison with the Phase 33 baseline

The Phase 33 local workflow measured 401 s and 704/704 tests. This candidate
measures 400 s and 707/707 tests. The difference is run-to-run variance in the
`retroarch-session` tests (Phase 33 recorded 249.25 s for
`retroarch.session.controls`; this run 234.03 s), not a workflow change: the
same presets, jobs, tests and caps ran. The three additional registrations are
`core.cheats`, `libretro.cheats` and `ppu.irq_split`; the cartridge tests extend
existing binaries. The candidate's local critical path is unchanged in
character. The hosted baseline above is unchanged and remains the authority for
hosted timing.

## Conclusion

- No CI timing edit is made. No candidate-specific before/after evidence
  demonstrates a safe saving with every gate preserved.
- The local critical path is the required `retroarch-session` coverage; the
  AccuracyCoin campaign, protected observation and candidate gate add about
  5.5 s.
- The existing hosted baseline is retained above; Plan 34-08 appends the new
  hosted candidate/main/release timings.
- Any future timing proposal must preserve all required jobs, tests,
  acceptance gates and caps, and must be presented as a separate bounded
  addendum for review.

## Hosted candidate timings (Plan 34-08)

Measured from candidate CI run `48692216615`, attempt 1, on head `b7809c0` and
tested merge `851ece19`. All 17 jobs succeeded. `timing_change: none`.

| Job | Seconds | Result |
|---|---|---|
| `build (macos-15-intel, ci, ci-build, macos, x64)` | 515 | success |
| `build (macos-15, ci, ci-build, macos, arm64)` | 450 | success |
| `session-controls (macos-15)` | 444 | success |
| `build (windows-2025, ci-msvc, windows, x64)` | 472 | success |
| `build (windows-11-arm, ci-msvc, windows, arm64)` | 411 | success |
| `retroarch-e2e` | 279 | success |
| `session-controls (ubuntu-24.04)` | 296 | success |
| `build (ubuntu-24.04, ci, ci-build, linux, x64)` | 276 | success |
| `asan` | 259 | success |
| `build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)` | 237 | success |
| `perf` | 229 | success |
| `hygiene` | 32 | success |
| `nofp (ubuntu-24.04)` | 39 | success |
| `nofp (ubuntu-24.04-arm)` | 22 | success |
| `vector-inventory` | 18 | success |
| `hash-equality` | 9 | success |
| `CI required` | 3 | success |

Run wall from first job start to last job end: **6,315 s**
(01:41:42Z to 03:26:57Z). Critical path: `build (macos-15)` 450 s after a
95-minute queue -> `hash-equality` 9 s -> `CI required` 3 s. The critical
`build (macos-15)` job spent 409 s in `cmake --workflow --preset ci-build`, 11 s
in `check_archives` and 1 s in `check_install_line`.

Queue observation: the four macOS jobs started 72 to 95 minutes after the run
start, so the run wall exceeded the 1,800-second policy ceiling without any job
exceeding its own cap or failing. The owner chose to observe the same run to
completion rather than restart it. The measured execution times (longest single
job 515 s; Linux x64 build 276 s; asan 259 s) are consistent with the Phase 33
hosted baseline and show no new workflow, job or test cost. No timing change is
proposed.

Non-required Nightly run `48692216624` succeeded; its longest jobs were
`suite-flake` 1,228 s and `session-controls` 601 s, unchanged in character.

## Resulting main and release timings (Plan 34-08)

All three runs below were green or stopped exactly as recorded; `timing_change:
none`.

| Run | Identity | Wall | Critical path |
|---|---|---|---|
| Resulting main | `48706487889`, push, `c65bbb7`, success | 6,456 s | `build (macos-15)` 414 s after a 100-minute queue -> `hash-equality` 16 s -> `CI required` 3 s |
| Release PR | `48706726683`, pull_request, `1ddbdd4`, success | 10,123 s | `build (macos-15)` 348 s after a queue -> `hash-equality` 8 s -> `CI required` 3 s |
| Release source attempt 1 | `48727866130`, push, `6d7ed21`, **failure** | 1,679 s | `ci / build (macos-15-intel)` 838 s -> `ci / CI required` 4 s (failed); `publish` skipped |
| Release source attempt 3 | `48727866130`, push, `6d7ed21`, success | 1,230 s | `ci / build (macos-15-intel)` 594 s -> `hash-equality` 8 s -> `CI required` 3 s -> `publish` 121 s |

The resulting-main and release-PR walls exceeded the 1,800-second ceiling only
from macOS runner queue time: their four macOS jobs started 41-100 minutes and
about 100-160 minutes after the run start respectively, while every job stayed
inside its own cap. The release-source run was under the ceiling.

Longest single jobs: resulting main `build (macos-15-intel)` 701 s; release PR
`build (macos-15-intel)` 668 s; release source `ci / build (macos-15-intel)`
838 s. The release-source failure is a slow-runner timeout of the unchanged
`phase20.hosted_evidence.controls` test at its 120 s cap: the whole Intel suite
took 780.51 s there versus 462.92-617.52 s in the three preceding passing runs,
where the same test took 61-90 s. No workflow, job, test or cap change is
proposed; the measured execution costs are consistent with the existing
baseline and the failure is host contention, not new work.

### Authorized release-source retry (attempt 2)

`gh run rerun 48727866130 --failed` retained the successful `release-please`
job and re-ran only the failed Intel build and its dependents. Every
called-CI job passed; `publish` failed on a GitHub attestation
transparency-log `500`. `timing_change: none`.

| Job | Seconds | Result |
|---|---|---|
| `ci / build (macos-15-intel, ci, ci-build, macos, x64)` | 594 | success |
| `ci / hash-equality` | 8 | success |
| `ci / CI required` | 3 | success |
| `publish` | 18 | failure (attestation transparency-log 500) |

Run wall: **639 s** (11:08:18Z to 11:18:57Z). Critical path: `ci / build
(macos-15-intel)` 594 s -> `hash-equality` 8 s -> `CI required` 3 s ->
`publish` 18 s, failing at the `actions/attest` step before any upload. The
Intel job's 594 s is consistent with the 515-838 s range measured on the
earlier runs, so no timing change is proposed; the publish failure is an
external service error, not new work.

### Authorized `publish` retry (attempt 3, success)

`gh run rerun 48727866130 --failed` re-ran only the failed `publish` job (all CI
was already green on attempt 2). `timing_change: none`.

| Job | Seconds | Result |
|---|---|---|
| `ci / build (macos-15-intel, ci, ci-build, macos, x64)` | 594 | success |
| `ci / hash-equality` | 8 | success |
| `ci / CI required` | 3 | success |
| `publish` | 121 | success |

Run wall: **1,230 s** (11:08:24Z to 11:28:54Z), under the 30-minute ceiling.
`publish` waited 8 m 18 s in the runner queue after `ci / CI required`, then ran
121 s; its longest steps were "Each archive verifies" 69 s, "Generate the
release-bound provider receipt" 21 s and "Attest provider receipt" 5 s. The
publish duration is consistent with the Phase 33 record (124 s), so no timing
change is proposed.
