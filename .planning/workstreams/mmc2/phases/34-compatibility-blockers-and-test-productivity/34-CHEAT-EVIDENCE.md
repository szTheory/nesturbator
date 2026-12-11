# Phase 34: Game Genie private real-ROM evidence

**Sanitized record. No commercial ROM bytes, saves, captures, output hashes or
personal paths are included. The private harness, the ROM, the serialized state
and the frame buffers stay outside Git.**

## CHEAT-01

published_code: NNOZAZPE
rom_revision: Punch-Out!! (Europe), iNES 1 mapper 9, 128 KiB PRG and CHR, submapper 0
core_build: 719636157061f0716ae061edddf35a406d38c777, dev build, behaviour revision 17, state format 7, ABI 1
checkpoint: cold boot from reset, title-screen arrival (frames 1-300)
enabled_effect: The title screen appears within the first frames; at two seconds the title is visible while the no-cheat control is still in the intro's black delay. The 300-frame output sequence differs from the control.
disabled_restores: Clearing the code with retro_cheat_set(index, false, code) restores the intro delay; the 300-frame output sequence then matches the no-cheat control exactly.
date: 2026-12-10
method: A private harness outside the repository loads the built libretro adapter and calls retro_load_game, retro_serialize, retro_cheat_set, retro_run and retro_unserialize. The same serialized state is replayed with the code enabled, with it disabled and with no cheat; only pass or fail observations are recorded here. The code is a published Punch-Out!! Game Genie entry from the libretro cheat database.

## Checkpoints

- Cold boot from reset, title-screen arrival (frames 1-300): Punch-Out!! (Europe), iNES 1 mapper 9; core build 719636157061f0716ae061edddf35a406d38c777, behaviour revision 17.
- Exact candidate cold boot from reset, title-screen arrival (frames 1-300): Punch-Out!! (Europe), iNES 1 mapper 9; core build eb5df66dc824af03740bc9e63f1142c260293793, behaviour revision 18.

## CHEAT-01 (exact candidate)

published_code: NNOZAZPE
rom_revision: Punch-Out!! (Europe), iNES 1 mapper 9, 128 KiB PRG and CHR, submapper 0
core_build: eb5df66dc824af03740bc9e63f1142c260293793, Release build, behaviour revision 18, state format 7, ABI 1
checkpoint: cold boot from reset, title-screen arrival (frames 1-300)
enabled_effect: At two seconds (frame 120) the enabled run has 15,254 non-black pixels and the title screen is visible, while the no-cheat control has 0 pixels in the intro's black delay. The 300-frame output sequence differs from the control.
disabled_restores: Clearing the code with retro_cheat_set(0, false, "NNOZAZPE") restores the intro delay; the 300-frame output sequence then matches the no-cheat control exactly.
date: 2026-12-11
method: A private harness outside the repository loads the exact candidate's built libretro adapter, serializes the post-load state and replays that same state with the published code enabled, disabled and absent. Only pass or fail observations are recorded here. The ROM is the same private Punch-Out!! (Europe) image used by Plan 03; no commercial ROM bytes, saves, captures, output hashes or personal paths are included.

