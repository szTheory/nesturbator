# Phase 32 qualification — exact corrected candidate

**Result: QUALIFIED. The exact corrected candidate passes the full local CI
workflow with the full AccuracyCoin campaign enabled, all five DMA targets
pass, and all 20 protected PASS keys remain passing.**

Plan 32-12 froze the corrected source, verified every immutable input digest,
configured with `NESTURBATOR_ACCURACYCOIN_FULL=ON`, ran the cheap focused
preflight, and then ran `cmake --workflow --preset ci` under the verified
1800-second process-group watchdog. The first workflow attempt exposed two
evidence-plumbing defects (a stale PPU test fixture and a malformed
dispositions file); both were diagnosed and repaired, and the corrective
retest passed 702/702 with the package step complete.

The halted Plan 32-05 attempt is preserved byte-for-byte in
`32-05-HALTED-SUMMARY.md`; its original summary, candidate `ac85db7` and
evidence under `build/phase32-evidence/plan-32-05/` are untouched.

## Exact candidate identity

| Item | Value |
|---|---|
| Commit | `1ce3401faf06bd6fd55384bb38082424ce015c43` |
| Tree | `b5af30dd8029fbd87d7e9927a1d2835599768cc2` |
| Short identity (12) | `1ce3401faf06` |
| Branch | `phase/31-v12-closeout` |
| Checkout status | clean (`git status --porcelain` empty) |
| Source directory | the isolated `phase31-v12-closeout` worktree root |
| ABI | 1 |
| Behaviour revision | 16 |
| State format | 6 |
| CMake / CTest | 4.4.3 |
| Ninja | 1.13.2 |
| Compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| Host | macOS 26.6.2, arm64 |
| Build directory | `build/ci` |

The candidate was frozen at `1ce3401` before the successful workflow began. The
source tree was clean before, during, and after the run. No source, test,
config or immutable-input change was made after the run began.

## What changed since the halted 32-05 attempt

Plan 32-05 measured `ac85db7` (ABI 1, revision 13, format 5). The recovery
plans then changed the product and its identity:

- **32-07:** continuous silent DMC output cycles and fresh-byte gating;
  serialized `dmc.silence`; format 5 -> 6; revision 13 -> 14.
- **32-08:** OAM DMA slots derive from the global APU get/put phase; revision
  14 -> 15.
- **32-09:** explicit-abort one-clock PUT pre-arm and halt-delaying-write rule;
  revision 15 -> 16.
- **32-10:** real-scheduler implicit-abort oracle; no production change.
- **32-11:** one derived identity (ABI 1, revision 16, format 6) and aligned
  pin consumers.

## Immutable input verification

Every recorded pre-edit digest matches the current bytes, before and after the
workflow. Nothing was repinned.

| Artifact | SHA-256 | Match |
|---|---|---|
| `tests/accuracy/input-binding-v1.json` | `f6c0632a…a0d2` | yes |
| `tests/accuracy/baseline-metadata.txt` | `e48e15e7…e65b` | yes |
| `tests/accuracy/scoreboard.txt` | `059d7c75…dbbf` | yes |
| `tests/accuracy/migration.tsv` | `01f743da…f197a7` | yes |
| `tests/accuracy/old-673ef-scoreboard.txt` | `7a394b78…b9a4` | yes |
| `tests/accuracy/old-673ef-metadata.txt` | `88196fb2…dcb0` | yes |
| `tests/cmake/accuracycoin_activation.cmake` | `1aa7319a…d430` | yes |
| `tests/cmake/accuracycoin_input_fingerprint.cmake` | `67a45231…a8fe` | yes |
| `tests/roms/manifest.txt` | `e56a6b2c…850d` | yes |
| `tests/roms/accuracycoin.nes` | `8ac8904a…5adc` | yes (fixture, not committed) |

The historical binding is authenticated by the candidate validator against the
same recorded digest, its 56-input manifest (`78822a…`), 57-path closure, pin,
counts, registration array and checker digests. The canonical scoreboard keeps
146 rows at 119 PASS / 27 FAIL / 5 DRAW with the five targets as measured
failures and the protected guards passing.

### Release baseline authentication

The release baseline is the immutable v0.1.20 AccuracyCoin observation:

| Field | Value |
|---|---|
| Release run | `47748491756` |
| Evidence artifact | `16029610994` |
| Archive digest | `265ed011202821e17f8daf9cee931c9740ebd9d54af8aa2330355e83e404e1bb` |
| Report digest | `56ebd01adb97b3916fde36f8739602284d951a1fd00d84285bb4ef441fb463a3` |
| Clean source | `939bfbed1c72586fa101959794b60039f31754e8` |

