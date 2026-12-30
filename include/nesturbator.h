/*
 * nesturbator: a NES emulator core in C.
 *
 * This is the one public header. It includes only <stdint.h> and <stddef.h>
 * and compiles as C17 and as C++.
 *
 * Conventions (fixed; later releases only append):
 *
 * - Functions and types start with nesturbator_, macros and constants with
 *   NESTURBATOR_. The instance is opaque.
 * - Every struct that crosses the boundary starts with a uint32_t size field,
 *   which the caller sets to sizeof the struct it compiled against.
 *   - Input structs: a size of 0, or below the struct's first released size,
 *     gives NESTURBATOR_ERR_STRUCT_SIZE. A size larger than this library's
 *     struct is accepted only if every byte past this library's struct is
 *     zero; otherwise NESTURBATOR_ERR_STRUCT_SIZE.
 *   - Output structs: the library writes min(size, its own sizeof) bytes and
 *     leaves the size field holding the caller's value.
 *   - The caller zeroes the whole struct with memset before setting any
 *     field, so its padding and any bytes a newer header appends are zero.
 *     A brace or designated initialiser, or a struct copy, does not zero
 *     padding. This is what lets a struct from a newer header pass the
 *     larger-size check of an older library.
 * - Struct fields are fixed-width integers and pointers only.
 * - Status codes have fixed values and are only ever appended.
 * - An error status changes no state. NESTURBATOR_STOP_JAM is a latched stop
 *   condition and leaves the CPU stopped at its JAM opcode.
 * - NESTURBATOR_ABI_VERSION rises only on a breaking change to this header.
 *   Appending functions, struct fields or status codes does not raise it.
 *   The library version (NESTURBATOR_VERSION_*) is separate from it.
 */
#ifndef NESTURBATOR_H
#define NESTURBATOR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Library release version of this header. The values identify the build and
   do not change emulated output. Release tooling changes only the numbers,
   without realigning neighbouring comments. This narrow formatting guard
   preserves formatting when a version component gains a digit. */
/* clang-format off */
#define NESTURBATOR_VERSION_MAJOR 0 /* x-release-please-major */
#define NESTURBATOR_VERSION_MINOR 1 /* x-release-please-minor */
#define NESTURBATOR_VERSION_PATCH 55 /* x-release-please-patch */
/* clang-format on */

/* Binary interface number. nesturbator_create refuses a config whose abi
   field differs from the library's. A shared library's SOVERSION equals it. */
#define NESTURBATOR_ABI_VERSION 1

/* Raised whenever emulated behaviour changes the frame or audio output for
   the same inputs. Revision 29 records the PAL mapper-5 (MMC5) admission
   that first shipped in an earlier release without a revision change: every
   revision-28 release wrote the same byte, and a load records this byte
   without comparing it. NTSC output is unchanged.
   Revision 28 adds the bounded NTSC MMC5 board (mapper 5):
   all four PRG modes, all four CHR modes with 1 KiB pages and the 8x16 split,
   the $5105 nametable map with CIRAM, ExRAM and fill, the $5C00-$5FFF ExRAM
   window, PRG RAM protect, the multiplier, the scanline IRQ with every
   documented clear condition, the split registers, and its save-state block.
   Revision 27 blanks PAL output's top scanline and the two outer pixels of every
   line to palette entry 0x0F, independent of the backdrop, while NTSC output is unchanged
   (NESdev Overscan; its PAL border wording rests on NESdev BBS threads rather than hardware
   documentation, so it is the best available statement, not a measured spec).
   Revision 26 adds explicit FC-GMK banking, cycle-counted IRQ and expansion
   audio. Revision 25 gates regular PAL DMC halts on opcode and interrupt-entry SYNC
   reads. Revision 24 adds opt-in PAL admission and integer PAL CPU, PPU and APU timing. Deferred
   PAL PPU address writes step complete ten-tick dots. NTSC frame and PCM behavior stays fixed.
   Revision 23 changes rendering-time $2007 reads. The old buffer is returned immediately outside
   palette space. AccuracyCoin's own text and key place the buffer load four dots after the CPU read
   ends; NESdev gives no cycle count. The load uses the fetch byte on a read dot. On an address dot,
   the ALE latch keeps the prior pin byte and a memory read fills the buffer. The ROM describes this
   result, while its author is unsure why it occurs. This model increments coarse X and Y at the
   load. Rendering-time writes stay immediate as a deliberate limit. Revision 22 draws sprites with
   eight output units whose counters keep counting while rendering is off, whose pattern bits hold
   while rendering is off, and which re-arm at dot 339 only while rendering is on. The pre-render
   line neither clears nor evaluates secondary OAM: its sprite fetch loads whatever secondary OAM
   holds, range-testing it on the low eight bits of the line without wrapping, so line 0 can show a
   stale sprite but not a hidden Y=$FF one; dot 65 of every rendering line clears the sprite-zero
   flag, so a stale flag cannot make a hit. A $2004 read on dots 65-256 of the pre-render line
   returns the secondary-OAM byte at the counter (a model choice: no source states it). On an odd
   frame the skipped dot 340 leaves every unit drawing at dot 1 of line 0, so each unit's first
   pixel is drawn at x=0 and its other seven pixels stay where they are (NESdev forum t=26291,
   Fiskbit, 9 and 12 Oct 2025). The AccuracyCoin ROM's own comment says those seven pixels shift
   left by one pixel; the two sources disagree, no AccuracyCoin row tells them apart, and the
   forum's hardware analysis is followed (residual uncertainty). Revision 21 keeps sprite evaluation
   walking primary OAM after all 64 entries, reading secondary OAM and writing nothing, and tests
   each Y against the current line. It clears secondary OAM one byte at a time on dots 1-64, leaves
   a missed Y in it, steps the ninth-sprite search's sprite index and byte offset together without
   carry, realigns that search after the third overflow read when that byte is out of range (an
   assumption), drops bits 2-4 of attribute bytes on their way into secondary OAM, and sets no
   sprite overflow flag on a line with rendering disabled. It also returns from a $2004 read while
   rendering, on visible lines and the pre-render line, $FF on dots 1-64, the sprite evaluation bus
   byte on dots 65-256, the fetched sprite's secondary-OAM byte on dots 257-320 (Y, tile,
   attributes, then X for five dots) and the byte at the secondary-OAM address on dots 321-340 and
   dot 0; with rendering off, and on lines 240-260, the read returns primary OAM at OAMADDR with
   attribute bits 2-4 zero. A $2004 write while rendering, from the CPU or from OAM DMA, stores
   nothing and sets OAMADDR to (OAMADDR + 4) & 0xfc. Evaluation takes OAMADDR once, at dot 65: a
   later change does not move the walk, and OAMADDR does not follow it (a limit of this model). The
   sprite fetch range-tests whatever secondary OAM holds, so if rendering goes off during the clear,
   the secondary-OAM bytes it had not reached are range-tested and drawn (revision 22; source:
   NESdev forum t=26291, with the uncertainty that no console test of a partial clear is known;
   revision 21 dropped them as a model choice). An empty slot's dummy pattern fetch takes its row
   from secondary OAM, where the first empty slot holds sprite 63's Y; in 8x16 mode it can read tile
   $FE, which a board such as the MMC2 sees. Secondary OAM powers on holding $FF (the real power-on
   contents are undocumented, so this follows what the clear writes): rendering first enabled during
   the first vblank draws nothing on line 0 and, in 8x16 mode, fetches tile $FF on the first
   pre-render line, so an MMC3 sees the A12 rise there. A soft reset leaves secondary OAM alone. OAM
   corruption. Turning rendering off on a visible line or the pre-render line leaves a pending OAM
   corruption: on the first rendering dot after it is back on, OAM row 0 (bytes 0-7) is copied over
   OAM row seed and secondary-OAM byte 0 over byte seed, once. The seed is the secondary-OAM address
   counter when the delayed $2001 change lands, counting the landing dot's own step (alignments 1
   and 2, with the three-dot delay: a write on dot 7 lands on dot 10 and corrupts row 5, and
   AccuracyCoin lists rows 3, 4 and 5 for landing dots 7, 9 and 10). In dots 1-64 it is the clear's
   address (0 on dot 1, one more on each even dot); in dots 65-256 that
   address rounded up to a multiple of 4 (a copy on the landing dot itself
   is not counted, an inference with no source); in dots 257-320 the fetch
   loop's address; in dots 321-340 and 0 the plain address, which is 0, so
   nothing changes (recalled on NESdev forum t=24239, low-medium
   confidence). The source row is row 0 in every band, as the AccuracyCoin
   comment says; the NESdev Errata says "OAM1ADDR row", which differs only
   past row 0 in dots 65-256, and no row asserts it. A change in vblank, a
   change that is undone inside the three-dot delay, and the instant of the
   disable corrupt nothing, and a soft reset clears a pending corruption.
   OAMADDR and palette memory are not changed by it, and no $2003-write
   corruption is modelled. AccuracyCoin's OAM Corruption reports 0x01, but the
   ROM exercises only landing dots 7, 9 and 10, so every other landing dot,
   the rest of the dots 1-64 band and all of the later bands included, rests on
   the notes above and is an inference. The owned tests compare the core with a
   model written from the same notes, so they catch a slip in the code and
   cannot tell a wrong inference from a right one.
   Save states made by earlier releases (state format 10 and older) do not load.
   Revision 20 drops the reg & (H + 1) AND from the
   five unstable SH* stores when DMC DMA or the one-shot aborted halt stalls the dummy read, storing
   the register value while the page-cross high byte stays reg & (H + 1); the halt is recorded in
   the serialized halted_in_read field and cleared at the start of every read. The released v16 bus
   behavior is the external open-bus latch beside the separate internal data-bus latch, the $4015
   internal-only read, the DMA source-read split (an OAM source read drives both latches while a DMC
   memory get drives only the external latch), parked-address APU register activation, the
   $4016/$4017 PUT-phase controller strobe, and the five unstable SH* stores including the RDY halt
   recorded in halted_in_read. Revision 19 splits the CPU's external open-bus latch from a
   serialized internal data-bus latch: a $4015 read returns the APU status on the internal bus
   without driving the external bus, every other CPU read and every CPU write drives both latches,
   an OAM DMA source read drives both latches so a following $4015 activation takes its open-bus bit
   5 from the fetched byte, and a DMC memory get drives only the external latch so the internal
   latch keeps the parked read's value. Both OAM and DMC DMA derive APU register activation from the
   parked CPU address and the source address's low five bits, and the controller shift register
   latches on the bit-0-high $4016 write only when it lands on the APU PUT phase. These changes
   alter the frames of programs that observe open bus around $4015-$4017 or DMA. Revision 18 keeps
   the 8 KiB PRG RAM of an iNES 1 mapper 4 image always enabled and writable and ignores the $A001
   enable and write-protect bits for iNES 1 only, while NES 2-format MMC3 keeps exact gating; this
   changes the frames of iNES 1 mapper 4 programs that write $A001. Revision 17 corrects bounded
   sprite evaluation: the primary OAM walk re-tests the copied X byte and applies the exact
   full-OAM2 carry, a five-bit secondary-OAM address counter counts copied bytes and fetch offsets,
   and its overflow latch freezes fetches on OAM2[0]. It also models the documented $2001
   rendering-enable effect delay of three dots, and a rendering-active $2004 read during dots
   321-340 returns the secondary-OAM byte at that address. These changes alter the frames of
   programs that rely on misaligned OAM, frozen secondary-OAM increments or a mid-line rendering
   toggle. Revision 16 re-derives the DMC reader-stop window from the
   continuous-silent-cycle output unit: a stop one CPU clock before the reload
   boundary pre-arms the ordinary four-cycle PUT reload instead of cancelling
   it, and only a write whose own cycle is the abort's halt clock suppresses
   the two-or-three-clock aborted halt. Revision 15 drives the OAM DMA arbiter's source and
   destination slots from the global APU get/put phase. It removes the
   locally started OAM alternation and the tick-parity alignment, so a DMC
   request that lands during the transfer no longer shifts the transfer by a
   half cycle; the one-cycle OAM halt, the DMC-get-steals-an-OAM-get rule and
   the realigning idle put are unchanged (HWC.01 rev 23450).
   Revision 11 corrects DMC DMA during OAM DMA: a DMC memory
   get takes an OAM get slot and OAM spends the following put aligning, so an
   interior overlap costs two cycles, or one or three when the request lands
   on the last OAM accesses, instead of a full independent steal. Every OAM
   byte is still read and written once and in order (HWC.01 rev 23450).
   Revision 10 adds the bounded NTSC MMC2 profile. Revision 9
   retains an accepted IRQ at the instruction's
   hardware poll point, using the old I flag for CLI, SEI and PLP. Branches
   preserve their first poll across later cycles and add the page-cross poll;
   a captured acceptance survives later source clearing until entry arbitration.
   NMI wins that shared entry event; a held IRQ can be accepted again after RTI
   restores I (HWC.02). Post-vector-choice NMI inputs remain unrecognized
   candidates until held through the first handler opening; released pulses in
   that inhibited window are missed (Visual6502 Interrupt Hijacking).
   Revision 8 captures the derived PPU NMI line at CPU bus
   clock seams, then services a request only after the instruction's CPU poll
   (including branch-specific poll cycles); a captured request survives later
   line deassertion. A $2002 read samples vblank bit 7 at M2 rise and sprite
   bits 6/5 at M2 fall; a flag raised between those samples appears in the
   returned status byte. PPUCTRL disable and the pre-render clear lower the
   live NMI line without revoking an already captured request. IRQ retains its
   close-edge level separately from the live line before the instruction poll,
   preserving MMC3 timing at tied PPU transitions.
   Revision 7 clears OAMADDR on dots 257-320 while rendering and
   starts sprite evaluation at OAMADDR, with the sprite found on the dot-66 read
   acting as sprite 0, which changes the frames of programs that leave OAMADDR
   nonzero while rendering. Revision 14 restores the DMC output unit's
   continuous silent eight-bit cycles: silence gates the DAC, not the bit
   counter, so an empty sample buffer no longer shifts the reload boundary. A
   byte fetched by a DMC memory get is not visible to the immediately
   following output edge; it feeds the next byte cycle. A non-looping last byte
   fetched by the standalone or OAM-overlap get then schedules the same
   one-shot aborted halt an explicit stop does, fetches no phantom second byte
   and keeps the DMC IRQ, while the early-G ordering keeps a freshly fetched
   byte out of the immediately following output edge so the pinned Loop3
   offsets 8/9 stay 0. Revision 13 adds the
   DMC sample-fetch split address
   decode: the APU register select takes address bits 4-0 from the DMA fetch
   address and bits 15-5 from the parked CPU address, so a fetch ending $15-$17
   hits $4015-$4017 while the CPU is parked in $4000-$401F. Reading $4015
   clears the frame IRQ without driving the external bus; $4016/$4017 clock one
   controller and merge the fetched byte's D5-D7 into the open bus. Revision 12
   adds the DMC one-shot aborted halt: a stop two or three CPU clocks before the
   reload boundary leaves one halted read with no sample fetch, and only a write
   whose own cycle is the halt clock suppresses it. Revision 6 is the PPUCTRL NMI edge: a $2000
   write raises an NMI only when bit 7 changes from 0 to 1 while the vblank flag is set, so a game
   that rewrites $2000 inside its NMI handler no longer re-enters NMI. Revision 5 was the PPU fetch
   pipeline. Revision 30 adds the latch-board profiles, for mappers 11, 66, 79 and 87.
   Revision 31 adds the Japanese boards: mapper 23's VRC2/VRC4 banking, its
   latch-versus-RAM priority and its VRC4 IRQ, and mapper 33's TC0190 banking.
   Revision 32 adds the boards for mappers 37, 47, 69 (the default FME-7 board), 71, 118 and 119,
   and a board reset step that runs at console reset: mappers 37 and 47 return to their first block.
   It also shows the palette entry at v, not entry 0, while background and sprites are both off
   and v points into palette memory, which changes the frames of programs that stop rendering with
   v left there. */
