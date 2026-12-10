---
phase: 33-bounded-oam-evaluation-accuracy
verified: 2026-12-10T04:18:29Z
status: passed
score: 19/19 must-haves verified
covered_files:
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-01-PLAN.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-01-SUMMARY.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-02-PLAN.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-02-SUMMARY.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-03-PLAN.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-03-SUMMARY.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-04-PLAN.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-04-SUMMARY.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-05-PLAN.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-05-SUMMARY.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-06-PLAN.md
  - .planning/workstreams/mmc2/phases/33-bounded-oam-evaluation-accuracy/33-06-SUMMARY.md
  - README.md
  - docs/api.md
  - docs/nrom-gameplay.md
  - docs/provider-ntsc.json
  - docs/provider-ntsc.md
  - include/nesturbator.h
  - src/internal.h
  - src/ppu.c
  - src/state.c
  - tests/CMakeLists.txt
  - tests/cmake/accuracycoin_candidate.cmake
  - tests/cmake/accuracycoin_candidate_dispositions.tsv
  - tests/cmake/perf_gate_selftest.cmake
  - tests/cmake/phase20_hosted_evidence.cmake
  - tests/cmake/phase21_hosted_evidence_controls.cmake
  - tests/cmake/provider_profile.cmake
  - tests/cmake/vector_api_policy.cmake
  - tests/core/test_api.c
  - tests/core/test_reset.c
  - tests/core/test_state.c
  - tests/core/test_state_oam.c
  - tests/core/test_state_reject.c
  - tests/header/header_c.c
  - tests/header/header_cxx.cpp
  - tests/perf/allow.txt
  - tests/perf/fixtures/allow-empty.txt
  - tests/ppu/oam_eval_model.h
  - tests/ppu/test_mmc3.c
  - tests/ppu/test_oam2.c
  - tests/ppu/test_registers.c
  - tests/ppu/test_sprites.c
  - tests/runner/hashes.txt
covered_digest: "v4:sha256:f4805b076709eae58238c689078e98375d42c0cd97026f5b55de6ea4bc074a57"
behavior_unverified: 0
overrides_applied: 1
overrides:
  - must_have: "Six-platform frame/audio determinism and the +1% performance limit remain intact"
    reason: "The corrected behavior costs +2.81-3.02% instructions/frame, above the +1% gate; the bounded optimization recorded a ~1.8% floor and stopped rather than changing behavior. The owner approved temporary reviewed 3.50% allow entries (Decision R-33-03, 2026-12-09), which the hosted perf job reported as ALLOWED, and the entries were removed in PR #96 after merge so the +1% gate applies unchanged to future work. No gate, workload pin, test, hash or identity was changed."
    accepted_by: "owner"
    accepted_at: "2026-12-09"
---

# Phase 33: Bounded OAM evaluation accuracy Verification Report

