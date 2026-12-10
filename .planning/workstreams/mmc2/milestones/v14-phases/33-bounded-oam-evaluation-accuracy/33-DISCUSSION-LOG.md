# Phase 33: Bounded OAM evaluation accuracy - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-09
**Phase:** 33-bounded-oam-evaluation-accuracy
**Areas discussed:** Primary OAM address walk, secondary OAM counter and freeze, Row 3 readback diagnostic, evidence and controls, qualification/CI/documentation

---

## Primary OAM address walk

| Option | Description | Selected |
|--------|-------------|----------|
| Exact pinned semantics | Y miss `+4 & $FC`, full-OAM2 Y miss `+5`, X miss `+1 & $FC`, full-OAM2 X miss `+5`, including the `m == 3` carry | ✓ |
| Narrow X-only patch | Add only the X re-test needed for Test 5 without the full carry rules | |
| Leave to a later cluster | Defer the row | |

**User's choice:** Automatic (technical, reversible) — exact pinned semantics.
**Notes:** The current core already realigns an ordinary Y miss and models the full-OAM2 `+5` for `m` 0-2; it lacks the X re-test and mishandles `m == 3`. The exact rules come from the pinned assembly lines 7455-7493, 7557-7700.

---

## Secondary OAM counter and freeze

| Option | Description | Selected |
|--------|-------------|----------|
| Model the 5-bit counter and overflow latch | Counter advances 4 per copied sprite and 4 per fetch slot at offsets 0,1,2,7; wrap past 31 sets the latch; latch inhibits increments; clears at dots 63/255/339 when rendering is enabled | ✓ |
| Heuristic freeze only | Freeze fetch after a full OAM2 without modeling the counter or clear points | |
| Defer the two OAM2 rows | Keep them failing | |

**User's choice:** Automatic (technical, reversible) — model the counter and latch.
**Notes:** The pinned tests require the clear-point timing: `Frozen OAM2 Increment` Test 2 misses the dot-255 clear by disabling rendering at dot 242; `Misaligned OAM2 Address` Test 4 ties the readback to the address (`$18` → `$06`). A heuristic cannot satisfy both.

---

## Row 3 readback diagnostic

| Option | Description | Selected |
|--------|-------------|----------|
| One trace-only observation, then the documented fallback | Record the dot-324 value, OAM2 address, `secondary_oam[0..3]`, `eval_count`, `OAM[252]` and last evaluation byte; add the first-empty-slot fallback only if the probe requires it | ✓ |
| Implement the address model and rerun the full campaign | Skip the bounded probe | |
| Assume the copied-Y model | Return a stored `secondary_oam[0]` | |

**User's choice:** Automatic (technical, reversible) — bounded probe first.
**Notes:** The trace shows `eval_count == 0`, `secondary_oam[0] == $FF` and `OAM[252] == $5A`; the expected `$5A` is the documented first-empty-slot fallback, so returning a copied value would stay at raw `$0e`.

---

## Evidence and controls

| Option | Description | Selected |
|--------|-------------|----------|
| Owned correct/wrong model plus cycle-level tests | Extend `test_sprites.c`, add `test_oam2.c` and `test_state_oam.c`, and use an owned correct/wrong step model with no ROM bytes | ✓ |
| Rely on the campaign report alone | No owned controls | |
| Add protected fixture bytes | New ROM-based controls | |

**User's choice:** Automatic (technical, reversible) — owned correct/wrong model.
**Notes:** This matches the Phase 32 wrong-model pattern and keeps hardware, AccuracyCoin and core evidence separate.

---

## Qualification, CI and documentation

| Option | Description | Selected |
|--------|-------------|----------|
| Measure and change nothing without evidence | Record local and hosted timings; land a timing change only with same-source before/after proof and every gate retained | ✓ |
| Shorten the required session-control tests | Reduce the local critical path | |
| Add a new CI lane or cache | Change the workflow shape | |

**User's choice:** Automatic (technical, reversible) — measure, default no change.
**Notes:** The local critical path is required `retroarch-session` coverage (about 67% of the test stage); shortening it would drop required coverage.

---

## Decided autonomously

[auto] [Correction surface] — Q: "Where should the OAM2 counter, latch and empty-slot fallback live?" → Selected: "New internal uint8_t fields in the PPU struct, serialized in the existing ppu block; the $2004 read path applies the window and fallback" (reversible technical — decided autonomously: internal representation with no public contract, cheap to revise before implementation)
[auto] [Test placement] — Q: "Extend existing sprite/state tests or add new files?" → Selected: "Extend tests/ppu/test_sprites.c; add tests/ppu/test_oam2.c and tests/core/test_state_oam.c" (reversible technical — decided autonomously: test-only layout, cheap to move)
[auto] [Wrong-model controls] — Q: "How should each correction be shown to fail when removed?" → Selected: "An owned correct/wrong step model with explicit expected-wrong assertions, no ROM bytes" (reversible technical — decided autonomously: test-only, reversible)
[auto] [Row 3 diagnostic] — Q: "How should the one uncertain readback mechanism be bounded?" → Selected: "One trace-only page-22 observation before tuning, then the documented first-empty-slot fallback only if the probe requires it" (reversible technical — decided autonomously: diagnostic-only with a clear stop, cheap to revise)
[auto] [CI timing] — Q: "Should this phase land a CI timing change?" → Selected: "Measure the exact candidate and change nothing unless same-source before/after evidence proves a safe saving with every gate retained" (reversible technical — decided autonomously: the no-change default is reversible; any future change is separately evidenced)
[auto] [Documentation scope] — Q: "Which documentation should move with the identity?" → Selected: "Public-header revision/format comments, README, provider and NROM guides, stale docs/api.md identity text, and the companion test pins" (reversible technical — decided autonomously: documentation-only, reversible)

## Claude's Discretion

- Exact helper boundaries, function and test names, counter representation and internal comment wording.

## Deferred Ideas

- The remaining OAM rows, PPU rendering reads and CPU bus clusters stay separate scopes.
- PAL/Dendy, broader title compatibility, consumer acceptance, new dependencies or CI lanes and broad optimization stay out of scope.
- If the bounded Row 3 attempt cannot pass after the probe and fallback, record the mechanism and stop at the phase boundary; do not add a row-specific hack or move the pin.

---

*Phase: 33-bounded-oam-evaluation-accuracy*
*Discussion log: 2026-12-09*
