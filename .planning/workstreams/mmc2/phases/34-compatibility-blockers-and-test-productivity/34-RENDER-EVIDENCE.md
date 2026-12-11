# Phase 34 render evidence

Dated, sanitized classifications for the two named rendering issues. Commercial
ROM images, recipes, saves and raw captures stay in the private, git-ignored
workspace; only these sanitized findings are tracked. Each section records one
classification and the method that produced it.

## RENDER-01

classification: host-presentation
date: 2026-12-10
core_identity: local dev libretro build from source at commit 2f0acd1 (dylib sha256 c96e3a0f8636a63c8c6f9d3ef94517ac90e0cdae46b7f859a4ac3a27442ff156)
rom_revision: Shatterhand (USA), iNES 1 mapper 4, NTSC, no region bit
method: native 256x240 PPM frames from the private libretro replay harness over the bounded first-stage movement recipe (ten snapshots across frames 1900-2400 after a late START), row-level horizontal-discontinuity analysis on the native pixels, and visual comparison against the historical Mesen 0.9.9 reference clip and the host display clip
observed: the native frames show no fixed or drifting coherent multi-pixel horizontal split; the few row-level alignments that match after a shift are 8-pixel tile aliases or flat regions and change row between frames rather than persisting; the host display clip shows a horizontal discontinuity whose row changes between captured frames, consistent with display-time tearing, and the host profile had Adaptive VSync enabled alongside regular VSync
follow_up: none - the seam is a host presentation artifact, not a core split; the owned ppu.irq_split guard proves the MMC3 IRQ-to-$2005 rendered-split path, so no core correction is claimed

## RENDER-02

classification: pal-timing
date: 2026-12-10
core_identity: local dev libretro build from source at commit 2f0acd1 (dylib sha256 c96e3a0f8636a63c8c6f9d3ef94517ac90e0cdae46b7f859a4ac3a27442ff156)
rom_revision: R.C. Pro-Am II (Europe), iNES 1 mapper 7 (AxROM), 256 KiB PRG, CHR RAM, no region bit
method: Nesturbator native 256x240 PPM frames from the bounded rc-pro-am-ii-race recipe (frames 1000-1900) compared with Mesen2 2.1.1 headless test-runner captures at the same recipe-bound scene points, with the NES region setting forced to Ntsc and then Pal (NTSC race grid at frame 1300, PAL race grid at frame 1500, PAL track map at frame 1050); the Model Shop was not reachable from reset inside the 60-second bounded recipe
observed: the race start grid renders in Nesturbator NTSC with the same top HUD boundary as Mesen2 NTSC (about 19 black rows before the playfield), while the same grid under forced PAL puts the playfield boundary at about 9 rows; the region override also shifts the scene progression, so the title's HUD split and scroll are timing-sensitive; the reported race jump/strip and shop color break are consistent with a PAL title running under NTSC timing, and no Nesturbator-only fixed rendering fault was isolated at the compared race scene
follow_up: reach the Model Shop and a moving race scene from a private checkpoint to finish the native comparison; scope PAL as a separate regional milestone in the product roadmap; v15 adds no PAL path and claims no PPU fix

