# Phase 34: Compatibility blockers and test productivity - Research

**Researched:** 2026-12-10
**Domain:** NES cartridge boards (MMC3/MMC6, MMC2), libretro cheat callbacks, PPU split timing, release qualification
**Confidence:** HIGH for the repository call flow and primary-source hardware facts; MEDIUM for the two rendering classifications until the native/reference evidence is captured; LOW for the exact `perf` overhead of the cheat branch until the hosted gate runs.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Cartridge compatibility
- iNES 1 mapper 4 keeps its 8 KiB PRG RAM always enabled and writable; the `$A001` enable and write-protect bits are ignored for iNES 1 only. NES 2.0 MMC3 keeps the existing `$A001` gating. Full MMC6 (submapper 1, 1 KiB split RAM) is not implemented in this phase.
- The hardware layout is recorded correctly: MMC6 `$A001` enables are the high nibble (`$F0` enables both 512-byte banks), not `$0F`. The workaround is deliberately independent of the written value.
- Punch-Out!! acceptance removes only the NES 2.0 requirement for mapper 9; the existing profile still requires exactly 128 KiB PRG and 128 KiB CHR, no trainer, no RAM and submapper 0. PAL remains out of scope and the Europe image runs as NTSC.
- The emulated output changes for iNES 1 mapper 4 images that write `$A001`, so the behaviour revision moves 17 to 18. State format stays 7 and ABI stays 1; existing format-7 states still load and rebuild with the new behaviour.
- Regression coverage is synthetic and owned: an iNES 1 mapper 4 battery image that writes `$A001` and proves `$7000-$73FF` persistence, a separate battery round-trip for relaunch persistence, and an iNES 1 mapper 9 image that loads, boots and reports submapper 0. Accept and refuse rows cover trainer and wrong-size cases.

#### Cheat support
- Add one additive public API: `nesturbator_set_rom_cheats`, `nesturbator_cheat` and `NESTURBATOR_CHEAT_MAX` (16). **Reversibility:** one-way — this is a published public contract; renaming or removing it later would break every host that adopted it.
- Cheats are applied as read-time PRG substitution on CPU read cycles, not by patching ROM bytes. This follows bank switching, disables exactly, and leaves ROM identity and save states unchanged.
- The libretro adapter parses Game Genie codes: 6-letter and 8-letter, 16 active codes, first match in index order wins, an 8-letter compare is tested against the original mapped byte. Invalid or unsupported codes are refused with a `RETRO_LOG_WARN` line and have no effect.
- Cheats are host configuration, not save-state content. The table is not serialized; load, reset and state load keep it; cartridge load and unload clear it. An empty table is byte-identical to current behaviour, so no extra behaviour revision is needed for cheats.
- The adapter owns code parsing and the core owns substitution; the adapter does not include private core headers.

#### Rendering triage
- Shatterhand: produce native frame dumps over the first-stage moving scene with the private runner/replay tooling, and add a synthetic MMC3 CPU-IRQ-to-`$2005`/`$2006`-to-rendered-split integration test as the CI guard. A seam that does not accumulate in native pixels is classified as host presentation; a fixed wrong row is treated as a core fault.
- R.C. Pro-Am II: compare the same scene with Mesen forced PAL and forced NTSC against a Nesturbator native dump before claiming any PPU fault. Artifacts present under NTSC in both cores point to PAL timing; artifacts only in Nesturbator point to a core candidate. The expected outcome is a bounded PAL/timing decision, not a PPU fix.
- A committed frame hash of current output is not an oracle. Expected split rows come from hardware timing, with a deliberately wrong timing control that must fail.
- AccuracyCoin PPU rows remain supporting evidence, not the acceptance target. Commercial ROMs, saves and captures stay private and outside Git.

#### Qualification and release
- The exact candidate runs the full local `cmake --workflow --preset ci` with `NESTURBATOR_ACCURACYCOIN_FULL=ON`, plus the separate hygiene, no-FP and package checks, under the 30-minute wall-clock limit. The final configure happens after the last source change so the runner embeds the reviewed revision.
- Required hosted candidate, resulting-main and release checks bind to the reviewed identities before the normal release path proceeds. The release path is authorized once every required check on the current head is green.
- Timings are measured locally and from hosted runs; the critical path is recorded. No timing change is planned: `timing_change: none` unless measurement shows a safe, gate-preserving saving.

#### Decided autonomously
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

### Deferred Ideas (OUT OF SCOPE)
- Full MMC6 submapper 1 (1 KiB split RAM, 512-byte read/write enables, `$8000` bit 5 interaction) is a separate accuracy milestone.
- PAL region support remains a separate regional decision.
- Pro Action Replay, RAM cheats and Game Genie BIOS/menu emulation are out of scope.
- The deferred self-proving performance gate and the AccuracyCoin PPU rows remain future work.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| CART-01 | StarTropics (Europe) in-session registration names persist; iNES 1 mapper 4 RAM protect corrected | MMC3 rebuild branch, iNES 1 detection, `nesturbator__map_prg_ram_8k`, synthetic `$A001=0xF0` test |
| CART-02 | Battery-backed names persist across a clean exit and relaunch | Save-span round-trip through `nesturbator_get_memory` / fresh-instance reload; libretro `--sav-in`/`--sav-expect` pattern |
| CART-03 | Original Punch-Out!! (Europe) iNES 1 mapper 9 image loads and boots | `validate_image` NES 2.0 condition removal; existing 128 KiB profile; accept row + boot test |
| CART-04 | Owned regression test and documented support boundary; no commercial bytes | `board_rows`, `mmc2_fixture.h` variant, `test_mapper_mmc2.c` positive/negative cases, README/header/.info |
| CHEAT-01 | Game Genie through RetroArch callbacks, applied to the intended ROM, enable/disable verified | Adapter parser + slot table + core table + read-time substitution; `--cheats` host test; private published-code check |
| CHEAT-02 | Bounded cheat support; API change explicitly scoped; unsupported formats refused | Additive API documented in header/`docs/api.md`; 16-code cap; `RETRO_LOG_WARN` refusal path |
| RENDER-01 | Shatterhand seam reproduced/classified; synthetic MMC3 IRQ split guard | Native dump via private tooling; new `ppu.irq_split` test with hand-derived rows and a wrong-timing control |
| RENDER-02 | R.C. Pro-Am II triaged against a PAL-capable reference | Mesen2 2.1.1 (0.9.9 historical captures) forced PAL/NTSC comparison against a Nesturbator native dump; bounded classification |
| QUAL-04 | Exact candidate passes full local workflow + package checks within 30 minutes; hosted identity binding | `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON`, `cmake --workflow --preset ci`, hygiene/nofp/package/archive/install-line; v14 `33-QUALIFICATION.md` precedent |
| DOC-04 | README, header and `.info` match the support boundary | Exact clause pins in `info_claims.cmake`; revision pins; mapper 9/4 prose; Game Genie section |
| TUNE-14 | Local and hosted timings measured; critical path recorded; timing change only with evidence | `34-CI-TIMINGS.md` modeled on `33-CI-TIMINGS.md`; `timing_change: none` |
</phase_requirements>

## Summary

