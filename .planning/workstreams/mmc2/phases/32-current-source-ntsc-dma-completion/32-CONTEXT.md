# Phase 32: Current-source NTSC DMA completion - Context

**Gathered:** 2026-12-07
**Status:** Ready for planning

<domain>
## Phase Boundary

Complete RM-016's five selected NTSC DMA behaviors on the exact current-source
candidate, keep the existing DMA and cross-platform regressions passing, prove
deterministic continuation across affected in-flight save/load states, and
update compatibility-facing documentation. Qualify the same candidate through
the existing local and hosted gates, including a measured CI timing review.
This phase does not include OAM/sprite evaluation, PAL/Dendy, unrelated
AccuracyCoin rows, consumer acceptance, public API changes, or general CI
optimization.

</domain>

<decisions>
## Implementation Decisions

### Carried forward from approved requirements
- Keep the AccuracyCoin pin and campaign rules fixed. The exact v0.1.20 source
  run 47748491756 used clean source
  `939bfbed1c72586fa101959794b60039f31754e8` and scored 119 PASS / 27 FAIL
  across 146 rows. Its five target rows failed; `DMA + $4015 Read`,
  `Misaligned OAM DMA` and `INC $4014` passed.
- The owner approved a narrow candidate-acceptance addition inside the existing
  AccuracyCoin checks. Preserve the historical binding record, fixture bytes,
  scoreboard, report and provenance; separately validate a fresh report for
  the exact candidate and unchanged campaign input procedure. Require all five
  target rows and every protected PASS key to pass, complete row classification,
  and surface every non-target row change for disposition. Do not add a CI lane,
  dependency, or fixture bytes.
- Do not wholesale port PR #63 or inherit its state format 6 / behavior
  revision 14 results. Re-derive the behavior on current source and do not
  assert a common cause until evidence shows one.
- Retain ABI 1. Raise the behavior revision for changed emulated output.
  Raise the serialized-state format only if serialized bytes or their meaning
  change; refuse incompatible older states under the existing no-converter
  policy. This follows DMA-08 and does not select a version before the source
  and saved layout are revalidated.
- Preserve the protected AccuracyCoin input and its provenance. Use the
  repository's pinned, admitted fetch/test path and do not add protected ROM
  bytes to Git. Add owned wrong-model controls using non-ROM test data.
- Keep hardware behavior, AccuracyCoin's accepted outcomes, and observed core
  behavior as separate evidence. AccuracyCoin is MIT-licensed at pin
  `6bee919529289c555803b612b8c9e4f7eaaeeabb`, but its conformance result is not
  physical-hardware proof.
- Keep the existing public API, required jobs, tests, acceptance gates and
  configured limits; the approved candidate path extends the existing
  AccuracyCoin checks without weakening historical validation. Run the full local workflow with
  `NESTURBATOR_ACCURACYCOIN_FULL=ON`; the default local workflow does not run
  the full campaign. Change CI timing only if candidate-specific before/after
  measurements show a safe saving with every gate preserved.

### Decided autonomously
- Start at the current `src/bus.c` / `src/apu.c` cycle seams and existing
  owned C test harnesses; keep corrections local unless evidence shows the
  fault crosses those seams. This is cheap to revise before implementation
  and avoids assuming a shared root cause.
- Prefer focused cycle-level tests in `tests/core/test_apu.c` and
  `tests/cpu/test_bus.c` where they fit, with explicit wrong-model controls.
  Test placement and names are local, reversible choices.
- Treat the existing release timings as a comparison point, not a forecast;
  measure the actual required jobs for the candidate before proposing any CI
  change.

