# Phase 34 release

**Result: `v0.1.23` is published and immutable. The exact 18 archives,
`SHA256SUMS` and the provider receipt verify against the release workflow's own
artifacts, and the plan's exact verification passed.**

The normal release-please path selected `v0.1.23` for the Phase 34
`feat(compat)` squash commit. Release-source run `48727866130` attempt 1 failed
one required job (`ci / build (macos-15-intel)` timed out an unchanged test on a
slow runner), and the owner authorized exactly one retry. Attempt 2 passed every
called-CI job but `publish` failed in `actions/attest` with a GitHub
transparency-log `500` before uploading anything. The owner then authorized one
targeted retry of the failed `publish` job on the same head. Attempt 3 published
`v0.1.23`; all 20 assets, their digests and the receipt verify. No historical run
was restarted and no gate was bypassed.

## Release source

The normal release-please path selected `v0.1.23` for the Phase 34
`feat(compat)` squash commit. No version was inherited and no older release or
draft was rewritten.

| Item | Value |
|---|---|
| Release pull request | #100 `chore(main): release 0.1.23` |
| Release PR head | `1ddbdd46d9e5d6a5f38b98901b49e9df1365199c` |
| Release PR base | `c65bbb73c315aa0da68420fd2baa0e4bc232ff3b` (implementation merge) |
| Release PR tested merge | `ff77318870431fa285ba4428eb82e516f416b90e` (`refs/pull/100/merge`, from the perf job log) |
| Release commit (`release_sha`) | `6d7ed2166c690f9ed348990d936008c8ecd713c3` |
| Release commit parent | `c65bbb73c315aa0da68420fd2baa0e4bc232ff3b` |
| Tag | `v0.1.23` -> `6d7ed21` |
| Release PR CI | `48706726683`, attempt 1, success (17 required jobs incl. `perf`) |
| Release PR title | `48706726704`, attempt 1, success |
| Release-source run (`release_pr:` #100) | `48727866130`, attempt 3, success |
| Implementation main (phase PR merge) | `c65bbb73c315aa0da68420fd2baa0e4bc232ff3b` |
| Candidate PR | #99 head `b7809c0`, tested merge `851ece19` |

The generated release changes are version-only: `version.txt` and
`.release-please-manifest.json` at `0.1.23`, the `CHANGELOG.md` 0.1.23 entry
citing #99 and `c65bbb7`, the `include/nesturbator.h` patch macro, the README
install snippet and the libretro `display_version`. No behavior, test, workflow
or dependency change.

Release PR #100's required CI run `48706726683` passed all 17 jobs, including
`perf`, which was neutral for all three ROMs (base `c65bbb7`, tested merge
`ff77318`):

```
| nesteroids | 0 | 25157913 | 25157913 | +0 | +0.00% | ok |
| runner | 1 | 23443609 | 23443609 | +0 | +0.00% | ok |
| M4_P256K_C256K | 4 | 23253600 | 23253600 | +0 | +0.00% | ok |
```

The run wall was 10,123 s, over the 1,800-second ceiling only from macOS runner
queue time; no job failed and the run was observed, not restarted.

## Publication

The Release workflow run `48727866130` is bound to `6d7ed21`. It reached a
published release on attempt 3, after two recorded failures on the same head.
The `release-please` job ran once (attempt 1, 16 s) and created the draft
`v0.1.23` and its tag; every retry retained it.

### Attempt 1 (failure, not restarted)

- Called CI ran 17 jobs on `6d7ed21`; `ci / perf` is skipped by design on a
  push. Fifteen passed.
- `ci / build (macos-15-intel)` failed after 838 s: test #185
  `phase20.hosted_evidence.controls` hit its 120 s `TIMEOUT` on a slow Intel
  runner (whole suite 780.51 s versus 462.92-617.52 s in the three preceding
  passing runs, where the same test took 61-90 s).
- `ci / CI required` then failed; `ci / hash-equality` and `publish` were
  skipped. No asset was uploaded.
- Run wall: **1,679 s** (06:23:07Z to 06:51:06Z), under the 30-minute ceiling.

### Attempt 2 (failure, authorized retry)

The owner authorized exactly one fresh release-source attempt on `6d7ed21`.
It ran as `gh run rerun 48727866130 --failed`, which re-runs the failed job and
its dependents while retaining the successful `release-please` job and its
outputs. A full re-run would not have published: attempt 1 had moved PR #100 to
`autorelease: tagged`, so release-please would report no created release and
`ci`/`publish` would be skipped.

| Item | Value |
|---|---|
| Run | `48727866130`, attempt 2, event `push`, head `6d7ed21` |
| Wall | 639 s (11:08:18Z to 11:18:57Z) |
| `ci / build (macos-15-intel)` | 594 s, success |
| `ci / hash-equality` | 8 s, success |
| `ci / CI required` | 3 s, success |
| `publish` | 18 s, **failure** |

All called-CI jobs were green, including the test that timed out on attempt 1.
`publish` then failed in
`actions/attest@1e69f48acb82d1966a394da916b4c1698aa569d6` while attesting
`dist/SHA256SUMS`:

```
##[error]InternalError: error creating tlog entry - (500) unexpected result from transparency log
Error: (500) unexpected result from transparency log
```

This was a GitHub-hosted attestation transparency-log service error, not a
source, test, archive or receipt failure, and it happened before "Upload to the
draft release".

### Attempt 3 (success, targeted `publish` retry)

The owner authorized one targeted retry of the failed `publish` job on the same
run `48727866130` and head `6d7ed21`, with no re-run of CI and no new workflow.
It ran as `gh run rerun 48727866130 --failed`; only `publish` was still failing,
so only `publish` and its dependents were re-run.

| Item | Value |
|---|---|
| Run | `48727866130`, attempt 3, event `push`, head `6d7ed21` |
| Wall | 1,230 s (11:08:24Z to 11:28:54Z) |
| `ci / build (macos-15-intel)` | 594 s, success |
| `ci / hash-equality` | 8 s, success |
| `ci / CI required` | 3 s, success |
| `publish` | 121 s, **success** |
| Published | 2026-12-11T11:28:51Z |

`publish` queued 8 m 18 s for a runner after `ci / CI required` passed, then ran
the existing gates end to end:

| Step | Seconds | Result |
|---|---|---|
| `actions/download-artifact` (18 archives) | 1 | success |
| Exactly the 18 archives | <1 | success |
| Write `SHA256SUMS` | <1 | success |
| `actions/attest` checksums (18 archives) | 3 | success |
| Upload to the draft release (19 files) | 4 | success |
| Each archive verifies | 69 | success |
| Generate the release-bound provider receipt | 21 | success |
| Attest provider receipt | 5 | success |
| Verify provider receipt attestation | 3 | success |
| A changed archive fails | 4 | success |
| Upload the provider receipt asset | 1 | success |
| Verify draft release metadata | 1 | success |
| Publish the release | 2 | success |
| Verify published release metadata | <1 | success |

Critical path: `ci / build (macos-15-intel)` 594 s -> `hash-equality` 8 s ->
`CI required` 3 s -> `publish` 121 s. The run is the same head as the two
recorded failures; no CI job was re-run on attempt 3 and no historical run was
restarted.

## Published assets

20 assets, all verified against workflow-derived hashes. The expectation was
built from the run's own `archives-*` artifacts (downloaded and hashed
independently), `SHA256SUMS` was reconstructed from those 18 digests in the
publish job's `sha256sum -- *.zip` order, and the receipt digest is the
workflow's attested subject digest. No expected hash was taken from the
published assets under test.

