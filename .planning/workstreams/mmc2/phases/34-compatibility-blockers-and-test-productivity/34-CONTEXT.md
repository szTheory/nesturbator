# Phase 34: Compatibility blockers and test productivity - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Deliver the committed v15 scope in one phase: make StarTropics (Europe) keep registration names in-session and across a clean relaunch, accept the original Punch-Out!! (Europe) iNES 1 mapper 9 image under the narrow MMC2 profile, add Game Genie support through RetroArch's libretro cheat callbacks, and triage the Shatterhand seam and R.C. Pro-Am II artifacts to a fix or an evidence-backed classification. Qualify, document and release the exact candidate. No PAL region support, no broad compatibility claim, no new CI lane or dependency.

</domain>

<decisions>
## Implementation Decisions

### Cartridge compatibility
- iNES 1 mapper 4 keeps its 8 KiB PRG RAM always enabled and writable; the `$A001` enable and write-protect bits are ignored for iNES 1 only. NES 2.0 MMC3 keeps the existing `$A001` gating. Full MMC6 (submapper 1, 1 KiB split RAM) is not implemented in this phase.
- The hardware layout is recorded correctly: MMC6 `$A001` enables are the high nibble (`$F0` enables both 512-byte banks), not `$0F`. The workaround is deliberately independent of the written value.
- Punch-Out!! acceptance removes only the NES 2.0 requirement for mapper 9; the existing profile still requires exactly 128 KiB PRG and 128 KiB CHR, no trainer, no RAM and submapper 0. PAL remains out of scope and the Europe image runs as NTSC.
- The emulated output changes for iNES 1 mapper 4 images that write `$A001`, so the behaviour revision moves 17 to 18. State format stays 7 and ABI stays 1; existing format-7 states still load and rebuild with the new behaviour.
- Regression coverage is synthetic and owned: an iNES 1 mapper 4 battery image that writes `$A001` and proves `$7000-$73FF` persistence, a separate battery round-trip for relaunch persistence, and an iNES 1 mapper 9 image that loads, boots and reports submapper 0. Accept and refuse rows cover trainer and wrong-size cases.

### Cheat support
- Add one additive public API: `nesturbator_set_rom_cheats`, `nesturbator_cheat` and `NESTURBATOR_CHEAT_MAX` (16). **Reversibility:** one-way — this is a published public contract; renaming or removing it later would break every host that adopted it.
- Cheats are applied as read-time PRG substitution on CPU read cycles, not by patching ROM bytes. This follows bank switching, disables exactly, and leaves ROM identity and save states unchanged.
- The libretro adapter parses Game Genie codes: 6-letter and 8-letter, 16 active codes, first match in index order wins, an 8-letter compare is tested against the original mapped byte. Invalid or unsupported codes are refused with a `RETRO_LOG_WARN` line and have no effect.
- Cheats are host configuration, not save-state content. The table is not serialized; load, reset and state load keep it; cartridge load and unload clear it. An empty table is byte-identical to current behaviour, so no extra behaviour revision is needed for cheats.
- The adapter owns code parsing and the core owns substitution; the adapter does not include private core headers.

### Rendering triage
- Shatterhand: produce native frame dumps over the first-stage moving scene with the private runner/replay tooling, and add a synthetic MMC3 CPU-IRQ-to-`$2005`/`$2006`-to-rendered-split integration test as the CI guard. A seam that does not accumulate in native pixels is classified as host presentation; a fixed wrong row is treated as a core fault.
- R.C. Pro-Am II: compare the same scene with Mesen forced PAL and forced NTSC against a Nesturbator native dump before claiming any PPU fault. Artifacts present under NTSC in both cores point to PAL timing; artifacts only in Nesturbator point to a core candidate. The expected outcome is a bounded PAL/timing decision, not a PPU fix.
- A committed frame hash of current output is not an oracle. Expected split rows come from hardware timing, with a deliberately wrong timing control that must fail.
- AccuracyCoin PPU rows remain supporting evidence, not the acceptance target. Commercial ROMs, saves and captures stay private and outside Git.

