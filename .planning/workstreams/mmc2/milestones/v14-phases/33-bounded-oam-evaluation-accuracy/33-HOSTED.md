# Phase 33 hosted qualification

**Result: QUALIFIED at the hosted candidate. The exact head `c74e161` (tree
`b487a78e`, equal to the locally qualified `04a12cf` tree) passed all 17
required candidate jobs on CI run `48458792916` attempt 1, including the
PR-only `perf` gate, which reported `ALLOWED` for all three measured ROMs under
the R-33-03 entries. PR #94 merged as `1a9d7079`; resulting-main CI and the
release follow.**

## Candidate identity

| Item | Value |
|---|---|
| Pull request | #94 `feat(oam): correct bounded OAM evaluation accuracy` |
| Candidate head | `c74e161edaa7af841017b8b7a0e2397fd31d3774` |
| Candidate tree | `b487a78e152d3a18b998e3c6cd3c5d1ec901c959` |
| Base | `eb32be85c78e1ed64b7ab476189fbfd823aea93c` |
| Tested merge checkout | `e59a2a420d3f99b427d049cb249fddf0cd70e209` (`refs/pull/94/merge`) |
| Candidate CI run | `48458792916`, attempt 1, event `pull_request`, **success** |
| PR title run | `48458792853`, attempt 1, **success** |
| Local qualification | `33-QUALIFICATION.md`, exact tree `04a12cf` = `b487a78e`, 704/704 |
| Identity | ABI 1, behaviour revision 17, state format 7 |

The candidate head is a publication commit whose tree equals the locally
qualified tree. The complete execution history remains on the local phase
branch.

## Hosted candidate CI (`48458792916`, attempt 1)

Run wall from first job start to last job end: **680 s** (2026-12-10T02:43:42Z
to 02:55:02Z), within the 30-minute ceiling.

| Job | Seconds | Result |
|---|---|---|
| `build (windows-2025, ci-msvc, windows, x64)` | 588 | success |
| `build (macos-15-intel, ci, ci-build, macos, x64)` | 437 | success |
| `build (windows-11-arm, ci-msvc, windows, arm64)` | 402 | success |
| `session-controls (macos-15)` | 394 | success |
| `build (macos-15, ci, ci-build, macos, arm64)` | 275 | success |
| `build (ubuntu-24.04, ci, ci-build, linux, x64)` | 269 | success |
| `session-controls (ubuntu-24.04)` | 259 | success |
| `retroarch-e2e` | 248 | success |
| `asan` | 247 | success |
| `build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)` | 234 | success |
| `perf` | 232 | success |
| `hygiene` | 45 | success |
| `nofp (ubuntu-24.04)` | 27 | success |
| `nofp (ubuntu-24.04-arm)` | 15 | success |
| `vector-inventory` | 10 | success |
| `hash-equality` | 5 | success |
| `CI required` | 4 | success |

Critical path: `build (macos-15)` started at 02:50:13Z after an arm64 runner
queue and ran 275 s, ending last at 02:54:48Z -> `hash-equality` (5 s) ->
`CI required` (4 s). The longest single execution was `build (windows-2025)`
at 588 s. `PR title` passed in 4 s on the same head.

`hash-equality` compared the six platform `hashes.txt` artifacts byte-identical,
so determinism and cross-platform equality hold. The Linux x64 lane ran the
full AccuracyCoin campaign and `accuracycoin.activation` with the tracked
dispositions.

## Required perf gate

The perf job log (`phase20-perf-48458792916-1`) records base `eb32be8`, tested
merge `e59a2a42`, candidate `c74e161`, Valgrind 3.22.0 and GCC 14.2.0:

| ROM | mapper | base Ir/frame | head Ir/frame | delta | delta % | status |
|---|---|---|---|---|---|---|
| nesteroids | 0 | 24,301,160 | 24,986,329 | +685,169 | +2.81% | ALLOWED |
| runner | 1 | 22,588,596 | 23,271,010 | +682,414 | +3.02% | ALLOWED |
| M4_P256K_C256K | 4 | 22,402,601 | 23,077,337 | +674,735 | +3.01% | ALLOWED |

