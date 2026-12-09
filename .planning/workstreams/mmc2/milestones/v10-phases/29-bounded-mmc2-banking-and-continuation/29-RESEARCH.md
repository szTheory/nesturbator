# Phase 29: Bounded MMC2 banking and continuation - Research

**Researched:** 2026-11-09  
**Domain:** NES mapper 9 / MMC2, cartridge profile admission, PPU read hooks, native state, and client parity  
**Confidence:** MEDIUM overall; HIGH for local integration seams, LOW for unverified latch details

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions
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

### Folded Todos
- **Add reproducible owned property tests:** apply the relevant principle that any generated fixture and state sequence must be deterministic and replayable. Do not add a generic property-test helper unless planning demonstrates unique MMC2 defect detection beyond direct marker, continuation, and existing corruption/fuzz coverage.
- **Make runner signal checks deterministic:** use deterministic, bounded headless runner invocations for mapper parity. Signal-to-exit and signal-test scheduling changes do not prove MMC2 behavior and must not expand this phase.

### the agent's Discretion
- Choose the smallest existing mapper/state/runner/libretro test seams that provide the required independent oracles. Keep generator code local and avoid a dependency.
- If the pinned source or established parser contradicts a proposed detail, record the conflict and resolve it before implementation assertions. Do not present uncertain community documentation as primary hardware evidence.
- Review CI timing and cost only for low-risk iteration improvements; preserve quality and the standing 30-minute full-workflow bound.

### Deferred Ideas (OUT OF SCOPE)
- Punch-Out!!, commercial titles, broad MMC2 compatibility, MMC4/mapper 10, and additional MMC2 board profiles.
- The separate v9 release/provider handoff and LibFuturo consumer/gameplay acceptance; it remains Immediate and independently blocked.
- Performance optimization, a new diagnostic/candidate, measurement, campaign restart, or relaxation of required CI.
- Generic property-test framework work and runner signal-test scheduling/latency refactoring beyond deterministic bounded mapper-client invocation.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| MMC2-01 | Accept the declared mapper 9 profile and reject unsupported variants without changing the active cartridge. | Header parser findings below identify missing NES 2.0 and trainer inputs to the board validator; reject before allocation/replace. |
| MMC2-02 | Verify PRG selection, fixed region, and mirroring with owned markers. | Add a mapper module using the existing 1 KiB page maps; direct literal bank markers are the independent oracle. |
| MMC2-03 | Drive two CHR latches from actual PPU pattern reads in the verified ranges/order. | Common `nesturbator__ppu_read` sees render and `$2007` reads; exact trigger semantics remain a source gate. |
| MMC2-04 | Preserve registers/latches, rebuild maps, and continue deterministically; reject incompatible state formats. | Existing mapper state visitor validates/applies board fields and `nesturbator__mapper_load` rebuilds derived pages. Serialized-byte policy requires a format bump. |
| MMC2-05 | Match video and audio across library, runner, and libretro, including continuation. | Existing runner PCM hash and libretro host audio callbacks can be reused; add non-vacuous PCM comparison, not frame-only parity. |
| MMC2-06 | Document exact supported profile and state compatibility without broad game claims. | Update README and public-header cartridge/state comments together; make no Punch-Out!! or general MMC2 claim. |
</phase_requirements>

## Summary

Keep the implementation to one mapper-9 allowlist entry, one mapper module, the existing shared PPU read seam, the existing state visitor, and the current CTest/client harnesses. No external package is needed. The locked NES 2.0 profile is a project allowlist, not a statement about every PxROM/MMC2 cartridge.

The pinned NESdev MMC2 revision 22483 could not be retrieved in this session (direct fetch returned 403). No first-party Nintendo register/timing specification was found in the sources consulted. The local reference index records MMC2's tile-triggered CHR switching, while the NESdev MMC4 page identifies its own narrower `$FD8-$FDF` / `$FE8-$FEF` windows and says MMC2 differs on the low table. Treat D-02 through D-04—especially the full 16-byte ranges and read-before-update order—as the **adopted bounded T2/secondary-reference profile**, not as hardware-verified behavior or a silicon measurement. The existing v10 `PITFALLS.md` contains contradictory MMC2 trigger prose; do not use it as primary evidence. Before implementation assertions are frozen, perform the final source/parser check: recheck the pinned reference if accessible, verify NES 2.0/submapper/ROM-size/RAM/trainer fields against `src/cartridge.c`, and record any remaining gap. If the pinned page remains unavailable, preserve the adopted D-03 profile and its uncertainty explicitly rather than silently substituting MMC4 behavior or presenting it as primary evidence.