#define NESTURBATOR_BEHAVIOUR_REVISION 32

/* The layout of the bytes nesturbator_save_state writes, and the only layout
   nesturbator_load_state reads. Any other version is refused with
   NESTURBATOR_ERR_STATE_FORMAT; there is no converter. Saved-state and battery-RAM bytes are the
   same for 32-bit and 64-bit builds. Before the first release that contains
   save states it stays 1 and the layout may change. After that release, any change to the state
   bytes (a field added, removed, reordered or resized, or its meaning changed) raises it in the
   same commit. Version 3 records the CPU's sampled NMI-line, captured-request and instruction-poll
   histories, retained close-edge IRQ level, accepted IRQ history, and the CPU entry origin,
   next unperformed bus action, selected vector pair and partial vector-low byte. Version 4 adds
   MMC2's eight bounded selector, mirror and latch bytes. Version 5 adds the DMC's one-shot
   aborted-halt countdown: 0 inactive, or 1 through 3 future CPU clocks until a single halted read
   with no sample fetch. Version 6 adds the DMC output unit's latched silence meaning for the
   current eight-bit cycle, so a save taken mid-byte resumes the same audible or silent action.
   Version 7 adds the five-bit secondary-OAM address counter and its overflow latch, and the
   pending $2001 mask and its three-dot effect countdown, so a save taken during sprite evaluation
   or a rendering-enable transition resumes the same counter, latch and pending mask.
   Version 8 adds the serialized internal data-bus latch beside the external open-bus latch, so a
   save taken between a $4015 read and the next external bus drive resumes both latch values.
   Version 9 adds the sprite evaluation done flag and drops the stored evaluation target line.
   Version 10 replaces the per-slot sprite arrays with eight packed sprite output units (pattern
   bits, start counter and halted flag per unit) and adds two fields: spr_skip (the dot-340
   skip pixel pending on line 0) and corrupt (the pending OAM corruption, bit 7 and a
   five-bit seed). Version 11 adds dp_wait (0 to 5 dots) and fetch_byte for
   the pending data-port buffer load, which can resume with rendering on or
   off. Version 12 adds PAL region identity and the unread PCM queue. Version 13 adds the
   explicit board identity and the FC-GMK bank, IRQ and PSG state. Version 14 adds the
   bounded MMC5 register block, its scanline-detector transient state and the 1 KiB
   ExRAM. Version 15 adds the latch byte for mappers 11, 66, 79 and 87. Version 16 adds the
   mapper 23 and mapper 33 registers: mapper 23's two 5-bit PRG banks, eight 9-bit CHR
   registers, mirroring, PRG control, IRQ latch, counter, control and prescaler and the VRC2
   latch; mapper 33's two 6-bit PRG banks, six 8-bit CHR registers and mirror bit. Version 17 adds
   the six boards of revision 32: the mapper 71 bank and mirroring page, the block register of
   mappers 37 and 47, the FME-7 registers and IRQ counter of the default mapper 69 board, and the
   8 KiB of CHR RAM mapper 119 holds beside its CHR ROM. Mapper 118 has the mapper 4 layout.
   Formats 1 through 16 are refused with NESTURBATOR_ERR_STATE_FORMAT. Completed
   interrupt-entry actions form internal load cutpoints;
   ordinary instruction and frame execution drains a restored entry before returning to the next
   instruction boundary. Public frame calls remain synchronous and do not expose a mid-entry stop.
   The unit start position is rebuilt on load; the first CPU clock also reconciles restored
   synthesis history with channel levels, even without an oscillator event. These caches add no
   saved bytes. A fix that changes only emulated output raises NESTURBATOR_BEHAVIOUR_REVISION
   instead, which a state records but a load does not enforce. Raising it is not a breaking change
   to the C interface and leaves NESTURBATOR_ABI_VERSION as it is. */
#define NESTURBATOR_STATE_FORMAT_VERSION 17

/* Result of a call. Values are fixed and only appended. */
enum nesturbator_status {
    NESTURBATOR_OK = 0,
    /* A required pointer is NULL, or an argument is out of range. */
    NESTURBATOR_ERR_ARGUMENT = 1,
    /* A struct's size field is 0, too small, or larger with a non-zero tail. */
    NESTURBATOR_ERR_STRUCT_SIZE = 2,
    /* The config's abi field differs from NESTURBATOR_ABI_VERSION. */
    NESTURBATOR_ERR_ABI = 3,
    /* The allocator returned NULL. */
    NESTURBATOR_ERR_NO_MEMORY = 4,
    /* A caller-owned buffer is too small for the output. */
    NESTURBATOR_ERR_BUFFER_TOO_SMALL = 5,
    /* The loaded cartridge executed a JAM opcode; the instance is latched. */
    NESTURBATOR_STOP_JAM = 6,
    /* Cartridge bytes are malformed or outside a supported board profile (mappers 0 NROM, 1 MMC1,
       2 UxROM, 3 CNROM, 4 MMC3, 5 MMC5, 7 AxROM, 9 MMC2, 11 Color Dreams, 23 VRC2/VRC4,
       33 TC0190, 37 and 47 MMC3 multicarts, 66 GxROM, 69 Sunsoft FME-7, 71 Camerica,
       79 NINA-003-006, 87 J87, 118 TxSROM and 119 TQROM). A rejected image leaves the instance
       unchanged. */
    NESTURBATOR_ERR_CARTRIDGE = 7,
    /* Not a state this library reads: the magic is wrong or the format version is not
       NESTURBATOR_STATE_FORMAT_VERSION. */
    NESTURBATOR_ERR_STATE_FORMAT = 8,
    /* No cartridge is loaded, or its mapper, submapper, board, region or ROM CRC-32
       differs from the state's. */
    NESTURBATOR_ERR_STATE_CARTRIDGE = 9,
    /* The length is wrong: shorter than the 64-byte header, unequal to nesturbator_state_size, or
       unequal to the total size in the header. Truncation at any length gives this status. */
    NESTURBATOR_ERR_STATE_SIZE = 10,
    /* The state's CRC-32 does not match its bytes: they were damaged. */
    NESTURBATOR_ERR_STATE_CHECKSUM = 11,
    /* The CRC-32 matches, but a field is out of range, the header size is not 64 or a reserved
       byte is not zero: the state did not come from this library. */
    NESTURBATOR_ERR_STATE_INVALID = 12
};
typedef enum nesturbator_status nesturbator_status;

