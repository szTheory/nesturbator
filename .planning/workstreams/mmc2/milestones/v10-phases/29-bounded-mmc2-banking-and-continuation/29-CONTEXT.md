# Phase 29: Bounded MMC2 banking and continuation - Context

**Gathered:** 2026-11-09
**Follow-up gathered:** 2026-11-16 — CI gate recovery after the Plan 29-03 full-CI stop
**Status:** Ready for planning

<domain>
## Phase Boundary

Implement one narrowly declared MMC2 (mapper 9) cartridge profile through the existing core library, headless runner, and libretro adapter. Prove PRG/CHR banking and mirroring with project-owned fixtures, preserve distinct MMC2 state through save/load continuation, compare video and audio across clients, and document the exact support boundary. This phase is independent of the blocked v9 LibFuturo provider-release route.

No Punch-Out!! or broad commercial-title compatibility claim, MMC4/mapper 10 support, LibFuturo consumer or Playstead acceptance, public ABI expansion, new dependency, performance candidate, profiling route, or new measurement is in scope. Phase 28 D-37/D-38 and the existing D-39 terminal stop remain unchanged.
</domain>

<decisions>
## Implementation Decisions

### Accepted image profile
- **D-01:** Keep the profile deliberately narrow: NES 2.0 mapper 9, submapper 0, 128 KiB PRG-ROM, 128 KiB CHR-ROM, no declared PRG/CHR RAM, no trainer, battery, or four-screen mode, with horizontal or vertical mirroring. Treat these as project allowlist limits, not a claim that every MMC2 board has these limits. The phase researcher must verify exact header interpretation before loader assertions; if the existing parser makes the proposed no-RAM profile ambiguous, narrow the accepted encoding instead of guessing.
- **D-02:** Implement the conventional register map: `$A000-$AFFF` selects the switchable 8 KiB PRG bank at `$8000-$9FFF`, with the final 24 KiB fixed; `$B000/$C000/$D000/$E000` select the four 4 KiB CHR banks for the FD/FE states of the two independent pattern-table latches; `$F000-$FFFF` bit 0 selects vertical (0) or horizontal (1) mirroring.

### PPU latch behavior and reset policy
- **D-03:** Use the MMC2 reference model's full 16-byte tile-row trigger ranges: `$0FD0-$0FDF` selects FD for latch 0, `$0FE0-$0FEF` selects FE for latch 0, `$1FD0-$1FDF` selects FD for latch 1, and `$1FE0-$1FEF` selects FE for latch 1. MMC4's narrower FD8/FE8 windows must not be copied into mapper 9. This is a bounded, cited reference profile, not hardware-measurement evidence.
- **D-04:** A real pattern-memory read returns the byte from the currently selected CHR bank, then updates the matching latch for later reads. Trigger only on actual PPU pattern reads, including CPU `$2007` pattern reads. Address setup, PPU writes, peeks, nametable reads, palette reads, and other non-pattern accesses must not alter a latch. Exercise both background/rendering traffic and `$2007` where the existing interface permits it.
- **D-05:** At cartridge load, initialize selectors deterministically to zero, both latches to FE, and the initial mirroring from the admitted header. Preserve the core's established reset semantics. Label this as project initialization policy; available sources do not establish MMC2 power-on latch values.

### State and verification
- **D-06:** Serialize every mutable MMC2 selector and latch value, validate state fields before use, rebuild derived mappings after restore, and follow the existing state-format/behavior-revision policy. The phase plan must check whether the serialized layout requires a state-format version change; do not add public ABI fields.
- **D-07:** Generate synthetic fixture bytes in test code or an ignored build/temp path. Use distinct PRG and CHR markers with literal expected values independent of the fixture generator. Include trigger bytes and following reads, all offsets in each accepted trigger range, adjacent/non-trigger controls, independent latch transitions, PRG bank/fixed-bank behavior, and mirroring. A hash shared by all three clients is supplementary evidence, not the direct behavior oracle.
- **D-08:** Prove continuation from deliberately distinct register/latch states by comparing restored continuation with uninterrupted execution and by checking marker reads that reveal omitted state or stale derived mappings. Compare video and PCM through the existing library, runner, and actual libretro host. PCM checks must prove nonempty, nonzero audio so parity cannot pass vacuously; frame-only `--rom-parity` is insufficient for the audio requirement.
- **D-09:** Put useful recurring checks in the existing CMake/CTest fast path and normal CI suite; do not add a workflow lane, third-party test dependency, or duplicate harness. Keep the mapper checks deterministic and short. At CI/release steps, inspect timing evidence for safe iteration/cost reductions while preserving every existing acceptance check. No timing optimization or performance measurement is authorized by this phase.
- **D-10:** Automated direct behavior, state-continuation, and client-parity checks are the acceptance evidence; do not require human UAT for this deterministic core behavior.

