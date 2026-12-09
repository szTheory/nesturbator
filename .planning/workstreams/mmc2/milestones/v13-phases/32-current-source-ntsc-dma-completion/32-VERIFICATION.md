---
phase: 32-current-source-ntsc-dma-completion
verified: 2026-12-09T06:41:41Z
status: passed
score: 8/8 must-haves verified
covered_files:
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-01-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-01-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-02-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-02-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-03-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-03-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-04-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-04-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-05-HALTED-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-05-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-05-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-06-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-06-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-07-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-07-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-08-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-08-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-09-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-09-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-10-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-10-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-11-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-11-SUMMARY.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-12-PLAN.md
  - .planning/workstreams/mmc2/phases/32-current-source-ntsc-dma-completion/32-12-SUMMARY.md
  - README.md
  - docs/nrom-gameplay.md
  - docs/provider-ntsc.json
  - docs/provider-ntsc.md
  - include/nesturbator.h
  - src/apu.c
  - src/bus.c
  - src/internal.h
  - src/state.c
  - tests/CMakeLists.txt
  - tests/cmake/accuracycoin_candidate.cmake
  - tests/cmake/accuracycoin_candidate_dispositions.tsv
  - tests/cmake/phase21_hosted_evidence_controls.cmake
  - tests/cmake/provider_profile.cmake
  - tests/cmake/provider_receipt.cmake
  - tests/cmake/vector_api_policy.cmake
  - tests/core/test_api.c
  - tests/core/test_apu.c
  - tests/core/test_state.c
  - tests/core/test_state_reject.c
  - tests/cpu/dma_abort_sweep.h
  - tests/cpu/dma_landing_sweep.h
  - tests/cpu/dma_oam_duration_sweep.h
  - tests/cpu/test_bus.c
  - tests/header/header_c.c
  - tests/header/header_cxx.cpp
  - tests/ppu/test_sprites.c
  - tests/runner/hashes.txt
covered_digest: "v4:sha256:e708911b78a09da53386fedc0e8cfd54e7f3b4a1fecb01ca72785cbc07880713"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 32: Current-source NTSC DMA completion — Verification Report

**Phase Goal:** Hosts using the current-mainline core receive the five selected NTSC DMA behaviors with deterministic save/load, preserved existing accuracy, accurate compatibility documentation and qualification tied to the actual candidate.
**Verified:** 2026-12-09T06:41:41Z
**Status:** passed
**Re-verification:** Yes — after correcting the one documentation gap found in the initial pass

## Correction after initial verification