/* Effective timing profile reported for a loaded cartridge. */
enum nesturbator_region { NESTURBATOR_REGION_NTSC = 0, NESTURBATOR_REGION_PAL = 1 };

/* Host preference used by the opt-in regional loader. Explicit single-region NES 2 timing
   metadata must agree with an explicit preference. */
enum nesturbator_region_preference {
    NESTURBATOR_REGION_PREFERENCE_AUTO = 0,
    NESTURBATOR_REGION_PREFERENCE_NTSC = 1,
    NESTURBATOR_REGION_PREFERENCE_PAL = 2
};

/* Per-load board selection. DEFAULT uses the regional loader's allowlist. */
enum nesturbator_board { NESTURBATOR_BOARD_DEFAULT = 0, NESTURBATOR_BOARD_FC_GMK = 1 };

/* Which loader a diagnostic call reports on. STRICT is
   nesturbator_load_cartridge; REGIONAL is nesturbator_load_cartridge_region
   and nesturbator_load_cartridge_board. */
enum nesturbator_load_mode { NESTURBATOR_LOAD_MODE_STRICT = 0, NESTURBATOR_LOAD_MODE_REGIONAL = 1 };

/* The check a load took, or would take. Values are fixed and only appended.
   OK means the selected loader accepts the image; every other value names the
   first check in that loader's order that refused it. */
enum nesturbator_cartridge_check {
    NESTURBATOR_CART_CHECK_OK = 0,
    /* The size is outside 16 bytes to 64 MiB, or the "NES" magic is wrong. */
    NESTURBATOR_CART_CHECK_HEADER = 1,
    /* Flags 7 bits 2-3 hold an unsupported format value. */
    NESTURBATOR_CART_CHECK_FLAGS7 = 2,
    /* Flags 6 bit 3 asks for four-screen mirroring. */
    NESTURBATOR_CART_CHECK_FOUR_SCREEN = 3,
    /* The default board refuses mapper IDs outside its range and latch-board exceptions, and at
       NTSC the mapper 69 shape that needs FC-GMK. */
    NESTURBATOR_CART_CHECK_MAPPER_RANGE = 4,
    /* A NES 2 reserved bit or byte is set. */
    NESTURBATOR_CART_CHECK_NES2_RESERVED = 5,
    /* The strict loader requires NES 2 timing byte 12 to be zero. */
    NESTURBATOR_CART_CHECK_NES2_TIMING_STRICT = 6,
    /* NES 2 timing 3 (Dendy) is not supported. */
    NESTURBATOR_CART_CHECK_DENDY = 7,
    /* The header's declared region disagrees with an explicit preference. */
    NESTURBATOR_CART_CHECK_REGION_CONFLICT = 8,
    /* A size field does not fit this build's size arithmetic. */
    NESTURBATOR_CART_CHECK_SIZE_FIELD = 9,
    /* A NES 2 CHR RAM field is outside the accepted shape. */
    NESTURBATOR_CART_CHECK_CHR_RAM_SHAPE = 10,
    /* An iNES 1 header sets a console type or reserved byte. */
    NESTURBATOR_CART_CHECK_INES1_DIRTY = 11,
    /* The FC-GMK board requires a clean NES 2 header and NTSC timing. */
    NESTURBATOR_CART_CHECK_FC_GMK_HEADER = 12,
    /* The FC-GMK board accepts only mapper 69 at NTSC. */
    NESTURBATOR_CART_CHECK_FC_GMK_MAPPER = 13,
    /* Mappers 5, 9, 23, 33, 37, 47, 69, 71, 87, 118 and 119 refuse a trainer. */
    NESTURBATOR_CART_CHECK_TRAINER = 14,
    /* The board profile has no row for this mapper. */
    NESTURBATOR_CART_CHECK_PROFILE_MAPPER = 15,
    /* The submapper is outside the board's range. */
    NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER = 16,
    /* The board refuses or requires this CHR kind. */
    NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM = 17,
    /* The CHR size is outside the board's range. */
    NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE = 18,
    /* The PRG size is outside the board's range. */
    NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE = 19,
    /* A PRG RAM or CHR RAM size or shape is outside the board's range. */
    NESTURBATOR_CART_CHECK_PROFILE_RAM = 20,
    /* The battery bit disagrees with the declared battery RAM. */
    NESTURBATOR_CART_CHECK_PROFILE_BATTERY = 21,
    /* The PAL board allowlist refuses this mapper and submapper. */
    NESTURBATOR_CART_CHECK_PAL_BOARD = 22,
    /* The file length disagrees with the header sizes. */
    NESTURBATOR_CART_CHECK_FILE_LENGTH = 23,
    /* Defensive: the board probe rejected a mapper that passed every header
       check. No current image reaches this value; such an image is refused
       with NESTURBATOR_ERR_CARTRIDGE like any other. */
    NESTURBATOR_CART_CHECK_MAPPER_UNSUPPORTED = 24
};

/* Output of the cartridge-check query below. Every size is in bytes. */
typedef struct nesturbator_cartridge_check_info {
    uint32_t size;      /* in: sizeof(nesturbator_cartridge_check_info) */
    uint32_t check;     /* which check took or would take */
    uint32_t mapper;    /* declared mapper, or UINT32_MAX when the header is unreadable */
    uint32_t submapper; /* declared submapper, 0 before the header is parsed */
    uint32_t prg_size;
    uint32_t chr_size;
    uint32_t ram_work; /* volatile PRG RAM */
    uint32_t ram_nv;   /* battery PRG RAM */
    uint32_t chr_nv;   /* battery CHR RAM */
    uint32_t trainer_size;
    uint32_t battery;
    uint32_t chr_is_ram;
    uint32_t four_screen;
    uint32_t nes2;
    uint32_t timing; /* NES 2 byte 12 bits 0-1, or UINT32_MAX for iNES 1 */
    uint32_t region; /* enum nesturbator_region the load would use, or UINT32_MAX */
} nesturbator_cartridge_check_info;

/* Reports the check the loader selected by mode takes for one image, and the
   header's declared geometry, without an instance. It allocates nothing and
   reads only the header and the size. out->check is NESTURBATOR_CART_CHECK_OK
   exactly when that loader would accept the image. NULL out, NULL data with a
   nonzero size, or an unknown board, preference or mode gives
   NESTURBATOR_ERR_ARGUMENT; a bad out->size gives NESTURBATOR_ERR_STRUCT_SIZE. */
nesturbator_status nesturbator_check_cartridge_image(const void *data, size_t size,
                                                     enum nesturbator_board board,
                                                     enum nesturbator_region_preference preference,
                                                     enum nesturbator_load_mode mode,
                                                     nesturbator_cartridge_check_info *out);

/* An emulator instance. All emulation state lives in it; instances are
   independent of each other. */
typedef struct nesturbator nesturbator;

/* Output of nesturbator_get_version. */
typedef struct nesturbator_version {
    uint32_t size;  /* in: sizeof(nesturbator_version) */
    uint32_t major; /* library version */
    uint32_t minor;
    uint32_t patch;
    uint32_t abi;                /* NESTURBATOR_ABI_VERSION of the library */
    uint32_t behaviour_revision; /* NESTURBATOR_BEHAVIOUR_REVISION of the library */
} nesturbator_version;

/* Memory hooks. Either all three members are NULL, which means the C
   library's malloc and free, or alloc and free are both set (user may be
   NULL). Any other combination is NESTURBATOR_ERR_ARGUMENT. alloc returns
   memory aligned as malloc's is: suitable for any object type, at least the
   alignment of max_align_t. free receives the size that was passed to alloc,
   so arena allocators work. The library allocates at create and cartridge
   load, never while running. */
typedef struct nesturbator_allocator {
    void *(*alloc)(void *user, size_t size);
    void (*free)(void *user, void *ptr, size_t size);
    void *user;
} nesturbator_allocator;

/* Input of nesturbator_create. memset it to zero, then set size to
   sizeof(nesturbator_config) and abi to NESTURBATOR_ABI_VERSION. The zeroed
   allocator means malloc and free. */
typedef struct nesturbator_config {
    uint32_t size;                   /* sizeof(nesturbator_config) */
    uint32_t abi;                    /* NESTURBATOR_ABI_VERSION */
    nesturbator_allocator allocator; /* all NULL: malloc and free */
} nesturbator_config;

/* Standard controller buttons. The bit values match the order read from the
   NES serial ports, A first and Right last. */
enum nesturbator_button {
    NESTURBATOR_BUTTON_A = 1u << 0,
    NESTURBATOR_BUTTON_B = 1u << 1,
    NESTURBATOR_BUTTON_SELECT = 1u << 2,
    NESTURBATOR_BUTTON_START = 1u << 3,
    NESTURBATOR_BUTTON_UP = 1u << 4,
    NESTURBATOR_BUTTON_DOWN = 1u << 5,
    NESTURBATOR_BUTTON_LEFT = 1u << 6,
    NESTURBATOR_BUTTON_RIGHT = 1u << 7
};

/* Input for one frame. Port 0 is $4016 and port 1 is $4017. Values are
   sampled at the start of nesturbator_run_frame; setting input during a frame
   affects the next call. Runner movie replay submits one mask pair through this
   contract before each frame. Zero unused/reserved bytes before calling. */
typedef struct nesturbator_input {
    uint32_t size;      /* in: sizeof(nesturbator_input) */
    uint8_t buttons[2]; /* in: NESTURBATOR_BUTTON_* mask for each port */
} nesturbator_input;

/* Read-time ROM substitution (Game Genie-style cheats). A host replaces the
 * whole table with one call. The core never patches cartridge bytes, so the
 * loaded image, its CRC-32 identity, save states and saved PRG RAM are
 * unaffected, and an empty table changes no output.
 *
 * Each entry names a CPU address in $8000-$FFFF. A CPU read of that address
 * returns value instead of the byte the board maps there. When has_compare is
 * 1 the read is substituted only if the board's original byte equals compare,
 * which is the eight-letter Game Genie form; when it is 0 every read of the
 * address is substituted.
 *
 * The substitution applies on CPU read cycles only: ordinary reads and both
 * DMC sample fetches. It does not change the byte the mapper's write-cycle
 * bus-conflict read uses, and it does not cover PRG RAM ($6000-$7FFF).
 *
 * The table is host configuration, not save-state content: nesturbator_reset
 * and nesturbator_load_state keep it, and a successful
 * nesturbator_load_cartridge or nesturbator_unload_cartridge clears it. A
 * refused call leaves the previous table unchanged. The table is absent from
 * the bytes nesturbator_save_state writes.
 *
 * This additive public API supersedes the earlier roadmap note to prefer no
 * public API or ABI change; the owner approved it for v15. It appends no
 * struct field and does not raise NESTURBATOR_ABI_VERSION. The libretro
 * adapter decodes 6- and 8-letter Game Genie codes into this table and
 * refuses unsupported codes with a warning. */
