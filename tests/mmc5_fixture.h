/* Shared owned mapper-5 image builder for the core tests. The marker values
   are checked against literal tables in each behavior test, never computed
   from this builder. The boot program runs from the last 8 KiB PRG bank at
   $E000, writes the bounded MMC5 registers, fills nametable 0 through
   $2006/$2007, writes a palette, enables rendering and loops.

   variant 2 adds the scanline-IRQ split program: the boot programs $5203 = 100
   and enables $5204 bit 7, and an IRQ handler at $FF10 acknowledges $5204,
   shifts the background by four pixels through $2005 and counts itself in
   CPU RAM $10. variant 3 is the trace tool's negative control: the base boot
   plus one write to the out-of-scope $5202 vertical-split bank. variant 4 is
   the committed hash fixture: a different program at $FC00 that writes every
   claimed MMC5 register once, fills nametable 0 with a checker of two tiles
   from two 1 KiB CHR pages, writes a palette, programs the scanline IRQ with
   the same $2005 split handler, starts a pulse tone, and at every vblank
   returns the fine-X scroll to zero so the split is visible on each frame,
   then loops on a zero-page counter. Its frame, audio and state hashes are
   therefore meaningful. variant 5 is the boot-to-play fixture: a uniform title
   with a pulse tone, a Start press that switches to a scrolling checker stage
   with the scanline split, Right or A adding a scroll jump, and the tone
   throughout. It leaves variant 4's bytes and tests/roms/mmc5.nes untouched. */
#ifndef NESTURBATOR_TESTS_MMC5_FIXTURE_H
#define NESTURBATOR_TESTS_MMC5_FIXTURE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "ines.h"

#define MMC5_BANK_8K 8192u
#define MMC5_PAGE_1K 1024u
#define MMC5_PRG_SIZE (16u * MMC5_BANK_8K)
#define MMC5_CHR_SIZE (128u * MMC5_PAGE_1K)
#define MMC5_FIXTURE_CAP (16u + MMC5_PRG_SIZE + MMC5_CHR_SIZE)
/* A 512 KiB CHR variant reaches bank 511 through the two-byte marker. */
#define MMC5_CHR512_SIZE (512u * MMC5_PAGE_1K)
#define MMC5_FIXTURE512_CAP (16u + MMC5_PRG_SIZE + MMC5_CHR512_SIZE)

/* Build the owned mapper-5 image. nes2 selects the header form: 1 for NES 2.0,
   0 for the legacy iNES 1 shape. variant 0 is 128 KiB CHR; variant 1 is the
   512 KiB CHR layout. */
