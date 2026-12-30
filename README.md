# nesturbator

A NES emulator core in C: a library you can embed, a headless runner for
automation, and a libretro adapter.

## Download

<!-- x-release-please-start-version -->

**Released version v0.1.56.**
[Open the release downloads](https://github.com/szTheory/nesturbator/releases/tag/v0.1.56).

<!-- x-release-please-end -->

Under **Assets**, choose the ZIP for your operating system and architecture
(Linux, macOS, or Windows, on x64 or arm64).

| ZIP component | Use it for |
| --- | --- |
| `library` | [Embed the C library](#using-the-library) in your application. |
| `runner` | [Run games headlessly](#the-runner) for scripting or testing. |
| `libretro` | [Load the core in RetroArch](#the-libretro-core) or another libretro frontend. |

See [archive contents and installation](#downloads-and-archives) and
[release history](CHANGELOG.md).

## Load a cartridge

- **NTSC** supports bounded iNES 1.0 and NES 2.0 profiles for mappers
  0 (NROM), 1 (MMC1), 2 (UxROM), 3 (CNROM), 4 (MMC3), 5 (MMC5), 7 (AxROM),
  9 (MMC2), 11 (Color Dreams), 23 (VRC2/VRC4), 33 (TC0190), 37 and 47 (MMC3
  multicarts), 66 (GxROM), 69 (Sunsoft FME-7), 71 (Camerica), 79 (NINA-003-006),
  87 (J87), 118 (TxSROM) and 119 (TQROM). In C, use
  `nesturbator_load_cartridge` for the ordinary NTSC path. Check the [board and layout limits](#the-runner) for your image.
  Tests show that the boards for mappers 37, 47, 69, 71, 118 and 119 load and
  follow their documented behaviour; no particular commercial game on them is
  claimed to play until it has been measured.
- **PAL** supports mapper/submapper pairs 0/0, 1/0, 2/0, 2/1, 3/0, 3/1,
  4/0, 5/0, 7/0, 9/0, 11/0, 11/1, 11/2, 37/0, 66/0, 69/0, 71/0, 71/1, 79/0, 87/0,
  118/0 and 119/0,
  subject to the same board and layout checks. In C, call
  `nesturbator_load_cartridge_region` with a PAL preference or Auto for an
  explicitly PAL image. See [regional cartridge admission](#regional-cartridge-admission)
  for metadata rules, preference conflicts, and Dendy refusal.
- **Sunsoft 5B (FC-GMK)** is an explicit NTSC selection for the
  [bounded mapper 69 cartridge profile](#sunsoft-5b-fc-gmk), the one that plays
  the 5B's sound. The other [mapper 69 cartridges](#sunsoft-fme-7-mapper-69)
  load on the default board.

The runner (`--region auto|ntsc|pal`) and RetroArch (**Region preference**)
default to Auto. An explicit choice always wins. Otherwise Auto reads a
single-region NES 2.0 declaration, then the content's base name, then NTSC.
Only the base name is read, and a group that mixes a PAL name with another
region, such as `(USA, Europe)` or `(World)`, stays NTSC. When a name-picked
PAL cannot load, the game runs as it did before at NTSC and one notice says so.
[How the region is chosen](#how-the-region-is-chosen) gives the exact rules.
RetroArch applies the preference the next time it loads content.

### How the region is chosen

The runner and the libretro adapter choose the preference before they call the
loader, so both pick the same region for the same content. Under Auto they use
this order:

1. An explicit choice: RetroArch's **Region preference** set to NTSC or PAL, or
   the runner's `--region ntsc` or `--region pal`.
2. A NES 2.0 header that declares a single region, timing 0 (NTSC) or 1 (PAL).
3. The content's base name.
4. NTSC.

The library itself does not guess. It maps Auto to NTSC for legacy iNES and
multi-region images, and the hosts pass the preference above before the call.
An iNES 1 header has no region declaration, so for a legacy image the region
comes from an explicit choice or the base name; no header bit selects it. An
`(Europe)`-named MMC5 release is selected as PAL by Auto (`source=name`); the
explicit `--region pal` or RetroArch **Region preference = PAL** selects it as
`source=option`, which is the contract that survives a rename.

Under Auto the FC-GMK board does not consult the name. A legacy iNES image
keeps its NTSC profile and reports `source=default`. A NES 2.0 single-region
header reports `source=header`: timing 0 runs NTSC and timing 1 runs PAL. A
dual-region NES 2.0 timing 2 image is refused under Auto because the board has
no pin-92 strap to choose a region; select NTSC explicitly to run it.

Only the base name is read: the last path component with the extension removed,
compared case-insensitively. A folder named `(Europe)` is ignored. A
parenthesised group marks a PAL game when every comma-separated token in that
group is one of Europe, Australia, France, Germany, Italy, Netherlands, Spain,
Sweden, PAL or E. For example:

- `Game (Europe).nes` and `Game (Europe) (En,Fr,De).nes` run PAL.
- `Game (USA, Europe).nes`, `Game (World).nes` and `Game (Japan, Europe).nes`
  run NTSC, because not every token in the group is a PAL token.
- Language groups such as `(En,Fr,De)` are ignored; they are not region tokens.

For a game inside a zip, the name of the file inside the archive is used, not
the archive's own name.

The runner reports why it chose the region as `source=option`,
`source=header`, `source=name` or `source=default` on its `--info` line, with
the loaded mapper beside it. The adapter reports the region through the libretro
region query and shows no message for a choice that works.

When the name selects PAL but the cartridge cannot load that way, it runs as it
did before at NTSC and one notice says so. In the runner the notice is one line
on standard error; in RetroArch it is one warning-level on-screen message.

## Save compatibility

The current implementation uses ABI 1, behavior revision 32, and native snapshot state format 17.
A snapshot must match the loaded ROM, mapper/submapper, selected board and resolved region.
The core refuses formats 1 through 16 and provides no converter. A snapshot records the
behavior revision that wrote it. A load requires the same state format but does not compare
the behavior revision. Resume older formats with the version that wrote them and save in-game
before upgrading, where the game supports battery saves.

[Battery saves](#battery-saves) are cartridge RAM files managed by the host.
Back them up separately. Restoring a [native snapshot](#save-states) can
restore older battery RAM along with the rest of the machine.

For timing and conformance details, see the
[emulation and verification notes](#emulation-and-verification-notes).

## Emulation and verification notes

The published v17 milestone was NTSC-only, with ABI 1, state format 11 and
behavior revision 23. The subsequent PAL release added region reporting,
PAL CPU/PPU clocks, exact 48 kHz PCM, PAL APU frame-counter sequencing and
PAL noise/DMC rate tables. Deferred PAL PPU address writes advance in
ten-tick dots. Regular PAL DMC requests use the source-derived opcode/SYNC
halt model. Later held bus addresses and PAL abort and reload edge details
remain uncertain. Runner and libretro color conversion select the named
NESdev 2C07 display model for loaded PAL games.

v17 added these PPU behaviours:

- `$2004` reads follow the sprite-memory activity for the current rendering phase;
  rendering-time writes store nothing and step OAMADDR.
- Eight sprite output units keep counting while rendering is off, but hold their
  pattern bits; they re-arm at dot 339 only when rendering is on.
- The pre-render line does not clear or evaluate sprites. Its stale secondary OAM
  can draw on line 0, but the unwrapped range check does not draw a hidden Y=`$FF`
  sprite. On an odd frame the dot-340 skip draws each unit's first pixel at x=0
  and leaves its other seven pixels in place; the AccuracyCoin comment disagrees,
  and no row distinguishes the two descriptions.
- Turning rendering off schedules one OAM corruption when rendering resumes.
  AccuracyCoin pins the outcomes only for landing dots 7, 9 and 10; other landing
  dots and the inferred seed bands follow the cited hardware notes, which the
  owned model tests cannot independently validate.
- While rendering, `$2007` returns the old buffer immediately outside palette
  space. Palette reads return the palette byte immediately. The buffer loads
  four dots after the CPU read ends, when coarse X and Y increment. That timing
  comes from AccuracyCoin's text and key. On an address dot, the old pin byte stays in the ALE latch and the
  core fills the buffer from memory as the ROM describes, though its author says
  the reason is uncertain. Hardware's address-dot byte is analog; the core uses
  a deterministic value. Rendering-time writes remain immediate as a deliberate
  limit.

AccuracyCoin's `$2007 Stress Test` and `ALE + Read` rows both report `0x01`.
The library and runner expose save states
(`nesturbator_save_state`, `--state-at-frame`, `--load-state`, `--hash-state`),
rewind and run-ahead in RetroArch (the core declares the `deterministic` save state level), a
runner stop contract (SIGINT and SIGTERM, Ctrl+C and Ctrl+Break finish the frame and the save,
and an exit table), frame timing (`--bench`, `--bench-state`) and a `perf` gate that fails a pull
request whose per-frame instruction count rises by more than 1%. A policy still forbids any
registered test to skip. The 6502 core matches the public
65x02 test vectors on every opcode and bus cycle. The library, runner and
libretro core accept bounded iNES 1.0 and NES 2.0 images for mapper 0 (NROM,
16 or 32 KiB PRG), mapper 1 (MMC1, with battery saves; see below) and mapper 2 (UxROM), with 8 KiB CHR ROM or declared CHR RAM, mapper 3 (CNROM, 8 to 32 KiB CHR ROM), mapper 4 (MMC3; see below), mapper 5 (MMC5; see below), mapper 7 (AxROM, CHR RAM) and the bounded mapper 9 profile; the PPU renders backgrounds
and evaluated sprites, including palette priority, flips, 8x16 selection,
clipping, sprite-zero hit and the eight-sprite limit. The pre-render line does
not evaluate: its fetch loads stale secondary OAM, so framebuffer row 0 can show a
stale sprite but not a hidden Y=$FF one. After eight sprites
are selected, the 2C02's ninth-sprite search advances the sprite index and the
byte offset together without carry, so it can set sprite overflow from a
tile, attribute or X byte; an in-range Y skipped by that scan does not set it.
Overflow remains in PPU status until pre-render dot 1. The first eight
sprites are copied one byte per odd/even OAM pair, so their final X bytes are
copied before the ninth Y comparison at dot 130; `$2002` reads before that
comparison still see overflow clear. This is
not full game compatibility: cartridges load through a per-board mapper
interface (page tables, a four-entry nametable map, a CPU-cycle-stamped write
hook, a mapper IRQ ORed with the APU's, and PPU A12 edges reported to the
board), with the boards listed under [Load a cartridge](#load-a-cartridge). Revision 23 changed rendering-time `$2007` reads to use the delayed buffer load described below. Revision 22 draws sprites with eight output units whose counters keep counting while rendering is off, whose pattern bits (and the background shift registers) hold while rendering is off, and which re-arm at dot 339 only while rendering is on, which AccuracyCoin's Stale Sprite Shift Regs and Stale BG Shift Registers rows check. The pre-render line neither clears nor evaluates secondary OAM: its sprite fetch loads whatever secondary OAM holds, range-testing it on the low eight bits of the line without wrapping, so line 0 can show a stale sprite but not a hidden Y=$FF one, and dot 65 of every rendering line clears the sprite-zero flag so a stale flag cannot make a hit. Secondary OAM powers on holding `$FF` (the real power-on contents are undocumented, so this follows what the clear writes), which means rendering first enabled during the first vblank draws nothing on line 0 and, in 8x16 mode, fetches tile `$FF` on the first pre-render line, so an MMC3 sees the A12 rise there. A `$2004` read on dots 65-256 of the pre-render line returns the secondary-OAM byte at the counter, a model choice because no source states it. On an odd frame the skipped dot 340 leaves every unit drawing at dot 1 of line 0, so each unit's first pixel is drawn at x=0 and its other seven pixels stay in place (NESdev forum t=26291); the AccuracyCoin ROM comment says they shift left by one pixel, the two sources disagree, no AccuracyCoin row tells them apart, and the forum's hardware analysis is followed, which is a residual uncertainty. Turning rendering off on a visible line or the pre-render line leaves a pending OAM corruption: on the first rendering dot after it is back on, OAM row 0 (bytes 0-7) is copied over OAM row `seed` and secondary-OAM byte 0 over byte `seed`, once. The seed is the secondary-OAM address counter when the delayed $2001 change lands, counting the landing dot's own step (alignments 1 and 2, with the three-dot delay: a write on dot 7 lands on dot 10 and corrupts row 5, and AccuracyCoin lists rows 3, 4 and 5 for landing dots 7, 9 and 10). In dots 1-64 it is the clear's address (0 on dot 1, one more on each even dot); in dots 65-256 that address rounded up to a multiple of 4 (a copy on the landing dot itself is not counted, an inference with no source); in dots 257-320 the fetch loop's address; in dots 321-340 and 0 the plain address, which is 0, so nothing changes (recalled on NESdev forum t=24239, low-medium confidence). The source row is row 0 in every band, as the AccuracyCoin comment says; the NESdev Errata says "OAM1ADDR row", which differs only past row 0 in dots 65-256, and no row asserts it. A change in vblank, a change that is undone inside the three-dot delay, and the instant of the disable corrupt nothing, and a soft reset clears a pending corruption. OAMADDR and palette memory are not changed by it, and no $2003-write corruption is modelled. AccuracyCoin's OAM Corruption reports 0x01, but the ROM exercises only landing dots 7, 9 and 10, so every other landing dot, the rest of the dots 1-64 band and all of the later bands included, rests on the notes above and is an inference. The owned tests compare the core with a model written from the same notes, so they catch a slip in the code and cannot tell a wrong inference from a right one. Revision 21: sprite evaluation keeps walking primary OAM after all 64 entries, reading secondary OAM and writing nothing; secondary OAM is cleared one byte at a time on dots 1-64; a missed Y is left in secondary OAM; the ninth-sprite search advances the sprite index and byte offset together without carry and realigns after its third overflow read when that byte is out of range (an assumption); attribute bytes lose bits 2-4 on their way into secondary OAM; and a line with rendering disabled sets no sprite overflow flag. Revision 21 also changes what a `$2004` read returns while rendering, on visible lines and the pre-render line: `$FF` on dots 1-64, the byte on the sprite evaluation bus on dots 65-256, the secondary-OAM byte of the sprite being fetched on dots 257-320 (Y, tile, attributes, then X for five dots), and the byte at the secondary-OAM address on dots 321-340 and dot 0. With rendering off, and on lines 240-260, it returns primary OAM at OAMADDR with attribute bits 2-4 zero. A `$2004` write while rendering, from the CPU or from OAM DMA, stores nothing and sets OAMADDR to `(OAMADDR + 4) & 0xFC`. Sprite evaluation takes OAMADDR once, at dot 65: a later change does not move the walk, and OAMADDR does not follow it, which is a limit of this model. The sprite fetch range-tests whatever secondary OAM holds, so if rendering goes off during the clear, the secondary-OAM bytes it had not reached are range-tested and drawn (revision 22; source NESdev forum t=26291; no console test of a partial clear is known, and revision 21 had dropped those sprites as a model choice). An empty sprite slot still makes its dummy pattern fetch, with the row taken from secondary OAM, where the first empty slot holds sprite 63's Y; in 8x16 mode the fetch can read tile `$FE`, which switches the MMC2's `$1000` bank. Revision 21 came with state format 9, so save states from earlier releases do not load. Revision 20: the five unstable `SH*` stores drop the `reg & (H + 1)` AND when DMC DMA or an aborted halt stalls the dummy read, storing the register value while the page-cross high byte stays `reg & (H + 1)`, and the halt is recorded in the serialized `halted_in_read` field. Revision 19: the internal data-bus latch sits beside the external open-bus latch, `$4015` reads use the internal latch and do not drive the external bus, CPU reads and writes update both latches, an OAM DMA source read updates both latches while a DMC memory get updates the external latch only (the DMC internal latch keeps the parked read's value), the OAM and DMC activation decode uses the parked CPU address high bits with the source address low five bits, and the controller latches on the `$4016` bit-0-high write on the PUT phase. Revision 18: iNES 1 mapper 4 images keep their 8 KiB PRG RAM enabled and writable regardless of $A001. Revision 17: the corrected primary OAM address walk re-tests the copied X byte and applies the exact full-OAM2 carry, a five-bit secondary-OAM address counter and overflow latch freeze fetches on OAM2[0], a rendering-active `$2004` read during dots 321-340 returns that secondary-OAM byte, and a `$2001` rendering-enable change takes effect after the documented three-dot delay. Revision 16: the DMC reader stop one CPU clock before the reload boundary pre-arms the ordinary four-cycle PUT reload instead of cancelling it, and only a write whose own cycle is the abort's halt clock suppresses the two-or-three-clock aborted halt. Revision 15: the OAM DMA arbiter takes its source and destination slots from the global APU get/put phase, removing a locally started alternation and a tick-parity alignment that could shift a transfer by a half cycle. Revision 14 makes the DMC output unit clock continuous silent eight-bit cycles when the sample buffer is empty, so silence gates the DAC and not the bit counter, and a byte fetched by a DMC memory get is not visible to the immediately following output edge; a non-looping last byte then takes the same one-shot aborted halt as an explicit stop, fetches no phantom second byte and keeps the DMC IRQ, with the early-G ordering keeping the pinned Loop3 offsets 8/9 at 0. Revision 13 makes a DMC sample fetch use the split register decode, so a fetch ending `$15`-`$17` hits `$4015`-`$4017` while the CPU is parked in `$4000`-`$401F`. Reading `$4015` clears the frame IRQ without driving the external bus; `$4016`/`$4017` clock one controller and merge the fetched byte's D5-D7 into the open bus. Revision 12 adds the DMC reader stop two or three CPU clocks before the reload boundary, leaving one halted read with no sample fetch that a CPU write suppresses. Revision 11 makes DMC DMA during OAM DMA take an OAM get slot and cost two cycles in the interior (one or three at the end) instead of a full independent steal, while every OAM byte still transfers once and in order. Revision 10 adds a watched MMC2 pattern read that returns the selected byte before switching its CHR latch. Revision 9 retains accepted IRQs at the instruction poll; revision 8 captures rising edges on the derived PPU NMI line, and instruction-specific poll cycles decide when a captured request is serviced. A captured request survives later line deassertion. `$2002` samples bit 7 at M2 rise and the remaining status bits at M2 fall. Revision 7 clears OAMADDR during sprite tile loading
(dots 257-320 while rendering) and sprite evaluation starts at OAMADDR, so the first sprite
evaluated acts as sprite 0 wherever it sits in OAM; this changes the frames of programs that
leave OAMADDR nonzero while rendering. Revision 6's PPUCTRL NMI edge
changed the frames of games that rewrite `$2000` inside their NMI handler
(revision 5's PPU fetch pipeline changed the frames of games that write the
scroll or PPUCTRL while rendering). Mid-frame scroll writes render as on
the console, which a split-scroll test shows scanline by scanline.
With no cartridge, the fixed test card and silence remain available. The plan lives in [`.planning/`](.planning/).

A trainer-bearing NROM, UxROM, CNROM or AxROM image copies its 512 trainer bytes into writable
instance-owned PRG RAM at CPU `$7000-$71FF` before the reset vector is used.
The full `$6000-$7FFF` 8 KiB window is writable and starts at zero outside the
trainer span. Trainerless images keep `$6000-$7FFF` unmapped. Invalid images
are rejected before cartridge allocation, and a failed reload leaves the
previous cartridge usable.

For a headless smoke test on your cartridge, run

```sh
nesturbator-run --frames 1 --rom game.nes --hash-frame 1 --dump-frame 1:frame.ppm
```

The CI suite pins three redistributable mapper-0 games: MIT-licensed
Nesteroids, zlib-licensed Double Action Blaster Guys, and all-permissive RHDE.
It also runs Holy Mapperel's mapper 1, 2, 3, 4, 7, 11, 66, 69 and 118 test ROMs
(zlib), among them the
mapper 4 ROMs `M4_P128K_CR8K` (TNROM-like) and `M4_P256K_C256K` (TxROM-like),
and requires each to report the result code 0000 with `PRG RAM MISSING`. Two derived
copies of `M4_P128K_CR8K` (header byte 10 patched, plus the battery bit for the second)
prove the MMC3 `$A001` PRG RAM enable and write protect: they report `8K PRG RAM OK`,
the battery copy also `+ BATTERY` on its second run. The two mapper 69 images
report `8K PRG RAM OK` the same way, `M69_P128K_C64K_S8K` with its battery. The derived files are built at
build time from the committed ROM after its sha256 is checked, and are never committed. Their boot hashes and scripted DABG two-port movie hashes are checked against
`tests/runner/hashes.txt` on every platform; the hashes use native pixels
before display-palette conversion. RHDE's iNES header declares zero CHR-ROM
banks and uses the 8 KiB CHR RAM it fills during startup.

The MIT AccuracyCoin ROM at `6bee919529289c555803b612b8c9e4f7eaaeeabb` is the
canonical fixture: its SHA-256 is
`8ac8904a3cf26fbdfa6be501e414d45886ff4478d30dee8e58fa436cf5fd5adc`, and its
decoded directory contains 146 scored rows plus five separate DRAW entries.
The retained comparison ROM at `673ef550db296136d52229961e7d39366116882a`
has SHA-256
`4fe8c2bc9abc6f4d418da47b73f62cba89fcacd950fae763097a1681d650e839` and has
144 scored rows plus five DRAW entries. The runner authenticates complete ROM
bytes, decodes length-bounded in-ROM page and row names, and reads observed
result bytes from CPU RAM through `nesturbator_peek_cpu_ram`. Only validated
names become result keys; normal CI checks that malformed and overlong names
are rejected. Evidence readers accept LF and CRLF line endings in page reports
and cross-platform campaign tables. The new baseline is a measured observation,
not a claim that every hardware test passes.

Print the complete source-order inventory for either retained pin:

```sh
nesturbator-run --accuracycoin-inventory --rom tests/roms/accuracycoin.nes
```

Record bounded guest evidence for one page without treating known failures,
skips or guest timeouts as infrastructure failures:

```sh
mkdir -p build/accuracycoin/page3
nesturbator-run --accuracycoin-observe 3 --rom tests/roms/accuracycoin.nes \
  --frames 1800 --accuracycoin-output build/accuracycoin/page3
```

The output directory receives `report.tsv`, `raw.tsv`, `diagnostics.tsv` and
`metadata.txt`. The report keeps every row and its status, observed raw byte,
consumed execution frames, cause and attempt ID. Metadata binds it to the ROM
and inventory digests, source revision and dirty state, behaviour revision,
input policy, frame budgets and diagnostic host elapsed time. DRAW entries are
inventory-only and do not enter a scored denominator. `$FF` is skip, `$00` is
not-run, `$01` is pass, and failure values use low bits `10` with a nonzero
source error index. An observed active test becomes timeout only when its
guest-frame budget expires. If the guest executes a JAM opcode during the
execution stage the run stops with verdict and stop cause `guest-jam`, metadata
`jam_frame=N` (`-` when there was no JAM), a stderr line `nesturbator-run: JAM
stopped AccuracyCoin page P at frame N (active_key=...)` and exit 0. The row the
suite was running (`active_key`, raw `0x03`) is reported as `fail` with cause
`guest-jam`, never as pass, complete or a timeout; with no running row the JAM is
unattributed (`active_key=-`). A JAM before the execution stage (boot,
navigation or start) is named the same way in the metadata and on stderr with
`active_key=-`, but writes no `report.tsv` and exits 1. In the report a JAM row
is `fail` with raw `0x03` and cause `guest-jam`. The strict page mode
(`--accuracycoin-page`) prints `nesturbator-run: JAM stopped AccuracyCoin page P
at frame N` and exits 1. The `accuracycoin.jam` test proves all three cases by
patching a JAM opcode into the pinned ROM in memory only; no modified ROM is
written anywhere. Observation is not an all-pass gate; malformed evidence or
output errors still fail.

Run all 22 pages as independent cold attempts and collect their checked evidence
with the production parser and classifier:

```sh
cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON
ctest --preset ci -R '^accuracycoin.campaign$' --no-tests=error
```

The launcher bounds each child process separately, records `EXIT_ZERO`,
`CHILD_FAILURE` or `OUTER_TIMEOUT`, and continues to later pages after a failure.
Guest stage caps apply to cold boot, frames per page-navigation step, and
execution after the one-frame A press and one-frame release. The campaign
collector writes `inventory.tsv`, `attempts.tsv`, `observations.tsv`,
`report.tsv`, `summary.txt` and `metadata.txt` beside per-page raw samples,
diagnostics, reports, metadata and child logs. It keeps inventory size,
attempted rows, observed bytes and terminal classifications distinct. Missing
bytes stay `-`; outer process failure never guesses a timeout or active test. A
trustworthy completed observation may report guest failures or timeouts without
passing the hardware tests. Five DRAW rows remain outside the 146-row scored
total. Structurally valid duplicate raw samples are preserved in the campaign
observations and make the campaign untrustworthy; the collector does not choose
one conflicting copy as the final result.

The final measured campaign uses caps of 32 boot frames, 5 navigation frames
per page change, 2 attributed press/release frames, and 1800 execution frames;
its page, collection and CTest wall limits are 15, 10 and 370 seconds. The 15-
second child deadline is based on hosted page measurements up to 6.336 seconds;
the separate guest-frame cap still defines a guest timeout on any page.
The actual report and per-page diagnostics are retained under
`build/ci/accuracycoin/full/`. In the current full campaign
146 of 146 scored rows pass, with 0 fail, skip, not-run or guest timeout; the
five DRAW rows are unscored and outside the total. A guest timeout or a not-run
row is reported as such when one occurs, and the activation check fails on any
timeout row.
See [`tests/accuracy/budgets.txt`](tests/accuracy/budgets.txt)
and [`tests/accuracy/measurements.md`](tests/accuracy/measurements.md) for the
source identity, cap rationale, timing sensitivity and CI placement input.

`NESTURBATOR_ACCURACYCOIN_FULL` defaults to `OFF` for local builds. Required CI
enables the full campaign on its primary Linux x64 lane only; the other five
platform lanes skip the full campaign; the `nofp` lanes also run a reduced test
set. Every build lane uploads the AccuracyCoin evidence directory even on a
failed run, and missing evidence artifacts fail that job. To reproduce the
complete local CI lane, configure with `-DNESTURBATOR_ACCURACYCOIN_FULL=ON`
before `cmake --workflow --preset ci`. Restore the ordinary local setting with
`cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=OFF` afterward.

[`tests/accuracy/protected-pass.txt`](tests/accuracy/protected-pass.txt) lists
every passing scored row as its key, a tab and its exact result byte, sorted by
key. The `accuracycoin.activation` test checks the list's format wherever the full
test preset runs and, on the Linux x64 lane, requires it to equal the passes of the full campaign;
CI also fails if that lane produces no checked result. A change that newly passes
a row adds its line in the same pull request.

On pull requests and manual runs, the same test also compares the list with
main's copy, with or without the full campaign. Pushes to main and scheduled
runs skip this comparison, because they test commits already on main. A row or result byte that main's list has may only go when
[`tests/accuracy/protected-removed.txt`](tests/accuracy/protected-removed.txt)
records the key, main's old byte and a reason, separated by tabs. Delete a
record when its row passes again with that byte. CI fails without the main
revision; a local run without it skips the comparison.

The guard has limits. These checks accept a change that edits the checker, the
workflow or the test registration together with a regression, and only review
of the diff catches it. A removal record added in the same pull request
is accepted when it has any non-empty reason, so only review of the diff
judges the reason.
A change to the provider profile, gameplay guide or provider evidence under
`docs/` runs the tests, because tests read or package those files.

Offline harness checks limit session discovery to its name prefix. Receipt selftests include section
timestamps in verbose output; see [testing details](docs/testing.md#offline-harness-work-and-diagnostics).
These changes do not qualify a release or restart a stopped acceptance run.

The provider receipt observer selects GitHub workflow runs by filename and
checks the returned full workflow path, event and source identity separately.
Generated release evidence needs every writer parent object and the complete
pending-release checklist prepared before any acceptance call; see the
[offline preflight limits](docs/testing.md#provider-observer-preflight).

CI also runs the inventory decoder against owned mutations of the pinned ROM.
These controls cover page boundaries, row fields, duplicate decoded identities,
the shared DRAW sentinel, exact expansion capacity and both retained pin
fingerprints. The result decoder follows the assembly protocol: `$FF` is skip,
`$00` is not-run, `$01` is pass, and failure results use low bits `10`;
`$02` is valid where the pinned assembly reports error index zero. Other
passing variants are accepted only for the named source tests: `$05`/`$09`
for the pinned DMA, controller, APU activation, scanline-zero and SHA/SHS
branches; `$0D`/`$11` for the SHA/SHS behavior tests; and `$39`/`$41` for
PPU Read Buffer and Address `$2004` behavior. These values describe the
test's source-defined branch, not a generalized emulator result code.
The five rows whose result address is the shared `$03FF` DRAW sentinel are
reported as `draw` and excluded from result transitions and scored rows.

The existing strict runner compares selected page results against the retained
old-pin expectations, which continue to cover the measured pages 2, 14 and 17:

```sh
nesturbator-run --accuracycoin-page 2 --rom tests/roms/accuracycoin-673ef.nes \
  --scoreboard tests/accuracy/old-673ef-scoreboard.txt
```

The canonical `tests/accuracy/scoreboard.txt` is an observation baseline across
the new pin's 146 rows; it records pass, fail, skip, not-run or timeout with the
measured raw byte and guest frames. It is not used to turn failures into strict
successes. It is a historical observation (119 pass, 27 fail), not the current
result.
The retained old-pin comparison lives in `tests/accuracy/old-673ef-scoreboard.txt`
and `old-673ef-metadata.txt`. It records 17 measured old-pin protected passes
from pages 2, 14 and 17, including PPU Read Buffer `$41`; it is not a full
144-test result. `migration.tsv` maps every retained key to its old/new result
and routine symbols, cites both exact MIT source pins, records the four
source-reviewed setup/meaning changes, and links each new-pin disposition to
the measured attempt, raw byte, guest frames and status in a page report.
Those links are checked against fresh cold observations on both pins during
normal CI; a candidate scoreboard row cannot stand in for a guest result. The
17 retained old-pin keys stay as a separate strict migration control. Before
trusting a protected page report, the verifier requires exactly one well-formed
final raw sample for every report row. Missing or duplicate keys and malformed
final-stage records fail the verdict; valid non-final snapshots remain
diagnostic context.

Before the workflow preset, each of the six CI build lanes fetches protected
`refs/heads/main` with tags disabled, resolves its fetched commit once, and
reads the scoreboard and identity from that exact commit. Older protected-main
revisions use their dedicated protected metadata or the canonical AccuracyCoin
row from that same commit's ROM manifest. Once main carries the full campaign
metadata, the fetcher verifies the 146-row scoreboard hash,
status counts, inventory identity and both ROM manifest entries against that
one commit, then projects only its measured PASS rows into the protected
verifier's 119-row input. Failed, skipped, not-run and timed-out rows remain in
the canonical measured scoreboard and cannot become protected passes. The
handoff binds the projection to the exact fetched revision. Missing, unfetchable,
empty, malformed or mismatched authority fails the job; CI never falls back to
candidate files. Detached local runs use the complete 17-row
`tests/accuracy/scoreboard-main.txt` snapshot and its matching
`scoreboard-main-metadata.txt` identity. On every lane, the protected observer
derives the new-pin pages from the PASS keys in the fetched baseline and
measures those pages during that invocation. Same-pin protection therefore
scales with the accepted PASS set: after main adopts the current pin, all 119
protected passes are remeasured, including keys outside pages 2, 14 and 17.
Cross-pin checks
still use the exact source-backed migration row, the retained old-pin controls,
and a fresh mapped observation. Protected page children have a 30-second outer
deadline and keep the 1800 guest-frame cap; the maximum setup envelope is 25
page children plus 10 seconds for orchestration.
Page 14 adds the six required APU results:
Length Counter, Length Table, Frame Counter IRQ, Frame Counter 4-step, Frame
Counter 5-step, and Delta Modulation Channel.

Normal CI also mutates the production evidence/verdict inputs to prove that a
claimed pass cannot hide measured fail, skip, not-run or timeout states, absent
raw evidence, a removed protected key, a candidate-only pin edit, a mixed
protected revision or a missing/disguised migration disposition. The primary
Linux full lane builds a post-merge 119-PASS baseline control, freshly observes
all required pages, and confirms that both an outside-page key and a formerly
changed-meaning key fail the same-pin verdict when their measured result
changes. It retains source-defined pass variants such as PPU Read Buffer `$41`,
and rejects a malformed neighboring code. The fetcher is exercised against owned local Git
repositories for exact commit handoff, canonical 146-row/119-PASS projection,
scoreboard-hash mismatch, missing/empty authority, invalid metadata and the
same-revision legacy-manifest fallback; these tests do not
depend on a network service.

The CPU RAM inspection function is read-only, accepts the `$0000-$1FFF` RAM
mirrors, and rejects other bus addresses without side effects. It is intended
for conformance and debugger integrations.

It can also replay an owned, versioned two-port input movie:

```sh
nesturbator-run --movie input.nmovie --rom game.nes
```

The binary movie begins with the eight bytes `NMOVIE1` and a zero byte, then
little-endian `uint32_t` version `1` and frame count. Each frame stores two
little-endian `uint16_t` button masks, port 0 then port 1; values must fit the
eight standard NES button bits. The count is limited to 1,000,000 frames, and
the file must contain exactly the declared records. Empty movies are valid and
run zero frames. Invalid, truncated, extra, unsupported-version, or oversized
movies fail before a frame runs. Replay prints one native-pixel SHA-256 line
per frame in ascending frame order; a JAM stop reports its frame and exits
nonzero.

Frame time advances in 24-tick CPU cycles. A frame request runs complete
instructions through the requested boundary and reports the actual tick count,
retaining any overshoot for the next request. Audio is mono signed 16-bit PCM at
48 kHz; each frame returns 798 or 799 samples with the fraction carried
forward. With no cartridge loaded, samples are zero. Mapper-0 pulse register
writes and the `$4015` enable gate share the CPU bus timeline; pulse timer,
duty, length and DAC gating follow NTSC RP2A03 documentation in
`.planning/preparation/NES-HARDWARE-CPU-APU.md` section 4 (HWC.08). Both pulse
units use independent duty phases, timers and length gates; triangle follows
its 32-step DAC sequence and linear/length gates; noise uses the 15-bit LFSR,
period table and mode tap; and DMC uses its timer, sample fetch, shift register
and 7-bit DAC. RP2A03G noise starts at measured LFSR state `$0000`, with its
first clock shifting in 1 (HWC.05); the APU_Noise overview's “loads 1” wording
describes the operational initialization model (HWC.08). These channel
sequences use integer state and bus-cycle ordering. The 4-step and 5-step frame
sequencers clock envelopes, linear and length counters, and maintain a frame
IRQ independent from the DMC IRQ; `$4015` reports and clears the frame source.
The CPU retains IRQ acceptance at the instruction's hardware poll point,
including old-I polling for CLI, SEI and PLP and the first plus page-cross
branch polls, then enters the IRQ vector with the normal seven-cycle stack
sequence (HWC.02).
Writes to `$4017` take effect after the parity-dependent three or four CPU
cycles. DMC sample fetches halt CPU reads at the bus seam, repeat the parked
read, and preserve the independent IRQ source. RDY halts only a read, so a
write that blocks a halt attempt retries on the next CPU cycle, including the
opposite GET/PUT phase, and up to three consecutive writes delay it the same
way. A load halts on GET in three DMA cycles and a reload halts on PUT in four,
spending a wrong-phase alignment cycle; sample data still arrives on GET before
the parked CPU read resumes. Inside an OAM DMA the DMC halt, dummy and
alignment cycles overlap OAM's own bus cycles and only the DMC memory get
takes a slot; OAM then idles the following put to realign. That costs two
cycles in the interior, or one or three when the request lands on the last OAM
accesses, and all 256 OAM bytes still transfer once and in order (HWC.01
rev 23450).
The output unit clocks an eight-bit cycle even when the sample buffer is
empty: silence gates the DAC and leaves the bit counter running, so the
reload boundary does not move. A byte fetched by a DMC memory get is not
visible to the immediately following output edge; it stays buffered for the
next byte cycle (inferred early-G ordering, HWC.19).
A reader stop two or three CPU clocks before the output boundary that would
arm the reload leaves one aborted halt: the CPU repeats its parked read for a
single cycle and no sample byte is fetched. A stop one clock before the
boundary does not cancel the ordinary refill; the disable pre-arms the normal
four-cycle PUT reload. A stop earlier than that abort window leaves no halt,
and a stop at or after the boundary lets the ordinary transfer proceed. A
write suppresses the aborted halt only when its own cycle is the halt clock; a
write earlier in the window leaves the countdown to expire on the later read.
A non-looping last byte reaches the same window when its
final fetch empties the remaining count; a looping sample reloads normally.
An already armed request still finishes after a disable, so a zero remaining
count is not treated as proof that no request was outstanding (HWC.01
rev 23450, "Bugs"; HWC.19).
These timing rules follow
NES-HARDWARE-CPU-APU sections 2 and 4 (HWC.01, HWC.23) and are exercised by
`core.apu` and the six AccuracyCoin page-14 results. The nonlinear pulse and TND
mixer uses checked-in integer pulse and 16×16×128 TND tables from HWC.11.
Mixed-level changes feed a per-instance, fixed-point band-limited synthesizer.
Its 16-tap, 32-phase Q15 kernel preserves each level transition exactly, then
applies the NES 90 Hz and 440 Hz high-pass filters and 14 kHz low-pass filter
before returning signed 16-bit mono PCM. The bounded staging ring carries
kernel and filter history across caller frame boundaries. APU sample phase and
synthesizer/filter history are per-instance saved machine state; staged PCM is
transient output. The mixer rechecks channel levels at oscillator and
frame-counter events and register writes. Loading state forces a check on the
first CPU clock, including an otherwise uneventful clock; the validity cache
adds no saved bytes. `runner.spectral`
checks pulse periods 100, 40, 12 and 8, and triangle period 1 using a 4096
sample filter warm-up and a 32768-sample periodic-Hann spectrum. It excludes
one bin on either side of the first 512 integer harmonic orders after folding
them into the positive FFT spectrum; the triangle's fundamental bin is folded
at Nyquist. Each tone uses the nearest coherent bin to its NTSC timer
frequency. The largest remaining peak below 16 kHz must be below -80 dB
relative to the fundamental. These analysis choices are test rules; the
synthesizer itself uses integer arithmetic and checked-in coefficient tables
only. A private per-instance transition observer runs before synthesis consumes
each changed mixed level and retains no event log. `nesturbator-run --hash-audio`
prints separate SHA-256 hashes for 12-byte transition records
(`uint64` CPU cycle little-endian, then `int32` level little-endian) and signed
PCM samples (`int16` little-endian). Both encodings are host-endian independent.
If a cartridge executes JAM, the frame call returns `NESTURBATOR_STOP_JAM`; the
CPU stays latched until `nesturbator_reset`, until the cartridge is unloaded or
reloaded, or until a state saved before the JAM is loaded.

The PPU sets vblank at scanline 241 dot 1 and clears it at scanline 261 dot 1.
A `$2002` read immediately before the vblank start dot suppresses the flag for
that frame. Its bit 7 reflects the flag at M2 rise; sprite flags and low bits
are composed at M2 fall, where the same read clears vblank. A sprite-overflow
flag raised between those edges is visible in that read. The asserted NMI
line is `PPUCTRL.7 && PPUSTATUS.7`; bus-clock seams capture its rising edge,
while the CPU polls the captured request at instruction-specific cycle points.
Most instructions poll before their final bus cycle; conditional branches poll
before the offset cycle, skip the poll before a taken same-page branch's third
cycle, and poll before its page-cross fix-up cycle. A request captured after a
poll remains pending until a later instruction poll. `$2002`, `$2000` disable
and the pre-render clear can lower the live line without revoking an already
captured request. Rewriting `$2000`
with bit 7 still set does not create a second capture. Equal-time PPU updates,
CPU sampling and bus side effects use one deterministic model order; this
convention does not assert physical setup/hold precedence at an exact tie. Odd
NTSC frames skip pre-render dot 340 when rendering is enabled.
During interrupt entry after vector selection, a new sampled NMI input is an
inhibited candidate, rather than a recognized request. It must remain asserted
through the first handler instruction's opening to become eligible there; a
pulse released before that recognition is missed. An already recognized fresh
edge remains sticky, and a consumed held level does not create a second entry
(Visual6502 Interrupt Hijacking, annex section 3.1).
PPUSTATUS keeps its separate M2-rise observation. PPU work for other accesses
and the CPU's history-only poll can wait until the pre-close catch-up.
Sprite-hit detection uses pattern opacity and cached eligible slots; loading
state rebuilds those slots from every saved sprite tag. These optimizations
preserve the selected timing order and native state bytes.
Ordinary and PPUSTATUS reads select constant cycle paths so status-only work
stays out of ordinary accesses. The history-only opening poll has no timed
observer before close; its remaining 3 + 12 ticks advance together. IRQ
exceptions commit at their own poll points, avoiding exception bookkeeping on
every other instruction while retaining old-I and accepted-request history.
IRQ polling also uses the level retained at the preceding close-edge detector
sample. It cannot see an A12-driven IRQ raised by a later PPU transition at
that same timestamp. An owned `ppu.mmc3` witness checks the guest instruction
boundary and save/load continuation; the pinned MMC3 scanline-timing ROM stays
an independent guard. This retains the existing MMC3 result while broader
IRQ flag-latency and vector-hijack work remains in Phase 21.
Nametable accesses use the cartridge's horizontal or vertical
mirroring bit. Register accesses retain the CPU open-bus value in un-driven
bits, and `$2007` reads are buffered outside palette space.
Visible native pixels are written to the caller's frame buffer as PPU dots advance. The
background is fetched from `v` two dots per access (nametable, attribute, pattern
low and high) on the documented dots 1-256 and 321-336, through pattern and
attribute shifters, so the selected pattern table, nametable attributes,
fine X and the universal backdrop colour apply as on the console. With the
background and sprites both off and the PPU address (`v`) in palette memory
(`$3F00-$3FFF`), the picture shows the palette entry at that address instead
of the backdrop entry, with the palette mirrors, greyscale and emphasis
applied; with either layer on, or `v` elsewhere, the picture is unchanged
(NESdev "PPU palettes", Backdrop override). The core does not claim the exact
dot at which a `$2006` or `$2007` change shows. Scroll
writes take effect at the dot-257 horizontal copy and the pre-render dots
280-304 vertical copies, relative to the fetch pipeline. While rendering,
a `$2007` read returns the old buffer immediately outside palette space.
The buffer loads four dots after the CPU read ends, as specified by
AccuracyCoin's $2007 Stress Test. A read dot supplies its fetch byte. An
address dot keeps the previous pin byte in the ALE latch and fills the
buffer with a memory read, as described by the ROM's ALE + Read case.
The core increments coarse X and Y when the buffer loads during rendering.
A pending load still completes after rendering turns off. If another read
arrives first, the pending load completes before the new read. Rendering-time
`$2007` writes stay immediate as a deliberate limit. The PPU address bus and
its A12 line are reported to the cartridge board on every change, with the
tick of the dot, including `v` itself while rendering is off; on a visible
rendering line dot 0 shows the first tile's pattern address, and on the
pre-render line it shows `v`, so with the background at `$1000` the first
rise there is at dot 5. Sprites are evaluated into secondary OAM
and fetched for the following scanline, one slot at a time on dots 257-320
(two garbage nametable accesses, then the pattern low and high bytes), with
an empty slot fetching tile `$FF` as the console does; transparent pixels reveal the
background, and the priority bit selects which opaque layer appears in front.
`$2001` grayscale and emphasis remain in the native pixel value; host palette
conversion is separate and does not affect frame hashes.
Writing a page number to `$4014` queues an OAM DMA; the next CPU read is halted
while 256 bytes transfer through the CPU bus into OAM. The transfer begins with
one halt cycle; every later cycle takes the slot the global APU GET/PUT phase
names, so a source byte is read on GET and the latched byte is written on PUT.
It wraps from the current `$2003` address and stalls the CPU for 513 or 514
cycles according to that phase. A DMC request arriving during the transfer runs
alongside it: its halt and dummy cycles ride OAM's own bus cycles, its memory
get displaces one OAM get, and OAM aligns on the following put, so the stall
grows by two cycles (one or three at the end). The arbiter keeps no local
alternation, so a half-cycle offset cannot shift the transfer. The PPU keeps
advancing during the transfer.

The public `nesturbator_set_input` API accepts a size-tagged pair of standard
controller button masks. Port 0 is `$4016`; port 1 is `$4017`. Each port shifts
A, B, Select, Start, Up, Down, Left, Right, least-significant bit first. A
write with bit 0 high makes reads report the current A button; the high-to-low
transition latches both masks. After eight reads, D0 returns 1. D5 through D7
retain the CPU bus open-bus value; the usual high D6 comes from the preceding
`$40` address byte. Refused input calls leave
the instance unchanged. Input is snapshotted at the beginning of each
successful frame call. An instruction that crosses the requested frame
boundary completes with that frame's snapshot; the next mask begins on the
next `nesturbator_run_frame` call. The libretro adapter polls both standard
joypads once per frame and maps the host's NES button IDs to these masks.

## Building

You need CMake 3.25 or newer, Ninja and a C17 compiler.

```sh
cmake --workflow --preset ci    # Release, warnings as errors; builds, runs every test, writes the archives
cmake --workflow --preset ci-build  # hosted POSIX build lane; session controls run in dedicated jobs
cmake --workflow --preset dev   # Debug build and the same tests
cmake --workflow --preset asan  # the same tests under AddressSanitizer and UBSan
cmake --workflow --preset nofp  # core built with -mgeneral-regs-only; the abi checks
cmake --workflow --preset hygiene  # tree contents, action pins and formatting
cmake --workflow --preset vectors-full  # the full 65x02 vector set, fetched at its pin (network)
cmake --workflow --preset mmc3-oracle  # blargg's MMC3 test ROMs, fetched at their pin (network)
```

On Windows with MSVC, use `ci-msvc` from a developer command prompt. MSVC
rejects a `const` object declared without an initializer (C4132); Clang 21
and later report the same thing through `-Wdefault-const-init-var`, which the
build adds when the compiler accepts it, so `ci` catches it off Windows too.

The library compiles for wasm32 with Emscripten. To check it locally, with
Docker installed and the native runner already built:

```sh
cmake -DNATIVE=build/ci/runner/nesturbator-run -P tests/cmake/wasm32_check.cmake
```

The script builds the runner with emsdk 7.0.0 in a container and compares it
with the native one. CI runs it on Linux x64. What is compared is the output,
save states and battery save of two games, `nesteroids.nes` and the Holy
Mapperel image `M1_P512K_CR8K_S32K.nes`. The check is not part of the `ci`
preset, because it needs Docker.

## Checks

Each lane is one command, `cmake --workflow --preset <lane>`.

The POSIX state-session harness derives its source root from the canonical path
of the executing test script. Before sourcing the trace include, it checks the
supplied driver and fixed include against that root, rejecting copied or
mismatched inputs before any host or transport work. Its `source-root-preflight`
control runs as the serial `retroarch.session.source_root` test in the POSIX
`ci` lane, with the `retroarch-session` label. It exercises the repository root, CTest binary directory and an owned
working directory with spaces. Each case runs all four finalizer faults and
requires wait status 143, the exact first reason, no cleanup anomaly, an
unrun oracle and exact-port re-entry after owned-child reap.
The session-control harness creates a fresh scratch root atomically for every
invocation, so retained outputs cannot collide when a process ID is reused.
Its isolated CI jobs build both `frame_index` and `nesturbator-run`. Cleanup
fault setup records its witnesses in one Python invocation so cold interpreter
startup cannot consume the production driver's five-second read slice through
repeated process launches.
Supervised polling delays use the platform's fractional `sleep`, keeping the
same child budget without a Perl startup on every poll. Operation timing fields
are initialized before the active marker becomes visible to signal handlers.
Controls charge interpreter startup, reject a real poll-sleep overrun, and deliver
TERM at the readiness initialization boundary; failures print journal and trace
rows in the retained CTest log.

| Lane | What it proves |
|---|---|
| `ci` | Release build with warnings as errors; every test passes, the library installs and builds a separate consumer, and the three release archives are written |
| `ci-msvc` | The same as `ci`, built with MSVC on Windows |
| `ci-build` | The POSIX `ci` build, tests and packages with the `retroarch-session` label excluded; dedicated jobs run those serial controls once per invocation (Linux always, macOS arm64 on all-platform runs; the macOS Intel lane builds and takes part in hash equality only) |
| `asan` | The same tests pass under AddressSanitizer and UBSan, with any report fatal, except that `NESTURBATOR_SHORT_RUNS` leaves `runner.write_hashes`, `runner.boot_to_play`, the two `vectors.registration_policy` tests and the shell-based `retroarch.session.*` matrix to their dedicated lanes, sweeps fewer reset points in `core.reset`, and compares the non-save Holy Mapperel parity runs longer than 100 frames at frame 100 |
| `nofp` | The core builds with `-mgeneral-regs-only` and passes the tests labelled `abi` |
| `hygiene` | The tree holds no personal data and no unlisted ROM or binary file, every GitHub Action is pinned to a commit, and the C sources are formatted |
| `vectors-full` | The full 65x02 vector set, fetched by git at the commit in `tests/vectors/pins.txt` and checked file by file, matches the CPU on every test; needs the network and fails without it |
| `mmc3-oracle` | blargg's `mmc3_test_2` and `mmc3_irq_tests` ROMs, fetched by git at the commit in `tests/mmc3/pins.txt` and checked by SHA-256, give the result `tests/mmc3/oracle.txt` records for each; needs the network and fails without it |

Tests never skip: a test that cannot run somewhere is not registered there, and
`policy.no-skip` fails when any registered test could report itself skipped or
is disabled.

The pre-push commit scan checks each historical ROM name and binary against
the manifest in that same commit. Retiring or relocating a listed fixture does
not invalidate the commit that recorded it.

`fuzz.regress` replays checked-in malformed cartridge seeds through the public
cartridge load/unload lifecycle on every CI platform. The Linux nightly builds
that same entry point with Clang libFuzzer and ASan/UBSan, then runs it for a
bounded minute. The corpus is manifest-listed and local; CI does not download
ROMs or fuzz seeds. An input that begins `GMK` is a descriptor for explicit
FC-GMK selection: the harness builds the board's test fixture, patches its
header and length, and calls `nesturbator_load_cartridge_board`.

`fuzz.state.regress` does the same for the save-state loader: it replays the
committed seeds in `tests/fuzz/corpus_state` through `nesturbator_load_state` on
every CI platform. Each seed is a few bytes, not a state. The harness picks one
of seventeen synthetic carts (seven boards, each with its smallest and largest PRG and
CHR, built from an integer generator, the FC-GMK test fixture loaded by explicit
board selection, and the mapper-33 and mapper-23 maximum images loaded from
their headers). The corpus holds no ROM bytes. The harness saves a state,
patches it, repairs the fields a load checks first and its checksum, and loads
the result. A refused load must leave the instance unchanged; an accepted
one must run, save and reload, give the same frames and audio in two instances,
and save back to the loaded bytes with the library's behaviour revision.
`fuzz.state` requires every committed seed to equal what the harness generates
(`fuzz.state_loader --write-seeds DIR` writes them and prints their manifest
lines) and every `valid-*` seed to load. The same source builds as the libFuzzer
target `fuzz.state.libfuzzer` when `NESTURBATOR_LIBFUZZER` is on.

`fuzz.execution.regress` replays eleven versioned 16-byte recipes in
`tests/fuzz/corpus_execution`: NROM, MMC1, UxROM, CNROM, MMC3, AxROM, MMC5, FC-GMK,
VRC (mapper 23), an ordinary loop and JAM. Recipes are descriptors, not ROMs. The test target
builds each accepted image in memory, runs a non-JAM guest program for the eight
mapper families and loop, observes mapper-specific PRG, CHR or nametable
effects, then saves and restores a continuation into a fresh instance. A
different mapper runs between the source and restored frame calls to check
deterministic instance isolation. The JAM recipe separately checks its stop
result without reading partial frame output. The FC-GMK recipe is loaded by
explicit board selection and runs its own program, which drives the board's banks,
cycle IRQ and Sunsoft 5B channels. Its IRQ handler counts interrupts, and the
count must rise both before the save point and after it. A twin that writes the
three 5B volumes as zero, with otherwise identical code and timing, must produce
a different audio hash in both phases. The separately replayable recipe
format also accepts arbitrary trailing bytes as raw PRG/CHR variation, bounded
by the selected profile's image capacity and the caps in
`tests/fuzz/execution-budgets.txt` (256 KiB PRG, 128 KiB CHR and generated
images of at most 393,232 bytes); all eleven checked-in descriptors remain exact
and compact.

The bounded harness allows a 256 KiB serialized state, at most two frames on
each continuation side, six total frame calls including one different-board
interleave, 128 public-API operations, and 2 MiB of combined harness/library
allocations per input. The FC-GMK audibility twin is one exception: on an exact
16-byte FC-GMK recipe it adds an instance that runs that recipe's frames again
(up to four more frame calls). Its frame calls and API operations are not
counted in the per-input caps or in the reported metrics; its allocations are.
The largest representative image is FC-GMK's 393,232
bytes, then MMC5's 262,160 bytes; the others are at most 98,320 bytes. These per-input caps are enforced independently of libFuzzer's finite
campaign limits; neither is a hardware accuracy claim. Successful frames compare
canonical state, defined frame metadata, all native pixels and only written
audio samples. JAM compares stop status and canonical state without reading
partial frame output. `fuzz.execution.seeds` checks all eleven exact seed
identities, the nine mapper families' useful bank effects, and loop/JAM outcomes.
`fuzz.execution.controls` sends valid and broken
continuations through the same verdict, including suppressed execution, skipped
restore, wrong saved origin and shared-instance interference. It also checks
reset retention, reload freshness, refusal atomicity and battery-generation
behavior.
`fuzz.execution.oracle_failure` proves a deliberate verdict discrepancy exits
nonzero. `fuzz.execution.campaign_controls` exercises crash and timeout input
retention, missing resource evidence, collection failure, original preservation,
accepted-load and intended-operation checks for minimization, and outer
cancellation classification. On Linux with `NESTURBATOR_LIBFUZZER=ON`, the controls
also minimize synthetic sanitizer failures from each actual fuzz target, then replay
both original and reduced files in that same instrumented target. They check target-specific
acceptance separately from the observed failure class and pre-call API operation, with
bounded minimizer work and exact original preservation. Collector fixtures pass through
the campaign artifact discovery and copy helper and verify the uploaded bytes. The
state-loader replay has a separate JAM oracle regression: it feeds equal latched-state
copies different stale video/audio buffers and verifies only stop status and canonical
post-run state, never incomplete frame outputs. Its negative counterpart deliberately
resets one instance after both JAM calls while keeping the stale output buffers equal;
the same oracle must reject the different canonical states.
`fuzz.execution.libfuzzer` uses the same callback when
`NESTURBATOR_LIBFUZZER` is enabled. The Linux nightly campaign runs the ROM,
state and execution targets with independently measured bounds. Dispatch mode
`pilot` repeats the bounded measurement; `campaign` is the default and uses the
selected limits. The execution target runs with ASan's
`quarantine_size_mb=32`, in the campaign and when a finding is minimized or
replayed, so freed FC-GMK images do not count against its RSS limit for long. Exact run commands, work completed, sampled resources, source
and corpus hashes, artifacts, findings and limitations are recorded in
[`tests/fuzz/execution-measurements.md`](tests/fuzz/execution-measurements.md).

The `abi` tests hold the core to integer arithmetic and the C memory
functions: a text scan of `src/` and `include/` for `float`, `double` and
decimal or hex floating literals, with a self-test that it finds `1.5`,
`0x1p3` and `0x1.8p1`; an `nm` check that the library needs no symbol beyond
`memcpy`, `memmove`, `memset`, `memcmp`, `malloc`, `free` and the
toolchain's fortify and stack-protector helpers (plus `bzero` on macOS); an
`nm` check that it defines no writable data; and a fixture with a `double`
multiply that these checks must reject.

The `hygiene` tests: `hygiene.tree` runs `scripts/hygiene.sh --tree`, which
rejects home-directory paths, email addresses other than GitHub noreply, ROM
and save files, and any file git treats as binary unless
`tests/roms/manifest.txt` lists it. It reads file names unquoted, so a name
with non-ASCII bytes is scanned, and it reports a file it cannot read rather
than passing it. It runs in the C locale, so text that is not UTF-8 is still
scanned. The pre-push hook runs `scripts/hygiene.sh --push`, which scans the
commits of the pushed refs that are not already on origin, including each
commit's message and the binary files a merge adds, and the message and tagger of each annotated tag being
pushed (through tags of tags, and even when the tagged commit is already on
origin). In messages the noreply address of the AI co-author trailer is
allowed as well. The hook fails when it cannot scan, for example on an unknown
or unreadable object, and on a commit holding a file name git prints quoted (a
quote, backslash or control character). `scripts/hygiene.sh --history` runs the same commit scan
over any revisions, all of them by default. `hygiene.push_scan.selftest` makes
real pushes to a scratch repository and requires planted paths, addresses and
identities to be rejected. `hygiene.scan_selftest` builds a scratch
repository and, under a UTF-8 locale, requires the scan to find a home path
and an address in a file with a non-ASCII name and in a Latin-1 file, and to
report a file whose name holds a newline as unreadable. It then requires
`--history` to find a home path and an address in a commit message and to
pass a clean message that carries the trailer.
The hook then checks the C/C++ blobs of the same outgoing commits with
clang-format 18, including intermediate local commits. A corrected working tree cannot hide an
unformatted commit. It excludes only the vendored `libretro/libretro.h`, checks
paths with spaces or newlines, and rejects source symlinks. Set `CLANG_FORMAT`
to the version-18 executable, or put `clang-format-18` on PATH; the helper also
finds Homebrew's `llvm@18`. `hygiene.push_format.controls` exercises clean,
dirty, historical, filename, vendor, deletion, link and wrong-version cases in
the normal POSIX CI suite. Python 3 runs the helper.
`hygiene.action_pins` checks that every
`uses:` key under `.github` names a full 40-digit commit SHA or a local
path; `hygiene.action_pins.bad` and `.good` show it rejects a tag and accepts
a SHA. `hygiene.format` runs clang-format over every tracked C source except
the vendored `libretro/libretro.h` and fails on any change it would make. The
lane needs clang-format 18, the version on CI's Ubuntu 24.04 image, and stops
at configure if it finds another; on macOS, `brew install llvm@18` provides
it. To format before committing:

```sh
/opt/homebrew/opt/llvm@18/bin/clang-format -i $(git ls-files '*.c' '*.h' '*.cpp' | grep -v '^libretro/libretro.h$')
```

The tests are plain C programs under `tests/` that use the macros in
`tests/check.h`; CTest runs them. `core.api` checks every status code of
`nesturbator_create` and that a custom allocator gets back each block it
handed out. `core.frame` checks the buffer rules of `nesturbator_run_frame`,
that a refused call changes nothing, the audio sample count over a whole
period, the test card's edge pixels, and that two instances run apart.
`core.palette` checks how `nesturbator_get_palette` copies and the colour
table's invariants: `$20` and `$30` are white, `$xE` and `$xF` are black under
every emphasis, an emphasis bit raises no colour channel but its own, and
brightness never falls down a column.
`tests/latch/claims.tsv` records one row per latch-board claim, with a
configure-time guard that rejects unregistered or disabled tests and a
self-test that exercises dropped, renamed and disabled controls.
`runner.write_hashes` runs each pinned game (Nesteroids, DABG, RHDE and
nes-runner) and the owned MMC5, NINA, J87 and mapper 23, 33, 37, 47, 71, 118 and 119 hash fixtures, the three scripted DABG two-port
movies, the scripted nes-runner play movie and every Holy Mapperel ROM. It
writes ordered native hashes at frames 1, 30, 60, 120 and 180 plus transition
and PCM hashes for each game's boot run, nes-runner play frames 1, 30, 60, 120,
180, 300, 450 and 600 plus their audio hashes, and for each Holy Mapperel ROM
the result-screen frame and both audio hashes from the same run. It fails if
any requested frame or audio hash is missing or duplicated, and unless the keys
it generated equal the expected list exactly, naming the missing and the extra
keys.
`runner.write_hashes.content` requires all 248 sorted keys to equal
`tests/runner/hashes.txt` byte for byte, with LF line endings only.
The 248 keys are 105 boot keys (fifteen fixtures and games, with five frames and two audio keys
each), 15 DABG movie keys, 10 nes-runner play keys, and for Holy Mapperel one
`holymapperel/<key>/frame N` key plus two `holymapperel/<key>/audio/...` keys
per ROM (seventeen) and per second run (`<key>.saved` for `m1sxrom`, `m4tkrom`, `m69s8k`),
which is 20 frame keys and 40 audio keys, plus 58 state keys: the
`state_format` row, and for `dabg`, `j87`, `m11`, `m23`, `m33`, `m37`, `m47`, `m69`,
`m71`, `m118`, `m119`, `mmc5`, `m1sxrom`, `m2`, `m3`, `m4tkrom`, `m66`, `m7` and
`nina` the state hash at frames 0 and 60
(`state/<board> N ticks T sha256
H`, from `--hash-state`) and the state size (`state/<board>/size S`). The state
pins make a change to the saved state's bytes, size or format version show as a
changed row. `state.format_pin` fails unless the `state_format` row equals
`NESTURBATOR_STATE_FORMAT_VERSION` in `include/nesturbator.h`, and
`runner.state.every_frame` saves a state after every frame from 0 to 180 of
`dabg` and requires frames 1, 30, 60, 120 and 180 to keep their pinned hashes.
The list is written once, in
`tests/cmake/hash_keys.cmake`, which the writer, the CI hash-equality
validator and its self-test all read, so the generators and checks share one inventory.
The generated `runner.state.nmi_*` cases write an owned NROM image only under
their per-case scratch directory. They verify the power-on marker, the first
NMI entry and the ordered guest event count after frame 4, then load frame 1 in
a new runner process and compare the final frame, tick count and state bytes.
The resumed frames 2–4 transition and PCM hashes are checked against an
uninterrupted reference that hashes only that same suffix. Separate stale
checkpoint and omitted-load controls complete normally and are rejected by
the independently expected guest marker.
`runner.write_hashes` hashes frame N and frame 2N of each Holy Mapperel ROM and
fails if they differ, so a pinned result screen is known to be static.
`policy.rom_hash_coverage` fails when a committed ROM under `tests/roms` or
`tests/roms/hm` is neither hashed nor exempt, or when a ROM glob or list is
empty, and `policy.rom_hash_coverage.self_test` proves both rejections.
AccuracyCoin is exempt by fixture filename: its NROM board is hashed through
three games and the canonical scoreboard plus comparison tracer run in normal
CI.
Every other committed ROM (Holy Mapperel's fifteen files and two derived copies,
Nesteroids, DABG, RHDE and nes-runner) has frame and audio rows that must be
byte-identical on six platforms. `libretro.parity.<key>` runs each of them
through the libretro adapter and requires its last frame to equal the runner's,
for nes-runner both the boot and its played movie. For the three battery boards,
`libretro.parity.m1sxrom.run1`, `.run2`, `libretro.parity.m4tkrom.run1`,
`.run2`, `libretro.parity.m69s8k.run1` and `.run2` also round-trip the save: run 1's save span must equal the runner's
`.sav`, and run 2 loads that file into the span before its first frame and
must end with the span the runner's second run saved. The fuzz seeds are exempt
because they are crash inputs, not pinned pictures, and AccuracyCoin is exempt
as above. Six-platform equality proves the platforms agree with each other, not
that the emulation is right; correctness comes from Holy Mapperel's result
codes, the AccuracyCoin scoreboard and the nightly blargg lane.
`runner.boot_to_play` is the boot-to-play proof for nes-runner v1 (MIT,
mapper 1). It replays generated NMOVIE1 movies through the library, reads
`$3E` (game state) and the score bytes `$5D` to `$60` with
`nesturbator_peek_cpu_ram`, and judges three predicates: RAM (the game is in
state 2, the score rises and reaches 36, and RAM first differs from a no-input
run no earlier than the first input frame and at most one frame after it),
scene (changed pixels and at least half the picture differ from the no-input
run) and audio (every window is loud and differs from the no-input run). The
no-input, menu-navigation, failed-load and Start-only controls must each fail
it with an exact mask. Synthetic mutants (silence, constant tone, a click then
silence, a static picture with a ticking RAM counter, a rainbow-only title, an
NMI-alive hang, early death, input latched late) and boundary traces on both
sides of every threshold are judged without running the emulator and must each
return their expected mask. The check also reads its save: the battery span
starts `5A 6F` and the save generation advances.
The `holymapperel.*` tests read Holy Mapperel's result from the frame, not
from RAM. `holymapperel.<key>.dump` runs a ROM to its frame N and writes the
frame with `--dump-frame`; `holymapperel.<key>.decode` runs the test-only
`holymapperel-decode` on that image and passes only on the line
`holymapperel: code 0000 (`. The decoder exits 0 for the code 0000, 1 for any
other code (it prints what each digit means: WRAM, PRG window bitmask, IRQ,
CHR; C0DE means the driver never finished) and 2 when the image has no result
screen, a digit cannot be read, or the file is not a 256x240 P6 image.
`holymapperel.decode.unit` paints frames to test every decoder branch,
`holymapperel.glyphs` checks the decoder's font against the M3 ROM's CHR, and
`holymapperel.decode.testcard`, `.early` and `.badsize` check that the test
card, frame 1 and a wrong-size file exit 2.
`holymapperel-decode --mapper NNN` reads the three-digit mapper number on the
first line of the result screen: exit 0 when it equals `NNN`, 1 when it differs
and 2 when the number cannot be read. The mapper 118 ROM `M118_P128K_C64K`
reads code 0000 whether it loads as mapper 118 or as mapper 4, so
`holymapperel.m118hm.mapper` requires `118`, and `holymapperel.m118m4.mapper`
requires `004` from a derived copy of the same image whose header says mapper 4.
The five MMC1 ROMs are `M1_P128K_CR8K` (SGROM, `PRG RAM MISSING`),
`M1_P128K_C32K_W8K` (SJROM) and `M1_P128K_C128K_S8K` (SKROM) and
`M1_P512K_CR8K_S8K` (SUROM), all `8K PRG RAM OK`, and `M1_P512K_CR8K_S32K`
(SXROM). Each ROM also has a `holymapperel.<key>.prgram` test: the decoder's
`--prg-ram` mode reads the PRG RAM row of the result screen and the test
passes only on its exact text, with the closing quote as the anchor. The SXROM
ROM runs a two-run chain on one save directory with `nesturbator-run
--save-dir`: run 1 empties the directory before it starts, then reads
`0000` and `32K PRG RAM OK` without `+ BATTERY`, `run1.sav` checks the 32,768
byte save for Holy Mapperel's `SAVEDATA` text at offset 0x100
(`tests/cmake/check_sav.cmake`), and run 2 reads `0000` and `32K PRG RAM OK +
BATTERY`, which shows the board loaded its own save. The two runs' screens hash
differently and both are pinned. A new board ROM is one entry and one manifest
line in `tests/holymapperel/roms.cmake`, whose entry is
`<key>:<file>:<N>:<PRG RAM text>` with an optional `:save` field for the
two-run chain, then an optional save span size (default 32768) and an optional
`<offset>=<hex>` that adds a `run1.sav_byte` check on the first run's save;
a `<file>` written `derived/<name>` names a copy that `holymapperel-derive`
builds at build time from a committed ROM listed in
`NESTURBATOR_HOLYMAPPEREL_DERIVED`, with `tests/cmake/hm_derive.cmake`
refusing a base whose sha256 differs from the manifest
(`holymapperel.derive.refuse`). `m4tkrom` is the battery copy: its 8,192 byte
save must hold the write-protected byte 0xB6 at offset 0 (an emulator that
ignored write protect would leave 0x6B) and `SAVEDATA` at 0x100; the tests, `tests/cmake/write_hashes.cmake` and
`tests/cmake/hash_inventory.cmake` all read it.
`runner.dump` runs the command above and checks the image's size, header and
pixels; `runner.usage.dump*` and `runner.dump.unwritable` check its errors.
`runner.usage.noargs` checks that a run without `--frames` is a usage error.
`host.convert` checks the colour conversion the runner and the libretro
adapter share (`host/convert.c`): each native pixel's low 9 bits pick the
table entry, and the input and output row pitches are honoured.
`header.c` and `header.cxx` compile the public header alone as C17 and as
C++ with warnings as errors and check its struct layout. `runner.sha256`
checks the runner's SHA-256 against the FIPS 180-4 example digests, and
`version.consistency` checks that `version.txt` matches the header's version
macros and the libretro `.info` file's `display_version`. `runner.version`
runs `nesturbator-run --version` and requires stdout to be exactly
`nesturbator-run` and the text of `version.txt` (read at test time), empty
stderr and exit 0. `core.boundary` checks, after every frame, that the
instance holds no video or audio pointer of the caller and no buffered PCM,
over test-card frames, 60 frames with sound, a JAM, a too-small buffer and an
unload and reload.
`cmake.script_policy` checks that every script in `tests/cmake` sets
`cmake_minimum_required(VERSION 3.25)`, so each CMake release reads it the
same way. `retroarch.revision_literals` fails on any `format=<n>` or
`revision=<n>` literal in `tests/retroarch/*.cmake`: the hosted-only scripts
read both numbers from `include/nesturbator.h`, so a revision bump cannot
leave a stale value that only the macOS runner would see. `libretro.vendored`
checks that `libretro/libretro.h` is byte for byte the pinned upstream copy.
`libretro.info_claims` parses `libretro/nesturbator_libretro.info` and requires
the exact capability keys and pinned values, a `savestate_features` whenever
`savestate = "true"`, and no duplicate or unknown key; its self-test feeds it
bad files. `libretro.info_claims.self_test` also configures a scratch project to
show the guard in `tests/CMakeLists.txt`: configuring fails when the `.info`
claims a save-state level whose proving tests are not registered.
`libretro.no_quirks` is described with the libretro core above.
`libretro.host` loads the built libretro core at run time, calls it in the
order RetroArch does, and checks that the frame it receives equals the
runner's dumped image pixel for pixel, plus four colours written into the
test. `retroarch.compare` checks `compare_frame`, the tool the hosted `retroarch-e2e` job
uses to compare a screenshot with the runner's frame. It writes one picture as
a P6 image and as BMPs in each layout `sips` can produce (40, 108 and
124-byte headers, 24 and 32 bits per pixel, either row order), and requires
each to read back equal. It also requires a 257x240 or 256x239 image to fail
on size, one colour channel of pixel (17,200) off by one to be reported as
`first difference at 17,200`, and truncated or malformed files to be
rejected. `retroarch.compare.cli` runs `compare_frame` on an equal pair.
`retroarch.frame_index` dumps frame 37 of Nesteroids with the runner and requires
`frame_index`, the tool that finds a screenshot among the runner's frames 1..W
by RGB, to report 37; `retroarch.frame_index.dups` requires every repeated
frame in 1..1200 to have its partner at most 3 frames before it.
`retroarch.log_check` and its `.serialized`, `.unlisted_error`, `.rewind_warn`,
`.level_serialized`, `.level`, `.no_netcmd`, `.failed_load` and `.uncommented`
variants run `tests/retroarch/log_check.cmake` on fixture logs: a clean log
passes, and an unlisted `[ERROR]` line, a `[Rewind]` warning, a line allowlisted
only for `serialized` when checked at `deterministic`, a missing `[NetCMD]` line,
a failed state load and an allowlist entry without its comment all fail.
`palette.regen` rebuilds the colour table with `tools/palgen` and
checks that it matches the checked-in `src/palette_ntsc.c` byte for byte.
`vecconv.a9` converts the first three upstream `a9` (LDA immediate) tests in
`tests/vectors/fixtures` to the binary N65V form with `tools/vecconv` and
reads them back through the shared reader, which must decode exactly what was
written. It then runs them through the CPU with `cpu.vectors`, which links
the CPU object the library ships against a test bus of flat RAM that logs
every cycle, and requires each test's registers, RAM and every bus cycle
(address, value, read or write) to match: `65x02/a9: 0 of 3 vectors failed`.
`vectors.n65v` reads the committed sample `tests/vectors/65x02-sample.n65v`
through the same reader and requires 256 chunks of 100 tests, chunk k holding
opcode k, indexes 0 to 99 in each chunk, and nothing after the last chunk.
`cpu.vectors.<xx>` runs opcode xx's 100 sample tests through the CPU and
compares registers, RAM and every bus cycle, dummy reads included; it passes
only on exit status 0 and the exact line `65x02/<xx>: 0 of 100 vectors
failed`. A failure names the upstream test as `xx.json[i]` and the first field
that differs. Each test starts from zeroed RAM: after a pass the harness
zeroes the addresses the test listed, and after a failure all 64 KiB, since a
failing CPU may have written anywhere. `cpu.vectors.stray-write` runs two INC
tests that do not list their target address, the first with a wrong expected
A, and requires `65x02/e6: 1 of 2 vectors failed`: the first test's write
must not reach the second. The label `vectors` selects all 256 opcodes, `cpu.vectors.00`
to `cpu.vectors.ff`, with no opcode or vector skipped: the 151 official ones
in every addressing mode, the stable unofficial ones (NOP variants, LAX, SAX,
SLO, RLA, SRE, RRA, DCP, ISC, ANC, ALR, ARR, SBX and SBC `eb`), the twelve
JAM opcodes, and the unstable ANE, LXA, LAS, SHY, SHX, SHA and TAS. The CPU
has no decimal mode, as on the 2A03: SED and CLD set and clear D, PHP, PLP and
RTI keep it, and ADC and SBC stay binary. A JAM opcode makes eleven reads and
no write, and leaves the CPU jammed. ANE and LXA use a constant of `0xEE`,
the NTSC RP2A03G value, which the instance holds as part of its machine
profile.
`cpu.unit` covers what the sample cannot show, on the same CPU object and
test bus. A JSR at `0x017B` with S at `0x7D` pushes PCL over its own
high-address operand and must jump to the pushed byte: exactly six cycles,
ending at `0x0155` with S at `0x7B` (SingleStepTests 65x02 issue 18). After a
JAM opcode, each later step must be one read of `0xFFFF` with no register,
flag or PC change, and a JAM at `0xFFFF` must leave PC at `0x0000`.
`core.profile` creates an instance and requires both profile constants to be
`0xEE`.
`vectors.n65v.crafted` encodes a valid two-test buffer byte by byte and
requires the reader to reject, naming the byte offset at fault, every
truncation of it, bad magic, version 2, a cycle kind of 2, the wrong opcode, a
header count that disagrees with the tests present, a repeated index, and one
trailing byte. `vecconv.02` converts the first three tests of `02.json`,
written in the compact layout, and runs them through the CPU:
`65x02/02: 0 of 3 vectors failed`. `vecconv.a9_tail` converts three tests from
a prefix of `a9.json` cut inside the fourth; `vecconv.a9_tail.cut` asks the
same prefix for four and requires vecconv to fail. The fourteen
`vecconv.reject.*` tests each edit the `a9` fixture into one malformed input
(a fraction, a sign, an exponent, a leading zero, an address of 65536, a byte of 256, an
unknown cycle kind, an unknown or missing key, 256 cycles, an empty file, an
empty array or a short closed array without `--first`, a cut inside the third
test) and require vecconv to exit 1 with the byte offset.
`manifest.sha256` checks every line of `tests/roms/manifest.txt`: five
tab-separated fields, a pin that is a 40-digit commit or a release tag, a
licence, and a file whose SHA-256 equals the line's.
`manifest.sha256.selftest` lists a scratch file with a wrong hash and passes
only if the check reports it.
The `vectors-full` lane registers its tests only when the CMake option
`NESTURBATOR_VECTORS_FULL` is on, which its preset sets, so `ci` never touches
the network. `cpu.vectors-full.fetch` runs `tests/cmake/fetch_vectors.cmake`:
a sparse, depth-1 git fetch of upstream `nes6502/v1` at the commit
on the first line of `tests/vectors/pins.txt`. It fetches the blobless tree,
then its required blobs in batches of at most 16 before checkout (1.08 GB
uncompressed). This avoids one large lazy checkout pack request that
can stall upstream; the 1000 B/s for 60 seconds cutoff is unchanged. It then
checks the size and SHA-256 of all 256 files against that file's lines. A
missing, extra or altered file fails with its path and both hashes, and so
does a run without the network; nothing is skipped. When every file already
verifies it fetches nothing. `cpu.vectors-full.00` to `cpu.vectors-full.ff`
each convert one whole file with `vecconv`, which then requires exactly 10000
tests, and run it through the CPU; each passes only on the line
`65x02/<xx>: 0 of 10000 vectors failed` and prints its failing-vector count
otherwise. That is all 2,560,000 upstream tests. `cpu.vectors-full.sample-match`
converts the first 100 tests of every fetched file and requires them to equal
the committed sample chunk by chunk, byte for byte, which proves where the
sample came from; a difference names the chunk and the blob offset.
The `mmc3-oracle` lane registers its tests only when the CMake option
`NESTURBATOR_MMC3_ORACLE` is on, which its preset sets, so `ci` never touches
the network. It uses blargg's MMC3 ROMs from
`https://github.com/christopherpow/nes-test-roms` at commit
`95d8f621ae55cee0d09b91519a8989ae0e64753b` (`95d8f62`). That repository states
no licence, so the ROMs are fetched and never committed, and no text of theirs
is in the tree. `mmc3.oracle.fetch` runs `tests/cmake/fetch_blargg_mmc3.cmake`:
a sparse, blobless, depth-1 fetch of `mmc3_test_2` and `mmc3_irq_tests`, then a
size and SHA-256 check of the 12 ROMs listed in `tests/mmc3/pins.txt` and a
check that no other `.nes` file is there. It deletes only a directory it
created, which holds the marker `.nesturbator-mmc3`; `mmc3.fetch.guard`, in
`ci` and offline, shows it refuses a foreign directory, a symlink into the
source tree and an upper-case spelling of it. The test-only program
`mmc3-oracle` (`tests/mmc3/oracle.c`) judges a ROM by one of blargg's two
result protocols. `mmc3_test_2` writes the signature `DE B0 61` at
`$6001-$6003`, `$80` at `$6000` while it runs, then a result there (`0` is a
pass) and text from `$6004`; the oracle passes it only after it has seen `$80`,
read `0` and found `Passed` in the text. `mmc3_irq_tests` leave `1` in zero page
`$F8` when they pass; the oracle requires `1` at the frame budget and again 60
frames later. Its exit status is 0 for a pass, the reported value for a
failure, 120 for a ROM that never reported, 121 for no signature, 122 for an
image that does not load and 123 for bad usage; it never exits 77.
`tests/mmc3/oracle.txt` has one tab-separated row per ROM,
`key status code frames hash`: the key is the suite and ROM name such as
`mmc3_test_2/1-clocking`, the status is `pass` or `unsupported`, the code is
the expected exit status as `0xNN`, and frames is the budget; the hash is `-`.
Each row becomes the test `mmc3.oracle.<key>`, which passes when the exit
status equals the code, and an `unsupported` row that exits 0 fails until the
row is edited. These rows are not part of `tests/accuracy/scoreboard.txt`.
The table holds the 12 ROMs, 10 `pass` and two `unsupported`. All six
`mmc3_test_2` ROMs and the four Sharp-revision `mmc3_irq_tests` ROMs pass: `1-clocking`,
`2-details`, `3-A12_clocking`, `4-scanline_timing`, `5-MMC3`, and `1.Clocking`, `2.Details`,
`3.A12_clocking`, `4.Scanline_timing`, `6.MMC3_rev_B`. `mmc3_test_2/6-MMC3_alt` (exit
`0x02`) and `mmc3_irq_tests/5.MMC3_rev_A` (exit `0x03`) are recorded `unsupported`: they test
the NEC revision, and the core models the Sharp revision unless the cartridge header says
submapper 4. The board adds no IRQ delay beyond the A12 edge. In `ci`, offline,
`mmc3.pins` checks `tests/mmc3/pins.txt` (a header with a 40-hex commit and `none-stated`, then 12
lines of a 64-hex hash, path and decimal size, LF only), `mmc3.oracle.inventory` checks that
`oracle.txt` holds exactly the 12 pinned keys in the five-field form with exactly the two
NEC-revision keys `unsupported`, and `mmc3.oracle.unit` runs the oracle's judgement on
synthetic memory (a pass, a timeout, no signature, a result with `$80` never seen, text
without `Passed`, and a `$F8` that changes within 60 frames).
Run it with `cmake --workflow --preset mmc3-oracle`.
`vectors.pins`, in `ci` and offline, checks `tests/vectors/pins.txt`: its pin
line, 256 lines in order from `00.json` to `ff.json`, sizes summing to
1,081,529,097 bytes, and a commit equal to the sample's manifest pin.
`vectors.pins.selftest` swaps two lines in a copy and passes only if the check
reports them as not sorted.
`vectors.fetch.guard` checks, offline, that the fetch deletes only what it
created: a `65x02-src` directory without the fetch's marker file is refused
and left in place, and a directory that reaches the source tree through a
symbolic link, or through a different letter case on macOS and Windows, is
refused as inside the source tree; the fetch compares paths after resolving
them to the links' targets and the case stored on disk. A refused directory
that does not exist yet is not created.
`vectors.fetch.transport` models a working pinned tree fetch and a stalled
bulk checkout pack. It requires bounded blob requests before checkout,
preserves the transfer cutoff, and checks cold success, warm reuse, an
unavailable transport, a corrupt final file and an extra inventory file offline.
`bus.unit` checks the library's bus (`src/bus.c`) on its own: each read or
write advances time by 24 ticks, a byte written at `0x0001` reads back at
`0x0801`, `0x1001` and `0x1801`, a read outside RAM returns the last value on
the bus, and a write outside RAM changes no RAM byte.
`install.stage` installs the library into `build/ci/stage`, and
`install.consumer` builds `tests/consumer`, a separate project that includes
only `<nesturbator.h>`, against that install with `find_package`, then runs
one frame with it. `embed.subdirectory` builds `tests/embed`, a C-only
project that adds the source tree with `add_subdirectory`; it requires that
embedding enables no C++, adds no runner, libretro, `palgen`, `vecconv` or
host-helper target, adds exactly the targets `nesturbator_cpu` and
`nesturbator` and the helpers listed under "Using the library", and writes no
CPack configuration, then runs one frame.

## Continuous integration

`.github/workflows/ci.yml` runs on every pull request, every push to `main`,
on demand, and as part of a release and the nightly, with the same preset
commands as above. **Pull requests and pushes to `main` run Linux only** (x64
and arm64): a green pull request says nothing about macOS or Windows. The
macOS and Windows jobs run when the workflow gets `all_platforms`:

- every release, on the exact commit, and publishing depends on them passing;
- nightly, when `main` differs from the last successful scheduled run;
- a manual run of `CI` (the default) or `Nightly`, on any branch. Use this for
  a change to platform-specific code, run
  `gh workflow run nightly.yml --ref <branch>`: its platform results report
  under their own name, so they cannot replace the pull request's `CI required`.

The `build` job runs `ci` on Linux and `build-hosts` runs `ci` on macOS and
`ci-msvc` on Windows, each on x64 and arm64: six platforms in all. Hosted POSIX
build legs use the `ci-build` workflow preset, which leaves `retroarch-session`
tests to the `session-controls` job (Linux x64) and `session-controls-hosts`
(macOS arm64). The macOS Intel lane builds and takes part in six-platform hash
equality, but does not host the session matrix. The full local `ci` preset still runs those tests.
The `ci`, `ci-build` and `asan` test presets each write a lane-unique JUnit
file (`build/ci/ci.junit.xml`, `build/ci/ci-build.junit.xml` and
`build/asan/asan.junit.xml`), and every hosted job appends the five slowest
tests, the failures and the skip count to its run summary, including when the
job fails. Print the same table locally with:

```sh
cmake -DJUNIT=build/ci/ci.junit.xml -P tests/cmake/test_timings.cmake
```
For a generated `chore(main): release ...` push, every job in the direct `CI`
workflow skips, while Release calls this same reusable workflow on the exact
commit and remains eligible for full validation. Nightly also runs on a push to
`main`, except one that changes only the planning pointer or the coordination
note; its schedule is unaffected. The offline `hygiene.ci_release_push_policy` check and its self-test
verify the source-level routing and release gates; they do not exercise hosted
GitHub execution.
The `Release` workflow runs a `preflight` before the six-platform CI. It
requires the release tag format, the pushed commit, `main` ancestry,
`version.txt` and exactly one draft release, so a wrong identity fails before
any runner starts, and the matrix does not run at all when no release was
created. A final `Release required` job fails the run unless every job
succeeded, or the only skips are `ci` and `publish` on a push that created no
release. A separate `Release recovery` workflow, dispatched from the release
tag, finishes publishing a draft whose complete, attested 20-asset set is
already attached; `rehearse: true` verifies it and publishes nothing. See
[`docs/releases.md`](docs/releases.md#finishing-an-interrupted-release) for the
command.
The AccuracyCoin build-input fingerprint treats only the three
`NESTURBATOR_VERSION_*` numbers as release metadata; every other public-header
byte and fingerprinted input stays exact. Nightly excludes the label from its
three-repeat suite-flake job.
The test harness uses the driver's test-only
`STATE_SESSION_TEST_QUIT_GRACE_MS` override; production deadlines are unchanged.
Each build leg also checks its three archives and writes native-frame
hashes for each pinned game's boot and the DABG port-0, port-1 and combined
input scripts:

```sh
cmake -DBUILD=build/ci -DOUT=hashes.txt \
      -DMOVIE_WRITER=build/ci/tests/runner.game_movie \
      -P tests/cmake/write_hashes.cmake
```

The Linux x64 `build` leg then builds the runner for wasm32 and compares it
with the native one (Building, above).

The `hygiene` job runs the `hygiene` lane, `asan` runs `asan` with Clang 18,
and `nofp` runs `nofp` with GCC 14 on Linux x64 and arm64. A separate read-only
`PR title` workflow requires a Conventional Commit title and runs on PR edits
without restarting source builds. `hash-equality` requires the two Linux
`hashes.txt` files to be byte-identical, and `hash-equality-hosts`, on an
all-platform run, all six, so a platform that computes a different frame, or a
different state, fails the run or the release. Each also requires nonempty artifacts with
the exact 124-key inventory, state pins included, from `tests/cmake/hash_keys.cmake`, checking the key
set of every artifact, and rejecting duplicates, missing keys, extra keys and
malformed hashes. The normal release path requires both `CI required`, which
passes only when every required source job succeeded, and the separate
`PR title` check. The title context is activated after its first matching
check succeeds, before the workflow repair PR is merged. Title-job proof logs
are captured directly to files and hashed without platform text rewriting. Every
action is pinned to a commit SHA, and Dependabot proposes updates weekly.
Each build lane clears its native hash file before testing, then uploads the
same `tests/hashes.txt` that CTest generated and checked against the pin. It
reuses that validated output for the upload, and a missing output fails the
artifact upload. The artifact still contains a single `hashes.txt`.

On an ordinary direct push to `main`, CI runs only classification, hygiene and
`CI required` when the verified complete push range modifies only the `.planning`
submodule pointer and/or `docs/coordination/milestone-context-2026-11-03.md`,
without changing their types or modes. Missing or unusual event data, unavailable
history, an empty or mixed diff, or a comparison error falls back to full CI.
Both classification and hygiene must succeed; the required check rejects missing,
failed or unexpected results. Pull requests retain their separate documentation
allowlist. Manual and reusable Release runs keep their existing coverage, and
Nightly remains separate. The generated release push continues to defer its
validation to the reusable Release workflow.

The `dev`, `ci`, `ci-msvc` and `asan` test presets run CTest four tests at a
time (`execution.jobs`). The three long tests, `vectors.registration_policy`,
its self test and `runner.write_hashes`, carry a CTest `COST`, so a cold build
with no timing history starts them first. The `asan` lane does not register them
or the shell session matrix (`NESTURBATOR_SHORT_RUNS`, which only that preset sets).
The required `vector-inventory` job configures `vectors-full` once without
running its fetch fixture and shares its actual CTest inventory with the six
build legs through an artifact from the same invocation. Each leg checks its
own sample inventory and that full inventory, including labels, fixtures and
no-skip properties. Local runs retain the configure-only fallback. The policy
reads individual test objects for property queries rather than reparsing the
entire inventory each time. Nightly still fetches the vectors cold.
The no-skip policy likewise extracts each test object before checking its
properties, retaining all skip/disabled rejection checks without repeatedly
parsing the full inventory for each property.

The hosted `retroarch-e2e` job (macOS, all-platform runs only) configures and builds the tools and generated
cartridge fixtures, then runs its real-host checks without repeating the local
suite already required by the build lanes. Job limits retain their existing
measured envelopes until isolated hosted durations are available. The title
check remains in CI, including the `edited` trigger; moving it to a separate
workflow also requires a coordinated required-check ruleset change.

The `perf` job runs on every pull request on ubuntu-24.04. It builds the pull request's merge
commit and its first parent (the tip of `main`, which ENGINEERING section 5 calls the merge
base) with the `ci` preset, runs each under Cachegrind for 60 and 360 frames on nesteroids
(NROM), runner (MMC1) and M4_P256K_C256K (MMC3), and reports instructions per frame as
(Ir(360) - Ir(60)) / 300 in the job summary and the job log. The job is part of CI required and fails a
pull request when any ROM's instructions per frame rise by more than 1.00%, unless
tests/perf/allow.txt carries a valid line for that ROM; an unstable base (two base measurements
differ) always fails; a base that cannot be built or run shows `n/a` and does not fail the pull
request. Wall time is never measured or gated. The `perf.roms_render` test shows that
all three ROMs draw a non-blank frame 60, so the job never measures an idle PPU.

`.github/workflows/nightly.yml` runs the `vectors-full` lane every night at
04:17 UTC on Ubuntu 24.04, on demand, on every push to `main`, and on pull
requests that change a file that can change what its tests run: the workflow,
the root `CMakeLists.txt`, `CMakePresets.json`, `tests/CMakeLists.txt`,
`tests/vectors/`, `tests/cpu/`, `tools/vecconv/`, `src/cpu.c`, `src/internal.h`,
`include/nesturbator.h` and the scripts `fetch_vectors.cmake`,
`vectors_full_run.cmake`, `vectors_sample_match.cmake` and
`vector_registration_policy.cmake` in `tests/cmake/`.
It is outside `CI required`, so a red nightly blocks no merge. Generated
Release Please pull requests skip the non-required Nightly lanes because they
already run required CI; pushes to `main` still run Nightly after merge. Other
relevant pull requests, scheduled runs and manual runs keep the existing lanes.
Scheduled and manual runs also call `ci.yml` with macOS and Windows (the
`platforms` job). A scheduled run skips it only when `main` is the commit of
the last successful scheduled run; if that cannot be read, it runs. Only a
passing scheduled run closes the `nightly` issue.
Before the full run, it saves the CTest JSON inventory and checks all 258
full-tier tests,
including their labels, fixtures and no-skip properties. The workflow then
runs the lane once and saves its JUnit result. Both files are uploaded together
as `vectors-full-evidence-<run ID>`; the job summary records the event, head
SHA, run URL and artifact name. This makes each main commit's exact run and
test evidence queryable by its run ID. The workflow fetches the full set at
its pin on every run, with no cache, because a cache used every night would
stop the fetch from ever being tested; offline, or with any file differing
from `tests/vectors/pins.txt`, it fails rather than skips. Scheduled and
main-push runs share one open issue labelled `nightly`: a failure opens it,
or updates it with the event, head SHA, run URL and failing keys
(`65x02/<xx>`, `fetch`, `sample-match`), and the next passing run closes it.
The `suite-flake` job builds the `ci` preset on Ubuntu 24.04 and runs its
suite three times in random order with
`ctest --preset ci --repeat until-fail:3 --schedule-random`; any failure fails
the job, and its outcome is reported in the same `nightly` issue.
In `ci` itself, `accuracycoin.report_fresh` runs the AccuracyCoin report
command on a nested work directory whose tree has just been removed, so a test
that relies on another test having made its directory fails in the fixed order
too.

The same workflow runs the `mmc3-oracle` lane (`cmake --workflow --preset
mmc3-oracle`) as a second job, built like `vectors-full`: `contents: read`
only, pinned actions, no cache and no skip code. It saves its CTest inventory
first, runs the 12 blargg MMC3 rows, uploads the inventory and its JUnit file as
`mmc3-oracle-evidence-<run ID>`, and feeds the same `nightly` issue, whose body
lists its failing keys (`mmc3_test_2/<name>`, `mmc3_irq_tests/<name>`,
`mmc3.oracle.fetch`). Pull requests that change `tests/mmc3/`, its fetch, run
and inventory scripts, `src/mapper_mmc3.c`, `src/mapper.h`, `src/ppu.c`,
`src/cartridge.c` or `src/bus.c` run it too. The hygiene test
`hygiene.nightly_workflow_policy` checks each lane on its own job text, and its
self test mutates both lanes. The nightly `state-fuzz` job runs
`fuzz.state.libfuzzer` for 60 s on the committed `tests/fuzz/corpus_state` and
reports in the rolling nightly issue; a crash it finds becomes a `regress-`
seed in the fixing PR. The ROM
loader fuzz outcome is recorded in the job summary and included in
scheduled and main-push failure issues. It uses GitHub's per-job token: the
full-run job has only `contents: read`, and only the report job has
`issues: write`. Checkout credentials are not persisted and the workflow
makes no commits.

After the Phase 2 merge, collect release, exact-commit main-push and first
post-merge scheduled vector evidence with this read-only command (replace the
SHA and tag with the merge commit and expected release tag):

```sh
scripts/phase2_outcomes.sh <phase-2-merge-sha> <release-tag>
```

It reports external events that have not happened yet as `PENDING` (exit 2);
completed failures return exit 1, and a fully passing report returns exit 0.
Only a published release and successful runs with matching commits and all
258 completed vector results are reported as `PASS`. It requires authenticated
`gh`, `jq` and CMake. Run `scripts/phase2_outcomes.sh --self-test` to exercise
the evidence parser without querying GitHub.

Locally, the lane keeps the fetched files in `build/vectors-full/vectors-full`.
To keep them somewhere that survives a clean build, set the cache variable
`NESTURBATOR_VECTORS_DIR` in an untracked `CMakeUserPresets.json`, for example
a configure preset that inherits `vectors-full`. The files go in its
`65x02-src` subdirectory, which the fetch replaces only when it holds the
marker file `.nesturbator-vectors` that the fetch wrote; any other
`65x02-src` there fails the fetch. Files fetched before the move to
`65x02-src` remain in `<dir>/src`, about 1 GB that the fetch never deletes;
delete that directory by hand. The fetch refuses a directory inside the
source tree other than under `build/`, after resolving symbolic links. To
move to a new upstream commit, regenerate `pins.txt` and the vector sample in one change. The
command below prints the new total size, which replaces 1,081,529,097 in
`tests/cmake/pins_check.cmake`:

```sh
cmake -DDIR=build/pins -DSOURCE_DIR=. -DGIT=git -DCOMMIT=<40-digit upstream commit> \
      -DWRITE_PINS=tests/vectors/pins.txt -P tests/cmake/fetch_vectors.cmake
```


### Performance allow file

`tests/perf/allow.txt` lists reviewed exceptions to the performance gate, which fails a ROM whose
instructions per frame grow by more than 1.00%. A line reads
`<rom> <max_percent_x100> <expires YYYY-MM-DD> <reason...>`, for example
`nesteroids 350 2026-12-31 PPU timing fix, see #NN`. The cap is a percent times 100 (350 is
3.50%), and the expiry is at most 60 days after the day the check runs; an expired line, a
malformed line, a duplicate, an unknown ROM and an empty reason each fail with their own message.
A line is reviewed in the pull request that adds it and is removed after that pull request
merges. The summary table prints the ROM, the cap and the expiry of an applied line, never the
reason. A base measurement that differs between its two runs prints `UNSTABLE` and fails whatever
the allow file says. The `perf.gate_selftest.*` tests run the comparison on synthetic data and
show that a slowdown above 1% fails without a line and passes with one.

## Using the library

Install the library, its header and its package files:

```sh
cmake --install build/ci --component library --prefix <dir>
```

This writes `include/nesturbator.h`, the static library under `lib`, a CMake
package under `lib/cmake/nesturbator` and `lib/pkgconfig/nesturbator.pc`.
Both package files find their paths relative to themselves, so the directory
can be moved. From CMake:

```cmake
find_package(nesturbator CONFIG REQUIRED)   # with CMAKE_PREFIX_PATH=<dir>
target_link_libraries(app PRIVATE nesturbator::nesturbator)
```

With pkg-config, set `PKG_CONFIG_PATH=<dir>/lib/pkgconfig` and use
`pkg-config --cflags --libs nesturbator`. The components `runner` and
`libretro` install `bin/nesturbator-run` and `cores/` with `info/`.

The source tree can also be embedded in another CMake project, which needs
only a C compiler:

```cmake
add_subdirectory(nesturbator)               # or FetchContent_MakeAvailable
target_link_libraries(app PRIVATE nesturbator::nesturbator)
```

An embedded build adds only the library and its `library` install rules,
plus four build helpers with the `nesturbator` prefix: the CPU object library
`nesturbator_cpu` that the library folds in, the CMake functions
`nesturbator_core_flags` and `nesturbator_warnings`, and the option
`NESTURBATOR_NOFP`. The runner, the libretro core, `palgen`, `vecconv`, the tests and the release
packaging are built only when nesturbator is the top-level project. On a system or
processor other than the six release targets, a top-level build still
configures and names its archives after what CMake reports, with a warning.

Every struct passed to or from the library starts with a `size` field. A
caller zeroes the struct with `memset`, then sets `size` to its `sizeof` and
fills the other fields. For `nesturbator_config` that is `size` and `abi`
(`NESTURBATOR_ABI_VERSION`); the zeroed allocator means `malloc` and `free`.
Zeroing first keeps padding and the bytes a newer header appends at zero, so
a host built against a newer header still runs with an older library.

The public functions are:

- `nesturbator_create` and `nesturbator_destroy` make and free an instance.
- `nesturbator_get_version` writes the library's version; a host compares it
  with `NESTURBATOR_VERSION_*` when the library may differ from the header.
  `nesturbator-run` calls it for `--version`.
- `nesturbator_get_info` writes the video and audio format and the loaded
  mapper.
- `nesturbator_get_palette` writes the palette as XRGB8888.
- `nesturbator_load_cartridge` loads an iNES image through the strict NTSC route;
  `nesturbator_load_cartridge_region` accepts a per-load `Auto`, `NTSC` or `PAL`
  preference and `nesturbator_get_region` reports the effective loaded region;
  `nesturbator_unload_cartridge` removes it and restores the state of a new
  instance. The libretro adapter calls the unload.
- `nesturbator_check_cartridge_image` reports the loader's refusal check and
  the image's declared mapper, submapper and sizes without an instance, so a
  host can name a cause and a sweep can read a header; it allocates nothing and
  changes nothing.
- `nesturbator_set_input` sets the next frame's controller state and
  `nesturbator_run_frame` runs one frame.
- `nesturbator_reset` is the soft reset below.
- `nesturbator_get_memory` and `nesturbator_save_generation` give the
  battery span and its write counter (Battery saves, below).
- `nesturbator_peek_cpu_ram` reads CPU RAM for test harnesses.
- `nesturbator_state_size`, `nesturbator_save_state` and
  `nesturbator_load_state` save and restore the whole machine (Save states,
  below).

### Regional cartridge admission

The original `nesturbator_load_cartridge` keeps its NTSC contract: a NES 2.0
image must have timing byte 12 exactly zero, and the existing iNES reserved-byte
checks still apply. The opt-in `nesturbator_load_cartridge_region` uses NES 2.0
timing values 0 (NTSC), 1 (PAL), 2 (multi-region) and 3 (Dendy). Bits 2-7 of
byte 12 must be zero. Explicit NTSC or PAL metadata accepts `Auto` or a matching
preference; a mismatch and Dendy are refused. Multi-region and legacy iNES
images use the supplied preference. The library maps `Auto` to NTSC for them;
the runner and the libretro adapter read a single-region NES 2.0 declaration,
otherwise the content's base name, and pass the resulting preference before
the call ([How the region is chosen](#how-the-region-is-chosen)). The active
region stays fixed through soft reset; unload and no-content queries report
NTSC.

For a NES 2.0 image, header byte 15 (default expansion device) may hold any
value and is ignored on every board except the FC-GMK profile, where it must be
zero. Bytes 13 (console-specific data) and 14 (miscellaneous ROMs) must still be
zero, and iNES 1 images still need bytes 8 to 15 zero. The value does not change
how the game runs or its save states; expansion-port devices are not emulated.

PAL admission is limited to the following mapper/submapper pairs. Every image
must also pass the existing board's full PRG/CHR geometry, RAM, battery, trainer,
header and payload-size checks; the regional route does not relax them.

| PAL pair | Joint board/layout boundary |
| --- | --- |
| 0/0 | NROM: 16 or 32 KiB PRG; 8 KiB CHR ROM or declared 8 KiB CHR RAM |
| 1/0 | MMC1: existing 32-512 KiB PRG, 8-128 KiB CHR ROM or 8 KiB CHR RAM, and bounded PRG RAM profiles |
| 2/0, 2/1 | UxROM: 16 KiB PRG banks through 4 MiB; 8 KiB CHR ROM or declared CHR RAM |
| 3/0, 3/1 | CNROM: 16 or 32 KiB PRG and 8, 16 or 32 KiB CHR ROM |
| 4/0 | MMC3: 16-512 KiB power-of-two PRG, 8-256 KiB CHR ROM or 8 KiB CHR RAM, and its existing 0/8 KiB PRG RAM profiles |
| 5/0 | MMC5: existing nonzero 8 KiB-multiple PRG up to 2 MiB and 1 KiB-multiple CHR ROM up to 1 MiB; CHR ROM only; no trainer or four-screen |
| 7/0 | AxROM: 32-256 KiB PRG in 32 KiB banks and declared 8 KiB CHR RAM |
| 9/0 | MMC2: 128 KiB PRG and 128 KiB CHR ROM in 8 and 16 KiB banks; no trainer or RAM |
| 11/0, 11/1, 11/2 | Color Dreams: 32-128 KiB PRG in 32 KiB banks, 8-128 KiB CHR ROM, no RAM or battery |
| 37/0 | Mapper 37 multicart: exactly 256 KiB PRG and 256 KiB CHR ROM, no RAM, battery or trainer |
| 66/0 | GxROM: exactly 32, 64 or 128 KiB PRG in 32 KiB banks, 8-32 KiB CHR ROM, no RAM or battery, submapper 0 |
| 69/0 | Sunsoft FME-7 (default board): a power-of-two 32-512 KiB PRG and 8-256 KiB CHR ROM, 0 or 8 KiB PRG RAM, work or battery-backed, no trainer |
| 71/0, 71/1 | Camerica: a power-of-two 32-256 KiB PRG and declared 8 KiB CHR RAM; no trainer, RAM or battery |
| 79/0 | NINA-003-006: 32-64 KiB PRG in 32 KiB banks, 8-64 KiB CHR ROM, no RAM or battery |
| 87/0 | J87: 16 or 32 KiB PRG, 16 or 32 KiB CHR ROM, no RAM or battery, no trainer |
| 118/0 | TxSROM: a power-of-two 32-512 KiB PRG and 8-128 KiB CHR ROM, the MMC3 0/8 KiB PRG RAM profiles, no trainer |
| 119/0 | TQROM: a power-of-two 32-512 KiB PRG and 8-64 KiB CHR ROM with 8 KiB CHR RAM beside it; no PRG RAM, battery or trainer |

Applicable legacy iNES forms use submapper zero and the same board geometry.
Legacy latch-board images can use a PAL preference under the same geometry.
Mapper 2/2, mapper 3/2, MMC3/4, MMC1/5 and AxROM/2 remain available through
their current NTSC admission where already supported, but are not in the PAL
allowlist. Mapper 9/0 is admitted only with the exact 128 KiB PRG and 128 KiB
CHR geometry above. A valid NROM metadata pair does not bypass its 16/32 KiB PRG
or 8 KiB CHR requirement. An MMC5 image at mapper 5/submapper 0 that passes the
bounded profile is accepted with PAL timing; the `mapper N is not supported with
PAL timing` line names only an image outside that profile.

Invalid preferences and null required inputs return `NESTURBATOR_ERR_ARGUMENT`.
Malformed metadata, preference conflicts, Dendy, unsupported board pairs and
invalid layouts return `NESTURBATOR_ERR_CARTRIDGE`. Allocation failure returns
`NESTURBATOR_ERR_NO_MEMORY`. Every rejected or unallocatable replacement leaves
the active cartridge, cheats, RAM/save span, clocks and output untouched. The
region query returns NTSC for NULL or an unloaded instance. States require
the same resolved region and preserve any unread PAL PCM. PAL uses 32 half-master ticks per CPU cycle, with M2 edges
at +13 and +32, and 10 ticks per PPU dot. Its raster is 312 lines of 341 dots,
with pre-render line 311, vblank from line 241 dot 1 to line 311 dot 1, no odd
frame shortening, and the 2C07 OAM refresh window on lines 265–310. The
picture carries the console's black border: the top scanline and the leftmost
and rightmost two pixels of every line are black regardless of the backdrop,
and the bottom line is not cropped. The
[NESdev Overscan page](https://www.nesdev.org/wiki/Overscan) states this in its
PAL section, but cites NESdev BBS threads rather than hardware documentation,
so it is the best available statement, not a measured specification. PAL
reports the exact frame rate 322445/6448 and 48 kHz audio. Public frames target absolute
nominal endpoints at 1,063,920 ticks per frame and carry instruction or DMA
overshoot forward. PCM uses 640/709379 samples per tick, so each frame returns
959 or 960 samples and eight frames return 7,678; generated samples stay in the
bounded ring across frame endpoints and the seven CPU cycles of Reset. PAL APU
four-step quarter-frame edges are at CPU cycles 8313, 16627, 24939 and 33253,
with half-frame edges at 16627 and 33253; its frame IRQ window is 33252–33254
and the sequence wraps at 33254. Five-step mode clocks its final quarter/half
edge at 41565, wraps at 41566, and raises no frame IRQ. PAL noise periods are
`4, 8, 14, 30, 60, 88, 118, 148, 188, 236, 354, 472, 708, 944, 1890, 3778`
CPU cycles; PAL DMC rates are `398, 354, 316, 298, 276, 236, 210, 198, 176,
148, 132, 118, 98, 78, 66, 50` CPU cycles. These tables and the frame schedule
follow the [NESdev APU Noise](https://www.nesdev.org/wiki/APU_Noise),
[APU DMC](https://www.nesdev.org/wiki/APU_DMC), and
[APU Frame Counter](https://www.nesdev.org/wiki/APU_Frame_Counter) references.
The current phase-based 3/4-cycle `$4017` reset delay is retained for PAL as an
explicit 2A07 assumption.

Soft reset: `nesturbator_reset()` is the console's Reset button. Call it
between frames. It keeps CPU RAM and cartridge RAM (PRG RAM and CHR RAM), so
saves survive, and keeps A, X, Y and the host's input state. The controller
strobe and shift registers and a pending OAM DMA are cleared. Mapper registers
are kept, so the reset vector is read through the board's current banks. The
exception is the block register of the mapper 37 and 47 multicarts, which
returns to block 0, so the cartridge's menu runs again; their MMC3 registers are
kept. The console's reset line clears mapper 37's register; for mapper 47 this is
an owned choice.
The CPU sets the I flag, lowers S by 3 and takes the reset vector in 7 CPU cycles, which count
in `ticks`. The PPU restarts at the top of the picture and ignores writes to
`$2000`, `$2001`, `$2005` and `$2006` until the end of the next vblank, 29,667
CPU cycles from the reset (the NESdev Wiki documents about 29,658); it keeps
`v`, the status flags, the OAM address and video memory. The APU is silenced as
by a write of 0 to `$4015`, its IRQs are cleared and the last `$4017` mode is
re-applied. Load is unchanged: there is no write-ignore window and no startup
sequence at power-on, so the soft-reset work leaves frame and audio hashes from
load unchanged. With no cartridge it does nothing and returns
`NESTURBATOR_OK`.

### Battery saves

`nesturbator_get_memory(inst, NESTURBATOR_MEMORY_SAVE_RAM, &data, &size)`
writes a pointer to the cartridge's battery RAM and its size. The core does no
file I/O: the host keeps the save file. A NULL `inst`, `data` or `size`, or any
other kind, returns `NESTURBATOR_ERR_ARGUMENT` and writes nothing. With no
cartridge, or a cartridge without battery RAM, it returns `NESTURBATOR_OK` with
`NULL` and 0. The pointer stays valid from a successful load until unload, the
next successful load or destroy; `nesturbator_reset()` and a refused load keep
it, as does `nesturbator_load_state`, which copies into the same allocation.
Copy a saved file in after load and before the first frame; read the span
whenever you are between calls. The span's bytes do not depend on pointer
width, so 32-bit and 64-bit builds share save files.

`nesturbator_save_generation(inst)` counts CPU bus writes that reached the
span while the board had that RAM enabled and writable, whether or not the
byte changed. A read-modify-write counts both of its writes. It runs from
`nesturbator_create()` and never resets or decreases, so compare it with `!=`
and write the file when it moves. Load (including trainer bytes), reset,
unload and writes through the pointer do not count. A state load counts once
when it changes the battery bytes and not at all when it leaves them
unchanged; a refused load never counts (Save states, below). `NULL` gives 0.

PRG RAM is one block laid out `[V work][N NVRAM]`, work RAM first, and the
save span is the N battery bytes (hardware: NESdev Wiki "MMC1", SOROM). The
header gives the sizes:

| Header | V (work) | N (battery) | Span |
|---|---|---|---|
| iNES 1, mapper 1, PRG up to 256 KiB, no battery | 8 KiB | 0 | none |
| iNES 1, mapper 1, PRG up to 256 KiB, battery | 0 | 8 KiB | 8 KiB |
| iNES 1, mapper 1, PRG above 256 KiB, no battery | 32 KiB | 0 | none |
| iNES 1, mapper 1, PRG above 256 KiB, battery | 0 | 32 KiB | 32 KiB |
| iNES 1, mapper 4, no battery | 8 KiB | 0 | none |
| iNES 1, mapper 4, battery | 0 | 8 KiB | 8 KiB |
| iNES 1, mapper 69, no battery | 8 KiB | 0 | none |
| iNES 1, mapper 69, battery | 0 | 8 KiB | 8 KiB |
| NES 2.0 | byte 10 low nibble | byte 10 high nibble | N bytes at offset V |

With V = N = 0, `$6000-$7FFF` reads as open bus. A trainer on a mapper 1
image with no declared RAM maps its 8 KiB as work RAM (the trainer at `$7000`)
and has no span.

Known gap: an iNES 1 SOROM dump gets one 8 KiB battery block, because that
header cannot say that half of the RAM is volatile; use a NES 2.0 header
(V = 8 KiB, N = 8 KiB) for a true SOROM. An iNES 1 SUROM save is 32 KiB.

Mapper 4 (MMC3) takes the same layout with one rule: V and N are each 0 or
8 KiB, never both (NES 2.0: none, 8 KiB work, or 8 KiB NVRAM). Known gap: an
iNES 1 MMC3 image always gets 8 KiB of RAM, so games that expect no RAM at
all, such as Low G Man, need a NES 2.0 header with V = N = 0.

Mapper 118 (TxSROM) has mapper 4's RAM and save, iNES 1 forms included. The
default mapper 69 board takes one rule of the same kind: PRG RAM is none, 8 KiB
work or 8 KiB NVRAM. Mappers 37, 47, 71 and 119 have no PRG RAM and no save.

### Save states

A state is an exact snapshot of the whole machine at a frame boundary. It is
valid for the same format version, ROM, board and resolved region, and it is byte-identical on
every platform. The bytes do not depend on pointer width, so 32-bit and 64-bit
builds read each other's states. The library does no file I/O and never
allocates for a state; the host owns the buffer and decides where states live.

The current state format is 17 and the behavior revision is 32. Format 17 adds the
registers of the boards for mappers 37, 47, 71 and the default mapper 69 board, and
mapper 119's 8 KiB of CHR RAM; mapper 118 has the mapper 4 layout. Format 16 adds the
mapper 23 and mapper 33 registers. Format 15 adds the
latch register for mappers 11, 66, 79 and 87. Format 14 adds the
bounded MMC5 register block, its scanline-detector transient state and the 1 KiB
ExRAM. Format 13
binds explicit board identity and stores the FC-GMK mapper registers, pending
IRQ and full PSG state. Format 12 added PAL region identity and queued PCM in
playback order. The library refuses formats 1 through 16. Format 11 added the pending
`$2007` countdown and last fetch byte. Format 10 replaced
the per-slot sprite arrays with eight packed sprite output units and adds the two
fields `spr_skip` (the dot-340 skip pixel pending on line 0) and `corrupt` (the pending
OAM corruption: bit 7 and a five-bit seed). Format 9 adds
the sprite evaluation done flag and drops the stored evaluation target line, so
a save taken while evaluation walks past the 64th entry resumes the same walk.
Format 8 adds
the serialized internal data-bus latch beside the external open-bus latch, so a
save taken between a `$4015` read and the next external bus drive resumes both
latch values. Format 7 adds
the five-bit secondary-OAM address counter and its overflow latch, and the
pending `$2001` mask with its three-dot effect countdown, so a save taken during
sprite evaluation or a rendering-enable transition resumes the same counter,
latch and pending mask. Format 6 adds
the DMC output unit's latched silence meaning for the current eight-bit cycle,
so a save taken mid-byte resumes the same audible or silent action. Format 5
adds the DMC's one-shot aborted-halt countdown: 0 inactive, or 1 through 3
future CPU clocks until a single halted read with no sample fetch. Format 4
adds
MMC2's eight bounded bank, mirroring and latch bytes. The format also stores
the sampled NMI line, captured request, last instruction poll, retained
close-edge IRQ level and accepted IRQ decision independently of the live IRQ
line. It also stores an active BRK/IRQ/NMI entry's origin, next unperformed bus
action, selected vector pair and partial low-vector byte. Only reachable
completed-action stages load. The CPU records IRQ acceptance at the
instruction-specific hardware poll point, using old I for CLI, SEI and PLP and
retaining the first branch poll through later cycles (with the page-cross poll
added). A source cleared after acceptance does not revoke the pending IRQ before
entry arbitration. NMI wins that shared arbitration; an IRQ still asserted after
RTI restores I can be accepted again. State distinguishes a recognized NMI
request from an inhibited candidate that still requires the held input. Normal
instruction execution drains a restored entry
before continuing at the next instruction boundary. Public save/load uses
frame-boundary host calls and exposes no exact mid-entry stop; the core remains
synchronous. Exact race and loaded-entry cutpoints are exercised by internal
tests, while core, runner and libretro replay tests cover public frame-boundary
continuation.

1. `nesturbator_state_size(inst)` returns the exact length of a state of the
   loaded cartridge. It is 0 for a NULL instance or with no cartridge, and the
   same value from a successful load until unload.
2. `nesturbator_save_state(inst, buf, capacity)` writes exactly that many
   bytes. A larger buffer is fine and the bytes past the size are not touched;
   a smaller one returns `NESTURBATOR_ERR_BUFFER_TOO_SMALL` and writes nothing.
   A NULL `buf` is never a size query. Saving changes nothing in the instance,
   and saving a jammed instance succeeds.
3. `nesturbator_load_state(inst, buf, size)` needs `size` to equal the state
   size exactly. A load is all or nothing: every refusal leaves the instance
   byte for byte as it was. Loading a state saved after a JAM opcode makes the
   next frame return `NESTURBATOR_STOP_JAM`; loading a clean state clears the
   latch.

Load checks in this order and reports the first failure: arguments, a length
below the 64-byte header, the magic and format version, the cartridge identity
(mapper, submapper, board, region and ROM CRC-32), the length against the state size
and the header's total size, the CRC-32, and then the contents. A header size
other than 64, a reserved byte other than zero and any field out of range are
content checks and report `NESTURBATOR_ERR_STATE_INVALID`. So does a PPU
position ahead of the header's tick count or one whole frame or more behind it,
and so does a tick count above 2^62 (counters near 2^64 would wrap and never finish),
which keeps the first frame after a load to about one frame of work. A mapper 69
state, on either board, with its IRQ pending and IRQ control other than `0x81` (counter enable and
output) is refused the same way, because the board cannot raise that IRQ.

The header is 64 bytes, every multi-byte field little-endian:

| Offset | Bytes | Field |
|---|---|---|
| 0 | 8 | magic `89 4E 54 53 0D 0A 1A 0A` |
| 8 | 2 | format version |
| 10 | 2 | header size, 64 |
| 12 | 4 | total size |
| 16 | 4 | behaviour revision of the saving library |
| 20 | 2 | mapper id |
| 22 | 1 | submapper |
| 23 | 1 | region, 0 for NTSC and 1 for PAL |
| 24 | 4 | ROM CRC-32 of the 16 header bytes (byte 15 counted as zero), PRG ROM and CHR ROM |
| 28 | 4 | state CRC-32 of every byte except these four |
| 32 | 8 | frame number |
| 40 | 8 | ticks |
| 48 | 1 | board selection, 0 for default boards and 1 for FC-GMK |
| 49 | 15 | reserved, zero |

The machine fields, the whole PRG RAM (battery RAM included) and the 8 KiB CHR
RAM (when the board has it) follow. The video frame buffer, caller's PCM output
and transient staged PCM are not in a state; APU sample phase and synthesizer
and filter history are machine state and are serialized. This distinction also
holds in an internal snapshot before the first output frame: `core.nmi_state`'s
`test_frame_zero_empty_pcm_preserves_history` saves at frame 0 with no PCM
staged and nonzero audio history, restores it canonically, and checks empty
drain plus future continuation. Frame numbers and ticks continue from the saved
point: the first frame after a load reports the number and ticks of the
uninterrupted run.

Battery RAM and the save generation: a state includes the battery RAM. Loading
a state whose battery bytes differ from the instance's raises `nesturbator_save_generation`
once, so the host writes the `.sav`. Loading a state whose battery bytes match,
however many times, never moves it, and neither does a refused load, so
repeated loads such as rewind never trigger a write.

Another format version is refused, never converted. Keep rewind buffers in
memory, and expect user-kept states to need re-creating after a release that
raises the format version. The behaviour revision is recorded and not
enforced: after an emulation fix an old state still loads, but its later frames
may differ from the run that saved it.

| Format version | Introduced |
|---|---|
| 1 | first release that contains save states |

A format bump ships under a `feat:` title with a changelog line saying older
states are refused. It does not change `NESTURBATOR_ABI_VERSION`, because the
C interface is the same.

Battery RAM is part of the PRG RAM, so a load replaces it. Rewinding past an in-game save reverts the save RAM.

The `core.state_fork.*` tests (one per committed game, plus
`core.state_fork.stress` and `core.state_fork.nmi`) fork games on all six boards,
a DMA and interrupt stress program (on NROM and on MMC3), and an owned NMI
program at public frame boundaries. The NMI program records a one-based guest
entry sequence, changes the visible backdrop, and keeps pulse audio active.
Each saved fork restores into a differently run and poisoned instance; later
native state, frame, tick, PCM, and independently expected guest events must
match the uninterrupted timeline. The board and DMA/interrupt matrices remain
registered, and the tests also show that saving every frame changes nothing.

The `core.state_reject` test shows the refusals. It loads each game's state into
every other game, flips every byte of a state and expects the status of the
first failing check, truncates the state to every shorter length, and sets every
bounded field just past each of its bounds (with the CRC-32 recomputed) and at
the type's limits, expecting `NESTURBATOR_ERR_STATE_INVALID`. Fields at their
bounds are loaded and run for a frame. After every refusal the instance and
`nesturbator_save_generation` are unchanged. The same test runs under the
address and undefined-behaviour sanitizers in the `asan` preset.

### Old save states after a region change

Region is byte 23 of the state header: 0 for NTSC and 1 for PAL. A state saved
for the other region is refused as `wrong game`
(`NESTURBATOR_ERR_STATE_CARTRIDGE`), because the loaded cartridge's resolved
region is part of state identity. A game that now runs PAL under Auto therefore
cannot load a state saved when it ran NTSC.

To recover such a state, back up your states before updating. Set Region to
NTSC (or run the runner with `--region ntsc`), load the state, and save in-game
where the game supports battery saves. Then set Region back to Auto. Auto-save
can overwrite a state, so disable it or copy the state aside first. Battery
saves are unaffected: they carry no region and move between settings unchanged.

### Status codes

Every call returns one of these. An error changes no state.

| Value | Status | Meaning |
|---|---|---|
| 0 | `NESTURBATOR_OK` | The call succeeded. |
| 1 | `NESTURBATOR_ERR_ARGUMENT` | A required pointer is NULL, or an argument is out of range. |
| 2 | `NESTURBATOR_ERR_STRUCT_SIZE` | A struct's size field is 0, too small, or larger with a non-zero tail. |
| 3 | `NESTURBATOR_ERR_ABI` | The config's abi field differs from `NESTURBATOR_ABI_VERSION`. |
| 4 | `NESTURBATOR_ERR_NO_MEMORY` | The allocator returned NULL. |
| 5 | `NESTURBATOR_ERR_BUFFER_TOO_SMALL` | A caller-owned buffer is too small for the output. |
| 6 | `NESTURBATOR_STOP_JAM` | The cartridge executed a JAM opcode; the instance is latched. |
| 7 | `NESTURBATOR_ERR_CARTRIDGE` | Cartridge bytes are malformed or outside a supported board. |
| 8 | `NESTURBATOR_ERR_STATE_FORMAT` | The magic is wrong or the format version is not the library's. |
| 9 | `NESTURBATOR_ERR_STATE_CARTRIDGE` | No cartridge is loaded, or the state belongs to another game, board or region. |
| 10 | `NESTURBATOR_ERR_STATE_SIZE` | The length is wrong, including any truncation. |
| 11 | `NESTURBATOR_ERR_STATE_CHECKSUM` | The state's CRC-32 does not match: the bytes were damaged. |
| 12 | `NESTURBATOR_ERR_STATE_INVALID` | The CRC-32 matches but a field is out of range or a reserved byte is set. |

## Downloads and archives

Each release has three zip archives per platform, named
`nesturbator-VERSION-COMPONENT-OS-ARCH.zip`, where OS is `linux`, `macos` or
`windows` and ARCH is `x64` or `arm64`. Files sit at the zip root, with no
enclosing directory:

| Archive | Contents |
|---|---|
| `nesturbator-VERSION-libretro-OS-ARCH.zip` | `cores/nesturbator_libretro.{so,dylib,dll}`, `info/nesturbator_libretro.info`, `LICENSE`, `THIRD-PARTY-NOTICES.md` |
| `nesturbator-VERSION-runner-OS-ARCH.zip` | `bin/nesturbator-run` (`.exe` on Windows), `LICENSE` |
| `nesturbator-VERSION-library-OS-ARCH.zip` | `include/nesturbator.h`, the static library and package files under `lib/`, `LICENSE` |

Unzip the libretro archive into RetroArch's directory to put the core in
`cores` and its information file in `info`.

`cmake --workflow --preset ci` ends by writing the three archives for the
build machine to `build/ci/packages/`. This checks their names and contents:

```sh
cmake -DDIR=build/ci -P tests/cmake/check_archives.cmake
```

The checker rejects semicolons, ASCII control characters and duplicate ZIP
member names, and allows only component directories, before comparing file
entries with the exact contents above. Each required file pattern must match
exactly once, and the listed names must agree with the raw ZIP names so that
Unicode path aliases cannot substitute allowed names. It also checks packaged
libretro metadata against the source file and the documented support clause.

## Releases

Release tooling changes only the numbers in the public header's three version
macros. A narrow `clang-format off/on` region keeps their inline release-please
markers stable when a number gains a digit, such as patch 9 becoming 10.
`release.version_format` checks the guard, markers and numeric-only mutations
in CI; `hygiene.release_version_format` also checks the full mutated headers
with clang-format 18. Formatting resumes before the ABI macro.

Merging a behaviour-changing pull request publishes a GitHub release.
release-please reads the Conventional Commit titles on `main`, opens a release
pull request that sets the version and the changelog, and merges it once CI
passes. The version comes from the Conventional Commit titles alone: before
1.0 a `feat:` raises the patch number, and `release.no_release_as` keeps a
one-time `release-as` pin from staying behind in
`release-please-config.json`. `.github/workflows/release.yml` then runs the full CI on that exact
commit and publishes the release with 18 archives (library, runner and
libretro for six platforms), `SHA256SUMS`, and the release-bound NTSC provider
receipt asset. The checksums carry build-provenance attestations for every
archive; the receipt asset receives its own attestation. The immutable release
contains 20 assets. To check a download:

On a generated release merge, the ordinary direct CI jobs skip to avoid
repeating Release's validation. The reusable Release CI still creates the
build and hash artifacts, and `publish` remains dependent on successful CI and
the exact archive and attestation checks. The offline release-push policy tests
check this configuration but do not establish a hosted release result.

```sh
gh attestation verify FILE --repo szTheory/nesturbator
```

The `release.nonbehavioral_policy` check requires the `needs:` and `if:` lines
of the publish and ci jobs to equal fixed strings, so an added condition such
as `|| always()` fails the suite.

Before publishing, the workflow requires exactly the 18 expected archive
names, verifies each archive this way, and confirms that a copy with one byte
changed fails. Pull-request rules are in [CONTRIBUTING.md](CONTRIBUTING.md);
security reports go through [SECURITY.md](SECURITY.md).

## The colour table

`src/palette_ntsc.c` maps each native pixel value to calibrated sRGB in
XRGB8888. The existing offline `tools/palgen` host tool decodes the NTSC signal
levels, phases and emphasis rules from the cited NESdev Wiki revisions, applies
the 2.4 transfer curve and 525-line BT.601 primaries, converts linear RGB to
sRGB/D65, clips out-of-gamut channels and rounds to 8 bits. The BT.601
chromaticities and transfer curve are from the [ICC BT.601 registry](https://registry.color.org/rgb-registry/bt601);
the sRGB primaries and transfer curve follow the [W3C sRGB specification](https://www.w3.org/Graphics/Color/srgb).
`nesturbator_get_palette` selects this table for NTSC and when no game is
loaded. A loaded PAL game uses the published **NESdev 2C07 wiki palette
model**. Its pally v0.24.1 recipe uses phase-7 colorburst, line-alternating V
and delay-line comb decoding. The raw PPUMASK emphasis bits 5, 6 and 7 select
green, red and blue in PAL. Both display tables use the same native pixel
indices. Native frame hashes stay independent of display conversion. The
PAL values represent the named software model. [Published 2C07 model](https://www.nesdev.org/wiki/File%3A2C07_wiki.pal),
[PAL decoding](https://www.nesdev.org/wiki/PAL_video),
[emphasis mapping](https://www.nesdev.org/wiki/Colour_emphasis).

Regenerate the modeled NTSC table with the offline tool:

```sh
build/ci/tools/palgen/palgen src/palette_ntsc.c
```

The `ci` build puts the library at `build/ci/libnesturbator.a` and the runner
at `build/ci/runner/nesturbator-run`. The public header is
`include/nesturbator.h`.

## The runner

`nesturbator-run` runs the core without a window and accepts mapper 0, 1, 2, 3, 4, 5, 7, 11, 23, 33, 37, 47,
66, 69, 71, 79, 87, 118 or 119 images, or the bounded mapper 9/submapper 0 profile, with `--rom FILE`; mapper 5 admits
submapper 0 only.
The loader validates the entire image before allocating
cartridge state. It rejects unsupported mapper, console, region, RAM and ROM
geometries, truncation, trailing bytes, and images larger than 64 MiB; the
runner prints a diagnostic on stderr and exits 1 for rejected content. Every
refusal line begins `nesturbator-run: cause=<token> `, where the token is a
stable, lowercase name for the loader check that refused the image, followed by
the sentence a player should read:

| Token | Sentence |
|---|---|
| `header` | not an iNES image: the file is shorter than 16 bytes, above 64 MiB, or lacks the NES magic |
| `flags7` | unrecognised header format in flags 7 |
| `four-screen` | four-screen cartridges are not supported |
| `mapper-range` | mapper N is not supported; supported mappers are 0, 1, 2, 3, 4, 5, 7, 9, 11, 23, 33, 37, 47, 66, 69, 71, 79, 87, 118 and 119 |
| `nes2-reserved` | NES 2.0 header reserved bytes are not zero |
| `nes2-timing-strict` | the strict loader requires NES 2.0 timing byte 12 to be zero |
| `dendy` | Dendy timing is not supported |
| `region-conflict` | region conflict: the header declares NTSC, the region preference is PAL (or the reverse) |
| `size-field` | the NES 2.0 size fields are out of range |
| `chr-ram-shape` | the NES 2.0 CHR RAM field is not supported |
| `ines1-dirty` | iNES 1 header sets console type or reserved bytes |
| `fc-gmk-header`, `fc-gmk-mapper` | the FC-GMK board's own sentence, described below |
| `trainer` | mapper N trainer is not supported |
| `profile-mapper` | mapper N is not supported; supported mappers are 0, 1, 2, 3, 4, 5, 7, 9, 11, 23, 33, 37, 47, 66, 69, 71, 79, 87, 118 and 119 |
| `profile-submapper` | mapper N submapper S is not supported, or MMC6 (mapper 4, submapper 1) is not supported |
| `profile-chr-ram` | mapper N CHR RAM is not supported, or mapper N needs CHR RAM |
| `profile-chr-size` | mapper N CHR size S is not supported |
| `profile-prg-size` | mapper N PRG size S is not supported |
| `profile-ram` | mapper N cartridge RAM shape is not supported |
| `profile-battery` | mapper N battery-backed RAM is not supported |
| `pal-board` | mapper N is not supported with PAL timing, or mapper N submapper S is not supported with PAL timing |
| `file-length` | file length does not match the header sizes |
| `mapper-unsupported` | defensive; no current image reaches it |

One mapper 69 shape is refused on the default board at NTSC: 256 KiB of PRG, 128 KiB of CHR
and no battery, the cartridge whose sound needs FC-GMK. The `mapper-range` line then reads
`this mapper 69 layout needs FC-GMK for its sound at NTSC (--board fc-gmk); a European release plays with Region set to PAL (--region pal)`
on the runner, and the libretro adapter names the **Cartridge board** and **Region preference**
options instead. A NES 2.0 header that also declares PRG RAM for that shape fits neither board
at NTSC, because the FC-GMK board has no cartridge RAM. Both boards then give one reason:
`this mapper 69 header declares PRG RAM, which the FC-GMK board lacks, so no --board or --region choice loads it at NTSC; correct the header`
(the libretro adapter names the **Cartridge board** and **Region** options and asks for a
reload). The generic
fallback sentence is a defensive default that no reachable refusal produces; every loader check
has a named token and its own sentence. With `--board fc-gmk` a refused cartridge gets the
[FC-GMK profile](#sunsoft-5b-fc-gmk) line, whichever check refused it, except for that
declared-RAM case and a refused NES 2.0 header (`fc-gmk-header`), whose line says which header
bytes and timing FC-GMK needs, so that the two boards do not only point at each other. A load that fails for a
reason other than the cartridge prints `nesturbator-run: cannot load cartridge (status N)`.

The sweep recognises a refusal by this token, so a title refused by a new check cannot silently
read as an old one, while its reason column and report keep the sentence.

```sh
nesturbator-run --frames N [--rom FILE] [--board fc-gmk] [--region auto|ntsc|pal] [--info]
                [--hash-frame N]... [--press BUTTON@FRAME]... [--hash-audio]
                [--dump-frame N:FILE]...
                [--save-dir DIR [--save-interval N]]
                [--state-at-frame N:FILE]... [--hash-state N]... [--load-state FILE]
                [--audio-window FIRST:LAST] [--raise-after N[:SIG[:K]]]
nesturbator-run --version
```

- `--frames N` runs N frames (N is 1 or more). One of `--frames`, `--movie` or `--bench` is
  required; without one the runner prints its usage and exits 2.
- `--bench N` runs frames 1 to N (N from 1 to 1000000) with `--rom`, times each frame, and prints
  frame-time statistics to stderr. Standard output and every hash are exactly as with
  `--frames N` (each hash line is flushed as it is printed), so `--hash-frame K` (1 to N) and `--hash-audio` work the same, and a test shows
  the output is byte-identical. Only the `nesturbator_run_frame` call sits between the two clock
  readings (a monotonic clock: `CLOCK_MONOTONIC`, or `QueryPerformanceCounter` on Windows), so the
  timer's own overhead is included in each sample. There is no warm-up: the first frames show in
  `max`. `--bench` cannot be combined with `--frames` or `--movie` and needs `--rom`; any other
  misuse (0, above 1000000, given twice) exits 2. It also refuses `--accuracycoin-page`,
  `--raise-after`, `--dump-frame`, `--state-at-frame`, `--hash-state`, `--save-dir`,
  `--save-interval`, `--load-state` and `--audio-window`, each with exit 2 and its own message, because file I/O and
  loaded starts would pollute the timing. Example stderr:

  ```
  nesturbator-run: bench frames=600 time_ms=701.367 fps=855.47
  nesturbator-run: bench frame_us p50=1163.000 p90=1235.000 p99=1339.000 p99.9=1616.000 max=1616.000
  ```

  Every value is a measured frame time in microseconds, truncated from nanoseconds, by the
  nearest-rank method with no interpolation; p99.9 equals max below 1000 frames, and `fps` is
  frames over the summed frame time. A signal stop prints the statistics over the frames
  finished, then the stop line; a stop before the first frame prints only
  `nesturbator-run: bench frames=0`. Wall time is never gated in CI: the tests check the shape of
  these lines, never a number.
- `--bench-state` needs `--bench`. After every timed frame it saves the state and loads it back,
  timing the save and the load separately from the frame, so `frame_us` stays comparable. It adds
  the `save_us` and `load_us` lines after `frame_us`. A save or load failure exits 1. Standard
  output is unchanged.
- `--audio-window FIRST:LAST` says whether a stretch of sound is silent. Frames are counted from
  1 and both ends are included. After the run it adds one line, after the `--hash-audio` lines
  when both are given: `audio frames FIRST-LAST silent` or `audio frames FIRST-LAST non-silent`.
  Silent means every sample in the window is equal. The output filters decay after a sound
  stops, so a window just after a sound can read non-silent. Without the option, output is
  unchanged. LAST may not exceed the frame count (or the movie's), with `--load-state` FIRST
  must come after the state's frame, and the option cannot be combined with `--bench` or an
  AccuracyCoin mode; each of these exits 2.
- `--raise-after N[:SIG[:K]]` is a test aid: after frame N the runner signals its own
  process K times (K defaults to 1) with SIG, so a stop lands at a known frame. SIG is `int`
  or `term` on POSIX (default `term`) and `int` or `break` on Windows (default `break`). It
  cannot be combined with `--accuracycoin-page`.
- `--movie FILE` replays a validated two-port movie (see above) instead of running `--frames N`,
  and prints a SHA-256 line for every frame.
- `--press` holds a button on player 1 for one frame. Its argument is BUTTON@FRAME, where FRAME
  is 1 or more and the option may be repeated; BUTTON is `Up`, `Down`, `Left`, `Right`, `Select`,
  `Start`, `B` or `A`, the libretro descriptors on player 1, in any case. A press sequence is
  exactly the scripted input a movie carries, so a script can tap Start once a game has booted
  instead of writing a movie. It cannot be combined with `--movie`, `--bench` or an AccuracyCoin
  mode; its frame may not exceed `--frames` and must come after a loaded state's frame; each of
  these exits 2. Without the option the runner submits no input and its output is unchanged.
- `--help` prints the usage and the exit statuses to stdout and exits 0.
- `--accuracycoin-page N` runs a strict AccuracyCoin page (2, 14 or 17) for
  1800 frames and compares its RAM results to the scoreboard. It needs `--rom`
  and `--scoreboard` and installs no stop handlers.
- `--scoreboard FILE` names the scoreboard that `--accuracycoin-page` compares against; it is
  an error without `--accuracycoin-page`.
- `--accuracycoin-inventory` prints the complete verified old or new pinned
  directory as TSV. It needs `--rom` and no other run mode.
- `--accuracycoin-observe PAGE` runs one selected page from a cold boot within
  `--frames N`, writing checked bounded evidence under `--accuracycoin-output DIR`.
  A real guest timeout, a guest JAM in the execution stage or a known
  failing/skipped result can still produce a trustworthy observation with exit 0
  (a JAM in an earlier stage writes no report and exits 1); bad inventory, missing output or a
  result code outside the pinned protocol exits 1. This mode installs no stop
  handlers and cannot be combined with scoreboards, movies, saves, state files,
  hashes or frame dumps.
- `--accuracycoin-output DIR` names the existing directory for observation
  evidence (`report.tsv`, `raw.tsv`, `diagnostics.tsv`, and `metadata.txt`); it
  is an error without `--accuracycoin-observe`.
- `--accuracycoin-collect DIR` validates launcher outcomes and all 22 page
  outputs, then emits campaign inventory, attempts, raw observations, final
  classifications, a count summary and provenance metadata. It needs `--rom`
  and cannot be combined with another run mode.
- `--accuracycoin-boot-cap N` sets the positive cold-boot guest-frame bound for
  `--accuracycoin-observe`. The CMake campaign value is in
  `tests/accuracy/budgets.txt`.
- `--accuracycoin-navigation-cap N` sets the positive guest-frame bound for each
  page-navigation step in `--accuracycoin-observe`. The CMake campaign value is
  in `tests/accuracy/budgets.txt`.
- `--accuracycoin-execution-cap N` sets the positive post-release guest-frame
  bound for `--accuracycoin-observe`. The CMake campaign value is in
  `tests/accuracy/budgets.txt`.
- `--version` prints one line to stdout, `nesturbator-run X.Y.Z`, formatted at
  run time from `nesturbator_get_version`, and exits 0. It needs no other
  option and nothing else is printed. It is handled where the option loop
  reaches it, so options before it are still checked:
  `nesturbator-run --version --bogus` prints the version, while
  `nesturbator-run --bogus --version` is a usage error with exit 2. It prints
  no ABI or behaviour revision.
- `--board fc-gmk` explicitly selects the NTSC Sunsoft 5B profile and requires
  `--rom`. It is unavailable in AccuracyCoin modes.
- `--region auto|ntsc|pal` sets the preference when a ROM loads. An explicit
  `ntsc` or `pal` always wins. Auto reads a single-region NES 2.0 declaration,
  then the content's base name, then NTSC; see
  [How the region is chosen](#how-the-region-is-chosen) for the base-name
  tokens, the FC-GMK exception and the fallback. Conflicting preferences and
  Dendy are refused. The libretro **Region preference** core option follows the
  same rules and applies on the next content load.
- `--info` prints the resolved region, exact frame and PCM rates, the
  choice's source, the loaded mapper and its declared submapper once on stdout
  before frame, state or hash output, for example
  `info region=pal fps=322445/6448 sample_rate=48000/1 source=name mapper=5 submapper=0`.
  The source is `source=option`, `source=header`, `source=name` or
  `source=default`; the mapper is its decimal id, or `mapper=none` with no
  cartridge; the submapper is the NES 2.0 declared value, `0` for a legacy
  iNES 1 header or with no cartridge. It works with frame, movie and benchmark
  runs. AccuracyCoin modes reject it.
- `--rom FILE` loads a bounded iNES 1.0 or NES 2.0 image. Accepted
  geometry is 8 KiB CHR ROM or declared 8 KiB CHR RAM with 16 or 32 KiB PRG
  for mapper 0 (NROM), or PRG in 16 KiB banks up to 4 MiB for mapper 2
  (UxROM, submappers 0 to 2), or 16 or 32 KiB PRG with 8, 16 or 32 KiB CHR ROM
  for mapper 3 (CNROM, submappers 0 to 2), or 32 to 256 KiB PRG in 32 KiB banks
  with 8 KiB declared CHR RAM for mapper 7 (AxROM, submappers 0 to 2), or the
  mapper 1, mapper 4, mapper 5 and mapper 9 shapes below; mapper 9 accepts
  iNES 1 or NES 2.0 submapper 0, exactly 128 KiB PRG and CHR ROM, and no trainer
  or RAM; mapper 5 accepts submapper 0 only, CHR ROM, PRG a nonzero multiple of
  8 KiB up to 2 MiB, CHR a nonzero multiple of 1 KiB up to 1 MiB, and PRG RAM
  none or 8 KiB. Optional trainers for other boards are included in the validated
  file length. UxROM writes to `$8000-$FFFF` select the bank at `$8000`; the
  last bank stays at `$C000`. Submappers 0 and 2 AND the written value with
  the ROM byte under the write (submapper 0 is the project default), and
  submapper 1 takes it raw. CNROM writes to `$8000-$FFFF` select the 8 KiB
  CHR bank with the same bus-conflict rule (submappers 0 and 2 AND, submapper
  1 raw); writes to CHR ROM are ignored. AxROM writes to `$8000-$FFFF` select the
  32 KiB PRG bank (bits 0 to 2) and the single-screen nametable page (bit 4);
  the header mirroring bit is ignored, the reset vector comes from bank 0 at power-on (a soft reset
  keeps the bank register, so it then comes from the selected bank), and
  only submapper 2 ANDs the value with the ROM byte under the write (submapper
  0 has no bus conflict).
- Mapper 1 (MMC1) is accepted with submapper 0, or submapper 5 with 32 KiB
  PRG. PRG is a power of two from 32 to 512 KiB, and 512 KiB only with 8 KiB
  CHR. CHR is 8 to 128 KiB of ROM or 8 KiB of RAM. PRG RAM is 0, 8, 16 or 32
  KiB in total (work plus battery), and more than 8 KiB only with 8 KiB CHR.
  The battery bit must be set exactly when battery RAM is declared. CHR NVRAM,
  other submappers, mapper 155 and a 24 KiB or 64 KiB total are refused.
  Mappers 0, 2, 3, 7, 9, 11, 33, 37, 47, 66, 71, 79, 87 and 119 refuse the
  battery bit and every RAM size.
  The board is the MMC1B chip: five writes to `$8000-$FFFF` fill the serial
  port, and a write on the CPU cycle right after another write is ignored
  unless its bit 7 is set, which always resets the port (this is what makes
  `INC $8000` shift one bit, not two). PRG RAM is enabled at power-on and bit 4
  of the PRG register disables it. The SNROM, SOROM, SUROM and SXROM variants
  follow from the header sizes (hardware: NESdev Wiki "MMC1" and "SxROM").
  `nesturbator_reset` keeps the MMC1 registers and the battery RAM, because
  the cartridge sees no reset line.
Supported latch boards: mappers 11, 66, 79 and 87, with fixed header mirroring, no cartridge RAM, and PAL timing.

For mapper 11 (Color Dreams), writes to `$8000-$FFFF` select 32 KiB PRG
from bits 1-0 and 8 KiB CHR from bits 7-4. Bits 3-2 are ignored. The
bus ANDs the write with ROM for submapper 2. Submappers 0 and 1 accept
the write unchanged. The profile supports 32 to 128 KiB PRG and 8 to
128 KiB CHR ROM. Source: [NESdev Color Dreams](https://www.nesdev.org/wiki/Color_Dreams).

For mapper 66 (GxROM), writes to `$8000-$FFFF` select the 32 KiB PRG bank
from bits 5-4 and the 8 KiB CHR bank from bits 1-0. Bits 7-6 and 3-2 are
ignored. The bus ANDs the value with the ROM byte at the write address.
This profile accepts exactly 32, 64 or 128 KiB of PRG and 8 to 32 KiB of
CHR ROM in 8 KiB banks, submapper zero and no RAM or battery. Both NTSC
and PAL timing are admitted. Source: [NESdev GxROM](https://www.nesdev.org/wiki/GxROM).

For mapper 79 (NINA-003-006), writes latch only in the sixteen odd pages
`$4100-$41FF` through `$5F00-$5FFF` (A15-A13 = 010 and A8 = 1). Bit 3
selects 32 KiB PRG and bits 2-0 select 8 KiB CHR. The profile supports
32 or 64 KiB PRG and 8 to 64 KiB CHR ROM, submapper 0, without bus
conflicts. Source: [NESdev NINA-003-006](https://www.nesdev.org/wiki/NINA-003-006).

For mapper 87 (J87), writes to `$6000-$7FFF` select 8 KiB CHR with
the low two bits reversed. Reads in this window return open bus. A
16 KiB PRG ROM mirrors in both CPU halves, and a 32 KiB PRG ROM maps
one half each. This profile supports 16 or 32 KiB CHR ROM, submapper 0,
without bus conflicts. It refuses a trainer because the trainer address
is in the latch window. Source: [NESdev J87](https://www.nesdev.org/wiki/INES_Mapper_087).

For mapper 71 (Camerica and Codemasters), a write to `$C000-$FFFF` selects the
16 KiB PRG bank at `$8000` from its low four bits, and the last bank stays at
`$C000`. There are no bus conflicts. This profile is iNES 1 or NES 2.0
submapper 0 or 1, a power-of-two 32 to 256 KiB of PRG, 8 KiB of CHR RAM, and no
trainer, RAM or battery, at NTSC or PAL. Mirroring depends on the header:

- NES 2.0 submapper 0 keeps the header mirroring.
- NES 2.0 submapper 1 (the Fire Hawk board) starts on one-screen page 0, and
  bit 4 of a write to `$8000-$9FFF` picks the page. A save state that puts it
  back on header mirroring is refused as invalid.
- An iNES 1 header cannot name the board. It keeps the header mirroring until a
  write to `$9000-$9FFF`, then follows bit 4 of writes in that range. This is a
  heuristic for Fire Hawk, not hardware behaviour.

The power-on bank and page are zero, an owned choice, and a soft reset keeps
them. Source: [NESdev mapper 71](https://www.nesdev.org/wiki/INES_Mapper_071).

Mapper 37 is the European multicart of Super Mario Bros., Tetris and Nintendo
World Cup. It is an MMC3 with no PRG RAM and a three-bit block register at
`$6000-$7FFF` in its place:

| Value | PRG ROM block | CHR ROM half |
| --- | --- | --- |
| 0, 1, 2 | `$00000-$0FFFF` (64 KiB) | first 128 KiB |
| 3 | `$10000-$1FFFF` (64 KiB) | first 128 KiB |
| 4, 5, 6 | `$20000-$3FFFF` (128 KiB) | second 128 KiB |
| 7 | `$30000-$3FFFF` (64 KiB) | second 128 KiB |

Every MMC3 bank number, the two fixed banks included, stays inside the block.
The MMC3 takes a write to the register for a RAM write, so it lands only while
`$A001` leaves PRG RAM enabled and unprotected, for iNES 1 images too; reads
there are open bus. Reset returns the register to 0. Its power-on value is zero
and it is writable before the first `$A001` write, both owned choices. This
profile is iNES 1 or NES 2.0 submapper 0 with exactly 256 KiB of PRG and 256 KiB
of CHR ROM and no RAM, battery or trainer, at NTSC or PAL. Source: [NESdev
mapper 37](https://www.nesdev.org/wiki/INES_Mapper_037).

Mapper 47 is the multicart of Super Spike V'Ball and Nintendo World Cup. It is
the same kind of board with one register bit: 0 selects the first 128 KiB of PRG
and of CHR ROM and 1 the second, fixed banks included. The write rule, open-bus
reads, power-on zero and image shape are mapper 37's. Reset returns it to block
0. The NESdev page does not say what reset does, so this is an owned choice that
brings the menu back. Mapper 47 runs at NTSC only; no European release is known.
Source: [NESdev mapper 47](https://www.nesdev.org/wiki/INES_Mapper_047).

For mapper 118 (TxSROM), the board is the MMC3 with the nametables wired to the
CHR bank registers: bit 7 of the register that covers a slot picks its CIRAM
page. With the CHR mode bit (`$8000` bit 7) clear, R0 sets `$2000` and `$2400`
and R1 sets `$2800` and `$2C00`; with it set, R2 to R5 set `$2000`, `$2400`,
`$2800` and `$2C00`. A write to `$A000` changes nothing. Through `$2007`,
`$3000-$3EFF` uses the `$2000-$2EFF` pages; on the board PPU A12 is 1 there, so
the `$1000` registers would pick the page, and this is not modelled. PRG
banking, CHR banking, the scanline IRQ and PRG RAM are mapper 4's, including the
`$A001` rule for iNES 1 images below. This profile is iNES 1 or NES 2.0 submapper 0, a
power-of-two 32 to 512 KiB of PRG, a power-of-two 8 to 128 KiB of CHR ROM and
mapper 4's RAM and battery shapes, at NTSC or PAL. CHR RAM, a trainer, more
than 128 KiB of CHR ROM and another submapper are refused. Source: [NESdev
mapper 118](https://www.nesdev.org/wiki/INES_Mapper_118).

Mapper 119 (TQROM) is the MMC3 with 8 KiB of CHR RAM beside its CHR ROM. Bit 6
of a CHR bank value selects the chip. With the bit clear, the low six bits pick a
1 KiB page of CHR ROM, which is read only; with it set, the low three bits pick a
page of CHR RAM, which is writable. A 2 KiB register covers two consecutive pages
of one chip. CHR RAM starts zeroed, is kept through `nesturbator_reset` and is
part of a saved state; it is not battery saved and not part of the ROM CRC. PRG
banking, mirroring through `$A000` and the scanline IRQ are mapper 4's. This
profile is iNES 1 or NES 2.0 submapper 0, a power-of-two 32 to 512 KiB of PRG
and a power-of-two 8 to 64 KiB of CHR ROM, at NTSC or PAL. An iNES 1 image gets
the 8 KiB of CHR RAM, and a NES 2.0 image must declare exactly 8 KiB. PRG RAM, a
battery, a trainer, another CHR RAM size, more than 64 KiB of CHR ROM and
another submapper are refused. The two games made on this board use at most
128 KiB of PRG. Source: [NESdev mapper
119](https://www.nesdev.org/wiki/INES_Mapper_119).

Supported NTSC MMC2: mapper 9, iNES 1 or NES 2.0 submapper 0; exactly 128 KiB PRG and CHR ROM; no trainer, RAM or four-screen.

- Mapper 9 (MMC2) uses one switchable 8 KiB PRG bank and three fixed final banks, four 4 KiB CHR selectors, and switchable horizontal/vertical mirroring. PPU reads in the selected FD/FE trigger rows return the old-bank byte before updating that half's latch. The initial FE latch and header-derived mirroring are deterministic project policy. The adopted full-row latch behavior is supported by a secondary reference; it is not silicon validation or a broad mapper/title claim.

Supported NTSC MMC5: mapper 5, submapper 0, iNES 1 or NES 2.0; CHR ROM only; PRG RAM none or 8 KiB; no trainer or four-screen.

- Mapper 5 (MMC5) is accepted with submapper 0 only. PRG is a nonzero multiple of
  8 KiB up to 2 MiB and CHR ROM a nonzero multiple of 1 KiB up to 1 MiB; PRG RAM
  is none or exactly 8 KiB, and an iNES 1 image gets 8 KiB (battery-backed with
  flag 6 bit 1). CHR RAM, a trainer, an out-of-range size and a nonzero
  submapper are refused.

  MMC5 limits: the board implements all four PRG modes, all four CHR modes with 1 KiB pages and the 8x16 sprite/background split, the $5105 nametable map with CIRAM, ExRAM and fill, the $5C00-$5FFF ExRAM window, PRG RAM protect, the scanline IRQ with every documented clear condition and the split registers (stored but not acting); the multiplier is implemented but unexercised by the release trace. Extended attributes, a vertical split and expansion audio are out of scope. This is a bounded mapper-5 profile, not a broad MMC5 or title claim.

  The board also implements the fill tile and palette and its save-state block.
  The owner trace (two boot-to-play runs at their actual regions) does not
  exercise PRG modes 0 and 1, CHR modes 0-2, ExRAM modes 1-3, the protect
  registers or the multiplier; it touches `$5010` and `$5200` once each,
  outside the claimed scope, and the claim ladder records these as implemented
  but unexercised.
  Expansion audio `$5000-$5015`, `$5207-$520A` and `$5800-$5BFF` is outside the
  profile: audio writes are dropped and the other registers are not decoded.
  The board has no pin-92 strap; the PAL scanline-IRQ case proves the detector's timing independence on the owned fixture, not a PAL cartridge's hardware behavior.
  In Nesturbator v0.1.55, the European Castlevania III opening cutscene can stop with a CPU JAM on PAL. A single Start press at frame 300 reproduced the stop at frame 2,974, and a press at frame 299 stopped it at frame 2,973; presses at frames 298 and 301 to 303, and the normal start sequence, ran through frame 3,600. The stop happens when the vblank NMI arrives before the game's scanline-239 handler has left the PRG bank it switched in. Whether that happens depends on when Start is pressed and on the state at power-on, including where the PPU is relative to the CPU. Nesturbator starts both at zero. In patched test builds that started the PPU zero to fifteen dots ahead, eleven ran through frame 3,600 with the frame-300 press, and five, including zero, stopped; other power-on states can differ. MesenCE 2.2.1 starts the PPU about five dots further ahead and ran through frame 3,600 when Start reached the same game update. Neither result has been checked on a console.

Supported NTSC MMC3: mapper 4, submappers 0/4; MMC6=no; four-screen=no.

- Mapper 4 (MMC3) is accepted with submapper 0 (the Sharp revision, also used
  for every iNES 1 image) or submapper 4 (the NEC revision). PRG is a power of
  two from 16 to 512 KiB, CHR is a power of two from 8 to 256 KiB of ROM or
  8 KiB of RAM, and PRG RAM is none, 8 KiB of work RAM or 8 KiB of battery
  RAM (the battery bit must match). Refused: MMC6 (submapper 1), submappers
  2, 3, 5 and 6 to 15, four-screen images, CHR NVRAM, other RAM sizes, and
  mappers 206 and 249. Registers decode by `addr & $E001`: `$8000`
  selects a bank register, the PRG mode and the CHR inversion, `$8001`
  writes it, `$A000` picks the mirroring (bit 0 clear is vertical), and
  `$A001` enables (bit 7) and write-protects (bit 6) the RAM at
  `$6000-$7FFF`, which reads as open bus when disabled. At power-on the RAM
  is enabled and writable. For an iNES 1 mapper 4 image the 8 KiB PRG RAM at
  `$6000-$7FFF` stays enabled and writable and `$A001` bits 7 and 6 are
  ignored, while a NES 2.0 MMC3 image keeps the enable and write-protect
  gating. Banks wrap modulo the file size, so 16 KiB of PRG
  repeats. `nesturbator_reset` keeps the registers and the battery RAM
  (hardware: NESdev Wiki "MMC3").

Supported NTSC mapper 33: mapper 33, iNES 1 or NES 2.0 submapper 0; no IRQ, RAM, battery, CHR RAM or trainer; PAL refused.

- Mapper 33 (Taito TC0190) decodes only `$8000-$BFFF`, on A0-A1 with A2-A13 ignored (mask `$A003`);
  `$C000-$FFFF is not decoded`. It has two 6-bit PRG banks at `$8000` and `$A000`; `$C000` and
  `$E000` are fixed to the last two 8 KiB banks. Two 2 KiB CHR registers at `$0000` and `$0800`
  select the lower 4 KiB (each register is the 2 KiB bank number, mapped as `bank * 2` and
  `bank * 2 + 1`), and four 1 KiB registers at `$A000-$A003` cover `$1000-$1FFF`. Bit 6 of `$8000`
  selects mirroring (0 vertical, 1 horizontal). PRG is a nonzero multiple of 8 KiB up to 512 KiB,
  CHR ROM a nonzero multiple of 8 KiB up to 512 KiB (the two 2 KiB registers reach all 512 KiB, but
  the four 1 KiB registers reach only the first 256 KiB), submapper 0, no RAM, battery, CHR RAM or
  trainer, and PAL timing is refused. Mapper 33 limit: a mapper-48 dump headed 33 loads and runs
  with no IRQ, the wrong mirroring and its upper-bank register writes ignored, producing shaking or
  graphical quirks rather than a refusal, and no header field reveals it. Source: [NESdev iNES
  Mapper 033](https://www.nesdev.org/wiki/INES_Mapper_033).

Supported NTSC mapper 23: VRC2/VRC4 (mapper 23) submappers 0 to 3; legacy VRC2b and VRC4 banking with the VRC4 IRQ; PAL refused.

- Mapper 23 (VRC2/VRC4) selects its variant from the header submapper rather than a stored byte:
  submapper 0 is the combined/legacy path (A0/A1 registers at `$x000-$x003`, A2/A3 registers at
  `$x004/$x008/$x00C`), submappers 1 and 2 are VRC4 without the latch and with the RAM/swap
  register at `$9002`/`$9008`, and submapper 3 is VRC2 with the latch always and no RAM/swap
  register; submapper 4 and above are refused. PRG is two 5-bit banks (PRG up to 256 KiB) plus two
  fixed final banks, CHR is eight 9-bit 1 KiB registers (CHR up to 512 KiB), and mirroring is a
  2-bit field. The VRC4 IRQ counts in both scanline (prescaler 114/114/113) and cycle modes, and its
  registers follow the variant's select: A0/A1 for VRC4f, A2/A3 for VRC4e, and both maps on the
  legacy path. While the presumed VRC4 RAM enable is clear,
  `$6000-$6FFF` reads as `(value & $FE) | latch` and writes are dropped; while it is set, 2 KiB of
  PRG RAM maps over `$6000-$6FFF` and the latch is not substituted; `$7000-$7FFF` is always open
  bus. Power-on `$9002 = 0`, so a VRC2b title that never writes it still reads its latch. Mapper 23
  limits: `$9002` is the one behavioural collision between the variants, and a VRC2b
  vertical-mirroring write of `$01` to `$9002` also enables the presumed RAM (as Wai Wai World's
  `$FF` does); a legacy VRC2b image under the VRC4 presumption can have one-screen mirroring and
  PRG swap applied, which NESdev documents corrupting backgrounds and the ending. A broken VRC2b
  title is a host header-override/variant API follow-up in separate scope, not a heuristic.
  Source: [NESdev VRC2 and VRC4](https://www.nesdev.org/wiki/VRC2_and_VRC4).

- `--hash-frame N` prints a line after frame N has run. N must be between 1
  and the `--frames` value. The option can be repeated.
- `--hash-audio` prints one hash for all mixed-level transitions and one for
  all signed 16-bit PCM samples emitted by the requested run. It also works
  with `--movie` and AccuracyCoin page mode; a no-cartridge run hashes an empty
  transition stream and its silent PCM bytes.
- `--dump-frame N:FILE` writes frame N to FILE as a binary PPM (P6), 256x240,
  in the RGB of the colour table. N follows the `--hash-frame` rules, and the
  option can be repeated. The image is converted by `host/convert.c`, the same
  loop the libretro adapter uses, so both show the same colours.
- `--save-dir DIR` keeps the battery RAM of a mapper 1 cartridge in
  `DIR/<name>.sav`. It needs `--rom` and cannot be combined with
  `--accuracycoin-page`. `<name>` is the last component of the `--rom` path
  (split at `/` or `\` on every platform) without its last extension, so
  `roms/game.v1.nes` uses `DIR/game.v1.sav`. After the cartridge loads and
  before the first frame the runner reads that file into the battery RAM; with
  no file the RAM starts zeroed. When the run ends, including after a JAM, it
  writes the RAM back if the CPU wrote to it and the bytes changed. The write
  goes to `DIR/<name>.sav.tmp`, is synced (with `F_FULLFSYNC` on macOS), and is renamed over the save, so the
  save is the old one or the new one and never torn. A failed write removes its
  `.tmp`, prints `nesturbator-run: cannot save <path> (<reason>); the previous
  save is kept`, and the runner keeps the newest bytes in memory for the next
  attempt. A kill during a write can leave a stale `.tmp` (a regular file or a
  symlink, even a dangling one), which the next write clears without touching a
  link's target; a directory at that name is never removed. There is no directory
  sync, so a power cut just after the rename may still show the previous save. A run that writes
  the same bytes leaves the file and its modification time alone. A `.sav` is
  the RAM's raw bytes with no header, the same bytes as RetroArch's `.srm`. A
  cartridge without battery RAM reads and writes nothing, and without
  `--save-dir` no save file is read or written anywhere. A save
  failure, or a `DIR` that does not exist, exits 1. A `.sav` whose length is
  not the battery RAM's size (a 0-byte file included) is never padded,
  truncated or rewritten: the runner prints
  `<path> is <a> bytes; the cartridge's battery RAM is <b> bytes`, runs no
  frames and exits 4. The runner takes no lock: two runners on one directory,
  or two ROMs with the same name, share one save file, and the size check
  catches a clash of different sizes.
- `--save-interval N` (N of 1 or more, needs `--save-dir`) also writes a
  changed save after every Nth frame, counted from 1, so a runner stopped
  after a flush leaves the RAM as it was then. A failed interval write ends
  the run with exit 1, and the runner tries the write once more before it
  exits. With `--frames 3
  --save-interval 5` no interval write falls inside the run, and the write at
  exit still happens. `--save-interval 0`, a repeated or empty `--save-dir`,
  and `--save-dir` without `--rom` exit 2.

- `--state-at-frame N:FILE` (repeatable; N is 0 or more) writes the save state
  of the machine after frame N to FILE, split at the first colon. N of 0 is
  the state at power-on, or the loaded state itself when `--load-state` is
  given. The file is written through the same atomic replace as a `.sav`, so
  FILE holds the old file or one complete new one; the runner writes no other
  path and leaves no `.tmp` after a successful write. Running the same command
  twice replaces the file with identical bytes. Two runners writing one path
  at the same time are not supported. A write failure exits 1. The same N
  given twice exits 2.
- `--hash-state N` (repeatable; N is 0 or more) prints one line after frame N,
  and for the loaded frame before the first frame runs:
  `state <N> ticks <T> size <S> sha256 <64 lowercase hex digits>`. The hash is the SHA-256 of
  the bytes `nesturbator_save_state` writes, `S` is their length and `T` the
  emulated time after frame N (0 at power-on). Per frame the order is the
  `frame` line, then the `state` line, then the dump files. A run that saves at
  60 and a run that loads that state print the same `state 120` line. The same
  N given twice exits 2.
- `--load-state FILE` (once; a second one exits 2) resumes from a save state
  after the cartridge, and the battery save when `--save-dir` is given, are
  loaded. Frame numbers stay absolute from power-on: a state saved after frame
  K (read from the state's header) makes the run continue at frame K + 1 up to
  `--frames`, and `--hash-frame` and `--state-at-frame` use the same numbers,
  so a run that saves at 60 and a run that loads that state print the same
  line for frame 120. A rejected state exits 5 and prints one line,
  `nesturbator-run: cannot load state <path> (<word>)`, where the word is
  `another format version`, `wrong game`, `wrong length`, `damaged` or
  `invalid contents`, for `NESTURBATOR_ERR_STATE_FORMAT`, `_CARTRIDGE`, `_SIZE`,
  `_CHECKSUM` and `_INVALID`. A file that is missing, is a directory or cannot
  be read exits 1 with `nesturbator-run: cannot read state <path> (<reason>)`.
  With `--save-dir`, a state whose battery bytes differ from the loaded `.sav`
  counts as a change, so the write at exit puts the state's battery bytes in
  the `.sav`.

  After a load at frame K, `--frames N` is the last frame to run (an end frame,
  not a count of further frames), so the run computes frames K + 1 to N. The
  ranges are checked after the load and before any frame runs, and a breach
  exits 2 with a message that names K: `--frames` must be at least K;
  `--hash-frame` and `--dump-frame` need K < N <= `--frames`;
  `--state-at-frame` and `--hash-state` need K <= N <= `--frames`. Without a
  load K is 0. `--movie` cannot be combined with `--load-state` (exit 2), and
  any of `--state-at-frame`, `--load-state` and `--hash-state` without `--rom`,
  or with `--accuracycoin-page`, exits 2.

The save writer is tested under failure. `runner.save_replace` runs the shared
replace helper against a directory at the save path, a missing parent, a
regular file as a parent, an empty and a non-empty directory at `.tmp`, a stale
`.tmp`, and (Linux and macOS) a read-only directory and a symlink (also a dangling one) at `.tmp`;
each leaves the old save intact and no `.tmp` behind. `runner.save_fsize`
(Linux and macOS) repeats that under a file size limit.
`runner.save.dir_at_tmp` runs the runner itself with a directory at
`battery.sav.tmp` and expects exit 1, the `cannot save` message and the
directory left alone.

Exit status: see [Exit status](#exit-status).

Each hashed frame prints one line:

```
frame <N> ticks <ticks> sha256 <64 lowercase hex digits>
```

`ticks` counts emulated time in half master-clock periods, 714732 per NTSC
frame. The hash is SHA-256 over the 256x240 native pixels, each a 16-bit
value written low byte first, row by row from the top row. The same inputs
give the same hash on every platform. For the test card:

```
$ nesturbator-run --frames 1 --hash-frame 1
frame 1 ticks 714732 sha256 b49e9be44573a4de82d845179d4389a0a6e28e934bd9ab31516a40db2c0b0453
```

Audio hashes can be checked without an audio device:

```
$ nesturbator-run --frames 1 --hash-audio
audio transitions sha256 e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
audio pcm sha256 bfd6d535131a45e8a31340082147c4928edd44f2e05fe127081a1900b3cc0edc
```

The hash is always over the native pixels, never over a dumped image:

```
$ nesturbator-run --frames 1 --dump-frame 1:frame1.ppm --hash-frame 1
frame 1 ticks 714732 sha256 b49e9be44573a4de82d845179d4389a0a6e28e934bd9ab31516a40db2c0b0453
```

writes `frame1.ppm` (184335 bytes) and prints the same line as before.

Exit status: see [Exit status](#exit-status).

### Stopping the runner

On SIGTERM or SIGINT the runner finishes the current frame, writes the battery save and exits 0, or 1 if the save could not be written. It prints one stop line on standard error and adds nothing to standard output. The stop is seen between frames, also before the first frame when the request arrives while the cartridge loads; a load error keeps its own exit status. The save goes through the same temp-and-rename write as any other, so it is never torn. A second signal at any time, including during the flush, ends the runner at once. A signal the runner inherited as ignored stays ignored: a runner started as a shell background job (`cmd &` in a non-interactive shell) or under `nohup` does not stop on SIGINT or SIGTERM, so a launcher that needs the stop starts it with those signals at their default. The `runner.signal.*` and `runner.stop.*` tests need the same, and fail or run to their timeout when ctest itself is started with SIGINT or SIGTERM ignored. A launcher on Linux or macOS must keep reading the runner's standard output, or redirect it to a file, because a full pipe holds the runner in a write and delays the stop until the write returns.

On Linux and macOS the `runner.signal.*` tests send real SIGTERM and SIGINT from another process and require exit 0 within 2 s with the whole save and no temp file, and a second SIGTERM to end a runner that is blocked writing to a full pipe. They also show that a signal during loading leaves a load error's status in charge, and that a second SIGTERM ends a runner held inside its exit flush.

A stopped run exits 1 when something requested was not produced: a `--hash-frame`, `--hash-state`, `--state-at-frame` or `--dump-frame` beyond the last finished frame, an `--audio-window` ending beyond it, `--hash-audio`, a `--press` whose frame was not reached, or a movie that did not reach its end. The line after the stop line names the first such option on the command line, for example `nesturbator-run: not reached: --hash-frame 6`, and standard output gains nothing. A stopped run prints no audio hash, because it would cover a truncated run. A `--frames` count not reached is not a failure, so a launcher that runs open-ended (`--frames 4294967295 --save-dir DIR`, no hash or dump options) and stops it gets 0. A signal that arrives after the last frame changes nothing: the run is complete, exits 0 and prints its audio hash.

On Windows the runner handles Ctrl+C, Ctrl+Break and console close the same way. SIGTERM is not a Windows mechanism. A forced termination (TerminateProcess, taskkill /F, power loss) cannot be handled; the last committed .sav survives it. Logoff and shutdown are not handled. `--accuracycoin-page` installs no stop handlers. On Windows `runner.stop.win_handler` calls the console handler directly (Ctrl+C and Ctrl+Break handled once and declined after, logoff and shutdown declined, a close event held until the exit sequence is done or its cap passes), and `runner.stop.win_console` sends a real Ctrl+Break through the runner's own console and requires exit 0 with a whole save and no temp file.

A Windows launcher stops the runner with a console event, in one of two cases.

- The launcher shares the runner's console. It starts the runner with `CREATE_NEW_PROCESS_GROUP` (and without `CREATE_NEW_CONSOLE`, `DETACHED_PROCESS` or `CREATE_NO_WINDOW`) and calls `GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, pid)`, the runner's process id being its group id, so only the runner's group gets the event.
- The launcher has no console or a different one. It starts the runner with `CREATE_NEW_CONSOLE`, detaches from its own console (`FreeConsole`), attaches to the runner's (`AttachConsole` with the runner's process id), registers its own handler with `SetConsoleCtrlHandler`, and only then sends `GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, 0)`. Group 0 reaches every process on that console, the launcher included. A launcher that sends the event to group 0 first registers its own handler that returns TRUE for CTRL_BREAK_EVENT, after attaching and before sending, or the event ends the launcher too. Attaching resets the handler list, so the handler goes in after it.

Never send CTRL_C_EVENT to a process group. No event reaches a runner started with `DETACHED_PROCESS` or `CREATE_NO_WINDOW`. The launcher must read or discard the runner's standard output, because the runner flushes it before the save.

### Exit status

`nesturbator-run --help` prints the usage text and this table to standard output and
exits 0. A bad command line prints the same text to standard error and exits 2.

| Status | Meaning | When |
|---|---|---|
| 0 | done | The run finished, or `--version` or `--help` printed its text. |
| 1 | failure | A file cannot be read or written, a save fails, a stop whose save could not be written, a stopped run that missed a requested output, or a frame fails or hits a JAM. |
| 2 | usage error | The command line is wrong. |
| 4 | .sav size mismatch | The `.sav` file's length differs from the cartridge's battery RAM. |
| 5 | state rejected | `--load-state` refused the file. |

3 and 77 are reserved; the runner never returns them.

### Sunsoft FME-7 (mapper 69)

On the default board mapper 69 is the Sunsoft FME-7 without the 5B's sound. A
write to `$8000-$9FFF` selects a command and a write to `$A000-$BFFF` gives it a
value:

- Commands `$0` to `$7` pick the eight 1 KiB CHR ROM banks.
- Command `$8` controls `$6000-$7FFF`. With bit 6 clear it shows the PRG ROM
  bank in bits 0-5, read only. With bit 6 set it is the PRG RAM when bit 7
  enables it, and open bus when bit 7 is clear or there is no RAM.
- Commands `$9`, `$A` and `$B` pick the 8 KiB PRG banks at `$8000`, `$A000` and
  `$C000` with six bits; `$E000-$FFFF` is the last bank.
- Command `$C` picks vertical, horizontal, one-screen page 0 or one-screen
  page 1 mirroring.
- Command `$D` bit 7 makes a 16-bit counter count down once per CPU cycle, and
  bit 0 raises the IRQ when it wraps from `$0000` to `$FFFF`. Every write to
  `$D` acknowledges the IRQ. Commands `$E` and `$F` set the counter's low and
  high bytes.

Writes to `$C000-$FFFF`, the 5B's ports, do nothing. There are no bus conflicts,
`nesturbator_reset` keeps the registers, and every register powers on as zero,
an owned choice.

This profile is iNES 1 or NES 2.0 submapper 0, a power-of-two 32 to 512 KiB of
PRG and a power-of-two 8 to 256 KiB of CHR ROM, at NTSC or PAL. CHR RAM and a
trainer are refused. PRG RAM is none or 8 KiB, and battery RAM must be declared
with the battery bit; an iNES 1 image gets 8 KiB, battery-backed when flag 6
bit 1 is set.

At NTSC, an image with 256 KiB of PRG, 128 KiB of CHR ROM and no battery is
refused, because that cartridge's sound needs the
[FC-GMK board](#sunsoft-5b-fc-gmk). A European release of the same shape loads
at PAL, from its header, its name or a forced PAL. Forcing PAL is your override:
it also loads the Japanese Gimmick!, at PAL timing and without the 5B's sound.
Source: [NESdev Sunsoft FME-7](https://www.nesdev.org/wiki/Sunsoft_FME-7).

### Sunsoft 5B (FC-GMK)

Supported NTSC FC-GMK requires explicit selection, mapper 69, clean iNES 1
or NES 2 submapper 0, exactly 256 KiB PRG ROM and 128 KiB CHR ROM,
and no trainer, battery, cartridge RAM or four-screen storage.

Use `nesturbator_load_cartridge_board` with `NESTURBATOR_BOARD_FC_GMK` in C,
`--board fc-gmk` in the runner, or set the **Cartridge board** core option to
**FC-GMK** in RetroArch before loading content. The default loaders give mapper
69 the [FME-7 board](#sunsoft-fme-7-mapper-69) without this sound, and refuse
this shape at NTSC. For dual-region NES 2.0 images, also select NTSC explicitly.
A failed load preserves the current cartridge.

The **Cartridge board** option applies to every game loaded while it is set,
and frontends often remember it per core. Set it back to **Default** before
loading other games: with **FC-GMK** selected, any other cartridge is refused.
Every refused load gives its reason, as described under
[the libretro core](#the-libretro-core). With **FC-GMK** selected the reason
names this option (a refused mapper 69 load also names the profile limits and
the Region preference, and sends other mapper 69 games to **Default**), and with
**Default** the refused FC-GMK shape gets a hint to try **FC-GMK** or PAL. A
NES 2.0 header that declares PRG RAM on that shape is refused at NTSC with
either option, and the reason names the declared RAM. A successful load logs
nothing.

FC-GMK has three switchable 8 KiB PRG windows and a fixed final bank at
`$E000-$FFFF`. The `$6000-$7FFF` window supplies read-only PRG when ROM is
selected and open bus when absent RAM is selected. Eight 1 KiB CHR ROM banks
and four CIRAM arrangements are switchable. Native snapshots bind the board
and preserve mapper and PSG continuation.

The FC-GMK IRQ counter counts completed CPU clocks, including DMA, JAM and
reset. A JAM opcode is counted for its own cycles only: `nesturbator_run_frame`
then returns `NESTURBATOR_STOP_JAM` without further clocks, so the IRQ counter
and the 5B sound generator stay still until reset or until a state saved before the JAM is loaded. Writing command `$0D`
acknowledges the mapper IRQ without clearing an APU IRQ. The counter advances
before the write at a shared close edge, so a coincident acknowledge clears the wrap assertion before CPU sampling. Ordinary
acknowledgement is based on [FME-7 cartridge measurements](https://sourceforge.net/p/fceultra/bugs/690/).
The coincident-edge ordering and deterministic power-on defaults are emulator
model choices. Soft reset keeps the mapper registers and clocks the counter
through the seven reset cycles.

The three 5B audio channels combine tone, shared noise and a shared envelope.
The mapper commits the combined native and expansion level once per CPU clock
after any register write at that boundary. The integer mix uses the measured
relative level of a moderate 5B voice and applies a one-third gain to the
combined FC-GMK signal before filtering. This leaves filter headroom and
approximates the board's analog output. Its high-level compression and
coupling are unmeasured by this model. The PSG starts silent, with tone outputs
low and a nonzero noise seed, and keeps its phase across soft reset.

### Sweeping a game library

`scripts/sweep.cmake` runs every `.nes` file under a folder, each in its own runner process,
and counts how the titles behave. Each title runs with `--info`, so the report records the
effective region and where it came from, and with one scripted press so a game that waits for
Start is heard rather than reported silent. It needs CMake and a `nesturbator-run` that has
`--info`, `--press` and `--audio-window`, and whose `--info` line includes `mapper=`: one built
from this source, or a release that adds the mapper field. A runner without `mapper=` is rejected
before any title runs.

```sh
cmake -DRUNNER=build/ci/runner/nesturbator-run -DLIBRARY=/path/to/games -P scripts/sweep.cmake
```

The `-D` variables come before `-P`.

| Variable | Default | Meaning |
|---|---|---|
| `RUNNER` | required | The `nesturbator-run` program. |
| `LIBRARY` | required | The folder to search, with its subfolders, for files ending in `.nes` in any letter case. Names starting `._` (macOS metadata) are skipped. |
| `OUT` | `.local/sweep` in the repository | Where the results go. |
| `FRAMES` | 1800 | Frames to run for each title. |
| `WINDOW` | `61:FRAMES`, or `1:FRAMES` when `FRAMES` is under 61 | The frames `FIRST:LAST` whose audio decides silent or not, as for `--audio-window`. |
| `TIMEOUT` | 60 | Seconds allowed for each title. |
| `PRESS` | `Start@120` | A `button@frame` value passed to every title as `--press`; empty presses nothing. The frame must not exceed `FRAMES`. |

Each title has one of seven outcomes:

- `ran non-silent` and `ran silent`: all frames ran, and the audio window was not or was silent.
- `refused`: the cartridge was rejected. The report counts these by declared mapper and by a
  stable cause token, and the row keeps the sentence as readable detail.
- `jammed`: the CPU hit a JAM opcode.
- `timed out`: the run was still going after `TIMEOUT` seconds.
- `crashed`: the runner ended abnormally.
- `failed`: the runner could not read or run the title for a reason that is not a refusal.

Each title runs with `--info`. A title that loaded has a region, `pal` or `ntsc`, a source
that says why: `option` (an explicit choice), `header` (a NES 2.0 region declaration), `name`
(the file name), or `default` (NTSC), and a mapper number. A refused, timed-out or crashed title
may have no region or mapper, because the info line never reached the output.

A European-named title is counted `pal` with source `name` when the header does not declare a
region. When such a title cannot load at PAL and runs at NTSC instead, it is counted on the `pal
name fell back to ntsc` line; when it ran, its row carries the runner's notice that the name
selected PAL but the cartridge loads only at NTSC, while a title that fell back and then failed
names its first error line instead.

`OUT/report.txt` holds the settings, the seven outcome counts, the three region counts, the four
source counts, one `mapper <m>: <n>` line per loader mapper in numeric order (`none` first), one
`declared mapper <m>: <n>` line per mapper the images' own headers declare in the same order, an
`outcomes by mapper:` block that splits the seven outcomes by loader mapper, an
`outcomes by declared mapper:` block that does the same for the declared mapper, `pal by name` (a
PAL chosen from the file name), `ntsc by default`, `pal name fell back to ntsc`, then the
`refused by cause:` block: one `<count> <token>` line per cause, sorted by token. The token is the
stable key; the sentence in each row is readable detail and is never counted.

`OUT/titles.tsv` holds eight tab-separated columns for each title: the outcome, the region, the
source, the loader mapper, the declared mapper, the cause token, a reason and the path relative to
`LIBRARY` (a tab or line break inside a name is written as a space). A title that never loaded has
loader mapper `none`; a loaded title carries the mapper the runner reported on its `--info` line.
The declared mapper is read from the image's own 16-byte header, independently of the runner; a
file shorter than 16 bytes or without the NES magic declares `none`. A refused row carries the
cause token and, as its reason, the refusal sentence; the other rows leave the cause empty. The
reason is the refusal sentence, the fallback notice, or for a failed title the runner's first
error line, and empty otherwise.

A title that ran to completion (the runner exited 0) must have the mapper its own header declares equal the mapper the runner reported. A disagreement means
the runner and the image do not describe the same cartridge, so the sweep fails and names that
title; this is the one exception to titles never reaching the console. Titles otherwise appear
only in the output folder, so keep that folder private if the list of games is. An interrupted run
leaves `report.txt` empty and `titles.tsv` partial, and it leaves `OUT/sweep-work` behind: remove
that folder by hand before the next run.

The library is only read. An `OUT/report.txt` or `OUT/titles.tsv` already there is removed and
made again, so a link to a title is not written through. Battery saves go to a temporary folder
under `OUT/sweep-work`, and the script refuses an `OUT` that is `LIBRARY` or inside it. An empty result, with no `.nes` file
found, is an error.

Limits:

- Start is pressed once at frame 120 by default. Repeated Start can pause a game and report false
  silence, so the sweep presses once. A title that only makes a sound later in a menu can still be
  counted `ran silent`; `-DWINDOW=1:1800` includes the first second.
- Zipped files are not read.
- Outside Windows, `RUNNER`, `LIBRARY` and `OUT` may not contain a backslash. File names under
  `LIBRARY` may.
- Symbolic links to folders are not followed.
- Only the default board is used. Mapper 69 images run on it, except the one shape whose
  sound needs FC-GMK (256 KiB of PRG, 128 KiB of CHR ROM, no battery): it is counted as
  refused at NTSC, and a European-named one runs at PAL without the 5B's sound.
- Old-format (iNES 1) images run with NTSC timing.
- On Windows, a title whose name is outside the ANSI code page may be counted as failed.

## The libretro core

`libretro/` builds the core that libretro frontends such as RetroArch load.
The file is named `nesturbator_libretro` with no `lib` prefix:

| OS | File |
|---|---|
| macOS | `nesturbator_libretro.dylib` |
| Linux | `nesturbator_libretro.so` |
| Windows | `nesturbator_libretro.dll` |

The `ci` build puts it at `build/ci/libretro/`. It exports only the 25
`retro_*` functions of `libretro.h`.

With no content, the core shows the test card and sends silence: in RetroArch,
use "Start Core", or launch it with `-L` and no content path. The public core
returns mono signed 16-bit PCM. The libretro adapter duplicates each sample to
left and right at 48000 Hz, preferring one batch callback per frame and using
the single-sample callback only when no batch callback is registered. When both
callbacks are registered, only the batch callback receives audio.
`libretro.host` checks both callback paths against direct core PCM without an
audio device.

On each content load, the adapter reads **Cartridge board** and **Region
preference** independently. **Cartridge board** starts at **Default**. Choose
**FC-GMK** before loading an image for that board. A successful load replaces
the active game with a fresh instance. If a load fails, the active game and
its save RAM stay available. Unloading returns to the test card and clears the
save span. `libretro.host` checks these transitions through the loaded module.

RetroArch's Reset (`retro_reset`) runs `nesturbator_reset()`, the console's
soft reset, which keeps RAM and cartridge RAM; it does not unload or reload the
game. With no content it changes nothing. `libretro.host` compares the frames
after a reset with those of a direct-API instance given the same frames, reset
and frames.

The picture is reported with the shape it has on a television, using the pixel
aspect ratios on the [NESdev Overscan page](https://www.nesdev.org/wiki/Overscan):
128:105 (about 1.219) for NTSC and 9440000:6384411 (about 1.479) for PAL. The
frontend's own aspect setting can override it. The remap menu names the buttons
Up, Down, Left, Right, Select, Start, B and A for both ports.

When a load fails, the core logs one warning to the frontend log and sends the
same text to the frontend as one on-screen message. A refused cartridge reads
`nesturbator: cartridge refused:` followed by the reason the runner prints (the
mapper 69 and FC-GMK hints name the **Cartridge board** option instead of
`--board`). Other failures read `nesturbator: load failed:` followed by the
reason. A frontend without the extended message call gets the older message
call, and a frontend with neither still just sees the load fail. Whether the
message is drawn after a failed load is up to the frontend.

Game Genie 6- and 8-letter codes are accepted through the libretro cheat
callbacks, with up to 16 active codes and unsupported codes refused with a
warning.

The native frame call returns `NESTURBATOR_STOP_JAM` with its instance latched;
its output buffers are unspecified on that stop. In a loaded libretro session,
each `retro_run` still polls input and sends one video callback on JAM. It sends
the adapter's last fully converted XRGB frame when that frame belongs to the
running timeline, and black otherwise. The adapter sends no audio and does not
reset, unload or terminate the session. The cached frame is tagged with the
frame number that produced it and with a timeline identity taken from the saved
state's CRC. A successful state load does not drop it: run-ahead loads a state on
every tick, and the picture after a JAM stays frozen. It is shown while the
loaded state has the cached frame's number and is the state that frame produced
(or the jammed state reached from it); a state with another frame number, or a
state of a diverged timeline such as a rewind with different input, shows black
instead, never the other timeline's picture. Successful content load, reset and
unload drop it; a refused state load keeps it. One limit follows: when a
mispredicted run-ahead input (the real input differs from the speculative one)
leads the real timeline into a JAM on the first real frame after a load, the
frozen real frame was never kept and the adapter shows black. Keeping the
identity costs one state save per converted frame, inside the adapter. The cache
and its identity are not part of the native machine or serialized state.
`libretro.host` checks first and repeated JAM callbacks in both audio modes,
state restore and refusal, a diverged-timeline state, reset, recovery, and
unload/reload transitions; `libretro.runahead` checks run-ahead across a JAM
at every depth against an uninterrupted run.

`retro_get_memory_data` and `retro_get_memory_size` return the battery span
for `RETRO_MEMORY_SAVE_RAM`, the same span as
`nesturbator_get_memory(inst, NESTURBATOR_MEMORY_SAVE_RAM, ...)`; every other
id, no content and a cartridge without battery RAM give NULL and 0. The adapter
fetches the span at each successful `retro_load_game`, drops it at unload (NULL
and 0 afterwards) and does no file I/O: the host
writes the `.srm` and copies it back in after `retro_load_game` and before the
first frame. The `.srm` and the runner's `.sav` are the same raw bytes, so a
save moves between RetroArch and `nesturbator-run --save-dir` by renaming it.
`libretro.host` checks the span's size, that its address survives `retro_run`
and `retro_reset`, and that its bytes equal those of a direct-API instance run
for the same frames.

`retro_serialize_size`, `retro_serialize` and `retro_unserialize` use the
library's save state (`nesturbator_state_size`, `nesturbator_save_state`,
`nesturbator_load_state`). The size is 0 with no content and for the test card,
and otherwise the fixed size of the loaded board. Only a buffer of exactly that
size loads, and a refused load changes nothing: the next frame and the next
state equal those of a run that never made the call. The core sets no
serialization quirks, ignores the savestate context and the audio/video enable
flags, and keeps no state of its own for these calls, so the bytes are the same
whatever the frontend reports. `libretro.serialize` checks this through the
built module on five ROMs: the sizes, the exact write length, thirteen refused
buffers, a load straight after `retro_load_game` and after `retro_reset`,
every savestate context, and a load every frame on a battery ROM. A load
counts once in `nesturbator_save_generation` when it changes the battery bytes
and never when loading the same state again. `libretro.no_quirks` fails if
`libretro/libretro.c` names the quirks command or the context query.
`libretro/nesturbator_libretro.info` declares `savestate = "true"` with
`savestate_features = "deterministic"`, the highest of RetroArch's levels
(`basic`, `serialized` for rewind, `deterministic` for run-ahead). RetroArch
applies it only when the core sits in its `cores` directory beside the info
file. The level is backed by `libretro.serialize`, `libretro.runahead` and
`core.state_runahead`, and configuring the tests fails if the info file claims a
level whose tests are not registered. RetroArch uses the deterministic level for
run-ahead and netplay. Run-ahead is proven by the simulated host and the
RetroArch end-to-end run. The state format is fixed little-endian and
byte-identical on all six platforms. Netplay itself has no end-to-end test here.

`libretro.runahead` runs the built module as a run-ahead host: per displayed
frame it runs the real frame, saves, runs one to three frames ahead, shows the
last and loads the saved state, through the real `retro_*` entry points on seven
ROMs and the two synthetic stress programs. Two fixed-seed input scripts change
the buttons on every alignment of the cycle, including the frame right after a
load. The shown frames, the real frames' audio, the last speculative frame's
audio, the state bytes at every frame boundary and the final state must equal an
uninterrupted run, and a repeat mode that gives the speculative frames the
current input, as RetroArch does, must equal a two-instance library model. Four
broken hosts (no load, a stale load, input one frame late, speculative audio in
the real stream) run through the same comparison and each must differ.
The same host matrix also runs an owned NMI-sensitive NROM image at depths 1 to
3: the guest counter and event sequence, per-frame state, visible backdrop and
PCM are checked across speculative restore and successive rewind boundaries.
This is public frame-boundary evidence; the exact dot and edge cutpoints remain
the separate internal tests described in the NMI state section.
The registered `libretro.serialize` and `libretro.runahead` tests first copy each
special ROM into their build directory, then compare that actual supplied file's
SHA-256 with its exact row in `tests/roms/manifest.txt` before starting the host.
A mismatch, missing row or duplicate row fails before host launch. The host assigns
the battery and run-ahead roles only to the case-sensitive final filenames
`M1_P128K_C128K_S8K.nes` and `nesteroids.nes`; `/` separates path components on all
platforms, and `\` does so only on Windows. Parent directory text and similar
filenames select no role. This identity check belongs to the registered CMake tests;
a direct `libretro.host` call uses exact names but does not authenticate file bytes.
`libretro.fixture_roles` covers parent names, prefix/suffix lookalikes, case variants,
empty and null paths, trailing separators, paths with spaces and platform-specific
backslashes. `libretro.fixture_identity` checks valid copies of both special files,
corrupt copies that must fail before host launch, generic inputs under misleading
parents, and distinct missing-row, duplicate-row and missing-file errors. The marker
fixture retains its separate generator identity. The wrapper's argv probe recreates
its owned output directory on every run and checks paths with spaces, semicolons
and backslashes, so stale local capture files cannot satisfy it.
`core.state_runahead` checks RetroArch's second-instance mode as a library
property: one instance runs the real timeline, a second loads its state each
frame and runs ahead, and the shown frames equal a single instance that saves,
runs ahead and loads. Together with `libretro.serialize` they back the
deterministic claim.

`libretro/nesturbator_libretro.info` is the core information file. It goes in
RetroArch's `info` directory beside the core in `cores`, and declares
`supports_no_game = "true"`, which lets RetroArch start the core without
content, and `libretro_saves = "true"`.

The metadata checks require one canonical MMC3 support clause in each of the
information file, README and public header; duplicate clauses are rejected,
including a later contradictory claim. The same checks cover staged installs
and the metadata extracted from each libretro archive.

`libretro/libretro.h` is the libretro API header, copied unchanged from
RetroArch; its source and licence are in
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

### 50 Hz on Steam Deck

The Steam Deck's LCD and OLED gamescope display definitions both list 50 Hz
([LCD](https://github.com/ValveSoftware/gamescope/blob/a493c58773c774c832ef426b5712b6f20629ee12/scripts/00-gamescope/displays/valve.steamdeck.lcd.lua),
[OLED](https://github.com/ValveSoftware/gamescope/blob/a493c58773c774c832ef426b5712b6f20629ee12/scripts/00-gamescope/displays/valve.steamdeck.oled.lua)),
so PAL content can run at its intended rate. In RetroArch, leave the maximum
timing skew at its default of 0.05
([`config.def.h`](https://github.com/libretro/RetroArch/blob/7f52456fdaaa7f21b2498d68d6f3bffbd682631a/config.def.h));
turning threaded video off is commonly recommended for PAL content, though
this is not verified here. 50 Hz over docked HDMI is unverified; do not assume
a docked Deck shows PAL content at 50 Hz. An unadapted PAL port that runs about
17 percent slow with borders is showing the original behaviour, not a core
fault.

## Install in RetroArch (Apple Silicon)

With RetroArch installed (see below), these two lines put the released core
in RetroArch's `cores` directory and its information file in `info`. The
first sets the version; the second downloads and extracts:

<!-- x-release-please-start-version -->
```sh
NESTURBATOR_VERSION=0.1.56
mkdir -p ~/Library/Application\ Support/RetroArch && curl -fsSL "https://github.com/szTheory/nesturbator/releases/download/v$NESTURBATOR_VERSION/nesturbator-$NESTURBATOR_VERSION-libretro-macos-arm64.zip" | tar -xf - -C ~/Library/Application\ Support/RetroArch cores info
```
<!-- x-release-please-end -->

Then start RetroArch, choose Load Core → nesturbator, then Start Core: the
test card appears.

Each release pull request updates the version on the first line; the first
release is v0.1.0. The version sits on a line of its own because
release-please changes only one version on each marked line. Naming `cores info` leaves the archive's `LICENSE` and
`THIRD-PARTY-NOTICES.md` out of RetroArch's directory. Files fetched with
`curl` carry no quarantine flag, so macOS loads the core without a prompt.
This checks the lines' extraction against the archive a build writes:

```sh
cmake -DREADME=README.md -DPACKAGES=build/ci/packages -DOUT=build/ci/install-line -P tests/cmake/check_install_line.cmake
```

It takes the `tar` arguments from the second line above, pipes the zip through them
on standard input as `curl` would, and requires exactly
`cores/nesturbator_libretro.dylib` and `info/nesturbator_libretro.info`. It
also requires the `NESTURBATOR_VERSION` line to equal `version.txt`, and the
URL to take both the release tag and the file name from
`$NESTURBATOR_VERSION`. It runs on macOS,
whose `tar` reads a zip from standard input, and on the macOS arm64 leg of
continuous integration. On every platform, the `ci` preset's
`release.one_version_per_line` test fails, naming file and line, if any line
inside an `x-release-please` block of a file release-please updates holds
more than one version.

## Try it in RetroArch (from a build)

On an Apple Silicon Mac, install RetroArch from `RetroArch_Metal.dmg` on the
RetroArch website, or with `brew install --cask retroarch-metal`. The
`retroarch` cask is the Intel-only build, which cannot load an arm64 core.
After `cmake --workflow --preset ci`, start the core with no content to see
the test card:

```sh
/Applications/RetroArch.app/Contents/MacOS/RetroArch -L build/ci/libretro/nesturbator_libretro.dylib
```

RetroArch's picture is checked by the hosted `retroarch-e2e` CI job, not by a
local test. That job is macOS only, so it runs before a release and nightly,
not on pull requests. It installs the pinned RetroArch 1.22.2 on a macOS runner, runs the
core on the manifest-listed Nesteroids image, and compares RetroArch's
screenshot with the runner's frame; this is where RetroArch is checked. A
second step runs two RetroArch sessions of the Holy Mapperel SXROM ROM: the
first writes `saves/M1_P512K_CR8K_S32K.srm` (32,768 bytes, `SAVEDATA` at 0x100)
when RetroArch unloads the content, and the second loads it back. Each
screenshot must equal the runner's frame for the same save state (the runner
reads the first session's `.srm` as `.sav`), the two screenshots must differ,
and exactly one `.srm` must exist at the end. A third step does the same for
the MMC3 battery ROM `m4tkrom`, derived at build time from a manifest-listed
Holy Mapperel ROM (MMC3 with battery and 8 KiB of save RAM): two sessions to
frame 600, an 8192-byte `.srm` with `SAVEDATA` at 0x100, screenshots equal to
the runner's frames and different from each other. `run_retroarch.cmake` takes
`-DSAVE_SIZE=<bytes>` for the exact `.srm` size (default 32768); anything but
a positive integer is an error.

`run_retroarch.cmake` also has a state mode (`-DSTATE_ROM`, with `-DFRAME_INDEX`
and `-DSTATE_TEMPLATE`) for the rewind and run-ahead claim. It copies the core
into RetroArch's cores directory beside the `.info`, because RetroArch applies
the `.info` savestate level only to a core found there, and loads that copy. The
expected run-ahead lead comes from the `.info` under test (the
`run_ahead_frames` value for `deterministic`, 0 for `serialized`), and the
screenshot must show it: lane `state-base` shows the runner's frame 120, lane
`state-ahead` shows frame 120 plus the lead. `frame_index` identifies each
screenshot among the runner's frames. After every lane the mode checks that no
thumbnail was written and that no second core instance was set up, and it fails
on any RetroArch `[ERROR]` line, or any rewind or run-ahead warning, that is not
in the measured allowlist `tests/retroarch/log_allowlist.txt`. Each allowlist
entry names the savestate level it is valid for and carries a comment saying
where it was measured on RetroArch 1.22.2.

The official RetroArch v1.22.2 macOS release is
[`RetroArch_Metal.dmg`](https://buildbot.libretro.com/stable/1.22.2/apple/osx/universal/RetroArch_Metal.dmg),
universal for arm64 and x86_64, with measured SHA-256
`81b79121ba26d539064ae13b4d0419a120c3d165afbe656cf5f5412b15fdb434`. The
`retroarch-e2e` job downloads this asset on `macos-15`, verifies its
checksum and exact version, loads Nesteroids, and compares the nonempty frame-60
screenshot pixel for pixel with the runner's output. It isolates RetroArch's
first-run home under the build tree and retains the asset evidence, screenshot,
and runner frame, and both save round trips' screenshots, runner frames and
`.srm` files (`M1_P512K_CR8K_S32K.srm` and `m4tkrom.srm`), in the `retroarch-e2e-frames` artifact. Missing assets, changes
to the real home directory, startup errors, and frame mismatches fail the
required CI check. No manual screenshot or gameplay check is needed.

The job's state step retains the existing auto-save/auto-load, game, battery,
portable state and audio evidence. Its separate marker network session first
retains two independently published, marker-validated startup captures and
requires the second frame to advance strictly beyond the first. This proves the
host is running before the one-shot pause toggle; a host that starts paused or
stalls fails closed. The next two captures must then show the same frame before
the original native anchor is saved. These four startup/pause screenshots are
followed by the sixteen canonical displayed-state boundaries: five exact
advances, one state-load-plus-advance probe, two post-load advances, resume until
forward progress is observed and pause, forty individually paced rewind sends,
three rewound advances, then a paused run-ahead toggle and load-plus-advance
probe. The two startup captures are retained separately and are not progression
boundaries; the full session sends 18 one-shot SCREENSHOT requests and records
79 one-shot sends overall. Each of the sixteen canonical captures is decoded
within absolute marker frames 4..10000 and checked by the same production prefix
verdict; only a clean host exit after all boundaries earns the complete verdict.
Original and rewound native state containers are retained and validated before
their slots are reused.

Each attempt has a unique owned tree and exclusive local command-port lock. The
owned lock is released if attempt-tree or journal setup fails, preserving the
setup failure status before any host or transport starts. The
only retryable request is the read-only readiness query with its exact isolated
save-directory reply; a complete exact reply is accepted after the owned receive
child exits or is reaped. The 1-second `nc` timeout sits inside a 5-second child
supervision slice, further capped by live operation and attempt time. Empty reads
may retry within the 30-second readiness deadline; every action, state save/load,
screenshot and QUIT request is one-shot. Monotonic timers bound the 30-second
readiness and operation windows, 5-second artifact publication window,
120-second attempt and 5-second cleanup reserve. After bootstrap, repeated clock
samples and artifact identities use the already required `frame_index` tool's
native runner clock and bounded FNV-1a reader. This avoids starting a Perl
interpreter for every timed observation; artifact identities and the nonempty
1 MiB cap remain identical. The readiness controls charge 100 ms to each old
clock-interpreter path and still require full progression plus cleanup within
25 seconds. The load-send control charges 1050 ms to the old interpreted hash
path while retaining its 1-second publication window and exact send-failure
reason. `retroarch.session_helpers` checks frozen FNV vectors, buffer and cap
neighbors, invalid files and advancing monotonic samples. Cleanup claims its one-shot
QUIT before writing the request. A failed request write emits
`CLEANUP_REQUEST_WRITE_FAILED`, records zero transport sends when the journal
is writable, and still reaps the owned host and releases its proven endpoint
lock while preserving the original failure or signal exit status. On the portable
synthetic host, the full sixteen-boundary session took 53.2 seconds, including every
intermediate production verdict. The POSIX control runs the actual shell driver
through the successful full sequence
and reason-specific loss, duplication, stale/partial artifact, wrong-origin,
host-death, stalled-child and deadline cases. Its stalled-read check measures
elapsed time and confirms that the blocked child and owned host are reaped.
The full matrix and the private `STATE_SESSION_CONTROL=interruption` selector
share one TERM assertion path. That path invokes the genuine `grep -F` once,
retains its numeric status and exact output bytes, and brackets it with binary
journal snapshots whose device, inode and size come from each snapshot's open
handle. `STATE_SESSION_CONTROL=interruption-capture-selftest` checks status 0,
1 and controlled 2, recorder failures, replacement while the old handle stays
open, and per-invocation event ownership before any fixture or driver work.
It drives an exact foreign legacy owner-sidecar collision through the actual
startup path and requires `LOCK_OWNER_UNAVAILABLE`, unchanged bytes and
filesystem identity, and no host or transport launch. Proof mutants reject
unsafe success, changed or removed foreign objects, wrong paths, premature
launches, and unrelated precondition errors. The focused readiness selector
runs only the delayed and stalled requests. The default controls use a
source-bound actual-driver tracer: the prior cleanup reached its final owner
check, then its actual `rm` removed a replacement foreign object. The corrected
driver holds a non-listening TCP reservation at `127.0.0.1:55355` in FD 9,
separate from RetroArch's UDP commands,
re-enters the eight-argument shell driver in the same PID, and closes only that
descriptor after owned processes are reaped. A held-port contender is refused;
after close, a second actual driver can reserve the same exact port. Its
bounded test rendezvous proves foreign-object preservation at the release
boundary. Test runs record the bound address, port, PID and FD identity in the
invocation's private `RA_DIR/lock-reservation.tsv`. Device and inode values are
nonnegative observations; Darwin may report zero for both, so they establish
consistency only. The harness independently observes inherited FD 9 before
calling the real writer, binds its record to the actual driver and invocation,
and collects each launched child once on assertion failure. Release-gate FIFO
reads and writes share the remaining attempt and cleanup deadline, including
partial lines. Legacy endpoint and owner
paths are read-only refusal observations, not ownership authority.
The harness derives its source root from the canonical path of its executing
test script, not from the supplied driver or current working directory. It
validates the canonical driver and fixed trace include before sourcing or
launching work; the preflight rejects a copied driver/include pair before the
include marker, host or transport can run. It repeats the four finalizer faults
from the repository root, CTest binary directory and an owned cwd with spaces,
checking wait 143, retained first reason, `cleanup_anomaly=0`, oracle `not-run`
and exact-port re-entry after owned children are reaped.
These nearby snapshots do not identify the bytes read by grep; the tests prove
the recorder contract, not which bytes grep read. The shared capture boundary
receives its owned session ID explicitly; the nested `capture` directory name
does not select event identity. The offline selector calls that same boundary
and final validator for two independent sessions stored under
`session-A/capture` and `session-B/capture`, then rejects wrong expected IDs,
mixed outer or inner rows, and another session's ledger. An invalid ID marks
the recorder unusable while preserving the genuine assertion status. The two
ten-row examples remain generic identity-only checks. Separately, the real
interruption control passes its observed driver, host and harness PIDs to a strict
21-row gate before the recorder gate. That gate requires the exact eight-field
event order, role-specific PIDs, statuses and details, contiguous sequence,
nondecreasing monotonic time and final newline; recorder rejection remains
separate from the single genuine assertion decision. Its host-after-wait row
retains kill-0 ambiguity instead of distinguishing permission denial from a
live process. These identity checks add to the seven capture and 40 retained trace cases (36 original
plus four lock controls). Eleven lifecycle and QUIT cases add coverage for stable
first-two-row host/child PIDs, live observations requiring a PID, unavailable
observations remaining admissible, cleanup-cleared final observations and
row-two QUIT remaining unsent. Trace field 14 reports a validated held socket
descriptor rather than path occupancy. Occupied, dangling, stale or replaced
legacy paths cause conservative refusal and are never removed or renamed. The
reservation coordinates cooperating local invocations that bind the same
address and port. It does not claim same-UID isolation, control arbitrary
processes that ignore the reservation, or guarantee host teardown after
SIGKILL. The prior
corrected candidate `0268d3450f64392911a187ce5c040847fda5f8f8` passed focused CI
10/10, ASan 2/2 and normal CI 649/649 with three ZIPs. Its source remained
unchanged at review candidate `7a6b1aaa87c9f8eb244aa1e901becc32352ecf4e`, whose
independent review left five open findings. Those are immutable historical
results, not acceptance of this correction. The authoritative candidate/result
register for corrected-source gates and review is
`.planning/phases/16-host-evidence-and-roadmap/16-17-SOURCE-ACCEPTANCE.md`.
The historical assertion and native timing causes remain unknown. Fresh
native/exact-head acceptance and owner consent, plus actual release publication,
remain separate work in Plans 07 and 08.
The source-only `tests/retroarch/interruption_trace.sh` is shared by the real
driver and harness. Before fixture or driver work, the offline selector runs the
same writer and validator through handler entry, journal close and cleanup. Its
16-field rows retain a positive PID while observed and use `unavailable` after
cleanup clears the owned host or child PID; liveness uses that marker when
`kill -0` cannot establish a live process. Admission binds the unique session
invocation and separately observed driver PID, exact event order, numeric
monotonic samples, statuses and field values. The real-control 21-row gate is
separate from the generic ten-row identity examples and receives observed process
IDs from the control path. The seven capture cases remain.
The 36 original trace cases cover lifecycle admission, independent mutation
failures, invocation separation and writer rejection paths. Four lock cases
cover bound-descriptor occupancy through release, field-14-only admission
mutants and legacy filesystem-occupancy observations; 11 lifecycle cases enforce the observed-PID,
liveness, cleanup and QUIT ordering rules. These bounded offline recorder checks
exercise 51 trace cases in total. Corrected-source gates and independent review are tracked in the
authoritative Plan 17 candidate/result register at
`.planning/phases/16-host-evidence-and-roadmap/16-17-SOURCE-ACCEPTANCE.md`.
These checks do not explain the historical assertion, whose cause remains
unknown.
The journal writes each row in one Perl process, taking one monotonic observation
for attempt elapsed and remaining time and applying the existing path
substitutions in that same write. A stopped operation uses its captured terminal
observation; an active operation uses the row observation, and an inactive row
retains the last completed operation values. The focused
`retroarch.session.readiness` control runs the delayed exact-reply and
response-stall full prefixes once each, in that order. It reports fixture/setup,
readiness-operation, later-prefix, driver+cleanup and enclosing CTest time
separately: each enclosing total includes fixture generation, captures, native
validation and cleanup, and is distinct from that case's readiness operation
interval. The per-case timing line is emitted before the strict full-driver
duration assertion, so an over-bound failure keeps its available phase timings,
driver status and sanitized reason; phases with no evidence are reported as
unavailable rather than zero. Generated config and host logs are retained only
in sanitized form. Before those prefixes, the registered readiness test checks
the reporting contract with synthetic over-bound measurements. A local UDP send
is not proof of host receipt; the retained images and native anchors are checked
by the shared progression verdict.
`PREFIX_OK` qualifies a declared continuation only; complete success requires
all sixteen boundaries and terminal exit zero. Fault injection wraps only
prescribed one-shot mutations; readiness reads use the real local `nc`. The
wrapper supervises and reaps its own send child on interruption. This is bounded
evidence for the pinned local-host run, not a guarantee of UDP delivery.

The focused prefix profiler found three separately validated prefix processes
per readiness attempt. In its single baseline pair they took about 0.99–1.01 s
in ci and 1.97–1.99 s in asan. The validator retains a 150-frame replay when
the displayed image is the native anchor, because the framebuffer is not saved
in the state. For a later display frame, it now loads the validated anchor
before advancing; that removes the overwritten pre-load replay while keeping
each artifact decode and native check. In the candidate asan trace, the third
prefix process changed from 962/968 ms to 775/741 ms for delayed/stalled cases.
The aggregate prefix totals and enclosing case timings varied, and this local
single pair does not show an overall readiness improvement. Native run
`38764197994` separately recorded the Intel response-stall at 25946 ms and the
ASan delayed case at 26269 ms against the strict 25000 ms bound. Those native
subintervals and causes are unknown; only a fresh exact-head hosted run can
establish whether the bounded local reduction resolves them.

The portable `retroarch.marker.qualify` control qualifies an owned generated NROM
counter. It
runs every absolute library frame 4 through 10000 (9997 frames), checks every
pixel of all counter cells and complementary guards, and measures the guest
counter's mapping to the absolute frame, including startup latency. The interval
is the permitted absolute capture, rewind and display-lead excursion; wall time
alone cannot bound a host's frame rate. Evidence outside the qualified interval
fails. The marker is near the
bottom of the picture so instruction-boundary drift cannot split it in this
window. Generated ROMs and calibration records stay in the build tree.

The required pinned-host `HOSTED_MARKER=ON` invocation gives generated marker
content its own state/network session and identity after checking the released
RetroArch asset pin. It repeats qualification on that content, then runs the
production session driver and one final production verdict over all sixteen
boundaries. The separate Nesteroids game, deterministic auto-state and battery
lanes remain in the hosted job; exact command progression no longer comes from
set-valued screenshot chains.

The host qualification checks distinct base/run-ahead and auto-save/load pictures,
measures the display lead, and retains the native origin at frame 150. Its narrow
reader accepts only the measured uncompressed RetroArch 1.22.2 `RASTATE` version
1 envelope: one `MEM ` chunk of the exact native size, zero padding to eight
bytes and one zero-length `END ` chunk, with no trailer. The public loader on an
isolated same-content instance validates the payload; the oracle additionally
binds current format, behavior revision, absolute origin and the next marker.
SHA-256 identities bind supplied/generated content, copied core, metadata and
each host configuration. A missing image/state, crash or failed launch fails
the host gate. This bounds displayed progression and native origins; it does not
prove every committed machine field or speculative audio. Portable whole-state
and audio tests retain those separate proofs.

`frame_index --marker-verdict-prefix ROM CALIBRATION EVIDENCE` applies the
same versioned, bounded relation verdict to a declared prefix of decoded host
images. It binds the record to the exact marker ROM and measured calibration,
checks each image hash and marker, and validates its retained native anchor on
an isolated same-content instance. `PREFIX_OK` means only that this observed
prefix is consistent with the declared continuation; it is not a complete
session verdict. `--marker-verdict` requires all prescribed boundaries and a
clean terminal host exit. The evidence format preserves paths with spaces and
rejects ambiguous frame candidates instead of selecting whichever candidate
makes a relation fit. Its 16 boundaries keep one original anchor across two
pause captures, five advances and the load/post-load/resume branch, and one
rewound anchor across the coarse rewind, three advances and run-ahead probe.
Load-plus-probe records two sends; the rewind records forty paced sends and
requires at least twenty frames of backward movement. The run-ahead display
lead is recorded separately. `retroarch.progression.controls` checks this
complete path and 40 independent reason-specific controls, including the
same-image A,A,B ambiguity case. `--marker-selftest WORK --fixtures` leaves
build-owned marker images, calibration and native anchors for offline controls.

`retroarch.marker.controls` runs 36 independently specified cases: first/last
frames, startup and end plus one, counter carry, zero/one/two steps and duplicate
identity, invalid colors and partial cells/guards, image geometry, bounded
container length/header/padding/end checks, wrong native content/format/checksum,
and native-valid stale revision and same-ROM wrong origin. Every negative must
reach its named terminal reason. CRC-valid semantic negatives first pass the
public loader, so a parse error or crash cannot masquerade as their rejection.
Unrelated background RGB, top-down 24-bit BMP and bottom-up 32-bit BMP with
unused alpha preserve marker identity. The required hosted
progression gate retains its full qualification and owned attempt tree on success
and failure for seven days in `retroarch-marker-progression`, alongside the
unchanged game, battery and deterministic auto-state artifacts. Dropped and
doubled real FRAMEADVANCE sends must reach the production `PROGRESSION` verdict;
a branch bound to the other native-valid origin must reach `ORIGIN`. Each
negative follows valid screenshot and native-anchor prerequisites, so a host
launch or parsing failure cannot count as semantic evidence.

## What it is

- An accuracy-class, deterministic NES core with no GUI of its own.
- Three deliverables: a C library, a command-line runner, and a libretro core
  for frontends such as RetroArch.
- All emulation code written here, under the MIT licence.

## ROMs

This repository contains no commercial ROM or BIOS data and never will. You
supply your own legally obtained game images. See
[ASSET_POLICY.md](ASSET_POLICY.md).

Holy Mapperel's mapper 1, 2, 3, 4, 7, 11, 66, 69 and 118 test ROMs under
`tests/roms/hm/` are zlib licensed, byte-identical to the v0.02 release, and listed in
`tests/roms/manifest.txt`; their licence is in
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

The CPU test data under `tests/vectors/` is MIT data from
[SingleStepTests 65x02](https://github.com/SingleStepTests/65x02): the sample
`65x02-sample.n65v` and three small JSON fixtures. Each is listed in
`tests/roms/manifest.txt` with its source, pin, licence and SHA-256, and its
licence notice is in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

### Regenerating the vector sample

The sample holds the first 100 tests of each of the 256 upstream files. To
rebuild it at an upstream commit, from a configured `ci` build:

```sh
cmake -DCOMMIT=<40-digit upstream commit> -DVECCONV=build/ci/tools/vecconv/vecconv \
      -DWORK=build/ci/vectors-regen -DOUT=tests/vectors/65x02-sample.n65v \
      -P tests/cmake/vectors_regen.cmake
```

It downloads the first 64 KiB of each file (about 16 MB), converts 100 tests
from each with `vecconv`, joins the chunks in opcode order, and prints the
file's size, its SHA-256 and the line for `tests/roms/manifest.txt`. Moving to
a new upstream commit is a change of its own, with the new manifest line.

## How the code is written

From hardware documentation and public test ROMs, with AI coding assistants,
and without copying from other emulators. See [PROVENANCE.md](PROVENANCE.md).

## Licence

MIT. See [LICENSE](LICENSE).

nesturbator is not affiliated with or endorsed by Nintendo. The names "Nintendo
Entertainment System", "NES" and "Famicom" are used here only to say what the
core emulates.

## Qualified NTSC installed consumer

The [DABG gameplay guide](docs/nrom-gameplay.md) records a fixed, licensed
NROM scenario exercised through the public C API after moving the installed
package. The package-only route uses the ordinary NTSC loader on source
version 0.1.12, ABI 1, behavior revision 9 and state format 3. `install.gameplay`
checks source-mapped player progress, visible native pixels, non-silent PCM,
refused-load continuation and installed-package provenance. This evidence
does not qualify a published package, another region, LibFuturo's consumer or
host, hardware behavior, or Playstead. Battery game memory and machine
snapshots remain separate contracts.

## D-44 package handoff evidence

The current source binding preserves the historical AccuracyCoin identity
d4802809ff41 as explicitly dirty and checks its pinned historical input map
separately from current checker bytes. The reconstructed map does not
independently authenticate that dirty tree, and neither identity proves
hardware behavior. When this maintenance change landed, the ordinary-loader route was
NTSC with ABI 1, behavior revision 25 and state format 12, and the change itself
claimed no local acceptance, AccuracyCoin campaign or package publication. Later
releases record their own values in their provider receipts.

## Package control maintenance

The input-fingerprint controls hash the persisted LF and CRLF fixture bytes
before checking the unchanged historical manifest rejection. Receipt controls
retain every protected-path rejection while combining fixture restorations into
one final commit. The separate D-45 qualification route preserves the failed
D-44 result and all one-shot limits. These test-control changes leave emulator
behavior and the public API unchanged; publication remains pending.

## Separate repaired-source qualification route

The D46 qualification route starts at the repaired observer source and uses
`d46-observer-v1` with its own exact base, branch, four-file metadata/documentation
delta and `build/phase28-d46` evidence. D44/D45 retain their original tuples and
terminal history. Registration, baseline, profile, scenario and public behavior
remain unchanged. The ignored local supervisor is not shipped.

Prefreeze used one bounded offline session, full campaign OFF, the existing
receipt control once under the 15 s cap then in force and disposable route
controls. A separate single source freeze/full local qualification includes its
fresh configured campaign. Exact candidate/main checks and normal new-head
release lineage precede actual published-byte/native/rights proof; no result is
claimed until those gates pass. Each actual failure, interruption or timeout
stops this route without retry or refreeze. Historical campaigns and ledgers
are never restarted. Local preparation establishes no hosted runtime margin or
consumer/host acceptance.

## D-51 receipt qualification

D-51 starts from the D-50 candidate source that failed its candidate CI receipt
control. It uses a separate `d51-receipt-v1` tuple: base
`4cf3d9483d36eaa0c4d50835c52e7c4f84078341`, branch
`phase/28-d51-receipt-validation`, and `build/phase28-d51` for its route and
qualification evidence. Its local identity, acceptance narrative and release
evidence are `28-D51-IDENTITY.json`, `28-D51-ACCEPTANCE.md` and
`28-D51-RELEASE-EVIDENCE.json` in the phase evidence folder. D-44, D-45 and
D-46 keep their own source bindings and evidence.

The receipt checker reads already-validated asset, archive and checksum
collections as subtrees and reuses each validated checksum name/digest pair
when matching archive entries. The lookup key encodes the original name's bytes
so CMake list delimiters cannot separate a name from its digest. D-51 kept
the existing failure reasons, test registration, the 15 s cap then in force on
the receipt test, package profile and public behavior fixed. Three added controls cover
reversed checksum order with distinct digests, swapped digests, and a
separator-plus-duplicate name case.

This is the implementation-time snapshot: D-51 qualification and release
proof were pending when the optimized source was prepared. Later D-51 evidence
records its release-CI duplicate-run stop; that route remains stopped and no
D-51 release was published. The dated phase acceptance and release evidence
hold the full history. This D-51 source change alone made no release or
consumer-acceptance claim.

## D-52 normal hosted title evidence

D-52 adds a separate, small PR-title workflow. Editing a title starts that
metadata check without starting or cancelling the source CI. The
main branch still requires the title check. Before either protected PR merge,
the source observer binds the live title digest and exact PR head to the
current required title check, its workflow suite, successful job and retained
job log. It preserves that at-merge proof after the PR closes; later title
metadata changes cannot replace it. Published-package creation and
verification require both candidate and release-PR proof when invoked with
`REQUIRE_TITLE_PROOF=ON`; historical receipts remain readable without that
opt-in.

The observer follows the current required check's suite instead of choosing a
workflow run by its timestamp or numeric ID. Cancelled sibling title runs do
not mask the surviving required check. A pending, failed, duplicate or
unmatched current check fails closed. D-52 changes no emulator behavior,
public API, provider profile, ROM baseline or archive layout. Its dated
qualification and release evidence identifies the tested source and outcome;
this source description alone establishes no release or consumer acceptance.
