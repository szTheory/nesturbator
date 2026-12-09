---
phase: 30-mmc2-mainline-compatibility-and-delivery
plan: "03"
subsystem: acceptance-and-delivery
tags: [MMC2, AccuracyCoin, source-binding, delivery]
status: completed
requires: [30-01, 30-02]
provides:
  - Exact current MMC2 source admission with immutable historical evidence.
  - Fresh campaign metadata rejection controls and independent source review.
affects: [acceptance, delivery]
requirements-completed: [MMC2-09, MMC2-11, MMC2-12]
actuals:
  tokens: 9735
  tasks: 1
  commits: 1
plan_head_before: 3a648a524a21dfbbec8387b2ea393e4e67d00327
plan_head_after: 48f6f054ed363ea50b5da0bfe96f960230f673b7
key-files:
  modified:
    - tests/cmake/accuracycoin_input_fingerprint.cmake
    - tests/cmake/accuracycoin_input_fingerprint_controls.cmake
    - tests/cmake/accuracycoin_activation.cmake
    - tests/accuracy/input-binding-v1.json
    - tests/libretro/libretro_host.c
    - tests/header/header_c.c
    - tests/header/header_cxx.cpp
    - tests/cmake/phase21_hosted_evidence_controls.cmake
    - tests/cmake/vector_api_policy.cmake
    - tests/cmake/info_claims.cmake
    - README.md
    - include/nesturbator.h
    - runner/main.c
completed: 2026-11-19
---

# Phase 30 Plan 03: Acceptance and delivery checkpoint

**The initial two full workflows exposed compatibility-pin failures and remain terminal. The later owner-authorized full workflow passed final preflight, independent amendment review, all 702 CTest entries, AccuracyCoin campaign/activation and package generation on the frozen candidate; its source fingerprint matched before and after. PR #73 was squash-merged after exact-head checks; merged-main CI and Nightly passed. Release PR #74 was squash-merged after CI; release-commit CI, publication and all 18 archive checks passed for v0.1.14. Phase goal verification and milestone audit remain to record. The four local full-workflow outcomes are terminal; no further local full run is authorized or needed.**

## Completed work

- Preserved the original 56-path historical manifest, metadata, scoreboard, report digest and provenance fields. The exact current closure has 57 paths, with seven explicitly admitted changed product inputs and external checker/registration hashes.
- Added same-run campaign metadata validation against recomputed current input hash/count and actual report digest. Standalone owned fixtures reject stale, missing, malformed, duplicate and changed-source/report cases without running a campaign.
- Added rejection of escaped JSON object member names before parsing, including escaped duplicate top-level and nested path keys.
- Independent review fixed restored PCM capture bounds and stale support lists in the README, public header and runner. All support statements retain the bounded NES 2.0 mapper-9/submapper-0 profile. See `30-REVIEW.md`.
- Committed the clean measured candidate as `7d4f860d90312277fe1bd395bf3593f8a361e22e` (`fix(30-03): bind reviewed MMC2 acceptance inputs`).

## Source identity and focused evidence

- Live main and merge base remained `8923b66cca16739c5b402643798515cf5537ae22`.
- Frozen and post-run AccuracyCoin input fingerprint: `d45734c098d790da3aad63eb25d1cba37e388e62b7e7f5d00aea5ec7525bbb01`, count 57. The successful third workflow ran on candidate commit `48f6f054ed363ea50b5da0bfe96f960230f673b7`; the fingerprint matched before and after.
- Independently reviewed product diff digest for the union of all three plan scopes: `76ff77dda059d326cdae01ffd5d8f2fde4e9465e31dc9527d410c172436077b4`.
- Standalone binding/freshness controls passed: `build/ci/phase30-03-controls.log`.
- Focused targets rebuilt, then the exact mapper/state/provider/parity CTest set passed: `build/ci/phase30-03-final-focused-build.log`, `build/ci/phase30-03-final-runner-build.log`, and `build/ci/phase30-03-focused-final2.log` (6.62 seconds).
- Full-base whitespace check and clang-format 18 checks passed. Planning-only trailing whitespace was trimmed to satisfy the complete-base check.
- Explicit FULL=ON configure and complete CTest inventory passed, with 702 tests, campaign fixture linkage and original caps: `build/ci/phase30-03-freeze-configure.log` and `build/ci/phase30-03-full-inventory.log`.
- Final throwaway preflight passed on the clean candidate after the amended plan explicitly added it as a verification command. The supervisor record/log are `build/ci/phase30-03-final-preflight.json` and `phase30-03-final-preflight.log`; the report is `build/ci/phase30-03-preflight.json`. It checked the reviewed diff, pinned base, 702-test inventory, all 19 negative guards, historical bytes, compatibility pins, header gate, focused evidence, campaign fixture and resource caps.

## Full workflow failure and stop

