---
milestone: v14
milestone_name: Bounded OAM evaluation accuracy
audited: "2026-12-10"
status: passed
score: 9/9 requirements
phases_audited: 1
phases_passed: 1
release: v0.1.22
---

# v14 Milestone Audit — Bounded OAM evaluation accuracy

## Definition of done

Hosts and players get console-accurate OAM evaluation: `Misaligned OAM behavior`,
`Frozen OAM2 Increment` and `Misaligned OAM2 Address` pass at the unchanged
AccuracyCoin pin without losing any protected PASS, changing ABI 1, or weakening
determinism, save/load or the release qualification path. The bounded
CI/documentation review lands only evidence-backed safe changes, and the exact
candidate is qualified and released.

## Phase verification

| Phase | Verification | Score | Status |
|---|---|---|---|
| 33 — Bounded OAM evaluation accuracy | [33-VERIFICATION.md](phases/33-bounded-oam-evaluation-accuracy/33-VERIFICATION.md) | 19/19 must-haves | passed (one recorded override) |

The verifier checked the repository and live GitHub rather than summary claims.
It independently re-ran the two affected AccuracyCoin pages, recomputed the
campaign classification, inspected the corrected PPU/state code and focused
controls, and re-verified the tag, 20 assets, `SHA256SUMS`, attestation and
receipt identities.

## Requirements coverage

| Requirement | Status | Evidence |
|---|---|---|
| OAM-01 | satisfied | Complete campaign report SHA-256 `f690adba…`: 128 pass / 18 fail / 5 draw over 151 rows (146 scored + 5 DRAW), 22/22 pages; `Misaligned OAM behavior` passes. |
| OAM-02 | satisfied | `Frozen OAM2 Increment` passes; the primary and temporary counter/latch model is recorded separately in `33-OAM-EVIDENCE.md` and exercised by `tests/ppu/test_oam2.c`. |
| OAM-03 | satisfied | `Misaligned OAM2 Address` passes; the dots-321-340 `$2004` readback and first-empty-slot fallback are recorded and tested. |
| OAM-04 | satisfied | Source-backed HWP.18 evidence, AccuracyCoin expectations and observed behavior are separate; correct/wrong-model controls live in `tests/ppu/oam_eval_model.h`, `test_sprites.c` and `test_oam2.c`. |
| OAM-05 | satisfied (override) | All 22 protected-union keys pass; six-platform `hash-equality` green; the 19 re-pinned state rows are the explained format-7 consequence. The performance clause passes under the owner-approved R-33-03 3.50% entries; see the accepted deviation below. |
| OAM-06 | satisfied | Four new PPU fields serialize with bounds and cross-field checks; eight save/load cutpoints pass; formats 0-6 and future 8 are refused; ABI 1, revision 17, format 7. |
| TUNE-12 | satisfied | `33-CI-TIMINGS.md` records the candidate, resulting-main and release critical paths; no workflow change landed in the merge. |
| DOC-02 | satisfied | README, header, `docs/api.md` and provider documents agree on ABI 1 / revision 17 / format 7. One dated coordination snapshot is refreshed in this change. |
| QUAL-02 | satisfied | Candidate `48458792916` (head `c74e161`, tested merge `e59a2a42`), main `48460667430` (head `1a9d7079`), release PR `48460713250` and release source `48465471315` all passed their required jobs; immutable `v0.1.22` at `bc93e10` has 20 verified assets and an attested receipt. |

## Cross-phase integration

The integration checker verified 9/9 requirement paths and 5/5 end-to-end flows
with zero blockers, zero orphaned exports and zero missing connections:

1. Corrected OAM behavior in `src/ppu.c`/`src/internal.h` is exercised by the
   focused PPU tests and the campaign.
2. The same fields serialize through `src/state.c` with bounds and cross-field
   checks; older formats are refused; the runner and libretro adapter use the
   public API.
3. The runner, libretro adapter and library all link the corrected core.
4. The campaign path from `--accuracycoin-observe` through the report,
   metadata, activation gate and ctest binding is intact.
5. The release evidence binds the same shipped tree (`b487a78e`) across the
   candidate, tested merge and shipped merge.

## Accepted deviation

**OAM-05 performance clause (Decision R-33-03, 2026-12-09).** The corrected
behavior costs +2.81% / +3.02% / +3.01% instructions per frame, above the +1%
gate. The owner approved three reviewed, expiring `tests/perf/allow.txt` entries
at 3.50%; the hosted `perf` job reported `ALLOWED` for all three ROMs. The
entries were removed in PR #96 (merged `7f68c8e`), so the +1% gate applies to
future work. This is the milestone's one accepted deviation; it is recorded in
`33-VERIFICATION.md` and `33-PERF-OPTIMIZATION.md`.

## Tech debt

- **Sprite-overflow status timing triage (code review WR-01/WR-02).** Phase 33
  moved the `$2002` sprite-overflow status test ahead of the dot-65 evaluation
  reset and moved the reset below the rendering-enabled return. A focused
  executable confirmed that the simple "disable rendering after an overflow"
  case does not produce a new set: the flag is already set on the prior line and
  persists, as expected. The remaining paths — a stale countdown carried out of
  pre-render, and a mid-line re-enable resuming with `eval_target`/`eval_n` from
  before the disabled dot 65 — need a hardware-backed dot-64/65/66 `$2002` oracle
  before any source change. Recorded as a bounded triage candidate, not a
  confirmed regression; the campaign digest and 704 tests did not exercise it.
- `tests/cmake/accuracycoin_candidate.cmake:1163` still prints "five targets"
  although the gate validates eight; the check is correct and the message is
  cosmetic.
- `docs/coordination/milestone-context-2026-11-03.md` is a dated v8 snapshot;
  this change adds a current-state note without rewriting the history.
- The plan's release-verification script compared every non-release-PR stage to
  `release_sha`, so its main entry could bind the release-source run twice.
  The scratch ledger was corrected to the real main run and a corrected check
  re-verified all three stages and all 20 assets; `33-RELEASE.md` records the
  defect. Future release checks should compare each stage to its own source SHA.
- Repository hygiene remains: many merged local branches and a large ignored
  `build/` tree; both are non-blocking and recorded for the next closeout.

## Nyquist

Skipped: no active `validate-phase` step hook is configured for this workstream.

## Release identity

`v0.1.22` → `bc93e10`, published 2026-12-10, immutable, 20 assets (18 archives,
`SHA256SUMS`, `provider-ntsc-release.json`). `SHA256SUMS` is
`e46dd346174ef44d03c783b156a0bbba630007081f8327a011f937cd908c2316`; the receipt
digest is `fd999f5d9ab71a38eb2363f511e5ba61797a41e82bc26608724f605dae14b0bd`
and binds ABI 1 / revision 17 / format 7 with the candidate, main, release-PR
and release-source runs.

## Conclusion

v14 passes: 9/9 requirements are satisfied with one owner-approved performance
override, the single phase passed 19/19 must-haves, and integration is complete.
The advisory code review found no critical issue; its two warnings are recorded
as a bounded hardware-triage candidate for the next milestone rather than a
confirmed regression. Proceed to milestone closeout.
