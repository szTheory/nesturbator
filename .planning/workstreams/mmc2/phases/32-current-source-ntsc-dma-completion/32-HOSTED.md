# Phase 32 hosted qualification

**Result: QUALIFIED. The corrected publication candidate `82d0593` passed the
full local workflow, the complete 17-job hosted candidate CI, the resulting-main
CI, cross-platform hash equality and the unchanged +1% performance gate. It
merged as `2a2ee4a` and the normal release path published `v0.1.21`.**

## Entry and preserved execution history

Plan 32-12 qualified the corrected execution candidate `1ce3401` locally. That
execution branch had never been pushed, so its first publication attempt was
checked against the repository's unchanged pre-push hook. The hook scans every
outgoing committed C/C++ blob, including intermediate local commits, and the
hosted `nofp` lane scans the core for floating-point text. Both found real
required-gate failures in the accumulated execution history:

1. **Formatting.** Eight phase-32 owned C sources were not formatted by
   clang-format 18. The local `ci` workflow does not run the separate hygiene
   preset, so this was not visible until the push and hosted hygiene.
2. **Float-like comment token.** `src/bus.c` cited `NES-HARDWARE-CPU-APU 2.2`.
   The `nofp` float scan deliberately counts comments, so the citation was
   reported as a floating-point literal and both `nofp` jobs failed.

Both are required-gate failures, not product regressions. They were repaired
with two scoped commits on the execution branch:

- `5886d3c` `style(32-06)`: clang-format 18 over the eight owned sources; no
  token change.
- `a22f2d0` `fix(32-06)`: cite the APU DMA section as "section 2, part 2"; no
  behavior change.

The corrected tree was then published through an isolated publication checkout,
the repository's established route for this hook: a fresh clone with
`core.hooksPath=.githooks` enabled, carrying one clean publication commit whose
tree equals the locally qualified formatted source. No hook or acceptance
threshold is bypassed, and the complete execution history and its per-plan
commits remain in the local phase branch `phase/31-v12-closeout`.

## Exact candidate

| Item | Value |
|---|---|
| Pull request | #90 `fix(dma): complete current-source NTSC DMA behavior` |
| Candidate head | `82d0593d55790ee372f0f37af42dce68c51fe45d` |
| Candidate tree | `ed37f709ccbc21840ddabce75953d99f96895237` |
| Base | `939bfbed1c72586fa101959794b60039f31754e8` |
| Tested merge checkout | `7ab08fcaffe8369c164fa97f3df5eac85b036661` |
| Merge parents | head `82d0593…`, base `939bfbe…` |
| Identity | ABI 1, behavior revision 16, state format 6 |

The candidate head is a publication commit with parent `origin/main`. Its tree
is the exact tree qualified locally.

## Local qualification on the exact publication commit

- Configure: `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON`; cache value
  `ON`; 702 tests registered.
- Hygiene preset: `cmake --workflow --preset hygiene` — **15/15 pass**, including
  `hygiene.format` and `hygiene.push_format.controls`.
- No-FP preset: `cmake --workflow --preset nofp` — `abi.float_scan` **passes**
  (24 files scanned, no floating point). The local `abi.undefined_symbols` test
  still rejects Apple's `stack_chk_fail`/`stack_chk_guard`; that is the
  documented macOS-only limitation, and hosted Linux is the authority for it.
- Full local workflow: `cmake --workflow --preset ci` under a verified
  1800-second process-group watchdog — **exit 0, 702/702 tests, 394.39 s**,
  package step complete.
- Campaign: 124 PASS / 22 FAIL, 146 terminal scored rows, five DRAW rows,
  22/22 pages, `source_dirty=0`, behavior revision 16, build inputs
  `1e5bb9c8…` (count 57), report digest `6b8a8b82…`.
- Five targets: Landing on Write `0x01/128`; DMC + OAM `0x01/46`; Bus
  Conflicts `0x01/46`; Explicit Abort `0x01/46`; Implicit Abort `0x09/46`.
- Protected keys: 20/20 pass; `accuracycoin.activation` passes on the fresh
  report.
- Immutable inputs re-verified before and after the run: input binding,
  baseline metadata, scoreboard, migration, old-pin evidence, checker digests,
  fixture manifest and the admitted fixture ROM are unchanged.

## Candidate pull request and hosted CI

The first candidate head `03ffbe5` (run `48233353436`) is preserved as a failed
attempt: both `nofp` jobs failed `abi.float_scan` on the comment token, and the
push of the corrected head cancelled its remaining macOS legs. Its Linux x64
lane did pass the full campaign and `accuracycoin.activation` with the tracked
dispositions, and its `hygiene`, `perf`, `asan`, `retroarch-e2e`, session
controls and Windows/Linux builds passed.

The corrected candidate head `82d0593` ran as CI run `48235232710`, attempt 1.

