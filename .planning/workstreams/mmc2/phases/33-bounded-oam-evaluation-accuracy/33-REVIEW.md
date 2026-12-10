---
phase: 33-bounded-oam-evaluation-accuracy
reviewed: 2026-12-09T22:40:00Z
depth: standard
files_reviewed: 27
files_reviewed_list:
  - include/nesturbator.h
  - libretro/nesturbator_libretro.info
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
  - tests/perf/fixtures/allow-empty.txt
  - tests/ppu/oam_eval_model.h
  - tests/ppu/test_mmc3.c
  - tests/ppu/test_oam2.c
  - tests/ppu/test_registers.c
  - tests/ppu/test_sprites.c
  - tests/runner/hashes.txt
findings:
  critical: 0
  warning: 2
  info: 3
  total: 5
  necessity: 0
status: issues_found
---

# Phase 33: Code Review Report

**Reviewed:** 2026-12-09T22:40:00Z
**Depth:** standard
**Files Reviewed:** 27
**Status:** issues_found

## Summary

The phase adds a bounded, well-tested correction to sprite evaluation and the
`$2001` rendering-enable delay. The core logic is internally consistent with
the recorded AccuracyCoin/HWP evidence: the primary OAM walk, the five-bit
secondary-OAM counter/latch, the dots-321-340 `$2004` readback, and the
serialized in-flight fields (`oam2_addr`, `oam2_overflow`, `mask_pending`,
`mask_delay`) all match the owned correct/wrong models, and the state bounds
and cross-field rules reject hostile values. The identity updates (behaviour
revision 17, state format 7, ABI 1) are consistently propagated through the
header, docs, hashes and provider/phase pins; I independently re-ran the
`vector_api_policy` and `state_format_pin` checks and both pass. The
test-harness isolation change (empty allow fixture for self-tests and hosted
evidence recomputation) is correct and the `identical` perf self-test case
passes with it.

Two warnings concern the relocation of the `sprite_evaluate` dot-65 block.
Moving it below the rendering-enabled check was needed to preserve secondary
OAM across disabled lines, but it also moved the `$2002` sprite-overflow
status test ahead of the dot-65 reset and left `eval_target` unrefreshed on
disabled lines. Both are observable behavior changes beyond the plan's stated
scope, and neither is exercised by a test. Three info items cover a
serialization-order/comment mismatch, a trivially-passing test assertion, and
a one-dot countdown skip at the line wrap.

No security issues were found: every new index is bounded (OAM2 address 0-31,
`secondary_oam[32]`, `oam[252]`, eval walk 0-63), and hostile state values are
rejected before apply.

## Warnings

### WR-01: `$2002` sprite-overflow status test moved ahead of the dot-65 evaluation reset

**File:** `src/ppu.c:247-259`
**Issue:** The overflow-status block now runs before both the `(mask & 0x18) == 0`
early return and the `dot == 65` evaluation reset. Previously the dot-65 block
ran first and zeroed `eval_remaining`/`eval_count`, so the status test could
never fire at dot 65. Now, after a pre-render evaluation finds a ninth in-range
sprite (`eval_remaining == 3`, `eval_count == 8`), the test sets status bit 5 at
visible-line dot 65 — even when rendering is disabled at that dot (the reset is
skipped, so the stale pre-render values survive). This is a behavior change
outside the phase's documented set (the header/revision notes name the OAM walk,
the OAM2 counter/latch, the `$2004` window and the `$2001` delay, not this
timing), it contradicts the "exact observable behavior" claim in
`33-PERF-OPTIMIZATION.md`, and no test covers dot 65 after a pre-render overflow
(`test_diagonal_overflow_clears_on_prerender` only checks dot 0 and dot 133, so
it passes either way).
**Fix:** Keep the status test below the dot-65 reset, and clear the stale
countdown when rendering is off so a disabled dot 65 cannot latch the flag. For
example, split the dot-65 block so `eval_remaining` (and the status-relevant
state) is cleared unconditionally while `eval_count`, `secondary_oam` and the
OAM2 latch stay preserved, then run the status test. Add a cutpoint test that
reads `$2002` at line 0 dots 64/65/66 after a pre-render ninth sprite.