**Phase Goal:** Hosts and players get console-accurate OAM evaluation: the three named AccuracyCoin rows pass at the unchanged pin without losing any protected PASS, changing ABI 1, or weakening determinism, save/load or the release qualification path.
**Verified:** 2026-12-10T04:18:29Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | At the unchanged AccuracyCoin pin `6bee9195…`, `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address` all reach raw `0x01` | ✓ VERIFIED | Campaign `build/ci/accuracycoin/full/report.tsv` (digest `f690adba…`) records all three `pass`/`0x01`; independently re-observed pages 19 and 22 with `build/ci/runner/nesturbator-run --accuracycoin-observe` (exit 0, all three `pass`, `terminal-pass`) |
| 2 | A complete current-source campaign classifies all 146 scored rows and 5 DRAW entries across 22/22 pages and records its exact source identity | ✓ VERIFIED | `report.tsv` has 151 rows: 128 pass / 18 fail / 5 draw, matching 146 scored + 5 DRAW; `33-QUALIFICATION.md` records `source_revision=f5d46a141fe1`, `source_dirty=0`, build-input digest `3937609d…`, 22/22 pages |
| 3 | The X-byte re-test applies `+1 & $FC` even when secondary OAM is full, and the full-OAM2 Y-miss uses the exact `+5` carry | ✓ VERIFIED | `src/ppu.c` `sprite_evaluate` fourth-copy X re-test (`byte_address + 1`, mask `0xfc`) and `eval_count == 8` path `next + 5`; tests in `tests/ppu/test_sprites.c` assert `eval_n`/`eval_m` and the overflow bit |
| 4 | An owned wrong-model control observes a different address/overflow result when the correction is removed | ✓ VERIFIED | `tests/ppu/oam_eval_model.h` `oam_eval_correct_step`/`oam_eval_wrong_step`; `tests/ppu/test_sprites.c` and `tests/ppu/test_oam2.c` assert the production PPU matches the correct step and diverges from the wrong step; one-off source-removal check recorded in `33-OAM-EVIDENCE.md` |
| 5 | Opening identity, header revision 16, state format 6 and the serialized PPU layout were recorded before the first source edit | ✓ VERIFIED | `33-OAM-EVIDENCE.md` opening-identity table at `bf19175` (ABI 1 / revision 16 / format 6) with the full `ppu_io` field order and the pin SHA-256 |
| 6 | A 5-bit secondary-OAM counter/latch advances four times per copy and at fetch offsets 0/1/2/7, wraps past 31, and inhibits increments while latched | ✓ VERIFIED | `src/ppu.c` `oam2_increment`/`oam2_fetch_byte` and fetch dispatch; `tests/ppu/test_oam2.c` counter/wrap/inhibit cases pass |
| 7 | Only the secondary-OAM address resets at evaluation start and dot 257; the latch clears only at dots 63/255/339 while rendering is enabled and is distinct from `$2002` | ✓ VERIFIED | `src/ppu.c` lines 174-175, 269-272, 419-420, 502-503; `tests/ppu/test_oam2.c` clear-point, persistence and distinct-overflow cases pass |
| 8 | A `$2004` read while rendering during dots 321-340 returns the secondary-OAM byte at the current address, with the documented first-empty-slot fallback | ✓ VERIFIED | `src/ppu.c` `nesturbator__ppu_register_read` window and `oam[252]`/`$FF` fallback; `tests/ppu/test_oam2.c` readback-window, outside-window and empty-slot cases pass |
| 9 | The mid-line `$2001` render-enable takes effect after the documented ~3-dot delay, bounded to the enable transition, with a focused correct/wrong control | ✓ VERIFIED | `src/ppu.c` `PPU_MASK_EFFECT_DELAY 3` and pending-mask countdown; `tests/ppu/test_registers.c` `test_ppumask_render_enable_effect_delay` with `wrong_mask_delay_step`; `core.reset` updated |
| 10 | Each corrected behavior has separated hardware / AccuracyCoin / observed-core evidence and an explicit no-common-cause line | ✓ VERIFIED | `33-OAM-EVIDENCE.md` separate tables for the address walk, OAM2 counter/latch, readback and `$2001` delay, each with "No common cause claimed" |
| 11 | The new OAM2 and pending-mask fields serialize with bounds and cross-field checks; the state format rises and incompatible older formats are refused | ✓ VERIFIED | `src/state.c` bounds (31/1/255/3) and cross-field checks; `NESTURBATOR_STATE_FORMAT_VERSION 7`; `core.state_reject` refuses formats 0-6 and probe 8 (test passes) |
| 12 | The behavior revision rises while ABI stays 1, and every identity companion moves atomically | ✓ VERIFIED | `include/nesturbator.h` ABI 1 / revision 17 / format 7; header C/C++ asserts, `core.api`, `vectors.api_policy`, `phase21.hosted_evidence.controls`, `state.format_pin`, `provider.profile[.controls]` all pass |
| 13 | Save/load at in-flight OAM-evaluation cutpoints resumes to identical state bytes and video/audio digests | ✓ VERIFIED | `tests/core/test_state_oam.c` eight cutpoints (first found, copy, walk, fetch 258/262, read window, frozen latch, pending `$2001`); `core.state_oam` passes, all four new fields asserted equal after load |
| 14 | Every protected-union AccuracyCoin key remains passing and every non-target delta is dispositioned | ✓ VERIFIED | `report.tsv` shows `DMA + $4015 Read`, `Misaligned OAM DMA`, `INC $4014`, `Sprite 0 Hit behavior`, `Arbitrary Sprite zero` (and all 22 union keys) `pass`; `tests/cmake/accuracycoin_candidate_dispositions.tsv` has 23 dispositions; activation gate passes |
| 15 | Six-platform frame/audio determinism and the +1% performance limit remain intact | ✓ PASSED (override) | Determinism: `hash-equality` green on candidate and main runs (six platform `hashes.txt` byte-identical). Performance: hosted `perf` measured +2.81%/+3.02%/+3.01% and reported `ALLOWED` only under the owner-approved R-33-03 3.50% entries, removed in PR #96. See override above |
| 16 | The exact candidate passes the source-bound workflow and package checks, and required hosted candidate/main/release checks bind and pass before publication | ✓ VERIFIED | Full local workflow on `97f704c…`/`8a73630…` exit 0, 704/704; hosted candidate `48458792916` (head `c74e161`), main `48460667430` (head `1a9d7079`), release PR `48460713250` (head `11dfe36`), release-source `48465471315` (head `bc93e10`) all success with all required jobs green |
| 17 | The published release has 20 verified assets, `SHA256SUMS`, attestations and a provider receipt binding the exact reviewed source | ✓ VERIFIED | `v0.1.22` resolves to `bc93e10`, published/immutable, 20 assets; all 20 API digests equal the workflow-derived expectations; receipt digest `fd999f5d…` matches, `gh attestation verify` exits 0, receipt binds candidate/main/release-PR/release-source and ABI 1 / revision 17 / format 7 |
| 18 | CI timings and critical path are measured, and no timing change lands without same-source evidence | ✓ VERIFIED | `33-CI-TIMINGS.md` records `timing_change: none`, local stages/labels, critical path `retroarch-session`, and the hosted candidate/main/release measurements |
| 19 | README, public-header comments and release-facing docs match the resulting behavior and identity with no unsupported claims | ✓ VERIFIED | Header comment describes revision 17 OAM corrections; `README.md`, `docs/api.md`, `docs/provider-ntsc.md`, `docs/provider-ntsc.json`, `docs/nrom-gameplay.md` state ABI 1 / revision 17 / format 7; no stale current identity |
| 20 | The bounded optimization is behavior bit-exact and stops/reports its measured floor without changing gates, tests, hashes or identity | ✓ VERIFIED | `33-PERF-OPTIMIZATION.md` records +5.60-6.03% → +2.82-3.02% and a ~1.8% floor; campaign digest remains `f690adba…`; full workflow 704/704; no gate/test/hash/identity change in the optimization |