**Primary recommendation:** Make the source/parser check an explicit predecessor to implementation assertions. Retain the full-range, read-before-update semantics as the cited bounded T2 profile unless the pinned source check changes the evidence; do not call it hardware-verified. Enforce the profile's NES 2.0-only and no-trainer requirements in the loader. Then test literal bank markers, actual PPU and `$2007` reads, state continuation, and non-empty/non-zero PCM through all three clients in existing CTest/CI paths.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Cartridge profile, mapper register decode, bank maps | API / Backend | — | The core library owns mapper behavior and transactional load validation. |
| CHR latch triggers | API / Backend | Browser / Client (PPU) | The mapper owns selection; the common PPU read operation reports actual external pattern reads. |
| Native state and continuation | API / Backend | — | State serialization and derived page reconstruction already live in the core. |
| Runner A/V evidence | Browser / Client (CLI) | API / Backend | The runner exercises the public core and emits PCM/frame evidence from the same generated image. |
| Libretro parity | Browser / Client (adapter/host) | API / Backend | The adapter calls the same core; the existing headless host captures actual video and audio callbacks. |

## Standard Stack

### Core

| Library/tool | Version | Purpose | Why standard |
|--------------|---------|---------|--------------|
| Project C core | Existing | Own MMC2 implementation for library, runner, and libretro | Required by project ownership and shared-core design; no mapper dependency. |
| CMake + CTest + Ninja | CMake minimum 3.25; installed CMake 4.4.3 / Ninja 1.13.2 | Configure, build, and run existing test executables | Existing workflow/presets; no new test framework. |
| Existing `libretro.h` | Existing vendored copy | Adapter ABI | Sole permitted vendored file; no additional library. |

### Supporting

None. Keep fixture generation in existing test C code or the ignored build directory. No package install is recommended.

### Alternatives Considered

| Instead of | Could use | Tradeoff |
|------------|-----------|----------|
| Existing CTest targets | New test framework or workflow lane | Adds dependency/maintenance and repeats the same local C seams; no demonstrated unique benefit. |
| Literal marker oracle | Shared hashes only | Hash equality proves repeatability/client parity, not correct bank selection. |
| Common PPU pattern-read hook | Mapper checks in address setup or renderer | Address setup is not a read and renderer-only checks miss `$2007`; common read path covers both. |

**Installation:** None.

## Package Legitimacy Audit

Not applicable: this phase recommends no external package or dependency.

## Architecture Patterns

### Recommended flow

```mermaid
flowchart LR
  H[Header bytes] --> V[Validate exact mapper 9 profile]
  V -->|accepted| L[Load core cartridge]
  L --> W[CPU register write]
  W --> M[Update mapper registers and derived pages]
  L --> P[Actual PPU pattern read]
  P --> R[Return byte from current CHR selection]
  R --> T[Apply latch transition for later reads]
  P -->|$2007 or renderer| P
  M --> S[Native state visitor]
  T --> S
  S --> B[Validate fields and rebuild pages]
  B --> C[Library / runner / libretro]
  C --> O[Compare video and non-vacuous PCM]
```

### Existing seams and exact parser implications

- `src/mapper.h` already defines a `ppu_read` operation and describes `8u (PPU_READ, for MMC2 and MMC5)` as reserved; it also says mapper page tables are derived and rebuilt after state load. Quote: `uint8_t (*ppu_read)(struct nesturbulator *nes, uint16_t addr);` and `the page tables are derived and rebuilt after a load.` [VERIFIED: `src/mapper.h:44-50`]
- `src/ppu.c` routes rendering `read_dot()` through `nesturbulator__ppu_read`; that routine currently reads `map.chr_r` for pattern addresses. `$2007` also calls that same routine. Quotes: `return nesturbulator__ppu_read(nes, nes->ppu.bus_addr);`; `const uint8_t *page = nes->map.chr_r[addr >> 10];`; `return page != NULL ? page[addr & 0x3ffu] : 0u;`; `uint8_t memory_value = nesturbulator__ppu_read(nes, nes->ppu.v);` [VERIFIED: `src/ppu.c:125-131,495-501,665-670`]
- The validator computes a `nes2` flag and reads submapper only in the NES 2.0 branch. The per-board validator does not receive either the file-format flag or trainer size; iNES 1 defaults submapper to zero. Therefore a mapper-9 `case` in `board_profile_ok()` alone cannot enforce “NES 2.0 only” or “no trainer.” Add explicit checks in `validate_image()` before the profile is accepted. Quotes: `uint8_t submapper = 0u;`, `nes2 = (image[7] & 0x0cu) == 0x08u;`, `layout->trainer_size = (image[6] & 4u) != 0u ? 512u : 0u;`, `submapper = (uint8_t)(image[8] >> 4);`, and `if (!board_profile_ok(mapper, submapper, layout->prg_size, layout->chr_size, layout->chr_is_ram, layout->ram_work, layout->ram_nv, layout->chr_nv, layout->battery)) return 0;` [VERIFIED: `src/cartridge.c:156-175,221-224`]
- Existing generic checks reject four-screen and nonzero battery/RAM combinations for board families without RAM support. The MMC2-specific profile must additionally reject CHR RAM and trainers. NES 2.0 byte 12 timing remains subject to existing region validation; D-01 does not narrow region. The parser expresses ROM sizing as `nes2_rom_size(image[4], image[9] & 0x0fu, 16384u, &layout->prg_size)` and corresponding CHR sizing with `8192u`. [VERIFIED: `src/cartridge.c:167-184,221-227`]
- Validation happens before allocating/replacing cartridge bytes. The current mapper dispatch lists only `0, 1, 2, 3, 4, 7`; add mapper 9 there and to build registration. Quote: `if (!validate_image(image, size, preference, &layout)) return NESTURBATOR_ERR_CARTRIDGE;` before `copy = ... alloc(...)`. [VERIFIED: `src/cartridge.c:270-305,315-341`]