#define NESTURBATOR_CHEAT_MAX 16u

/* One read-time substitution. memset it to zero, then set size, address,
 * value and, for the eight-letter form, compare and has_compare. */
typedef struct nesturbator_cheat {
    uint32_t size;       /* in: sizeof(nesturbator_cheat) */
    uint16_t address;    /* in: CPU address $8000-$FFFF */
    uint8_t value;       /* in: byte returned for a matching read */
    uint8_t compare;     /* in: original byte required when has_compare is 1 */
    uint8_t has_compare; /* in: 0: every read; 1: only when compare matches */
    uint8_t reserved[3]; /* in: zero */
} nesturbator_cheat;

/* The same default values for C and C++ sources. A config passed to
   nesturbator_create must still be zeroed with memset first, because an
   initialised declaration leaves padding and tail bytes unspecified; do not
   use this macro as the initialiser of a struct handed to the library.
   Every member is listed, so the initialiser is warning-free in C and does
   not narrow in C++. Kept out of clang-format, which would lay the braces out
   as a block. */
/* clang-format off */
#define NESTURBATOR_CONFIG_INIT \
    { (uint32_t)sizeof(nesturbator_config), NESTURBATOR_ABI_VERSION, { NULL, NULL, NULL } }
/* clang-format on */

/* Output of nesturbator_get_info. Rates are exact fractions num/den. NTSC is
   reported for an unloaded instance; a loaded PAL instance reports PAL rates.
   mapper is the loaded mapper id, or UINT32_MAX with no cartridge. The field
   was appended: a caller whose size is the earlier 28 receives every field
   before it and not mapper. submapper is the declared NES 2 submapper, 0 for
   a legacy iNES 1 header and 0 with no cartridge. It was appended after
   mapper: a caller whose size is the earlier 32 receives every field before it
   and not submapper. */
typedef struct nesturbator_info {
    uint32_t size;    /* in: sizeof(nesturbator_info) */
    uint32_t width;   /* pixels per row of the video output: 256 */
    uint32_t height;  /* rows of the video output: 240 */
    uint32_t fps_num; /* frames per second, NTSC: 39375000 / 655171, PAL: 322445 / 6448 */
    uint32_t fps_den;
    uint32_t sample_rate_num; /* samples per second: 48000 / 1 in both regions */
    uint32_t sample_rate_den;
    uint32_t mapper;    /* loaded mapper id, or UINT32_MAX with no cartridge */
    uint32_t submapper; /* declared NES 2 submapper; 0 for iNES 1 or no cartridge */
} nesturbator_info;

/* In/out of nesturbator_run_frame. The caller owns both buffers.
 *
 * Video: native pixels, one uint16_t each, rows 0-239 in physical visible
 * scanline order. Row 0 follows pre-render scanline 261 NTSC or 311 PAL. PAL
 * output blanks row 0 and the two outer pixels of every row to palette entry
 * 0x0F (black), independent of the backdrop, and does not crop the bottom
 * line; NTSC output is unchanged. Source: the NESdev Overscan page's PAL
 * section, whose wording is cited to NESdev BBS threads rather than hardware
 * documentation, so it is the best available statement, not a measured
 * specification. The
 * pre-render line does not evaluate sprites; its fetch loads stale secondary OAM
 * through a range test on the low eight bits of the line, so row 0 can show a
 * stale sprite but not a hidden Y=$FF one. Row y starts at
 * video[y * video_pitch]. A pixel is a palette entry 0-63 in bits 0-5 and
 * the three PPUMASK emphasis bits in bits 6-8; bits 9-15 are zero. Background
 * pixels reflect the cartridge's nametable mirroring, pattern/attribute data, scroll,
 * grayscale and emphasis. With background and sprites both off and the PPU
 * address (v) in palette memory ($3F00-$3FFF), a pixel is the palette entry at
 * v instead of the backdrop entry, with the palette mirrors, grayscale and
 * emphasis applied (NESdev PPU palettes, Backdrop override); with either layer
 * on, or v elsewhere, the backdrop is unchanged. The exact dot at which a
 * $2006 or $2007 change shows is not claimed.
 * Sprite pixels use OAM order, transparency, palette,
 * horizontal/vertical flip, 8x8 or 8x16 pattern selection and the priority bit;
 * `$2001` controls left-edge clipping. Sprite-zero hit and overflow are
 * tracked in PPU status at their scanline/pixel timing. After eight selected
 * sprites, the 2C02 diagonal OAM scan can set overflow from a non-Y byte,
 * while a skipped in-range Y does not; the flag clears at pre-render dot 1.
 * The first eight selected sprites each take eight dots to copy, so the ninth
 * Y is compared at dot 130 after its dot-129 read; `$2002` reports overflow
 * only after that comparison.
 * Native pixels are the
 * canonical frame-hash input; display conversion is separate. A CPU write to
 * `$4014` queues an OAM DMA. The next CPU read is
 * halted while it reads one 256-byte page through the normal bus and writes
 * OAM starting at `$2003`'s address; it stalls the CPU for 513 or 514 cycles
 * by cycle parity while PPU time continues.
 *
 * Audio: mono signed 16-bit samples at the info sample rate. The libretro
 * adapter duplicates each sample into left and right channels, preferring its
 * batch callback and using the single-sample callback only when batch is
 * unavailable (libretro.h L7453, L7465). NTSC produces 798 or 799 samples
 * per frame. PAL produces 959 or 960. The fraction carries over to the next
 * frame. The
 * pulse, triangle, noise and DMC state advances on CPU bus cycles and
 * contributes its DAC level to PCM. A DMC halt blocked by a CPU write retries
 * on the following CPU cycle; its sample read stays on GET, followed by the
 * resumed CPU read (HWC.01). With no cartridge loaded, every sample is
 * zero. Channel timer, sequence, envelope/sweep/linear-counter and gating
 * behavior follows NES-HARDWARE-CPU-APU.md section 4 (HWC.05, HWC.08,
 * HWC.10). The pulse and 16 x 16 x 128 TND integer mixer is from section 5
 * (HWC.11). Mixed-level transitions use the fixed-point 16-tap, 32-phase
 * band-limited kernel, followed by the NES 90 Hz and 440 Hz high-pass and
 * 14 kHz low-pass filters (HWC.28-HWC.30). Synthesis and filter history are
 * per-instance, persist across frame calls and are included in saved machine
 * state; the bounded PCM staging ring is transient and drained into the
 * caller's frame buffer. A frame-zero state can therefore contain nonzero
 * audio history while its PCM output is empty, as exercised by
 * test_frame_zero_empty_pcm_preserves_history. For fixed content, behavior
 * revision and input sequence, PCM samples are bit-for-bit deterministic. */
typedef struct nesturbator_frame {
    uint32_t size;           /* in: sizeof(nesturbator_frame) */
    uint16_t *video;         /* in: at least 240 rows of video_pitch pixels */
    uint32_t video_pitch;    /* in: pixels per row of video, at least 256 */
    int16_t *audio;          /* in: room for audio_capacity samples; may be
                                NULL only when audio_capacity is 0 */
    uint32_t audio_capacity; /* in: samples that fit in audio */
    uint32_t audio_count;    /* out: samples written: NTSC 798/799, PAL 959/960 per frame */
    uint64_t frame_number;   /* out: frames run since power-on, 1 after the first;
                                restored by nesturbator_load_state */
    uint64_t ticks;          /* out: cumulative emulated time in half master-clock periods
                                since power-on (not a per-call delta), restored by
                                nesturbator_load_state,
                                including the 7 CPU cycles of
                                each nesturbator_reset; instructions may carry residual
                                ticks across the nominal 714732-tick NTSC or
                                1063920-tick PAL boundary; PAL targets the
                                absolute nominal endpoint and carries
                                instruction/DMA overrun into later frames.
                                CPU cycles take 24 half-master ticks on NTSC
                                and 32 on PAL. PAL uses its frame sequencer and
                                noise/DMC period tables; the phase-based
                                3/4-cycle $4017 reset delay is a 2A07 assumption.
                                PPU vblank begins at scanline 241 dot 1 and ends at
                                pre-render dot 1 (line 261 NTSC, 311 PAL); a
                                status read just before the start dot suppresses
                                that frame's NMI edge.
                                A $2000 write raises an NMI only when bit 7
                                changes from 0 to 1 while vblank is set;
                                rewriting it with bit 7 still set does not,
                                and clearing bit 7 lowers the live NMI line
                                without revoking an already captured request. */
} nesturbator_frame;

/* Writes the library's version into *out. Writes nothing when out is NULL or
   out->size is 0; otherwise writes min(out->size, sizeof) bytes. A host
   compares the result with NESTURBATOR_VERSION_* when the library it runs may
   differ from the header it was built with, as with a shared library;
   nesturbator-run --version prints it. */
void nesturbator_get_version(nesturbator_version *out);

/* Creates an instance and stores it in *out.
 * Checks in order: cfg or out NULL gives NESTURBATOR_ERR_ARGUMENT; a bad size
 * tag gives NESTURBATOR_ERR_STRUCT_SIZE; an abi other than
 * NESTURBATOR_ABI_VERSION gives NESTURBATOR_ERR_ABI; a partly NULL allocator
 * gives NESTURBATOR_ERR_ARGUMENT; a failed allocation gives
 * NESTURBATOR_ERR_NO_MEMORY. *out is written only on NESTURBATOR_OK.
 * An instance holds a 2A03 CPU, a 6502 without decimal mode, that matches
 * the public 65x02 test vectors on every opcode and bus cycle. The CPU runs
 * during every frame.
 * A new instance has no cartridge: each frame is a fixed test pattern and
 * silence. */
nesturbator_status nesturbator_create(const nesturbator_config *cfg, nesturbator **out);

/* Sets the next frame's standard controller state. CPU reads of either serial
 * port retain open-bus bits D5-D7; only D0 supplies the standard button bit.
 * A NULL instance or input
   returns NESTURBATOR_ERR_ARGUMENT; a bad size tag returns
   NESTURBATOR_ERR_STRUCT_SIZE. Refused calls leave the instance unchanged. */
nesturbator_status nesturbator_set_input(nesturbator *inst, const nesturbator_input *input);

/* Replaces the instance's read-time substitution table with count entries
 * (0 to NESTURBATOR_CHEAT_MAX); count 0 clears it. The whole input is
 * validated before any state changes, so a refused call leaves the previous
 * table in place. Checks in order: a NULL instance, or NULL cheats with
 * nonzero count, gives NESTURBATOR_ERR_ARGUMENT; a count above
 * NESTURBATOR_CHEAT_MAX gives NESTURBATOR_ERR_ARGUMENT; an entry's bad size
 * tag gives NESTURBATOR_ERR_STRUCT_SIZE; an address outside $8000-$FFFF or
 * has_compare above 1 gives NESTURBATOR_ERR_ARGUMENT. The table is kept by
 * nesturbator_reset and nesturbator_load_state and cleared by a successful
 * nesturbator_load_cartridge or nesturbator_unload_cartridge. */