**Score:** 19/19 truths verified (1 override; 0 present-but-behavior-unverified). Row 20 is a plan-level disjunction that resolved to the "stops and reports" branch.

### Deferred Items

None. Every v14 requirement is delivered in this phase; the remaining OAM rows are explicitly out of scope in `REQUIREMENTS.md`.

### Advisory (New Scope, Unevidenced)

Not applicable — initial verification (the evidence gate only applies to re-verification).

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `src/ppu.c` | Primary OAM walk, OAM2 counter/latch/readback, `$2001` delay | ✓ VERIFIED | Substantive; focused tests and campaign exercise it |
| `src/internal.h` | `oam2_addr`, `oam2_overflow`, `mask_pending`, `mask_delay` | ✓ VERIFIED | Present at lines 189/195 |
| `src/state.c` | Serialize the four fields with bounds/cross-field checks | ✓ VERIFIED | Present; `core.state_oam`/`core.state_reject` pass |
| `include/nesturbator.h` | ABI 1 / revision 17 / format 7 comments/macros | ✓ VERIFIED | Macros and revision-17 comment present |
| `tests/ppu/oam_eval_model.h` | Correct/wrong step models | ✓ VERIFIED | Present; used by sprite/OAM2 controls |
| `tests/ppu/test_sprites.c` | Exact-dot address-walk controls | ✓ VERIFIED | Passes |
| `tests/ppu/test_oam2.c` | Counter/latch/clear/readback controls | ✓ VERIFIED | Passes |
| `tests/ppu/test_registers.c` | `$2001` effect-delay control | ✓ VERIFIED | Passes |
| `tests/core/test_state_oam.c` | In-flight save/load cutpoints | ✓ VERIFIED | Passes |
| `tests/core/test_state_reject.c` | Previous-format refusal | ✓ VERIFIED | Refuses formats 0-6/8 |
| `tests/cmake/accuracycoin_candidate.cmake` | v14 targets + guard keys | ✓ VERIFIED | Eight targets, two added guard keys |
| `tests/cmake/accuracycoin_candidate_dispositions.tsv` | Non-target delta dispositions | ✓ VERIFIED | 23 rows |
| `tests/runner/hashes.txt` | Re-pinned state rows | ✓ VERIFIED | `state_format 7` |
| `tests/cmake/vector_api_policy.cmake` | Updated declaration hash/revision | ✓ VERIFIED | Test passes |
| `tests/cmake/phase21_hosted_evidence_controls.cmake` | Current-source revision contract | ✓ VERIFIED | Test passes |
| `tests/cmake/provider_profile.cmake` | Positive fixture + mutations | ✓ VERIFIED | Tests pass |
| `33-OAM-EVIDENCE.md` | Separated evidence and hash record | ✓ VERIFIED | Substantive |
| `33-QUALIFICATION.md` | Exact-candidate qualification | ✓ VERIFIED | Substantive |
| `33-CI-TIMINGS.md` | Measured timings, critical path | ✓ VERIFIED | `timing_change: none` |
| `33-HOSTED.md` | Hosted run identities | ✓ VERIFIED | Matches GitHub |
| `33-RELEASE.md` | Published release and receipt binding | ✓ VERIFIED | Matches GitHub |
| `33-PERF-OPTIMIZATION.md` | Before/after Ir/frame and floor | ✓ VERIFIED | Substantive |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `tests/ppu/test_sprites.c` | `src/ppu.c` | Asserts `eval_n`/`eval_m` and sprite-overflow at exact dots | ✓ WIRED | `CHECK_EQ_U64(nes.ppu.eval_n…)`, `status & 0x20` |
| `tests/ppu/test_oam2.c` | `src/ppu.c` | Asserts `oam2_addr`, `oam2_overflow`, `$2004` byte | ✓ WIRED | Direct field and readback assertions |
| `tests/core/test_state_oam.c` | `src/state.c` | Round-trips new fields at cutpoints | ✓ WIRED | `core.state_oam` passes |
| `tests/cmake/accuracycoin_candidate.cmake` | `tests/accuracy/scoreboard.txt` | Targets must be baseline failures and fresh passes | ✓ WIRED | Baseline records the three rows `fail`; fresh report `pass` |
| `33-RELEASE.md` | `33-QUALIFICATION.md` | Published identities equal reviewed candidate | ✓ WIRED | Receipt binds candidate `48458792916`/`c74e161` and main `48460667430`/`1a9d7079` |
| `33-PERF-OPTIMIZATION.md` | `build/phase33-evidence/perf-artifact/summary.md` | Base/head Ir/frame and attribution | ✓ WIRED | Artifact present with the recorded table |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `src/ppu.c` OAM2 state | `oam2_addr`, `oam2_overflow` | Per-dot evaluation/fetch transitions | Yes — drives real fetch/readback | ✓ FLOWING |
| `src/ppu.c` `$2001` path | `mask_pending`, `mask_delay` | Register write + per-dot countdown | Yes — changes applied rendering mask | ✓ FLOWING |
| `src/state.c` `ppu_io` | four new fields | Saved instance state | Yes — round-trips and changes resumed output | ✓ FLOWING |
| AccuracyCoin report | `report.tsv` rows | Runner executing the pinned ROM | Yes — measured from the emulator, not static | ✓ FLOWING |
| Release assets | archive digests | Release workflow artifacts | Yes — matched to GitHub release API digests | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Focused PPU/state controls | `ctest --preset ci -R '^(ppu[.]sprites\|ppu[.]oam2\|ppu[.]registers\|core[.]state_oam\|core[.]state_reject\|header[.]c\|header[.]cxx)$'` | 7/7 pass, 8.94 s | ✓ PASS |
| Identity companions | `ctest --preset ci -R '^(core[.]api\|vectors[.]api_policy\|phase21[.]hosted_evidence[.]controls\|state[.]format_pin\|provider[.]profile\|provider[.]profile[.]controls)$'` | 6/6 pass, 27.57 s | ✓ PASS |
| Page 19 target | `nesturbator-run --accuracycoin-observe 19 …` | exit 0; `Misaligned OAM behavior pass` | ✓ PASS |
| Page 22 targets | `nesturbator-run --accuracycoin-observe 22 …` | exit 0; both rows `pass` | ✓ PASS |
| Campaign report digest | `shasum -a 256 build/ci/accuracycoin/full/report.tsv` | `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` | ✓ PASS |
| Hosted perf exception | `gh run view 48458792916 --job <perf> --log` | `ALLOWED` ×3 at 3.50%, entries removed later | ✓ PASS |