### The agent's discretion
- Exact internal helper boundaries and test names, provided they preserve the
  approved scope, evidence separation, compatibility policy, and no-new-API or
  no-new-dependency constraints.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/bus.c`: `bus_read_cycle`, `dmc_dma`, `oam_dma`, and the CPU bus read/write
  entry points already share the ordinary cycle path for DMA arbitration.
- `src/apu.c` and `src/internal.h`: DMC request scheduling and pending state
  (`dma_pending`, halt phase, load-waiting, enable delay) are already modeled.
- `src/state.c`: bus/DMC state is serialized explicitly with field bounds and
  layout assertions; any field/layout change must be derived from this code.
- `tests/core/test_apu.c` and `tests/cpu/test_bus.c`: current owned controls
  cover DMC fetch, enable delay, GET/PUT alignment, and retries after CPU writes.

### Established Patterns
- The CPU drives one bus access per cycle; timing is advanced in half-master
  ticks, and the PPU catches up at bus-cycle edges. DMA is handled inside the
  read path rather than by a public step API.
- AccuracyCoin is fetched at a pinned source revision and checked against the
  repository's integrity/provenance metadata; the protected input stays out
  of commits.
- Behavior revision and saved-state format are separate identities. Saved
  states have no converter, while ABI 1 remains stable for compatible header
  behavior changes.

### Integration Points
- The exact current source is `939bfbed1c72586fa101959794b60039f31754e8`;
  opening identity is behavior revision 10, state format 4, ABI 1. Revalidate
  the live source and saved-state layout before changing any code.
- Candidate evidence must bind the full source identity, unchanged fixture pin,
  every campaign row, focused controls, protected passes, package checks, and
  real hosted CI runs. The exact candidate must also pass save/load continuation
  and existing performance limits.

</code_context>

<specifics>
## Specific Ideas

The exact run's `accuracycoin-evidence-linux-x64-47748491756-1` artifact is
GitHub artifact `16029610994`, digest
`sha256:265ed011202821e17f8daf9cee931c9740ebd9d54af8aa2330355e83e404e1bb`.
Its `full/metadata.txt` records `source_dirty=0`, the exact source prefix,
119 PASS / 27 FAIL, 146 scored rows, fixture pin, and campaign report digest
`56ebd01adb97b3916fde36f8739602284d951a1fd00d84285bb4ef441fb463a3`.
The run's full commit identity supplies the matching source suffix. This is the
baseline, not acceptance for a changed candidate.

Read the hardware timing and evidence guidance in
`.planning/preparation/NES-HARDWARE-CPU-APU.md` §2.2 and §3; fixture result,
license, pin, and permitted-use guidance in
`.planning/preparation/CONFORMANCE.md` sections “AccuracyCoin in detail,” “ROMs
that can be committed or released,” and “Scoreboard design”; serialization/API
rules in `include/nesturbator.h` and `src/state.c`; and required CMake/CI/release
gates in `.planning/preparation/ENGINEERING.md` sections 2, 5, and 6. The approved boundary
and exact acceptance criteria are in
`.planning/workstreams/mmc2/REQUIREMENTS.md` and
`.planning/workstreams/mmc2/ROADMAP.md`.

The v12 Release timings are historical: Windows x64 was 571 seconds, macOS
x64 540 seconds, macOS session controls 457 seconds, and publish 108 seconds
(68 seconds archive verification, 14 seconds receipt generation). These jobs
were already parallel; prior review found no safe reduction. Re-measure the
candidate's required path.

</specifics>

<deferred>
## Deferred Ideas

- OAM/sprite evaluation, PAL/Dendy behavior, unrelated AccuracyCoin failures,
  broader game or hardware claims, and LibFuturo consumer acceptance remain
  separate scopes.
- The three pre-existing general testing TODOs were reviewed during milestone
  setup and did not match this phase; they remain unchanged.
- Do not restart terminal historical CI, campaign, profiling, recovery, or
  Nightly session-controls runs.

</deferred>

---

*Phase: 32-current-source-ntsc-dma-completion*
*Context gathered: 2026-12-07*

## Recovery discussion — AccuracyCoin qualification failure (2026-12-08)

The full local campaign (candidate `ac85db7`, 701/702 workflow tests green)
passed only **DMC DMA Bus Conflicts**. **DMA Landing on Write** (`0x26`),
**DMC DMA + OAM DMA** (`0x0a`), **Explicit DMA Abort** (`0x0a`) and **Implicit
DMA Abort** (`0x0a`) still fail. The acceptance route correctly refused the
candidate; the halted result and evidence are preserved.

AccuracyCoin's raw error byte is `(ErrorCode << 2) | 2`; `raw >> 2` is the
first failing sub-check. So `0x0a` = sub-check 2 and `0x26` = sub-check 9.
Three independent read-only reviews (write-landing/OAM, explicit/implicit
abort, core-delta) read the pinned MIT test assembly at
`6bee919529289c555803b612b8c9e4f7eaaeeabb` and the current core.

### Decision R-01 — Acceptance oracle is the pinned test's answer keys

The qualification oracle is the AccuracyCoin sub-test semantics and answer
keys at the pinned MIT commit, driven through the **real** DMC scheduler/timer
path. Unit tests that inject `counter`/`pulse_clock_phase` directly are
retained only as mechanism controls; they are never qualification oracles.
Every new oracle must reproduce the exact key through production code.
— **Reversibility:** reversible.

### Decision R-02 — Keep proven work; re-derive the rest

Keep: the 32-03 split register decode (proven by the Bus Conflicts pass), the
OAM-overlap structure and the DMC-get-steals-an-OAM-get rule, and the one-shot
abort concept. Re-derive: the APU output unit's silent-cycle/fresh-byte
visibility, the OAM arbiter's phase source, and the abort window and
write-suppression rules. 32-01's "DMA Landing is already correct" conclusion is
disproven by `0x26` and is superseded. — **Reversibility:** costly (core timing
and serialized state).

### Decision R-03 — Correction surface and independent oracle per behavior

- **DMA Landing on Write (`0x26`, sub-check 9):** the output unit skips silent
  8-bit cycles when the buffer is empty, shifting the reload boundary Test 9
  depends on. Restore continuous silent cycles and fresh-byte visibility in
  `src/apu.c` (~281-323); re-derive the write-retry in `src/bus.c` (~410-420).
  Oracle: Test 9's sequence — a one-write-delayed load takes the 4-cycle
  put-halt form, and the final `$4000` read is `0`.
- **DMC DMA + OAM DMA (`0x0a`, 32-entry key):** the arbiter uses a locally
  started `oam_get` alternation and `(ticks/24)&1`, not the global
  `apu_get_put_phase`; a half-cycle offset shifts all 32 durations. Drive
  source/destination slots from the global phase in `src/bus.c` `oam_dma`.
  Oracle: the pinned 32-byte key (`4,3,4,3,4,3,2,1,…`).
- **Explicit DMA Abort (`0x0a`, 16-entry key):** arm from the real next-halt
  boundary including GET/PUT phase; retain the offset-6 case; add the offset-7
  pre-arm (a normal 4-cycle PUT reload); suppress the abort only when the halt
  is delayed by a write (not on any write in the window). Oracle: the 16-entry
  key `4,4,4,4,4,4,3,4,1,1,0,0,0,0,0,0`.
- **Implicit DMA Abort (`0x0a`, sub-check 2):** restore `dmc_sample_ready`
  gating and continuous silent bit cycles; schedule from the real next output
  boundary. Oracle: the three 16-entry implicit keys (pre-1990), especially
  Loop3 offsets 8/9; accept both success codes `0x05`/`0x09`.

— **Reversibility:** costly.

### Decision R-04 — Use the old diagnostic branch as a stronger reference, not proof

Commit `a12a79a` (`src/apu.c`, `src/bus.c`, `tests/cpu/dma_abort_sweep.h`)
reproduced all 64 explicit/implicit key entries and retains the offset-7
pre-arm and `dmc_sample_ready`. Reuse it as a reference; re-verify every ported
behavior against the pinned key and the current source. Its ROM row was never
re-campaigned, so it is not proof. — **Reversibility:** reversible.

### Decision R-05 — Plan structure, bounds and preserved stops

Add new gap-closure plans that supersede the incorrect parts of 32-01/32-02;
do not rewrite the completed plan records. Preserve the halted 32-05 candidate
`ac85db7`, its evidence and every historical stop. No 32-06 until 32-05
requalifies. ABI stays 1; change state format only if serialized meaning
changes. Each correction plan runs its real-scheduler oracle; then 32-05 reruns
the full workflow and campaign under the existing 1800-second cap and finite
retry bound. — **Reversibility:** costly.

### the agent's Discretion — recovery

- Choose the smallest internal representation (silence counter, sample-ready
  flag) that matches the keys; keep integer-only and all state in the instance.
- Reuse `a12a79a` directly or re-derive; verify against the pinned keys either
  way.

### Deferred Ideas — recovery

None. Broader DMA/APU accuracy, PAL/Dendy, unrelated AccuracyCoin rows,
performance and consumer work remain outside this correction cycle.
