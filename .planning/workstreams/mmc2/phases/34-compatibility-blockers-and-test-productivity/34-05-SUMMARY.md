---
phase: 34-compatibility-blockers-and-test-productivity
plan: "05"
subsystem: build
tags: [behaviour-revision, state-hashes, provider-profile, api-policy, ctest]

requires:
  - phase: 34-01
    provides: "the iNES 1 mapper 4 PRG RAM behaviour that revision 18 records"
  - phase: 34-02
    provides: "the read-time cheat API and the AccuracyCoin live count of 58"
  - phase: 34-03
    provides: "the libretro Game Genie adapter built on the public cheat API"
  - phase: 34-04
    provides: "a confirmation that no scoped PPU correction landed, so only state rows may move"

provides:
  - "behaviour revision 18 across the header, core.api, the Phase 21 control, the API-policy hash and every provider expectation"
  - "regenerated tests/runner/hashes.txt with only the twelve state/* rows moved"
  - "the inspected hash delta for Plan 07 qualification"

affects: [34-06 documentation support boundary, 34-07 candidate qualification]

actuals:
  tokens: 3016
  tasks: 1
  commits: 1

tech-stack:
  added: []
  patterns:
    - "one revision bump moves the header macro and every derived pin in a single reviewed commit"

key-files:
  created: []
  modified:
    - include/nesturbator.h
    - tests/core/test_api.c
    - tests/runner/hashes.txt
    - tests/cmake/vector_api_policy.cmake
    - tests/cmake/provider_profile.cmake
    - tests/cmake/provider_receipt.cmake
    - tests/cmake/phase21_hosted_evidence_controls.cmake
    - docs/provider-ntsc.json
    - docs/provider-ntsc.md
    - docs/nrom-gameplay.md

key-decisions:
  - "Behaviour revision 18 records the iNES 1 mapper 4 always-enabled 8 KiB PRG RAM; state format stays 7 and ABI stays 1, and a format-7 state still loads"
  - "Plan 04 landed no scoped PPU correction, so regenerating hashes.txt moved only the twelve state/* rows; no frame or audio row changed"
  - "Provider wrong-value controls moved from 18 to 19 so each still detects its intended mismatch"
  - "README.md and docs/api.md stay at revision 17 in this plan; Plan 06 owns their active-revision and support-boundary prose"

requirements-completed: [QUAL-04]

coverage:
  - id: D1
    description: "Behaviour revision 18 is the single value in the header, core.api, the Phase 21 live-contract control, the API-policy hash, both provider expectations and docs/provider-ntsc.*"
    requirement: QUAL-04
    verification:
      - kind: unit
        ref: "core.api, vectors.api_policy, vectors.api_policy.self_test, phase21.hosted_evidence.controls, provider.profile, provider.profile.controls, provider.receipt.controls (all pass)"
        status: pass
    human_judgment: false
  - id: D2
    description: "State format 7 and ABI 1 are unchanged and a format-7 state still loads"
    requirement: QUAL-04
    verification:
      - kind: unit
        ref: "core.state and state.format_pin in the full dev workflow"
        status: pass
    human_judgment: false
  - id: D3
    description: "The AccuracyCoin live input count is 58 and the historical baseline stays 56"
    requirement: QUAL-04
    verification:
      - kind: unit
        ref: "accuracycoin.input_fingerprint"
        status: pass
    human_judgment: false
  - id: D4
    description: "hashes.txt moves only on the twelve state/* rows, with state_format 7 and no frame or audio row moved"
    requirement: QUAL-04
    verification:
      - kind: integration
        ref: "runner.write_hashes + runner.write_hashes.content; git diff --stat shows 12 insertions and 12 deletions"
        status: pass
    human_judgment: false
  - id: D5
    description: "The full local dev workflow is green with the revision-18 pins"
    requirement: QUAL-04
    verification:
      - kind: integration
        ref: "cmake --workflow --preset dev: 706/706 passed in 668.44 s"
        status: pass
    human_judgment: false

duration: 21 min
completed: 2026-12-11
status: complete
plan_head_before: 5f7df1efcc983c3b5c67bf04dc0330ef6bc1fc1a
plan_head_after: 493f983401fd2c548addcdedaea168a15ad04652
commits: 1
---