### State pattern

Keep only mutable mapper registers/latches in the mapper union and state visitor; never serialize page pointers. Validate field ranges before APPLY, then call the existing mapper load/rebuild path after state application. Current header says `Any change to the state bytes (a field added, removed, reordered or resized, or its meaning changed) raises it in the same commit.` Current `NESTURBATOR_STATE_FORMAT_VERSION` is `6`, and current behavior revision is `17`. Add serialized MMC2 fields, so plan a state-format increment and behavior-revision increment; no ABI change is indicated if the public structs/functions stay unchanged. Quotes: `#define NESTURBATOR_BEHAVIOUR_REVISION 17`, `#define NESTURBATOR_STATE_FORMAT_VERSION 6`, and `A fix that changes only emulated output raises NESTURBATOR_BEHAVIOUR_REVISION instead` [VERIFIED: `include/nesturbator.h:118-143`]. The header also states that the recorded behavior revision is not enforced on load; the format version is the incompatible-layout gate.

### Test/client pattern

`tests/ines.h` is an owned in-memory iNES/NES 2.0 builder with PRG segments and caller-provided CHR data. Existing `core.mapper_mmc3` is a plain C/CTest target. A runner needs a file path, so generate the same owned fixture in an ignored build/temp location for runner and host invocations. Use fixed literal byte values for every PRG/CHR bank independently of the production mapper arithmetic.

The runner has `--hash-audio`, `--dump-frame`, `--state-at-frame`, `--load-state`, and `--hash-state`; the current libretro `--rom-parity` path compares a frame only. Extend the existing host/test seam to capture real video and batch PCM for the same deterministic input sequence, compare against the core/runner result, and assert PCM count > 0 and at least one sample != 0. The headless host already has sample/batch callbacks and a direct-API audio comparison seam. Preserve both direct marker assertions and client parity; parity alone cannot certify hardware behavior.

**Recommended CTest placement:** add direct profile/bank/latch checks beside `core.mapper_mmc3`; add one targeted state continuation case beside existing native-state tests; register runner and libretro fixture cases through existing `tests/CMakeLists.txt` infrastructure. The project already lists `core.mapper_mmc3` in CTest and `dev-check` filters `core.mapper`; quote: `nesturbator_core_test(core.mapper_mmc3 core/test_mapper_mmc3.c)` and `core\\.(api|apu|controller|mapper|...)` [VERIFIED: `tests/CMakeLists.txt:1087-1097`; `CMakePresets.json:70-91,109-117`]. Run the project-prescribed `cmake --workflow --preset ci` in execution under its existing 30-minute ceiling; this research did not run tests.

### Recommended implementation order

1. Complete the final source and parser check. Confirm the profile is NES 2.0 mapper 9/submapper 0 only, 128 KiB PRG-ROM and CHR-ROM, no declared RAM, trainer, battery, or four-screen; verify both supported mirroring encodings and transactional rejection before replacing a loaded cartridge.
2. Add mapper 9 dispatch, the owned register state, page-map rebuild, and the conventional PRG/CHR/mirroring register behavior; prove each page with literal marker bytes.
3. Enable the reserved PPU-read hook at the shared actual pattern-read boundary. Apply the adopted full 16-byte trigger ranges and read-before-update order only after step 1 records their T2 evidence/remaining uncertainty. Test rendering reads, `$2007`, each range offset, and negative controls.
4. Add state validation/serialization and restored mapping reconstruction, then prove a deliberately non-default continuation against uninterrupted execution. Apply the state-format and behavior-revision policy required by the serialized fields/output.
5. Exercise the same generated fixture and sequence through the library, runner, and libretro host; compare video plus nonempty/nonzero PCM, including the continuation suffix. Finish README/public-header comments and integrate focused checks in existing targets/CI.

### CI efficiency recommendation

Keep mapper assertions in the existing fast `dev-check` selection and normal CI suite; do not add a lane, dependency, or duplicate harness. At the authorized CI/release review, inspect existing job and test timing to identify repeated work or setup overhead, preserving every platform and acceptance check. This research found no timing evidence that justifies changing CI structure, and it did not launch CI or a measurement. Keep the standing 30-minute workflow bound and the tighter existing per-test limits.

## Don't Hand-Roll

| Problem | Don't build | Use instead | Why |
|---------|------------|-------------|-----|
| Mapper banking | Separate bus/PPU special cases | One mapper module and existing page maps/hooks | Keeps board behavior behind the core's mapper interface. |
| CHR access observation | Address-phase or pixel-based trigger detection | Common actual PPU pattern-read path | Covers renderer and `$2007` reads without treating writes/address setup as reads. |
| State format | Pointer snapshots or new public ABI fields | Existing state visitor plus map rebuild | Page pointers are per-instance derived state. |
| Oracle | Generated expected bank computation shared with implementation | Literal bank markers and fixed expected values | Prevents the fixture and implementation from agreeing on the same mistake. |
| Test orchestration | New framework/lane or duplicate runners | Existing mapper CTest, runner PCM hash, and libretro host | Meets the owned deterministic scope with no new dependency. |