nesturbator_status nesturbator_set_rom_cheats(nesturbator *inst, const nesturbator_cheat *cheats,
                                              uint32_t count);

/* Frees an instance through the allocator it was created with. Accepts NULL. */
void nesturbator_destroy(nesturbator *inst);

/* Copies one bounded iNES v1 or NES 2 image into the instance. This entry point retains its
   original strict NTSC contract: NES 2 timing byte 12 must be exactly zero. NES 2 byte 15
   (default expansion device) is accepted with any value and ignored, except for FC-GMK; bytes
   13 and 14 stay refused. Supported
   boards are mapper 0 (NROM: 16 or 32 KiB PRG), mapper 1 (MMC1, submapper 0,
   or 5 with 32 KiB PRG: PRG a power of two from 32 to 512 KiB, 512 KiB only
   with 8 KiB CHR; 8 to 128 KiB CHR ROM or 8 KiB CHR RAM; PRG RAM of 0, 8, 16
   or 32 KiB in total, above 8 KiB only with 8 KiB CHR; the battery bit equal
   to "battery RAM present"; no CHR NVRAM; see the battery notes below), mapper 2 (UxROM: PRG in
   16 KiB banks up to 4 MiB, submappers 0 to 2; the last bank is fixed at
   $C000 and a write to $8000-$FFFF selects the bank at $8000, ANDed with the
   ROM byte under that write for submappers 0 and 2, raw for submapper 1) and
   mapper 3 (CNROM: 16 or 32 KiB PRG and 8, 16 or 32 KiB CHR ROM, submappers
   0 to 2; a write to $8000-$FFFF selects the 8 KiB CHR bank, with the same
   AND rule; writes to CHR ROM are ignored) and mapper 7 (AxROM: 32 to 256 KiB
   PRG and 8 KiB declared CHR RAM; a write to $8000-$FFFF selects the 32 KiB
   bank with bits 0 to 2 and the single-screen nametable page with bit 4,
   ignoring the header mirroring bit; ANDed with the ROM byte under the write
   for submapper 2 only; at power-on the reset vector is read from bank 0, and
   nesturbator_reset keeps the bank register, so a soft reset reads it from the
   selected bank). Mapper 9 (MMC2) accepts iNES 1 or NES 2-format headers with
   submapper 0 and exactly 128 KiB of PRG ROM and 128 KiB of CHR ROM, no
   trainer or RAM; its PRG and CHR registers select 8 KiB and 4 KiB banks, and
   PPU pattern reads switch between the two CHR selectors per half. Mapper 5
   (MMC5) accepts iNES 1 or NES 2-format headers with submapper 0, CHR ROM,
   PRG a nonzero multiple of 8 KiB up to 2 MiB, CHR a nonzero multiple of 1 KiB
   up to 1 MiB, and PRG RAM none or 8 KiB (an iNES 1 image gets 8 KiB,
   battery-backed with flag 6 bit 1); CHR RAM, a trainer, a nonzero submapper
   and an out-of-range size are refused. NROM and UxROM
   take either 8 KiB CHR ROM or 8 KiB declared CHR RAM.
   Supported NTSC MMC2: mapper 9, iNES 1 or NES 2-format submapper 0, 128 KiB PRG
   and CHR ROM, with no trainer, RAM or four-screen.
   Supported NTSC MMC3: mapper 4, submappers 0/4; MMC6=no; four-screen=no.
   Supported NTSC MMC5: mapper 5, submapper 0, iNES 1 or NES 2 format; CHR ROM only;
   PRG RAM none or 8 KiB; no trainer or four-screen.
   Supported latch boards: mappers 11, 66, 79 and 87, with fixed header mirroring, no cartridge RAM,
   and PAL timing. Supported mapper 71 (Camerica), NTSC and PAL: iNES 1 or NES 2 submappers 0
   and 1, 32 to 256 KiB of PRG (a power of two) with a switchable 16 KiB bank at $8000 selected by
   a write to $C000-$FFFF and the last bank fixed at $C000, 8 KiB of CHR RAM, no bus conflicts, and
   no trainer, RAM or battery. Submapper 0 keeps the header mirroring. Submapper 1 (Fire Hawk)
   starts on one-screen page 0 and bit 4 of a $8000-$9FFF write picks the page. An iNES 1 image
   keeps the header mirroring until a write to $9000-$9FFF and then follows bit 4 of that range, a
   heuristic for Fire Hawk rather than hardware. The power-on bank and page are zero, an owned
   choice.
   Supported mapper 118 (TxSROM), NTSC and PAL: iNES 1 or NES 2 submapper 0, the MMC3 with each
   nametable's CIRAM page taken from bit 7 of the CHR bank register that covers its slot (R0 for
   $2000 and $2400 and R1 for $2800 and $2C00, or R2 to R5 with the CHR mode bit set) and no
   $A000 mirroring control; PRG a power of two from 32 to 512 KiB, CHR ROM a power of two from 8
   to 128 KiB, no CHR RAM or trainer, and mapper 4's PRG RAM, battery and IRQ behaviour (an
   iNES 1 image gets 8 KiB, and $A001 is ignored for it as for mapper 4).
   Supported mapper 119 (TQROM), NTSC and PAL: iNES 1 or NES 2 submapper 0, the MMC3 with 8 KiB
   of CHR RAM beside its CHR ROM. Bit 6 of a CHR bank value selects the chip: clear, the low six
   bits pick a read-only 1 KiB CHR ROM page; set, the low three bits pick a writable CHR RAM page.
   PRG a power of two from 32 to 512 KiB, CHR ROM a power of two from 8 to 64 KiB, no PRG RAM,
   battery or trainer. An iNES 1 image gets the CHR RAM and a NES 2 image must declare exactly
   8 KiB. CHR RAM starts zeroed and is part of a saved state, not of the ROM CRC.
   Supported MMC3 multicarts: mapper 37 (Super Mario Bros., Tetris and World Cup), NTSC and PAL,
   and mapper 47 (Super Spike V'Ball and World Cup), NTSC only. Each takes iNES 1 or NES 2
   submapper 0, exactly 256 KiB of PRG ROM and of CHR ROM, and no RAM, battery or trainer. Each
   is the MMC3 with a block register at $6000-$7FFF. For mapper 37, values 0 to 2 select the
   first 64 KiB of PRG, 3 the second, 4 to 6 the last 128 KiB and 7 the last 64 KiB, and 4 to 7
   take the second 128 KiB of CHR. For mapper 47, bit 0 selects a 128 KiB half of PRG and of CHR.
   The MMC3's bank numbers, the fixed banks included, stay inside the block. The register is
   written only while $A001 leaves PRG RAM enabled and unprotected, for both header forms, and
   reads there are open bus. nesturbator_reset returns it to block 0; for mapper 47 that is an
   owned choice. The power-on value is zero and the register is writable before any $A001 write,
   both owned choices.
   Supported NTSC mapper 33: TC0190 banking, submapper 0, with two 2 KiB CHR
   registers at $0000 and $0800 and four 1 KiB CHR registers over $1000-$1FFF; the registers
   decode only in $8000-$BFFF, so $C000-$FFFF is not decoded; no IRQ, RAM, battery,
   CHR RAM or trainer; a mapper-48 dump headed 33 loads with no IRQ and the wrong mirroring, and
   no header field reveals it. Supported NTSC mapper 23: VRC2/VRC4 submappers 0 to 3, PRG up to
   256 KiB, CHR up to 512 KiB; the variant
   is derived from the header submapper, and the VRC4 IRQ counts in both modes. Mapper 23 limits:
   $9002 is the one behavioural collision between the variants, a VRC2b vertical-mirroring write of
   $01 to $9002 also enables the presumed RAM, and a legacy VRC2b image under the VRC4 presumption
   can have one-screen mirroring and PRG swap applied; a broken VRC2b title is a host
   header-override/variant API follow-up in separate scope, not a heuristic. Metadata checks
   require exactly one canonical MMC3 support clause in this header,
   the README and each checked information file, rejecting duplicate clauses. Package checks reject
   semicolons, ASCII control characters and duplicate ZIP members, allow only component directories,
   and require each file pattern to match once. Listed names must agree with raw ZIP names; Unicode
   path aliases cannot substitute allowed names. The supported mappers are 0, 1, 2, 3, 4, 5, 7, 9,
   11, 23, 33, 37, 47, 66, 69, 71, 79, 87, 118 and 119.
   Mapper 4 is the MMC3 in its Sharp (submapper 0, and every iNES 1 image) or NEC
   (submapper 4) revision: PRG a power of two from 16 to 512 KiB; 8 to 256 KiB CHR ROM or 8 KiB CHR
   RAM; PRG RAM none, 8 KiB work or 8 KiB battery, the battery bit equal to
   "battery RAM present"; an iNES 1 image gets 8 KiB (battery when flag 6
   bit 1 is set). $A001 enables (bit 7) and write-protects (bit 6) the RAM,
   which is enabled and writable at power-on; for an iNES 1 mapper 4 image the
   8 KiB PRG RAM at $6000-$7FFF stays enabled and writable and $A001 bits 7
   and 6 are ignored, while a NES 2-format MMC3 image keeps the enable and
   write-protect gating. nesturbator_reset keeps the
   registers. MMC6, other submappers, four-screen and mappers 206
   and 249 are refused.
   Mapper 69 on the default board is the Sunsoft FME-7 without the 5B's sound, submapper 0:
   PRG a power of two from 32 to 512 KiB, CHR ROM a power of two from 8 to 256 KiB, no CHR RAM
   or trainer, and PRG RAM none or 8 KiB, the battery bit equal to "battery RAM present"; an
   iNES 1 image gets 8 KiB (battery when flag 6 bit 1 is set). Command $8 puts a PRG ROM bank
   (bit 6 clear), the RAM (bits 6 and 7) or open bus at $6000-$7FFF. The IRQ counter counts
   CPU cycles, and every write to command $D acknowledges it. $C000-$FFFF are not wired,
   and every register powers on as zero, an owned choice. At NTSC, 256 KiB of PRG with 128 KiB
   of CHR ROM and no battery is refused, because that cartridge's sound needs FC-GMK; the same
   shape loads at PAL, so a forced PAL preference also loads the Japanese Gimmick! without the
   5B's sound. NESdev Wiki "Sunsoft FME-7".
   Mapper 1 is the MMC1B chip: its serial port at $8000-$FFFF takes five
   writes, a write on the CPU cycle right after another write is ignored
   unless bit 7 is set (the reset), PRG RAM is enabled at power-on and bit 4
   of the PRG register disables it, and the SNROM, SOROM, SUROM and SXROM
   variants are derived from the header sizes. The registers and the battery
   RAM are kept by nesturbator_reset. MMC1A, mapper 155 and 2ME are not
   emulated.
   A trainer initializes the writable 8 KiB PRG RAM at CPU $7000-$71FF
   (on a mapper 1 image with no declared RAM the trainer's 8 KiB is work RAM
   with no save span); other addresses in $6000-$7FFF start at zero. Mappers
   0, 2, 3, 7, 9, 11, 33, 37, 47, 66, 71, 79, 87 and 119 refuse the battery bit and every RAM size.
   Other
   mappers, unsupported console/region/RAM profiles, malformed headers, truncation, extra payload,
   and images above 64 MiB return NESTURBATOR_ERR_CARTRIDGE before cartridge allocation and leave a
   previously loaded cartridge untouched. Allocation failure returns NESTURBATOR_ERR_NO_MEMORY. A
   loaded image starts the CPU at the reset vector read through the board's power-on banks. An image
   whose mapper has no board is refused before any allocation. The diagnostic above reports which
   check refused an image, without an instance. Every loader check has a named value in enum
   nesturbator_cartridge_check, so a host can name the refusal; a host's generic fallback sentence
   is a defensive default that no reachable refusal produces. Every rejection returns
   NESTURBATOR_ERR_CARTRIDGE with the instance unchanged. Unload releases
   cartridge state. */
