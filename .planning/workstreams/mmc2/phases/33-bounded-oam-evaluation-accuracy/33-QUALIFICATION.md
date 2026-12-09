# Phase 33 qualification — exact corrected candidate

**Result so far: the exact candidate passes the complete current-source
AccuracyCoin campaign. All three v14 targets and all five retained v13 targets
pass, all 22 protected-union keys remain passing, and every non-target delta is
dispositioned. The full local CI workflow with FULL enabled is recorded in the
task-2 section once it has run.**

Plan 33-04 appended the three v14 target keys to the mutable candidate gate,
added `Sprite 0 Hit behavior` and `Arbitrary Sprite zero` to the protected guard
keys, committed those gate changes on a clean tree, configured with
`NESTURBATOR_ACCURACYCOIN_FULL=ON`, and ran the complete campaign. The fresh
report was inspected before the activation gate consumed it, and the seven new
non-target deltas were dispositioned and committed. The activation gate then
passed on the clean tree.

## Exact candidate identity (campaign run)

| Item | Value |
|---|---|
| Commit at campaign configure (`git rev-parse HEAD`) | `f5d46a141fe1` (full `f5d46a1`) |
| Checkout status (`git status --porcelain`) | clean |
| `source_revision` in campaign metadata | `f5d46a141fe1` |
| `source_dirty` in campaign metadata | `0` |
| ABI | 1 |
| Behaviour revision | 17 |
| State format | 7 |
| AccuracyCoin pin | `6bee919529289c555803b612b8c9e4f7eaaeeabb` |
| AccuracyCoin ROM SHA-256 | `8ac8904a3cf26fbdfa6be501e414d45886ff4478d30dee8e58fa436cf5fd5adc` |
| Inventory SHA-256 | `7d022800d01ad81159109bf7457af94ab6f80e4a682fce716ec476f7c454a4a5` |
| Build inputs SHA-256 | `3937609ddc2f3fba52dc5ba65e29cf4950b1f214c17db599dce19d5e606fd99f` |
| Build inputs count | 57 |
| Campaign report SHA-256 | `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` |
| Pages launched / completed | 22 / 22 |
| Scored rows | 146 |
| DRAW rows | 5 |
| Status totals | 128 pass, 18 fail, 0 skip, 0 not-run, 0 timeout |
| `trustworthy_observation` | 1 |
| `infrastructure_verdict` | complete |
| Frame budgets | 32 boot, 5 per navigation step, 2 attributed start, 1800 execution, 41503 total (unchanged) |

The campaign report digest `f690adba…` is identical to the run made before the
dispositions commit (`de72f39`), so the dispositions file is evidence-only and
does not change the emulated result. The metadata `source_revision` moved with
the clean checkout commit as expected.

## Target rows

| Target | Baseline | Fresh candidate | Result |
|---|---|---|---|
| `Misaligned OAM behavior` | fail / 0x16 / 537 | **pass / 0x01 / 593** | **fixed** |
| `Frozen OAM2 Increment` | fail / 0x0a / 122 | **pass / 0x01 / 216** | **fixed** |
| `Misaligned OAM2 Address` | fail / 0x0e / 122 | **pass / 0x01 / 216** | **fixed** |
| `DMA Landing on Write` (v13) | fail / 0x26 / 128 | **pass / 0x01 / 128** | retained |
| `DMC DMA + OAM DMA` (v13) | fail / 0x0a / 526 | **pass / 0x01 / 46** | retained |
| `DMC DMA Bus Conflicts` (v13) | fail / 0x0a / 526 | **pass / 0x01 / 46** | retained |
| `Explicit DMA Abort` (v13) | fail / 0x0a / 526 | **pass / 0x01 / 46** | retained |
| `Implicit DMA Abort` (v13) | fail / 0x0a / 526 | **pass / 0x09 / 46** | retained |

All eight target keys are required by `ACCURACYCOIN_TARGET_KEYS` and pass in the
fresh report. The immutable canonical scoreboard still records the three v14
rows as measured failures, which the candidate gate authenticates before
accepting the fresh passes.

## Protected-union keys