static size_t mmc5_fixture_build(uint8_t *out, size_t cap, uint8_t nes2, uint8_t variant)
{
    /* Keep each 6502 instruction grouped with its byte operands and annotation. */
    // clang-format off
    static const uint8_t boot[] = {
        0x78u,                               /* SEI */
        0xa9u, 0x02u, 0x8du, 0x00u, 0x51u,   /* LDA #$02; STA $5100: PRG mode 2 */
        0xa9u, 0x03u, 0x8du, 0x01u, 0x51u,   /* LDA #$03; STA $5101: CHR 1 KiB */
        0xa9u, 0x02u, 0x8du, 0x02u, 0x51u,   /* LDA #$02; STA $5102: protect 1 */
        0xa9u, 0x01u, 0x8du, 0x03u, 0x51u,   /* LDA #$01; STA $5103: protect 2 */
        0xa9u, 0x03u, 0x8du, 0x04u, 0x51u,   /* LDA #$03; STA $5104: ExRAM mode 3 */
        0xa9u, 0x00u, 0x8du, 0x05u, 0x51u,   /* LDA #$00; STA $5105: all CIRAM 0 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x51u,   /* LDA #$00; STA $5106: fill tile */
        0xa9u, 0x00u, 0x8du, 0x07u, 0x51u,   /* LDA #$00; STA $5107: fill palette */
        0xa9u, 0x81u, 0x8du, 0x14u, 0x51u,   /* LDA #$81; STA $5114: 8 KiB bank 1 */
        0xa9u, 0x84u, 0x8du, 0x15u, 0x51u,   /* LDA #$84; STA $5115: 16 KiB bank 2 */
        0xa9u, 0x86u, 0x8du, 0x16u, 0x51u,   /* LDA #$86; STA $5116: 8 KiB bank 6 */
        0xa9u, 0x8fu, 0x8du, 0x17u, 0x51u,   /* LDA #$8F; STA $5117: 8 KiB bank 15 */
        0xa9u, 0x03u, 0x8du, 0x20u, 0x51u,   /* LDA #$03; STA $5120: page 0 bank 3 */
        0xa9u, 0x04u, 0x8du, 0x21u, 0x51u,   /* page 1 bank 4 */
        0xa9u, 0x05u, 0x8du, 0x22u, 0x51u,   /* page 2 bank 5 */
        0xa9u, 0x06u, 0x8du, 0x23u, 0x51u,   /* page 3 bank 6 */
        0xa9u, 0x07u, 0x8du, 0x24u, 0x51u,   /* page 4 bank 7 */
        0xa9u, 0x08u, 0x8du, 0x25u, 0x51u,   /* page 5 bank 8 */
        0xa9u, 0x09u, 0x8du, 0x26u, 0x51u,   /* page 6 bank 9 */
        0xa9u, 0x0au, 0x8du, 0x27u, 0x51u,   /* page 7 bank 10 */
        0xa9u, 0x0bu, 0x8du, 0x28u, 0x51u,   /* $5128 bank 11 */
        0xa9u, 0x0cu, 0x8du, 0x29u, 0x51u,   /* $5129 bank 12 */
        0xa9u, 0x0du, 0x8du, 0x2au, 0x51u,   /* $512A bank 13 */
        0xa9u, 0x0eu, 0x8du, 0x2bu, 0x51u,   /* $512B bank 14 */
        0xa9u, 0x00u, 0x8du, 0x30u, 0x51u,   /* LDA #$00; STA $5130: CHR upper 0 */
        0xa9u, 0x20u, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $2000 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,
        0xa2u, 0x04u,                        /* LDX #4: four 1 KiB pages */
        0xa0u, 0x00u,                        /* LDY #0 */
        0xa9u, 0x01u,                        /* LDA #1: tile 1 */
        0x8du, 0x07u, 0x20u,                 /* fill: STA $2007 */
        0xc8u,                               /* INY */
        0xd0u, 0xfau,                        /* BNE fill */
        0xcau,                               /* DEX */
        0xd0u, 0xf7u,                        /* BNE fill */
        0xa9u, 0x23u, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $23C0: attributes */
        0xa9u, 0xc0u, 0x8du, 0x06u, 0x20u,
        0xa2u, 0x40u,                        /* LDX #64 */
        0xa9u, 0x00u,                        /* LDA #0 */
        0x8du, 0x07u, 0x20u,                 /* attr: STA $2007 */
        0xcau,                               /* DEX */
        0xd0u, 0xfau,                        /* BNE attr */
        0xa9u, 0x20u, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $2000 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,
        0xa9u, 0x00u, 0x8du, 0x07u, 0x20u,   /* first tile = 0 */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $3F00: palette */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,
        0xa9u, 0x0fu, 0x8du, 0x07u, 0x20u,   /* palette[0] = $0F */
        0xa9u, 0x00u, 0x8du, 0x07u, 0x20u,   /* palette[1] = $00 */
        0xa9u, 0x16u, 0x8du, 0x07u, 0x20u,   /* palette[2] = $16 */
        0xa9u, 0x2au, 0x8du, 0x07u, 0x20u,   /* palette[3] = $2A */
        0xa2u, 0x1cu,                        /* LDX #28: rest of palette */
        0xa9u, 0x00u,                        /* LDA #0 */
        0x8du, 0x07u, 0x20u,                 /* pal: STA $2007 */
        0xcau,                               /* DEX */
        0xd0u, 0xfau,                        /* BNE pal */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $0000: scroll 0 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,
        0xa9u, 0x00u, 0x8du, 0x05u, 0x20u,   /* PPUSCROLL = 0 */
        0xa9u, 0x00u, 0x8du, 0x05u, 0x20u,
        0xa9u, 0x00u, 0x8du, 0x00u, 0x20u,   /* PPUCTRL = 0: background $0000 */
        0xa9u, 0x0au, 0x8du, 0x01u, 0x20u,   /* PPUMASK = $0A: background, left 8 */
        0x4cu, 0x00u, 0x00u                  /* JMP loop (address patched below) */
    };
    // clang-format on
    /* Appended to the base boot for variant 2, replacing its final PPUMASK
       write and JMP. It inhibits the APU frame IRQ, waits for vblank so
       rendering turns on at a frame boundary (the scanline counter then starts
       at visible line 0 and the compare fires at the visible line it names),
       and enables the board's IRQ. */
    // clang-format off
    static const uint8_t irq_setup[] = {
        0xa9u, 0x40u, 0x8du, 0x17u, 0x40u,   /* LDA #$40; STA $4017: APU IRQ off */
        0xadu, 0x02u, 0x20u,                 /* LDA $2002 */
        0x10u, 0xfbu,                        /* BPL back to LDA $2002 */
        0xa9u, 0x0au, 0x8du, 0x01u, 0x20u,   /* LDA #$0A; STA $2001: rendering on */
        0xa9u, 0x64u, 0x8du, 0x03u, 0x52u,   /* LDA #100; STA $5203: compare */
        0xa9u, 0x80u, 0x8du, 0x04u, 0x52u,   /* LDA #$80; STA $5204: enable */
        0x58u,                               /* CLI */
        0x4cu, 0x00u, 0x00u                  /* JMP loop (address patched below) */
    };
    /* IRQ handler at CPU $FF20: acknowledge, shift the background by four
       pixels with a $2005 fine-X write, and count the entry in CPU RAM $10.
       A mid-frame $2006/$2007 palette write is not used because the PPU
       advances v between the address and data writes, so the data would not
       reach the palette. */
    static const uint8_t irq_handler[] = {
        0x48u,                               /* PHA */
        0xadu, 0x04u, 0x52u,                 /* LDA $5204: acknowledge */
        0xa9u, 0x04u, 0x8du, 0x05u, 0x20u,   /* LDA #$04; STA $2005: fine X 4 */
        0xa9u, 0x00u, 0x8du, 0x05u, 0x20u,   /* LDA #$00; STA $2005: Y 0 */
        0xe6u, 0x10u,                        /* INC $10: handler count */
        0x68u,                               /* PLA */
        0x40u                                /* RTI */
    };
    // clang-format on
    /* Appended to the base boot for variant 3, replacing its final JMP: a write
       to $5202 (vertical split bank), a register the bounded profile implements
       deterministically but leaves out of scope. The trace tool's negative
       control marks that register unexercised, so a fixture that touches it must
       be rejected. */
    // clang-format off
    static const uint8_t negative_write[] = {
        0xa9u, 0x5au, 0x8du, 0x02u, 0x52u   /* LDA #$5A; STA $5202 */
    };
    /* Variant 4's hash program, placed at CPU $FC00 so it has room before the
       $FF20 IRQ handler. It writes every claimed register once, waits for
       vblank, fills nametable 0 with a checker of tile 0 and tile 64 (CHR
       pages 3 and 4 through $5120/$5121), writes the palette, returns the
       scroll and control to zero, waits for vblank and enables rendering.
       $2001's 0-to-$0A transition clears the detector, so the IRQ is armed
       after it. The pulse tone keeps the audio hash non-silent. */
    // clang-format off
    static const uint8_t hash_boot[] = {
        0x78u,                               /* SEI */
        0xa9u, 0x40u, 0x8du, 0x17u, 0x40u,   /* LDA #$40; STA $4017: frame IRQ off */
        0xa9u, 0x02u, 0x8du, 0x00u, 0x51u,   /* LDA #$02; STA $5100: PRG mode 2 */
        0xa9u, 0x03u, 0x8du, 0x01u, 0x51u,   /* LDA #$03; STA $5101: CHR 1 KiB */
        0xa9u, 0x02u, 0x8du, 0x02u, 0x51u,   /* LDA #$02; STA $5102: protect 1 */
        0xa9u, 0x01u, 0x8du, 0x03u, 0x51u,   /* LDA #$01; STA $5103: protect 2 */
        0xa9u, 0x00u, 0x8du, 0x04u, 0x51u,   /* LDA #$00; STA $5104: ExRAM mode 0 */
        0xa9u, 0x00u, 0x8du, 0x05u, 0x51u,   /* LDA #$00; STA $5105: CIRAM 0 */
        0xa9u, 0x55u, 0x8du, 0x06u, 0x51u,   /* LDA #$55; STA $5106: fill tile */
        0xa9u, 0x01u, 0x8du, 0x07u, 0x51u,   /* LDA #$01; STA $5107: fill palette */
        0xa9u, 0x80u, 0x8du, 0x13u, 0x51u,   /* LDA #$80; STA $5113: PRG RAM bank */
        0xa9u, 0x81u, 0x8du, 0x14u, 0x51u,   /* LDA #$81; STA $5114: mode-3 window */
        0xa9u, 0x84u, 0x8du, 0x15u, 0x51u,   /* LDA #$84; STA $5115: 16 KiB bank 2 */
        0xa9u, 0x86u, 0x8du, 0x16u, 0x51u,   /* LDA #$86; STA $5116: bank 6 */
        0xa9u, 0x8fu, 0x8du, 0x17u, 0x51u,   /* LDA #$8F; STA $5117: bank 15 */
        0xa9u, 0x03u, 0x8du, 0x20u, 0x51u,   /* LDA #$03; STA $5120: page 3 */
        0xa9u, 0x04u, 0x8du, 0x21u, 0x51u,   /* STA $5121: page 4 */
        0xa9u, 0x05u, 0x8du, 0x22u, 0x51u,   /* STA $5122: page 5 */
        0xa9u, 0x06u, 0x8du, 0x23u, 0x51u,   /* STA $5123: page 6 */
        0xa9u, 0x07u, 0x8du, 0x24u, 0x51u,   /* STA $5124: page 7 */
        0xa9u, 0x08u, 0x8du, 0x25u, 0x51u,   /* STA $5125: page 8 */
        0xa9u, 0x09u, 0x8du, 0x26u, 0x51u,   /* STA $5126: page 9 */
        0xa9u, 0x0au, 0x8du, 0x27u, 0x51u,   /* STA $5127: page 10 */
        0xa9u, 0x0bu, 0x8du, 0x28u, 0x51u,   /* STA $5128: page 11 */
        0xa9u, 0x0cu, 0x8du, 0x29u, 0x51u,   /* STA $5129: page 12 */
        0xa9u, 0x0du, 0x8du, 0x2au, 0x51u,   /* STA $512A: page 13 */
        0xa9u, 0x0eu, 0x8du, 0x2bu, 0x51u,   /* STA $512B: page 14 */
        0xa9u, 0x00u, 0x8du, 0x30u, 0x51u,   /* LDA #$00; STA $5130: CHR upper */
        0xa9u, 0x64u, 0x8du, 0x03u, 0x52u,   /* LDA #$64; STA $5203: compare */
        0xa9u, 0x80u, 0x8du, 0x04u, 0x52u,   /* LDA #$80; STA $5204: IRQ enable */
        0xa9u, 0x07u, 0x8du, 0x05u, 0x52u,   /* LDA #$07; STA $5205: multiplicand */
        0xa9u, 0x09u, 0x8du, 0x06u, 0x52u,   /* LDA #$09; STA $5206: multiplier */
        0xadu, 0x02u, 0x20u,                 /* wait1: LDA $2002 */
        0x10u, 0xfbu,                        /* BPL wait1 */
        0xa9u, 0x20u, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $2000 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,
        0xa9u, 0x1eu, 0x8du, 0x00u, 0x00u,   /* LDA #30; STA $00: rows */
        0xa9u, 0x20u, 0x8du, 0x01u, 0x00u,   /* LDA #32; STA $01: columns */
        0xa5u, 0x00u,                        /* col: LDA $00 */
        0x45u, 0x01u,                        /* EOR $01 */
        0x29u, 0x01u,                        /* AND #$01 */
        0xf0u, 0x04u,                        /* BEQ tile0 */
        0xa9u, 0x40u,                        /* LDA #64: tile 64 */
        0xd0u, 0x02u,                        /* BNE store */
        0xa9u, 0x00u,                        /* tile0: LDA #0: tile 0 */
        0x8du, 0x07u, 0x20u,                 /* store: STA $2007 */
        0xc6u, 0x01u,                        /* DEC $01 */
        0xd0u, 0xebu,                        /* BNE col */
        0xc6u, 0x00u,                        /* DEC $00 */
        0xd0u, 0xe2u,                        /* BNE row */
        0xa9u, 0x23u, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $23C0: attributes */
        0xa9u, 0xc0u, 0x8du, 0x06u, 0x20u,
        0xa2u, 0x40u,                        /* LDX #64 */
        0xa9u, 0x00u,                        /* LDA #0 */
        0x8du, 0x07u, 0x20u,                 /* attr: STA $2007 */
        0xcau,                               /* DEX */
        0xd0u, 0xfau,                        /* BNE attr */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $3F00: palette */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,
        0xa9u, 0x0fu, 0x8du, 0x07u, 0x20u,   /* palette[0] = $0F */
        0xa9u, 0x00u, 0x8du, 0x07u, 0x20u,   /* palette[1] = $00 */
        0xa9u, 0x16u, 0x8du, 0x07u, 0x20u,   /* palette[2] = $16 */
        0xa9u, 0x2au, 0x8du, 0x07u, 0x20u,   /* palette[3] = $2A */
        0xa2u, 0x1cu,                        /* LDX #28: rest of palette */
        0xa9u, 0x00u,                        /* LDA #0 */
        0x8du, 0x07u, 0x20u,                 /* pal: STA $2007 */
        0xcau,                               /* DEX */
        0xd0u, 0xfau,                        /* BNE pal */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,   /* PPUADDR = $0000: scroll 0 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,
        0xa9u, 0x00u, 0x8du, 0x05u, 0x20u,   /* PPUSCROLL = 0 */
        0xa9u, 0x00u, 0x8du, 0x05u, 0x20u,
        0xa9u, 0x00u, 0x8du, 0x00u, 0x20u,   /* PPUCTRL = 0: background $0000 */
        0xadu, 0x02u, 0x20u,                 /* wait2: LDA $2002 */
        0x10u, 0xfbu,                        /* BPL wait2 */
        0xa9u, 0x0au, 0x8du, 0x01u, 0x20u,   /* PPUMASK = $0A: rendering on */
        0xa9u, 0x01u, 0x8du, 0x15u, 0x40u,   /* LDA #$01; STA $4015: pulse 1 */
        0xa9u, 0xbfu, 0x8du, 0x00u, 0x40u,   /* LDA #$BF; STA $4000: duty 2, vol 15 */
        0xa9u, 0x08u, 0x8du, 0x01u, 0x40u,   /* LDA #$08; STA $4001: sweep off */
        0xa9u, 0xfdu, 0x8du, 0x02u, 0x40u,   /* LDA #$FD; STA $4002: timer low */
        0xa9u, 0x08u, 0x8du, 0x03u, 0x40u,   /* LDA #$08; STA $4003: length, high */
        0x58u,                               /* CLI */
        0xadu, 0x02u, 0x20u,                 /* loop: LDA $2002 */
        0x10u, 0x0au,                        /* BPL no_vblank */
        0xa9u, 0x00u, 0x8du, 0x05u, 0x20u,   /* LDA #0; STA $2005: fine X 0 */
        0xa9u, 0x00u, 0x8du, 0x05u, 0x20u,   /* LDA #0; STA $2005: scroll Y 0 */
        0xe6u, 0x00u,                        /* no_vblank: INC $00 */
        0x4cu, 0x47u, 0xfdu                  /* JMP $FD47: the loop, literal */
    };
    // clang-format on
    /* Variant 5's boot-to-play program at CPU $E000, with the shared $FF20 IRQ
       handler. It fills nametable 0 with a uniform title, starts a pulse tone,
       and then reads the standard controller each vblank. A Start press (bit 3)
       turns rendering off, fills nametable 0 with a two-tile checker, arms the
       scanline IRQ at $5203 = 100 and re-enables rendering: that is the stage.
       In the stage the vblank scroll advances by two pixels each frame (an odd
       phase, so the IRQ's fixed four-pixel bottom-band shift never coincides
       with the top band), and Right or A adds 24 pixels. The loop waits for
       vblank, does the per-frame work, then waits for vblank to clear, so each
       frame runs exactly once. [NESdev Wiki "Controller reading code"; the
       same $4016 strobe/8-read sequence and bit order as the core's masks.] */
    // clang-format off
    static const uint8_t play_boot[] = {
        0x78u, /* $E000: SEI */
        0xa9u, 0x40u, /* $E001: LDA #$40 */
        0x8du, 0x17u, 0x40u, /* $E003: STA $4017 */
        0xa9u, 0x02u, /* $E006: LDA #$02 */
        0x8du, 0x00u, 0x51u, /* $E008: STA $5100  ; PRG mode 2 */
        0xa9u, 0x03u, /* $E00B: LDA #$03 */
        0x8du, 0x01u, 0x51u, /* $E00D: STA $5101  ; CHR 1KiB */
        0xa9u, 0x00u, /* $E010: LDA #$00 */
        0x8du, 0x04u, 0x51u, /* $E012: STA $5104  ; ExRAM mode 0 */
        0xa9u, 0x00u, /* $E015: LDA #$00 */
        0x8du, 0x05u, 0x51u, /* $E017: STA $5105  ; CIRAM 0 */
        0xa9u, 0x55u, /* $E01A: LDA #$55 */
        0x8du, 0x06u, 0x51u, /* $E01C: STA $5106  ; fill tile */
        0xa9u, 0x01u, /* $E01F: LDA #$01 */
        0x8du, 0x07u, 0x51u, /* $E021: STA $5107  ; fill palette */
        0xa9u, 0x81u, /* $E024: LDA #$81 */
        0x8du, 0x14u, 0x51u, /* $E026: STA $5114  ; window */
        0xa9u, 0x84u, /* $E029: LDA #$84 */
        0x8du, 0x15u, 0x51u, /* $E02B: STA $5115  ; 16K bank 2 */
        0xa9u, 0x86u, /* $E02E: LDA #$86 */
        0x8du, 0x16u, 0x51u, /* $E030: STA $5116  ; bank 6 */
        0xa9u, 0x8fu, /* $E033: LDA #$8F */
        0x8du, 0x17u, 0x51u, /* $E035: STA $5117  ; bank 15 */
        0xa9u, 0x03u, /* $E038: LDA #$03 */
        0x8du, 0x20u, 0x51u, /* $E03A: STA $5120  ; page 3 */
        0xa9u, 0x04u, /* $E03D: LDA #$04 */
        0x8du, 0x21u, 0x51u, /* $E03F: STA $5121  ; page 4 */
        0xa9u, 0x05u, /* $E042: LDA #$05 */
        0x8du, 0x22u, 0x51u, /* $E044: STA $5122  ; page 5 */
        0xa9u, 0x06u, /* $E047: LDA #$06 */
        0x8du, 0x23u, 0x51u, /* $E049: STA $5123  ; page 6 */
        0xa9u, 0x07u, /* $E04C: LDA #$07 */
        0x8du, 0x24u, 0x51u, /* $E04E: STA $5124  ; page 7 */
        0xa9u, 0x08u, /* $E051: LDA #$08 */
        0x8du, 0x25u, 0x51u, /* $E053: STA $5125  ; page 8 */
        0xa9u, 0x09u, /* $E056: LDA #$09 */
        0x8du, 0x26u, 0x51u, /* $E058: STA $5126  ; page 9 */
        0xa9u, 0x0au, /* $E05B: LDA #$0A */
        0x8du, 0x27u, 0x51u, /* $E05D: STA $5127  ; page 10 */
        0xa9u, 0x0bu, /* $E060: LDA #$0B */
        0x8du, 0x28u, 0x51u, /* $E062: STA $5128  ; page 11 */
        0xa9u, 0x0cu, /* $E065: LDA #$0C */
        0x8du, 0x29u, 0x51u, /* $E067: STA $5129  ; page 12 */
        0xa9u, 0x0du, /* $E06A: LDA #$0D */
        0x8du, 0x2au, 0x51u, /* $E06C: STA $512A  ; page 13 */
        0xa9u, 0x0eu, /* $E06F: LDA #$0E */
        0x8du, 0x2bu, 0x51u, /* $E071: STA $512B  ; page 14 */
        0xa9u, 0x00u, /* $E074: LDA #$00 */
        0x8du, 0x30u, 0x51u, /* $E076: STA $5130  ; CHR upper */
        0xa9u, 0x00u, /* $E079: LDA #$00 */
        0x85u, 0x01u, /* $E07B: STA $01  ; state=0 */
        0xa9u, 0x01u, /* $E07D: LDA #$01 */
        0x85u, 0x02u, /* $E07F: STA $02  ; scroll=1 (odd) */
        0xa9u, 0x20u, /* $E081: LDA #$20 */
        0x8du, 0x06u, 0x20u, /* $E083: STA $2006 */
        0xa9u, 0x00u, /* $E086: LDA #$00 */
        0x8du, 0x06u, 0x20u, /* $E088: STA $2006 */
        0xa2u, 0x04u, /* $E08B: LDX #4 */
        0xa0u, 0x00u, /* $E08D: LDY #0 */
        0xa9u, 0x00u, /* $E08F: LDA #$00 */
        0x8du, 0x07u, 0x20u, /* $E091: STA $2007 */
        0xc8u, /* $E094: INY */
        0xd0u, 0xfau, /* $E095: BNE title_fill */
        0xcau, /* $E097: DEX */
        0xd0u, 0xf7u, /* $E098: BNE title_fill */
        0xa9u, 0x23u, /* $E09A: LDA #$23 */
        0x8du, 0x06u, 0x20u, /* $E09C: STA $2006 */
        0xa9u, 0xc0u, /* $E09F: LDA #$C0 */
        0x8du, 0x06u, 0x20u, /* $E0A1: STA $2006 */
        0xa2u, 0x40u, /* $E0A4: LDX #64 */
        0xa9u, 0x00u, /* $E0A6: LDA #$00 */
        0x8du, 0x07u, 0x20u, /* $E0A8: STA $2007 */
        0xcau, /* $E0AB: DEX */
        0xd0u, 0xfau, /* $E0AC: BNE title_attr */
        0xa9u, 0x3fu, /* $E0AE: LDA #$3F */
        0x8du, 0x06u, 0x20u, /* $E0B0: STA $2006 */
        0xa9u, 0x00u, /* $E0B3: LDA #$00 */
        0x8du, 0x06u, 0x20u, /* $E0B5: STA $2006 */
        0xa9u, 0x0fu, /* $E0B8: LDA #$0F */
        0x8du, 0x07u, 0x20u, /* $E0BA: STA $2007 */
        0xa9u, 0x00u, /* $E0BD: LDA #$00 */
        0x8du, 0x07u, 0x20u, /* $E0BF: STA $2007 */
        0xa9u, 0x16u, /* $E0C2: LDA #$16 */
        0x8du, 0x07u, 0x20u, /* $E0C4: STA $2007 */
        0xa9u, 0x2au, /* $E0C7: LDA #$2A */
        0x8du, 0x07u, 0x20u, /* $E0C9: STA $2007 */
        0xa2u, 0x1cu, /* $E0CC: LDX #28 */
        0xa9u, 0x00u, /* $E0CE: LDA #$00 */
        0x8du, 0x07u, 0x20u, /* $E0D0: STA $2007 */
        0xcau, /* $E0D3: DEX */
        0xd0u, 0xfau, /* $E0D4: BNE title_pal */
        0xa9u, 0x00u, /* $E0D6: LDA #$00 */
        0x8du, 0x06u, 0x20u, /* $E0D8: STA $2006 */
        0xa9u, 0x00u, /* $E0DB: LDA #$00 */
        0x8du, 0x06u, 0x20u, /* $E0DD: STA $2006 */
        0xa9u, 0x00u, /* $E0E0: LDA #$00 */
        0x8du, 0x05u, 0x20u, /* $E0E2: STA $2005 */
        0xa9u, 0x00u, /* $E0E5: LDA #$00 */
        0x8du, 0x05u, 0x20u, /* $E0E7: STA $2005 */
        0xa9u, 0x00u, /* $E0EA: LDA #$00 */
        0x8du, 0x00u, 0x20u, /* $E0EC: STA $2000 */
        0xadu, 0x02u, 0x20u, /* $E0EF: LDA $2002 */
        0x10u, 0xfbu, /* $E0F2: BPL wait_vblank */
        0xa9u, 0x0au, /* $E0F4: LDA #$0A */
        0x8du, 0x01u, 0x20u, /* $E0F6: STA $2001  ; rendering on */
        0xa9u, 0x01u, /* $E0F9: LDA #$01 */
        0x8du, 0x15u, 0x40u, /* $E0FB: STA $4015 */
        0xa9u, 0xbfu, /* $E0FE: LDA #$BF */
        0x8du, 0x00u, 0x40u, /* $E100: STA $4000 */
        0xa9u, 0x08u, /* $E103: LDA #$08 */
        0x8du, 0x01u, 0x40u, /* $E105: STA $4001 */
        0xa9u, 0xfdu, /* $E108: LDA #$FD */
        0x8du, 0x02u, 0x40u, /* $E10A: STA $4002 */
        0xa9u, 0x08u, /* $E10D: LDA #$08 */
        0x8du, 0x03u, 0x40u, /* $E10F: STA $4003 */
        0x58u, /* $E112: CLI */
        0xadu, 0x02u, 0x20u, /* $E113: loop: LDA $2002 */
        0x10u, 0xfbu, /* $E116: BPL loop */
        0x20u, 0x59u, 0xe1u, /* $E118: JSR read_controller */
        0xa5u, 0x01u, /* $E11B: LDA $01  ; state */
        0xd0u, 0x16u, /* $E11D: BNE stage */
        0xa5u, 0x03u, /* $E11F: LDA $03  ; buttons */
        0x29u, 0x08u, /* $E121: AND #$08  ; Start */
        0xf0u, 0x03u, /* $E123: BEQ title_scroll */
        0x20u, 0x72u, 0xe1u, /* $E125: JSR enter_stage */
        0xa9u, 0x00u, /* $E128: LDA #$00 */
        0x8du, 0x05u, 0x20u, /* $E12A: STA $2005 */
        0xa9u, 0x00u, /* $E12D: LDA #$00 */
        0x8du, 0x05u, 0x20u, /* $E12F: STA $2005 */
        0x4cu, 0x50u, 0xe1u, /* $E132: JMP wait_clear */
        0xa5u, 0x03u, /* $E135: stage: LDA $03  ; buttons */
        0x29u, 0x81u, /* $E137: AND #$81  ; Right|A */
        0xf0u, 0x07u, /* $E139: BEQ stage_scroll */
        0xa5u, 0x02u, /* $E13B: LDA $02  ; scroll */
        0x18u, /* $E13D: CLC */
        0x69u, 0x18u, /* $E13E: ADC #24 */
        0x85u, 0x02u, /* $E140: STA $02 */
        0xa5u, 0x02u, /* $E142: stage_scroll: LDA $02 */
        0x8du, 0x05u, 0x20u, /* $E144: STA $2005 */
        0xa9u, 0x00u, /* $E147: LDA #$00 */
        0x8du, 0x05u, 0x20u, /* $E149: STA $2005 */
        0xe6u, 0x02u, /* $E14C: INC $02  ; advance by 2 */
        0xe6u, 0x02u, /* $E14E: INC $02 */
        0xadu, 0x02u, 0x20u, /* $E150: wait_clear: LDA $2002 */
        0x30u, 0xfbu, /* $E153: BMI wait_clear */
        0xa9u, 0xffu, /* $E155: LDA #$FF */
        0xd0u, 0xbau, /* $E157: BNE loop */
        0xa9u, 0x01u, /* $E159: read_controller: LDA #$01 */
        0x8du, 0x16u, 0x40u, /* $E15B: STA $4016  ; strobe high */
        0x4au, /* $E15E: LSR A */
        0x8du, 0x16u, 0x40u, /* $E15F: STA $4016  ; strobe low */
        0xa9u, 0x00u, /* $E162: LDA #$00 */
        0x85u, 0x03u, /* $E164: STA $03  ; buttons=0 */
        0xa2u, 0x08u, /* $E166: LDX #$08 */
        0xadu, 0x16u, 0x40u, /* $E168: rc_loop: LDA $4016 */
        0x4au, /* $E16B: LSR A */
        0x66u, 0x03u, /* $E16C: ROR $03: first read (A) to bit 0, Right to bit 7 */
        0xcau, /* $E16E: DEX */
        0xd0u, 0xf7u, /* $E16F: BNE rc_loop */
        0x60u, /* $E171: RTS */
        0xa9u, 0x00u, /* $E172: enter_stage: LDA #$00 */
        0x8du, 0x01u, 0x20u, /* $E174: STA $2001  ; rendering off */
        0xa9u, 0x20u, /* $E177: LDA #$20 */
        0x8du, 0x06u, 0x20u, /* $E179: STA $2006 */
        0xa9u, 0x00u, /* $E17C: LDA #$00 */
        0x8du, 0x06u, 0x20u, /* $E17E: STA $2006 */
        0xa9u, 0x1eu, /* $E181: LDA #30 */
        0x85u, 0x00u, /* $E183: STA $00  ; rows */
        0xa9u, 0x20u, /* $E185: es_row: LDA #32 */
        0x85u, 0x04u, /* $E187: STA $04  ; cols */
        0xa5u, 0x00u, /* $E189: es_col: LDA $00 */
        0x45u, 0x04u, /* $E18B: EOR $04 */
        0x29u, 0x01u, /* $E18D: AND #$01 */
        0xf0u, 0x04u, /* $E18F: BEQ es_tile0 */
        0xa9u, 0x40u, /* $E191: LDA #64 */
        0xd0u, 0x02u, /* $E193: BNE es_store */
        0xa9u, 0x00u, /* $E195: es_tile0: LDA #0 */
        0x8du, 0x07u, 0x20u, /* $E197: es_store: STA $2007 */
        0xc6u, 0x04u, /* $E19A: DEC $04 */
        0xd0u, 0xebu, /* $E19C: BNE es_col */
        0xc6u, 0x00u, /* $E19E: DEC $00 */
        0xd0u, 0xe3u, /* $E1A0: BNE es_row */
        0xa9u, 0x23u, /* $E1A2: LDA #$23 */
        0x8du, 0x06u, 0x20u, /* $E1A4: STA $2006 */
        0xa9u, 0xc0u, /* $E1A7: LDA #$C0 */
        0x8du, 0x06u, 0x20u, /* $E1A9: STA $2006 */
        0xa2u, 0x40u, /* $E1AC: LDX #64 */
        0xa9u, 0x00u, /* $E1AE: LDA #$00 */
        0x8du, 0x07u, 0x20u, /* $E1B0: es_attr: STA $2007 */
        0xcau, /* $E1B3: DEX */
        0xd0u, 0xfau, /* $E1B4: BNE es_attr */
        0xa9u, 0x64u, /* $E1B6: LDA #100 */
        0x8du, 0x03u, 0x52u, /* $E1B8: STA $5203  ; compare */
        0xa9u, 0x80u, /* $E1BB: LDA #$80 */
        0x8du, 0x04u, 0x52u, /* $E1BD: STA $5204  ; IRQ enable */
        0xa9u, 0x01u, /* $E1C0: LDA #$01 */
        0x85u, 0x01u, /* $E1C2: STA $01  ; state=1 */
        0xa9u, 0x0au, /* $E1C4: LDA #$0A */
        0x8du, 0x01u, 0x20u, /* $E1C6: STA $2001  ; rendering on */
        0x60u, /* $E1C9: RTS */
    };
    // clang-format on
    uint8_t boot_image[sizeof boot + sizeof irq_setup + sizeof negative_write];
    const uint8_t *boot_bytes = boot;
    size_t boot_len = sizeof boot;
    struct ines_spec spec;
    size_t size;
    uint8_t *prg;
    uint8_t *chr;
    uint16_t loop;
    uint8_t *loop_operand;
    uint32_t chr_pages;
    size_t expected;
    uint16_t boot_addr = 0xfe00u;

    if (variant > 5u)
        return 0u;
    if (variant == 4u) {
        boot_bytes = hash_boot;
        boot_len = sizeof hash_boot;
        boot_addr = 0xfc00u;
    } else if (variant == 5u) {
        boot_bytes = play_boot;
        boot_len = sizeof play_boot;
        boot_addr = 0xe000u;
    }
    chr_pages = variant == 1u ? 512u : 128u;
    expected = 16u + MMC5_PRG_SIZE + (size_t)chr_pages * MMC5_PAGE_1K;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 8u;
    spec.chr_8k = (uint8_t)(chr_pages / 8u);
    spec.nes2 = nes2;
    spec.mapper = 5u;
    spec.submapper = 0u;
    spec.reset_vector = boot_addr;
    spec.nmi_vector = boot_addr;
    spec.irq_vector = (variant == 2u || variant == 4u || variant == 5u) ? 0xff20u : boot_addr;
    size = ines_build(out, cap, &spec);
    if (size != expected)
        return 0u;

    if (variant == 2u) {
        memcpy(boot_image, boot, sizeof boot - 8u);
        memcpy(boot_image + sizeof boot - 8u, irq_setup, sizeof irq_setup);
        boot_bytes = boot_image;
        boot_len = sizeof boot - 8u + sizeof irq_setup;
    } else if (variant == 3u) {
        const size_t at = sizeof boot - 3u + sizeof negative_write;
        memcpy(boot_image, boot, sizeof boot - 3u);
        memcpy(boot_image + sizeof boot - 3u, negative_write, sizeof negative_write);
        boot_image[at] = 0x4cu; /* JMP loop, patched below */
        boot_image[at + 1u] = 0x00u;
        boot_image[at + 2u] = 0x00u;
        boot_bytes = boot_image;
        boot_len = at + 3u;
    }

    /* PRG: 128 pages of 1 KiB, page p filled with 0x10 + p. */
    prg = out + 16u;
    for (unsigned page = 0u; page < 128u; ++page)
        memset(prg + (size_t)page * MMC5_PAGE_1K, (int)(0x10u + page), MMC5_PAGE_1K);

    /* CHR: chr_pages of 1 KiB. Byte 0 carries 0x40 + (page & $3F), byte 1
       carries page >> 6; every other byte is 0x80. */
    chr = prg + MMC5_PRG_SIZE;
    for (uint32_t page = 0u; page < chr_pages; ++page) {
        uint8_t *p = chr + (size_t)page * MMC5_PAGE_1K;
        memset(p, 0x80, MMC5_PAGE_1K);
        p[0] = (uint8_t)(0x40u + (page & 0x3fu));
        p[1] = (uint8_t)(page >> 6);
    }

    memcpy(prg + 15u * MMC5_BANK_8K + (size_t)(boot_addr - 0xe000u), boot_bytes, boot_len);
    loop_operand = prg + 15u * MMC5_BANK_8K + (size_t)(boot_addr - 0xe000u) + boot_len - 2u;
    /* The base, split and negative programs end in a self-jump, so the loop
       address is the JMP itself. The hash program's loop starts earlier and
       its final JMP names $FD47 literally; the boot-to-play program uses
       relative branches and ends in RTS, so neither is patched. */
    if (variant != 4u && variant != 5u) {
        loop = (uint16_t)(boot_addr + boot_len - 3u);
        loop_operand[0] = (uint8_t)loop;
        loop_operand[1] = (uint8_t)(loop >> 8u);
    }
    if (variant == 2u || variant == 4u || variant == 5u)
        memcpy(prg + 15u * MMC5_BANK_8K + 0x1f20u, irq_handler, sizeof irq_handler);
    /* The vectors are written last so they always win over the markers. */
    {
        const uint16_t vectors[3] = {boot_addr, boot_addr,
                                     (variant == 2u || variant == 4u || variant == 5u) ? 0xff20u
                                                                                       : boot_addr};
        for (unsigned i = 0u; i < 3u; ++i) {
            prg[MMC5_PRG_SIZE - 6u + 2u * i] = (uint8_t)(vectors[i] & 0xffu);
            prg[MMC5_PRG_SIZE - 5u + 2u * i] = (uint8_t)(vectors[i] >> 8u);
        }
    }
    return size;
}

#endif /* NESTURBATOR_TESTS_MMC5_FIXTURE_H */