Phase 34 is a small, high-leverage compatibility phase: one branch in the MMC3 rebuild, one condition removed from mapper-9 validation, one additive public cheat API, one adapter parser, one synthetic PPU integration test, and a qualification/release pass. The repository already has every seam needed. The work is mostly pin discipline: the behaviour revision, the public-declaration hash, the state hashes, the provider profile/receipt self-test fixtures, and the localized MMC2 support clause in three files plus the guard.

The MMC3 fix is a deliberate compatibility workaround, not MMC6 emulation. An iNES 1 mapper 4 image is detected from its validated header (`cart.bytes[7] & 0x0C != 0x08`), and `mmc3_rebuild` maps the 8 KiB PRG RAM unconditionally instead of applying the MMC3 `$A001` enable/protect bits. NES 2.0 MMC3 keeps exact gating, so the existing `test_ram_gating` stays the NES 2.0 oracle. The mapper-9 change removes only `!nes2` from the trainer check; the existing narrow profile (submapper 0, 128 KiB PRG, 128 KiB CHR, no RAM, no trainer) is unchanged.

The cheat API is the only public-surface change. The core owns a 16-entry read-time substitution table; the adapter owns Game Genie parsing and the libretro log interface. The table is host configuration: not serialized, cleared on cartridge load/unload, kept by reset and state load. The empty table is byte-identical to current behavior, so cheats do not move the behaviour revision; the iNES 1 mapper-4 RAM change does (17 -> 18).

**Primary recommendation:** implement the two cartridge changes and the cheat API as three independent, test-first slices; then add the synthetic MMC3 IRQ split test; then produce the private native/reference evidence; finally re-pin every identity (revision, API hash, state hashes, provider fixtures, MMC2 clause) and qualify the exact candidate in one full local workflow before the normal release path.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| iNES 1 mapper 4 RAM compatibility | Core board (`src/mapper_mmc3.c`) | Loader (`src/cartridge.c`) supplies the 8 KiB allocation | The board owns `$A001` decode and page-table rebuild; the loader already decides the RAM size |
| Legacy iNES mapper 9 acceptance | Loader (`src/cartridge.c`) | MMC2 board unchanged | Header acceptance is a validation-profile decision, not a board behavior |
| Game Genie code parsing | libretro adapter (`libretro/libretro.c`) | — | Host code strings and logging are adapter concerns; the core does not parse text |
| Read-time PRG substitution | Core bus (`src/bus.c` / `internal.h`) | Public API (`nesturbator_set_rom_cheats`) | Substitution must follow bank switching and be invisible to ROM identity/state |
| Cheat lifecycle | Core instance (`struct nesturbator`) | Adapter slot table | Host configuration, cleared by cartridge load/unload, kept by reset/state |
| MMC3 IRQ-to-scroll split | PPU/CPU integration test (`tests/ppu`) | MMC3 board | The board clocks the IRQ; the CPU handler writes `$2005`; the PPU renders the split |
| Native frame evidence | Private replay tooling | Runner/libretro module | Commercial bytes and captures stay private; only sanitized classification is committed |
| Qualification and release | Local CMake workflows + hosted CI | Release Please | The exact candidate identity binds local and hosted checks |

## Standard Stack

### Core

| Library / Tool | Version | Purpose | Why Standard |
|----------------|---------|---------|--------------|
| C | C17, extensions off | Core, runner, libretro adapter | Project constraint; integer-only, no new dependency |
| CMake / CTest / Ninja | CMake 3.25+; local 4.4.3, Ninja 1.13.2 | Build, presets, test registration, packaging | Existing `dev`, `ci`, `ci-msvc`, `asan`, `nofp`, `hygiene` presets |
| `libretro.h` | pinned RetroArch v1.22.2 commit | Cheat callbacks, log interface | Only vendored file; do not modify |
| In-repo `tests/check.h` | current | Self-checking C test programs | Existing test convention |
| Private replay tooling (`scene_lab.py`, `replay_scene.py`) | Python 3 standard library + FFmpeg | Native PPM/PNG dumps and clips for commercial scenes | Already used by the private playtest session; no build dependency |

### Supporting

| Tool | Version | Purpose | When to Use |
|------|---------|---------|-------------|
| Mesen2 | 2.1.1 (installed); 0.9.9 historical captures | Forced PAL/NTSC comparison for R.C. Pro-Am II | RENDER-02 evidence only; not a build dependency |
| RetroArch | owner's private host | End-to-end Game Genie check | CHEAT-01 private confirmation; the owned CI uses `libretro.host` |
| `act` | 0.2.99 | Targeted local workflow replay | Only when it answers a remaining hosted-path question; not required |
| Valgrind/Cachegrind | hosted Linux `perf` job | Instructions-per-frame gate | Hosted authority; not installed locally (probe found no `valgrind`) |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| iNES 1 always-enabled RAM | Full MMC6 submapper 1 | Correct MMC6 semantics but a separate accuracy milestone; out of scope |
| Read-time substitution | Load-time ROM patching | Load-time patching cannot enable/disable live and would break state/ROM identity |
| Adapter-only cheat handling | Core public API | The adapter cannot reach the private ROM copy; the owner approved the additive API |
| Synthetic MMC3 split test | Committed frame hash of current output | A hash of buggy output is not an oracle; hardware-derived rows are the guard |
| New dependency for Game Genie | In-repo parser | The decode is a small table and bit shuffle; no dependency is justified |

**Installation:** none. This phase adds no external package or dependency.

## Package Legitimacy Audit

This phase installs no external packages. No package-legitimacy check is required.

**Packages removed due to [SLOP] verdict:** none
**Packages flagged as suspicious [SUS]:** none

## Architecture Patterns

### System Architecture Diagram

```
                         iNES/NES2 header + PRG/CHR
                                    |
                                    v
                        validate_image (cartridge.c)
                        |  nes2 = (image[7]&0x0C)==0x08
                        |  mapper 9: trainer only (NES2 condition removed)
                        v
                        board_profile_ok (mapper 9 narrow profile)
                                    |
                                    v
                        nesturbator_load_cartridge
                        |  cart.bytes / prg / chr / prg_ram / rom_crc32
                        |  clears cheat_count
                        v
                        nesturbator__mapper_load -> mmc3_rebuild
                        |  iNES1 mapper4: map_prg_ram_8k(cart.prg_ram) always
                        |  NES2 mapper4:  $A001 bit7 enable / bit6 protect
                        v
CPU read cycle -> nesturbator__bus_read -> bus_read_data
                        |  addr >= $4020 -> nesturbator__map_cpu_read
                        |  addr >= $8000 -> nesturbator__cheat_read
                        |                    (first matching address+compare wins)
                        v
                        open_bus / data bus byte

libretro retro_cheat_set(index, enabled, code)
        |  Game Genie decode (6/8 letters)
        |  slot[index] valid/value/compare
        |  compact ascending index
        v
nesturbator_set_rom_cheats -> core table (16) -> CPU reads

MMC3 IRQ (scanline counter) -> CPU IRQ handler -> $2005 write
        -> PPU scroll latch -> rendered split row -> frame buffer
```

### Recommended Project Structure