### Qualification and release
- The exact candidate runs the full local `cmake --workflow --preset ci` with `NESTURBATOR_ACCURACYCOIN_FULL=ON`, plus the separate hygiene, no-FP and package checks, under the 30-minute wall-clock limit. The final configure happens after the last source change so the runner embeds the reviewed revision.
- Required hosted candidate, resulting-main and release checks bind to the reviewed identities before the normal release path proceeds. The release path is authorized once every required check on the current head is green.
- Timings are measured locally and from hosted runs; the critical path is recorded. No timing change is planned: `timing_change: none` unless measurement shows a safe, gate-preserving saving.

### Decided autonomously
- [Cartridge] Q: "Should iNES 1 mapper 4 use the always-enabled RAM workaround or a full MMC6 implementation?" → Selected: "Always-enabled and writable 8 KiB RAM for iNES 1 mapper 4" — cheap to undo: one branch in the MMC3 rebuild plus a comment and test; no state or ABI change.
- [Cartridge] Q: "Does the mapper 9 acceptance need a region path?" → Selected: "No; drop only the NES 2.0 condition" — cheap to undo: the profile still enforces sizes and the PAL refusal rows stay.
- [Cartridge] Q: "Do the fixes change the state format?" → Selected: "No; format stays 7, behaviour revision moves to 18" — cheap to undo: the revision is a single macro and its pins.
- [Cheats] Q: "Should cheats be serialized in save states?" → Selected: "No; host configuration, cleared on cartridge load and unload" — cheap to undo: the table is additive and empty by default.
- [Cheats] Q: "Which code formats and limits?" → Selected: "6- and 8-letter Game Genie, 16 codes, first match wins, others refused with a log line" — cheap to undo: parser and limit are adapter-local.
- [Rendering] Q: "Should the phase add a committed frame-hash oracle?" → Selected: "No; synthetic timing test plus native dumps and dated classification" — cheap to undo: no fixture or hash pin is added.
- [Qualification] Q: "Should v15 change CI timings?" → Selected: "Measure only; timing_change none" — cheap to undo: no workflow file changes.

### Claude's Discretion
- Exact test names, fixture byte layout, log message wording and evidence-file layout follow the existing `tests/core`, `tests/libretro` and phase-evidence conventions.
- The precise split rows asserted by the synthetic MMC3 test come from hardware timing during implementation.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `tests/ines.h` and `tests/mmc2_fixture.h` build synthetic cartridge images in memory; `tests/ppu/ppu_fixture.h` loads MMC3 fixtures for PPU tests.
- `nesturbator__map_prg_ram_8k` already maps the 8 KiB PRG RAM window; the MMC3 rebuild is the single place that gates it.
- The libretro host harness already resolves `retro_cheat_reset` and `retro_cheat_set`, and implements the log interface.
- The private replay tooling has a Shatterhand first-stage recipe and local ROM access; the runner supports `--dump-frame`, `--hash-frame` and `--movie`.

### Established Patterns
- Mapper writes decode by `addr & $E001`; mapper state is serialized in the state block and page tables are rebuilt, never serialized.
- Tests are self-checking C programs registered in `tests/CMakeLists.txt`; behavior evidence lives in phase artifacts, with raw captures kept private.
- The public header documents ABI, behaviour revision and state format; `tests/cmake/info_claims.cmake` guards README and `.info` claims.

### Integration Points
- `src/mapper_mmc3.c` rebuild and `src/cartridge.c` validation carry the cartridge fixes.
- `src/bus.c` CPU read paths, `src/internal.h`, `src/instance.c` and `include/nesturbator.h` carry cheat substitution.
- `libretro/libretro.c` cheat callbacks and a new adapter-local Game Genie parser connect the host.
- `.info`, README, header comments, runner usage and revision pins change with the support boundary.

</code_context>

<specifics>
## Specific Ideas

- Use the standard iNES 1 mapper 4 workaround that NESdev notes many emulators use, and keep the NES 2.0 path exact.
- Prove Game Genie end to end on the synthetic NROM fixture and privately on the real ROM with a published code.
- Classify Shatterhand and R.C. Pro-Am II from native pixels first, then host presentation, then reference-core timing.

</specifics>

<deferred>
## Deferred Ideas

- Full MMC6 submapper 1 (1 KiB split RAM, 512-byte read/write enables, `$8000` bit 5 interaction) is a separate accuracy milestone.
- PAL region support remains a separate regional decision.
- Pro Action Replay, RAM cheats and Game Genie BIOS/menu emulation are out of scope.
- The deferred self-proving performance gate and the AccuracyCoin PPU rows remain future work.

</deferred>
