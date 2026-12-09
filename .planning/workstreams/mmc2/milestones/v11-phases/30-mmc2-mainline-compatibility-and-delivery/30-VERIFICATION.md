---
phase: 30-mmc2-mainline-compatibility-and-delivery
verified: 2026-11-20T01:34:58Z
status: passed
score: "14/14 truths verified"
covered_files:
  - .planning/workstreams/mmc2/phases/30-mmc2-mainline-compatibility-and-delivery/30-01-PLAN.md
  - .planning/workstreams/mmc2/phases/30-mmc2-mainline-compatibility-and-delivery/30-01-SUMMARY.md
  - .planning/workstreams/mmc2/phases/30-mmc2-mainline-compatibility-and-delivery/30-02-PLAN.md
  - .planning/workstreams/mmc2/phases/30-mmc2-mainline-compatibility-and-delivery/30-02-SUMMARY.md
  - .planning/workstreams/mmc2/phases/30-mmc2-mainline-compatibility-and-delivery/30-03-PLAN.md
  - .planning/workstreams/mmc2/phases/30-mmc2-mainline-compatibility-and-delivery/30-03-SUMMARY.md
  - CMakeLists.txt
  - README.md
  - docs/provider-ntsc.json
  - include/nesturbator.h
  - runner/main.c
  - src/cartridge.c
  - src/mapper.h
  - src/mapper_mmc2.c
  - src/ppu.c
  - tests/CMakeLists.txt
  - tests/accuracy/input-binding-v1.json
  - tests/cmake/accuracycoin_activation.cmake
  - tests/cmake/accuracycoin_input_fingerprint.cmake
  - tests/cmake/accuracycoin_input_fingerprint_controls.cmake
  - tests/cmake/info_claims.cmake
  - tests/cmake/phase21_hosted_evidence_controls.cmake
  - tests/cmake/provider_profile.cmake
  - tests/cmake/vector_api_policy.cmake
  - tests/core/test_api.c
  - tests/core/test_cartridge.c
  - tests/core/test_mapper_mmc2.c
  - tests/core/test_state_reject.c
  - tests/header/header_c.c
  - tests/header/header_cxx.cpp
  - tests/libretro/libretro_host.c
  - tests/mmc2_fixture.h
  - tests/runner/hashes.txt
covered_digest: "v4:sha256:90db09086c40cdc1b774449edf02ff95a8f3d858df90085e3860a31644e3860d"
behavior_unverified: 0
overrides_applied: 0
deferred:
  - "The published libretro .info description omits MMC2. It understates support but does not affect runtime behavior or claim unsupported hardware; track as a metadata follow-up."
  - "RM-017 publisher receipt/profile/scenario and LibFuturo installed-consumer/gameplay evidence remain separate and are not supplied by this phase."
---

# Phase 30: MMC2 mainline compatibility and delivery — Verification

**Phase goal:** The bounded MMC2 profile is available on the live mainline
through the C library, runner and libretro adapter, with explicit state
compatibility and verified delivery.

I checked the phase goal against the five roadmap criteria, the nine plan
truths, the changed source/tests and the exact published release. The recorded
summary claims are supported by source, behavioral tests and hosted release
evidence.