| Job | Start (UTC) | End (UTC) | Seconds | Result |
|---|---|---|---|---|
| `asan` | 05:20:54 | 05:25:04 | 250 | success |
| `nofp (ubuntu-24.04)` | 05:20:54 | 05:21:21 | 27 | success |
| `perf` | 05:20:54 | 05:25:11 | 257 | success |
| `session-controls (ubuntu-24.04)` | 05:20:54 | 05:25:15 | 261 | success |
| `vector-inventory` | 05:20:54 | 05:21:12 | 18 | success |
| `hygiene` | 05:20:55 | 05:21:42 | 47 | success |
| `session-controls (macos-15)` | 05:20:55 | 05:28:50 | 475 | success |
| `nofp (ubuntu-24.04-arm)` | 05:20:56 | 05:21:14 | 18 | success |
| `build (windows-11-arm, ci-msvc, windows, arm64)` | 05:21:14 | 05:27:59 | 405 | success |
| `build (windows-2025, ci-msvc, windows, x64)` | 05:21:14 | 05:29:41 | 507 | success |
| `build (ubuntu-24.04, ci, ci-build, linux, x64)` | 05:21:15 | 05:25:46 | 271 | success |
| `build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)` | 05:21:16 | 05:24:15 | 179 | success |
| `retroarch-e2e` | 05:24:40 | 05:29:57 | 317 | success |
| `build (macos-15-intel, ci, ci-build, macos, x64)` | 05:29:53 | 05:47:29 | 1,056 | success |
| `build (macos-15, ci, ci-build, macos, arm64)` | 05:29:58 | 05:35:37 | 339 | success |
| `hash-equality` | 05:47:32 | 05:47:46 | 14 | success |
| `CI required` | 05:47:48 | 05:47:53 | 5 | success |

Run wall from first job start to last job end: 1,619 s. The critical path is
`build (macos-15-intel)` (1,056 s of execution after an 8.6-minute macOS runner
queue) → `hash-equality` (14 s) → `CI required` (5 s). The Linux x64 lane ran
the full campaign in 271 s including `accuracycoin.campaign` and
`accuracycoin.activation` (0.58 s).

The required-job inventory is the complete 17-job CI set. `perf` runs only on
pull requests and passed the unchanged +1% gate. All six platform hash
artifacts were produced and compared byte-identical by `hash-equality`.

## Resulting main CI

The candidate merged as squash commit `2a2ee4a08b6de38daea74f3dc3d64f76a89497fd`.
Its push CI run `48238893694` (attempt 1) completed **success** with all 16
required jobs passing; `perf` is skipped by design on a push. The critical path
was `build (macos-15-intel)` (684 s) → `hash-equality` (7 s) → `CI required`
(6 s); the run wall was 981 s. All six platform `hashes.txt` artifacts were
produced and compared byte-identical, and the full campaign and candidate
activation ran on the Linux x64 lane.

Task 1 verification passed against the frozen ledger: the candidate PR head,
merged main commit, candidate run, resulting-main run, required-job inventories
and the authenticated tested merge checkout with its parents all match.

## Determinism and performance

- Cross-platform hash equality is enforced by the hosted `hash-equality` job on
  the six platform `hashes.txt` artifacts.
- The unchanged +1% Cachegrind gate passed on the candidate: nesteroids
  +0.20%, runner +0.21%, M4_P256K_C256K +0.17%, all `ok`; `tests/perf/allow.txt`
  has no change on this branch.

## Timings

Actual job and critical-path timings are recorded in
[32-CI-TIMINGS.md](32-CI-TIMINGS.md). No workflow, job, gate, cap or lane was
changed.

## Triage and worktree cleanliness

- PR #63 (`fix(dma): correct remaining NTSC DMA behavior`) was closed as
  superseded by #90; its branch and records remain available and none of its
  format or revision results were inherited.
- PR #64 (`feat(package): qualify NTSC provider package`) and PR #78
  (dependabot action bump) are unrelated to this release and were preserved
  open.
- Several project-owned phase-28 worktrees carry uncommitted planning files from
  earlier phases. They were inspected, attributed to their owning phase work,
  and preserved; nothing was discarded. The release worktree is clean.

## Deviations and limitations

- **Isolated publication checkout (Rule 3, blocking).** The pre-push hook checks
  every outgoing committed blob, so the never-pushed execution history could
  not be published as-is. The repository's established phase 21 route was used:
  a clean publication commit on current main from a fresh clone with hooks
  enabled. The original execution branch remains local evidence.
- **Tracked dispositions input (Rule 3, blocking).** The nine reviewed
  non-target frame deltas existed only as local build output, so the hosted
  full-campaign lane would have failed `accuracycoin.activation` on
  undispositioned rows. They are now a tracked input to the same unchanged
  gate; the Linux x64 lane passes with it.
- **Formatting and float-citation repairs (Rule 1).** Both were required-gate
  failures found by the push/hosted checks; they change no emulated behavior.
- AccuracyCoin is conformance evidence, not physical-hardware proof. No
  LibFuturo, hardware or title acceptance is claimed.
