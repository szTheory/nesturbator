# Phase 31 Plan 01: Provider package and MMC2 metadata

**Status:** Complete  
**Base:** `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`  
**Worktree:** `build/phase31-provider`

## Delivered

- Installed the provider guide, DABG gameplay guide, machine profile, third-party notice and unchanged DABG Zlib license in the library component. Added exact archive inventory and source-byte checks, with omitted-member and changed-digest self-tests.
- Updated both guides to describe ABI 1, behavior revision 10 and state format 4, the bounded DABG evidence, package paths and release identity. Updated the profile's gameplay-guide digest to `048cfb776de36383ad56b89296db75fc62c9cc926aa33791f5b9bee50996f3fc`.
- Added the precise mapper 9 / NES 2.0 submapper 0 MMC2 profile to `.info`; extended the existing claim checks and mutation controls for omission, broadening, duplicates and altered exclusions.
- Refreshed only `current_input_hashes.CMakeLists.txt` in the AccuracyCoin input binding. Its old value was `909b5a33a27c0fa6c31e884547531513ab824766e8a2fde17ace1cfb5b378780`; its new value is `4b574a7ec40795ce778b0421d6a7b5cf936721bd64903c53a2153ac159a4dc24`, matching the final source bytes.

The independent product-path review found exactly the eight planned paths: the seven package/metadata paths plus `tests/accuracy/input-binding-v1.json`. The AccuracyCoin closure still admits the same seven reviewed product inputs, with only `CMakeLists.txt` changed among them. Comparing the binding to the pinned base after restoring that one old hash produced identical JSON values. Historical fields, the other six hashes, fixture and report pins, registration names, closure and limits are unchanged.

## Verification

- CI preset configure with `NESTURBATOR_ACCURACYCOIN_FULL=ON`, library build and component install passed. A Python standard-library byte comparison confirmed all five required installed files match their source files.
- `install.gameplay`, `provider.profile`, `provider.profile.controls` and `libretro.info_archives.self_test` passed.
- `libretro.info_claims`, `libretro.info_claims.self_test`, `libretro.info_support`, `libretro.info_archives.self_test` and `libretro.info_staged` passed; the libretro target built successfully.
- `accuracycoin.input_fingerprint` passed. `git diff --check bf9aacb3244ea40b2c2afb62651ef063c7452c1f..HEAD` passed, and the product worktree is clean.

## Commits

- `9b5ec18` — `fix(provider): package NTSC docs and license`
- `6aa5813` — `fix(libretro): enforce bounded MMC2 metadata`
- `90a3dd6` — `fix(accuracy): admit provider package install change`

No full workflow, CI, candidate, release or rights lookup ran in this plan. Plan 31-02 is next; it adds offline merged-main evidence-reader controls and binds the provider guide and fresh attempt tuple through the existing receipt path.