All 22 keys pass in the fresh report: the 17 migration-mapped keys plus
`DMA + $4015 Read`, `Misaligned OAM DMA`, `INC $4014`, `Sprite 0 Hit behavior`
and `Arbitrary Sprite zero`. The candidate validator enforces this union; no
protected PASS was lost.

## Non-target deltas

Every non-target row whose status, raw result or terminal frame moved from the
canonical baseline has one tab-separated disposition in
`tests/cmake/accuracycoin_candidate_dispositions.tsv` (23 rows). Sixteen were
already recorded for the v13 candidate and still match exactly. Seven are new:

| Key | Baseline | Fresh | Cause |
|---|---|---|---|
| `BG Serial In` | fail/0x0a/212 | **pass/0x01/206** | Pinned test requires the documented `$2001` render-enable effect delay; the three-dot delay reproduces the serial-in sprite-zero hit |
| `Attributes As Tiles` | pass/0x01/212 | pass/0x01/206 | Page-21 terminal frame follows the `BG Serial In` status change |
| `Stale BG Shift Registers` | fail/0x0e/212 | fail/0x0e/206 | Same page-21 terminal-frame shift, status/raw unchanged |
| `ALE + Read` | fail/0x0a/212 | fail/0x0a/206 | Same page-21 terminal-frame shift, status/raw unchanged |
| `Hybrid Addresses` | fail/0x0a/212 | fail/0x0a/206 | Same page-21 terminal-frame shift, status/raw unchanged |
| `Sprites On Scanline 0` | fail/0x0a/122 | fail/0x0a/216 | Page-22 terminal frame follows the two corrected target rows' full pass path, status/raw unchanged |
| `Stale Sprite Shift Regs` | fail/0x0e/122 | fail/0x0e/216 | Same page-22 terminal-frame shift, status/raw unchanged |

The `BG Serial In` pass is a non-target behavior change caused by the
R-33-01 `$2001` effect delay, not an unrelated regression. The pinned assembly
(lines 16130-16230 of the authenticated copy) states that writes to `$2001` do
not act immediately and that the test re-enables rendering mid-line after the
background shift-register load; the core now applies the documented three-dot
delay within that test's stated two-to-five-dot range. Every other delta is a
page-level terminal-frame consequence with unchanged status and raw result. No
non-target row regressed from pass to fail.

## Focused gates

Run on the clean `f5d46a1` tree after reconfiguring so the runner carried the
current source identity:

```
ctest --preset ci -R '^(accuracycoin[.](campaign|activation|protected_observation|protected|v5_targets|nmi_targets)|perf[.]roms_render|runner[.]write_hashes[.]content)$'
```

Result: **9/9 pass in 13.89 s**. This includes `accuracycoin.activation`, which
authenticates the immutable history, the exact checkout identity, the fresh
build-input fingerprint, all 146 scored rows, all eight targets, all 22
protected-union keys and every dispositioned non-target delta.

## Task-2 full local workflow

Run on the exact clean candidate `97f704c369ba` with
`NESTURBATOR_ACCURACYCOIN_FULL=ON` under the 1800-second process-group
watchdog:

```
cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON
cmake --workflow --preset ci
```

Result: **exit 0, 401 s wall, 704/704 tests passed, package step complete**.
`Total Test time (real) = 400.20 sec`. The watchdog was not triggered; the run
used about 22% of the 1800-second cap. The three ZIP components (library,
libretro, runner) were generated.

The full-workflow campaign ran on the same clean source
(`source_revision=97f704c369ba`, `source_dirty=0`, behaviour revision 17) with
146 terminal scored rows, five DRAW rows and 22/22 pages. Its report SHA-256
`f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` is
identical to the pre-workflow campaign runs, confirming deterministic output
across the evidence and timing commits. `accuracycoin.activation` passed inside
the workflow, so the production candidate route accepted the fresh report only
after authenticating the immutable history, the exact checkout identity, the
build-input fingerprint, all 146 scored rows, all eight targets, all 22
protected-union keys and every dispositioned non-target delta.

The measured stage, per-test, label and campaign timings and the critical-path
comparison are recorded in
[`33-CI-TIMINGS.md`](33-CI-TIMINGS.md). No CI timing change is made:
`timing_change: none`.