| Asset | SHA-256 |
|---|---|
| `nesturbator-0.1.23-library-linux-arm64.zip` | `3b2b6710630c6ca366713f047172324ad3043f4abe738a02991f47d71048064d` |
| `nesturbator-0.1.23-library-linux-x64.zip` | `f0391c12bddb34bc1a99710435a2ae140524addc614572a76b8183128ced3309` |
| `nesturbator-0.1.23-library-macos-arm64.zip` | `de15ad61b78a11cef6cccc795c596da56f2f8005d724eb114596ab0d85cbd11b` |
| `nesturbator-0.1.23-library-macos-x64.zip` | `81917ef549c93becf260d7e3e97838e225a0fc7687ebbf6c429333d559f9df12` |
| `nesturbator-0.1.23-library-windows-arm64.zip` | `57ef837a1f0858a72bc82aa95e9c3d925ccc42ed6b0b83a4c1749cbae74b13c1` |
| `nesturbator-0.1.23-library-windows-x64.zip` | `65284dae69c20c8aabf0bbe5af5adae99df3a3aa2f588d7463044e35acf48636` |
| `nesturbator-0.1.23-libretro-linux-arm64.zip` | `4e67cfb620341a895e46cb8cb795b194f3928a083823970e6a48811f4e6faeb2` |
| `nesturbator-0.1.23-libretro-linux-x64.zip` | `b33db36fd649671a9de8d1c73e2adc6a3775b9c5062fe6ce223305a33d234b17` |
| `nesturbator-0.1.23-libretro-macos-arm64.zip` | `c086600c0c84dd88159eb25b3d9253b271a0fd9f84773cc3002b5d68f90f2e25` |
| `nesturbator-0.1.23-libretro-macos-x64.zip` | `63a4af89f1cd193f9d9fc164946c3faf701f70605ac4b792dde34f1e8d4cb962` |
| `nesturbator-0.1.23-libretro-windows-arm64.zip` | `36bbb6e6356bfc163761cf28d3a6729023b3d4d6f9fe00cb6b56624281b717cc` |
| `nesturbator-0.1.23-libretro-windows-x64.zip` | `2dfb7130fe6c6f358b959887c8b5fcc0f297ae46874f5bfd1875921d87de05d2` |
| `nesturbator-0.1.23-runner-linux-arm64.zip` | `b7fbb3203e67ae44d061b2803b2d00ea27434e236d8afac5be1562e567006229` |
| `nesturbator-0.1.23-runner-linux-x64.zip` | `715408cccbfcd13e352fc93de90d85be3fe2e2e76b23fa59a4f43f62ad2e5f74` |
| `nesturbator-0.1.23-runner-macos-arm64.zip` | `f049cc7fd215d553cde52b8189f2297e530a0b3ed92a0c2c569003db0992ec35` |
| `nesturbator-0.1.23-runner-macos-x64.zip` | `3d0687c88ae56f0797ad23b027fddf2b4027d0bf1448022de173577f1aa18b29` |
| `nesturbator-0.1.23-runner-windows-arm64.zip` | `7e5938386b31f51d494d9204c349cec6d0556ede5679400a36c4259ad270522a` |
| `nesturbator-0.1.23-runner-windows-x64.zip` | `6f8f450e73bcad2b8b1247a56f3c838000d77e71e4a302a6a6e1dcfef9a11045` |
| `SHA256SUMS` | `0b725ee6e4eed48373ab4a1b7beb47ebdf255e57bfa3aba6632b3e3712b2f0f2` |
| `provider-ntsc-release.json` | `20aadfde1ec6c3ff84161fd95ce3f8738a1ac9bcfa8cf32e5876c610006c8d61` |