The initial `cmake --workflow --preset ci` started at 2026-11-19T21:16:02Z with a supervised 1500-second deadline. Configure completed. Build failed after 0.971 seconds with exit 1:

- `tests/header/header_c.c:28`: `_Static_assert(NESTURBATOR_STATE_FORMAT_VERSION == 3, ...)` conflicts with declared format 4.
- `tests/header/header_cxx.cpp:28`: the same obsolete C++ assertion conflicts with format 4.

Evidence is retained in `build/ci/phase30-03-full.log`, `phase30-03-full.json`, and `phase30-03-full-started.json`. The full CTest, campaign and package stages did not run on this first attempt. The later owner-authorized follow-on is recorded separately below.

The focused build omitted `header.c` and `header.cxx`; these two compile-only pins were also absent from the reviewed plan file scopes. This is a verification omission, not an emulation mismatch. The failed attempt remains terminal and preserved.

## Post-failure compatibility fixes

After the first failure, changed only the obsolete state-format assertions in `tests/header/header_c.c` and `tests/header/header_cxx.cpp` from 3 to 4. After a target-specific clean, `cmake --build build/ci --target header.c header.cxx` compiled both source files, and CTest passed both header smoke tests. Evidence is in `build/ci/phase30-03-header-gate.json`, `phase30-03-header-build.log`, and `phase30-03-header-ctest.log`.

The follow-on workflow then exposed three compatibility-check issues: the Phase 21 test still asserted behavior revision 9; the temporary public-declaration digest still described revision 9/state format 3; and the info-claims guard treated the new MMC2 clause as a duplicate MMC3 clause. The follow-on also showed that the info-claims unsupported-board self-test expected the old diagnostic. Corrected those pins and made the info-claims guard count only `Supported NTSC MMC3:` clauses, preserving duplicate-MMC3 rejection while allowing the separate MMC2 fact. These test-only changes do not alter the AccuracyCoin measured-source closure.

The eight directly affected tests subsequently passed 8/8. The expanded focused CTest set, including all compatibility/header/mapper/state/provider/parity/libretro checks, passed 24/24 in 43.8 seconds; log and command record are `build/ci/phase30-03-followon-focused-ctest.log` and `.json`. The source-bound fingerprint remained `d45734c098d790da3aad63eb25d1cba37e388e62b7e7f5d00aea5ec7525bbb01` with 57 inputs. It was refreshed before and after the authorized third workflow and matched both times.

## Authorized follow-on conditions

On 2026-11-19, the owner authorized one follow-on `cmake --workflow --preset ci` under a 1500-second cap. It started from frozen candidate `3cf84ceaf1aa9e8451d47b3a100598ccf917e5ac`, completed configure/build and 702 CTest entries in 388.8 seconds, and exited 8 because seven tests failed: `phase21.hosted_evidence.controls`, `vectors.api_policy`, `vectors.api_policy.self_test`, `libretro.info_claims.self_test`, `libretro.info_support`, `libretro.info_staged`, and `libretro.info_archives.self_test`. `accuracycoin.campaign` passed. Workflow steps 1–3 completed; package step 4 did not start, so no release archives were produced. The full-run record and log are `build/ci/phase30-03-followon-full-started.json`, `phase30-03-followon-full.json`, and `phase30-03-followon-full.log`. The post-run source fingerprint matched the frozen run fingerprint, count 57. That authorization is spent. The failed test contracts have since been corrected and their expanded focused set passes. The owner has now authorized one additional full workflow (third overall), conditional on independent review of the final plan/preflight amendment and passing source-bound gates. This third invocation is terminal; no retry is authorized. MMC2-11 and MMC2-12 remain incomplete until current acceptance/delivery evidence exists.

## Third authorized full workflow: local acceptance passed

After the final plan/preflight amendment passed independent review and the source-bound preflight passed, the owner-authorized third workflow ran once on candidate `48f6f054ed363ea50b5da0bfe96f960230f673b7`. It began at `2026-11-19T22:26:22Z`, completed in 460.358 seconds under the 1500-second cap, and exited 0. Evidence is in `build/ci/phase30-03-third-full.json` and `phase30-03-third-full.log`.

All four workflow steps completed: configure, build, CTest and package. CTest passed 702/702 entries; `accuracycoin.campaign` and `accuracycoin.activation` passed, with the campaign report pin unchanged. The final CTest summary is in the full workflow log. The source fingerprint before and after was `d45734c098d790da3aad63eb25d1cba37e388e62b7e7f5d00aea5ec7525bbb01` with 57 inputs.

CPack generated the library, runner and libretro archives. The library package contains the public header, static library, CMake config and pkg-config file; the runner archive contains `nesturbator-run`; the libretro archive contains the module and `.info` file. The local archive manifest and SHA-256 values are in `build/ci/phase30-03-third-package-manifest.json`. At that checkpoint, no PR, merge or release had started; PR #73 was opened later. The single new-run authorization is spent; do not retry local full CI without another explicit owner decision and independent plan/preflight review.

