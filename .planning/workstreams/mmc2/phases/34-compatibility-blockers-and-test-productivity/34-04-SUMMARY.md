---
phase: 34-compatibility-blockers-and-test-productivity
plan: "04"
subsystem: rendering
tags: [mmc3, irq, ppu, split-scroll, shatterhand, rc-pro-am-ii, pal-timing, ctest]

requires:
  - phase: 33
    provides: "the v14 source baseline, bounded PPU accuracy work and the existing PPU tests"
  - phase: 34-01
    provides: "the cartridge compatibility fixes and the current build baseline"

provides:
  - "an owned ppu.irq_split guard for the MMC3 CPU-IRQ-to-$2005 rendered split"
  - "a dated host-presentation classification for the Shatterhand seam"
  - "a dated PAL-timing classification for the R.C. Pro-Am II artifacts"

affects: [34-05 behaviour revision cascade, 34-06 documentation support boundary, product roadmap PAL decision]

actuals:
  tokens: 4318
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - "synthetic MMC3 images whose reset code and IRQ handler live in the fixed last 8 KiB bank"
    - "hardware-timing-derived split rows paired with wrong-timing and no-enable controls"

key-files:
  created:
    - tests/ppu/test_irq_split.c
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-RENDER-EVIDENCE.md
  modified:
    - tests/CMakeLists.txt

key-decisions:
  - "Start the IRQ split fixture on the pre-render line so its prefetch fills the shifters; the $C000 latch then fires on line L-1 and the first new row is L+1."
  - "Shatterhand is host presentation: native frames show no fixed or drifting coherent split, while the host clip tears and the host profile had Adaptive VSync on."
  - "R.C. Pro-Am II is PAL timing: Mesen2 2.1.1 forced NTSC matches the Nesturbator HUD boundary, forced PAL moves it; the Model Shop was not reachable from reset."

requirements-completed: [RENDER-01, RENDER-02]

coverage:
  - id: D1
    description: "An owned MMC3 CPU-IRQ-to-$2005 rendered split guard with hardware-derived rows and a wrong-timing control"
    requirement: RENDER-01
    verification:
      - kind: unit
        ref: "tests/ppu/test_irq_split.c#test_irq_split, test_wrong_timing_control, test_no_irq_no_split (ppu.irq_split)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Shatterhand Stage 1 seam classified from native pixels as host presentation"
    requirement: RENDER-01
    verification:
      - kind: other
        ref: "34-RENDER-EVIDENCE.md#RENDER-01 automated field verify"
        status: pass
    human_judgment: false
  - id: D3
    description: "R.C. Pro-Am II race artifacts classified from a Mesen2 2.1.1 forced NTSC/PAL comparison as PAL timing"
    requirement: RENDER-02
    verification:
      - kind: other
        ref: "34-RENDER-EVIDENCE.md#RENDER-02 automated field verify"
        status: pass
    human_judgment: false
  - id: D4
    description: "The full local dev workflow still passes with the new guard registered"
    verification:
      - kind: integration
        ref: "cmake --workflow --preset dev: 704/704 passed"
        status: pass
    human_judgment: false

duration: 51 min
completed: 2026-12-10
status: complete
plan_head_before: 810018e1e76105f9d6d02cd7b2677b1adc4d43ff
plan_head_after: 7e8251d927417fe88276f3ca3ded7be2f8ecf4ce
---

# Phase 34 Plan 04: Rendered-split guard and render triage Summary

**An owned MMC3 IRQ-to-$2005 rendered-split guard, a host-presentation classification for the Shatterhand seam, and a PAL-timing classification for the R.C. Pro-Am II artifacts**

## Performance

- **Duration:** 51 min
- **Started:** 2026-12-10T22:34:11Z
- **Completed:** 2026-12-10T23:24:53Z
- **Tasks:** 3
- **Files modified:** 3

## Accomplishments

- `ppu.irq_split` drives a real NES 2.0 mapper 4 image through a real 6502 IRQ handler that writes `$2005` twice and acknowledges `$E000`, then asserts the rendered rows against an independent sampler. The reset code and handler live in the fixed last 8 KiB bank, and PPU memory is filled from C before the CPU runs.
- The expected first affected row comes from the counter latch plus the handler's cycle count: the pre-render line is the reload clock, the IRQ fires on line L-1, the handler's first `$2005` write lands after that line's dot-257 copy, and line L+1 is the first new row. With latch 100 the split is at row 101.
- The wrong-timing control raises the latch by one and requires the split at row 102; a no-enable control removes `$E001` and requires no split and no marker. A core that ignores the IRQ timing cannot pass.
- Shatterhand Stage 1 was captured natively over the moving scene and classified `host-presentation`: native frames show no fixed or drifting coherent multi-pixel split, while the host clip shows a moving horizontal discontinuity and the host profile had Adaptive VSync enabled.
- R.C. Pro-Am II was compared with Mesen2 2.1.1 headless captures forced to NTSC and PAL. The NTSC race grid matches the Nesturbator HUD boundary (about 19 black rows), while forced PAL moves the playfield boundary to about 9 rows and shifts the scene progression. The bounded classification is `pal-timing`, with no PAL path and no PPU fix claimed.