This local pass does not replace the required hosted candidate/main/release
checks. Plan 33-05 owns hosted qualification and publication.

## Documentation alignment

README, the public-header comments, `docs/api.md`, `docs/provider-ntsc.md`,
`docs/provider-ntsc.json` and `docs/nrom-gameplay.md` already state ABI 1,
behaviour revision 17 and state format 7 after Plan 33-03. A fresh scan found no
stale current-facing revision or format text and no dated historical record was
edited. No title, hardware or consumer claim was added.

## Plan 33-05: local release-facing qualification (exact candidate)

**Result: the exact reviewed candidate `2ef5c2a` produces all three deliverable
archives, passes the archive inventory check, the Apple Silicon install-line
check and the hygiene preset, and passes the no-floating-point scan. The
macOS-only `abi.undefined_symbols` limitation is unchanged and hosted Linux
remains the authority for that job.**

| Item | Value |
|---|---|
| Candidate commit at qualification (`git rev-parse HEAD`) | `2ef5c2adeb1fa8a301886a40ba456ffd15976916` |
| Checkout status (`git status --porcelain`) | clean |
| Branch | `phase/33-oam-evaluation-alignment` |
| Identity | ABI 1, behaviour revision 17, state format 7 |
| Library version (`build/ci/runner/nesturbator-run --version`) | `0.1.21` |
| Delta from the full-workflow candidate `97f704c` | planning documents plus clang-format-only whitespace in five test sources |

The formatting repair is whitespace and alignment only: no test expectation,
emulated behavior, source behavior, archive content or version identity changed.
The archives are built from the same source tree that Plan 33-04 qualified with
the full local workflow; the configure-time source revision in the runner is
`2ef5c2a`.

### Commands, results and timings

| Check | Command | Result | Exit | Wall |
|---|---|---|---|---|
| Hygiene | `cmake --workflow --preset hygiene` | 15/15 tests pass, including `hygiene.format` and `hygiene.release_version_format` | 0 | 57.40 s |
| No-FP | `cmake --workflow --preset nofp` | 4/5: `abi.float_scan`, `.selftest`, `abi.global_symbols`, `abi.float_fixture` pass; `abi.undefined_symbols` reports Apple `stack_chk_fail`/`stack_chk_guard` | 8 | 3.60 s |
| Build + package | `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON && cmake --build --preset ci && cpack --preset ci` | three ZIP components generated | 0 | 0.98 s |
| Archive inventory | `cmake -DDIR=build/ci -P tests/cmake/check_archives.cmake` | library, libretro and runner archives ok | 0 | 4.80 s |
| Install line | `cmake -DREADME=README.md -DPACKAGES=build/ci/packages -DOUT=build/phase33-install-line -P tests/cmake/check_install_line.cmake` | extracts `cores/nesturbator_libretro.dylib` and `info/nesturbator_libretro.info` from v0.1.21 | 0 | 0.02 s |

The `abi.undefined_symbols` failure is the documented macOS-only Apple
stack-protector limitation carried since v13: the same test passes on the
hosted Linux `nofp` lanes. It is not caused by this phase and no gate was
weakened. The no-floating-point requirement itself (`abi.float_scan`) passes.

### Package digests

| Package | SHA-256 |
|---|---|
| `nesturbator-0.1.21-library-macos-arm64.zip` | `425de22413ea2eb02010fba95c687c2a33707f1ea462ffdf7d797b58cd10e97f` |
| `nesturbator-0.1.21-libretro-macos-arm64.zip` | `e870a728b45ec33ae53c885eb0a7faa5b76e85988be2f0c37df976eea385ddef` |
| `nesturbator-0.1.21-runner-macos-arm64.zip` | `0609e47cecda6b4e69574781b7dc25f3ec23dcb0c5ec916ab5cdd9393fb9c800` |

These are the source-built macOS arm64 archives. Hosted Linux, macOS and
Windows archives are produced by the required candidate CI and are verified
from that run's artifacts; a source build does not establish the other five
release targets. The candidate is not pushed red: hygiene, archive and
install-line gates pass locally, and the no-FP requirement passes with the
known host-only symbol check recorded.