### Product and safety boundaries
- **D-11:** Keep the v9 package/profile/scenario handoff visible as Immediate product work with its release conditions and ownership: Nesturbator owns package, profile, scenario, and provider evidence; LibFuturo owns the relocated installed consumer, NES host, and gameplay acceptance. MMC2 work, Nightly success, or this milestone does not satisfy or unblock that gate, and no Playstead acceptance is implied.
- **D-12:** Do not reopen the retired APU-table attempt, spent capture-3, untouched/candidate-only capture-4, terminal D-39 attempt, or any performance-candidate/measurement route. A distinct performance route remains outside this phase and requires its own source-backed cost case and exact separate authorization.

### CI gate recovery
- **D-13:** Keep the recorded Plan 29-03 full-CI failure bound to `dce74670807cda51d813f0219df78816a08d6144` as immutable evidence. The old one-shot remains spent: do not retry it, mark Phase 29 complete, or treat the later `dev-check` as full acceptance. Prepare recovery within the existing Phase 29 plan set while preserving the original result.
- **D-14:** Preserve `tests/accuracy/baseline-metadata.txt` as historical AccuracyCoin provenance, including its 56-input identity and measured report digest. Do not rewrite that identity to the current 57-input tree or exclude the MMC2 source from current fingerprinting. The revised gate must distinguish the historical source identity from the current full-CI campaign metadata: validate the campaign's reported input fingerprint against the exact current source and retain the report-byte comparison against the historical baseline. The normal full CI already runs the campaign; no separate campaign invocation or evidence re-anchoring is selected.
- **D-15:** Replace the provider receipt control's dependency on the deleted root Phase 28 planning path with a stable, owned synthetic fixture. Preserve selector coverage for the two exact exclusions and nearby paths that must remain included. Do not restore the deleted file or couple the test to the relocated workstream artifact; no new dependency or CI lane is needed.
- **D-16:** After the gate fixes, run cheap focused gate controls before the long workflow: at minimum `accuracycoin.input_fingerprint` and `provider.receipt.controls`, plus any focused current-campaign identity control needed to check the revised binding without launching the campaign. Prove historical metadata remains unchanged, current-source identity is checked against current-run evidence, and the receipt fixture preserves exact exclusions and neighboring-path inclusion. Do not separately select `accuracycoin.activation` if its CTest fixture would also launch the full AccuracyCoin campaign. A revised, exact plan may then request one new `cmake --workflow --preset ci` acceptance run, including the configured campaign and package stage, within the existing 30-minute workflow bound and stricter configured caps. This discussion authorizes planning only; the exact reviewed plan must be invoked before execution.
- **D-17:** Keep recovery to one bounded planning and review pass. Put the fixes, preflight order, timeout/process cleanup, and the single new CI attempt into the revised existing plan set. If a preflight fails, diagnose and correct it within the reviewed scope before any full CI; if the same contract still fails, stop. If the new full workflow fails, preserve its evidence and stop; do not enter another automatic plan/review loop or attempt another full CI without a new owner-directed scope.

### Folded Todos
- **Add reproducible owned property tests:** apply the relevant principle that any generated fixture and state sequence must be deterministic and replayable. Do not add a generic property-test helper unless planning demonstrates unique MMC2 defect detection beyond direct marker, continuation, and existing corruption/fuzz coverage.
- **Make runner signal checks deterministic:** use deterministic, bounded headless runner invocations for mapper parity. Signal-to-exit and signal-test scheduling changes do not prove MMC2 behavior and must not expand this phase.

