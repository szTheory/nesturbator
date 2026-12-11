# Investigation: Steam Deck v0.1.22 handoff (2026-12-10)

**Provenance:** owner-supplied Steam Deck handoff, 2026-12-10, with local
captures under `.local-playtest/2026-12-10/` (ignored). Verified against the
current source, the loader and local ROM metadata. No commercial ROM bytes,
saves or captures were added to Git.

## 1. StarTropics (Europe) — MMC6 in-session name loss

**Diagnosis (high confidence):** the ROM is iNES 1, mapper 4, battery-flagged,
on an MMC6 board. MMC6 has 1 KiB PRG RAM at `$7000-$7FFF`, split into two
512-byte banks, with a protect register at `$A001`: bits 0-1 enable
write/read for `$7000-$71FF`, bits 2-3 for `$7200-$73FF`. The core treats the
iNES 1 image as MMC3 submapper 0 with 8 KiB RAM. Its `$A001` handler stores
`value ^ 0x80` and disables RAM when bit 7 is set (`src/mapper_mmc3.c:100`).
MMC6 writes `$A001 = 0x0F` to enable both banks; the MMC3 handler reads that
as "RAM disabled," so the name writes/reads hit open bus and the registration
is lost in the same session.

**Fix options:**

- Immediate, known-compatible: for iNES 1 mapper 4, ignore the MMC3 RAM
  protect/disable bits and keep RAM enabled. This is the standard emulator
  workaround for StarTropics I/II. Low G Man is the opposite case and would
  still need the protect behavior.
- Proper: accept NES 2.0 submapper 1 and implement MMC6's 1 KiB RAM and
  protect register. The current `runner.reject.mmc6` test and the `.info`
  "MMC6=no" claim would change.

**Regression test:** synthetic mapper 4 iNES 1 image with battery and 8 KiB
RAM; write `$A001 = 0x0F`, then write/read `$7000-$73FF`; assert the value
persists. Persistence across a clean exit and relaunch is a separate check
after the in-session fix.

## 2. Punch-Out!! (Europe) — legacy iNES MMC2

Reproduced earlier: the original iNES mapper 9 image is refused; a NES 2.0
NTSC header over the same payload runs 120 frames; a NES 2.0 PAL probe is
refused. The refusal is deliberate (`src/cartridge.c:224` requires NES 2.0 for
mapper 9) and the MMC2 profile is NTSC-only.

**Owner direction:** retest the original ROM on the next build. Recommend
accepting iNES 1 mapper 9 with the narrow 128 KiB PRG / 128 KiB CHR,
no-trainer profile, defaulting to submapper 0 NTSC. This is header acceptance,
not region support: the PAL image would still run as NTSC, and a PAL MMC2
profile remains a separate regional scope. Add an acceptance row and update the
`.info` description.

## 3. R.C. Pro-Am II (Europe) — Mesen comparison

The Mesen 0.9.9 shop and race captures are stable; the Nesturbator shop color
break moves and the race shows a strip above the HUD. The game is iNES 1
mapper 7 (AxROM), no region bit; the current core is NTSC-only. Mesen may be
running it as PAL from its internal database, and the border presentation
differs, so the comparison is not fully controlled.

**Likely cause:** PAL timing or a PPU split/timing issue, not yet isolated.
The next test is a native-frame/core-timing comparison with a PAL-capable
reference and a 50 Hz host. Do not treat it as a PPU rendering bug until that
comparison exists.

**Attribution caveat:** the external playtest runbook says the retained
Dec 10 launch logs identify Punch-Out!! and R.C. Pro-Am II as Mesen sessions,
while the handoff says to use the labeled captures. Confirm the active core and
version in the next run before treating the Nesturbator/Mesen difference as
definitive. A failed Start press is also a reason to verify the active core and
controller port first.

## 4. Shatterhand (USA) — Mesen comparison

Mesen is stable; Nesturbator shows a horizontal seam that drifts down when
moving. The game is MMC3 (mapper 4), NTSC. This is the strongest player-visible
rendering candidate and sits directly in the PPU rendering/split area the v15
PPU rendering-reads work targets. Add a bounded seam fixture or native-frame
comparison; keep the AccuracyCoin `Stale BG Shift Registers` / `$2007` / `ALE`
rows as supporting evidence, not the only acceptance target.

## 5. Other visual probes (follow-up)

- Jurassic Park: use the slot-9 OCEAN-logo capture; check horizontal
  displacement during the wobble.
- Rad Racer (Europe): candidate; the full-left-steer line is documented
  original hardware.
- Little Nemo: seam and extra line thickness remain; ordinary status flicker
  matches the longplay and is deprioritized.
- Crystalis: diagonal slice above the life meter; exact frame unconfirmed.
- Metal Storm: seam resembling Shatterhand; check gravity flips.
- Journey to Silius: no measurable dropout in the 10 s capture; the enemy-hit
  gap is unconfirmed and needs synchronized video/audio if it repeats.
- The owner has a real NES and a Framemeister for future hardware comparisons.
  The setup is currently disconnected; use the same game revision and scene
  when it is available.

## Playtest workflow lessons

- Install the published Linux x86_64 libretro package and verify its digest
  before installing. Check the archive contents and advertised formats; a
  runner or SDK archive alone leaves the ES-DE core integration unverified.
- Back up the ES-DE configuration, quit the frontend before editing gamelists,
  and verify both the effective system default and per-game overrides. Boot one
  owned sample per populated system, then confirm the actual core and version
  on a normal launch.
- A useful frontend improvement would show the resolved core and version at
  launch and attach both to playtest feedback automatically.
- Gamescope's X11 window capture returned black even while the game displayed;
  use Gamescope's screenshot command or its PipeWire source and verify a frame
  before sharing.
- The wired Xbox pad appeared at SDL index 1 and Mesen's default mapping
  assigned it to Player 2; the project launchers bind the detected pad to
  Player 1. Verify the active core and port after a failed Start press.
- Slot 9 holds loadable Nesturbator checkpoints for Crystalis, Little Nemo and
  Shatterhand; Jurassic Park slot 9 resumes at the OCEAN logo. Create a separate
  checkpoint in each core for the same ROM revision and recheck loadability
  after upgrades.
- The owner prefers short Nesturbator clips of visible glitches first, with
  reference-core runs deferred. Start recording before loading the checkpoint
  or restarting, then trim to the relevant moment. Keep captures and saves
  private.

## 6. Game Genie / libretro cheat support

`retro_cheat_reset` and `retro_cheat_set` are empty stubs
(`libretro/libretro.c:402-411`). Implement Game Genie parsing and ROM patching
in the adapter (or a bounded core cheat API), then verify a known code end to
end through RetroArch, including that disabling it restores ordinary behavior.
This is a testing-productivity feature and should be a committed requirement,
not an optional probe. Checkpoints should be labeled by ROM revision and core
build.

## Prioritization recommendation

Revise the next milestone to **compatibility blockers and test productivity**:

1. MMC6 / StarTropics in-session RAM (concrete, high-confidence bug).
2. Legacy iNES MMC2 / Punch-Out!! (bounded header acceptance).
3. Game Genie / libretro cheat support (testing productivity).
4. Shatterhand seam (PPU rendering/split; reuse the v15 rendering work).
5. R.C. Pro-Am II triage (PAL/timing; separate decision if PAL is needed).

The current v15 scope (AccuracyCoin PPU rows, self-proving perf gate, CI/docs,
qualification) does not cover the cartridge blockers or Game Genie. The owner
should decide whether to revise v15 or run it as approved and make the new
scope v16.