Exact log lines:

```
ALLOWED nesteroids cap 3.50% expires 2027-02-01 (tests/perf/allow.txt line 9)
ALLOWED runner cap 3.50% expires 2027-02-01 (tests/perf/allow.txt line 10)
ALLOWED M4_P256K_C256K cap 3.50% expires 2027-02-01 (tests/perf/allow.txt line 11)
```

The unchanged gate fails a ROM above +1.00% unless a valid reviewed allow line
applies. The R-33-03 entries are that exception; the workload pins, gate and
other tests are unchanged.

## Non-required Nightly lane

Nightly run `48458792823` (pull_request) failed `session-controls` with
`FAIL entry refusal: exec-unavailable` on `macos-15-intel`. It is not a required
check; the same job also failed on base main `eb32be8` (Nightly run
`48344535390`), while the required CI `session-controls` jobs on `macos-15`
(arm64) and `ubuntu-24.04` passed. It is a pre-existing environment flake, not a
candidate regression.

## Merge and resulting main

PR #94 merged as squash commit
`1a9d7079909b38f81087fd0ff88e5cfdf29e7d91` at 2026-12-10T02:57:49Z.

Resulting-main CI run `48460667430`, attempt 1, event `push`, **success**, all
16 required jobs passing; `perf` is skipped by design on a push. Run wall from
first job start to last job end: **1,050 s** (02:57:55Z to 03:15:25Z).

| Job | Seconds | Result |
|---|---|---|
| `build (macos-15-intel, ci, ci-build, macos, x64)` | 625 | success |
| `build (windows-2025, ci-msvc, windows, x64)` | 534 | success |
| `build (macos-15, ci, ci-build, macos, arm64)` | 275 | success |
| `session-controls (macos-15)` | 464 | success |
| `retroarch-e2e` | 301 | success |
| `build (ubuntu-24.04, ci, ci-build, linux, x64)` | 291 | success |
| `asan` | 255 | success |
| `session-controls (ubuntu-24.04)` | 262 | success |
| `build (windows-11-arm, ci-msvc, windows, arm64)` | 301 | success |
| `build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)` | 188 | success |
| `hygiene` | 51 | success |
| `nofp (ubuntu-24.04)` | 29 | success |
| `nofp (ubuntu-24.04-arm)` | 17 | success |
| `vector-inventory` | 10 | success |
| `hash-equality` | 6 | success |
| `CI required` | 3 | success |

Critical path: `build (macos-15)` started at 03:10:37Z after an arm64 runner
queue and ran 275 s, ending last at 03:15:12Z -> `hash-equality` (6 s) ->
`CI required` (3 s). The longest single execution was `build (macos-15-intel)`
at 625 s. All six platform `hashes.txt` artifacts were produced and compared
byte-identical, and the Linux x64 lane ran the full campaign and candidate
activation.

## Follow-up allow-entry removal

PR #96 `test(perf): remove the temporary phase 33 allow entries` removes the
three R-33-03 lines so the +1% gate applies to future work. Its perf comparison
is neutral because the emulation source is unchanged. PR #96's required checks
and merge are recorded in `33-RELEASE.md` with the release evidence.

## Triage and cleanliness

- PR #64 (`feat(package): qualify NTSC provider package`) and PR #78
  (dependabot action bump) are unrelated and were preserved open.
- The publication clone is task-owned scratch under `/tmp`; retained evidence
  is under `build/phase33-evidence/`.

## Deviations and limitations

- **R-33-04 (owner-authorized test change).** The perf self-test and phase20/21
  recomputation now read an empty fixture allow file; the hosted `perf` job
  still reads the production file. No assertion, threshold, pin, hash or
  identity changed.
- AccuracyCoin is conformance evidence, not physical-hardware proof. No
  LibFuturo, hardware or title acceptance is claimed.