## Common Pitfalls

1. **NES 2.0 allowlist accidentally admits iNES mapper 9.** Since iNES gets implicit submapper 0, format must be checked separately. The validator also needs an MMC2-specific trainer and CHR-RAM rejection.
2. **Treating project profile bounds as hardware facts.** The exact 128 KiB ROM sizes, no RAM/trainer/battery/four-screen, and H/V restriction are D-01 allowlist choices; they do not describe every MMC2 board.
3. **Copying MMC4 latch rules.** NESdev MMC4 lists its own eight-address ranges and says MMC2 differs on the low table. The pinned MMC2 source itself was inaccessible. The prior local `PITFALLS.md` sentence claiming MMC2 low-table exact `$0FD8`/`$0FE8` triggers conflicts with locked D-03 and must not be treated as hardware evidence.
4. **Latch transition before data sampling.** The profile says the triggering byte is from the current CHR mapping and changes subsequent reads. Test old-bank trigger marker and new-bank next marker; source certainty remains limited.
5. **Missed `$2007` or false triggers.** Test pattern reads via rendering and `$2007`; controls should show no latch update on address setup alone, PPU writes, non-pattern reads, or peeks.
6. **Hash-only or silent audio parity.** Hashes can agree on incorrect behavior; frame-only parity omits audio. Assert literal read bytes and non-empty, non-zero PCM before parity hashes.
7. **Unstated power-on state.** D-05 selectors-zero/latches-FE policy is deterministic project initialization, not established hardware power-on evidence. Do not present it as a physical measurement.

### Strongest adversarial counterexample

MMC4 (mapper 10) is the most likely source of a false MMC2 oracle: its documented trigger windows are only the upper eight bytes (`$FD8-$FDF` and `$FE8-$FEF`), while Phase 29 adopts MMC2's full 16-byte rows. A test that probes only these overlapping upper bytes would pass even if the implementation incorrectly used MMC4 rules. Cover all 16 byte offsets in each adopted MMC2 row plus the immediately adjacent ranges; independently exercise both pattern-table halves, read-before-update markers, `$2007`, and rendering traffic. The MMC4 page is a counterexample reference, not evidence for MMC2: [NESdev MMC4](https://www.nesdev.org/wiki/MMC4) (T2).

## Code Examples

Current local pattern-read operation (the insertion point for mapper-9 observation):

```c
if (addr < 0x2000u) {
    const uint8_t *page = nes->map.chr_r[addr >> 10];
    return page != NULL ? page[addr & 0x3ffu] : 0u;
}
```

Source: [`src/ppu.c:495-501`](../../../../../src/ppu.c). The MMC2 hook must preserve this shared read boundary and the decided read-before-latch-update order; the code above is existing behavior, not a complete mapper implementation.

## State of the Art

| Existing approach | Phase approach | Impact |
|-------------------|----------------|--------|
| Mapper dispatch supports 0, 1, 2, 3, 4, 7 | Add one bounded mapper 9 profile/module | No general mapper framework or public ABI change. |
| Reserved PPU-read callback | Activate it for MMC2 pattern reads | Avoid renderer-only/address-phase special cases. |
| State format 6 / behavior revision 17 | Advance state format for the added state bytes and behavior revision for new emulated output | Preserve explicit compatibility boundary; no converter or ABI bump. |
| Frame-only libretro parity | Compare video and non-vacuous PCM for the mapper fixture | Audio requirement becomes observable. |

## Project Constraints (from AGENTS.md)

- Own all emulation and test code; `libretro.h` is the only vendored file. Core links only C memory functions.
- Keep the three deliverables: C library, headless runner, and libretro adapter. Do not add window/audio-device/input-device code.
- Clean tree: no ROM/BIOS bytes except manifest-listed fixtures, no personal paths/names/email; commits use noreply identity and hygiene checks run on commit/push.
- Clean room: use hardware documentation and test behavior; do not open or copy GPL/LGPL emulator source.
- Deterministic integer-only core; state belongs to each instance and same inputs must produce matching cross-platform frame/audio hashes.
- Every behavior change needs a test in `cmake --workflow --preset ci`, plus README and public-header comment updates in the same change.
- Before `$gsd-plan-phase 29`, run `$gsd-discuss-phase 29`; do one GSD step per command unless `$gsd-autonomous` authorizes the remaining current-milestone steps. Preserve all explicit stops and do not use a wave filter unless requested or a real gate requires it.
- Keep D-37/D-38/D-39 stops intact. MMC2 does not satisfy or unblock the independent v9 provider/package/profile/scenario, LibFuturo consumer, or Playstead gameplay gate. No Punch-Out!! claim.

## Runtime State Inventory

Omitted: this is an additive mapper/profile phase, not a rename, refactor, or migration of existing runtime identifiers.

## Assumptions Log