`SHA256SUMS` covers exactly the 18 archives with no duplicate or missing entry.
Every published API digest and size matched the downloaded bytes, every
downloaded archive was byte-identical to the corresponding workflow artifact,
and every downloaded archive's `gh attestation verify --source-digest 6d7ed21`
succeeded. A byte-flipped copy of an archive was rejected, and the receipt's
attestation verified at source `6d7ed21`.

## Provider receipt identities

| Field | Value |
|---|---|
| `receipt_kind` / `schema_version` | `provider-release-asset` / 3 |
| Compatibility | ABI 1, behaviour revision 18, state format 7 |
| Release tag / source commit | `v0.1.23` / `6d7ed2166c690f9ed348990d936008c8ecd713c3` |
| `release.candidate_pr` | #99 head `b7809c0`, tested merge `851ece19`, merged `c65bbb7` |
| `release.release_pr` | #100 head `1ddbdd4`, tested merge `ff77318`, merge commit `6d7ed21` |
| `linked_ci.exact_candidate` | run `48692216615`, head `b7809c0`, 17 jobs |
| `linked_ci.main` | run `48706487889`, head `c65bbb7`, 17 jobs |
| `linked_ci.release_pr` | run `48706726683`, head `1ddbdd4`, 17 jobs |
| `linked_ci.release_source` | run `48727866130`, head `6d7ed21`, 17 jobs |
| `checksums.sha256sums_sha256` | `0b725ee6e4eed48373ab4a1b7beb47ebdf255e57bfa3aba6632b3e3712b2f0f2` |
| Distribution | `receipt_delivery=release-asset`, `rom_in_component_archives=false` |

The receipt independently confirms the candidate, main, release-PR and
release-source identities recorded in this plan.

## Verification

The plan's exact Task 2 check passed against the published release:

```
TAG=v0.1.23
isDraft == false
assets == 20
SHA256SUMS present
provider-ntsc-release.json present
## Publication present
timing_change: none present
```

Independently, the verification downloaded the run's `archives-*` artifacts and
the published release assets into a task-owned temporary directory, confirmed
all 18 archives byte-identical, reconstructed `SHA256SUMS` byte-identical,
confirmed all 20 API digests and sizes, verified every archive attestation and
the receipt attestation at `6d7ed21`, and confirmed a tampered copy fails.

## Timings

Actual release-source and publication timings are in
[`34-CI-TIMINGS.md`](34-CI-TIMINGS.md). Attempt 3's re-run wall was 1,230 s and
`publish` took 121 s. No CI timing change is made.

## Triage and cleanliness

- PR #64 (`feat(package): qualify NTSC provider package`) and PR #78
  (dependabot action bump) are unrelated and preserved open.
- The downloaded verification artifacts and published assets under
  `/tmp/p34ev-verify/` are task-owned scratch and are removed after verification.
- No commercial ROM bytes, saves, captures, output hashes or personal paths are
  included in this record.

## Limitations

- AccuracyCoin results are conformance evidence, not physical-hardware proof.
- No LibFuturo package refresh, installed-consumer validation, hardware or
  title acceptance is claimed; those remain downstream-owned.
- The local no-FP `abi.undefined_symbols` failure is the documented Apple
  stack-protector limitation; hosted Linux passed the same test.