### WR-02: `eval_target` is not refreshed when rendering is disabled at dot 65

**File:** `src/ppu.c:259-277`
**Issue:** `eval_target` is assigned only inside the dot-65 block, which is now
below the rendering-enabled early return. If rendering is off at dot 65 of a
line, the assignment is skipped and `eval_target` keeps the value from the last
line whose dot-65 block ran. If evaluation was interrupted mid-walk
(`eval_n < 64`) and rendering is re-enabled later on a subsequent line inside
dots 65-256, `sprite_evaluate` resumes with the stale target, so
`sprite_in_range` compares the sprite Y against the wrong scanline (off by one
line, or more after several disabled lines). The old code refreshed
`eval_target` every line because the dot-65 block ran before the mask check.
The Frozen OAM2 tests disable rendering only after evaluation finishes
(`eval_n == 64`), so the resumption path is untested and the regression is
silent.
**Fix:** Refresh `eval_target` at dot 65 regardless of the mask, e.g. set it
before the `if ((mask & 0x18) == 0) return;` guard while keeping the rest of the
dot-65 block gated. If evaluation must not resume on a later line, also set
`eval_n = 64` when dot 65 is skipped, preserving `secondary_oam`, `eval_count`
and the OAM2 latch for the fetch phase. Add a test that disables rendering
mid-evaluation, re-enables on a later line, and asserts the sprites selected
for the current line.

## Info

### IN-01: `mask_delay`/`mask_pending` serialized in reverse of struct order

**File:** `src/state.c:402-406` (struct: `src/internal.h:195`)
**Issue:** `internal.h` declares `uint8_t mask_pending, mask_delay;`, but
`ppu_io` writes `mask_delay` first and `mask_pending` second. The format is
self-consistent (SIZE/WRITE/VALIDATE/APPLY all use the same list), so there is
no behavioral bug, but it contradicts the file's documented invariant that the
body fields are written "in struct order, no tags", and it weakens the
struct-tripwire convention for future field edits.
**Fix:** At the next state-format bump, serialize `mask_pending` before
`mask_delay` to match the declaration; in the meantime, update the `state.c`
header comment to state that this pair is intentionally grouped, or reorder the
struct declaration. (Reordering the serialized bytes now would require a format
8 bump, which is not warranted for a comment mismatch.)

### IN-02: Disabled-line OAM2 test assertion runs before the fetch it claims to check

**File:** `tests/ppu/test_oam2.c:331-333`
**Issue:** `test_disabled_line_preserves_oam2_and_latch` advances to line 0
dot 257 and then asserts `sprite_x[0] == secondary_oam[0]`. `sprite_x[0]` is
written by `sprite_access` at dot 264 (fetch offset 7), not at dot 257, so at
the asserted point both values are still zero from setup/pre-render and the
check passes without exercising the re-enabled frozen fetch.
**Fix:** Advance to at least dot 264 (or 272 for slot 1) before comparing, and
seed `secondary_oam[3]`/`secondary_oam[7]` with distinct values so the frozen
index-0 read is actually observed.

### IN-03: `$2001` effect-delay countdown skips the idle dot 0 at a line wrap

**File:** `src/ppu.c:650-654`, `src/ppu.c:689-695`
**Issue:** The countdown decrements once per processed dot, but the dot-341
wrap sets `dot = 0` and the next loop iteration increments to dot 1, so dot 0 is
never processed. A transition that crosses a scanline boundary therefore lands
one dot later in absolute time than a strict per-dot count (e.g. a write at dot
340 applies at dot 2 of the next line instead of dot 1). The delay is documented
as "about three to four dots", so this is within the model's tolerance, but it
is a real off-by-one for boundary writes.
**Fix:** Either document the dot-0 skip as intentional, or count the delay in
the dot-341 wrap path (`if (mask_delay != 0) { ... }` before setting
`dot = 0`) so the count is per real PPU dot.

---

_Reviewed: 2026-12-09T22:40:00Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
