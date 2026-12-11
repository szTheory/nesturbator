# Phase 34: Compatibility blockers and test productivity - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 34-compatibility-blockers-and-test-productivity
**Areas discussed:** Cartridge compatibility, Cheat support, Rendering triage, Qualification and release

---

## Cartridge compatibility

| Option | Description | Selected |
|--------|-------------|----------|
| Always-enabled iNES 1 MMC3 RAM | Keep 8 KiB PRG RAM enabled and writable for iNES 1 mapper 4, ignoring `$A001` enable/protect bits; NES 2.0 keeps exact gating | ✓ |
| Keep enable, honor write-protect | Ignore only bit 7; fails if StarTropics writes `$F0`, which sets the protect bit | |
| Full MMC6 submapper 1 | 1 KiB split RAM, 512-byte read/write enables, `$8000` bit 5 interaction; larger separate accuracy scope | |
| Both | iNES 1 workaround plus MMC6; highest cost, unnecessary for CART-01 | |

**User's choice:** Claude's discretion, recorded as a technical decision.
**Notes:** NESdev confirms MMC6 `$A001` enables are the high nibble (`$F0`), correcting the handoff note's `$0F`. The workaround is robust for either written value. Punch-Out!! acceptance is a one-line removal of the NES 2.0 condition; the existing narrow profile remains.

---

## Cheat support

| Option | Description | Selected |
|--------|-------------|----------|
| Additive public API | One function, one struct, one constant; read-time PRG substitution; ABI 1, state 7, empty table byte-identical | ✓ |
| Defer cheat support | Drop CHEAT-01/02 from v15 and keep the empty adapter stubs | |
| Load-time patching only | Patch ROM before load with no public API; live enable/disable needs a restart, so CHEAT-01 is partial | |

**User's choice:** Approve additive API.
**Notes:** The adapter cannot reach the core's private ROM copy, and the requirements permit an explicitly scoped API change. The table is host configuration, not save-state content.

---

## Rendering triage

| Option | Description | Selected |
|--------|-------------|----------|
| Native dumps plus synthetic split test | Native frame dumps for both titles, a synthetic MMC3 CPU-IRQ-to-scroll split test as the CI guard, Mesen PAL/NTSC comparison for R.C. Pro-Am II | ✓ |
| PPU fix from the current evidence | Treat the seam and artifacts as PPU bugs before isolating host presentation and PAL timing | |
| Defer both rendering items | Move RENDER-01/02 to a later milestone | |

**User's choice:** Claude's discretion, recorded as a technical decision.
**Notes:** The Shatterhand drift pattern is more consistent with host presentation than with an accumulating core split; R.C. Pro-Am II is a PAL title on an NTSC-only core. A committed hash of current output is not an oracle.

---

## Qualification and release

| Option | Description | Selected |
|--------|-------------|----------|
| Measure only | Full local workflow plus hygiene/no-FP/package checks, hosted identity binding, timing measurement, `timing_change: none` | ✓ |
| Land a timing change | Reduce a job or cap with before/after evidence in this phase | |
| Skip hosted binding | Rely on local results only | |

**User's choice:** Claude's discretion, recorded as a technical decision.
**Notes:** v13 and v14 both recorded `timing_change: none`; the release path is authorized once required checks are green. The release-source run had about 120 seconds of margin under the 30-minute ceiling in v14 and is the main timing risk.

---

## Decided autonomously

[auto] [Cartridge] — Q: "Should iNES 1 mapper 4 use the always-enabled RAM workaround or a full MMC6 implementation?" → Selected: "Always-enabled and writable 8 KiB RAM for iNES 1 mapper 4" (reversible technical — decided autonomously: one branch plus comment and test; no state or ABI change)
[auto] [Cartridge] — Q: "Does the mapper 9 acceptance need a region path?" → Selected: "No; drop only the NES 2.0 condition" (reversible technical — decided autonomously: profile still enforces sizes and PAL refusal rows stay)
[auto] [Cartridge] — Q: "Do the fixes change the state format?" → Selected: "No; format stays 7, behaviour revision moves to 18" (reversible technical — decided autonomously: the revision is one macro and its pins)
[auto] [Cheats] — Q: "Should cheats be serialized in save states?" → Selected: "No; host configuration, cleared on cartridge load and unload" (reversible technical — decided autonomously: additive table, empty by default)
[auto] [Cheats] — Q: "Which code formats and limits?" → Selected: "6- and 8-letter Game Genie, 16 codes, first match wins, others refused with a log line" (reversible technical — decided autonomously: parser and limit are adapter-local)
[auto] [Rendering] — Q: "Should the phase add a committed frame-hash oracle?" → Selected: "No; synthetic timing test plus native dumps and dated classification" (reversible technical — decided autonomously: no fixture or hash pin is added)
[auto] [Qualification] — Q: "Should v15 change CI timings?" → Selected: "Measure only; timing_change none" (reversible technical — decided autonomously: no workflow file changes)

## Claude's Discretion

- Test names, fixture byte layout, log wording and evidence-file layout follow existing conventions.
- The exact split rows asserted by the synthetic MMC3 test come from hardware timing during implementation.

## Deferred Ideas

- Full MMC6 submapper 1 as a separate accuracy milestone.
- PAL region support as a separate regional decision.
- Pro Action Replay, RAM cheats and Game Genie BIOS/menu emulation.
- The deferred self-proving performance gate and AccuracyCoin PPU rows.