The final standard-depth review covered all 27 product files in the union of Plans 30-01/02/03 at candidate `48f6f054ed363ea50b5da0bfe96f960230f673b7`. It reported zero blockers, warnings or info findings; see [30-REVIEW.md](30-REVIEW.md). No tests or workflows were run by the reviewer.

## Exact-head CI follow-up

The third local full workflow and its package hashes are bound to source commit `48f6f054ed363ea50b5da0bfe96f960230f673b7`. The first exact-head PR checks ran on documentation checkpoint `146e75c50ddaf825b0ca83e8c8ba95e336619340` and exposed build/format diagnostics before runtime tests started: clang-format 18 rejected the shared fixture layout; GCC warned that the trainer fixture copy length could underflow; MSVC rejected complemented-mask casts; and Ubuntu warning-as-error builds flagged the MMC2 mirror assignment conversion. No runtime assertion failure was observed.

The narrow, semantics-preserving fixes are committed as `6e28aa2` (`fix(mmc2): resolve hosted portability warnings`). The current AccuracyCoin source binding updates only `current_input_hashes.src/cartridge.c` to `07cb817b535b0cd66dc3257dcee975519d46ae13159e0488831431cd0052065c`; all historical binding fields remain unchanged. The new 57-input source fingerprint is `9fce2e18c4ba79904503a2d3d1958dac075f88c013be53f6e281e6cbd82bbd11`.

The follow-on source review found no blockers or warnings. The exact-source preflight passed with all negative guards rejected. `core.mapper_mmc2` built and passed, the expanded 24-test focused CTest set passed in 38.59 seconds, and the clang-format 18 check passed. A first preflight invocation rejected the still-uncommitted planning amendment because its throwaway status reader stripped Git's leading status column; the throwaway reader was corrected to remove only the final newline, and the second supervised preflight passed. Evidence is in `build/ci/phase30-03-followup-focused-ctest.log`, `phase30-03-followup-preflight2.json`, and `phase30-03-followup-preflight2.log`.

The next exact-head hosted run on `f79c44c00b0aed1e46558c7eb0599b6e21ded651` cleared the prior compiler, formatting and hygiene failures, but both no-float jobs failed because the existing source scan treats `NES 2.0` in comments as floating-point syntax. No floating-point code or runtime failure was found. The final wording fix changes only the `src/cartridge.c` and `include/nesturbator.h` comments to “NES 2-format”; their current binding hashes are `11ccfc57c330eeb99f20852faf911e4cf4d6ba3bf4f8a586996eff2034e7c37d` and normalized `8e79cbda640ec5f5ff9eb7e78744076325f5bf03609f132dfcff71e0ef189133`. Historical input fields remain unchanged. Commit `89319af` contains this documentation-only fix and the refreshed hashes. On that exact source, the AccuracyCoin fingerprint is `66042634f56709fa6b07bb665f1ea40ad8c969ba4bd928ce6cf439d91ebd965f` (57 inputs); the exact-source preflight passed, all 19 negative guards rejected, the targeted build compiled 28 units, the no-float scan passed on 24 files, its negative self-test passed, all 24 focused CTests passed in 24.93 seconds, and clang-format 18 passed. Logs include `build/ci/phase30-03-nofp-followup-build.log`, `phase30-03-nofp-followup-focused-ctest.log`, and `phase30-03-nofp-followup-preflight.json`.