/* MMC5 limits: the board implements all four PRG modes, all four CHR modes with 1 KiB pages and the
   8x16 sprite/background split, the $5105 nametable map with CIRAM, ExRAM and fill, the
   $5C00-$5FFF ExRAM window, PRG RAM protect, the scanline IRQ with every documented clear condition
   and the split registers (stored but not acting); the multiplier is implemented but unexercised
   by the release trace. Extended attributes, a vertical split and expansion audio are out of scope.
   This is a bounded mapper-5 profile, not a broad MMC5 or title claim.
   The board has no pin-92 strap; the PAL scanline-IRQ case proves the detector's timing
   independence on the owned fixture, not a PAL cartridge's hardware behavior.
   PAL admission is profile-bound: a mapper 5/submapper 0 image that passes this profile may load
   with a PAL preference; an image outside it is refused. */
nesturbator_status nesturbator_load_cartridge(nesturbator *inst, const void *data, size_t size);
/* Opt-in regional counterpart to nesturbator_load_cartridge. NES 2 timing 0/1 declares NTSC/PAL,
   timing 2 allows the supplied preference, and timing 3 (Dendy) is refused. Legacy iNES has no
   timing declaration. Auto defaults legacy and multi-region images to NTSC; explicit preferences
   select their region for those images. PAL accepts only the bounded board allowlist documented
   in the README, after the same board and layout validation used by the strict loader. Refusal or
   allocation failure leaves the active cartridge unchanged. Regular PAL DMC
   requests may halt on the opcode/SYNC fetch. Later held bus addresses and
   PAL abort/reload edges remain uncertain. */
nesturbator_status nesturbator_load_cartridge_region(nesturbator *inst, const void *data,
                                                     size_t size,
                                                     enum nesturbator_region_preference preference);
/* Supported NTSC FC-GMK requires explicit selection, mapper 69, clean iNES 1
   or NES 2 submapper 0, exactly 256 KiB PRG ROM and 128 KiB CHR ROM,
   and no trainer, battery, cartridge RAM or four-screen storage. NES 2 byte 15 must be zero
   for this profile. NES 2 requires
   linear size fields and NTSC timing or dual-region timing with explicit
   NTSC preference. Selection applies only to this call. The other loaders
   give mapper 69 the default board described above, without this sound.
   Refusal leaves the active cartridge unchanged.
   Unknown board or region preferences give NESTURBATOR_ERR_ARGUMENT.
   Its mapper IRQ counts completed CPU clocks. Command $0D acknowledges the
   mapper independently of the APU and takes priority over a same-close wrap
   in the emulator's model. The three 5B channels mix with native sound at
   a fixed one-third combined gain to approximate analog output. Soft reset
   retains the mapper and audio state and clocks its generators. Native
   snapshots preserve the FC-GMK IRQ, bank and PSG continuation. */
nesturbator_status nesturbator_load_cartridge_board(nesturbator *inst, const void *data,
                                                    size_t size, enum nesturbator_board board,
                                                    enum nesturbator_region_preference preference);
/* Returns the active cartridge region, or NTSC for NULL and no-content instances. */
enum nesturbator_region nesturbator_get_region(const nesturbator *inst);
/* Releases the cartridge and returns the instance to its just-created state with no
   cartridge: the test card, counters at zero, the PPU at the pre-render line. Safe with no
   cartridge loaded and with NULL. It does not change nesturbator_save_generation. After it the
   save span from nesturbator_get_memory is NULL and 0. */
void nesturbator_unload_cartridge(nesturbator *inst);

/* Reads CPU internal RAM without changing emulator state. Addresses $0000-$1FFF
   are accepted and use the NES's 2 KiB RAM mirrors; other addresses are
   rejected. This inspection path does not perform bus side effects and is
   intended for conformance harnesses. The runner's pinned AccuracyCoin
   observer and campaign collector use it to connect decoded ROM result
   addresses to guest result bytes without bus side effects. AccuracyCoin's
   source-defined result variants remain scoped to the decoded test key in the
   runner; outer process failures are kept separate from guest bytes, and
   duplicate raw samples remain diagnostics that invalidate campaign trust. The
   full 22-page campaign uses a bounded 15-second host-child deadline and a
   separate 1800 guest-frame execution cap; an outer process timeout cannot be
   reclassified as the expected guest timeout. Protected-page checks derive
   new-pin pages from the exact protected PASS keys and observe those pages in
   the current invocation, with a 30-second maximum per page for slow hosted
   instrumentation. The bounded observer records a host monotonic start stamp
   with each report so a protected verdict can distinguish a fresh measured
   attempt from copied or candidate-asserted status rows. When protected main
   adopts the new pin, the same-pin check covers its full 101-PASS scoreboard;
   the retained 17 old-pin migration controls remain separate. The normal CI
   fetcher authenticates the canonical campaign scoreboard, its metadata, and
   both manifest pins from one protected commit, then hands the verifier only
   that commit's measured PASS rows; non-pass outcomes remain in the canonical
   report and cannot become protected expectations.
   AccuracyCoin ROM pins, inventory counts, and the measured conformance
   baseline are test inputs only; tests bind exact bytes to each manifest
   entry and the scored count to the parsed inventory. Protected verdicts
   require exactly one well-formed final raw sample for every page report row;
   malformed or duplicate final records invalidate evidence, while valid
   non-final snapshots remain diagnostic context. Names are length-bounded
   before result-key construction, and malformed/overlong name controls remain
   rejected. Campaign readers strip LF or CRLF line terminators before exact
   TSV field checks across CI platforms. Historical hygiene checks use the manifest from each
   commit, so relocating a pin preserves its recorded provenance. These checks do not change this
   API's ABI or state contract. This inspection API adds no library ABI or state-format requirement.
   On error, *value is unchanged. */
nesturbator_status nesturbator_peek_cpu_ram(const nesturbator *inst, uint16_t address,
                                            uint8_t *value);

/* Writes the video and audio format and the loaded mapper into *out. Writes
   nothing when inst or out is NULL or out->size is 0; otherwise
   min(out->size, sizeof) bytes. */
void nesturbator_get_info(const nesturbator *inst, nesturbator_info *out);

/* Runs one frame into the caller's buffers.
 * Every check happens before any state changes: inst or io NULL, or video
 * NULL, gives NESTURBATOR_ERR_ARGUMENT; a bad size tag gives
 * NESTURBATOR_ERR_STRUCT_SIZE; audio NULL with audio_capacity above 0 gives
 * NESTURBATOR_ERR_ARGUMENT; video_pitch below 256, or audio_capacity below
 * this frame's sample count, gives NESTURBATOR_ERR_BUFFER_TOO_SMALL.
 * On success it fills 256x240 pixels and audio_count samples, advances the
 * instance by one frame and writes audio_count, frame_number and ticks.
 * At the start of a successful call, the latest input set through
 * nesturbator_set_input is sampled for that frame. Instructions complete
 * across the requested frame boundary; the next input is sampled only on the
 * next call, so a crossing instruction cannot mix frame masks. Frame calls
 * are synchronous host output intervals, not NMI timing cutpoints: PPU
 * vblank/NMI edges and CPU instruction polls continue at chip timing, so an
 * NMI handler may run during a call or remain pending across its return
 * ([HWP.03][HWC.02]). A host that saves or restores between calls preserves
 * that machine history through the state API. Cartridge audio clocks the
 * NTSC RP2A03 channels and frame sequencer on CPU cycles;
 * frame-counter and DMC interrupt status are independent. The CPU samples an
 * enabled IRQ at instruction boundaries and enters the IRQ vector (HWC.02).
 * Eligibility is committed at each operation's legal poll: CLI, SEI and PLP
 * use old I, branches retain both eligible samples, and JSR polls before its
 * final operand read. Ordinary/status cycle specialization and coalesced
 * history-only tick advances preserve these timing and serialized histories.
 * No cartridge: test pattern and silence. A JAM opcode stops with
 * NESTURBATOR_STOP_JAM; that instance then remains latched and does not
 * advance on later frame calls. On STOP_JAM, frame output fields are not
 * written and callers must not inspect the video or audio buffers as results;
 * the machine remains valid for a save-state snapshot. A libretro host may
 * present its separately owned last complete converted frame (or black), but
 * must not treat these native output buffers as a frame. Loading state does
 * not write to host-owned presentation storage. A host that keeps such a frame
 * across loads (run-ahead loads a state every tick) should show it only when
 * the loaded state's frame_number equals that of the frame and the state is the
 * one that frame produced, or the jammed state reached from it (the state CRC,
 * below); another state, such as one of a diverged timeline, deserves black. A
 * mispredicted input that ends in a JAM on the first frame after a load leaves
 * no such frame, and black is the safe picture.
 * Test-only bounded
 * execution replay uses generated representative mapper 0, 1, 2, 3, 4, 5 and 7
 * content to check deterministic continuation and instance isolation. Its
 * successful-frame comparison uses defined metadata, native pixels and only
 * samples written by a successful call; JAM comparison uses status and saved
 * machine state. This agreement is not a hardware-accuracy claim. Audio is
 * mono signed 16-bit PCM;
 * no-cartridge audio is zero. */
nesturbator_status nesturbator_run_frame(nesturbator *inst, nesturbator_frame *io);

/* Copies up to 512 XRGB8888 entries (0x00RRGGBB), indexed by the native pixel
 * value (palette entry | raw emphasis << 6). A loaded PAL cartridge selects
 * the NESdev 2C07 wiki display model. NTSC, no cartridge and NULL select the
 * calibrated NTSC table. Raw PPUMASK bits 5, 6 and 7 select green, red and blue
 * emphasis in PAL. The tables convert native pixels for display and have no
 * effect on frame hashes. NULL output or count 0 does nothing. */
void nesturbator_get_palette(const nesturbator *inst, uint32_t *out_xrgb8888, uint32_t count);