```
src/
├── cartridge.c        # mapper 9 acceptance; iNES 1 mapper 4 RAM size
├── mapper_mmc3.c      # iNES 1 RAM workaround in mmc3_rebuild
├── bus.c              # cheat_read at the three CPU read sites
├── cheat.c            # (new) public cheat API, or place in instance.c
├── internal.h         # internal cheat entry + helper, instance table
tests/
├── core/
│   ├── test_cartridge.c      # board_rows accept/refuse rows
│   ├── test_mapper_mmc3.c    # iNES 1 RAM always-enabled + battery round-trip
│   ├── test_mapper_mmc2.c    # iNES 1 mapper 9 accept/boot, remove INVALID_INES
│   └── test_cheats.c         # (new) core cheat API/lifecycle
├── libretro/libretro_host.c  # log interface + --cheats mode
├── ppu/
│   ├── test_split_scroll.c   # existing direct-write split oracle
│   └── test_irq_split.c      # (new) MMC3 IRQ -> $2005 -> rendered split
├── mmc2_fixture.h            # add an iNES 1 variant
└── CMakeLists.txt            # register core.cheats, ppu.irq_split, libretro.cheats
libretro/libretro.c           # cheat callbacks + Game Genie parser + log
include/nesturbator.h         # cheat API + revision 18 + mapper prose
```

### Pattern 1: iNES 1 mapper 4 always-enabled PRG RAM

**What:** detect the iNES 1 format from the validated header and bypass the MMC3 `$A001` gating in `mmc3_rebuild`.

**When to use:** every iNES 1 mapper 4 image; NES 2.0 MMC3 keeps exact gating.

**Example (recommended shape):**

```c
/* src/mapper_mmc3.c, in mmc3_rebuild, replacing the current $A001 block */
const int ines1 = (nes->cart.bytes[7] & 0x0cu) != 0x08u;
if (ines1 != 0) {
    /* MMC6 boards (StarTropics) write $A001 = $F0 to enable both 512-byte
       banks. iNES 1 cannot name MMC6, so keep the 8 KiB RAM enabled and
       writable and ignore the MMC3 enable/protect bits. [NESdev MMC6] */
    nesturbator__map_prg_ram_8k(nes, nes->cart.prg_ram);
} else {
    nesturbator__map_prg_ram_8k(
        nes, (m->reg.mmc3.a001_x & 0x80u) == 0u ? nes->cart.prg_ram : NULL);
    if ((m->reg.mmc3.a001_x & 0x40u) != 0u) {
        for (uint32_t i = 8u; i < 16u; ++i)
            map->cpu_w[i] = NULL;
    }
}
```

The current gating is `nesturbator__map_prg_ram_8k(nes, (m->reg.mmc3.a001_x & 0x80u) == 0u ? nes->cart.prg_ram : NULL);` plus the `0x40` write-protect loop `[VERIFIED: src/mapper_mmc3.c:100-104]`. The `$A001` handler stores `value ^ 0x80` `[VERIFIED: src/mapper_mmc3.c:142-146]`, so the field's bit 7 means disabled and bit 6 means protected. The loader already gives every iNES 1 mapper 4 image 8 KiB of work or battery RAM `[VERIFIED: src/cartridge.c:216-221]`. `nesturbator__map_prg_ram_8k` maps `$6000-$7FFF` as one 8 KiB bank `[VERIFIED: src/internal.h:316-323]`, which covers StarTropics' `$7000-$73FF`.

### Pattern 2: Legacy iNES mapper 9 acceptance

**What:** remove only the NES 2.0 requirement; keep the narrow 128 KiB/128 KiB, no-trainer, no-RAM, submapper-0 profile.

**Example:**

```c
/* src/cartridge.c:224 */
if (mapper == 9u && layout->trainer_size != 0u)
    return 0;
```

The current line is `if (mapper == 9u && (!nes2 || layout->trainer_size != 0u))` `[VERIFIED: src/cartridge.c:224]`. The profile already requires `submapper == 0u && !chr_is_ram && prg_size == 131072u && chr_size == 131072u` `[VERIFIED: src/cartridge.c:103-106]`, and the `no_ram` gate refuses battery/RAM for mapper 9 `[VERIFIED: src/cartridge.c:84-87]`. The iNES 1 branch requires bytes 8-15 to be zero `[VERIFIED: src/cartridge.c:196-200]`, so PAL/dual-region iNES 1 images cannot sneak in. The loader's MMC2 latch/mirror init already runs for id 9 regardless of format `[VERIFIED: src/cartridge.c:373-379]`.

### Pattern 3: Read-time cheat substitution

**What:** a 16-entry table in `struct nesturbator`; a helper applies the first matching entry to a CPU read of `$8000-$FFFF`.

**Example (recommended shape):**

```c
/* src/internal.h */
struct nesturbator__cheat {
    uint16_t address;
    uint8_t value;
    uint8_t compare;
    uint8_t has_compare;
};

static inline uint8_t nesturbator__cheat_read(const struct nesturbator *nes,
                                              uint16_t addr, uint8_t value)
{
    if (nes->cheat_count != 0u && addr >= 0x8000u) {
        for (uint32_t i = 0u; i < nes->cheat_count; ++i) {
            const struct nesturbator__cheat *c = &nes->cheats[i];
            if (c->address == addr &&
                (c->has_compare == 0u || value == c->compare))
                return c->value;
        }
    }
    return value;
}
```

Call it at the three CPU read-cycle sites in `src/bus.c`:

1. `bus_read_data`, after `nesturbator__map_cpu_read(nes, addr)` for `addr >= 0x4020` `[VERIFIED: src/bus.c:118-148]`.
2. `dmc_dma`, on the DMC sample fetch `uint8_t fetched = nesturbator__map_cpu_read(nes, dmc->address);` `[VERIFIED: src/bus.c:174]`.
3. `oam_dmc_get`, on the OAM-overlap DMC fetch `dmc->sample_buffer = nesturbator__map_cpu_read(nes, dmc->address);` `[VERIFIED: src/bus.c:288]`.

Do **not** apply it to the bus-conflict read in `nesturbator__bus_write` `[VERIFIED: src/bus.c:443-451]`: that read happens inside a write cycle, not a CPU read cycle, and the owner's rule is "read-time PRG substitution on CPU read cycles". Do not apply it to PRG RAM (`$6000-$7FFF`) or to the loader's reset-vector read (cheats are cleared on load, so it cannot matter).

### Pattern 4: Game Genie decode

**What:** map six or eight letters to a 16-bit CPU address, an 8-bit value, and (for eight letters) an 8-bit compare.

**Verified algorithm** `[CITED: nesdev.org/nesgg.txt; tuxnes.sourceforge.net/gamegenie.html]`:

```
alphabet: A=0 P=1 Z=2 L=3 G=4 I=5 T=6 Y=7 E=8 O=9 X=A U=B K=C S=D V=E N=F

address = 0x8000 +
      ((n3 & 7) << 12)
    | ((n5 & 7) << 8) | ((n4 & 8) << 8)
    | ((n2 & 7) << 4) | ((n1 & 8) << 4)
    |  (n4 & 7)       |  (n3 & 8);

data (6-letter) = ((n1 & 7) << 4) | ((n0 & 8) << 4) | (n0 & 7) | (n5 & 8);
data (8-letter) = ((n1 & 7) << 4) | ((n0 & 8) << 4) | (n0 & 7) | (n7 & 8);
compare (8-letter) = ((n7 & 7) << 4) | ((n6 & 8) << 4) | (n6 & 7) | (n5 & 8);
```

Worked vectors for the tests (independent of the implementation):

| Code | Length | Address | Value | Compare |
|------|--------|---------|-------|---------|
| `SXIOPO` | 6 | `$91D9` | `$AD` | — |
| `ZEXPYGLA` | 8 | `$94A7` | `$02` | `$03` |