## Task Commits

Each task was committed atomically:

1. **Task 1: Render an MMC3 IRQ-driven $2005 split and prove the timing control fails** - `2f0acd1` (test)
2. **Task 2: Classify the Shatterhand Stage 1 seam from native pixels** - `e2ef0a2` (docs)
3. **Task 3: Compare R.C. Pro-Am II under forced PAL and forced NTSC** - `7e8251d` (docs)

**Plan metadata:** committed separately with this SUMMARY (docs)

## Files Created/Modified

- `tests/ppu/test_irq_split.c` - the synthetic MMC3 IRQ split fixture, independent sampler, wrong-timing and no-enable controls
- `tests/CMakeLists.txt` - registers `ppu.irq_split` beside `ppu.mmc3`
- `34-RENDER-EVIDENCE.md` - dated, sanitized `## RENDER-01` and `## RENDER-02` classifications

## Decisions Made

- The fixture starts on the pre-render line (as `ppu.split_scroll` does) so the shifters are prefetched before visible line 0; the counter's reload clock is then the pre-render line's dot-261 sprite fetch, and the split derivation is L-1 + handler timing.
- The sampler models PPUMASK `$18`: the left eight background pixels show the backdrop because bit 1 is clear.
- The Shatterhand and R.C. Pro-Am II classifications are evidence-backed bounded decisions, not PPU fix claims. The `ppu.irq_split` guard is the owned proof for the MMC3 split path.
- The R.C. Pro-Am II Model Shop was not reachable from reset inside the 60-second recipe bound, so the comparison used the race grid and the shop limitation is recorded in `follow_up`.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] The existing Shatterhand recipe only reached the title screen**
- **Found during:** Task 2 (native capture)
- **Issue:** `shatter-first-stage.json` pressed START at frame 960, before "PUSH START" appeared around frame 1470, so it never left the title/attract loop.
- **Fix:** Added a corrected bounded private recipe (`shatter-first-stage-34-04.json`) that waits for "PUSH START", confirms the initials, and moves the character through the first-stage scene.
- **Files modified:** private, git-ignored recipe only
- **Verification:** the captured frames reach gameplay at frame 1900 and show the moving scene across ten snapshots
- **Committed in:** `e2ef0a2` (the evidence commit; the recipe itself stays private)

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** The corrected private recipe only changes how the evidence was captured; no production or test scope changed.

## Issues Encountered

- The first `ppu.irq_split` run rendered the backdrop because the APU frame IRQ fired without the MMC3 enable; the reset code now writes `$4017 = $40` to inhibit it. The first visible line also lacked prefetched shifters, fixed by starting on the pre-render line.
- The sampler initially ignored PPUMASK's left-column mask; it now models the left eight backdrop pixels.
- Mesen2's headless switches were recovered from the bundle as `--testRunner [lua script] [rom file]`; the earlier guessed syntax launched the GUI, which was stopped. The user's Mesen settings were backed up, changed only for the forced-region runs, and restored byte-identically (matching sha256).
- The private scene-lab aborted once with "Expected one frame callback" during a long race probe; a direct core probe ran the same input schedule for 3600 frames without a jam, and the rerun completed. No core fault was indicated.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 05 owns the behaviour revision 17 to 18 cascade; this plan changed no production behaviour and no revision pin.
- Plan 06 owns the README, public-header and `.info` support-boundary prose. The R.C. Pro-Am II `pal-timing` follow-up belongs in the product roadmap, not in a PAL implementation here.
- No commercial ROM bytes, saves, captures, hashes or paths were committed; the private recipes and captures stay in the git-ignored workspace, and the tracked evidence is sanitized.

## Self-Check: PASSED

- `tests/ppu/test_irq_split.c`, `tests/CMakeLists.txt` and `34-RENDER-EVIDENCE.md` exist.
- Commits `2f0acd1`, `e2ef0a2` and `7e8251d` are ancestors of HEAD.
- `cmake --workflow --preset dev` passed 704/704 tests, including `ppu.irq_split`, `ppu.split_scroll` and `ppu.mmc3`.
