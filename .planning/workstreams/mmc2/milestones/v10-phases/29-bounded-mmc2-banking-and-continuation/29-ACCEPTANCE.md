# Phase 29 Acceptance: Bounded MMC2 Banking and Continuation

**Status:** MMC2 focused and fast-path checks pass, but Plan 29-03 remains
incomplete because its required full CI gate is red. Full CI ran on
`dce74670807cda51d813f0219df78816a08d6144`; later local corrections are
`cef3adc0bdde311bfc8cebc4dc2cb8f79c887335` and
`1f5a510646e0c05e03b9b9b5495003a4e513a4aa`. The final `dev-check` passed on
`1f5a510`. Do not mark Plan 29-03 or Phase 29 complete on this evidence.

**Source identity:** `1f5a510646e0c05e03b9b9b5495003a4e513a4aa`
(`docs(29-03): correct MMC2 FE marker explanation`), on the unmerged local MMC2
phase branch. This is not a package, provider release, or LibFuturo candidate.
The required full CI result below is explicitly bound to the prior code
snapshot `dce74670807cda51d813f0219df78816a08d6144`.

## Requirement Evidence

| Requirement | Evidence and result |
| --- | --- |
| MMC2-01: strict image profile | Plan 29-01 `core.mapper_mmc2` coverage accepts only NES 2.0 mapper 9/submapper 0 with exactly 128 KiB PRG-ROM and CHR-ROM, no declared RAM, trainer, battery, or four-screen. Rejected replacements preserve the loaded cartridge. Passed in Plan 29-01. |
| MMC2-02: PRG, CHR and mirroring | Plans 29-01/02 use owned literal marker tables for PRG selectors/fixed banks, all four CHR selectors/latches and both mirroring layouts. Passed in the focused mapper tests. |
| MMC2-03: PPU latch behavior | Plan 29-02 covers all offsets of the four adopted 16-byte rows, adjacent non-trigger addresses, read-before-update order, rendering fetches and buffered `$2007` reads. Passed in `core.mapper_mmc2`. The row model remains T2 secondary-reference policy, not hardware-verified. |
| MMC2-04: state continuation and rejection | `core.mapper_mmc2` saves all eight mapper bytes across the four latch pairs and pre/post-trigger states; an independent uninterrupted instance supplies the suffix oracle. Poisoned destination maps are rebuilt. Checksummed invalid mapper fields, incompatible formats, size errors and identity mismatch are refused transactionally. Focused test passed. |
| MMC2-05: client parity | `libretro.mmc2.parity` uses the same generated image and zero input in the public library, headless runner, and loaded libretro module. It checks every frame's converted pixels, both batch PCM channels against direct mono, frame/audio counts, nonzero samples, frame-3 state restoration, repeat restoration, runner hashes, PPM output and final state. Cold run: 8 frames; continuation suffix: frames 4–8. It renders an authored FE tile before the remaining FD field and checks visible x=6 as palette marker `$27`: PPUCTRL selects pattern table `$0000`, so latch 0 switches from FD selector bank 5 (`$A5`) to FE selector bank 3 (`$A3`) between the low- and high-plane reads. Later FD tiles leave latch 0 on FD. The passing host output reports 6,389 PCM samples (3,993 in the suffix), 6,110 nonzero samples (3,993 in the suffix), and state size 4,913 bytes. |
| MMC2-06: claims and compatibility | README and public-header comments state the exact profile, adopted ranges and read order, deterministic load/reset policy, format-7/eight-field state boundary, behavior revision 18, retained ABI 1, generated-fixture test coverage and evidence limits. No Punch-Out!! or broad MMC2 compatibility claim is made. |

## Negative Controls and Focused Checks

Temporary local fault injections were applied one at a time and removed before
the committed snapshot:

- Shifted the expected PCM sample by one: `libretro.mmc2.parity` failed on the
  stereo-versus-direct sample assertion.
- Changed the direct PCM count assertion to expect zero: the test failed on
  each frame's nonempty-audio assertion.
- Flipped one expected pixel bit: callback and PPM comparisons failed.

The original unmodified parity harness passed `core.mapper_mmc2` and
`libretro.mmc2.parity` together (2/2). After the independent review added the
visible FE tile assertion and header revision note in `cef3adc`, the final
`cmake --workflow --preset dev-check` on final code commit
`1f5a510646e0c05e03b9b9b5495003a4e513a4aa` passed 22/22 tests in 0.95
seconds, including C and C++ header checks and both MMC2 tests. The earlier
post-fixture/header correction at `cef3adc` passed 22/22 in 4.06 seconds; the
pre-correction `dev-check` passed 22/22 in 5.76 seconds.

## Source Confidence and Limits