### Probe Execution

N/A — no `probe-*.sh` scripts are declared or conventionally present for this PPU/state phase. The project's verification path is the CTest suite and the AccuracyCoin campaign.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/ppu/test_sprites.c` | OAM-01/04 | yes | 0 | no | Value (exact `eval_n`/`eval_m`, overflow bit) | ✓ PASS |
| `tests/ppu/test_oam2.c` | OAM-02/03/04 | yes | 0 | no | Value (exact counter/latch/readback) | ✓ PASS |
| `tests/ppu/test_registers.c` | OAM-03 | yes | 0 | no | Behavioral (delayed mask transition) | ✓ PASS |
| `tests/core/test_state_oam.c` | OAM-06 | yes | 0 | no | Behavioral (full bytes + A/V digests) | ✓ PASS |
| `tests/core/test_state_reject.c` | OAM-06 | yes | 0 | no | Behavioral (format refusal) | ✓ PASS |

**Disabled tests on requirements:** 0. **Circular patterns detected:** 0 — expected values come from the pinned external AccuracyCoin assembly and the owned correct/wrong model, not from the system under test. **Insufficient assertions:** 0.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| OAM-01 | 33-01, 33-04 | Campaign passes `Misaligned OAM behavior`, records source identity, classifies rows | ✓ SATISFIED | Report row `pass/0x01`; 146 scored + 5 DRAW; identity recorded |
| OAM-02 | 33-02, 33-04 | Campaign passes `Frozen OAM2 Increment`, counter behavior recorded separately | ✓ SATISFIED | Report row `pass/0x01`; separate evidence table |
| OAM-03 | 33-02, 33-04 | Campaign passes `Misaligned OAM2 Address`, alignment recorded separately | ✓ SATISFIED | Report row `pass/0x01`; separate evidence table |
| OAM-04 | 33-01, 33-02, 33-04 | Source-backed cycle evidence and owned wrong-model control per behavior | ✓ SATISFIED | `oam_eval_model.h`, focused controls, separated evidence |
| OAM-05 | 33-03, 33-04, 33-05, 33-06 | Protected PASS keys, determinism and performance limit intact; hash changes explained | ✓ SATISFIED (override) | Protected keys pass; determinism green; perf accepted under R-33-03 override |
| OAM-06 | 33-03 | Save/load deterministic; ABI 1; revision/format derived; earlier states refused | ✓ SATISFIED | `core.state_oam`/`core.state_reject`; header 17/7; ABI 1 |
| TUNE-12 | 33-04 | Timings and critical path measured; timing change only with evidence | ✓ SATISFIED | `33-CI-TIMINGS.md` `timing_change: none` |
| DOC-02 | 33-03, 33-04 | README/header/release guidance match identity, no unsupported claims | ✓ SATISFIED | Identity scan; header revision-17 comment |
| QUAL-02 | 33-04, 33-05 | Exact candidate workflow/package; hosted candidate/main/release bind and pass | ✓ SATISFIED | 704/704 local; four green hosted runs; published release verified |

