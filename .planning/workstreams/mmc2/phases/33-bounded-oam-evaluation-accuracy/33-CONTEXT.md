# Phase 33: Bounded OAM evaluation accuracy - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

Pass `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address` at the unchanged AccuracyCoin pin `6bee919529289c555803b612b8c9e4f7eaaeeabb`, with every protected PASS, cross-platform determinism, the performance limit, save/load continuation and the exact-candidate qualification path intact. The phase also performs the bounded SEED-006 CI timing review and aligns README, public-header and release-facing documentation with the resulting identity.

This phase does not include the remaining OAM rows, other AccuracyCoin clusters, PAL/Dendy behavior, consumer acceptance, a public API/ABI change, a new dependency or CI lane, a general PPU/OAM pipeline rewrite, or broad optimization.

</domain>

<decisions>
## Implementation Decisions

### Carried forward from approved requirements
- Keep the AccuracyCoin pin, campaign input/run rules, historical scoreboard/report/metadata, fixture provenance and protected ROM bytes fixed. The governing baseline is v0.1.21 at `846317f`: ABI 1, behavior revision 16, state format 6, 124 PASS / 22 FAIL. Do not edit immutable historical evidence to record new results.
- Use only the pinned MIT AccuracyCoin ROM and owned fixtures; add no protected fixture bytes and no unlicensed or unmanifested ROMs.
- Keep hardware behavior (HWP.18 2C02G decap, source evidence not a hardware measurement), AccuracyCoin's expectation and observed core behavior as separate evidence. Do not claim a common cause without evidence.
- Every previously protected PASS key remains passing, including `DMA + $4015 Read`, `Misaligned OAM DMA`, `INC $4014`, `Sprite 0 Hit behavior` and `Arbitrary Sprite zero`. Six-platform frame/audio determinism and the +1% performance limit stay intact; any intentional hash change is limited to the necessary behavior/state change, explained and re-pinned.
- Retain ABI 1. Raise `NESTURBATOR_BEHAVIOUR_REVISION` for changed emulated output; raise `NESTURBATOR_STATE_FORMAT_VERSION` because new in-flight OAM-evaluation fields are serialized; incompatible earlier states are still refused with `NESTURBATOR_ERR_STATE_FORMAT` under the existing no-converter policy. Derive the exact numbers from the revalidated source baseline rather than inheriting an earlier candidate. — **Reversibility:** one-way — the published state layout and behavior identity are compatibility contracts; the approved policy already determines the rule.
- Preserve every historical stop recorded in STATE.md: no restart of the 39/28-18 pair, spent capture-3, candidate-only capture-4, the retired APU route, the old Plan 62/63 receipt attempt, the interrupted campaign, the duplicate-run stop or the terminal v13/v0.1.21 records.
- A CI timing change lands only with same-source before/after evidence showing a safe saving while retaining every required job, test, acceptance gate and configured cap; otherwise the review records why no change is justified.
- No new dependency, CI lane, public API/ABI change, general PPU/OAM rewrite or broad optimization. The exact reviewed candidate runs the source-bound `cmake --workflow --preset ci` with the FULL AccuracyCoin campaign and package checks inside the 30-minute ceiling, then the normal required hosted candidate/main/release gates.

### Primary OAM address walk
- Implement the pinned `Misaligned OAM behavior` semantics exactly. A Y byte out of range applies `+4` then `& $FC`; a Y byte out of range while secondary OAM is full applies `+5` with no mask; the copied X byte is re-tested with the same scanline range test and, when out of range, applies `+1` then `& $FC` (or `+5` when secondary OAM is full). The current core already handles the ordinary Y-miss and full-OAM2 `+5` for `m` 0-2, but has no X re-test and mishandles the full-OAM2 `m == 3` carry.
- Keep the correction local to `src/ppu.c` and the existing evaluation state; do not replace the dot-driven evaluation/fetch structure.