/* Soft reset: the console's Reset button. Call it between frames.
 * inst NULL gives NESTURBATOR_ERR_ARGUMENT. With no cartridge loaded it
 * returns NESTURBATOR_OK and changes nothing. It never allocates or frees.
 * CPU RAM, cartridge RAM (PRG RAM and CHR RAM), the registers A, X and Y and
 * the host's input state are kept, so battery saves survive. The controller
 * strobe and shift registers and a pending OAM DMA are cleared. Mapper
 * registers are kept, so the reset vector is read through the board's current
 * banks, except the block register of the mapper 37 and 47 multicarts: it
 * returns to block 0 before the vector is read, so the cartridge's menu runs
 * again. Their MMC3 registers are kept.
 * The CPU sets the I flag, clears a JAM latch, lowers S by 3 and takes
 * the reset vector in 7 bus cycles, which count in ticks; frame_number does
 * not change.
 * The PPU restarts at the top of the picture (scanline 0, dot 0) and ignores
 * writes to $2000, $2001, $2005 and $2006 until the end of the next vblank:
 * 29,667 CPU cycles from the reset (NESdev documents about 29,658). Its
 * control, mask, scroll latch and read buffer are cleared; v, status, OAM
 * address and video memory are kept. The APU is silenced as by a $4015 = 0
 * write, its IRQs are cleared and the last $4017 mode is re-applied; its
 * output filters are kept. Load is unchanged: no write-ignore window and no
 * startup sequence at power-on, so frame and audio hashes from load stay. */
nesturbator_status nesturbator_reset(nesturbator *inst);

/* Battery-backed memory. The core does no file I/O: it hands the host a span
 * of its own memory and counts the CPU writes that reach it, and the host
 * keeps the file.
 *
 * Mapper 1 (MMC1) cartridges carry PRG RAM laid out as [V bytes work][N bytes
 * NVRAM], work RAM first. The save span is the N battery bytes; a SOROM image
 * with a work half exposes only its battery half. The size comes from the
 * header: iNES 1 gives 8 KiB (32 KiB above 256 KiB of PRG), all of it battery
 * when flag 6 bit 1 is set and none otherwise; NES 2 gives V from the low
 * and N from the high nibble of byte 10, and its battery bit must equal N != 0.
 * Sizes for iNES 1 mapper 1: PRG up to 256 KiB with battery, an 8 KiB span;
 * above 256 KiB, 32 KiB; without battery, the RAM is work RAM and there is no
 * span. V = N = 0 leaves $6000-$7FFF as open bus. An iNES 1 SOROM dump gets
 * 8 KiB (its work half cannot be told apart); a true SOROM needs a NES 2
 * header. Mapper 4 (MMC3) uses the same layout with V and N each 0 or 8 KiB;
 * an iNES 1 MMC3 image always gets 8 KiB (battery when flag 6 bit 1 is set), so
 * a game that expects no RAM needs a NES 2 header with V = N = 0.
 *
 * nesturbator_get_memory writes the span to *data and *size. A NULL inst, data
 * or size, or a kind other than NESTURBATOR_MEMORY_SAVE_RAM, returns
 * NESTURBATOR_ERR_ARGUMENT and writes nothing. No cartridge, or a cartridge
 * without a span, returns NESTURBATOR_OK with NULL and 0. The pointer is valid
 * from a successful load until unload, the next successful load or destroy;
 * nesturbator_reset, nesturbator_load_state (it copies into the same
 * allocation) and a refused load keep it. The host copies a saved file
 * in after load and before the first frame, and may read the span at any time
 * between calls.
 *
 * nesturbator_save_generation counts CPU bus writes that reached the span
 * while the board had that RAM enabled and writable, whether or not the byte
 * changed; a read-modify-write counts both of its writes. It runs from
 * nesturbator_create and never resets or decreases, so hosts compare it with
 * != . Load (including trainer bytes), reset, unload and writes the host makes
 * through the pointer do not count. A state load counts once when it changes
 * the battery bytes (the state's span differs from the instance's) and not at
 * all when it leaves them unchanged; a refused load never counts. So loading
 * the same state again, as rewind does, never moves it. See
 * nesturbator_load_state. nesturbator_save_generation(NULL) is 0. */
enum nesturbator_memory { NESTURBATOR_MEMORY_SAVE_RAM = 0 };
typedef enum nesturbator_memory nesturbator_memory;

nesturbator_status nesturbator_get_memory(nesturbator *inst, nesturbator_memory kind,
                                          uint8_t **data, size_t *size);
uint64_t nesturbator_save_generation(const nesturbator *inst);