# Phase 34 Plan 05: Behaviour revision 18 pin cascade Summary

**Behaviour revision 18 records the iNES 1 mapper 4 always-enabled PRG RAM and is pinned consistently in the header, API policy, Phase 21 control and provider metadata, with only the twelve state hashes re-pinned and state format 7 and ABI 1 unchanged**

## Performance

- **Duration:** 21 min
- **Started:** 2026-12-11T00:17:00Z
- **Completed:** 2026-12-11T00:37:50Z
- **Tasks:** 1
- **Files modified:** 10

## Accomplishments

- `NESTURBATOR_BEHAVIOUR_REVISION` is 18, with a revision-18 paragraph stating that an iNES 1 mapper 4 image keeps its 8 KiB PRG RAM always enabled and writable and ignores the `$A001` enable and write-protect bits, while NES 2.0 MMC3 keeps exact gating.
- `tests/core/test_api.c`, `tests/cmake/phase21_hosted_evidence_controls.cmake` and both provider runtime fixtures now expect 18. The provider wrong-value controls moved to 19 so they still mismatch, and `PHASE8_DECLARATIONS_SHA256` was refreshed to `57aeb58927d374f804397803df5ab78a6ece444c70288673ac5122b344e7e9df`.
- `docs/provider-ntsc.json` reports `compatibility.behaviour_revision` 18 and the recomputed `scenario.guide_sha256` `4912f45f97e2f9faf18ae2f84bf9a4343d99580a646d710bc7578487e11cd82c`; `docs/provider-ntsc.md` and `docs/nrom-gameplay.md` prose now says revision 18.
- `tests/runner/hashes.txt` was regenerated from `runner.write_hashes`. Only the twelve `state/*` hash rows moved; every `state/*/size` row and `state_format 7` are unchanged.
- `accuracycoin.input_fingerprint` still pins the live input count at 58 and the historical baseline at 56.

## Task Commits

Each task was committed atomically:

1. **Task 1: Raise the behaviour revision to 18 and refresh every code and provider pin** - `493f983` (feat)

**Plan metadata:** committed separately with this SUMMARY (docs)

## Files Created/Modified

- `include/nesturbator.h` - `NESTURBATOR_BEHAVIOUR_REVISION 18` and the revision-18 note
- `tests/core/test_api.c` - `behaviour_revision` assertion at 18
- `tests/runner/hashes.txt` - twelve re-pinned `state/*` rows
- `tests/cmake/vector_api_policy.cmake` - refreshed `PHASE8_DECLARATIONS_SHA256`
- `tests/cmake/provider_profile.cmake` - runtime fixtures at 18; wrong-value controls at 19
- `tests/cmake/provider_receipt.cmake` - metadata wrong-value control at 19
- `tests/cmake/phase21_hosted_evidence_controls.cmake` - live-contract assertion at 18
- `docs/provider-ntsc.json` - `compatibility.behaviour_revision` 18 and recomputed guide digest
- `docs/provider-ntsc.md` - revision-18 prose
- `docs/nrom-gameplay.md` - revision-18 prose

## Inspected Hash Delta (for Plan 07)

`git diff --stat tests/runner/hashes.txt` reports 12 insertions and 12 deletions. The moved rows are exactly the state hashes; the revision byte lives at state offset 16.