### Secondary OAM counter and freeze
- Add a 5-bit secondary-OAM (OAM2) address counter and an "OAM2 overflowed" latch as internal PPU state. The counter advances four times per copied sprite during evaluation and four times per fetch slot at 8-dot offsets 0, 1, 2 and 7. Overflow past 31 wraps to 0 and sets the latch; while the latch is set, increments are inhibited so fetches and reads observe OAM2 index 0.
- Clear the latch and counter when rendering is enabled at dots 63, 255 and 339, and reset the fetch address at dot 257, matching the pinned test's documented clear points. Do not conflate the OAM2 overflow latch with the `$2002` sprite-overflow bit.
- A `$2004` read while rendering is active during dots 321-340 returns the secondary-OAM byte at the current OAM2 address; outside that window the existing primary-OAM read is unchanged.
- Model the documented empty-slot fallback for the first empty sprite slot: its Y is sprite 63's Y and its remaining bytes are `$FF`; later empty slots are four `$FF` bytes. The bounded Row 3 diagnostic below decides whether this fallback is needed in addition to the address model.

### Row 3 bounded diagnostic
- Before tuning `Misaligned OAM2 Address`, run one trace-only page-22 observation against the pinned ROM that records the dot-324 `$2004` value, OAM2 address, `secondary_oam[0..3]`, `eval_count`, `OAM[252]` and the last evaluation byte.
- If the probe shows the expected address-model value, keep the address model and continue. If it returns `$FF` with `eval_count == 0` and `OAM[252] == $5A`, add the documented first-empty-slot fallback. If the row still does not reach raw `$01`, stop tuning and record the observed mechanism; do not add a row-specific hack, move the pin or expand scope.

### Evidence and owned controls
- Extend `tests/ppu/test_sprites.c` for the primary address walk, add `tests/ppu/test_oam2.c` for the counter/latch/`$2004` window, and add `tests/core/test_state_oam.c` for in-flight save/load continuation.
- Provide `tests/ppu/oam_eval_model.h` as an owned correct/wrong model: each test asserts the production PPU matches the correct step and that the wrong step produces a different observable (address, overflow bit, sprite-0 hit or `$2004` byte). No ROM bytes are added. A one-off source-removal check is recorded in phase evidence, not CI.
- Record `33-OAM-EVIDENCE.md` with one table per behavior and separate hardware, AccuracyCoin-expectation and observed-core columns, including an explicit "no common cause claimed" line and the independent observables.
- Add the three target keys to the mutable candidate target list. Leave the historical scoreboard, report, activation and baseline digests untouched; disposition any other moved row in the existing candidate dispositions file.

### Qualification, CI timing and documentation
- Measure the exact candidate's local configure/build/test/package wall times, CTest per-test and label totals, campaign stage times, and the required hosted candidate/main/release job and critical-path timings. Default to no CI timing change; the local critical path is the required `retroarch-session` coverage and is not safely shortenable.
- Check `include/nesturbator.h` revision/format comments, `README.md`, `docs/provider-ntsc.md`, `docs/provider-ntsc.json`, `docs/nrom-gameplay.md` and stale current-identity lines in `docs/api.md` against the resulting identity. Correct concrete drift only; leave dated historical records and add no unsupported title, hardware or consumer claims. Move the companion identity pins (`tests/cmake/provider_profile.cmake`, `tests/runner/hashes.txt` and its state-format pin) with the identity.

### Decided autonomously
- [Correction surface] Q: 'Where should the OAM2 counter, latch and empty-slot fallback live?' → Selected: 'New internal `uint8_t` fields in the PPU struct, serialized in the existing ppu block; the `$2004` read path applies the window and fallback' — internal representation with no public contract, cheap to revise before implementation.
- [Test placement] Q: 'Extend existing sprite/state tests or add new files?' → Selected: 'Extend `tests/ppu/test_sprites.c`; add `tests/ppu/test_oam2.c` and `tests/core/test_state_oam.c`' — test-only layout, cheap to move.
- [Wrong-model controls] Q: 'How should each correction be shown to fail when removed?' → Selected: 'An owned correct/wrong step model with explicit expected-wrong assertions, no ROM bytes' — test-only, reversible.
- [Row 3 diagnostic] Q: 'How should the one uncertain readback mechanism be bounded?' → Selected: 'One trace-only page-22 observation before tuning, then the documented first-empty-slot fallback only if the probe requires it' — diagnostic-only with a clear stop, cheap to revise.
- [CI timing] Q: 'Should this phase land a CI timing change?' → Selected: 'Measure the exact candidate and change nothing unless same-source before/after evidence proves a safe saving with every gate retained' — the no-change default is reversible; any future change is separately evidenced.
- [Documentation scope] Q: 'Which documentation should move with the identity?' → Selected: 'Public-header revision/format comments, README, provider and NROM guides, stale `docs/api.md` identity text, and the companion test pins' — documentation-only, reversible.

