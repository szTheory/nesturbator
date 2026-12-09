---
milestone: v13
milestone_name: Complete NTSC DMA accuracy
audited: "2026-12-09"
status: passed
score: 7/7 requirements
phases_audited: 1
phases_passed: 1
release: v0.1.21
---

# v13 Milestone Audit — Complete NTSC DMA accuracy

## Definition of done

Hosts using the current-mainline core receive the five selected NTSC DMA
behaviors with deterministic save/load, preserved existing accuracy, accurate
compatibility documentation, and qualification tied to the actual candidate.

## Phase verification

| Phase | Verification | Score | Status |
|---|---|---|---|
| 32 — Current-source NTSC DMA completion | [32-VERIFICATION.md](phases/32-current-source-ntsc-dma-completion/32-VERIFICATION.md) | 8/8 must-haves | passed |

The phase verifier confirmed the goal against code and live GitHub, not
summaries. It initially found one DOC-01 defect (README save-states line said
revision 17 instead of 16); the drift was corrected on main, and the verifier
independently confirmed the published archives never contained the stale line
(README is not installed in any component archive).

## Requirements coverage

Three-source cross-check (REQUIREMENTS.md traceability, VERIFICATION.md table,
SUMMARY frontmatter `requirements-completed`):

| Requirement | Phase | Status | Evidence |
|---|---|---|---|
| DMA-05 | 32 | Complete | Five DMA targets pass in the fresh campaign; real-scheduler oracles with pinned keys |
| DMA-06 | 32 | Complete | Each correction has an owned cycle-level oracle and a named wrong model |
| DMA-07 | 32 | Complete | 20/20 protected PASS keys; cross-platform hashes equal; +1% perf gate passed |
| DMA-08 | 32 | Complete | Serialized `dmc.silence`; mid-byte save/load continuation; ABI 1 / revision 16 / format 6; prior formats refused |
| TUNE-11 | 32 | Complete | Local and hosted job/step timings recorded; no timing change justified |
| DOC-01 | 32 | Complete | README/header/provider/gameplay guides agree with the identity; drift corrected |
| QUAL-01 | 32 | Complete | 702/702 local workflow with FULL campaign within 1800 s; hosted candidate/main/release checks pass; v0.1.21 verified |

**Coverage:** 7/7 requirements complete.

## Integration check

Verdict: **INTEGRATED** (no blockers).

- The C library, headless runner and libretro adapter all link the one shared
  core; no host-specific DMA duplication.
- Compatibility identity (ABI 1 / revision 16 / format 6) is consistent across
  the header, provider JSON/guides, libretro info, runner hashes and the
  receipt generator.
- The five DMA behaviors are wired through `src/bus.c`, `src/apu.c`,
  `src/internal.h` and `src/state.c`; save/load is reachable from the public API
  and both hosts, with a mid-byte continuation divergence control.

## Release

v0.1.21 published immutably at `846317f` with 18 archives, `SHA256SUMS` and
`provider-ntsc-release.json`; the receipt binds ABI 1 / revision 16 / format 6,
the DABG scenario, rights, and the exact candidate/main/release-PR/release CI
identities. Candidate PR #90 and release PR #91 passed required hosted checks;
six-platform hashes were byte-identical.

## Acknowledged tech debt (non-blocking)

1. `docs/coordination/milestone-context-2026-11-03.md` still states "behavior
   revision 17" for a then-current source. It is a dated historical note and is
   not installed in any component archive; no release artifact is inconsistent.
2. Hosts hardcode state-header offsets (`libretro/libretro.c` CRC/frame;
   `runner/main.c` frame/ticks) with no compile-time binding to the core
   layout. Correct for format 6 (header unchanged), but a future header-layout
   change would silently misread. Pre-existing; carry as debt.

## Verdict

**PASSED.** All seven v13 requirements are delivered and independently
verified; the release is published and its artifacts match the workflow
records. The two acknowledged items are non-functional and pre-existing.