`SXIOPO` is the documented `SXIOPO` example (value `$AD`, address `$11D9` + `$8000`) `[CITED: nesdev.org/nesgg.txt]`. `ZEXPYGLA` is the documented 8-letter example `[CITED: tuxnes.sourceforge.net/gamegenie.html]`.

### Pattern 5: Adapter log interface and cheat callbacks

**What:** the adapter queries `RETRO_ENVIRONMENT_GET_LOG_INTERFACE` once, stores `struct retro_log_callback.log`, and uses `RETRO_LOG_WARN` for refused codes.

The vendored header defines `RETRO_ENVIRONMENT_GET_LOG_INTERFACE` as 27 `[VERIFIED: libretro/libretro.h:1243]`, `enum retro_log_level` with `RETRO_LOG_WARN` `[VERIFIED: libretro/libretro.h:4040-4056]`, and `struct retro_log_callback { retro_log_printf_t log; }` `[VERIFIED: libretro/libretro.h:4081-4089]`. The current callbacks are empty stubs `[VERIFIED: libretro/libretro.c:402-411]`:

```c
void retro_cheat_reset(void) { }
void retro_cheat_set(unsigned index, bool enabled, const char *code) { }
```

Recommended adapter state:

```c
static nesturbator_cheat cheat_slot[NESTURBATOR_CHEAT_MAX];
static uint8_t cheat_slot_valid[NESTURBATOR_CHEAT_MAX];
static retro_log_printf_t log_cb;

static void cheat_rebuild(void) {
    nesturbator_cheat table[NESTURBATOR_CHEAT_MAX];
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < NESTURBATOR_CHEAT_MAX; ++i)
        if (cheat_slot_valid[i]) table[n++] = cheat_slot[i];
    (void)nesturbator_set_rom_cheats(inst, table, n);
}
```

`retro_cheat_set` rules: `index >= NESTURBATOR_CHEAT_MAX` -> WARN and ignore; `enabled == false` -> clear the slot and rebuild; `enabled == true` -> parse, and on failure WARN and leave the slot unchanged; on success store and rebuild. `retro_cheat_reset` clears all slots and calls `nesturbator_set_rom_cheats(inst, NULL, 0)`. `retro_load_game` and `retro_unload_game` clear the adapter slots because the core clears its table on load/unload. `retro_deinit` and `retro_init` clear the slots and `log_cb`.

### Pattern 6: Synthetic MMC3 CPU-IRQ-to-scroll split test

**What:** an owned MMC3 image whose CPU IRQ handler writes `$2005`; assert the rendered split row from hardware timing and prove a wrong timing control fails.

Reusable pieces:

- `ppu_fixture_load_mmc3(0u)` builds a NES 2.0 mapper 4 image with 32 KiB PRG and 8 KiB CHR RAM and installs the board `[VERIFIED: tests/ppu/ppu_fixture.h:47-74]`.
- `test_mmc3.c` shows how to arm the counter through the board's own register decode: `$C000` latch, `$C001` reload, `$E001` enable `[VERIFIED: tests/ppu/test_mmc3.c:35-46]`.
- `test_split_scroll.c` has the independent pixel sampler (`sample()` and `expected_row()`) and the hand-derived origin model `[VERIFIED: tests/ppu/test_split_scroll.c:67-85]`.
- `nesturbator_run_frame` runs the CPU and PPU together; the test can inspect the caller's video buffer.

Recommended test program (authored bytes, no commercial code):

```asm
; main at $8000
SEI
LDA #$00
STA $C000        ; latch: derive the scanline during implementation
LDA #$00
STA $C001        ; reload
LDA #$00
STA $E001        ; enable MMC3 IRQ
CLI
loop: JMP loop

; IRQ handler at a known PRG offset
handler:
PHA
LDA #$58         ; new coarse X (or the split value chosen for the case)
STA $2005
LDA #$00
STA $2005
LDA #$00
STA $E000        ; acknowledge/disable
PLA
RTI
```

The test fills CHR/nametable/palette with rendering off (as `test_split_scroll.c` does), sets the initial scroll, runs a frame, and asserts the rows before and after the split match the sampler's expected origins. Derive the exact split row from the MMC3 counter (one clock per rendered line with BG at `$0000` and sprites at `$1000`) and the handler's cycle count; the CONTEXT leaves the precise rows to implementation. The negative control changes the `$C000` latch by one (or omits `$E001`) and asserts the split row moves or disappears, so a core that ignores the IRQ timing cannot pass. Register it as `ppu.irq_split` beside `ppu.mmc3` `[VERIFIED: tests/CMakeLists.txt:1167-1172]`.

### Pattern 7: Private native dump and reference comparison

**What:** produce native PPM/PNG frames for Shatterhand and R.C. Pro-Am II from the private replay tooling; keep every commercial byte outside Git.