### Claude's Discretion
- Exact helper boundaries, function and test names, counter representation and internal comment wording, provided the approved scope, evidence separation, compatibility policy and no-new-API/no-new-dependency constraints are preserved.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/ppu.c` `sprite_evaluate` already starts at OAMADDR, realigns an ordinary Y miss and models overflow; `sprite_access` runs the dot-driven fetch; `nesturbator__ppu_register_read` owns the `$2004` path.
- `src/internal.h` holds the serializable PPU struct; `src/state.c` serializes each field with explicit bounds and layout tripwires.
- `tests/ppu/test_sprites.c` and `tests/ppu/ppu_fixture.h` pin OAMADDR and PPU state at exact dots; `tests/cpu/dma_oam_duration_sweep.h` is the existing owned wrong-model pattern.
- `tests/accuracy/test_conformance.c` and `tests/cmake/accuracycoin_candidate*.cmake` already authenticate the historical baseline, require target keys and disposition non-target changes.

### Established Patterns
- The PPU advances one dot per step and keeps counters, latches and buffers as literal state; save/load serializes every field with bounds and cross-field checks.
- AccuracyCoin is fetched and authenticated at its pin; the historical scoreboard is read-only while a fresh candidate report is validated separately.
- Behavior revision and state format are separate identities; ABI 1 is retained for compatible header behavior changes.

### Integration Points
- The exact source baseline must be revalidated on live `main` before changing code: opening identity is ABI 1 / revision 16 / format 6 at v0.1.21 `846317f`.
- Candidate evidence must bind the exact source, unchanged fixture pin, complete campaign classification, focused controls, protected passes, package checks and real hosted CI runs.

</code_context>

<specifics>
## Specific Ideas

- Pinned assembly: `Misaligned OAM behavior` tests 1-7 at `AccuracyCoin.asm` lines 7431-7700; `Frozen OAM2 Increment` tests 1-4 at 13766-13925; `Misaligned OAM2 Address` tests 1-4 at 13928-14005. The local copy at `build/vblank-end-debug/AccuracyCoin.asm` was verified byte-identical to the pinned commit (SHA-256 `540b524187a97d71018bb94a1b7874e19d37894e5882861fe0c31adafe251a9f`).
- Current failures: `Misaligned OAM behavior` raw `0x16` fails Test 5 (X-byte re-test); `Frozen OAM2 Increment` raw `0x0a` fails Test 2 (frozen fetch from OAM2[0]); `Misaligned OAM2 Address` raw `0x0e` fails Test 3 (dots-321-340 readback).
- Row 3 trace: at the dot-324 read the test has `eval_count == 0`, `secondary_oam[0] == $FF`, `OAM[252] == $5A`; the expected `$5A` is the documented first-empty-slot fallback (sprite 63's Y), not a copied sprite. Test 4 then ties the read to the OAM2 address (`$18` → `$06`), so the read is address-based.
- AccuracyCoin's raw error byte is `(ErrorCode << 2) | 2`; `ErrorCode` starts at 1, so `0x16` = sub-check 5, `0x0a` = 2 and `0x0e` = 3.
- HWP.18's decap analysis documents the main and temporary OAM counters as source evidence; it is not a physical-hardware measurement. The pinned tests and owned fixtures supply the behavioural oracle.

</specifics>

<deferred>
## Deferred Ideas

- The remaining OAM rows (`Sprites On Scanline 0`, `Stale Sprite Shift Regs`, the `$2004` rows and `OAM Corruption`) stay separate scopes, as do the PPU rendering reads and CPU bus clusters.
- PAL/Dendy behavior, broader title compatibility, LibFuturo consumer acceptance, public API changes, new dependencies or CI lanes, and broad optimization remain outside this phase.
- If the bounded Row 3 attempt still cannot reach raw `$01` after the probe and documented fallback, record the observed mechanism and stop at the phase boundary; do not add a row-specific hack, move the pin or expand scope.
- The three presence-only general testing TODOs remain unchanged.

</deferred>

---

## Recovery discussion — Frozen OAM2 Increment (2026-12-09)

Plan 33-02's bounded page-22 diagnostic passed `Misaligned OAM2 Address` (raw 0x01) and confirmed the secondary-OAM counter/latch model, but `Frozen OAM2 Increment` still fails sub-check 2. The owned observation shows the frozen fetch is correct (latch set, `eval_count` 8, OAM2[0] Y/tile/attribute/X and planes); the remaining miss is the sprite-zero background pixel. The core applies a mid-line `$2001` rendering enable immediately, so the dot-256 background access and its vertical increment run and the test's planted background pixel no longer aligns with the frozen sprite pixel. A bounded experiment delaying only the mid-line render-enable by two dots made both rows pass (raw 0x01 each); it was not kept because it needs the documented effect delay and its classification.

### Decision R-33-01 — Model the documented `$2001` render-enable effect delay

Model the documented HWP.04 `$2001` rendering-change effect delay (about 3-4 dots after the write) for the render-enable transition in `src/ppu.c`, bounded to the rendering-active transition and the smallest integer-only representation. Add a focused correct/wrong control and check the named protected rows and determinism. This is necessary to satisfy the committed OAM-02 row and remains within the phase's approved outcome; it is not a general PPU rewrite. Plan 33-03 serializes any new state field and derives the format/revision; plan 33-04 classifies every resulting row/hash change. If a protected PASS or determinism gate regresses beyond the known serialized-state pins, stop and report. — **Reversibility:** costly — PPU timing and serialized state; the delay and any new field are re-pinned and classified by the state and campaign plans.

### Decision R-33-04 — Isolate test harnesses from the production allow file (2026-12-09)

The R-33-03 entries broke 11 required tests. The perf self-test defaulted to the production `tests/perf/allow.txt` and the phase20/21 hosted-evidence recomputation read the same file, so a real exception changed synthetic controls: the 2027-02-01 expiry was beyond the self-test's frozen `TODAY=2026-10-12`, and the 3.50% caps turned the +1.01% and +1.33% regression controls into `ALLOWED` where they must `FAIL`. The owner authorized the minimal isolation: add an empty `tests/perf/fixtures/allow-empty.txt` and point the self-test and the phase20/21 recomputation at it; the hosted perf job keeps reading the production file. No assertion, threshold, workload pin, hash or identity changes. — **Reversibility:** cheap — the fixture and the two paths can be reverted without touching production exceptions.

### Decision R-33-03 — Owner-approved temporary performance exception (2026-12-09)

Plan 33-06 halved the measured regression (+5.60-6.03% to +2.82-3.02%) but recorded a floor near 1.8%: the required three-dot `$2001` effect delay alone costs about 1.10% of the instruction budget and the remaining OAM2 counter, latch, fetch and X re-test work about 0.7%, so the +1% gate is unreachable without changing behavior. The owner chose the repository's existing reviewed exception mechanism rather than revising the criterion: three entries in `tests/perf/allow.txt` at 3.50%, each with an expiry inside the 60-day limit and a reason naming this phase. The entries are removed in a follow-up pull request after the phase pull request merges, so the +1% gate applies unchanged to all future work. No gate, workload pin, test, hash or identity changes. — **Reversibility:** cheap — the entries expire and are removed; the measured cost and rationale remain in `33-PERF-OPTIMIZATION.md`.

### Decision R-33-02 — Restore the +1% instruction gate with a bounded hot-path optimization

The hosted `perf` job on candidate head `9c5c0b9` measured a real +5.60% to +6.03% instructions/frame regression on the three measured ROMs, about +1.35M Ir/frame against a ~225k/frame budget, attributed to the new per-dot pending-mask, OAM2 clear/reset/increment and inlined sprite-evaluation work. The phase's success criterion requires the existing performance limit to stay intact, so the bounded correction is a behavior-preserving hot-path restructuring that reduces the added per-dot work below the gate. No allow-list entry, gate change, test removal, state/identity change or behavior change is authorized. Plan 33-06 performs one bounded optimization cycle with a recorded before/after measurement or a reported floor; plan 33-05 then runs a fresh hosted candidate on the new head. If the bounded optimization cannot meet the gate, stop and report rather than accepting the regression or revising the criterion. — **Reversibility:** costly — performance-sensitive core loop; every behavior test and the campaign digest must stay identical.

---

*Phase: 33-bounded-oam-evaluation-accuracy*
*Context gathered: 2026-12-09*