| # | Observable truth | Status | Evidence |
|---|---|---|---|
| R1 | The selected NES 2.0 mapper 9/submapper 0 profile has bounded PRG, mirroring and both CHR latch behavior, with transactional refusal outside scope. | VERIFIED | `src/cartridge.c`, `src/mapper_mmc2.c`, and `src/ppu.c` implement the constrained profile and watched read boundary. `tests/core/test_mapper_mmc2.c` exercises marker reads and refusal. The completed local workflow and exact tagged-commit CI passed. |
| R2 | MMC2 selector/latch state restores with derived maps rebuilt; incompatible formats are refused; native continuation is deterministic. | VERIFIED | Mapper/state implementations and `tests/core/test_mapper_mmc2.c`, `tests/core/test_state_reject.c`, plus 30-01/30-02 acceptance records establish save/load and rejection behavior. The full workflow passed. |
| R3 | Existing supported behavior and protected evidence remain intact; state hash edits are explained. | VERIFIED | The 30-02 state-format comparison records only version/revision/CRC changes for existing-board state payloads; frame/audio pins stayed unchanged. The source-bound AccuracyCoin fingerprint remained stable across the authorized full workflow, and campaign/activation passed with unchanged report pins. |
| R4 | Source-bound preflight and focused controls precede a complete full workflow that packages all three deliverables. | VERIFIED | The 30-03 source-bound preflight and negative controls passed before the fourth local workflow. That workflow completed configure/build/702 CTest entries/campaign/package generation in 430.780 seconds with the same 57-input fingerprint before and after. |
| R5 | The reviewed PR, merged main and release satisfy exact-source CI and package provenance; receipt/consumer acceptance remains separate. | VERIFIED | PR [#73](https://github.com/szTheory/nesturbator/pull/73) merged as `73f686fd80f231e6cf03c03bfa29068401219ab3`; its required CI and Nightly passed. PR [#74](https://github.com/szTheory/nesturbator/pull/74) merged as `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`, which is tag `v0.1.14`. Release run [44650587864](https://github.com/szTheory/nesturbator/actions/runs/44650587864) passed exact-tag CI and publishing. All 18 downloaded archives matched `SHA256SUMS` and contained the expected library, runner or libretro files. |
| P1 | The core accepts only the selected exact MMC2 profile and proves banking/mirroring/latches through real reads. | VERIFIED | Production mapper/cartridge/PPU source is wired to the owned marker test; the mapper and cartridge behavioral targets passed in the complete local workflow. |
| P2 | State restore preserves MMC2 state and refuses old formats transactionally. | VERIFIED | The mapper and state tests passed in the complete workflow; the public contract is ABI 1, behavior revision 10 and state format 4. |
| P3 | Public API and documentation state the bounded profile and compatibility boundary. | VERIFIED | `include/nesturbator.h` and README describe the bounded profile and format boundary. Runner help describes the profile. Package headers report version 0.1.14 / ABI 1 / revision 10 / format 4. The packaged `.info` omission is recorded as non-blocking deferred metadata work. |
| P4 | Exercised video/PCM and state continuation match through library, runner and actual libretro module. | VERIFIED | `libretro.mmc2.parity` and the runner/library paths are registered in `tests/CMakeLists.txt`; the full workflow passed all 702 tests, including the MMC2 parity and campaign gates. |
| P5 | Provider/runtime metadata and compatibility fields agree without unrelated API expansion. | VERIFIED | Provider profile and header/state tests passed in the full workflow; package metadata reports ABI 1 / revision 10 / state format 4. |
| P6 | Historical output pins change only as required for the new state format. | VERIFIED | The 30-02 summary and runner hash table document state-header/CRC-only updates; frame/audio/tick outputs and protected AccuracyCoin material remain unchanged. |
| P7 | Historical AccuracyCoin evidence is immutable while exact current source is admitted with freshness and tamper controls. | VERIFIED | The current/historical bindings and standalone negative controls were reviewed; final preflight passed, 19 negative guards rejected, and full workflow campaign/activation passed without changing the pinned report. |
| P8 | Focused controls/preflight pass before full campaign acceptance on the same frozen source. | VERIFIED | Focused build, 24-test gate, formatting, no-float scan and exact-source preflight passed before the one newly authorized full workflow; no source edits occurred during that run. |
| P9 | PR, main and published packages pass exact-source delivery checks. | VERIFIED | Exact-head and resulting-main checks passed, then the exact release commit passed tag CI. All 18 platform archives passed checksum and content inspection; tag and release target the same commit. |

## Requirement coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| MMC2-07 | 30-01, 30-02 | Bounded mapper 9/submapper 0 markers and exercised library/runner/libretro reads and parity. | VERIFIED | P1, P4; `core.mapper_mmc2`, `libretro.mmc2.parity`, and the 702-test full workflow passed. |
| MMC2-08 | 30-01, 30-02 | State restore, derived-map rebuild, old-format refusal, deterministic continuation, ABI1/rev10/state4. | VERIFIED | P2, P5; mapper/state tests passed in full workflow; package headers pin the public constants. |
| MMC2-09 | 30-02, 30-03 | Existing behavior and AccuracyCoin protected evidence remain stable; necessary state hash changes are explained. | VERIFIED | R3, P6-P8; immutable binding, unchanged report pin, state-transform explanation and passing campaign/activation. |
| MMC2-10 | 30-01, 30-02 | README and public header document bounded support and compatibility boundary without broader claims. | VERIFIED | P3; header and README descriptions are verified. `.info` omission is deferred metadata debt, not a requirement failure. |
| MMC2-11 | 30-03 | Source-bound preflight and focused controls pass before the complete same-candidate workflow and package generation. | VERIFIED | R4, P7-P8; preflight/negative guards and focused checks passed before the 702-test workflow and package step. |
| MMC2-12 | 30-03 | Reviewed PR, exact-head and resulting-main checks, release CI, published package contents/checksums/source identity. | VERIFIED | R5, P9; PR #73/#74 and tag `v0.1.14` identities and all 18 verified archives are recorded above. |

## Release artifact inspection

GitHub reports 19 release assets: 18 platform archives and `SHA256SUMS`.
Downloaded checksums all passed. The manifest itself has SHA-256
`dc80d34dc1c1c37072a08ea40ef815b07cb802f73da916247edf6a36fe1c79a2`. The six
library archives contain the public header, static library, CMake package and
pkg-config file; their metadata reports v0.1.14 / ABI 1 / revision 10 / state
format 4. All six runner packages include `nesturbator-run`; all six libretro
packages include the core module and `.info` file.

## Deferred boundaries

- The published libretro information description predates MMC2 and omits the
  new profile. Runtime support is present and verified. Correct the metadata
  in a later scoped documentation/package update; this does not invalidate the
  phase requirements, which specifically require README and public-header
  coverage.
- RM-017 publisher receipt, licensed profile/scenario and LibFuturo/Playstead
  consumer gameplay acceptance remain separate and unsatisfied.
- No hardware, silicon, commercial-title, broad mapper-9, MMC4, or Punch-Out!!
  qualification is claimed. Historical v10 prohibition flags and Phase 29
  terminal stops remain in force.
- The primary Phase 28 checkout remains untouched with 780 dirty paths. Six
  paths overlap planning/context only; no emulation source or test path
  overlaps. Do not discard or overwrite that work during later reconciliation.
