# Phase 34 hosted qualification

**Result: QUALIFIED at the hosted candidate. PR #99 head `b7809c0` (tree
`091615ab`, whose production source is the locally qualified `eb5df66` tree
`ffc3b048`) passed all 17 required candidate jobs on CI run `48692216615`
attempt 1, including the PR-only `perf` gate at +0.68% / +0.74% / +0.76% for
nesteroids, runner and M4_P256K_C256K under the unchanged +1% limit, and the
`PR title` check. The tested merge `851ece19` is green. The run wall was
6,315 s, over the 1,800-second policy ceiling only because four macOS jobs
queued for 72 to 95 minutes; the owner chose to observe that same run to
completion rather than restart it, and no run was restarted.**

**Release outcome: PUBLISHED.** Release-source attempt 2 of run `48727866130`
passed every called-CI job, including the previously timed-out `ci / build
(macos-15-intel)`, `ci / hash-equality` and `ci / CI required`, but `publish`
failed on a GitHub attestation transparency-log `500` before uploading any
asset. The owner then authorized one targeted retry of the failed `publish` job
on the same run and head. Attempt 3 re-ran only `publish` and published
`v0.1.23` at 2026-12-11T11:28:51Z; the release is immutable with all 20 assets
verified. No CI job was re-run on attempt 3 and no historical run was
restarted.

## Candidate identity

| Item | Value |
|---|---|
| Pull request | #99 `feat(compat): fix StarTropics RAM, accept Punch-Out!!, and add Game Genie cheats` |
| Candidate head | `b7809c00f2471aad47de6c9c83f78651be5c5928` |
| Candidate tree | `091615ab2732216d30e8efbc770d61ef14cf0d3e` |
| Base | `f5a527a2698a952bccd279f1cde3244b845ce5ff` (`main` at v14 closeout) |
| Tested merge checkout | `851ece19c8bb1fee718f51794e6154b14d470469` (`refs/pull/99/merge`) |
| Candidate CI run | `48692216615`, attempt 1, event `pull_request`, **success** |
| PR title run | `48692216713`, attempt 1, **success** |
| Local qualification | `34-QUALIFICATION.md`, exact commit `eb5df66`, tree `ffc3b048`, 707/707 in 400 s |
| Identity | ABI 1, behaviour revision 18, state format 7 |
| Library version | `0.1.22` (the release commit raises it) |

### Reviewed source versus publication tree

The local qualification names `eb5df66dc824af03740bc9e63f1142c260293793` with
tree `ffc3b048d1e77f5d222b4bd985f9d3584ef4cd63`. The publication head `b7809c0`
has tree `091615ab2732216d30e8efbc770d61ef14cf0d3e`. `git diff --stat
eb5df66..3f6210e` lists exactly eight `.planning` evidence and bookkeeping files
(`REQUIREMENTS.md`, `ROADMAP.md`, `STATE.md`, `state.json`, `34-07-SUMMARY.md`,
`34-CHEAT-EVIDENCE.md`, `34-CI-TIMINGS.md`, `34-QUALIFICATION.md`) and no
production source, test, workflow or package file. The publication commit is the
two evidence-only commits `7904a62` and `3f6210e` on top of the qualified
source, squashed onto the v14 base.

The candidate CI re-ran the archive inventory and the macOS install-line checks
on the publication tree in the `build (macos-15)` job (steps
`check_archives.cmake` 11 s and `check_install_line.cmake` 1 s, both success),
so the tree change after the local workflow was covered by the hosted run.

## Hosted candidate CI (`48692216615`, attempt 1)

Run wall from first job start to last job end: **6,315 s**
(2026-12-11T01:41:42Z to 03:26:57Z). All 17 jobs succeeded.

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

Critical path: `build (macos-15)` started at 03:16:44Z after a 95-minute queue,
ran 450 s to 03:24:14Z -> `hash-equality` started 03:26:36Z after an artifact
queue gap and ran 9 s -> `CI required` ran 3 s, ending last at 03:26:57Z. The
longest single execution was `build (macos-15-intel)` at 515 s. Inside the
critical `build (macos-15)` job, `cmake --workflow --preset ci-build` took 409 s,
`check_archives` 11 s and `check_install_line` 1 s.

`hash-equality` compared the six platform `hashes.txt` artifacts byte-identical,
so determinism and cross-platform equality hold. The Linux x64 lane ran the full
AccuracyCoin campaign and `accuracycoin.activation` with the tracked
dispositions.

### Ceiling breach: queue-induced, observed not restarted

The run exceeded the 1,800-second policy ceiling at 6,315 s. The cause is macOS
runner queue time, not test or build duration: the four macOS jobs started at
02:53:46Z (`retroarch-e2e`, 72 minutes after the run start), 02:56:43Z
(`session-controls (macos-15)`), 03:06:11Z (`build (macos-15-intel)`) and
03:16:44Z (`build (macos-15)`, 95 minutes after the run start). Every job that
started completed inside its configured per-job cap, and no job failed. The
owner chose to observe this same run to completion rather than restart it; the
run is the required candidate evidence and was not restarted or re-run.

