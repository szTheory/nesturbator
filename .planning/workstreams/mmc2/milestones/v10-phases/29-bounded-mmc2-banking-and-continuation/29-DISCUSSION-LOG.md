# Phase 29: Bounded MMC2 banking and continuation - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in `29-CONTEXT.md` — this log preserves the alternatives considered.

**Date:** 2026-11-09
**Phase:** 29-Bounded MMC2 banking and continuation
**Areas discussed:** admitted cartridge profile, latch triggers/order, reset and state, verification/client parity, CI efficiency and product boundary

---

## Admitted cartridge profile

| Option | Description | Selected |
|--------|-------------|----------|
| Broad mapper 9 acceptance | Accept varied headers, sizes, RAM, and submapper values. | |
| One strict, documented profile | NES 2.0 mapper 9/submapper 0, 128 KiB PRG-ROM and CHR-ROM, no RAM/trainer/battery/four-screen; reject other metadata before replacing the active cartridge. | ✓ |
| Infer support from mapper number alone | Treat mapper 9 as sufficient evidence for every board variant. | |

**User's choice:** Autonomous mode selected the bounded recommendation.
**Notes:** Exact parser/header semantics remain a required research check. Any encoding that makes the no-RAM profile ambiguous should be narrowed, not guessed.

---

## Latch triggers and read order

| Option | Description | Selected |
|--------|-------------|----------|
| MMC2 full tile-row windows | FD0-FDF and FE0-FEF in both pattern-table halves, then switch for later reads. | ✓ |
| MMC4 narrower windows | FD8-FDF and FE8-FEF. | |
| Trigger only on a named tile boundary | Observe a selected address but omit the full range/boundary controls. | |

**User's choice:** Autonomous mode selected the MMC2 reference model with read-before-update behavior.
**Notes:** MMC4 page explicitly notes different MMC2 behavior in the low pattern table. The pinned MMC2 page returned 403; this choice carries medium/secondary confidence and cannot be represented as first-party hardware verification. Tests must use actual PPU reads, including applicable rendering and `$2007` traffic, and check both trigger and non-trigger boundaries.

---

## Reset and native state

| Option | Description | Selected |
|--------|-------------|----------|
| Treat an assumed latch value as confirmed chip power-on behavior | Use a value and describe it as hardware fact. | |
| Deterministic project policy | Initialize registers to zero and latches to FE; do not claim a verified power-on value. Follow existing reset and state-format policy. | ✓ |
| Exclude latches from save states | Rely on derived mappings and lose mutable selectors. | |

**User's choice:** Autonomous mode selected explicit emulator initialization policy plus complete serialized continuation.
**Notes:** Preserve all register/latch values, validate them, rebuild mappings after restore, compare against uninterrupted execution, and apply the existing format/behavior version policy if serialized state changes.

---

## Verification and client parity

| Option | Description | Selected |
|--------|-------------|----------|
| Generated owned fixture plus direct oracle | Literal PRG/CHR markers; state continuation; library/runner/libretro video and PCM checks. | ✓ |
| Cross-client hashes only | Compare clients without independent expected mapper behavior. | |
| Commercial game or manual playtesting | Use a commercial image/title as the primary oracle. | |

**User's choice:** Autonomous mode selected generated owned fixture, direct marker oracle, automated continuation, and all three client paths.
**Notes:** Ensure PCM is nonempty/nonzero; `--rom-parity` is frame-only. No human UAT is needed for this deterministic behavior when the automated checks provide the stated evidence.

---

## CI efficiency and product boundary

| Option | Description | Selected |
|--------|-------------|----------|
| Existing CMake/CTest lanes | Add short high-value checks to existing `dev-check` and normal CI lists; inspect timing evidence without weakening checks. | ✓ |
| New dependency or mapper-specific workflow lane | Add separate infrastructure for this single mapper. | |
| Treat MMC2 as a LibFuturo release gate | Claim this milestone unlocks the provider or consumer route. | |
| Keep v9 separate | Preserve the unresolved provider handoff and ownership; MMC2 does not satisfy its package/profile/scenario/CI/consumer gates. | ✓ |

**User's choice:** Autonomous mode selected existing infrastructure and retained the route boundary.
**Notes:** Required CI must pass. No candidate, profiling, performance measurement, campaign restart, or release-gate bypass is authorized here. Nesturbator owns package/profile/scenario evidence; LibFuturo owns installed-consumer, NES host, and gameplay acceptance. No Playstead acceptance is claimed.

---

## Folded TODO dispositions

- **Add reproducible owned property tests:** keep generated fixtures and sequences deterministic/replayable; no generic property helper unless it adds unique MMC2 defect detection beyond direct marker/state assertions and existing corruption/fuzz tests.
- **Make runner signal checks deterministic:** run the mapper fixture through the existing bounded headless runner path; leave signal timing and CTest scheduling changes outside mapper scope.

## the agent's Discretion

- Use existing code/test seams with the smallest owned implementation. If source evidence conflicts, hold implementation assertions until the conflict is resolved.
- Consider only safe, evidence-backed CI iteration improvements and keep all quality gates intact.

## Deferred Ideas

- Commercial-game compatibility, MMC4, broader board variants, a generic property-test framework, runner signal-test changes, and all separately gated performance work.

---

## Follow-up: CI gate recovery

**Date:** 2026-11-16

| Option | Description | Selected |
|--------|-------------|----------|
| Prepare one reviewed recovery attempt | Preserve AccuracyCoin's historical source/report identity, replace the receipt control's planning-path dependency with an owned fixture, add focused preflights, then request one new full-CI acceptance run through the exact revised plan. | ✓ |
| Keep the failed CI gate stopped without planning another attempt | Preserve the existing stop and leave Phase 29 incomplete. | |

**User's choice:** Prepare the bounded recovery plan within the existing Phase 29 plan set. The prior failed full-CI attempt remains stopped; no CI runs in this discussion.

**Notes:** The AccuracyCoin tests fail because current-source identity is compared to historical baseline identity; changing the stored baseline hash alone would relabel old evidence. The full CI campaign already emits its own current-source fingerprint, so the revised gate should validate that run identity while retaining the historical report comparison. The receipt failure is isolated to a synthetic control reading the deleted root Phase 28 artifact; the production selector does not require that file. Reviewers found no need for external research: repository CMake contracts and saved CI evidence resolve the issue. If the focused preflight or one new full-CI attempt fails, preserve the result and stop instead of entering another plan/review loop.