All nine requirement IDs from the PLAN frontmatter are accounted for. **Bookkeeping note:** `REQUIREMENTS.md` still lists OAM-06 as `Pending` (and unchecked) even though the requirement is implemented and verified; the traceability row should be updated to `Complete`.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | No `TBD`/`FIXME`/`XXX` markers in phase-modified source/tests | — | None |
| — | — | No placeholder/empty-return/console-only stubs in `src/ppu.c`, `src/state.c` | — | None |

No blockers. No hardcoded-empty rendering paths or orphaned artifacts found.

### Decision Coverage

No trackable decisions in CONTEXT.md (gate skipped, `blocking: false`). The phase's R-33-01..R-33-04 records are reflected in the shipped artifacts and evidence files.

### Human Verification Required

N/A — infrastructure/foundation phase (emulator core library, runner and libretro adapter; no user-facing window, audio device or input device). All acceptance criteria are verified programmatically, and no truth is present-but-behavior-unverified.

### Findings and Warnings (non-blocking)

1. **Performance criterion met via an owner-approved exception, not by meeting +1%.** The shipped code costs +2.81-3.02% instructions/frame; the hosted `perf` job passed only under the R-33-03 3.50% entries (removed in PR #96). This is recorded as `PASSED (override)` above. Future work is back under the +1% gate, but the shipped `v0.1.22` code retains the measured cost.
2. **OAM-06 traceability is stale.** `REQUIREMENTS.md` shows OAM-06 `Pending`/unchecked while the code, tests and plan 33-03 satisfy it. Update the requirement checkbox and traceability row.
3. **ROADMAP progress is stale.** `ROADMAP.md` lists `5/6` plans executed and leaves `33-05-PLAN.md` unchecked although `33-05-SUMMARY.md` exists and the phase shipped.
4. **Release evidence ledger artifact.** The untracked `build/phase33-evidence/release-expected.json` records the `main` entry as the release-source run `48465471315` (head `bc93e10`) instead of the resulting-main run `48460667430` (head `1a9d7079`), so the plan's exact verification script bound the same run twice. The actual resulting-main run is independently green and the provider receipt binds `48460667430`/`1a9d7079` correctly, so the published outcome is sound; regenerate that ledger entry if the script is re-run.

### Gaps Summary

No goal-blocking gaps. The three named AccuracyCoin rows pass at the unchanged pin in the recorded campaign and in an independent re-observation, every protected PASS remains green, ABI 1 is retained with revision 17 / format 7, save/load resumes deterministically with older formats refused, six-platform determinism holds, and the exact candidate and immutable `v0.1.22` release are verified against their hosted run identities and asset digests. The only deviation from the literal success criteria is the +1% instruction budget, which the owner accepted through the reviewed R-33-03 exception; it is recorded as an override, and the temporary entries were removed after merge.

---

_Verified: 2026-12-10T04:18:29Z_
_Verifier: Claude (gsd-verifier)_