/* Save states. A state is the whole machine at a frame boundary, in a fixed-size byte string
 * that is the same on every platform: save, load into any instance holding the same cartridge,
 * and every later frame, audio sample and tick equals the uninterrupted run's. The library does
 * no file I/O and never allocates for a state; the host owns the buffer. CPU NMI history stores
 * the sampled asserted line, captured request and last instruction poll independently: $2002,
 * PPUCTRL disable and pre-render clear can lower the derived line without revoking a captured
 * recognized request or a poll awaiting service. A late recognized request remains pending until an
 * instruction reaches its NMI poll point. A newly sampled input during post-choice entry inhibition
 * is stored separately as an unrecognized candidate: it must remain asserted through the first
 * handler opening; release before that point cancels it. This preserves the source-qualified
 * finite-margin recognition window without promising physical precedence at an exact phase tie.
 * IRQ's retained close-edge level, latest raw bus poll and accepted instruction poll are saved
 * independently from the live IRQ line. Loading preserves acceptance even if the source was
 * cleared after the poll, until shared entry arbitration selects NMI or IRQ; it never resamples a
 * tied PPU edge. An active BRK/IRQ/NMI entry stores
 * its origin, next unperformed bus action, selected vector pair and (between vector-byte reads) its
 * low byte. Only reachable completed-action stages are accepted. Public instruction/frame calls
 * stay synchronous: they finish any restored entry before the next instruction boundary, and do
 * not expose an exact mid-entry stop.
 *
 * nesturbator_state_size returns the exact state length for the loaded cartridge and region.
 * It returns 0 for a NULL instance or no cartridge and stays constant until replacement or unload.
 * It does not change the instance.
 *
 * nesturbator_save_state writes exactly nesturbator_state_size bytes to buf and leaves any bytes
 * beyond them alone. It changes nothing in the instance and writes buf only when it returns
 * NESTURBATOR_OK. A NULL buf is never a size query; call nesturbator_state_size for that.
 * Checks in order: inst or buf NULL gives NESTURBATOR_ERR_ARGUMENT; no cartridge gives
 * NESTURBATOR_ERR_STATE_CARTRIDGE; capacity below the state size gives
 * NESTURBATOR_ERR_BUFFER_TOO_SMALL. Saving a jammed instance succeeds.
 *
 * nesturbator_load_state replaces the instance's machine state with the state's, all or nothing:
 * every refusal leaves the instance byte for byte as it was. size must equal
 * nesturbator_state_size exactly; padded or truncated input is refused. Checks in order:
 *  1. inst or buf NULL gives NESTURBATOR_ERR_ARGUMENT.
 *  2. size below the 64-byte header gives NESTURBATOR_ERR_STATE_SIZE.
 *  3. A bad magic, or a format version other than NESTURBATOR_STATE_FORMAT_VERSION, gives
 *     NESTURBATOR_ERR_STATE_FORMAT.
 *  4. No cartridge loaded or a mismatch in mapper, submapper, board, resolved region or ROM CRC-32
 *     gives NESTURBATOR_ERR_STATE_CARTRIDGE. Identity comes
 *     before length because the length depends on the cartridge.
 *  5. size other than nesturbator_state_size, or other than the header's total size, gives
 *     NESTURBATOR_ERR_STATE_SIZE.
 *  6. A CRC-32 mismatch gives NESTURBATOR_ERR_STATE_CHECKSUM.
 *  7. A header size other than 64, a reserved header byte other than zero, or any field out of
 *     range gives NESTURBATOR_ERR_STATE_INVALID. Out of range includes a PPU position more than
 *     one dot (8 NTSC ticks or 10 PAL ticks) ahead of the header's ticks or a whole frame or more
 *     behind them, a PAL frame number ahead of the elapsed ticks, and a
 *     header ticks above 2^62 (a count near 2^64 would wrap the frame loop), so a hostile state
 *     cannot make the next frame run for longer than about one frame of emulated work. A pending
 *     mapper 69 IRQ, on either board, with IRQ control other than 0x81 (counter enable and output)
 *     is refused here too, because the board cannot raise it. The one accepted NTSC lead is the
 *     deferred second $2006 write at a tile boundary, which leaves the
 * PPU one address dot past the CPU. A flipped byte therefore reports the first check it breaks: the
 * magic or version gives FORMAT, an identity field gives CARTRIDGE, the total size gives SIZE, and
 * any other byte, including the recorded behaviour revision, gives CHECKSUM. The behaviour revision
 * is recorded and not enforced, so a state saved before an emulation fix loads but may diverge.
 * Test oracles that require the current behavior must explicitly bind the recorded revision,
 * content and intended absolute frame in addition to successful native loading. A displayed
 * frame (including a host's run-ahead lead) does not prove committed state or speculative audio.
 * Host containers are outside this native API; the test-only RetroArch reader qualifies one
 * measured uncompressed released-binary envelope and a bounded visible-marker window.
 * The POSIX session-control harness allocates a unique scratch root per invocation so retained
 * output from an earlier run cannot collide when the operating system reuses a process ID.
 * The registered libretro host tests select their battery and run-ahead fixtures by exact,
 * case-sensitive final filename; their CMake wrapper hashes the supplied special-file copy
 * against its manifest record before host launch. Slash always separates components; backslash
 * also separates them on Windows and is an ordinary filename byte on POSIX. The role self-test
 * covers adversarial names and path edges, while identity controls reject corrupted copies before
 * launch. The wrapper's argv probe recreates its owned output directory on every run before
 * checking paths with spaces, semicolons and backslashes; stale captures cannot satisfy it.
 * Direct host calls do not authenticate files.
 * Its negative controls distinguish native-valid wrong origins and stale revisions from parse
 * or checksum failures; screenshots qualify displayed identity, not every saved machine field.
 * The separate private progression verdict binds each displayed observation to one retained
 * native origin and rejects ambiguous frame candidates. A valid prefix is evidence only for that
 * declared continuation; the complete host path separately checks its load-plus-one-frame probe,
 * fixed original and rewound origins, paced coarse rewind and measured run-ahead display lead.
 * The network driver gives each attempt a private local tree and monotonic child, operation and
 * attempt deadlines. Its owned command-port lock is released if attempt-tree or journal setup
 * fails, preserving the setup status before any host or transport starts. It validates all
 * sixteen displayed-state boundaries against the generated
 * absolute-frame marker window, retaining native origins before slot reuse. Only the exact
 * read-only readiness reply retries; only a complete exact reply for the isolated path is accepted,
 * after its child exits or is reaped. The 1-second nc timeout sits inside a 5-second supervised
 * child slice, further capped by live operation and attempt time. Actions, state saves/loads,
 * screenshots and QUIT are one-shot, except for the prescribed forty individually paced rewind
 * sends. A hosted fault wrapper applies only to those one-shot mutations; readiness reads use the
 * real local transport, and interruption cleanup reaps the wrapper's owned send child. This is
 * bounded local test evidence and does not guarantee that UDP sends reach a host. A separate pair
 * of valid startup captures must show strict forward progress before the first PAUSE_TOGGLE; the
 * next two equal-frame captures prove the toggle held before the original anchor is saved. A host
 * that starts paused or stalls fails closed rather than treating a static image as pause evidence.
 * Those two startup captures are retained outside the sixteen canonical boundaries. A UDP send
 * accepted by the local socket is not proof that RetroArch received it; each retained image and
 * native origin is checked by the shared progression verdict. The journal writes and sanitizes
 * each row in one Perl process, using one monotonic observation for attempt elapsed/remaining time.
 * Repeated post-bootstrap clock samples and bounded nonempty artifact hashes use frame_index's
 * native runner clock and shared FNV-1a reader, avoiding interpreter work inside timed polls.
 * Clock/hash latency controls retain the exact load-send failure and 25000-ms readiness-plus-
 * cleanup bound; frozen vectors check the unchanged 1 MiB hash cap and streaming boundaries.
 * Supervised polling delays use fractional platform sleep under the unchanged child budget.
 * Operation timing fields precede the active marker so a signal cannot journal a partial
 * deadline; a real TERM control covers readiness initialization alongside sleep-cost and
 * genuine sleep-overrun controls, with failed journal/trace rows retained in CTest output.
 * The POSIX interruption harness and its private selector share one unchanged TERM assertion:
 * genuine grep runs once, with its numeric status and exact output bytes retained separately
 * from recorder status. Binary pre/post journal snapshots copy through one open handle and bind
 * that handle's device, inode and size; they do not identify the bytes grep read. Synthetic tests
 * cover statuses 0, 1 and controlled 2, recorder errors, pathname replacement and event ownership.
 * The POSIX shell session controls carry the retroarch-session CTest label. Local ci runs the
 * full matrix; hosted ci-build delegates it to dedicated jobs, Linux on pull requests and macOS
 * on all-platform runs. Short-run ASan omits this shell matrix while retaining native host checks.
 * Hosted build lanes clear native hash output before testing and upload the same hashes.txt
 * generated and pin-checked by CTest; six-platform equality still checks its full inventory.
 * The no-skip inventory policy extracts each test object once before querying its properties.
 * The test-only QUIT grace override is STATE_SESSION_TEST_QUIT_GRACE_MS; production operation
 * deadlines and the library's interrupt, presentation and state contracts are unchanged.
 * Cooperative local session invocations reserve loopback TCP port 55355 with a bound, non-listening
 * SOCK_STREAM descriptor held at FD 9, separate from the host UDP command transport.
 * Bundled Perl binds and validates the descriptor, then
 * re-enters the eight-argument shell driver in the same PID while carrying the original monotonic
 * start sample. Release closes only that descriptor after owned children and the host are reaped;
 * it never unlinks or renames a shared path. Legacy lock and owner-sidecar paths are read-only
 * refusal observations, not ownership authority. Test-only port selection and release rendezvous
 * stay inside the harness; a private lock-reservation.tsv records the observed address, port, PID
 * and descriptor observations. Device and inode may both be zero and never establish ownership.
 * The harness observes inherited FD 9 independently before delegating to the real writer, binds
 * provenance to the actual driver and invocation, and collects launched children once on failure.
 * Release-gate FIFO reads and writes, including partial lines, share the remaining attempt and
 * cleanup deadline. The driver closes FD 9 in outliving command children. SIGKILL closes
 * the driver's descriptor but cannot guarantee cleanup or teardown of a noncooperating host.
 * The local reservation coordinates cooperating invocations that bind the same address and port;
 * it does not claim same-UID isolation or control over arbitrary processes that ignore it.
 * A source-only interruption trace include is shared by the driver and harness. The POSIX test
 * harness derives its source root from the canonical path of its executing script, then validates
 * the supplied driver and fixed trace include against that root before sourcing or launching host
 * or transport work. The serial retroarch.session.source_root test runs its preflight in the
 * POSIX ci and asan lanes. It exercises the repository root, CTest binary cwd and
 * an owned cwd containing spaces, and rejects a copied driver/include before the copied include can
 * run. Each cwd repeats all four finalizer faults and checks wait 143, the exact first reason,
 * cleanup_anomaly=0, oracle not-run and exact-port re-entry after owned-child reap. Before fixture
 * or driver work, offline checks call the actual writer and validator through handler entry,
 * journal close and cleanup. The exact 16-field trace admits host/child PIDs as positive decimal
 * or unavailable after cleanup clears them, while liveness remains unavailable when kill-0 is
 * inconclusive. Validation binds the unique invocation and observed driver PID, event sequence,
 * monotonic samples and reason-specific field checks. The shared capture boundary receives the
 * owned session ID explicitly; its nested `capture` directory name does not choose identity. The
 * offline selector uses the same boundary and final validator for two independently identified
 * sessions under `session-A/capture` and `session-B/capture`, rejecting wrong expected IDs, mixed
 * outer or inner rows and cross-session ledger reuse. An invalid ID marks the recorder unusable
 * without replacing the genuine assertion status. These identity checks supplement the seven
 * capture cases and 40 retained trace cases (36 original plus four lock controls), all without
 * launching the driver. Eleven lifecycle/QUIT cases require stable host/child PID observations in
 * the first two rows, live-with-PID consistency, unavailable observations to remain admissible,
 * final PID/liveness clearing and no QUIT before journal close. The retained mixed-ID observation
 * remains unchanged. The two-session examples remain generic ten-row identity checks. The actual
 * interruption control passes observed driver, host and harness PIDs to a separate strict 21-row
 * admission gate before recorder acceptance. It requires the exact event order, eight fields,
 * role-specific PIDs, statuses and details, contiguous sequence, nondecreasing monotonic time and
 * a final newline. Recorder rejection remains separate from the genuine assertion decision, and
 * host-after-wait preserves the kill-0 ambiguity. Trace field 14 reports the invocation's
 * validated held socket descriptor, not filesystem occupancy. Occupied, dangling, stale or
 * replaced legacy paths grant no authority to mutate them; they cause a conservative refusal.
 * A cleanup QUIT request write failure records zero sends when possible and emits
 * CLEANUP_REQUEST_WRITE_FAILED; owned teardown still preserves the original exit status.
 * The prior corrected candidate
 * `0268d3450f64392911a187ce5c040847fda5f8f8` passed focused CI 10/10, ASan 2/2 and normal CI
 * 649/649 with three ZIPs. Its source remained unchanged at review candidate
 * `7a6b1aaa87c9f8eb244aa1e901becc32352ecf4e`, whose independent review left five open findings;
 * these historical results do not accept this correction. The authoritative corrected-source
 * candidate/result register for Plan 17 gates and review is
 * `.planning/phases/16-host-evidence-and-roadmap/16-17-SOURCE-ACCEPTANCE.md`. The original
 * historical assertion and native timing causes remain unknown. Fresh native/exact-head acceptance
 * and owner consent, plus actual release publication, remain separate work in Plans 07 and 08.
 * A stopped operation uses its captured terminal observation, a live operation uses the row
 * observation, and an inactive row carries the last completed operation values. The focused
 * readiness control runs the delayed exact-reply and response-stall full prefixes once each, in
 * order. Its timing line is emitted before the strict full-driver duration assertion, preserving
 * available phase measurements and sanitized driver status/reason on failure; unavailable phases
 * stay explicitly unavailable. Its enclosing test interval includes fixture generation, captures,
 * native validation and cleanup, distinct from each readiness operation interval. The registered
 * readiness test also checks the timing report with synthetic over-bound measurements. The required
 * pinned-host run uses generated marker content in a distinct session, requires the complete
 * sixteen-boundary verdict, and checks dropped/doubled
 * advances and a native-valid wrong-origin branch through that same verdict. The test-only
 * prefix validator retains cold-start rendering when a displayed image is the native anchor,
 * because frame pixels are not serialized; for later targets it loads the already validated anchor
 * before advancing, skipping the overwritten pre-load replay. One bounded local comparison showed
 * a lower third-prefix process time but no overall readiness improvement, and does not identify
 * or clear the separate hosted timing failures. These observations prove the declared displayed
 * progression and retained origins; they do not prove every committed
 * machine field or audio. Portable whole-state and audio tests retain their broader proofs. Loading
 * restores frame_number and ticks, so the first frame after a load reports the frame number and
 * ticks of the uninterrupted run. The video frame buffer, caller's PCM output and transient
 * staged PCM are not in a state; APU sample phase and synthesizer/filter history are saved machine
 * state, including when frame zero has emitted no PCM. PAL also saves unread PCM generated for
 * later frames. Load never
 * returns NESTURBATOR_STOP_JAM: a state saved after a JAM opcode restores the latch and the next
 * nesturbator_run_frame returns NESTURBATOR_STOP_JAM, and a state saved before one clears it.
 *
 * Layout (every length and offset is in bytes; every multi-byte field is little-endian, written
 * one byte at a time, never as a struct copy):
 *    0  8  magic 89 4E 54 53 0D 0A 1A 0A, so text-mode transfers break it
 *    8  2  format version, NESTURBATOR_STATE_FORMAT_VERSION
 *   10  2  header size, 64
 *   12  4  total size, equal to nesturbator_state_size
 *   16  4  behaviour revision, NESTURBATOR_BEHAVIOUR_REVISION of the saving library
 *   20  2  mapper id
 *   22  1  submapper
 *   23  1  region, 0 for NTSC or 1 for PAL
 *   24  4  ROM CRC-32 (IEEE, reflected polynomial 0xEDB88320) of the 16 iNES header bytes (byte 15
 *          counted as zero), the PRG ROM and the CHR ROM; not CHR RAM, not the trainer
 *   28  4  state CRC-32 of every byte of the state except these four
 *   32  8  frame_number
 *   40  8  ticks
 *   48  1  board selection, 0 for default boards and 1 for FC-GMK
 *   49 15  reserved, zero
 * The machine fields follow, then the whole PRG RAM, then the 8 KiB CHR RAM when the board has
 * it. PAL adds a 16-bit unread sample count and 1024 signed 16-bit PCM slots after the synthesis
 * history. Samples are in playback order with zero padding. A state carries no pointer, host path,
 * time stamp or padding. Battery RAM is part of the PRG RAM, so a load replaces it; rewinding past
 * an in-game save reverts the save RAM. */
size_t nesturbator_state_size(const nesturbator *inst);
nesturbator_status nesturbator_save_state(const nesturbator *inst, void *buf, size_t capacity);
nesturbator_status nesturbator_load_state(nesturbator *inst, const void *buf, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* NESTURBATOR_H */