### the agent's Discretion
- Choose the smallest existing mapper/state/runner/libretro test seams that provide the required independent oracles. Keep generator code local and avoid a dependency.
- If the pinned source or established parser contradicts a proposed detail, record the conflict and resolve it before implementation assertions. Do not present uncertain community documentation as primary hardware evidence.
- Review CI timing and cost only for low-risk iteration improvements; preserve quality and the standing 30-minute full-workflow bound.
</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Scope and project state
- `.planning/workstreams/mmc2/ROADMAP.md` — phase goal, success criteria, source gate, implementation order, non-goals, and v9 separation.
- `.planning/workstreams/mmc2/REQUIREMENTS.md` — accepted mapper 9 requirements and explicit exclusions.
- `.planning/workstreams/mmc2/STATE.md` — current workstream status and preserved Phase 28 decisions/stops.
- `.planning/workstreams/mmc2/phases/29-bounded-mmc2-banking-and-continuation/29-03-PLAN.md`, `29-03-SUMMARY.md`, and `29-ACCEPTANCE.md` — the spent full-CI attempt, later focused results, and current acceptance gap.
- `.planning/PRODUCT-ROADMAP.md` — four horizons, RM-017 immediate provider gate, MMC2 promotion, and promotion triggers.
- `.planning/VERIFICATION-POLICY.md` — local, CI, shipping, and automated evidence requirements.
- `docs/coordination/milestone-context-2026-11-03.md` — current LibFuturo ownership, release gate, public evidence, and D-39 disposition.
- `AGENTS.md` — clean-room, code ownership, workflow, compatibility, verification, and release rules.

