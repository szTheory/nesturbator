# Phase 29 Plan 01 execution record

**Status:** Plan 29-01 implementation, targeted checks, and bounded full CI rerun completed on 2026-11-09 (America/New_York). See [29-01-SUMMARY.md](29-01-SUMMARY.md) for the scoped changes, commit, and residual CI failures. Plan 29 remains open until Plans 29-02 and 29-03 complete.

## Source preflight

The pinned [NESdev MMC2 revision 22483](https://www.nesdev.org/w/index.php?title=MMC2&oldid=22483) was rechecked with two bounded read-only GET attempts, each capped at 30 seconds. Both succeeded; the returned HTML reported `wgCurRevisionId` and `wgRevisionId` as `22483`. The captured MMC2 latch excerpt states: `PPU reads $0FD8: latch 0 is set to $FD`.

This names one address inside locked D-03's `$0FD0-$0FDF` row. The captured text does not say `$0FD8` is the only trigger, so it does not contradict the full-row adopted profile. It also does not establish the full decoder width. D-03 remains the user-selected bounded T2 profile, not hardware-verified behavior. A subsequent `web.open` attempt through the browsing adapter failed as inaccessible and returned no page content; this was an extra attempt beyond the two planned GETs. No further source requests will be made. The extra failed adapter attempt is recorded here; it adds no evidence.

## Parser preflight

Inspected `src/cartridge.c` `validate_image()`, `nes2_rom_size()`, and `nes2_ram_size()` before implementation:

- NES 2.0 is detected from byte 7 bits 2-3 equal to `0x08`; archaic encodings are rejected.
- Mapper bits come from bytes 6-7 plus byte 8's low nibble; the submapper is byte 8's high nibble.
- PRG/CHR sizes use NES 2.0 linear counts or exponent/multiplier encoding. PRG/CHR RAM and NVRAM sizes come from the four nibbles in bytes 10-11.
- Trainer is byte 6 bit 2; battery is bit 1; four-screen is bit 3 and is rejected. Bit 0 selects vertical (`0`) or horizontal (`1`) mirroring.
- Region metadata is byte 12's low two bits: NTSC and PAL are accepted, ambiguous timing follows the existing preference, and Dendy is rejected. The existing parser requires exact header + trainer + PRG + CHR length, so trailing miscellaneous data is rejected.
- `validate_image()` and mapper probing finish before allocation or freeing the existing cartridge. Load then zeroes mapper state and calls mapper `init`/`rebuild`; the existing reset path preserves mapper registers.

## Next action

Continue the approved Phase 29 execution with Plan 29-02. Keep D-03 unchanged as the adopted T2 profile, make no additional source requests, and preserve all v9 and performance stops. The full CI residuals are recorded in the summary and active mmc2 state; do not re-anchor the protected AccuracyCoin baseline or restore the unrelated deleted Phase 28 file.

## Full CI residuals

- `accuracycoin.input_fingerprint`: protected metadata records 56 inputs and hash `9461d786...`; the current 57-input source reports `13eb42d5...`. Preserve the baseline and campaign evidence.
- `accuracycoin.activation`: rejects the same protected source fingerprint. Preserve baseline metadata and do not re-anchor it as part of Phase 29.
- `provider.receipt.controls`: the pre-existing deletion of `.planning/phases/28-qualified-nes-gameplay-package/28-09-BASELINE.json` makes the accepted inventory incomplete. Preserve the deletion and the v9 receipt gate.

These residuals prevented the full CI workflow from reaching its package step. All three are outside the MMC2 implementation; the scoped mapper tests, dev-check, and the other 724 tests passed.