## Required perf gate

The perf job log (`phase20-perf-48692216615-1`) records base `f5a527a`, tested
merge `851ece19`, candidate head `b7809c0`, Valgrind 3.22.0 and GCC 14.2.0
(`gcc-14 (Ubuntu 14.2.0-4ubuntu2~24.04.1) 14.2.0`):

| ROM | mapper | base Ir/frame | head Ir/frame | delta | delta % | status |
|---|---|---|---|---|---|---|
| nesteroids | 0 | 24,986,329 | 25,157,913 | +171,583 | +0.68% | ok |
| runner | 1 | 23,271,010 | 23,443,609 | +172,598 | +0.74% | ok |
| M4_P256K_C256K | 4 | 23,077,337 | 23,253,600 | +176,263 | +0.76% | ok |

Exact log lines:

```
| nesteroids | 0 | 24986329 | 25157913 | +171583 | +0.68% | ok |
| runner | 1 | 23271010 | 23443609 | +172598 | +0.74% | ok |
| M4_P256K_C256K | 4 | 23077337 | 23253600 | +176263 | +0.76% | ok |
```

All three ROMs are under the unchanged +1.00% limit and `tests/perf/allow.txt`
has no phase entry, so the gate applied directly. The workload pins and the
gate are unchanged.

## Non-required Nightly lane

Nightly run `48692216624` (pull_request) completed success: `execution-fuzz`,
`rom-loader-fuzz`, `state-fuzz`, `vectors-full`, `mmc3-oracle`, `suite-flake`
(1,228 s) and `session-controls` (601 s) all passed; `report` was skipped by
design. This lane is not a required check and is recorded for completeness.

## Triage and cleanliness

- PR #99 is the only open phase PR. No unrelated PR was changed.
- The candidate run is task-owned evidence; the perf log is retained under
  `/tmp/p34ev/` only as scratch and is not committed.
- No commercial ROM bytes, saves, captures, output hashes or personal paths are
  included in this record.

## Merge and resulting main

PR #99 merged by squash at 2026-12-11T03:31:56Z as
`c65bbb73c315aa0da68420fd2baa0e4bc232ff3b`.

Resulting-main CI run `48706487889`, attempt 1, event `push`, **success**, all
16 required jobs passing; `perf` is skipped by design on a push. Run wall from
first job start to last job end: **6,456 s** (03:31:59Z to 05:19:35Z), again
over the 1,800-second ceiling only from macOS runner queue time (the four macOS
jobs started 41 to 100 minutes after the run start). No job exceeded its cap and
no job failed; the run was observed, not restarted.

| Job | Seconds | Result |
|---|---|---|
| `build (macos-15-intel, ci, ci-build, macos, x64)` | 701 | success |
| `build (macos-15, ci, ci-build, macos, arm64)` | 414 | success |
| `session-controls (macos-15)` | 460 | success |
| `build (windows-2025, ci-msvc, windows, x64)` | 339 | success |
| `build (windows-11-arm, ci-msvc, windows, arm64)` | 409 | success |
| `retroarch-e2e` | 315 | success |
| `session-controls (ubuntu-24.04)` | 281 | success |
| `build (ubuntu-24.04, ci, ci-build, linux, x64)` | 380 | success |
| `asan` | 390 | success |
| `build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)` | 238 | success |
| `hygiene` | 47 | success |
| `nofp (ubuntu-24.04)` | 27 | success |
| `nofp (ubuntu-24.04-arm)` | 18 | success |
| `vector-inventory` | 17 | success |
| `hash-equality` | 16 | success |
| `CI required` | 3 | success |
| `perf` | - | skipped by design on push |

Critical path: `build (macos-15)` started at 05:12:17Z after a 100-minute queue,
ran 414 s -> `hash-equality` 16 s -> `CI required` 3 s, ending last at
05:19:35Z. All six platform `hashes.txt` artifacts were produced and compared
byte-identical, and the Linux x64 lane ran the full AccuracyCoin campaign and
candidate activation.

The Release workflow run `48706487886` on the same push (attempt 1, success,
03:31:59Z to 03:33:59Z) created release PR #100 `chore(main): release 0.1.23`
and enabled auto-merge; its `ci` and `publish` jobs were skipped because that
push created the release pull request rather than a release.

## Release source

Release PR #100 `chore(main): release 0.1.23` merged at 2026-12-11T06:23:01Z as
`6d7ed2166c690f9ed348990d936008c8ecd713c3` after its required CI run
`48706726683` (attempt 1) passed all 17 jobs, including a neutral `perf` gate
(+0.00% on all three ROMs) and both macOS builds. Its title run `48706726704`
passed. The run wall was 10,123 s, over the ceiling only from macOS queue time.

Release-source run `48727866130`, attempt 1, event `push`, head `6d7ed21`,
**failure**, wall **1,679 s** (06:23:07Z to 06:51:06Z), under the 30-minute
ceiling. `release-please` created the draft `v0.1.23`. Fifteen called-CI jobs
passed; `ci / build (macos-15-intel)` failed and `ci / CI required` failed;
`ci / hash-equality` and `publish` were skipped.