- The Shatterhand recipe exists at `private/nes-playtest-2026-10-30/recipes/shatter-first-stage.json`; it runs 960 frames, presses Start, then moves right/left, captures from frame 1200 and snapshots through frame 1800 `[VERIFIED: private/nes-playtest-2026-10-30/recipes/shatter-first-stage.json:1-63]`.
- `scene_lab.py` loads the libretro module through exported callbacks, supplies bounded inputs, writes a native checkpoint and exports PNG/PPM frames, PCM and a short MP4 `[CITED: .planning/playtesting/AUTOMATION.md:8-44]`.
- `replay_scene.py` currently accepts only `jurassic`, `marble`, `nemo` and `mm3` `[VERIFIED: private/nes-playtest-2026-10-30/replay_scene.py:14-16]`. Add a private `shatter` case to the ignored catalog or invoke `scene_lab.py --core ... --rom ... --recipe ... --out ...` directly. The catalog/recipe/ROM paths stay private and ignored.
- For R.C. Pro-Am II, run the same scene in the installed Mesen2 2.1.1 build with the region override forced to NTSC and then PAL (the investigation note's 0.9.9 captures remain historical reference); compare both with the Nesturbator native dump. The investigation records the ROM metadata and the PAL hypothesis `[VERIFIED: .planning/playtesting/2026-12-10-rc-pro-am-ii-and-punch-out-investigation.md:8-50]`. The expected outcome is a bounded PAL/timing decision, not a PPU fix.

### Anti-Patterns to Avoid

- **Patching ROM bytes at load time:** breaks live enable/disable, state identity and "first match wins"; use read-time substitution.
- **Serializing the cheat table:** cheats are host configuration; the state format stays 7.
- **Clearing cheats on reset or state load:** only cartridge load/unload clear them.
- **Implementing full MMC6:** submapper 1, 1 KiB split RAM and `$8000` bit 5 are deferred.
- **Adding a PAL/region path for mapper 9:** header acceptance is separate from region support.
- **Committing a frame hash of current output as the oracle:** derive rows from hardware timing and prove a wrong timing control fails.
- **Adding a `cheats` capability key to `.info`:** the guard treats unknown capability keys as errors; describe Game Genie in the `description` prose instead.
- **Filtering cheats at the bus-conflict write read:** that is a write cycle, not a CPU read cycle.
- **Forgetting the revision is inside the API-policy hash and the state hash:** both move when the revision moves.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| iNES 1 detection | A second header parser | The validated header already in `cart.bytes` (`bytes[7] & 0x0C`) | One source of truth; the loader already computed the same bit |
| MMC6 RAM compatibility | Full MMC6 register model | The one-branch iNES 1 workaround | Owner decision; cheap to undo; full MMC6 is a separate milestone |
| Game Genie decode | An invented bit mapping | The verified alphabet/formula and the `SXIOPO`/`ZEXPYGLA` vectors | Wrong mapping silently changes the wrong address |
| Split-row oracle | A committed frame hash | `test_split_scroll.c`'s sampler + hardware timing | A hash of current output is not correctness |
| Logging | `printf`/`fprintf` directly | `RETRO_ENVIRONMENT_GET_LOG_INTERFACE` | RetroArch routes core logs; the harness can assert the level |
| Cheat identity in the state | New state fields/version | The existing `rom_crc32` and empty-table equivalence | State format 7 must not move |

**Key insight:** every piece of this phase already has a seam in the tree. The risk is not building the wrong thing; it is missing a pin that moves when the revision or the support boundary moves.

## Common Pitfalls

### Pitfall 1: The revision is inside two hashes, not one
**What goes wrong:** `NESTURBATOR_BEHAVIOUR_REVISION` is in the public declaration stream that `vector_api_policy.cmake` hashes, and in the state header at offset 16 that every `state/*` row in `tests/runner/hashes.txt` hashes. Bumping 17 -> 18 moves both.
**Why it happens:** the revision looks like a one-line macro.
**How to avoid:** after the header edit, run `cmake -DSOURCE_DIR=. -P tests/cmake/vector_api_policy.cmake` and paste the printed hash; regenerate `tests/runner/hashes.txt` from `build/ci/tests/hashes.txt` after the source settles.
**Warning signs:** `vectors.api_policy` fails with "public declaration stream changed"; `runner.write_hashes.content` fails only on `state/*` rows.

### Pitfall 2: The MMC2 support clause lives in four places
**What goes wrong:** the localized "Supported NTSC MMC2:" clause must match exactly in the `.info` description, README and public header, and `info_claims.cmake` hard-codes the expected string for `.info`/README and for the header. The self-test also has a `mmc2_clause` constant and mutation strings.
**Why it happens:** the guard is intentionally strict; changing one carrier passes locally until the guard runs.
**How to avoid:** update the `.info`, README and header clauses together, then update `nesturbator_info__support_text_mmc2`'s two expected strings and the self-test `mmc2_clause`/mutation strings. Run `libretro.info_claims` and `libretro.info_claims.self_test`.
**Warning signs:** "missing localized MMC2 support clause" or "unsupported MMC2 support clause".

### Pitfall 3: MMC6's enable bits are the high nibble
**What goes wrong:** the handoff note said `$0F`; NESdev's `HhLl xxxx` diagram puts the four enable/protect bits in bits 7-4, so `$F0` enables both 512-byte banks.
**Why it happens:** the MMC3 `$A001` layout is `RWxx xxxx`; MMC6 reuses the address with different semantics.
**How to avoid:** document `$F0` and make the iNES 1 workaround independent of the written value. Do not add an `$0F` special case.
**Warning signs:** a test that only writes `$0F` passes while StarTropics still loses names.

### Pitfall 4: `INVALID_INES` is currently an MMC2 refusal test
**What goes wrong:** `test_mapper_mmc2.c` clears the NES 2.0 bit in the fixture header and expects a refusal `[VERIFIED: tests/core/test_mapper_mmc2.c:144-146]`. After the mapper-9 change that image is a valid legacy iNES image.
**Why it happens:** the test was written when NES 2.0 was the only accepted format.
**How to avoid:** remove `INVALID_INES` from the refusal list, add a positive load/boot test for the legacy image, and keep a legacy trainer refusal case.
**Warning signs:** `core.mapper_mmc2` fails on the `INVALID_INES` row.

### Pitfall 5: Cheat substitution leaks into the wrong path
**What goes wrong:** applying the substitution in `nesturbator__map_cpu_read` covers the bus-conflict read inside a write cycle and the loader's reset-vector read, and applying it below `$8000` would touch PRG RAM.
**Why it happens:** `map_cpu_read` is the convenient choke point.
**How to avoid:** call `nesturbator__cheat_read` at the three CPU read-cycle sites in `src/bus.c`; filter `addr >= 0x8000`; leave the write-cycle read alone.
**Warning signs:** a mapper write's bus-conflict AND changes when a cheat is set.

### Pitfall 6: The adapter's slot order is not index order
**What goes wrong:** if the adapter compacts slots by insertion order rather than ascending index, "first match in index order wins" is false.
**Why it happens:** the frontend may set indices out of order.
**How to avoid:** rebuild the compact table by scanning `0..NESTURBATOR_CHEAT_MAX-1` and appending valid slots.
**Warning signs:** two codes at the same address pick the later index.

### Pitfall 7: `perf` +1% gate
**What goes wrong:** an unconditional 16-entry scan on every CPU read would add measurable instructions; the hosted `perf` job fails above +1.00% on `nesteroids`, `runner` and `M4_P256K_C256K`.
**Why it happens:** the cheat helper is on the hot read path.
**How to avoid:** keep the empty-table fast path to one `cheat_count != 0` branch; the phase's measured ROMs run with no cheats. If the hosted gate still fails, move the table behind an active flag or a function pointer set only when cheats exist.
**Warning signs:** hosted `perf` delta > +1.00% with an empty table.

### Pitfall 8: Re-pinning the wrong hashes
**What goes wrong:** the revision bump changes the `state/*` rows but not the frame/audio rows (the hash games are NROM/MMC1 and the MMC3 test ROMs are NES 2.0). Copying a stale `hashes.txt` or re-pinning frame rows by mistake obscures the real delta.
**Why it happens:** `hashes.txt` mixes frame, audio and state rows.
**How to avoid:** run `runner.write_hashes`, copy `build/ci/tests/hashes.txt`, and confirm only `state/*` rows changed.
**Warning signs:** frame hashes change for `dabg`, `nesteroids`, `rhde` or `nesrunner`.

## Code Examples

### Core cheat API declaration (recommended shape)

```c
/* include/nesturbator.h */
#define NESTURBATOR_CHEAT_MAX 16u

/* One read-time ROM substitution. address is a CPU address in $8000-$FFFF.
   value is returned for a matching read. When has_compare is 1, the read is
   substituted only if the cartridge's original byte equals compare. The table
   is host configuration: it is not part of a save state, load, reset and state
   load keep it, and cartridge load and unload clear it. An empty table changes
   no output. */
typedef struct nesturbator_cheat {
    uint32_t size;       /* in: sizeof(nesturbator_cheat) */
    uint16_t address;    /* in: CPU address $8000-$FFFF */
    uint8_t value;       /* in: byte returned for a matching read */
    uint8_t compare;     /* in: required original byte when has_compare is 1 */
    uint8_t has_compare; /* in: 1 to require the original byte equals compare */
    uint8_t reserved[3]; /* in: zero */
} nesturbator_cheat;

/* Replaces the table with count entries (count 0 clears it). Returns
   NESTURBATOR_ERR_ARGUMENT for NULL inst, a NULL cheats pointer with count
   nonzero, count above NESTURBATOR_CHEAT_MAX, an address outside $8000-$FFFF,
   or has_compare above 1; NESTURBATOR_ERR_STRUCT_SIZE for a bad size tag. A
   refused call leaves the existing table unchanged. */
nesturbator_status nesturbator_set_rom_cheats(nesturbator *inst,
                                              const nesturbator_cheat *cheats,
                                              uint32_t count);
```

### Core fixture that makes a cheat visible

```asm
; NROM 32 KiB, reset vector $8000, byte at PRG offset $11D9 is the original.
LDA $91D9        ; AD D9 91: read the byte the cheat targets
PHA
LDA #$3F
STA $2006
LDA #$00
STA $2006
PLA
STA $2007        ; backdrop = read byte
LDA #$0A
STA $2001        ; background on
loop: JMP loop
```

With the original byte `$16`, the top-left native pixel is `$16`. With `SXIOPO` (`$91D9 = $AD`), it is `$2D` (`$AD & 0x3F`). Clear the table and it returns to `$16`.

### Adapter Game Genie decode (recommended shape)

```c
static const char GG_ALPHABET[] = "APZLGITYEOXUKSVN";

static int gg_nibble(char c)
{
    const char *p = strchr(GG_ALPHABET, c);
    return p != NULL ? (int)(p - GG_ALPHABET) : -1;
}

/* Returns 1 on success, 0 on a refused code. Accepts 6 or 8 letters,
   case-insensitive, with surrounding ASCII whitespace trimmed. */
static int gg_decode(const char *code, nesturbator_cheat *out)
{
    unsigned n[8];
    size_t len;
    /* trim, uppercase, length 6 or 8, every letter in the alphabet */
    /* ... */
    uint16_t address = (uint16_t)(0x8000u |
        ((n[3] & 7u) << 12) | ((n[5] & 7u) << 8) | ((n[4] & 8u) << 8) |
        ((n[2] & 7u) << 4) | ((n[1] & 8u) << 4) | (n[4] & 7u) | (n[3] & 8u));
    uint8_t value = (uint8_t)(((n[1] & 7u) << 4) | ((n[0] & 8u) << 4) |
                              (n[0] & 7u) | ((len == 8u ? n[7] : n[5]) & 8u));
    uint8_t compare = (uint8_t)(((n[7] & 7u) << 4) | ((n[6] & 8u) << 4) |
                                (n[6] & 7u) | (n[5] & 8u));
    memset(out, 0, sizeof *out);
    out->size = (uint32_t)sizeof *out;
    out->address = address;
    out->value = value;
    out->has_compare = (uint8_t)(len == 8u);
    out->compare = compare;
    return 1;
}
```

### MMC3 iNES 1 RAM regression (test shape)

```c
/* tests/core/test_mapper_mmc3.c */
static void test_ines1_ram_always_enabled(void)
{
    /* iNES 1 mapper 4, 128 KiB PRG, 8 KiB CHR, battery */
    /* build with ines_spec: nes2 = 0, mapper = 4, battery = 1 */
    /* load; write $A001 = 0x00 (would disable in NES 2.0) */
    /* write $7000..$73FF; read back; assert persistence */
    /* write $A001 = 0xFF (would protect in NES 2.0); write/read again */
    /* assert the battery span through nesturbator_get_memory is [V=0][N=8K] */
}
```

### Mapper 9 legacy accept row (test shape)

```c
/* tests/core/test_cartridge.c, board_rows */
{"mmc2-ines1-128k", 9, 0, 0, 8, 16, 0, 0, 0, 0, OK_},
/* refuse: legacy iNES mapper 9 with a trainer is covered by a dedicated
   ines_build spec.trainer test; wrong sizes use prg_16k 4/16 or chr_8k 8. */
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| MMC3 `$A001` gating applied to every mapper 4 image | iNES 1 mapper 4 keeps 8 KiB RAM always enabled; NES 2.0 keeps exact gating | Phase 34 | StarTropics/MMC6 boards keep names; Low G Man-style NES 2.0 images still gate |
| Mapper 9 requires NES 2.0 | Mapper 9 accepts iNES 1 or NES 2.0 submapper 0 under the same narrow profile | Phase 34 | Original Punch-Out!! (Europe) iNES image boots as NTSC |
| Empty libretro cheat stubs | Game Genie 6/8-letter parsing + read-time core substitution | Phase 34 | RetroArch cheats work; 16 codes; invalid codes refused with a WARN |
| Behaviour revision 17 | Behaviour revision 18 | Phase 34 | State format 7 and ABI 1 stay; format-7 states still load |

**Deprecated/outdated:**
- The roadmap's older "prefer no API change" note is superseded by the owner's approval of the additive cheat API.
- The handoff note's MMC6 `$0F` value is wrong; the enables are the high nibble (`$F0`).
- The stale "PAL shipped" product-roadmap claim is a planning-record issue, not a v15 scope item; do not treat v8 as present in mainline.

## Assumptions Log

> Claims tagged `[ASSUMED]` in this research. The planner and discuss-phase use this
> table to identify decisions that need confirmation before execution.

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The exact `nesturbator_cheat` struct layout and function signature are the recommended shape; the owner approved the names, not the field layout | Cheat API | Planner locks a slightly different layout; no user impact if the names and semantics hold |
| A2 | The cheat branch's empty-table overhead stays under the hosted +1.00% `perf` gate | Qualification | Hosted `perf` fails; mitigate by gating the helper or optimizing |
| A3 | The AccuracyCoin report digest changes with the revision metadata but the target rows do not | Qualification | Campaign activation needs a fresh report/disposition; the plan already runs it |
| A4 | The R.C. Pro-Am II artifacts are PAL timing, not a PPU fault | RENDER-02 | The evidence task must classify; do not change the PPU without isolation |
| A5 | The Shatterhand seam is host presentation, not an accumulating core split | RENDER-01 | The native dump and synthetic test classify it; a fixed wrong row would be a core fault |
| A6 | The exact split rows and wrong-timing control values are derived during implementation | RENDER-01 | The test may need iteration; the CONTEXT explicitly leaves the rows to implementation |
| A7 | The adapter should accept lowercase and surrounding whitespace, but not hyphens | Cheat parser | A host that stores hyphenated codes would be refused; document the accepted form |
| A8 | The `state/*` hashes change only because the revision is at offset 16; no frame/audio hash changes | Qualification | A hash game unexpectedly uses iNES 1 mapper 4 and writes `$A001`; inspect the delta |

## Open Questions (RESOLVED)

1. **Exact `nesturbator_cheat` field layout**
   - What we know: the owner approved `nesturbator_set_rom_cheats`, `nesturbator_cheat` and `NESTURBATOR_CHEAT_MAX` (16); the struct needs address, value, compare and a compare-enable.
   - What's unclear: whether the planner prefers a separate `has_compare` byte (recommended) or a flags byte.
   - Recommendation: lock the 12-byte layout above; it is C17, memset-friendly and size-tagged.
   - Resolution: Plan 02 locks the 12-byte `size`/`address`/`value`/`compare`/`has_compare`/`reserved[3]` layout.

2. **Cheat filtering at the DMC fetch sites**
   - What we know: the CPU read-cycle sites are `bus_read_data`, the DMC sample fetch and the OAM-overlap DMC fetch; the bus-conflict read is a write cycle.
   - What's unclear: whether the owner wants DMC fetches substituted (hardware would).
   - Recommendation: apply the helper at all three read-cycle sites; document it; add a DMC-specific test only if a real title needs it.
   - Resolution: Plan 02 applies the helper at all three read-cycle sites and covers the DMC and OAM-overlap fetches.

3. **Code spelling accepted by the adapter**
   - What we know: Game Genie codes are 6 or 8 letters from `APZLGITYEOXUKSVN`.
   - What's unclear: whether RetroArch stores them with hyphens/spaces.
   - Recommendation: trim ASCII whitespace, uppercase, reject anything else; log a WARN with the index.
   - Resolution: Plan 03 trims ASCII whitespace, uppercases, rejects anything else and logs a WARN with the index.

4. **Exact MMC3 split rows**
   - What we know: the MMC3 counter clocks once per rendered line with BG at `$0000` and sprites at `$1000`; the handler's `$2005` write lands a few CPU cycles later.
   - What's unclear: the exact first affected row for the chosen latch.
   - Recommendation: derive it during implementation from the counter and handler cycle count; assert it and prove the wrong-latch control fails.
   - Resolution: Plan 04 derives the rows during implementation from the counter and handler cycle count and proves the wrong-timing control fails.

5. **R.C. Pro-Am II classification**
   - What we know: the ROM is iNES 1 mapper 7 (AxROM), 256 KiB PRG, CHR RAM, no region bit; the current core is NTSC-only.
   - What's unclear: whether Mesen's PAL override reproduces/removes the artifacts.
   - Recommendation: run the controlled comparison before any PPU claim; record a bounded PAL/timing decision.
   - Resolution: Plan 04 runs the controlled comparison and records a bounded PAL/timing decision without a PPU claim.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| CMake | All builds/tests | ✓ | 4.4.3 | — |
| Ninja | Build | ✓ | 1.13.2 | — |
| CTest / CPack | Test/package | ✓ | 4.4.3 | — |
| Python 3 | Private replay tooling | ✓ | 3.15.2 | — |
| FFmpeg | Private clips | ✓ | 8.0.1 | PPM/PNG frames without clips |
| `act` | Optional local workflow replay | ✓ | 0.2.99 | Skip; use hosted CI |
| Valgrind/Cachegrind | Hosted `perf` gate | ✗ | — | Hosted Linux `perf` job is the authority |
| Mesen | RENDER-02 reference | ✓ (Mesen2 2.1.1 installed) | 2.1.1 | Mesen 0.9.9 historical captures in the investigation note; live comparison uses the installed build |
| RetroArch | CHEAT-01 private confirmation | ✗ (not on PATH) | owner's private host | The owned `libretro.host --cheats` test is the CI proof |

**Missing dependencies with no fallback:** none for the owned build/test path.

**Missing dependencies with fallback:**
- Valgrind/Cachegrind: the hosted `perf` job measures instructions per frame; do not install locally.
- RetroArch: private host confirmation; the owned CI uses `libretro.host` and the runner. Mesen2 2.1.1 is installed locally for the RENDER-02 live comparison.

## Security Domain

`security_enforcement` is `false` in `.planning/config.json`, so no ASVS section is required. The phase adds no network, file-format or authentication surface; the only parsing is the bounded Game Genie string in the adapter, which must reject unknown characters and lengths with a WARN and no state change.

## Verbatim Pin Inventory

The discrete values the planner must change together, quoted from the files read this session. Line ranges are the source-of-truth locations.

| File:lines | Verbatim value |
|---|---|
| `include/nesturbator.h:54` | `#define NESTURBATOR_ABI_VERSION 1` |
| `include/nesturbator.h:123` | `#define NESTURBATOR_BEHAVIOUR_REVISION 17` |
| `include/nesturbator.h:149` | `#define NESTURBATOR_STATE_FORMAT_VERSION 7` |
| `src/cartridge.c:166` | `nes2 = (image[7] & 0x0cu) == 0x08u;` |
| `src/cartridge.c:224` | `if (mapper == 9u && (!nes2 || layout->trainer_size != 0u))` |
| `src/cartridge.c:103-106` | `return submapper == 0u && !chr_is_ram && prg_size == 131072u && chr_size == 131072u;` |
| `src/cartridge.c:216-221` | `if (mapper == 4u) { if ((image[6] & 2u) != 0u) layout->ram_nv = 8192u; else layout->ram_work = 8192u; }` |
| `src/mapper_mmc3.c:100` | `nesturbator__map_prg_ram_8k(nes, (m->reg.mmc3.a001_x & 0x80u) == 0u ? nes->cart.prg_ram : NULL);` |
| `src/mapper_mmc3.c:145` | `m->reg.mmc3.a001_x = (uint8_t)(value ^ 0x80u);` |
| `src/internal.h:316-323` | `nesturbator__map_prg_ram_8k` maps `$6000-$7FFF` as one 8 KiB bank, NULL pages when `ram_8k` is NULL |
| `src/bus.c:122` | `nes->bus.open_bus = nesturbator__map_cpu_read(nes, addr);` |
| `src/bus.c:174` | `uint8_t fetched = nesturbator__map_cpu_read(nes, dmc->address);` |
| `src/bus.c:288` | `dmc->sample_buffer = nesturbator__map_cpu_read(nes, dmc->address);` |
| `src/bus.c:446` | `v = (uint8_t)(value & nesturbator__map_cpu_read(nes, addr));` (write-cycle bus-conflict read; exclude) |
| `src/state.c:535` | `put_le(b + H_BEHAVIOUR, NESTURBATOR_BEHAVIOUR_REVISION, 4u);` |
| `libretro/libretro.c:402-411` | `void retro_cheat_reset(void) { }` / `void retro_cheat_set(unsigned index, bool enabled, const char *code) { ... }` (empty stubs) |
| `libretro/libretro.h:1243` | `#define RETRO_ENVIRONMENT_GET_LOG_INTERFACE 27` |
| `libretro/libretro.h:4049` | `RETRO_LOG_WARN,` |
| `libretro/libretro.h:4081-4089` | `struct retro_log_callback { retro_log_printf_t log; };` |
| `tests/core/test_cartridge.c:353` | `{"mmc2-nes2-128k", 9, 1, 0, 8, 16, 0, 0, 0, 0, OK_},` |
| `tests/core/test_mapper_mmc2.c:144-146` | `case INVALID_INES: out[7] &= 0xf3u; break;` |
| `tests/mmc2_fixture.h:67-69` | `spec.nes2 = 1u; spec.mapper = 9u; spec.submapper = 0u;` |
| `tests/ppu/ppu_fixture.h:56-66` | `spec.nes2 = 1u; spec.mapper = 4u; spec.submapper = submapper; spec.prg_16k = 2u; spec.chr_8k = 0u;` |
| `tests/ppu/test_split_scroll.c:67-85` | `static uint16_t sample(unsigned px, unsigned py)` (independent pixel sampler) |
| `tests/ppu/test_mmc3.c:35-46` | `arm_counter` writes `$C000`/`$C001` through `nes->map.ops.cpu_write` |
| `tests/CMakeLists.txt:958` | `add_test(NAME ${name} COMMAND ${name} ${ARGN})` |
| `tests/CMakeLists.txt:1167-1172` | `add_executable(ppu.mmc3 ppu/test_mmc3.c)` ... `add_test(NAME ppu.mmc3 COMMAND ppu.mmc3)` |
| `tests/CMakeLists.txt:1799-1812` | `add_executable(libretro.host libretro/libretro_host.c ...)` ... `add_test(NAME libretro.host ...)` |
| `tests/cmake/vector_api_policy.cmake:6` | `set(PHASE8_DECLARATIONS_SHA256 "f691eb7ae105b7274c21ef43fe47bd6de77a2c0862151a08f354cc3c78b29382")` |
| `tests/cmake/info_claims.cmake:276-280` | `.info`/README expected: `Supported NTSC MMC2: mapper 9, NES 2.0 submapper 0 only; exactly 128 KiB PRG and CHR ROM; no trainer, RAM or four-screen` |
| `tests/cmake/info_claims.cmake:276-280` | header expected: `Supported NTSC MMC2: mapper 9, NES 2-format submapper 0 only, 128 KiB PRG and CHR ROM, with no trainer, RAM or four-screen` |
| `tests/cmake/info_claims.cmake:560-562` | `set(support_clause "Supported NTSC MMC3: mapper 4, submappers 0/4; MMC6=no; four-screen=no.")` and the MMC2 clause constants |
| `tests/cmake/provider_profile.cmake:1017-1019` | `"abi":1,"behaviour_revision":17,"state_format":7` / `"abi":1,"behaviour_revision":17` |
| `tests/cmake/provider_profile.cmake:1041` | `"header_version.behaviour_revision|18|runtime.header_version.behaviour_revision:"` |
| `tests/cmake/provider_profile.cmake:1149` | `"compatibility.behaviour_revision|18|compatibility.behaviour_revision"` |
| `tests/cmake/provider_receipt.cmake:4806` | `pr_json_set("${json}" compatibility.behaviour_revision 16 json)` |
| `tests/cmake/provider_receipt.cmake:5323` | `"number_type|compatibility.behaviour_revision|\"17\"|metadata-mismatch"` |
| `tests/cmake/provider_receipt.cmake:5329` | `"metadata|compatibility.behaviour_revision|18|metadata-mismatch"` |
| `tests/runner/hashes.txt:108-114` | `state/m4tkrom 0 ... sha256 f964881b...` ... `state_format 7` (all `state/*` rows carry the revision at offset 16) |
| `docs/provider-ntsc.json:10-12` | `"abi": 1, "behaviour_revision": 17, "state_format": 7` |
| `docs/provider-ntsc.md:35` | `The qualified compatibility values are ABI 1, behavior revision 17 and native state format 7.` |
| `docs/api.md:25` | `This source uses ABI 1, behavior 17 and state format 7;` |
| `docs/nrom-gameplay.md:6` | `behavior revision 17, native state format 7` |
| `README.md:10` | `revision 17. The library and runner expose save states` |
| `README.md:32` | `The behaviour revision is 17:` |
| `README.md:1406` | `The current state format is 7 and the behavior revision is 17.` |
| `README.md:1743` | `mapper 9 requires NES 2.0 submapper 0, exactly 128 KiB PRG and CHR ROM, and no trainer or RAM` |
| `README.md:1770` | `Supported NTSC MMC2: mapper 9, NES 2.0 submapper 0 only; exactly 128 KiB PRG and CHR ROM; no trainer, RAM or four-screen.` |
| `runner/main.c:102` | `"  --rom FILE           load mapper 0, 1, 2, 3, 4 or 7; NES 2.0 mapper 9/submapper 0 only\n"` |
| `libretro/nesturbator_libretro.info:24` | the `description` carrying both `Supported NTSC MMC3: ...` and `Supported NTSC MMC2: ...` clauses |

## Sources

### Primary (HIGH confidence)
- `src/cartridge.c` — loader validation, mapper 9 profile, iNES 1 mapper 4 RAM, MMC2 init.
- `src/mapper_mmc3.c` — `$A001` decode and rebuild gating.
- `src/bus.c` — CPU read-cycle sites and the bus-conflict write read.
- `src/internal.h` — instance layout, page-table helpers, `nesturbator__map_cpu_read`.
- `src/state.c` — state header revision at offset 16.
- `include/nesturbator.h` — ABI 1, behaviour revision 17, state format 7, mapper prose.
- `libretro/libretro.c`, `libretro/libretro.h` — cheat stubs, log interface, cheat callbacks.
- `tests/core/test_cartridge.c`, `tests/core/test_mapper_mmc2.c`, `tests/core/test_mapper_mmc3.c` — existing accept/refuse and board tests.
- `tests/mmc2_fixture.h`, `tests/ines.h`, `tests/ppu/ppu_fixture.h`, `tests/ppu/test_split_scroll.c`, `tests/ppu/test_mmc3.c` — reusable fixtures and samplers.
- `tests/libretro/libretro_host.c`, `tests/CMakeLists.txt` — harness and registration.
- `tests/cmake/info_claims.cmake`, `tests/cmake/vector_api_policy.cmake`, `tests/cmake/provider_profile.cmake`, `tests/cmake/provider_receipt.cmake` — pin inventory.
- `tests/runner/hashes.txt`, `tests/cmake/hash_keys.cmake` — state hash inventory.
- `.planning/workstreams/mmc2/milestones/v14-phases/33-bounded-oam-evaluation-accuracy/33-QUALIFICATION.md`, `33-CI-TIMINGS.md`, `33-HOSTED.md`, `33-RELEASE.md` — qualification/release precedent.
- `.planning/playtesting/2026-12-10-steam-deck-handoff-investigation.md`, `2026-12-10-rc-pro-am-ii-and-punch-out-investigation.md`, `AUTOMATION.md` — evidence and workflow.
- NESdev Wiki "MMC6" — `$A001` is `HhLl xxxx`, high-nibble enables; `$F0` enables both banks. `[CITED: https://www.nesdev.org/wiki/MMC6]`
- NESdev `nesgg.txt` — Game Genie alphabet, bit mapping and `SXIOPO` example. `[CITED: https://www.nesdev.org/nesgg.txt]`

### Secondary (MEDIUM confidence)
- `tuxnes.sourceforge.net/gamegenie.html` — the same Game Genie decode formula and the `GOSSIP`/`ZEXPYGLA` examples.
- NESdev Wiki "MMC3" — MMC3 `$A001` `RWxx xxxx`, iNES 1 ambiguity and the StarTropics always-writable workaround. `[CITED: https://www.nesdev.org/wiki/MMC3]`

### Tertiary (LOW confidence)
- The R.C. Pro-Am II PAL hypothesis and the Shatterhand host-presentation hypothesis are evidence-backed hypotheses, not measurements, until the native/reference comparison runs.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — no new dependencies; every tool is already in the tree.
- Architecture: HIGH — the call flow and seams were read directly from the source.
- Cartridge fixes: HIGH — the loader/board code and the hardware register facts are verified.
- Cheat API: HIGH for the semantics and lifecycle; MEDIUM for the exact struct layout (planner to lock).
- Game Genie decode: HIGH — two independent sources agree and the `SXIOPO` vector checks out.
- Rendering classification: MEDIUM — the synthetic test is implementable; the two commercial classifications need the private evidence.
- Qualification: HIGH for the command/precedent; MEDIUM for the `perf` overhead and the AccuracyCoin digest delta until measured.

**Research date:** 2026-12-10
**Valid until:** 2027-01-09 (30 days; the repository and hardware facts are stable, the hosted-run identities are point-in-time).