### Hardware, formats, and architecture
- `.planning/preparation/README.md` — reference index and source tiers.
- `.planning/preparation/NES-HARDWARE-PPU-CARTRIDGE.md` §2, §5, §6 and HWP.14-HWP.16 — MMC2/PPU behavior context, header-format rules, and pinned NESdev MMC2 revision 22483.
- `.planning/preparation/DECISIONS.md` — existing project decisions; check before changing state, mapper, or ABI policy.
- `.planning/preparation/ARCHITECTURE.md` — mapper operations, page mappings, state serialization, clients, and test conventions.
- `.planning/research/milestone-v10-mmc2/SUMMARY.md` — existing research, confidence limits, and remaining hardware/profile questions.
- `.planning/research/milestone-v10-mmc2/FEATURES.md` — bounded capability requirements and non-goals.
- `.planning/research/milestone-v10-mmc2/PITFALLS.md` — MMC2/MMC4 distinction, read ordering, fixture, and state failure modes.
- `.planning/research/milestone-v10-mmc2/ARCHITECTURE.md` and `.planning/research/milestone-v10-mmc2/STACK.md` — existing code seams and minimal dependency/test recommendations.
- The pinned [NESdev MMC2 page, revision 22483](https://www.nesdev.org/w/index.php?title=MMC2&oldid=22483) — intended curated hardware reference; direct fetch returned 403 during discussion, so downstream research must preserve source confidence and verify facts against accessible evidence before implementation.
- [NESdev MMC4](https://www.nesdev.org/wiki/MMC4) — comparator only; it explicitly distinguishes MMC2 low-table behavior and must not be used as a substitute.
- [NESdev mapper 165 notes](https://www.nesdev.org/wiki/INES_Mapper_165) and [MMC2 forum discussion](https://forums.nesdev.org/viewtopic.php?t=327) — secondary/corroborating evidence for PPU read triggers; not primary silicon documentation.

### Existing code and verification seams
- `src/mapper.h` — per-board CPU-write and PPU-read operations and serializable mapper state.
- `src/ppu.c` — common actual PPU pattern-read path, rendering fetches, and `$2007` accesses.
- `src/cartridge.c` and `src/state.c` — mapper admission, cartridge profile handling, state format, and restore flow.
- `tests/ines.h`, `tests/mapper_test.h`, and `tests/core/test_mapper_mmc3.c` — owned fixture and mapper assertions to adapt without duplicating abstractions.
- `tests/libretro/libretro_host.c` and `tests/CMakeLists.txt` — headless adapter and existing CTest integration.
- `CMakePresets.json` — fast `dev-check` explicit test list and filter, plus CI test configuration.

### CI gate recovery contracts
- `tests/accuracy/baseline-metadata.txt` — protected historical AccuracyCoin source identity and measured report digest; preserve its values.
- `tests/cmake/accuracycoin_input_fingerprint.cmake` and `tests/cmake/accuracycoin_input_fingerprint_controls.cmake` — current source fingerprint calculation and its control test.
- `tests/cmake/accuracycoin_campaign.cmake` and `tests/cmake/accuracycoin_activation.cmake` — current full-CI campaign metadata and activation/report checks.
- `tests/cmake/phase20_hosted_evidence.cmake` — existing precedent that validates a campaign's reported source fingerprint against the tested source tree.
- `tests/cmake/provider_receipt.cmake` — provider selector and its failing control fixture; the production selector enumerates tracked paths without reading the Phase 28 planning artifact.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- Mapper operations in `src/mapper.h` already expose CPU writes and actual PPU reads; `src/ppu.c` funnels pattern reads through `nesturbulator__ppu_read` for rendering and CPU `$2007` traffic.
- Mapper 1/4 implementations and `tests/core/test_mapper_mmc3.c` establish board-state, bank-map rebuild, CPU-write, and fixture patterns.
- Existing cartridge helpers construct owned iNES/NES 2.0 images. The preferred MMC2 fixture can be generated in memory and need not add ROM bytes to the repository.
- The headless libretro host captures PCM; the existing frame-only ROM parity path must be supplemented through existing audio capture/assertion seams.

### Established Patterns
- Mapper state stores register values; page pointers and mapping tables are derived and rebuilt after state restore.
- Direct expected marker bytes are the behavior oracle; hashes and cross-client parity supplement those assertions.
- CMake/CTest is the recurring verification path. CI already builds/tests across six platform jobs; existing `dev-check` uses explicit target and filter lists.
- Keep checks owned, deterministic, short, clean-room, and dependency-free; do not reduce required CI acceptance for speed.

### Failed CI gate mechanisms and recovery seam
- The recorded full CI ran on `dce7467` and passed 725/728 tests. The fingerprint and activation failures share a contract mismatch: the historical AccuracyCoin baseline pins 56 inputs while the current MMC2 tree has 57. The full campaign writes its own current input fingerprint; activation must validate that current-run identity while continuing to compare its report with the historical report.
- The receipt control fails because its synthetic selector test reads `.planning/phases/28-qualified-nes-gameplay-package/28-09-BASELINE.json`. The production selector uses tracked repository paths and does not need that planning file, so the test can own a stable synthetic path fixture without changing the v9 artifact or receipt gate.
- The focused CTest names are `accuracycoin.input_fingerprint` and `provider.receipt.controls`. `accuracycoin.activation` requires the full-campaign fixture, so selecting it alone is not a cheap preflight.

### Integration Points
- Add mapper 9 dispatch/profile admission and one local mapper module behind the existing core interface.
- Wire latch transitions at actual PPU pattern-read completion, preserving returned data before changing the selected window.
- Add direct behavior and native-state tests to existing mapper CTest paths, then compare the same fixture through library, runner, and libretro.
- Update README and public-header comments in the same change to describe the exact supported profile and state compatibility behavior.
</code_context>

<specifics>
## Specific Ideas

- Full MMC2 trigger ranges and read/update order are an adopted reference profile with medium/secondary evidence, not a hardware measurement. The phase research must resolve what the pinned source and accessible test/reference documents actually support before implementation assertions are frozen.
- The user prefers a smaller dependency tree; a small owned helper is acceptable only when existing code and direct assertions cannot cover the demonstrated need.
- Shift verification left as far as useful. Run recurring automation in CI when it catches future regressions often enough to justify its time; throwaway local verification is also useful when it resolves a specific question. Reserve human UAT for findings automation cannot observe.
- The user wants the Phase 29 recovery to move forward in one reviewed pass, with cheap independent checks before the long workflow and no repeated planning loop if the same gate findings return.
</specifics>

<deferred>
## Deferred Ideas

- Punch-Out!!, commercial titles, broad MMC2 compatibility, MMC4/mapper 10, and additional MMC2 board profiles.
- The separate v9 release/provider handoff and LibFuturo consumer/gameplay acceptance; it remains Immediate and independently blocked.
- Performance optimization, a new diagnostic/candidate, measurement, campaign restart, or relaxation of required CI.
- Generic property-test framework work and runner signal-test scheduling/latency refactoring beyond deterministic bounded mapper-client invocation.
</deferred>

---

*Phase: 29-bounded-mmc2-banking-and-continuation*
*Context gathered: 2026-11-09*