PR [#73](https://github.com/szTheory/nesturbator/pull/73) is open and not merged. Its current remote head is `f79c44c00b0aed1e46558c7eb0599b6e21ded651`; the two no-float jobs failed on the comment wording, while the remaining CI and Nightly jobs were still running at the last status check. Commit `89319af` has not yet been pushed. After it is pushed, all configured CI platform jobs and triggered Nightly checks must pass on the exact updated PR head. The one-run local workflow authorization remains spent. The earlier CPack hashes are not final-source package evidence; final packages must be built and verified on the actual release commit.

Pre-merge read-only triage found no other open MMC2 or mapper-9 PR. PR [#68](https://github.com/szTheory/nesturbator/pull/68) remains the separate provider qualification route; it is open and marked unmergeable, and was not modified. The current merged-main and release-PR identities are recorded in the post-merge checkpoint below.

## Preserved boundaries

Phase 29 attempts and recovery routes remain stopped. Historical AccuracyCoin evidence and report pins were not changed. No hardware, commercial-title, broad mapper-9, MMC4, performance, RM-017 publisher receipt or LibFuturo/Playstead consumer claim is made. Continue in this same Phase 30 checkout; return to the primary project checkout only after delivery and safe reconciliation of its existing dirty work.

## Post-merge checkpoint: mainline passed; release held

The owner authorized one additional local full workflow after the prior third
run. The fourth run executed once on PR-head source
`b1dfcd347aaa8fbbdb8d88f77b30d9249777ecf4`, completed in 430.780 seconds under
the 1500-second limit, and exited 0. All 702 CTest entries passed, including
`accuracycoin.campaign` and `accuracycoin.activation`; the report pin remained
unchanged. The source fingerprint was
`66042634f56709fa6b07bb665f1ea40ad8c969ba4bd928ce6cf439d91ebd965f` (57
inputs) before and after. The supervised record and log are
`build/ci/phase30-03-reauthorized-full.json` and
`build/ci/phase30-03-reauthorized-full.log`.

The run produced all three local candidate archives. SHA-256 values:

- Library: `a5c4b65b4c511974e5334be210379bfdc5f9c1d8fc5f8de4610d7541e92c39ba`
- Runner: `45412d1b895dc4ad4304e173276cd397164f8acaae9deeb75d6ea2db5a6bace4`
- Libretro: `354b62bc1e93b540bdd1e51c096b1fa1e910a6e909951ed4f9191090f9ea6e8e`

PR [#73](https://github.com/szTheory/nesturbator/pull/73) was squash-merged
as `73f686fd80f231e6cf03c03bfa29068401219ab3`. Required mainline CI and Nightly
passed on that exact commit: [main CI](https://github.com/szTheory/nesturbator/actions/runs/44642974365),
[main Nightly](https://github.com/szTheory/nesturbator/actions/runs/44642974388).
The merge-triggered Release workflow opened PR #74 for version 0.1.14. Its
release-PR CI passed, but the Release workflow skipped its release-commit CI
and publish jobs because the release PR is not merged. The bot had enabled
auto-merge; it was disabled before the release PR merged. No tag or release
packages were published.

PR #74 changes only release metadata/version files and remains open with
auto-merge disabled. Its CI passed on head
`19939adac09a176ca99dd28b8ee8d863a6745aa6`:
[release PR CI](https://github.com/szTheory/nesturbator/actions/runs/44643045658).
Publication remains blocked until owner direction because the primary Phase
28 checkout has 780 dirty paths, including six planning/context paths that
overlap this MMC2 delta (four modified planning/context files and two
untracked MMC2 state files). No emulation source or test paths overlap. The
dirty checkout remains untouched. No further local full workflow is
authorized without a new owner decision. MMC2-12 and Phase 30 remain
incomplete pending ownership reconciliation, explicit release approval, and
the actual release-commit/package checks.

## Final delivery: v0.1.14 published and verified

Owner direction authorized squash-merging release PR
[#74](https://github.com/szTheory/nesturbator/pull/74) after its required CI
passed. The release PR's CI run was
[44643045658](https://github.com/szTheory/nesturbator/actions/runs/44643045658).
PR #74 was squash-merged as
`bf9aacb3244ea40b2c2afb62651ef063c7452c1f`; tag `v0.1.14` points to that exact
commit. The resulting tag workflow
[44650587864](https://github.com/szTheory/nesturbator/actions/runs/44650587864)
passed release-commit CI and publishing.

The published
[v0.1.14 release](https://github.com/szTheory/nesturbator/releases/tag/v0.1.14)
is non-draft and contains 18 platform archives plus `SHA256SUMS`. All 18
archives were downloaded; every listed SHA-256 matched. The checksum manifest
SHA-256 is `dc80d34dc1c1c37072a08ea40ef815b07cb802f73da916247edf6a36fe1c79a2`.
All six library archives contain the public header, static library, CMake
package and pkg-config metadata; each header and pkg-config file reports
version 0.1.14, ABI 1, behavior revision 10 and state format 4. All six runner
archives contain `nesturbator-run`; all six libretro archives contain the
core module and `.info` file. The release workflow also verified artifact
attestations and the tampered-archive negative check.

The packaged libretro `.info` file still describes the earlier board set and
omits MMC2. This does not affect core loading or runtime behavior and does not
make an unsupported claim, but it understates the new supported profile. Carry
it as a non-blocking metadata follow-up; no second local full workflow or
release cycle is authorized by the current task. RM-017 publisher receipt,
licensed profile/scenario and LibFuturo/Playstead consumer acceptance remain
separate and unsatisfied.

The primary Phase 28 checkout remains untouched with 780 dirty paths. Six
paths overlap planning/context only (four modified files and two untracked
MMC2 state files); no emulation-source or test paths overlap. Phase 30
product delivery is complete. Goal-backward phase verification passed and the
v11 milestone audit is recorded in `../v11-MILESTONE-AUDIT.md`. Closeout awaits
an owner decision on carrying its non-blocking package metadata warning and
four existing project-level audit-open items. The primary checkout remains
untouched.
