# Phase 34 qualification — exact local candidate

**Result: the exact reviewed candidate `eb5df66` passes the complete local
`cmake --workflow --preset ci` with `NESTURBATOR_ACCURACYCOIN_FULL=ON` in 400 s
(707/707 tests). The AccuracyCoin campaign and activation pass with the
unchanged report digest and no non-target deltas. The separate hygiene, archive
and install-line checks pass. The no-FP workflow passes its integer-only scan;
its only failure is the documented macOS-only `abi.undefined_symbols` Apple
stack-protector check that hosted Linux owns.**

## Exact candidate identity

| Item | Value |
|---|---|
| Commit (`git rev-parse HEAD`) | `eb5df66dc824af03740bc9e63f1142c260293793` |
| Tree (`git rev-parse HEAD^{tree}`) | `ffc3b048d1e77f5d222b4bd985f9d3584ef4cd63` |
| Branch | `gsd/phase-34-compatibility-blockers-and-test-productivity` |
| Checkout status (`git status --porcelain`) | clean |
| Library version | `0.1.22` |
| ABI | 1 |
| Behaviour revision | 18 |
| State format | 7 |
| AccuracyCoin pin | `6bee919529289c555803b612b8c9e4f7eaaeeabb` |
| AccuracyCoin ROM SHA-256 | `8ac8904a3cf26fbdfa6be501e414d45886ff4478d30dee8e58fa436cf5fd5adc` |
| Inventory SHA-256 | `7d022800d01ad81159109bf7457af94ab6f80e4a682fce716ec476f7c454a4a5` |
| Campaign report SHA-256 | `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` |
| Source revision in campaign metadata | `eb5df66dc824` |
| Source dirty in campaign metadata | `0` |
| Build inputs | 58, SHA-256 `957b3ff42cf6d98a62fc6cd304522e508c58643c7c1da7a23d3d245ae46b9371` |

## Commands, results and exit codes

Run on the clean candidate above, macOS arm64, with the final configure after
the last source change. The full workflow ran under the 1800-second
process-group watchdog; it used 400 s (about 22% of the cap) and the watchdog
did not fire.

| Check | Command | Result | Exit | Wall |
|---|---|---|---|---|
| Configure | `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON` | cache and build files current | 0 | under 1 s |
| Full workflow | `cmake --workflow --preset ci` | **707/707 tests passed**, campaign and package steps complete; `Total Test time (real) = 399.08 sec` | 0 | 400 s |
| Hygiene | `cmake --workflow --preset hygiene` | **15/15 tests passed**, including `hygiene.format` and `hygiene.release_version_format` | 0 | 33 s |
| No-FP | `cmake --workflow --preset nofp` | **4/5**: `abi.float_scan`, `.selftest`, `abi.global_symbols` and `abi.float_fixture` pass; `abi.undefined_symbols` reports Apple `stack_chk_fail`/`stack_chk_guard` | 8 | 1 s |
| Archive inventory | `cmake -DDIR=build/ci -P tests/cmake/check_archives.cmake` | library, libretro and runner archives `ok` | 0 | 5 s |
| Install line | `cmake -DREADME=README.md -DPACKAGES=build/ci/packages -DOUT=build/phase34-install-line -P tests/cmake/check_install_line.cmake` | extracts `cores/nesturbator_libretro.dylib` and `info/nesturbator_libretro.info` from v0.1.22 | 0 | under 1 s |

The `abi.undefined_symbols` failure is the documented macOS-only Apple
stack-protector limitation carried since v13: the same test passes on the
hosted Linux `nofp` lanes. The no-floating-point requirement itself
(`abi.float_scan`) passes. No gate was weakened and no test was skipped.

## New phase tests

The phase's new registrations and cases all pass in the full workflow:

| Test | Result | Time |
|---|---|---|
| `core.mapper_mmc3` (new iNES 1 PRG RAM and relaunch cases) | pass | 0.01 s |
| `core.mapper_mmc2` (legacy iNES 1 mapper 9 accept and refusal cases) | pass | 0.14 s |
| `core.cartridge` (mapper 9 accept row) | pass | 0.06 s |
| `core.cheats` (substitution, refusal, lifecycle, DMC and write-cycle cases) | pass | 0.02 s |
| `libretro.cheats` (Game Genie substitution, compare, refusal, order and cap) | pass | 0.04 s |
| `ppu.irq_split` (MMC3 CPU-IRQ-to-`$2005` rendered split) | pass | 0.01 s |

## AccuracyCoin campaign

The full-workflow campaign ran on the clean source with 22/22 pages launched and
completed, 146 terminal scored rows, five DRAW rows and no skip, not-run or
timeout:

| Item | Value |
|---|---|
| Status totals | 128 pass, 18 fail, 0 skip, 0 not-run, 0 timeout |
| `trustworthy_observation` | 1 |
| `infrastructure_verdict` | complete |
| Frame budgets | 32 boot, 5 per navigation step, 2 attributed start, 1800 execution, 41503 total (unchanged) |
| `accuracycoin.campaign` | pass, 4.49 s |
| `accuracycoin.protected_observation` | pass, 0.97 s |
| `accuracycoin.activation` | pass, 0.09 s |