| # | Claim | Section | Risk if wrong |
|---|-------|---------|---------------|
| A1 | Full 16-byte MMC2 trigger ranges in all four windows match the intended reference model. | Summary / Pitfalls | A wrong boundary changes visible tiles while remaining deterministic. Pinned source retrieval failed; resolve before fixture assertions. |
| A2 | A triggering read returns the currently selected CHR byte before updating the latch for future reads. | Summary / Architecture | Trigger marker and every later read could select the wrong bank. Treat as bounded T2 profile, not silicon measurement. |
| A3 | Conventional register values map the four CHR selectors to the two FD/FE states exactly as D-02 implies. | Summary | Incorrect bank-register wiring can pass broad parity but fail exact board behavior. Reconcile against pinned source. |
| A4 | Mapper-9 allowlist restrictions are project policy, not universal MMC2 requirements. | Header profile | A future request for other boards requires a separately sourced profile. |
| A5 | D-05 zero selectors / FE latches describe initialization policy only. | Pitfalls | Treating it as hardware power-on behavior would overstate evidence. |

## Research Question Dispositions

Each item is **RESOLVED FOR PLANNING**: the planner has an adopted decision and a bounded task that will verify the local implementation seam. This status does not turn pending execution evidence into a research finding or a hardware claim.

| Question | Status | Disposition and evidence | Planned verification task |
|---|---|---|---|
| Q1. MMC2 register/latch references, exact ranges, and triggering-read order | **RESOLVED FOR PLANNING** | Adopt D-02/D-03/D-04 as the bounded T2/secondary-reference profile: the four full 16-byte rows (`$0FD0-$0FDF`, `$0FE0-$0FEF`, `$1FD0-$1FDF`, `$1FE0-$1FEF`) update the corresponding independent latch after the triggering read returns through the old bank. HWP.15 (T2) locally records tile-triggered FD/FE switching. During Plan 29-01 preflight, two bounded GETs returned the pinned NESdev MMC2 revision 22483. The captured text names `$0FD8` as a latch-0 trigger but does not say that address is exclusive; it therefore does not contradict the adopted full-row range. The captured excerpt does not independently establish the row width. No first-party Nintendo register/timing specification was found. MMC4's narrower windows are a counterexample only, not MMC2 evidence. Exact ranges/order remain secondary-reference evidence; **do not call them hardware-verified**. No further source requests are authorized by this plan. | **Plan 29-01, Task 1 — Load one bounded MMC2 image and observe a real bank write:** source/parser preflight returned the pinned revision and found no contradiction in the captured excerpt; proceed with the locked model and its T2 limitation. Preserve the distinction between a named trigger address and a complete decoder range. |
| Q2. Exact accepted NES 2.0 header/profile and transactional refusal | **RESOLVED FOR PLANNING** | D-01 is an allowlist: NES 2.0 mapper 9/submapper 0, 128 KiB PRG-ROM and CHR-ROM, no PRG/CHR RAM, trainer, battery, or four-screen, and horizontal or vertical mirroring. The local parser computes the NES 2.0 flag and submapper, decodes ROM/RAM fields, and records trainer size in `validate_image()` (`src/cartridge.c:152-224`). `board_profile_ok()` does not receive the format flag or trainer size (`src/cartridge.c:78-88`), so the mapper-9 validator path must check NES 2.0-only/no-trainer explicitly. Validation precedes allocation and freeing/replacing the current cartridge (`src/cartridge.c:308-343`); this supports a transactional refusal test. | **Plan 29-01, Task 2 — Expand admission, all PRG banks and mirroring coverage:** encode the exact D-01 allowlist and verify all header fields, both accepted mirroring values, and representative rejected variants. Load a valid fixture first, reject an invalid mapper-9 image, then prove the original cartridge still runs. |
| Q3. Load initialization and soft-reset behavior | **RESOLVED FOR PLANNING** | D-05 is project policy, not hardware power-on evidence: zero selectors, FE latch values, and initial mirroring from the admitted header. Cartridge loading clears mapper state and calls `nesturbator__mapper_load()` which runs mapper `init` and `rebuild` (`src/cartridge.c:383-400,298-305`). `nesturbator_reset()` resets PPU/APU/CPU and controllers but does not alter mapper registers (`src/instance.c:174-191`); this establishes the existing soft-reset behavior to preserve. | **Plan 29-01, Task 2 — Expand admission, all PRG banks and mirroring coverage:** verify load defaults, header mirroring, and reset mapping; set non-default mapper state, soft-reset, and assert it is preserved. Document FE/zero values as emulator initialization policy only. |
| Q4. Mapper state serialization, validation, rebuild, and compatibility version | **RESOLVED FOR PLANNING** | The mapper state visitor is called in fixed mapper order (`src/state.c:431-437`); state APPLY rebuilds derived maps through `nesturbulator__mapper_load()` (`src/state.c:628-633`). The public header says state-byte layout changes require a new format and format 6 rejects other versions; behavior revision 17 records output changes (`include/nesturbulator.h:118-143`, `src/state.c:518-556`). Adding MMC2 selector/latch bytes changes the layout, so plan a format increment (6→7) and behavior revision increment (17→18); no public ABI change is implied. | **Plan 29-03, Task 1 — Restore a distinct running mapper and prove deterministic continuation:** serialize and range-validate every mutable selector/latch, prove malformed values are refused before APPLY, verify old format-6 states are rejected under format 7, and compare restored map markers/continuation against an uninterrupted instance. |
| Q5. Non-vacuous audio and video parity across library, runner, and libretro | **RESOLVED FOR PLANNING** | Runner exposes audio hashing (`runner/main.c`, `runner/audio_hash.c`). The headless libretro host captures batch PCM and already contains direct-API/adapter audio comparison patterns (`tests/libretro/libretro_host.c:303-318,788-857,4385-4528`). Its `--rom-parity` path is documented as frame/PPM comparison only (`tests/libretro/libretro_host.c:1583-1664`), so that mode alone cannot satisfy MMC2-05. CTest already wires mapper cases and runner/libretro tests through `tests/CMakeLists.txt:1087-1097,2020-2064`; `CMakePresets.json` has a fast `dev-check` selection and a normal CI preset. Project policy requires same-change docs/tests and preserves all acceptance; D-08/D-09 prohibit vacuous PCM, extra dependencies/lanes, and human UAT (`AGENTS.md`; `.planning/VERIFICATION-POLICY.md`). | **Plan 29-03, Task 2 — Compare actual library, runner and adapter video plus audible PCM:** use one deterministic owned fixture/input sequence, including a post-restore suffix; compare library, runner, and actual libretro video and PCM, assert nonempty/nonzero PCM, and keep direct marker checks as the behavior oracle. Integrate the deterministic test in existing CTest/CI paths and update README/public-header comments in the same change. |