The retained local binding pins the report digest `56ebd0…` and the baseline
metadata digest `e48e15…`; the project roadmap records the clean source
`939bfbed…`. The artifact was not re-fetched or rerun. History is authenticated
by digest, never by comparing the live candidate to historical hashes.

## Cheap preflight (Task 1) — PASS

Configured with the full campaign option and verified before the run:

- `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON` — configure pass.
- Cache value: `NESTURBATOR_ACCURACYCOIN_FULL:BOOL=ON`.
- `accuracycoin.campaign` registered; `accuracycoin.activation` requires the
  `accuracycoin_full_report` fixture; 702 tests in the inventory.
- `cmake --build --preset ci` — pass.
- Focused CTest:
  `^(core[.]apu|bus[.]unit|core[.]state|core[.]state_reject|header[.](c|cxx)|core[.]api|state[.]format_pin|provider[.]profile([.]controls)?|provider[.]receipt[.]controls|accuracycoin[.]input_fingerprint)$`
  — **12/12 pass in 8.12 s**.

## Full local workflow — PASS

`cmake --workflow --preset ci` under a verified process-group watchdog,
1800 s cap. Corrective retest result: **exit 0, 365 s, 702/702 tests passed**,
package step complete.

```
100% tests passed out of 702
Total Test time (real) = 363.58 sec
```

The package step generated the library, libretro and runner ZIPs. The
`accuracycoin.activation` test passed, which means the production candidate
route accepted the fresh report only after authenticating the immutable
history, the exact checkout identity, the build-input fingerprint, all 146
scored rows, all five targets, all 20 protected keys and every dispositioned
non-target delta.

### First attempt and the scoped repairs

The first workflow attempt (frozen `e64247f`) exited 8 with two failures. Both
were evidence-plumbing defects, not product regressions:

1. **`ppu.sprites` — stale mechanism control.** The OAM DMA duration control
   modelled a phase offset by advancing `nes.ticks`, but the Plan 32-08 arbiter
   reads `bus.apu_get_put_phase` directly. The fixture now sets the real phase
   field; the unchanged `24 * 516` expectation passes. Committed as `1ce3401`
   (`test(32-12)`), documented as a deviation.
2. **`accuracycoin.activation` — malformed dispositions.** The retained
   dispositions file used semicolons inside its description text, which CMake's
   `file(STRINGS)` splits into list items, producing a row with more than two
   tab fields. The file was rewritten with one tab per row and no semicolons;
   the disposition content is unchanged in meaning. This file is build output
   under `build/ci/accuracycoin/full/`, not a source or historical artifact.

The corrective retest is the single successful full workflow. No product source
changed between the failed attempt and the successful one; only the stale test
fixture was committed.

## Campaign result

The campaign ran on the exact clean candidate (`source_dirty=0`,
`behaviour_revision=16`, 22/22 pages, 146 terminal scored rows, five distinct
DRAW rows). The report was byte-identical across the failed and successful
workflow attempts (same inputs, deterministic core), digest
`6b8a8b82e2e66bdf209ffb791b832e1f5d59daab9805d294cd190790694f2fc2`.

- Totals: **124 PASS / 22 FAIL** (baseline 119 PASS / 27 FAIL).
- The five target rows moved from FAIL to PASS; the other 22 failures are
  exactly the baseline's remaining non-target failures. No non-target status or
  raw changed.
- Build inputs: `7bdda14bb8c827f3cab0bc4b7e4c9870f513987ffa0cbee2ea1a5e94c61aebe2`,
  count 57.
- Metadata reports `trustworthy_observation=1` and
  `infrastructure_verdict=complete`; frame budgets are unchanged (32 boot,
  5 per navigation step, 2 attributed start, 1800 execution, 41503 total).

A post-run consistency check rebuilt the docs-only HEAD `215ffa0` and reran
`accuracycoin.campaign` plus `accuracycoin.activation`; both passed with the
same report digest `6b8a8b82…` and the same build-input fingerprint. This
confirms the planning-only metadata commit does not change the emulated result.
The official full-workflow evidence remains the `1ce3401` run.

### The five target rows