The initial pass found one gap: `README.md:1404` said "behavior revision is 17" while the shipped identity is 16. That line has been corrected to 16 in the working tree. The archived deliverable was independently re-checked: the v0.1.21 component archives do **not** contain `README.md`, and the only docs they ship (`docs/provider-ntsc.json`, `docs/provider-ntsc.md`, `docs/nrom-gameplay.md`, `docs/licenses/DABG-ZLIB-LICENSE.txt`) all state revision 16. The stale line was repo/tag-only, never part of a packaged archive. With the repo README corrected, every release-facing document agrees with the actual identity.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | A fresh full campaign on the exact candidate passes all five DMA targets, all 20 protected PASS keys, 146 terminal scored rows + 5 DRAW, with non-target deltas dispositioned | ✓ VERIFIED | `32-QUALIFICATION.md:150-217` (124 PASS / 22 FAIL; targets `0x01/128`, `0x01/46` x3, `0x09/46`; 20/20 protected; 9 dispositioned rows); gate enforces targets at `tests/cmake/accuracycoin_candidate.cmake:35-44` and protected union at `:488-535`; hosted run `48235232710` success ran `accuracycoin.activation` on Linux x64 |
| 2 | Each of the five behaviors has an owned real-scheduler cycle oracle with a pinned key and a named wrong-model rejection | ✓ VERIFIED | `tests/cpu/test_bus.c:338-560` drives `nesturbator__cpu_step`; keys at `dma_oam_duration_sweep.h:51`, `dma_abort_sweep.h:35,258`; wrong models at `test_bus.c:371-377,425-431,470-505`; implicit wrong model diverges at Loop3 offset 8 (`dma_abort_sweep.h:443-444`) |
| 3 | Deterministic save/load across affected in-flight DMA: serialized silence meaning round-trips, a reachable mid-byte continuation is proven, ABI 1 / revision 16 / format 6, prior formats refused without a converter | ✓ VERIFIED | `src/state.c:250-265` serializes `dmc.silence` (bound 1); `src/internal.h:114-128`; `include/nesturbator.h:115,138` (rev 16, format 6); mid-byte continuation `tests/core/test_state.c:1065-1135`; formats 0-5 and 7 refused `tests/core/test_state_reject.c:182-188` |
| 4 | Compatibility documentation agrees with the actual identity and makes no LibFuturo/hardware/title overclaim | ✓ VERIFIED | Header 16/6, `docs/provider-ntsc.json` 16/6, `docs/provider-ntsc.md` 16/6, `docs/nrom-gameplay.md` 16/6, README lines 30/1404/2523 now all say 16; archived docs re-checked from the published v0.1.21 archive, all 16/6, no stale 17; no overclaim |
| 5 | Local full workflow with `NESTURBATOR_ACCURACYCOIN_FULL=ON` passes within the 1800 s cap with package checks, identities and digests bound | ✓ VERIFIED | `32-QUALIFICATION.md:111-127` (exit 0, 702/702, 363.58 s; package step complete); `32-HOSTED.md:54-76`; immutable input digests re-verified `32-QUALIFICATION.md:57-73`; TUNE-11 timings `32-CI-TIMINGS.md` |
| 6 | v0.1.21 is published immutable with 18 archives + SHA256SUMS + provider receipt binding ABI 1 / rev 16 / format 6, DABG, rights and exact candidate/main/release-PR/release CI identities | ✓ VERIFIED | Live `gh release view v0.1.21`: immutable=true, draft=false, 20 assets, target `846317f`; `SHA256SUMS` has exactly 18 archive lines; downloaded receipt sha256 `938c41a0…0a69` equals `32-RELEASE.md:68`; receipt compatibility `{abi:1,behaviour_revision:16,state_format:6}`, DABG, rights digests, `linked_ci` head SHAs `82d0593`/`2a2ee4a`/`97dbe98`/`846317f`; all input digests match repo bytes |
| 7 | No unexplained hash change, no protected evidence mutation, no allow-file edit, no auto-rerun of a terminal hosted attempt | ✓ VERIFIED | `git diff v0.1.20..v0.1.21 -- tests/runner/hashes.txt` changes only `state/*` rows and `state_format` (no frame/audio rows); `git diff v0.1.20..v0.1.21 -- tests/perf/allow.txt` empty; failed candidate run `48233353436` preserved, corrected head `82d0593` is a new push |
| 8 | Requirements DMA-05..08, TUNE-11, DOC-01, QUAL-01 all satisfied | ✓ VERIFIED | All seven requirements satisfied (see Requirements Coverage); DOC-01 gap corrected |

