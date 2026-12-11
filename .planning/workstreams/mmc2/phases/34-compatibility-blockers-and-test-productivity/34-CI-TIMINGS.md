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
