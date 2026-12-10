# Project Retrospective

*A living document updated after each milestone. Lessons feed forward into future planning.*

## Milestone: v1 — NROM games with sound

**Shipped:** 2026-10-09
**Phases:** 6 (two inserted) | **Plans:** 44 | **Tasks:** 73 | **Releases:** v0.1.0 to v0.1.6

### What Was Built
- A C17 library, headless runner and libretro core that build, test, package and release on six platforms behind one required CI check.
- A 6502 that matches all 256 opcodes of the public 65x02 vectors on every bus cycle, with the full set run nightly.
- A bounded mapper-0 loader, a dot-timed PPU with sprites and OAM DMA, two controller ports, movie replay and an AccuracyCoin scoreboard read from emulated RAM.
- An integer APU and band-limited synthesiser whose transition and PCM hashes match on every platform, with libretro batch and single-sample audio paths.

### What Worked
- Shipping the release pipeline and the built-in test frame first, so every later phase ended in a published release by merging.
- Tracer plans (02-01, 02-02, 03-01) that pushed one thin slice through every layer before widening it.
- Byte-exact hash inventories compared across all six platforms. They turned determinism from a claim into a CI gate.
- Committed, licensed samples in CI with the full pinned suite fetched cold at night: fast feedback without giving up coverage.

### What Was Inefficient
- Two gap-closure phases (04.1 trainers, 04.2 single-sample audio) and a late Phase 3 plan (03-15 sprite overflow) came after the main phases were verified. One integrated playability check would have caught some of these sooner.
- Gap fixes landing after phase verification left all six verifications marked stale, forcing an override closeout.
- Events that only happen after a merge (the first scheduled nightly, release publication) needed an owner-authorized substitute until the real runs arrived.
- The local RetroArch tests stopped running on the owner's Mac partway through, leaving only the hosted job as screenshot evidence.

### Patterns Established
- Every machine-checkable rule becomes a CTest gate with a mutation self-test; owner input is reserved for consent and clean-room provenance.
- Gaps found late are closed with inserted decimal phases (`/gsd-phase --insert`), each with its own verification.
- Evidence from GitHub runs is tied to its exact commit and checked by command, never by reading a dashboard.

### Key Lessons
1. Prove a playability claim with one integrated host session (boot, input that changes play, scrolling, non-silent audio). Seam tests alone don't prove it. See SEED-261009-zs2.
2. Close verification gaps in one batch against the current revision, then re-verify. Never edit verdicts to move routing forward.
3. Diagnose a stalled guest at its first divergence with a bounded trace before adding cycles or device activity.
4. Record acceptance blockers apart from engineering dependencies, and keep independent work moving.

### Cost Observations
- Model mix: not tracked this milestone.
- Sessions: not tracked.
- Notable: the longest plan was 04-02 (122 min, APU frame counter, IRQ and DMC DMA). Most plans finished in 3 to 16 minutes.

---

## Milestone: v2 — Most of the library plays

**Shipped:** 2026-10-11
**Phases:** 6 | **Plans:** 41 | **Tasks:** 99 | **Releases:** v0.1.7 to v0.1.9, v0.1.10 pending in release PR #35

### What Was Built
- A tune-up: parallel CTest with a nightly flake job, an exact release-policy gate check, `policy.no-skip`, and a soft reset shared by the library and `retro_reset()`.
- One per-board mapper ops table, and a 2C02 fetch pipeline driven from `v` with A12 on the PPU bus.
- UxROM, CNROM, AxROM, MMC1 and MMC3 boards, with bus conflicts by submapper and the M2-filtered A12 scanline IRQ.
- Battery saves through a library span with a write generation, atomic runner writes and RetroArch `.srm`.
- One 95-key hash list on six platforms, libretro parity with the runner for every ROM in scope, and `runner.boot_to_play` with negative controls and mutants.