| Job | Seconds | Result |
|---|---|---|
| `ci / build (macos-15-intel, ci, ci-build, macos, x64)` | 838 | failure |
| `ci / build (windows-2025, ci-msvc, windows, x64)` | 591 | success |
| `ci / session-controls (macos-15)` | 469 | success |
| `ci / build (windows-11-arm, ci-msvc, windows, arm64)` | 405 | success |
| `ci / retroarch-e2e` | 348 | success |
| `ci / build (macos-15, ci, ci-build, macos, arm64)` | 316 | success |
| `ci / build (ubuntu-24.04, ci, ci-build, linux, x64)` | 298 | success |
| `ci / asan` | 274 | success |
| `ci / session-controls (ubuntu-24.04)` | 263 | success |
| `ci / build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)` | 235 | success |
| `ci / hygiene` | 43 | success |
| `ci / nofp (ubuntu-24.04)` | 21 | success |
| `ci / nofp (ubuntu-24.04-arm)` | 21 | success |
| `ci / vector-inventory` | 8 | success |
| `release-please` | 16 | success |
| `ci / CI required` | 4 | failure |
| `ci / hash-equality` | - | skipped |
| `ci / perf` | - | skipped by design on push |
| `publish` | - | skipped |

The failure is test #185 `phase20.hosted_evidence.controls` hitting its 120 s
`TIMEOUT` on a slow Intel runner (whole suite 780.51 s, versus 462.92-617.52 s
in the three preceding passing runs where the same test took 61-90 s). It is a
slow-runner timeout of an unchanged test, not an emulator assertion or behavior
regression, but it is a red required check on the release head, so publication
stopped. The terminal run was not restarted. Publication detail and the draft
state are in `34-RELEASE.md`.

## Authorized release-source retry (attempt 2)

The owner authorized exactly one fresh release-source attempt on `6d7ed21`.
The retry re-ran only the failed job and its dependents
(`gh run rerun 48727866130 --failed`), so the successful `release-please`
job and its outputs were retained. A full re-run would have skipped `publish`:
attempt 1 had moved PR #100 from `autorelease: pending` to
`autorelease: tagged`, so release-please would report no created release.

Run `48727866130`, attempt 2, event `push`, head `6d7ed21`, **failure**, wall
**639 s** (11:08:18Z to 11:18:57Z), well under the 30-minute ceiling. The
`release-please` job was not re-run. The re-run jobs were:

| Job | Seconds | Result |
|---|---|---|
| `ci / build (macos-15-intel, ci, ci-build, macos, x64)` | 594 | success |
| `ci / hash-equality` | 8 | success |
| `ci / CI required` | 3 | success |
| `publish` | 18 | **failure** |

Every called-CI job was green, including the previously timed-out
`phase20.hosted_evidence.controls`, so the Intel build and the full required
CI rollup passed on this attempt. `publish` then failed in
`actions/attest@1e69f48acb82d1966a394da916b4c1698aa569d6` while attesting
`dist/SHA256SUMS`:

```
##[error]InternalError: error creating tlog entry - (500) unexpected result from transparency log
Error: (500) unexpected result from transparency log
```

The failure is a GitHub-hosted attestation/transparency-log service error, not
a source, test or archive failure. It occurred before the "Upload to the draft
release" step, so no archive, `SHA256SUMS` or receipt was uploaded. The
`publish` job log is
<https://github.com/szTheory/nesturbator/actions/runs/48727866130/job/149937719943>.

That release-source retry was then spent. The owner authorized one targeted
retry of the failed `publish` job on the same run and head; it is recorded
below.

## Authorized `publish` retry (attempt 3, success)

The owner authorized one targeted retry of the failed `publish` job on run
`48727866130` and head `6d7ed21`, with no CI re-run and no new workflow. The
retry was again `gh run rerun 48727866130 --failed`; only `publish` was still
failing, so only it and its dependents re-ran.

Run `48727866130`, attempt 3, event `push`, head `6d7ed21`, **success**, wall
**1,230 s** (11:08:24Z to 11:28:54Z), under the 30-minute ceiling. The re-run
jobs were:

| Job | Seconds | Result |
|---|---|---|
| `ci / build (macos-15-intel, ci, ci-build, macos, x64)` | 594 | success |
| `ci / hash-equality` | 8 | success |
| `ci / CI required` | 3 | success |
| `publish` | 121 | success |

`publish` queued 8 m 18 s for a runner after `ci / CI required`, then completed
every gate: 18-archive inventory, `SHA256SUMS`, checksum attestation, draft
upload, per-archive attestation, provider-receipt generation and attestation, a
byte-flipped archive rejection, draft metadata, publication and published
metadata. `v0.1.23` published at 2026-12-11T11:28:51Z and is immutable. The
release-source job inventory is now 17 of 17 required jobs green on `6d7ed21`.
Publication detail and asset digests are in `34-RELEASE.md`.

## Next

The release is published and immutable, the phase PR is merged on `main`, and
the phase evidence is complete. Phase 34 is ready for milestone closeout.