| Target | Baseline | Fresh candidate | Result |
|---|---|---|---|
| `DMA Landing on Write` | fail / 0x26 / 128 | **pass / 0x01 / 128** | **fixed** |
| `DMC DMA + OAM DMA` | fail / 0x0a / 526 | **pass / 0x01 / 46** | **fixed** |
| `DMC DMA Bus Conflicts` | fail / 0x0a / 526 | **pass / 0x01 / 46** | **fixed** |
| `Explicit DMA Abort` | fail / 0x0a / 526 | **pass / 0x01 / 46** | **fixed** |
| `Implicit DMA Abort` | fail / 0x0a / 526 | **pass / 0x09 / 46** | **fixed** |

All five are proven by the fresh campaign on the exact candidate. The owned
real-scheduler oracles in `bus.unit` independently reproduce each pinned key;
the injected-state `core.apu` tests remain mechanism controls, not oracles.

### Protected PASS keys

All 20 protected keys pass in the fresh report: the 17 migration-mapped keys
plus `DMA + $4015 Read`, `Misaligned OAM DMA` and `INC $4014`. The candidate
validator enforces this union; no protected PASS was lost.

### Non-target deltas

Nine non-target rows changed frames only; status and raw are unchanged. Six are
the page-13 DMA rows that now terminate at execution frame 46 instead of 526
because the four corrected target tests report immediately rather than running
their pre-correction failure path. Three are the page-12 interrupt rows that
move from 148 to 144 frames as the page-level consequence of the corrected DMC
cycle timing. Each is dispositioned in
`build/ci/accuracycoin/full/dispositions.tsv`:

| Key | Baseline | Fresh | Disposition |
|---|---|---|---|
| `Interrupt flag latency` | pass/0x01/148 | pass/0x01/144 | page-level frame consequence |
| `NMI Overlap BRK` | pass/0x01/148 | pass/0x01/144 | page-level frame consequence |
| `NMI Overlap IRQ` | pass/0x01/148 | pass/0x01/144 | page-level frame consequence |
| `DMA + Open Bus` | pass/0x01/526 | pass/0x01/46 | page-level frame consequence |
| `DMA + $2002 Read` | pass/0x05/526 | pass/0x05/46 | page-level frame consequence |
| `DMA + $2007 Read` | pass/0x01/526 | pass/0x01/46 | page-level frame consequence |
| `DMA + $2007 Write` | pass/0x01/526 | pass/0x01/46 | page-level frame consequence |
| `DMA + $4015 Read` | pass/0x01/526 | pass/0x01/46 | page-level frame consequence |
| `DMA + $4016 Read` | pass/0x09/526 | pass/0x09/46 | page-level frame consequence |

No non-target status or raw change exists. No unexplained or unrelated
behavior change was found.

## Halted 32-05 preservation

| Item | Value |
|---|---|
| `32-05-SUMMARY.md` SHA-256 | `38cc37658d476caa709e5fe2724d84239d4db71921c9cdb47487bc13b6b73ddc` |
| `32-05-HALTED-SUMMARY.md` SHA-256 | `38cc37658d476caa709e5fe2724d84239d4db71921c9cdb47487bc13b6b73ddc` |
| Candidate `ac85db7` | still present; not rewritten |
| `build/phase32-evidence/plan-32-05/` | 344 files; not modified by this plan |

## Conclusion

- **DMA-05 is met:** all five required target rows pass on the exact candidate.
- **QUAL-01 is met:** the exact candidate passes the full local workflow with
  the full campaign enabled, within the 1800-second cap.
- Every protected PASS key remains passing, every scored row is terminal and
  unique, and every non-target delta is dispositioned.
- **Plan 32-06 is unblocked** by this result. Hosted candidate/main/release
  gates and the release path still require their own exact-source checks; no
  inference is made from this local run.

## Evidence

Retained under `build/phase32-evidence/plan-32-12/`:

- `candidate-identity.txt`, `pre-run-state.txt`, `pre-run-state-attempt2.txt`,
  `post-run-state.txt`
- `immutable-digests.txt`, `immutable-digests-postrun.txt`,
  `halted-summary-sha256.txt`
- `configure.log`, `configure.timing`, `build.log`, `build.timing`,
  `preflight.log`, `preflight.timing`, `test-inventory.txt`
- `full-workflow-attempt1-failed.log` and `.status` (preserved failure)
- `full-workflow-attempt2.log` and `.status` (successful corrective retest)
- `campaign/` (report, metadata, summary, dispositions, outer outcomes,
  attempts, page outputs), `ctest/` (LastTest log and cost data)
- `package-digests.txt`, `watchdog.sh`, `watchdog-attempt2.sh`