### What Worked
- Landing the mapper seam first as its own plan with every v1 hash unchanged, so the later PPU re-pin had a clean baseline.
- Building the boards from cheapest to hardest: by MMC3, the loader, seeds, Holy Mapperel reader and hash list were all in place.
- Seed lesson SEED-261009-zs2 paid off: the boot-to-play check found the PPUCTRL NMI edge bug (1086 NMIs in 10 frames), which no seam test had caught.
- The milestone audit before close-out turned review leftovers into small quick tasks (#38, #39) instead of a gap phase.

### What Was Inefficient
- Long hash tests were run again in full under asan, which pushed that job to about 15 minutes; it took two quick tasks (a timeout raise, then a short-run option) to fix.
- Quick tasks after the phases left all six verifications marked stale again, forcing a second override closeout.
- Review leftovers were spread across six disposition files; the audit had to gather them by hand.
- Phase 9 took 12 plans, mostly fuzz seeds split across waves for size.

### Patterns Established
- One key list (`tests/cmake/hash_keys.cmake`) that the writer, validator, fixtures and drift guard all read.
- Sanitizer lanes check the first frames, not full-length runs; full-length hashes stay on the build jobs.
- Nightly oracle lanes for suites that are fetched cold (blargg MMC3), with unsupported rows recorded rather than skipped.
- CI timeouts are set to twice a measured hosted run and cite it.

### Key Lessons
1. Measure a new test's cost under each preset, asan included, before merging it; asan multiplies run time.
2. A play check from boot catches bugs that unit-level tests miss; keep one per milestone.
3. Do post-audit fixes before the last phase verification, or accept that close-out will be an override.
4. Gather review leftovers into one place at each phase transition, not at the audit.

### Cost Observations
- Model mix: planning on opus, execution mostly on sonnet; not measured.
- Sessions: not tracked.
- Notable: two days for six phases and 41 plans; Phase 9 (12 plans) was the longest.

---

## Milestone: v3 — Save states and rewind

**Shipped:** 2026-10-13
**Phases:** 5 | **Plans:** 38 | **Releases:** none yet; v0.1.10 in release PR #35 is blocked by its `hygiene.format` check

### What Was Built
- One atomic-replace helper for battery saves, an MMC3 `.srm` round trip in RetroArch, and callers for every public function.
- A fixed-size, CRC-checked save state on all six boards from one visitor, validated in full before it is applied, with fork tests at every frame and six-platform state pins.
- libretro serialize, rewind and run-ahead under a `deterministic` claim tied to its tests, a RetroArch state e2e and a nightly state-loader fuzz target.
- A signal-safe runner stop and one exit-status table shared by `--help`, the code and the README.
- `--bench` frame-time percentiles and a per-PR Cachegrind instruction gate.

### What Worked
- One visitor for size, write, validate, apply and record: save and load never drifted, and the rejection sweep came almost free.
- Staging the `.info` claim (`serialized`, then `deterministic`) behind a configure-time guard kept every claim behind green evidence.
- Real-signal and real-Ctrl+Break tests found an EINTR abort in the state read that a simulated stop would have missed.
- Instruction counts, not wall time, made the perf gate deterministic; two zero-spread control runs justified arming it.

### What Was Inefficient
- Guessed CI timeouts cancelled the macOS Intel build on every Phase 13 head; it took three measured runs and a rule (`hygiene.timeout_comments`) to stop it.
- Release PR #35 has stayed open since v2 and was failing `hygiene.format` at the milestone close; the release path was not checked at each phase close.
- Plan summaries used `requirements:` or no key instead of `requirements-completed:`, so the audit cross-checked five requirements by hand.
- Phase 12 needed 10 plans; the fork and rejection matrices were split across waves for size.

### Patterns Established
- A save state's field list lives in one visitor; a board without a `state` op does not build.
- Every libretro `.info` capability maps to the CTests that prove it, enforced at configure time.
- Every `timeout-minutes` line carries the ID of the run it doubles.
- Process outcomes come from one X-macro table checked against the README.

### Key Lessons
1. Check that the release PR is green at every phase close; "each phase ends in a release" needs a test, not an assumption.
2. Formatting rules that align comments break on release-tool version bumps; keep machine-edited lines out of aligned blocks.
3. Use the `requirements-completed` key in every summary so the audit's three-source check stays automatic.
4. Measure timeouts before guessing them; a guessed limit fails healthy jobs.

### Cost Observations
- Model mix: planning and execution on opus; not measured in detail.
- Sessions: not tracked.
- Notable: three days for five phases and 38 plans; Phase 12 (10 plans) was the longest.

---

## Milestone: v4 — Measured NTSC accuracy and robustness

**Shipped:** 2026-10-24
**Phases:** 3 | **Plans:** 21 live (Phase 16 had 56 physical plan files) | **Releases:** v0.1.11 (Phase 16); Phases 17–18 ship through PR #55

### What Was Built
- RetroArch progression/state checks with an owned frame counter and one bounded verdict that rejects dropped, doubled and wrong-load sequences; confirmed network commands; exact fixture identity; truthful MMC3 metadata.
- A four-horizon PRODUCT-ROADMAP.md reconciled at both milestone boundaries.
- A complete AccuracyCoin inventory at `6bee919` and a 22-page bounded campaign: 101 pass, 42 fail, 2 not-run, 1 timeout out of 146 scored rows, with fresh PASS protection on every lane.
- An owned execution fuzz/replay target on all six board families, with lifecycle, loop and JAM controls and finite nightly sanitizer campaigns.

### What Worked
- Phases 17 and 18 ran four plans each, in order, with no loop; independent verification passed first time after review fixes.
- Separating "observed" from "passed" let the baseline be honest: a guest timeout is valid evidence, DRAW stays out of the denominator, and missing results never become passes.
- Generating programs from a 16-byte descriptor reached 24 core functions the loader corpora never touched, and a finite campaign found a real libretro state-load presentation bug.

### What Was Inefficient
- Phase 16 looped: 62 consecutive docs commits and 56 physical plans for 13 live ones. Each bookkeeping failure became a new plan that inherited every earlier control ([forensics](forensics/report-20261022-234424.md)). It took an explicit recovery to stop.
- Two Phase 16 debug sessions were left open and were only acknowledged at close.
- Phases 17 and 18 piled up as stacked draft PRs instead of merging at each phase close, so delivery lagged the milestone.

### Patterns Established
- Acceptance binds to product behaviour on the actual tested source, not to meta-evidence machinery.
- Protected scores come from one protected-main revision plus fresh, unique raw evidence per key.
- Fuzz and campaign budgets come from a measured hosted pilot, with separate fuzzer, replay, memory and outer-process limits; a clean campaign is reported as finite evidence.

### Key Lessons
1. When a tool or bookkeeping step fails, diagnose it and fix it inside the step; never turn it into a new prerequisite plan.
2. Merge each phase's PR when its CI is green, before starting the next phase; stacked drafts delay release and cloud the audit.
3. Measure first, then choose: the full baseline is what changed the next-milestone order from PAL to NTSC timing.

### Cost Observations
- Model mix: planning and execution on opus, with some sessions on Codex; not measured in detail.
- Sessions: not tracked.
- Notable: Phase 16 took ten of the twelve days; Phases 17 and 18 took about one day each.

---

## Milestone: v12 — Version-bound NTSC provider handoff

**Shipped:** 2026-12-07
**Phases:** 1 | **Plans:** 10 | **Tasks:** not tracked | **Release:** v0.1.20

### What Was Built
- Immutable v0.1.20 release with a provider receipt binding the exact source, release packages, NTSC profile, licensed DABG scenario, use/notice terms and successful required CI identities.
- Bounded MMC2 metadata, current provider/gameplay guidance and a licensed provider scenario in the released package.
- A documented downstream handoff. LibFuturo's separate Phase 12 package pin and player acceptance remain consumer-owned.

### What Worked
- The normal Release workflow generated and attached the receipt, and independent checks reconciled its asset records and archive checksums with the live immutable release.
- Hosted candidate, resulting-main, Release PR and release-source CI all passed. CI timing review showed the longest platform and session-control jobs already run in parallel.
- The owner accepted a clear closeout override for the one retained local-workflow provenance gap without rewriting the raw phase verifier or claiming a PR #79 local run.

### What Was Inefficient
- The local full-workflow records were bound to earlier candidates than the later receipt candidate. Record exact source identity in retained local evidence before the candidate advances, so the gap is visible before release closeout.
- No safe coverage-preserving CI cut was found; avoid spending time on speculative cache or concurrency changes when jobs already run in parallel.

### Patterns Established
- A publisher receipt should directly bind release/source and package hashes, provider configuration, scenario rights/notices, and real hosted CI run identities.
- Keep provider evidence separate from the consumer's installed package, host, gameplay and adoption acceptance.

### Key Lessons
1. Keep local and hosted run identities adjacent to the exact candidate they qualify; later hosted success cannot manufacture missing local provenance.
2. A closeout override can preserve the useful release result and the remaining evidence gap together; do not rewrite a verifier to make the milestone appear fully verified.
3. Refresh the downstream package URL and hash before execution; no source checkout or vendoring is needed when immutable release artifacts are available.

### Cost Observations
- Model mix: not tracked.
- Sessions: not tracked.
- Notable: required Release CI completed successfully; the longest platform and session-control jobs were 571s, 540s, 457s and 407s and were already parallel. No recurring CI change was justified.

## Milestone: v13 — Complete NTSC DMA accuracy

**Shipped:** 2026-12-09
**Phases:** 1 | **Plans:** 12 | **Tasks:** 24 | **Release:** v0.1.21

### What Was Built
- Corrected the five selected NTSC DMA behaviors on current mainline: DMA Landing on Write, DMC DMA + OAM DMA, DMC DMA Bus Conflicts, Explicit DMA Abort and Implicit DMA Abort, driven through the real CPU, bus and DMC scheduler.
- Deterministic save/load during in-flight DMA, with ABI 1, behavior revision 16 and state format 6; incompatible prior states remain refused under the no-converter policy.
- A separate exact-candidate acceptance path that authenticates immutable AccuracyCoin history and binds a fresh report to the exact source, pin and complete row inventory while preserving 20/20 protected PASS keys.
- Immutable v0.1.21 with 18 verified archives, `SHA256SUMS` and an attested provider receipt.

### What Worked
- The recovery discussion split the halted 32-05 failure into four independent gap-closure plans (32-07..32-10) with real-scheduler oracles; each pinned key reproduced through production code rather than injected state.
- Plan 32-12 requalified the exact corrected candidate in one full local workflow (702/702 in 365 s under the 1800 s cap) before the hosted release path.
- The milestone audit cross-checked REQUIREMENTS, VERIFICATION and SUMMARY frontmatter, then the verifier independently caught and corrected one DOC-01 README drift without a stale line reaching any archive.

### What Was Inefficient
- The original six-plan split halted at 32-05 with only one of five targets passing, forcing a five-plan correction cycle and a supersession record.
- Plan 32-10 briefly proposed an unjustified behavior-revision bump; 32-11 had to consolidate the identity and exclude it.

### Patterns Established
- Pin each DMA behavior with a real-scheduler duration key and an owned wrong-model control; injected-state fixtures alone do not qualify.
- Keep historical campaign evidence immutable and add a separate candidate-acceptance path bound to exact source and pin.
- Derive the compatibility identity from the output-changing corrections, not from every plan, and align every owned pin consumer in one step.

### Key Lessons
1. When a qualification plan fails at the target gate, preserve its halted evidence and re-derive the correction as independent owned plans rather than retrying the same candidate.
2. A real CPU/bus/DMC scheduler oracle rejects plausible but wrong timing models that a state-injected test would accept.
3. Keep release identity and documentation in lockstep; a single stale README revision number is a DOC-01 defect even when no archive contains it.

### Cost Observations
- Model mix: not tracked.
- Sessions: not tracked.
- Notable: the exact corrected candidate passed the full local workflow with the full campaign in 365 s; hosted candidate, resulting-main and release checks passed on the actual tested source. Two historical Phase 21 deferred items were acknowledged at close; 15 earlier acknowledgements remain carried forward.

## Milestone: v14 — Bounded OAM evaluation accuracy

**Shipped:** 2026-12-10 (v0.1.22)
**Phases:** 1 | **Plans:** 6

### What Was Built
- `Misaligned OAM behavior`, `Frozen OAM2 Increment` and `Misaligned OAM2 Address` pass at the unchanged AccuracyCoin pin, with 128 pass / 18 fail / 5 draw over the complete campaign.
- The corrected OAM address walk, OAM2 counter/latch and dots-321-340 `$2004` readback, plus the documented `$2001` three-dot effect delay.
- ABI 1 / behaviour revision 17 / state format 7, with four new serialized PPU fields and refusal of formats 0-6.
- Exact-candidate qualification and immutable v0.1.22 with 20 verified assets and a release-bound receipt.

### What Worked
- Owned correct/wrong-model controls and the pinned campaign located each row's mechanism.
- Serializing state early and deriving revision/format atomically kept save/load and identity coherent.
- The hosted perf gate exposed a real regression; a bounded optimization halved it and honestly reported the floor.

### What Was Inefficient
- The perf recovery and the allow-list/test-harness interaction cost an extra plan, a failed release attempt and two owner decisions.
- The audit found that the release-verification script bound the main stage to the release-source run, so that check was vacuous until corrected.
- Local unpushed branches and a private archive block the pre-push hygiene hook, requiring a scoped exception for the docs push.

### Patterns Established
- Reviewed, expiring allow-list entries for a measured accuracy cost, removed in a follow-up PR.
- Harness isolation: tests read an empty fixture allow file, never mutable production exceptions.
- A recorded per-finding disposition ledger alongside the code review.

### Key Lessons
- A performance gate is only as good as its self-proof; add a seeded regression and per-ROM work pins.
- Do not let test harnesses read mutable production configuration.
- Verify each release stage against its own source SHA; a shared expected SHA can make a check vacuous.

### Cost Observations
- Plans: 6, including one recovery plan (33-06) and two owner decisions (R-33-03, R-33-04).
- Hosted runs: candidate, resulting main, cleanup PR, release PR and release source; all required jobs green.
- The full campaign plus local workflow stayed within the 30-minute cap (about 400 s).

## Cross-Milestone Trends

### Process Evolution

| Milestone | Sessions | Phases | Key Change |
|-----------|----------|--------|------------|
| v1 | — | 6 | Automation-first verification; zero manual UAT for product behaviour |
| v2 | — | 6 | Milestone audit before close-out; post-audit quick tasks; per-preset CI cost |
| v3 | — | 5 | Measured timeouts with run IDs; claims tied to tests at configure time; per-PR perf gate |
| v4 | — | 3 | Rolling product roadmap at both boundaries; loop recovery that binds acceptance to product behaviour |
| v12 | — | 1 | Release-bound provider receipt; exact CI identities; explicit evidence override preserves local provenance gap |
| v13 | — | 1 | Real-scheduler DMA oracles; separate candidate-acceptance path; identity derived from output-changing corrections |
| v14 | — | 1 | Reviewed expiring perf exception removed after merge; harnesses isolated from production allow state; per-finding review disposition ledger |

### Cumulative Quality

| Milestone | Tests | Coverage | Zero-Dep Additions |
|-----------|-------|----------|-------------------|
| v1 | 357 CTest tests in `ci` | not measured | all (only `libretro.h` vendored) |
| v2 | 481 CTest tests in `ci` | not measured | all (only `libretro.h` vendored) |
| v3 | 633 CTest tests in `ci` | not measured | all (only `libretro.h` vendored) |
| v4 | 669 CTest tests in `ci` | 24 core functions beyond loader corpora (execution fuzz) | all (only `libretro.h` vendored) |
| v12 | 702 CTest tests passed on retained earlier source-bound candidates; exact release CI passed | 5/6 requirements complete; 6/7 verification truths | all (only `libretro.h` vendored) |
| v13 | 702 CTest tests in the full local workflow with the full campaign (365 s); exact candidate/main/release CI passed | 7/7 requirements; 8/8 verification truths | all (only `libretro.h` vendored) |
| v14 | 704 CTest tests in the full local workflow with the full campaign (395-421 s); exact candidate/main/release CI passed | 9/9 requirements; 19/19 verification truths (one approved perf override) | all (only `libretro.h` vendored) |

### Top Lessons (Verified Across Milestones)

1. Prove behaviour with one integrated check against the real host or process; every milestone found real bugs this way (v1 gap phases, v2 NMI edge, v3 EINTR in the state read).
2. Fixes landing after phase verification make the close an override; plan for it or re-verify in one batch (v3 and v4 both closed as overrides for this reason).
3. Every limit or claim needs its measurement or test beside it (timeouts with run IDs, `.info` levels with CTests, exit statuses with the README).
4. Keep process overhead proportional: evidence machinery that grows its own prerequisites stalls delivery (v4 Phase 16).