Plan 29-01's bounded preflight fetched the pinned NESdev MMC2 revision 22483;
the captured excerpt names `$0FD8` but does not establish exclusivity or full
row width. The full pinned page was inaccessible, and no primary Nintendo
register/timing specification or silicon measurement is available. No further
source request was made. The implemented `$0FD0-$0FDF`, `$0FE0-$0FEF`,
`$1FD0-$1FDF` and `$1FE0-$1FEF` rows remain the adopted T2 model. Synthetic
markers, deterministic continuation, and matching client output demonstrate
the declared implementation profile, not undocumented hardware behavior or
commercial-ROM compatibility.

## Decision and Ownership Boundaries

- **D-01 through D-05:** Strict mapper profile, register map, adopted full-row
  latch model, read-before-update behavior, and deterministic load/reset
  defaults are implemented and directly tested under their recorded T2 limits.
- **D-06 through D-10:** All mutable fields are serialized and transactionally
  validated; literal owned-fixture oracles, restored continuation, actual
  library/runner/libretro PCM and video comparisons, fast-path tests, and
  automated acceptance replace human UAT for this deterministic scope.
- **D-11:** RM-017 remains Immediate and blocked. Nesturbator owns the eligible
  published package/source/build identity, version-bound NTSC profile, licensed
  scenario and use/notice terms, and provider evidence. Release also requires
  passing CI on the exact candidate and resulting main, followed by LibFuturo's
  relocated installed-consumer proof. LibFuturo owns its NES host and gameplay
  acceptance. MMC2 does not unblock the route or establish Playstead
  acceptance. A separate read-only check on 2026-11-10 reported PR #64 open;
  required run 41931113009 failed its +1% performance comparator at Nesteroids
  +4.50%, runner +4.59%, and M4_P256K_C256K +4.93%. Nightly 41931113053 passed
  only its own jobs. The latest published v0.1.12 remains ineligible as a
  substitute. These facts do not authorize a v9 candidate, rerun, release or
  consumer claim.
- **D-12:** The retired APU-table route, D-37/D-38/D-39, spent capture-3,
  untouched candidate-only capture-4, and interrupted campaign stops remain
  unchanged. No candidate, capture, benchmark, tuning, campaign or performance
  measurement was performed for MMC2.

## CI Timing Review

Read-only CTest metadata records the new `libretro.mmc2.parity` test at about
1.17 seconds over its first three runs. `dev-check` took 5.76 seconds for 22
tests. The previous full-CI test phase recorded in Plan 29-01 took 445.20
seconds. That evidence does not show redundant lanes or safely removable
acceptance work; the existing fast selection adds the direct mapper and real
client checks while retaining all prior tests. No lane, cache, concurrency,
or test was changed for speed.

## Required Full CI

`/opt/homebrew/bin/timeout --signal=TERM --kill-after=5s 1800s cmake --workflow --preset ci`
ran once on `dce74670807cda51d813f0219df78816a08d6144`. The CTest log records
start `2026-11-09 21:59 EST`, end `2026-11-09 22:06 EST`, and 428.68 seconds
total test time. Configure and build passed. CTest exited 8 with 725/728 tests
passing, including `core.mapper_mmc2` and `libretro.mmc2.parity`. It failed only
these three existing inputs:

| Test | Result |
| --- | --- |
| `accuracycoin.input_fingerprint` | Protected baseline expects 56 inputs/hash `9461d786…`; current source has 57 inputs/hash `0afa4a1e…`. |
| `accuracycoin.activation` | The same protected baseline metadata hash differs from the current source hash. |
| `provider.receipt.controls` | Preserved pre-existing deletion of `.planning/phases/28-qualified-nes-gameplay-package/28-09-BASELINE.json` leaves the accepted receipt inventory incomplete. |

The workflow stopped at the test step; packaging did not run. No automatic
retry occurred and no protected AccuracyCoin evidence or unrelated Phase 28
work was changed. The post-CI `cef3adc` correction is not covered by this full
workflow; its final local `dev-check` passed as recorded above. The full CI
gate therefore remains unsatisfied.

## Independent Review

The independent read-only code/harness review first found two P2 gaps: the
fixture did not render an FE tile, and the public header did not identify
behavior revision 18. Commit `cef3adc` added the visible FE tile and `$27`
assertion plus the header revision note. Follow-up review corrected the bank
explanation: under pattern table `$0000`, latch 0 reads FD bank 5 (`$A5`) for
the low plane, then FE bank 3 (`$A3`) for the high plane. Final review confirmed
this produces palette `$27`, verified the exact full-CI SHA/result and package
stop, and found the current T2, version, negative-control, v9, and performance
claims accurate. **Final review disposition: clean, no unresolved findings.**
The full CI remains bound to `dce7467`; final `dev-check` passed on
`1f5a510`.