| Row | Old sha256 | New sha256 |
|-----|-----------|-----------|
| `state/dabg 0 ticks 0` | `392e1bb75e09f2407d99d61d1482e79c44e59363da3baf64f49d6345b961fb5f` | `bf0d2ebe9268358f1050d0fff417e4a9c668ce246f4c5f4de64b8b1f4567cd02` |
| `state/dabg 60 ticks 42886728` | `a351c97ed649eb831d5131b81bc635c8a1dda4c905632f7b9413f8be27f0b567` | `d4477e803a04afb9adef1a276acee09c461bf43e90629460b1082027197e98f3` |
| `state/m1sxrom 0 ticks 0` | `9458534d8cbea5f4fb4239ae9b6cc03b3d30c516cd0e7215137b5c32cdd26c31` | `3a0fbf207bfb24b025e446b7e2985a0a229f20ea719530bf441bb1e3ec8196c4` |
| `state/m1sxrom 60 ticks 42885624` | `808fabb016e5b00275d9c0f72da63cfd836127ed3b72de0e3120353faa817f14` | `db7096b378ab8be4a2289e9b619db5df0905e7f3db539ce294a30d7742fac78d` |
| `state/m2 0 ticks 0` | `fd3bf71c4ef25bb7b0f746fd19dd1b439a6a4dd1fe2686bad4904cc379a1bd54` | `2b39e0dbc7832e9e6602dd1d55e50f28f4b9b6c86ce4cc239adfa7a77e417e03` |
| `state/m2 60 ticks 42886032` | `18f2886728dda2922aa0bac802d97320bfccac23f18fe188309107dbdc0a794d` | `869f53d63130248ceb2fd963a4f66568e6f1eb7ce0a6185d0aed9dfb527b7825` |
| `state/m3 0 ticks 0` | `dda824a5c0bdf373a695629bf980996a2990e6ff948e3fe805a8cf01cbca11c0` | `1905cd4a0e24810e0557281dcd8c3b76d8bafde61a1555c56989cf38c5d27786` |
| `state/m3 60 ticks 42885984` | `b232487ac86ccf8025edbe8b1aa8aed5ef722e77b17c5137a6ed36a687d70753` | `b874ffa24c0f92f3319432a5fc096b0354e0aea3601d77c2afaa7fa4d359437e` |
| `state/m4tkrom 0 ticks 0` | `f964881bed22feb3316736611e7430f6344d7055b54953ac84fbf237510e32ec` | `b3feb780a16700ca55b3ee9d7e3db96d4d684b867aaf4f7de94f4d308c95228b` |
| `state/m4tkrom 60 ticks 42885984` | `55075762cae0e2946ae5cb2349728c6ba6b84038d8d5ddf319e3fabc1c01cd5c` | `22e8eba3f59d9f77d25f148bcb0c7e027ef25a74a52ef59b7ecdd9287baa2552` |
| `state/m7 0 ticks 0` | `2b50906afa6ad6e308fe7f7fa1966bf4bf373f318e59217f45f7f97951eeb83b` | `0bd671de9e5d222bb96e99dc2c56c5d3c097d6924d249b017e6f936ac958e751` |
| `state/m7 60 ticks 42885960` | `f4ded5d489e0c9605cedbeb24d2506fbd92be4a8b7c0d90e1a055c1e1853bd38` | `7bd63e114ad518b46c2cde7b8d6b5f9565b487a40c8d36b33371f48522b58202` |

No frame or audio row moved. Plan 04 recorded that it changed no production behaviour, so this is the expected delta for a revision-byte-only change. `state/*/size` rows and `state_format 7` are unchanged.

## Decisions Made

- Revision 18 records only the iNES 1 mapper 4 PRG RAM behaviour. Plan 04 landed no PPU correction, so no second sentence was added to the revision note and no frame or audio hash needed re-pinning.
- The provider wrong-value controls moved to 19 rather than being left at 18; leaving them at the new expected value would have made them match and stopped detecting the intended mismatch.
- `README.md` and `docs/api.md` still say revision 17 by design; Plan 06 owns their active-revision and support-boundary prose.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 06 can update the README, public-header support-boundary prose and `.info` from revision 18; this plan deliberately left those files at 17.
- Plan 07 owns the full candidate workflow and `34-QUALIFICATION.md`; the inspected hash delta above is the input for its qualification record.
- No commercial ROM bytes, saves, captures, hashes or personal paths were added.

## Self-Check: PASSED

- `include/nesturbator.h`, `tests/core/test_api.c`, `tests/runner/hashes.txt`, `tests/cmake/vector_api_policy.cmake`, `tests/cmake/provider_profile.cmake`, `tests/cmake/provider_receipt.cmake`, `tests/cmake/phase21_hosted_evidence_controls.cmake`, `docs/provider-ntsc.json`, `docs/provider-ntsc.md` and `docs/nrom-gameplay.md` exist.
- Commit `493f983` is an ancestor of HEAD.
- `cmake --workflow --preset dev` passed 706/706 tests in 668.44 s, including `core.api`, `core.state`, `vectors.api_policy`, `runner.write_hashes.content`, `provider.profile.controls`, `provider.receipt.controls`, `phase21.hosted_evidence.controls` and `accuracycoin.input_fingerprint`.