The report SHA-256 `f690adba…` is identical to the Phase 33 campaign and to the
earlier Phase 34 runs, so the revision-18 pins and this plan's formatting and
comment corrections change no emulated output. `accuracycoin.activation`
printed no `AccuracyCoin dispositioned non-target deltas` block: the non-target
delta is empty. Plan 04 landed no scoped `src/ppu.c` correction, so no
disposition row in `tests/cmake/accuracycoin_candidate_dispositions.tsv` was
added or changed, and the candidate non-target delta loop passed.

## Package digests

Source-built macOS arm64 archives from the workflow's package step:

| Package | SHA-256 |
|---|---|
| `nesturbator-0.1.22-library-macos-arm64.zip` | `48c3cd1e2ca9bb91d67204f1845fdc09a6256a9878ef0f0eaccbc958cfc40536` |
| `nesturbator-0.1.22-libretro-macos-arm64.zip` | `be75d0c6a2bd991bdc37cf461f59aef98b22092e9bba810edda6e207c5b84396` |
| `nesturbator-0.1.22-runner-macos-arm64.zip` | `b57c905c0e5d43cf46eb2153fbfa57d4b563fa613320ee13349d2c5b20113a57` |

These are the source-built macOS arm64 archives. Hosted Linux, macOS and
Windows archives are produced by the required candidate CI and are verified
from that run's artifacts; a source build does not establish the other five
release targets. The candidate is not pushed red: the full local workflow,
hygiene, archive and install-line gates pass, and the no-FP requirement passes
with the known host-only symbol check recorded.

## Hash delta from Plan 34-05

`git diff --stat tests/runner/hashes.txt` on Plan 34-05 reported 12 insertions
and 12 deletions. Only the twelve `state/*` hash rows moved; the revision byte
is at state offset 16. Every `state/*/size` row and `state_format 7` are
unchanged, and no frame or audio row moved. That is the expected delta for a
revision-byte-only change: Plan 04 changed no production behaviour, so the
revision bump moved no rendered or audio output.

## Corrections made during qualification

1. **`tests/core/test_cheats.c` oversized size-tag case (Rule 1 bug, commit
   `090d36c`).** The case set `size` four bytes past the 12-byte struct and
   wrote `reserved[0]`, so the library read undefined stack bytes past the
   object. Debug passed by accident; the Release `ci` build read zero and the
   test failed. The case now uses a union-sized buffer so the nonzero tail is
   in bounds. The focused `core.cheats` test and the full workflow pass.
2. **Hygiene formatting and integer-only scan (Rule 1 gate, commit `eb5df66`).**
   `tests/ppu/test_irq_split.c` and eight phase sources were not formatted with
   clang-format 18, and three comments wrote `NES 2.0`, which the integer-only
   scan counts as a decimal floating literal. The files are formatted with the
   project's clang-format 18 and the comments now say `NES 2-format`. This is
   whitespace and comment text only: no production behaviour, declaration,
   hash or test expectation changed. `hygiene.format` and `abi.float_scan`
   pass, and the focused API-policy and info-claim tests pass.

## Hosted authority

This local pass does not replace the required hosted candidate, resulting-main
and release checks. Plan 08 owns those checks and publication, and the normal
release path remains authorized only once every required check on the current
head is green.

No commercial ROM bytes, saves, captures, output hashes or personal paths are
included in this record.

## Hosted candidate identity

| Item | Value |
|---|---|
| Pull request | #99 `feat(compat): fix StarTropics RAM, accept Punch-Out!!, and add Game Genie cheats` |
| Candidate head / tree | `b7809c00f2471aad47de6c9c83f78651be5c5928` / `091615ab2732216d30e8efbc770d61ef14cf0d3e` |
| Base | `f5a527a2698a952bccd279f1cde3244b845ce5ff` |
| Tested merge | `851ece19c8bb1fee718f51794e6154b14d470469` (`refs/pull/99/merge`) |
| Candidate CI | run `48692216615`, attempt 1, event `pull_request`, success, 17/17 required jobs |
| PR title | run `48692216713`, attempt 1, success |
| Perf gate | nesteroids +0.68%, runner +0.74%, M4_P256K_C256K +0.76%; all under +1% |
| Nightly (non-required) | run `48692216624`, attempt 1, success |
| Run wall | 6,315 s; over the 1,800 s ceiling only from a 72-95 minute macOS runner queue; observed, not restarted |

The local candidate `eb5df66` (tree `ffc3b048`) is the production source of the
publication tree `091615ab`; the only difference is the eight `.planning`
evidence and bookkeeping files added by commits `7904a62` and `3f6210e`. The
hosted run re-ran the archive and install-line checks on that publication tree.

The exact job timings, the queue-induced ceiling breach and the perf detail are
in `34-HOSTED.md`; the same run's timings are appended to `34-CI-TIMINGS.md`.

## Hosted release identity

| Item | Value |
|---|---|
| Implementation main | `c65bbb73c315aa0da68420fd2baa0e4bc232ff3b` (PR #99 squash merge), resulting-main CI `48706487889` success |
| Release PR | #100 `chore(main): release 0.1.23`, head `1ddbdd4`, tested merge `ff77318`, merge commit `6d7ed21`, required CI `48706726683` success |
| Release-source run | `48727866130`, attempt 3, head `6d7ed21`, success (17/17 required jobs) |
| Published release | `v0.1.23`, 2026-12-11T11:28:51Z, immutable, 20 assets |
| Compatibility | ABI 1, behaviour revision 18, state format 7 |

The published release's assets and provider receipt bind this exact candidate,
main and release identity; the digests are recorded in `34-RELEASE.md`.