**Score:** 8/8 truths verified (0 present-behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `src/bus.c` | Global-phase OAM arbiter, stop window, write-retry | ✓ VERIFIED | `oam_dma` reads `apu_get_put_phase` (`:339`); `dmc_dma` stop window (`:210`); write rule (`:392-415`) |
| `src/apu.c` | Continuous silent 8-bit cycles + fresh-byte gate | ✓ VERIFIED | `nesturbator__apu_clock` clocks silence (`:300-334`); `nesturbator__dmc_stop_window` (`:202-221`) |
| `src/internal.h` | `silence`, `abort_delay`, DMC fields | ✓ VERIFIED | `:114-128` |
| `src/state.c` | Serialize `dmc.silence` at format 6 | ✓ VERIFIED | `dmc_io` `:250-265` |
| `include/nesturbator.h` | ABI 1, revision 16, format 6, documented | ✓ VERIFIED | `:54,115,138`; revision history `:100-140` |
| `README.md` | Accurate compatibility identity | ✓ VERIFIED | Line 1404 corrected to revision 16; lines 30 and 2523 already 16 |
| `docs/provider-ntsc.json` | 16/6 + guide digest | ✓ VERIFIED | `compatibility` 16/6; `guide_sha256` matches file |
| `docs/provider-ntsc.md` | 16/6 | ✓ VERIFIED | `:35-36` |
| `docs/nrom-gameplay.md` | 16/6, no overclaim | ✓ VERIFIED | `:5-6`; no LibFuturo/hardware/title claim |
| `tests/runner/hashes.txt` | Only state rows changed | ✓ VERIFIED | Diff vs v0.1.20 is state-only |
| `tests/cmake/accuracycoin_candidate_dispositions.tsv` | 9 reviewed deltas, tab-separated | ✓ VERIFIED | 9 rows, one tab per row, no semicolons |
| `tests/cpu/dma_{landing,oam_duration,abort}_sweep.h` | Real-scheduler oracles + wrong models | ✓ VERIFIED | 480/592/451 lines; key arrays and wrong models |
| Published component archives | No stale README; docs state 16/6 | ✓ VERIFIED | v0.1.21 library/libretro/runner macos-arm64 archives contain no `README.md`; library docs `provider-ntsc.json` 16/6, `provider-ntsc.md` 16, `nrom-gameplay.md` 16, no `revision 17` |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `tests/cpu/test_bus.c` | `nesturbator__cpu_step` / `nesturbator__bus_read` | Real CPU/bus/DMC scheduler | ✓ WIRED | `test_bus.c:338-560`; observed copies compared with linked copy |
| `accuracycoin.activation` | `accuracycoin_candidate.cmake` | CMake candidate validator | ✓ WIRED | `tests/CMakeLists.txt:834` passes `CANDIDATE_DISPOSITIONS`; validator checks 146 rows, 5 targets, protected union, dispositions |
| Release workflow | `provider-ntsc-release.json` | Receipt generation + attestation | ✓ WIRED | Live receipt present, attested, immutable; digests match |
| `README.md` prose | `NESTURBATOR_BEHAVIOUR_REVISION` | Manual consistency | ✓ WIRED | Line 1404 now 16, matching the header |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `oam_dma` | `apu_get_put_phase` | Global APU phase updated in `cycle()` | Yes | ✓ FLOWING |
| `nesturbator__apu_clock` | `dmc.silence` | `buffer_empty`/`dmc_sample_ready` at cycle start | Yes | ✓ FLOWING |
| `dmc_io` | `dmc.silence` | Serialized field bound 1 | Yes | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Full local workflow (recorded) | `cmake --workflow --preset ci` (FULL=ON, 1800 s watchdog) | exit 0, 702/702, 363.58 s | ✓ PASS (recorded in `32-QUALIFICATION.md:111-127`; corroborated by hosted run `48235232710`) |
| Five targets + protected on hosted Linux x64 | `accuracycoin.activation` in run `48235232710` | job success | ✓ PASS (live `gh run view`) |
| Release immutability and asset set | `gh release view v0.1.21` | immutable, 20 assets, tag→`846317f` | ✓ PASS |
| Receipt binding | download + `jq` | ABI 1 / rev 16 / format 6, identities match | ✓ PASS |
| Archive docs identity | `unzip -p` on published library archive | docs 16/6, no README, no revision 17 | ✓ PASS |

No local build exists in this worktree and the full campaign requires the admitted fixture ROM; behavior evidence is the recorded run plus the live hosted activation success.

### Probe Execution

Not applicable — the phase declares no `probe-*.sh` scripts.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| DMA-05 | 32-04/05/07-12 | All five targets pass on exact candidate; rows classified | ✓ SATISFIED | Campaign 124/22, five targets pass; 146 terminal + 5 DRAW; gate enforces |
| DMA-06 | 32-07..10 | Cycle-level source-backed evidence + owned wrong-model control | ✓ SATISFIED | Real-scheduler oracles with pinned keys and named wrong models |
| DMA-07 | 32-08/11 | Protected PASS keys, deterministic outputs, perf limit | ✓ SATISFIED | 20/20 protected; hashes state-only change; perf gate passed (candidate `+0.20%/+0.21%/+0.17%`); allow.txt unchanged |
| DMA-08 | 32-07/09 | Deterministic continuation; derived identity; ABI 1; no converter | ✓ SATISFIED | Mid-byte continuation test; rev 16/format 6; formats 1-5 refused |
| TUNE-11 | 32-05/06 | Measure local/hosted timings; no unmeasured CI edit | ✓ SATISFIED | `32-CI-TIMINGS.md`, `32-HOSTED.md:88-145`; no workflow/job/gate changed |
| DOC-01 | 32-07..11 | Docs checked against behavior/identity; correct drift | ✓ SATISFIED | README:1404 corrected to 16; header/provider JSON/md/gameplay guide and archived docs all 16/6; no overclaim |
| QUAL-01 | 32-12/06 | Exact candidate passes full workflow/package; hosted gates bind | ✓ SATISFIED | 702/702 within cap; runs `48235232710`/`48238893694`/`48238941707`/`48242250952` all success; release published |

### Anti-Patterns Found

None. No `TBD`/`FIXME`/`XXX` markers; no stub handlers; no hardcoded-empty data in the corrected paths; no stale revision value in release-facing docs.

### Human Verification Required

None. Every check above is machine-verifiable (files, digests, gate logic, archive contents, live GitHub state). No item was routed to human review.

### Gaps Summary

No gaps remain. The phase delivered its goal: all five NTSC DMA behaviors pass the fresh campaign through the real scheduler with wrong-model rejection; save/load is deterministic at ABI 1 / revision 16 / format 6 with prior formats refused; existing accuracy and cross-platform hashes are preserved; compatibility documentation now agrees with the actual identity across the repo and the packaged archives; and v0.1.21 is published immutable with a correctly bound provider receipt.

Note: the immutable v0.1.21 tag's `README.md` retains the old line, but `README.md` is not part of any published component archive, and every archived document already states revision 16. The next release will carry the corrected repo README.

---

_Verified: 2026-12-09T06:41:41Z_
_Verifier: Claude (gsd-verifier)_