The source/parser preflight is recorded in the Plan 29-01 execution resume. The planned deterministic implementation verification remains pending. No research question remains without a planning disposition. The user-selected profile and evidence limits remain fixed; a future source excerpt that explicitly contradicts the adopted decoder would require owner review.

## Environment Availability

| Dependency | Required by | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| CMake | existing CI workflow | ✓ | 4.4.3 (project minimum 3.25) | — |
| Ninja | configured generator | ✓ | 1.13.2 | — |
| C compiler | core and CTest targets | ✓ | Apple clang 21.0.1 | CI's existing compiler matrix |

No tests or builds were run during research.

## Security Domain

`.planning/config.json` explicitly sets `security_enforcement` to `false`; no additional security section is required by project configuration. The phase still must keep cartridge validation transactional and reject unsupported headers before allocation/replacing active cartridge state.

## Sources

### Primary (HIGH confidence)

- Repository source of truth for integration behavior: `AGENTS.md`, `.planning/VERIFICATION-POLICY.md`, `.planning/workstreams/mmc2/REQUIREMENTS.md`, `.planning/workstreams/mmc2/ROADMAP.md`, this phase's `29-CONTEXT.md`, `.planning/preparation/README.md`, `.planning/preparation/ARCHITECTURE.md`, `.planning/preparation/DECISIONS.md`, and `.planning/preparation/NES-HARDWARE-PPU-CARTRIDGE.md` (especially HWP.14-HWP.16).
- Repository source code and test seams: `src/cartridge.c`, `src/mapper.h`, `src/mapper_mmc3.c`, `src/ppu.c`, `src/state.c`, `include/nesturbator.h`, `README.md`, `tests/ines.h`, `tests/mapper_test.h`, `tests/core/test_mapper_mmc3.c`, `tests/CMakeLists.txt`, `tests/libretro/libretro_host.c`, `runner/main.c`, `runner/audio_hash.c`, `CMakeLists.txt`, and `CMakePresets.json`.
- No first-party Nintendo register/timing specification was found among sources consulted.

### Secondary (MEDIUM confidence)

- [NESdev MMC2, pinned revision 22483](https://www.nesdev.org/w/index.php?title=MMC2&oldid=22483) — two bounded GETs during Plan 29-01 returned the pinned revision; captured excerpt names `$0FD8` as a latch-0 trigger but does not establish it as exclusive or establish the full decoder width. T2 only, not hardware verification.
- [NESdev MMC4](https://www.nesdev.org/wiki/MMC4) — comparator only; page describes MMC4's own eight-byte trigger windows and says MMC2 differs on the low pattern table. Do not transplant MMC4 behavior into mapper 9.
- [NESdev INES Mapper 165](https://www.nesdev.org/wiki/INES_Mapper_165) — related MMC2/MMC3 hybrid showing `$2007` can exercise latch-related reads; not evidence for the exact MMC2 decoder.
- [NESdev MMC2 forum discussion](https://forums.nesdev.org/viewtopic.php?t=327) — secondary corroboration only; direct page retrieval unavailable.
- [NESdev NES 2.0](https://www.nesdev.org/wiki/NES_2.0) — curated header-format reference indexed as HWP.14/T2 (the local source index pins revision r24342); use with the local parser, not as evidence of MMC2 board wiring.
- `.planning/preparation/NES-HARDWARE-PPU-CARTRIDGE.md:49,147` — local source index quotes `MMC2 switches CHR when the PPU reads tiles $FD and $FE` and records HWP.15 as NESdev MMC2 revision 22483/T2.
- `.planning/research/milestone-v10-mmc2/SUMMARY.md`, `ARCHITECTURE.md`, `PITFALLS.md` — prior project research; architecture seams are corroborated by source reads, but trigger prose conflicts and is not treated as primary evidence.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing CMake/CTest/owned C harnesses; no external package.
- Architecture: HIGH — repository interfaces and actual PPU/state/client paths were read.
- Header profile: MEDIUM — parser field interpretation is directly inspected, but mapper-9 acceptance checks are not implemented; NES 2.0-only/trainer gates need explicit handling.
- MMC2 hardware semantics: LOW–MEDIUM — curated NESdev and secondary evidence only; pinned page inaccessible, no first-party specification or silicon measurement.

**Research date:** 2026-11-09  
**Valid until:** Stable for local seams; re-check the unresolved MMC2 source and header rules before implementation.

## CI Gate Recovery Research (2026-11-16 follow-up)

**Research update:** 2026-11-17
**Confidence:** HIGH for the local CI contracts and saved Phase 29 result [VERIFIED: `.planning/workstreams/mmc2/phases/29-bounded-mmc2-banking-and-continuation/29-03-SUMMARY.md:104-105`; `tests/CMakeLists.txt:855-963`; `tests/cmake/accuracycoin_activation.cmake:108-148,240-247`; `tests/cmake/provider_receipt.cmake:2193-2269,2649-2676`]. This is a CI-recovery-only addendum; the MMC2 hardware/profile findings and their confidence records above remain unchanged.

### Preserved result and stop boundary

- The saved record states: “The single full `cmake --workflow --preset ci` run was on `dce74670807cda51d813f0219df78816a08d6144` ... CTest ran 428.68 seconds and passed 725/728.” It failed `accuracycoin.input_fingerprint`, `accuracycoin.activation`, and `provider.receipt.controls`; packaging did not run. This is the original spent attempt, not evidence for the later source. [VERIFIED: `.planning/workstreams/mmc2/phases/29-bounded-mmc2-banking-and-continuation/29-03-SUMMARY.md:104-105`, `29-ACCEPTANCE.md:97-114`]
- D-13 keeps that result immutable and says: “The old one-shot remains spent: do not retry it, mark Phase 29 complete, or treat the later `dev-check` as full acceptance.” [VERIFIED: `29-CONTEXT.md:39-39`]
- D-17 allows correction of a focused preflight within the reviewed plan, but says: “If the same contract still fails, stop. If the new full workflow fails, preserve its evidence and stop; do not enter another automatic plan/review loop or attempt another full CI without a new owner-directed scope.” [VERIFIED: `29-CONTEXT.md:43-43`]

### AccuracyCoin: separate historical provenance from current-run identity

- Keep `tests/accuracy/baseline-metadata.txt` unchanged. Its saved values are `build_inputs_sha256=9461d786ad93fd0047fc297c1a501627902304ae187ef1f7c35245586a65e44d`, `build_inputs_count=56`, and `campaign_report_sha256=f3b5bbf7ddcf4d18deabda6d875b441330dc71c97b8aca5fdcc38bf471f98f6c`. These bind the historical measurement and must not be rewritten to the current tree. [VERIFIED: `tests/accuracy/baseline-metadata.txt:32-34`; `29-CONTEXT.md:40-40`]
- Keep the current source fingerprint’s input set intact, including the literal glob entries `"${source_dir}/src/*.c" "${source_dir}/src/*.h"`; do not omit the MMC2 source to force the old identity. The saved record says: “The first two still point at protected 56-input hash `9461d786…`, while current source has 57 inputs/hash `0afa4a1e…`.” [VERIFIED: `tests/cmake/accuracycoin_input_fingerprint.cmake:17-31`; `29-03-SUMMARY.md:104-104`]
- The current mismatch is in the binding: `accuracycoin_input_fingerprint_controls.cmake` currently compares the computed current hash/count directly to `baseline-metadata.txt` (`tests/cmake/accuracycoin_input_fingerprint_controls.cmake:46-67`), and activation expects the historical baseline’s `build_inputs_sha256` and `build_inputs_count` to equal its recomputed current fingerprint (`tests/cmake/accuracycoin_activation.cmake:108-148`). Change those checks so historical fields remain historical, while activation compares the campaign’s own `metadata.txt` fields `build_inputs_sha256` and `build_inputs_count` with the exact source fingerprint recomputed at activation time. The campaign appends the current values using `"build_inputs_sha256=${build_inputs_sha256}\nbuild_inputs_count=${build_inputs_count}\n"`; Phase 20’s hosted-evidence validator provides a precedent for comparing `campaign_build_inputs_sha256` and `campaign_build_inputs_count` to a freshly computed source fingerprint. [VERIFIED: `tests/cmake/accuracycoin_input_fingerprint.cmake:17-48`; `tests/cmake/accuracycoin_campaign.cmake:23-24,181-184`; `tests/cmake/phase20_hosted_evidence.cmake:805-809`]
- Retain the independent historical report-byte gate: activation reads the expected `campaign_report_sha256` from the baseline and compares `file(SHA256 "${FULL_REPORT}" actual_report_sha256)` with it. Do not replace this with a new report digest or a current-source re-anchor. [VERIFIED: `tests/cmake/accuracycoin_activation.cmake:153-157,240-247`; `tests/accuracy/baseline-metadata.txt:34-34`]
- For a cheap, campaign-free identity control, put the current-campaign metadata comparison behind a small shared CMake helper used by activation and the existing `accuracycoin.input_fingerprint` controls. Exercise it with synthetic metadata containing matching current values and a mismatched hash/count; keep the controls’ existing checks that release-version-only header changes are normalized while a non-version header change changes the fingerprint (`accuracycoin_input_fingerprint_controls.cmake:13-43`). This makes the focused test exercise the same binding as activation without invoking the campaign. [VERIFIED: `tests/cmake/accuracycoin_input_fingerprint_controls.cmake:13-43,46-67`; `tests/CMakeLists.txt:855-860`]

### Provider receipt: use a self-contained selector fixture

- The production selector uses `git ls-files` and excludes only the exact paths `scripts/phase28_act_capture.py` and `tests/perf/test_phase28_act_capture.py`; tracked `scripts/` and `tests/` paths otherwise qualify for inclusion. [VERIFIED: `tests/cmake/provider_receipt.cmake:2649-2676`]
- The failing self-test’s `pr_local_manifest_selector_control` currently reads `.planning/phases/28-qualified-nes-gameplay-package/28-09-BASELINE.json` to get a 426-path inventory before testing the selector. Replace this source with a deterministic synthetic tracked tree owned by the self-test workspace; do not restore the deleted file or read the relocated Phase 28 workstream. [VERIFIED: `tests/cmake/provider_receipt.cmake:2193-2229`; `29-CONTEXT.md:41-41`]
- Preserve exact exclusion and boundary coverage: exclude `scripts/phase28_act_capture.py` and `tests/perf/test_phase28_act_capture.py`, while including the nearby paths `scripts/phase28_act_capture.py.bak` and `tests/perf/test_phase28_act_capture_extra.py`. Assert the fixture’s exact expected selector result as well as those four membership outcomes. These are the current control values. [VERIFIED: `tests/cmake/provider_receipt.cmake:2217-2228,2245-2269`]

### Preflights and one fresh full workflow

- Run the cheap CTest controls first: `accuracycoin.input_fingerprint` and `provider.receipt.controls`. Their registrations use those exact names, with `TIMEOUT 30` and `TIMEOUT 15`, respectively. Keep the synthetic current-campaign identity check inside the fingerprint control (or include its new focused control explicitly). Do not select `accuracycoin.activation` alone: when `NESTURBATOR_ACCURACYCOIN_FULL` is enabled, `accuracycoin.campaign` is registered as `FIXTURES_SETUP accuracycoin_full_report` and activation has `FIXTURES_REQUIRED accuracycoin_full_report`; CTest therefore includes the fixture setup campaign when activation is selected. [VERIFIED: `tests/CMakeLists.txt:855-860,941-963`]
- An implementation-ready focused command when the identity check is folded into the existing fingerprint control is `ctest --preset ci --output-on-failure --no-tests=error -R '^(accuracycoin\.input_fingerprint|provider\.receipt\.controls)$'`. The `ci` test preset is configured for `ci` and errors if no tests match. [VERIFIED: `tests/CMakeLists.txt:855-860,941-948`; `CMakePresets.json:122-125`]
- After both controls pass and the reviewed fix is on the exact current source, the single fresh acceptance command is `cmake --workflow --preset ci`. The workflow runs configure, build, test, then package; it includes the configured AccuracyCoin campaign through CTest. The exact plan should carry the 30-minute workflow bound, tighter configured test/campaign caps, and timeout/process-cleanup procedure. The 2026-11-16 decision explicitly requires one fresh attempt and says “This discussion authorizes planning only; the exact reviewed plan must be invoked before execution.” [VERIFIED: `CMakePresets.json:202-209`; `tests/CMakeLists.txt:950-963`; `29-CONTEXT.md:42-43`]
- Before that attempt, verify the historical metadata still has the three values listed above, the campaign metadata binds its reported input hash/count to the recomputed current source, and the synthetic receipt fixture covers the exact exclusions and adjacent inclusions. These checks follow the project policy to inspect fixture closure, protected fingerprints and baseline bindings before a constrained workflow; they supplement rather than replace full CI. [VERIFIED: `.planning/VERIFICATION-POLICY.md:48-56`; `29-CONTEXT.md:42-42`]
- If a preflight still fails after an in-scope correction, stop before full CI. If the one fresh full workflow fails, retain its result and stop; do not retry or start another automatic plan/review cycle without a new owner-directed scope. [VERIFIED: `29-CONTEXT.md:43-43`; `.planning/workstreams/mmc2/STATE.md:82-84`]

**No further MMC2 hardware research is needed for this CI recovery.** The follow-up discussion records that the repository contracts and saved CI evidence resolve the recovery issue; it asks for no external research. [VERIFIED: `29-DISCUSSION-LOG.md:103-105`]
