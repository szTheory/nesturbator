/* PPU memory, registers, dot clock and native background output. */
#include "internal.h"
#include <string.h>

/* Cache timing values used by the register and I/O latch paths. The main
   dot loop receives the region as a constant at its two entry points. */
void nesturbator__ppu_refresh_timing_profile(struct nesturbator *nes)
{
    if (nes->ppu.dot_ticks != 0u)
        return;
    uint8_t pal = (uint8_t)(nes->cart.region == NESTURBATOR_REGION_PAL);
    nes->ppu.dot_ticks = pal != 0u ? 10u : 8u;
    nes->ppu.pre_render_line = pal != 0u ? 311u : 261u;
}

static int pal_oam_refresh_active(const struct nesturbator *nes)
{
    return nes->cart.region == NESTURBATOR_REGION_PAL && nes->ppu.scanline >= 265u &&
           nes->ppu.scanline <= 310u;
}

/* Drives the PPU address bus, the 14 bits on the pins, and reports bit 12 to the board. Every
   PPU address goes through here, so this is the only writer of ppu.bus_addr. Both edges are
   reported with the tick of the dot that caused them and the core applies no filter: a board
   such as the MMC3 decides which edges count. [NESdev Wiki, MMC3 and PPU rendering] The dots
   in this file are 1-based; the MMC3 page's 260 and 324 are 0-based, so the same edges are at
   dots 261 and 325 here. */
static void set_bus(struct nesturbator *nes, uint16_t addr)
{
    addr &= 0x3fffu;
    nes->ppu.bus_addr = addr;
    uint8_t level = (uint8_t)((addr >> 12) & 1u);
    if (level != nes->map.a12) {
        nes->map.a12 = level;
        if ((nes->map.watch & NESTURBATOR_WATCH_PPU_A12) != 0u)
            nes->map.ops.ppu_a12(nes, level, nes->ppu.ppu_ticks);
    }
}

/* A $2001 rendering-enable or disable written while the PPU is on an active
   line takes effect about three dots after the write, the low end of the
   documented three-to-four-dot effect delay. [HWP.04] The delay is bounded to
   that transition: writes outside the active lines apply at once. */
#define PPU_MASK_EFFECT_DELAY 3u

/* The fetch pipeline runs when background or sprites are on, on the visible lines and the
   pre-render line. Otherwise the bus shows v. [NESdev Wiki, PPU rendering and PPU scrolling] */
static int rendering_active_on_line(const struct nesturbator__ppu *ppu, uint16_t pre_render_line)
{
    return (ppu->mask & 0x18u) != 0u && (ppu->scanline < 240u || ppu->scanline == pre_render_line);
}

static int rendering_active(const struct nesturbator *nes)
{
    return rendering_active_on_line(&nes->ppu, nes->ppu.pre_render_line);
}

/* Coarse X increment with nametable wrap. [NESdev Wiki, PPU scrolling "Wrapping around"] */
static void inc_coarse_x(struct nesturbator *nes)
{
    uint16_t v = nes->ppu.v;
    if ((v & 0x001fu) == 31u)
        v = (uint16_t)((v & ~0x001fu) ^ 0x0400u);
    else
        v = (uint16_t)(v + 1u);
    nes->ppu.v = v;
}

/* Y increment: fine Y, then coarse Y, which wraps at 29 with a vertical nametable switch and at
   31 without one. [NESdev Wiki, PPU scrolling "Wrapping around"] */
static void inc_y(struct nesturbator *nes)
{
    uint16_t v = nes->ppu.v;
    if ((v & 0x7000u) != 0x7000u) {
        v = (uint16_t)(v + 0x1000u);
    } else {
        v = (uint16_t)(v & ~0x7000u);
        uint16_t y = (uint16_t)((v & 0x03e0u) >> 5);
        if (y == 29u) {
            y = 0u;
            v ^= 0x0800u;
        } else if (y == 31u) {
            y = 0u;
        } else {
            y = (uint16_t)(y + 1u);
        }
        v = (uint16_t)((v & ~0x03e0u) | (uint16_t)(y << 5));
    }
    nes->ppu.v = v;
}

/* Dot 257: v takes the horizontal bits of t. [NESdev Wiki, PPU scrolling] */
static void copy_horizontal(struct nesturbator *nes)
{
    nes->ppu.v = (uint16_t)((nes->ppu.v & ~0x041fu) | (nes->ppu.t & 0x041fu));
}

/* Pre-render dots 280-304: v takes the vertical bits of t. [NESdev Wiki, PPU scrolling] */
static void copy_vertical(struct nesturbator *nes)
{
    nes->ppu.v = (uint16_t)((nes->ppu.v & ~0x7be0u) | (nes->ppu.t & 0x7be0u));
}

/* One helper per access kind computes the address from live state, so an address dot and its
   read dot use the same formula and cannot diverge. [NESdev Wiki, PPU scrolling "Tile and
   attribute fetching" and PPU rendering] */
static uint16_t nt_address(const struct nesturbator *nes)
{
    return (uint16_t)(0x2000u | (nes->ppu.v & 0x0fffu));
}

static uint16_t at_address(const struct nesturbator *nes)
{
    uint16_t v = nes->ppu.v;
    return (uint16_t)(0x23c0u | (v & 0x0c00u) | ((v >> 4) & 0x38u) | ((v >> 2) & 0x07u));
}

/* Bit 12 is PPUCTRL bit 4, bits 4-11 are the fetched tile and bits 0-2 are fine Y; the high
   plane is 8 higher. */
static uint16_t bg_pattern_address(const struct nesturbator *nes, unsigned plane)
{
    uint32_t addr = ((uint32_t)(nes->ppu.control & 0x10u) << 8) | ((uint32_t)nes->ppu.bg_nt << 4) |
                    (uint32_t)((nes->ppu.v >> 12) & 7u);
    return (uint16_t)(addr + (plane != 0u ? 8u : 0u));
}

/* An address dot drives the bus and ALE keeps the low 8 bits. */
static void address_dot(struct nesturbator *nes, uint16_t addr)
{
    set_bus(nes, addr);
    nes->ppu.ale_latch = (uint8_t)(addr & 0xffu);
}

/* A read dot rebuilds the high 6 bits from live state and takes the low 8 from ALE, then reads.
   If PPUCTRL or the fetched state changed since the address dot, A12 can change here.
   [NESdev Wiki, PPU rendering] source names the fetch so a board can tell a sprite read from a
   background read of the same address (enum nesturbator__ppu_source). */
static inline uint8_t read_dot(struct nesturbator *nes, uint16_t live, uint8_t source)
{
    set_bus(nes, (uint16_t)((live & 0x3f00u) | nes->ppu.ale_latch));
    uint8_t byte = nesturbator__ppu_fetch(nes, nes->ppu.bus_addr, source);
    nes->ppu.fetch_byte = byte;
    return byte;
}

/* Pattern shifters shift in 0 for the low plane and 1 for the high plane; the attribute
   shifters shift in their latch. [NESdev Wiki, PPU rendering "constants 1 for the high
   bitplane and 0 for the low bitplane"] */
static void shift_background(struct nesturbator *nes)
{
    struct nesturbator__ppu *ppu = &nes->ppu;
    ppu->bg_shift_lo = (uint16_t)((uint32_t)ppu->bg_shift_lo << 1);
    ppu->bg_shift_hi = (uint16_t)(((uint32_t)ppu->bg_shift_hi << 1) | 1u);
    ppu->at_shift_lo = (uint8_t)((ppu->at_shift_lo << 1) | ppu->at_latch_lo);
    ppu->at_shift_hi = (uint8_t)((ppu->at_shift_hi << 1) | ppu->at_latch_hi);
}

static void reload_shifters(struct nesturbator *nes)
{
    struct nesturbator__ppu *ppu = &nes->ppu;
    ppu->bg_shift_lo = (uint16_t)((ppu->bg_shift_lo & 0xff00u) | ppu->bg_lo);
    ppu->bg_shift_hi = (uint16_t)((ppu->bg_shift_hi & 0xff00u) | ppu->bg_hi);
    ppu->at_latch_lo = (uint8_t)(ppu->bg_at & 1u);
    ppu->at_latch_hi = (uint8_t)((ppu->bg_at >> 1) & 1u);
}

/* The eight-dot tile fetch: NT, AT, pattern low, pattern high, two dots each,
   chosen by one switch on (dot - 1) & 7. The coarse X increment follows the high-plane read,
   and Y follows it at dot 256. [NESdev Wiki, PPU rendering and PPU scrolling] */
static void background_access(struct nesturbator *nes)
{
    struct nesturbator__ppu *ppu = &nes->ppu;
    switch ((ppu->dot - 1u) & 7u) {
    case 0u:
        address_dot(nes, nt_address(nes));
        break;
    case 1u:
        ppu->bg_nt = read_dot(nes, nt_address(nes), NESTURBATOR__PPU_NT);
        break;
    case 2u:
        address_dot(nes, at_address(nes));
        break;
    case 3u: {
        uint8_t byte = read_dot(nes, at_address(nes), NESTURBATOR__PPU_AT);
        ppu->bg_at = (uint8_t)((byte >> (((ppu->v >> 4) & 4u) | (ppu->v & 2u))) & 3u);
        break;
    }
    case 4u:
        address_dot(nes, bg_pattern_address(nes, 0u));
        break;
    case 5u:
        ppu->bg_lo = read_dot(nes, bg_pattern_address(nes, 0u), NESTURBATOR__PPU_BG_PATTERN);
        break;
    case 6u:
        /* Dots 63 and 255 are the case-6 background dots that clear the OAM2
           overflow latch while rendering is active (this path runs only then).
           Testing the latch first keeps the cost to one check on the other
           case-6 dots. [HWP.18 obj_eval; AccuracyCoin Frozen OAM2 Increment] */
        if (ppu->oam2_overflow != 0u && (ppu->dot == 63u || ppu->dot == 255u))
            ppu->oam2_overflow = 0u;
        address_dot(nes, bg_pattern_address(nes, 1u));
        break;
    default:
        ppu->bg_hi = read_dot(nes, bg_pattern_address(nes, 1u), NESTURBATOR__PPU_BG_PATTERN);
        inc_coarse_x(nes);
        if (ppu->dot == 256u)
            inc_y(nes);
        break;
    }
}

/* The scanline range test: the next line minus the byte position is within the sprite height.
   The copied X byte repeats this same test. Only visible lines evaluate; the pre-render line
   does not. [AccuracyCoin Misaligned OAM behavior, tests 4-7; NESdev Wiki, PPU sprite
   evaluation: "Sprite evaluation does not happen on the pre-render scanline"] */
static int sprite_in_range(const struct nesturbator__ppu *ppu, uint8_t position)
{
    /* The line is taken at the compare. Y+1 wraps at eight bits on the 2C02. [HWP.02][HWP.06] */
    uint16_t target = (uint16_t)(ppu->scanline + 1u);
    uint16_t top = (uint16_t)position + 1u;
    uint8_t height = (ppu->control & 0x20u) != 0u ? 16u : 8u;
    return target >= top && target < top + height;
}

/* Store a primary OAM walk position computed as an 8-bit address. A result past
   $FF wraps to the start of OAM and marks evaluation done; the walk itself goes on.
   [AccuracyCoin Misaligned OAM behavior, LUTs and tests 2-7; NESdev Wiki, PPU
   sprite evaluation, step 4] */
static void set_eval_address(struct nesturbator__ppu *ppu, uint16_t address, uint16_t mask)
{
    if (address > 0xffu)
        ppu->eval_done = 1u;
    address = (uint16_t)(address & mask & 0xffu);
    ppu->eval_n = (uint8_t)(address >> 2);
    ppu->eval_m = (uint8_t)(address & 3u);
}

/* Step one byte through primary OAM. The sprite index is six bits: leaving entry
   63 wraps to 0 and marks evaluation done. [NESdev Wiki, PPU sprite evaluation] */
static void eval_step_byte(struct nesturbator__ppu *ppu)
{
    ppu->eval_m = (uint8_t)((ppu->eval_m + 1u) & 3u);
    if (ppu->eval_m == 0u) {
        ppu->eval_n = (uint8_t)((ppu->eval_n + 1u) & 63u);
        if (ppu->eval_n == 0u)
            ppu->eval_done = 1u;
    }
}

/* The secondary-OAM address is five bits. It advances four times per copied
   sprite during evaluation and four times per fetch slot at 8-dot offsets 0, 1,
   2 and 7; a step past 31 wraps to 0 and raises the overflow latch, which
   inhibits further increments. [HWP.18 obj_eval; NESdev Wiki, PPU sprite
   evaluation] */
static void oam2_increment(struct nesturbator__ppu *ppu)
{
    if (ppu->oam2_overflow != 0u)
        return;
    if (ppu->oam2_addr == 31u) {
        ppu->oam2_addr = 0u;
        ppu->oam2_overflow = 1u;
    } else {
        ppu->oam2_addr++;
    }
}

/* A fetch reads the secondary-OAM byte the counter points at. Once the
   overflow latch is set the address is frozen at 0, so the Y, tile, attribute
   and X fields of every slot read OAM2[0]. [AccuracyCoin Frozen OAM2 Increment,
   tests 2-4; NESdev Wiki, PPU sprite evaluation] */
static uint8_t oam2_fetch_byte(const struct nesturbator__ppu *ppu, unsigned slot, unsigned byte)
{
    uint16_t index = ppu->oam2_overflow != 0u ? 0u : (uint16_t)(slot * 4u + byte);
    return ppu->secondary_oam[index];
}

/* Dots 1-64 clear secondary OAM: dot 1 resets the address and each even dot writes $FF and
   advances. The clear never raises the overflow latch (dot 63 clears it before the 32nd step);
   a latch already up pins the write to index 0. The evaluation counters drop with the slots
   they count, together, so a skipped dot 65 never copies into a slot that is gone. [NESdev
   Wiki, PPU sprite evaluation step 1 and PPU signals] */
static void oam2_clear_dot(struct nesturbator__ppu *ppu)
{
    if (ppu->dot == 1u) {
        ppu->oam2_addr = 0u;
        return;
    }
    if ((ppu->dot & 1u) != 0u)
        return;
    ppu->secondary_oam[ppu->oam2_addr] = 0xffu;
    if (ppu->oam2_overflow == 0u)
        ppu->oam2_addr = (uint8_t)((ppu->oam2_addr + 1u) & 31u);
    ppu->eval_count = 0u;
    ppu->eval_copy_remaining = 0u;
    ppu->eval_remaining = 0u;
    ppu->eval_done = 0u;
}

/* The pre-render line, with rendering on. It neither clears nor evaluates secondary OAM and
   writes nothing to it: dot 1 and dot 65 reset the secondary-OAM address, even dots 2-64 advance
   it as the clear does (unless the overflow latch is up), and dot 65 forces the sprite-zero flag
   to 0. Dots 65-256 show the secondary-OAM byte at the address on $2004; no source states that
   view, it is a model choice recorded in the header. The fetch that follows loads whatever
   secondary OAM holds. [NESdev forum t=26291, Fiskbit, 9 Oct 2025: "OAM2 init cannot clear
   OAM2", the fetch phase "should work as normal, so it will load the 8 sprites from OAM2";
   NESdev Wiki, PPU sprite evaluation] */
static void prerender_dot(struct nesturbator__ppu *ppu)
{
    unsigned dot = ppu->dot;
    if (dot == 1u) {
        ppu->oam2_addr = 0u;
    } else if (dot < 65u) {
        if ((dot & 1u) == 0u && ppu->oam2_overflow == 0u)
            ppu->oam2_addr = (uint8_t)((ppu->oam2_addr + 1u) & 31u);
    } else if (dot <= 256u) {
        if (dot == 65u) {
            ppu->oam2_addr = 0u;
            ppu->eval_sprite_zero = 0u;
        }
        ppu->eval_latch = ppu->secondary_oam[ppu->oam2_addr];
    }
}

/* OAM corruption. Turning rendering off on a visible line or the pre-render line leaves a pending
   corruption: on the first later rendering dot, OAM row 0 (bytes 0-7) is copied over OAM row
   `seed` and secondary-OAM byte 0 over byte `seed`, once. The seed is the secondary-OAM address
   counter at the moment of the change, taken after the landing dot's own step on this model's
   alignment (alignments 1 and 2: the write lands three dots later and the increment counts before
   use). Dots 1-64: the clear's address, 0 on dot 1 and one more on each even dot unless the
   overflow latch is up. Dots 65-256: the address rounded up to a multiple of 4 (a copy on the
   landing dot itself is not counted; that is an inference, no source says). Dots 257-320: the
   address after the fetch step, which resets at 257 and adds one at loop offsets 0, 1, 2 and 7
   unless the latch is up. Dots 321-340 and 0: the plain address, 0 after the 32 fetch steps, so
   the corruption changes nothing (a poster on NESdev forum t=24239 recalls that turning rendering
   off from dots 320-340 is safe; low-medium confidence). The source row is row 0 in every band, as
   the AccuracyCoin comment states; the Errata says "OAM1ADDR row", which differs only past row 0
   in dots 65-256. OAMADDR, palette memory and everything else are untouched. [AccuracyCoin.asm at
   commit 6bee919529289c555803b612b8c9e4f7eaaeeabb lines 14300-14420 "OAM Corruption": seed
   bands and the rows for landing dots 7, 9 and 10; NESdev Wiki, Errata and PPU registers] */
static uint8_t corruption_seed(const struct nesturbator__ppu *ppu)
{
    unsigned dot = ppu->dot;
    unsigned addr = ppu->oam2_addr;
    unsigned latch = ppu->oam2_overflow;
    if (dot == 1u)
        return 0u;
    if (dot < 65u) {
        if ((dot & 1u) == 0u && latch == 0u)
            addr = (addr + 1u) & 31u;
        return (uint8_t)addr;
    }
    if (dot <= 256u)
        return (uint8_t)(((addr + 3u) & ~3u) & 31u);
    if (dot <= 320u) {
        unsigned offset = dot - 257u;
        if (dot == 257u)
            addr = 0u;
        if (latch == 0u && ((offset & 7u) <= 2u || (offset & 7u) == 7u))
            addr = (addr + 1u) & 31u;
        return (uint8_t)addr;
    }
    return (uint8_t)addr;
}

static void corruption_apply(struct nesturbator__ppu *ppu)
{
    unsigned seed = ppu->corrupt & 31u;
    ppu->corrupt = 0u;
    if (seed == 0u)
        return;
    for (unsigned i = 0u; i < 8u; i++)
        ppu->oam[seed * 8u + i] = ppu->oam[i];
    ppu->secondary_oam[seed] = ppu->secondary_oam[0];
}

static void sprite_evaluate(struct nesturbator *nes, uint16_t pre_render_line, uint8_t pal)
{
    struct nesturbator__ppu *ppu = &nes->ppu;
    if (ppu->scanline > 239u) {
        /* OAM refresh is in the post-render/vblank lines and runs whether or
           not rendering is enabled. Keep it under this existing line gate. */
        if (pal != 0u && ppu->scanline >= 265u && ppu->scanline <= 310u && ppu->dot != 0u &&
            (ppu->dot & 1u) == 0u)
            ppu->oam_addr++;
        if (ppu->scanline == pre_render_line && (ppu->mask & 0x18u) != 0u)
            prerender_dot(ppu);
        return;
    }
    if ((ppu->mask & 0x18u) == 0u)
        return;
    /* Clearing and evaluation run only while rendering is enabled, so secondary
       OAM, eval_count and the OAM2 latch survive disabled scanlines. A
       rendering toggle before dot 257 then fetches the preserved slots.
       [AccuracyCoin Frozen OAM2 Increment, tests 2-4; NESdev Wiki, PPU sprite
       evaluation]

       Dots 1-64 only clear, so they leave before the evaluation tests below. */
    if (ppu->dot < 65u) {
        oam2_clear_dot(ppu);
        return;
    }
    if (ppu->dot == 65u) {
        ppu->eval_count = 0u;
        /* The sprite-zero flag is forced to 0 at dot 65 and set again only when the dot-66 read
           finds a sprite in range, so a stale 1 cannot make a hit. [NESdev forum t=26291] */
        ppu->eval_sprite_zero = 0u;
        /* OAMADDR at dot 65 sets where evaluation starts and which sprite counts as sprite 0; a
           misaligned address makes the first read a non-Y byte. Model limit: the walk takes
           OAMADDR only here. A later change does not move it and OAMADDR does not follow it,
           while the console steps OAMADDR itself. [NESdev Wiki, PPU registers (OAMADDR, OAMDATA)
           and PPU sprite evaluation; AccuracyCoin Misaligned OAM behavior and Arbitrary Sprite
           zero] */
        ppu->eval_n = (uint8_t)(ppu->oam_addr >> 2);
        ppu->eval_m = (uint8_t)(ppu->oam_addr & 3u);
        ppu->eval_remaining = 0u;
        ppu->eval_copy_remaining = 0u;
        /* Only the secondary-OAM address resets here; the overflow latch
           survives unless dots 63, 255 or 339 cleared it. [AccuracyCoin Frozen
           OAM2 Increment, tests 2-4; NESdev Wiki, PPU sprite evaluation] */
        ppu->oam2_addr = 0u;
        ppu->eval_done = 0u;
    }
    /* The overflow comparison result reaches the readable status bit on the following dot.
       AccuracyCoin TEST_2002FlagTiming distinguishes this from the compare dot at M2 fall. */
    if (ppu->eval_remaining == 3u && ppu->eval_count == 8u && (ppu->dot & 1u) != 0u)
        ppu->status |= 0x20u;
    /* The OAM2 overflow latch clears at dots 63, 255 and 339 while rendering
       is enabled. Those clears live in the fetch path, where the dot dispatch
       already exists, so the common per-dot evaluation path carries no extra
       latch test. The latch survives disabled scanlines and the dot-257
       address reset. [AccuracyCoin Frozen OAM2 Increment, tests 2-4; NESdev
       Wiki, PPU sprite evaluation] */
    if (ppu->dot > 256u)
        return;

    /* The 2C02 alternates primary-OAM reads and secondary-OAM writes. A
       selected Y is followed by three odd/even byte-copy pairs before n
       advances; after eight slots fill, a miss advances both n and m, so
       non-Y bytes can be mistaken for Y. An attribute byte has no bits 2-4.
       eval_latch holds what the even dot leaves on the OAM data bus: the byte
       written on a copy, the secondary-OAM byte on a read. [HWP.06; NESdev
       Wiki, PPU sprite evaluation and PPU OAM] */
    if ((ppu->dot & 1u) != 0u) {
        uint8_t byte = ppu->oam[(uint16_t)ppu->eval_n * 4u + ppu->eval_m];
        ppu->eval_latch = ppu->eval_m == 2u ? (uint8_t)(byte & 0xe3u) : byte;
        return;
    }
    /* After the walk, evaluation keeps attempting and failing to copy OAM[n][0],
       stepping n only, until horizontal blank: nothing is written, compared or
       flagged, and the even dot reads secondary OAM. A copy or overflow read in
       progress finishes first. This test comes first because the walk covers
       many dots on most lines. [NESdev Wiki, PPU sprite evaluation, step 4] */
    if (ppu->eval_done != 0u && (ppu->eval_copy_remaining | ppu->eval_remaining) == 0u) {
        ppu->eval_latch = ppu->secondary_oam[ppu->oam2_addr];
        ppu->eval_n = (uint8_t)((ppu->eval_n + 1u) & 63u);
        ppu->eval_m = 0u;
        return;
    }
    if (ppu->eval_copy_remaining != 0u) {
        uint16_t slot_base = (uint16_t)(ppu->eval_count - 1u) * 4u;
        /* Secondary OAM is filled in copy order, not indexed by the primary byte offset. */
        ppu->secondary_oam[slot_base + (4u - ppu->eval_copy_remaining)] = ppu->eval_latch;
        oam2_increment(ppu); /* four secondary-OAM writes per copied sprite */
        ppu->eval_copy_remaining--;
        /* The X byte is the fourth copied byte and repeats the Y range test. Out of
           range it advances one byte and masks with $FC, whatever secondary OAM
           holds; an aligned sprite lands on the next sprite and is unchanged.
           The address arithmetic is needed only on that fourth copy.
           [AccuracyCoin Misaligned OAM behavior, tests 4-7] */
        if (ppu->eval_copy_remaining == 0u) {
            uint16_t byte_address = (uint16_t)((uint16_t)ppu->eval_n * 4u + ppu->eval_m);
            if (!sprite_in_range(ppu, ppu->eval_latch)) {
                set_eval_address(ppu, (uint16_t)(byte_address + 1u), 0xfcu);
                return;
            }
        }
        eval_step_byte(ppu);
        return;
    }
    if (ppu->eval_remaining != 0u) {
        ppu->eval_remaining--;
        if (ppu->eval_remaining != 0u) {
            eval_step_byte(ppu);
        } else {
            /* ASSUMPTION: after the third overflow read an out-of-range byte realigns the
               address, (address + 1) & $FC, as a copied X byte does. AccuracyCoin.asm at
               commit 6bee919529289c555803b612b8c9e4f7eaaeeabb line 7574 gives that rule for
               the X byte and it is applied here by analogy; lines 2324-2326 say the walk
               continues normally after the ninth object. Neither, nor NESdev, states the
               rule for this read. */
            uint16_t next = (uint16_t)((uint16_t)ppu->eval_n * 4u + ppu->eval_m + 1u);
            set_eval_address(ppu, next, sprite_in_range(ppu, ppu->eval_latch) ? 0xffu : 0xfcu);
            ppu->eval_done = 1u;
        }
        ppu->eval_latch = ppu->secondary_oam[ppu->oam2_addr];
        return;
    }
    if (sprite_in_range(ppu, ppu->eval_latch)) {
        if (ppu->eval_count < 8u) {
            uint8_t slot = ppu->eval_count++;
            ppu->secondary_oam[(uint16_t)slot * 4u] = ppu->eval_latch;
            oam2_increment(ppu); /* the copied Y is one of the four writes */
            /* The sprite found in range on the dot-66 read is sprite zero; only slot 0 matters. */
            if (slot == 0u)
                ppu->eval_sprite_zero = (ppu->dot == 66u);
            eval_step_byte(ppu);
            ppu->eval_copy_remaining = 3u;
            return;
        } else {
            ppu->eval_remaining = 3u;
            eval_step_byte(ppu);
            ppu->eval_latch = ppu->secondary_oam[ppu->oam2_addr];
            return;
        }
    }
    /* Y out of range. With fewer than eight sprites the Y is still written at the
       secondary-OAM address, which stays, and the primary address advances 4 and is
       realigned with AND $FC. With eight, the even dot only reads, and n and m each
       advance by one without carry. [NESdev Wiki, PPU sprite evaluation, steps 2
       and 3b "increment n and m (without carry)"] */
    if (ppu->eval_count < 8u) {
        ppu->secondary_oam[ppu->oam2_addr] = ppu->eval_latch;
        set_eval_address(ppu, (uint16_t)((uint16_t)ppu->eval_n * 4u + ppu->eval_m + 4u), 0xfcu);
    } else {
        ppu->eval_latch = ppu->secondary_oam[ppu->oam2_addr];
        ppu->eval_m = (uint8_t)((ppu->eval_m + 1u) & 3u);
        ppu->eval_n = (uint8_t)((ppu->eval_n + 1u) & 63u);
        if (ppu->eval_n == 0u)
            ppu->eval_done = 1u;
    }
}

static uint8_t reverse_bits(uint8_t value)
{
    value = (uint8_t)(((value & 0x55u) << 1) | ((value >> 1) & 0x55u));
    value = (uint8_t)(((value & 0x33u) << 2) | ((value >> 2) & 0x33u));
    return (uint8_t)((value << 4) | (value >> 4));
}

/* Row of the sprite in `slot` on the line being fetched for: the low eight bits of the line
   minus the slot's Y, as an unsigned value that does not wrap in eight bits, so a Y past the
   line gives a huge row and is out of range. On a visible line the fetch is for the next line
   and the compare uses the current one, the same test as evaluation; line 261 is checked as line
   5, so a stale slot with Y = 3 shows its row 2 on line 0 and a hidden Y = $FF never does.
   [NESdev forum t=26291, Fiskbit, 9 Oct 2025: "the in-range check only uses the bottom 8 bits
   of the vertical counter"] */
static inline unsigned sprite_slot_row(const struct nesturbator__ppu *ppu, unsigned slot)
{
    return (unsigned)(ppu->scanline & 255u) - (unsigned)oam2_fetch_byte(ppu, slot, 0u);
}

static inline unsigned sprite_height(const struct nesturbator__ppu *ppu)
{
    return (ppu->control & 0x20u) != 0u ? 16u : 8u;
}

/* Pattern address of secondary OAM slot `slot` for the next scanline. The tile is the secondary-OAM
   byte whatever the slot holds: a cleared slot reads $FF, so an empty slot fetches tile $FF: in
   8x8 mode that is $0FF0 or $1FF0 by PPUCTRL bit 3, in 8x16 mode $1FE0-$1FFF (A12 high). The row
   comes from the slot's own Y and attribute bytes, as for a filled slot. The first empty slot
   holds sprite 63's Y, left by evaluation, and later ones hold $FF. In 8x16 mode the row picks
   tile $FE or $FF, and a board that latches on tile $FE, such as the MMC2, sees it. That later
   slots do so on lines 7-14, 23-30 and so on is documented; that the first slot's row follows
   sprite 63's Y is inferred from the byte it holds. [NESdev Wiki, PPU sprite evaluation, PPU
   rendering and MMC2] */
static inline uint16_t sprite_pattern_address(const struct nesturbator *nes, unsigned slot,
                                              unsigned plane)
{
    const struct nesturbator__ppu *ppu = &nes->ppu;
    uint8_t height = (uint8_t)sprite_height(ppu);
    uint8_t tile = oam2_fetch_byte(ppu, slot, 1u);
    uint8_t attr = oam2_fetch_byte(ppu, slot, 2u);
    uint8_t row = (uint8_t)sprite_slot_row(ppu, slot);
    if ((attr & 0x80u) != 0u)
        row = (uint8_t)(height - 1u - row);
    row = (uint8_t)(row & (height - 1u));
    uint16_t pattern;
    if (height == 16u) {
        pattern = (uint16_t)((tile & 1u) * 0x1000u + (tile & 0xfeu) * 16u);
        if (row >= 8u) {
            pattern = (uint16_t)(pattern + 16u);
            row = (uint8_t)(row - 8u);
        }
    } else {
        pattern = (uint16_t)((ppu->control & 0x08u) != 0u ? 0x1000u : 0u);
        pattern = (uint16_t)(pattern + (uint16_t)tile * 16u);
    }
    return (uint16_t)(pattern + row + (plane != 0u ? 8u : 0u));
}

#define SPR_LANE_LOW 0x0101010101010101ull
#define SPR_LANE_TOP 0x8080808080808080ull

/* X of the smallest counter among the lanes that are not drawing, 256 when none. */
static uint16_t sprite_units_min_waiting(const struct nesturbator__ppu *ppu)
{
    uint16_t next = 256u;
    for (unsigned lane = 0u; lane < 8u; lane++) {
        unsigned shift = lane * 8u;
        if (((ppu->spr_halted >> shift) & 0x80u) == 0u) {
            uint16_t x = (uint16_t)((ppu->spr_cnt >> shift) & 0xffu);
            if (x < next)
                next = x;
        }
    }
    return next;
}

void nesturbator__ppu_rebuild_io_stamp(struct nesturbator__ppu *ppu)
{
    nesturbator__ppu_io_set_age(ppu, (uint32_t)ppu->io_bus_stamp);
}

void nesturbator__ppu_rebuild_sprite_next(struct nesturbator__ppu *ppu)
{
    ppu->spr_live = (ppu->spr_lo | ppu->spr_hi) != 0u;
    ppu->spr_next = ppu->spr_skip != 0u ? 1u : sprite_units_min_waiting(ppu);
}

/* The event at x = 1 on the line after a skipped dot 340. Every unit was drawing at dot 1, so its
   first pixel was output at x = 0 and the shift at dot 2 consumed it. A lane whose counter is 0
   keeps drawing, which is where it would be anyway. Any other lane starts waiting again with the
   counter raised by one (the delayed count), so its remaining seven pixels start at X + 1 and
   land where they normally do; a lane at 255 would start beyond the visible line, so its pixels
   go. [NESdev forum t=26291, Fiskbit, 9 Oct 2025: "The first pixel shifting cancels out with the
   delayed count, so the remaining 7 pixels are drawn in the same place they normally are", and
   12 Oct 2025: "The other 7 pixels of each sprite are drawn as normal". Residual uncertainty:
   the AccuracyCoin comment (asm lines 15800-15835) says the other seven pixels are "shifted
   left by 1 pixel"; the two sources disagree, no AccuracyCoin row tells them apart (its sprite
   zero has one pixel), and the forum's hardware analysis is followed.] */
static void sprite_units_skip_start(struct nesturbator__ppu *ppu)
{
    ppu->spr_skip = 0u;
    for (unsigned lane = 0u; lane < 8u; lane++) {
        unsigned shift = lane * 8u;
        unsigned count = (unsigned)((ppu->spr_cnt >> shift) & 0xffu);
        if (count == 0u)
            continue;
        if (count == 255u) {
            ppu->spr_lo &= ~(0xffull << shift);
            ppu->spr_hi &= ~(0xffull << shift);
            ppu->spr_cnt &= ~(0xffull << shift);
        } else {
            ppu->spr_halted &= ~(0x80ull << shift);
            ppu->spr_cnt += 1ull << shift;
        }
    }
    ppu->spr_live = (ppu->spr_lo | ppu->spr_hi) != 0u;
    ppu->spr_next = sprite_units_min_waiting(ppu);
}

/* Start every waiting unit whose X is `x`: it becomes drawing and its counter reads zero. */
static void sprite_units_start(struct nesturbator__ppu *ppu, unsigned x)
{
    if (ppu->spr_skip != 0u) {
        sprite_units_skip_start(ppu);
        return;
    }
    for (unsigned lane = 0u; lane < 8u; lane++) {
        unsigned shift = lane * 8u;
        if (((ppu->spr_halted >> shift) & 0x80u) == 0u && ((ppu->spr_cnt >> shift) & 0xffu) == x) {
            ppu->spr_halted |= 0x80ull << shift;
            ppu->spr_cnt &= ~(0xffull << shift);
        }
    }
    ppu->spr_next = sprite_units_min_waiting(ppu);
}

/* One dot of the sprite units, run after the fetch and only while a pattern bit remains, on a
   visible line, at dots 1-257. The shifters move only while rendering is on; a waiting unit
   starts when the beam reaches its X, whatever rendering does, which is the same as a counter
   that counted down from X through forced blanking. [NESdev forum t=26291] */
static inline void sprite_units_step(struct nesturbator__ppu *ppu, unsigned dot)
{
    if (dot > 1u && (ppu->mask & 0x18u) != 0u) {
        uint64_t drawing = ppu->spr_halted | (ppu->spr_halted - (ppu->spr_halted >> 7));
        ppu->spr_lo = (ppu->spr_lo & ~drawing) | ((ppu->spr_lo << 1) & drawing & ~SPR_LANE_LOW);
        ppu->spr_hi = (ppu->spr_hi & ~drawing) | ((ppu->spr_hi << 1) & drawing & ~SPR_LANE_LOW);
        ppu->spr_live = (ppu->spr_lo | ppu->spr_hi) != 0u;
    }
    if (dot - 1u == ppu->spr_next)
        sprite_units_start(ppu, dot - 1u);
}

/* Lane of the lowest set top bit of `v`, which must not be zero. Isolate the lowest set bit,
   turn it into a mask of the lanes below it and add the lanes up with one multiply. */
static inline unsigned sprite_lowest_lane(uint64_t v)
{
    uint64_t bit = v & (~v + 1u);
    return (unsigned)(((((bit >> 7) - 1u) & SPR_LANE_LOW) * SPR_LANE_LOW) >> 56);
}

/* Dot 257 of a visible line: every unit has started, so every unit reads as drawing and keeps
   its X in the counter until the dot-339 start. */
static inline void sprite_units_line_end(struct nesturbator__ppu *ppu)
{
    if (ppu->scanline < NESTURBATOR_HEIGHT) {
        ppu->spr_skip = 0u;
        ppu->spr_halted = SPR_LANE_TOP;
        ppu->spr_next = 256u;
    }
}

/* The fetch rewrites a unit's counter. On a visible line every unit is drawing here (dot 257
   put them there), so the cache is 256 and stays. On the pre-render line the units are waiting
   and the fetch changes which counter is smallest. The cache is rebuilt where the counter
   changes, not left for the dot-339 restart: rendering can go off before that dot and the cache
   would keep the earlier counters. */
static inline void sprite_next_after_fetch(struct nesturbator__ppu *ppu)
{
    if (ppu->spr_halted != SPR_LANE_TOP)
        nesturbator__ppu_rebuild_sprite_next(ppu);
}

/* Dots 257-320: eight slots of eight dots. Two garbage nametable accesses (address and read
   each), then the sprite pattern low and high bytes. A slot whose Y is not in range of the line
   loads transparent zeros, whatever evaluation counted. The dot-257 address uses v before the
   horizontal copy, which the caller applies after this returns; the dot-258 read rebuilds its high
   bits from the copied v and keeps the latched low 8, the mix NESdev "PPU scrolling" describes. */
static void sprite_access(struct nesturbator *nes)
{
    struct nesturbator__ppu *ppu = &nes->ppu;
    unsigned offset = (unsigned)ppu->dot - 257u;
    unsigned slot = offset >> 3;
    /* OAMADDR is set to 0 on every tick 257-320 of the pre-render and visible lines, so a $2003
       write in that interval is cleared again. This path runs only while rendering is on. The
       2C02G corruption that accompanies it is not modelled. [NESdev Wiki, PPU registers, OAMADDR
       values during rendering] */
    ppu->oam_addr = 0u;
    switch (offset & 7u) {
    case 0u:
        /* Only the secondary-OAM address resets at dot 257, which is fetch
           offset 0; the first fetch offset then advances it. The overflow
           latch persists. */
        if (ppu->dot == 257u)
            ppu->oam2_addr = 0u;
        address_dot(nes, nt_address(nes));
        oam2_increment(ppu); /* fetch offset 0 advances the counter */
        break;
    case 2u:
        address_dot(nes, nt_address(nes));
        oam2_increment(ppu); /* fetch offset 2 advances the counter */
        break;
    case 1u:
        (void)read_dot(nes, nt_address(nes), NESTURBATOR__PPU_NT);
        oam2_increment(ppu); /* fetch offset 1 advances the counter */
        break;
    case 3u:
        (void)read_dot(nes, nt_address(nes), NESTURBATOR__PPU_NT);
        break;
    case 4u:
        address_dot(nes, sprite_pattern_address(nes, slot, 0u));
        break;
    case 5u: {
        uint8_t lo =
            read_dot(nes, sprite_pattern_address(nes, slot, 0u), NESTURBATOR__PPU_SPR_PATTERN);
        unsigned shift = slot * 8u;
        if (sprite_slot_row(ppu, slot) >= sprite_height(ppu))
            lo = 0u;
        else if ((oam2_fetch_byte(ppu, slot, 2u) & 0x40u) != 0u)
            lo = reverse_bits(lo);
        ppu->spr_lo = (ppu->spr_lo & ~(0xffull << shift)) | ((uint64_t)lo << shift);
        ppu->spr_cnt &= ~(0xffull << shift);
        ppu->spr_live = (ppu->spr_lo | ppu->spr_hi) != 0u;
        sprite_next_after_fetch(ppu);
        break;
    }
    case 6u:
        address_dot(nes, sprite_pattern_address(nes, slot, 1u));
        break;
    default: {
        uint8_t hi =
            read_dot(nes, sprite_pattern_address(nes, slot, 1u), NESTURBATOR__PPU_SPR_PATTERN);
        uint8_t attr = oam2_fetch_byte(ppu, slot, 2u);
        uint8_t x = oam2_fetch_byte(ppu, slot, 3u);
        unsigned shift = slot * 8u;
        if (sprite_slot_row(ppu, slot) >= sprite_height(ppu))
            hi = 0u;
        else if ((attr & 0x40u) != 0u)
            hi = reverse_bits(hi);
        ppu->spr_hi = (ppu->spr_hi & ~(0xffull << shift)) | ((uint64_t)hi << shift);
        ppu->spr_cnt = (ppu->spr_cnt & ~(0xffull << shift)) | ((uint64_t)x << shift);
        ppu->spr_live = (ppu->spr_lo | ppu->spr_hi) != 0u;
        sprite_next_after_fetch(ppu);
        ppu->sprite_attr[slot] = attr;
        /* The dot-320 $2004 read returns the X byte this fetch took. */
        ppu->eval_latch = x;
        /* Fetch offset 7 reads the X byte and then advances the counter. */
        oam2_increment(ppu);
        if (slot == 0u)
            ppu->spr_zero = ppu->eval_sprite_zero;
        break;
    }
    }
}

/* One dot of the fetch pipeline, run at the end of the dot (the existing 8-tick boundary). With
   rendering off, or on lines 240-260, the bus shows v on every dot. Otherwise: shift, reload,
   then the dot's access. Background tiles use dots 1-256 and 321-336, sprite slots 257-320 and
   two dummy nametable accesses 337-340. [NESdev Wiki, PPU rendering] */
static void fetch_step(struct nesturbator *nes, uint16_t pre_render_line)
{
    struct nesturbator__ppu *ppu = &nes->ppu;
    uint16_t dot = ppu->dot;
    if (dot > 340u)
        return;
    if (!rendering_active_on_line(ppu, pre_render_line)) {
        if (dot == 257u)
            sprite_units_line_end(ppu);
        set_bus(nes, ppu->v);
        return;
    }
    if ((dot >= 2u && dot <= 257u) || (dot >= 322u && dot <= 337u))
        shift_background(nes);
    if ((dot & 7u) == 1u && ((dot >= 9u && dot <= 257u) || dot == 329u || dot == 337u))
        reload_shifters(nes);
    if (dot <= 256u || (dot >= 321u && dot <= 336u)) {
        background_access(nes);
    } else if (dot <= 320u) {
        sprite_access(nes);
        if (dot == 257u) {
            copy_horizontal(nes);
            sprite_units_line_end(ppu);
        }
        /* Pre-render only: the vertical copy repeats on 280-304. */
        if (ppu->scanline == pre_render_line && dot >= 280u && dot <= 304u)
            copy_vertical(nes);
    } else if ((dot & 1u) != 0u) {
        /* Dot 339 is the third OAM2 latch clear; it falls in this dummy-fetch
           path, which already runs only while rendering is active. [HWP.18
           obj_eval; AccuracyCoin Frozen OAM2 Increment] */
        if (dot == 339u) {
            if (ppu->oam2_overflow != 0u)
                ppu->oam2_overflow = 0u;
            /* The counters start only while rendering is on, so a missed dot 339 leaves the
               units drawing. [NESdev forum t=26291; AccuracyCoin Stale Sprite Shift Regs] */
            ppu->spr_halted = 0u;
            ppu->spr_next = sprite_units_min_waiting(ppu);
        }
        address_dot(nes, nt_address(nes));
    } else {
        (void)read_dot(nes, nt_address(nes), NESTURBATOR__PPU_NT);
    }
}

/* The background colour comes from the shifters: pattern bit 15 - fine X and attribute bit
   7 - fine X. Colour zero aliases the universal backdrop for every subpalette. [HWP.07] */
static uint16_t background_color(const struct nesturbator *nes, uint32_t x, uint8_t *opaque)
{
    const struct nesturbator__ppu *ppu = &nes->ppu;
    uint8_t color = 0u;
    uint8_t subpalette = 0u;
    if ((ppu->mask & 0x08u) != 0u && (x >= 8u || (ppu->mask & 0x02u) != 0u)) {
        unsigned pattern_bit = 15u - ppu->fine_x;
        unsigned attribute_bit = 7u - ppu->fine_x;
        color = (uint8_t)(((ppu->bg_shift_lo >> pattern_bit) & 1u) |
                          (((ppu->bg_shift_hi >> pattern_bit) & 1u) << 1));
        subpalette = (uint8_t)(((ppu->at_shift_lo >> attribute_bit) & 1u) |
                               (((ppu->at_shift_hi >> attribute_bit) & 1u) << 1));
    }

    *opaque = color != 0u;
    uint8_t palette_index = color == 0u ? 0u : (uint8_t)(subpalette * 4u + color);
    uint8_t palette_value = (uint8_t)(ppu->palette[palette_index] & 0x3fu);
    if ((ppu->mask & 0x01u) != 0u)
        palette_value &= 0x30u;
    return (uint16_t)(palette_value | (uint16_t)((ppu->mask >> 5) & 7u) << 6);
}

/* The collision circuit compares the current shifter outputs before this dot's shift. The
   visible pixel buffer is composed after fetch_step, so using compose_pixel for the status bit
   asserts sprite-0 hit one dot early. NESdev Wiki, PPU rendering: hit timing starts at cycle 2. */
static void detect_sprite_zero_hit(struct nesturbator *nes, uint32_t x)
{
    struct nesturbator__ppu *ppu = &nes->ppu;
    if ((x < 8u && (ppu->mask & 0x06u) != 0x06u) || x == 255u)
        return;

    /* Collision needs pattern opacity only, not a palette lookup or colour.
       Once set, the hit latch remains set until pre-render. [HWP.03, HWP.07] */
    unsigned pattern_bit = 15u - ppu->fine_x;
    if ((((ppu->bg_shift_lo | ppu->bg_shift_hi) >> pattern_bit) & 1u) == 0u)
        return;

    /* Sprite zero is lane 0; its output is bit 7 of the lane while the unit is drawing. */
    if (((ppu->spr_lo | ppu->spr_hi) & ppu->spr_halted & 0x80u) != 0u)
        ppu->status |= 0x40u;
}

/* Palette RAM has 32 bytes; $3F10/$14/$18/$1C mirror universal entries 0/4/8/12.
   [NESdev Wiki, PPU palettes; HWP.07] */
static uint8_t palette_read(struct nesturbator__ppu *ppu, uint16_t addr)
{
    uint16_t index = (uint16_t)((addr - 0x3f00u) & 0x1fu);
    if ((index & 0x13u) == 0x10u)
        index &= 0x0fu;
    return (uint8_t)(ppu->palette[index] & 0x3fu);
}

static uint16_t compose_pixel(struct nesturbator *nes, uint32_t x)
{
    uint8_t bg_opaque = 0u;
    uint16_t bg = background_color(nes, x, &bg_opaque);
    struct nesturbator__ppu *ppu = &nes->ppu;
    if ((ppu->mask & 0x10u) == 0u || (x < 8u && (ppu->mask & 0x04u) == 0u)) {
        /* Backdrop override: with both layers off and v in $3F00-$3FFF, the chip shows the
           entry at v in place of entry 0, under the same greyscale and emphasis bits. The test
           sits on this path so that a picture with sprites on does not pay for it.
           [NESdev Wiki, PPU palettes, Backdrop override] */
        if ((ppu->mask & 0x18u) == 0u && (ppu->v & 0x3f00u) == 0x3f00u) {
            uint8_t value = palette_read(ppu, ppu->v);
            if ((ppu->mask & 1u) != 0u)
                value &= 0x30u;
            return (uint16_t)(value | (uint16_t)((ppu->mask >> 5) & 7u) << 6);
        }
        return bg;
    }
    if (ppu->spr_live == 0u)
        return bg;
    uint64_t out = (ppu->spr_lo | ppu->spr_hi) & ppu->spr_halted;
    if (out == 0u)
        return bg;
    /* The lowest drawing lane with a non-zero pixel wins. */
    unsigned lane = sprite_lowest_lane(out);
    unsigned shift = lane * 8u + 7u;
    uint8_t color = (uint8_t)(((ppu->spr_lo >> shift) & 1u) | (((ppu->spr_hi >> shift) & 1u) << 1));
    if (bg_opaque != 0u && (ppu->sprite_attr[lane] & 0x20u) != 0u)
        return bg;
    uint8_t palette = (uint8_t)(0x10u + (ppu->sprite_attr[lane] & 3u) * 4u + color);
    uint8_t value = (uint8_t)(ppu->palette[palette] & 0x3fu);
    if ((ppu->mask & 1u) != 0u)
        value &= 0x30u;
    return (uint16_t)(value | (uint16_t)((ppu->mask >> 5) & 7u) << 6);
}

uint8_t nesturbator__ppu_fetch_slow(struct nesturbator *nes, uint16_t addr, uint8_t source,
                                    uint16_t watch)
{
    uint8_t value;
    if (addr < 0x2000u) {
        /* MMC2 keeps its pattern-read hook; it is tested first and returns. */
        if ((watch & NESTURBATOR_WATCH_PPU_READ) != 0u)
            return nes->map.ops.ppu_read(nes, addr);
        const uint8_t *page = nes->map.chr_r[addr >> 10];
        value = page != NULL ? page[addr & 0x3ffu] : 0u;
    } else if (addr < 0x3f00u) {
        uint16_t offset = (uint16_t)((addr - 0x2000u) & 0x0fffu);
        uint16_t table = (uint16_t)(offset >> 10);
        uint16_t within = (uint16_t)(offset & 0x03ffu);
        /* Mirroring is the board's nt[] map: CIRAM 0/1 read the two 1 KiB
           banks; ExRAM and fill are board memory and supply the byte through
           the fetch hook. [HWP.14] */
        if (nes->map.nt[table] <= NESTURBATOR__NT_CIRAM1)
            value = nes->ppu.nametable[(uint16_t)(nes->map.nt[table] * 0x400u + within)];
        else
            value = 0u;
    } else {
        return palette_read(&nes->ppu, addr);
    }
    if ((watch & NESTURBATOR_WATCH_PPU_FETCH) != 0u)
        value = nes->map.ops.ppu_fetch(nes, addr, source, value);
    return value;
}

uint8_t nesturbator__ppu_fetch(struct nesturbator *nes, uint16_t addr, uint8_t source)
{
    addr &= 0x3fffu;
    /* One load of the watch word. A board that watches neither pattern reads
       nor the richer fetch hook takes the original fast path: pattern, CIRAM
       nametable and palette, with no per-branch hook test. The hooked path is
       a separate function so its prologue does not tax every read. */
    const uint16_t watch = nes->map.watch;
    if ((watch & (NESTURBATOR_WATCH_PPU_READ | NESTURBATOR_WATCH_PPU_FETCH)) != 0u)
        return nesturbator__ppu_fetch_slow(nes, addr, source, watch);
    if (addr < 0x2000u) {
        const uint8_t *page = nes->map.chr_r[addr >> 10];
        return page != NULL ? page[addr & 0x3ffu] : 0u;
    }
    if (addr < 0x3f00u) {
        uint16_t offset = (uint16_t)((addr - 0x2000u) & 0x0fffu);
        uint16_t ciram = (uint16_t)(nes->map.nt[offset >> 10] * 0x400u + (offset & 0x03ffu));
        return nes->ppu.nametable[ciram];
    }
    return palette_read(&nes->ppu, addr);
}

uint8_t nesturbator__ppu_read(struct nesturbator *nes, uint16_t addr)
{
    return nesturbator__ppu_fetch(nes, addr, NESTURBATOR__PPU_OTHER);
}

void nesturbator__ppu_write(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    addr &= 0x3fffu;
    if (addr < 0x2000u) {
        uint8_t *page = nes->map.chr_w[addr >> 10];
        if (page != NULL)
            page[addr & 0x3ffu] = value;
    } else if (addr < 0x3f00u) {
        uint16_t offset = (uint16_t)((addr - 0x2000u) & 0x0fffu);
        uint16_t table = (uint16_t)(offset >> 10);
        uint16_t within = (uint16_t)(offset & 0x03ffu);
        if (nes->map.nt[table] <= NESTURBATOR__NT_CIRAM1) {
            uint16_t ciram = (uint16_t)(nes->map.nt[table] * 0x400u + within);
            nes->ppu.nametable[ciram] = value;
        } else if ((nes->map.watch & NESTURBATOR_WATCH_PPU_NT_WRITE) != 0u) {
            /* ExRAM and fill are board memory; fill has no writable storage. */
            nes->map.ops.ppu_nt_write(nes, addr, value);
        }
    } else {
        addr = (uint16_t)((addr - 0x3f00u) & 0x1fu);
        if ((addr & 0x13u) == 0x10u)
            addr &= 0x0fu;
        nes->ppu.palette[addr] = (uint8_t)(value & 0x3fu);
    }
}

static void data_port_load(struct nesturbator *nes, uint16_t last);

static void run_dots(struct nesturbator *nes, uint64_t ticks, uint8_t pal)
{
    const uint8_t dot_ticks = pal != 0u ? 10u : 8u;
    const uint16_t pre_render_line = pal != 0u ? 311u : 261u;
    const uint16_t scanline_count = pal != 0u ? 312u : 262u;
    while (nes->ppu.ppu_ticks + dot_ticks <= ticks) {
        nes->ppu.ppu_ticks += dot_ticks;
        nes->ppu.dot++;
        /* Pending data-port and $2001 work share one per-dot test. The load
           runs after the previous fetch and before this dot's address; keeping
           it ahead of the odd-frame skip gives the skipped dot its idle path. */
        if (nes->ppu.busy != 0u) {
            if (nes->ppu.dp_wait != 0u && --nes->ppu.dp_wait == 0u)
                data_port_load(nes, (uint16_t)(nes->ppu.dot - 1u));
            /* A pending $2001 transition counts down before this dot's fetch. [HWP.04] */
            if (nes->ppu.mask_delay != 0u) {
                nes->ppu.mask_delay--;
                if (nes->ppu.mask_delay == 0u) {
                    uint8_t was_on = (uint8_t)(nes->ppu.mask & 0x18u);
                    nes->ppu.mask = nes->ppu.mask_pending;
                    /* The delayed change lands before this dot's step, so the seed sees the
                       counter as the previous dot left it. A pending corruption is applied
                       once, by the first change back on that lands on an active line (a write
                       that arrives in vblank applies at line 261 dot 1 instead). */
                    if (nes->ppu.scanline < 240u || nes->ppu.scanline == pre_render_line) {
                        uint8_t now_on = (uint8_t)(nes->ppu.mask & 0x18u);
                        if (was_on != 0u && now_on == 0u)
                            nes->ppu.corrupt = (uint8_t)(0x80u | corruption_seed(&nes->ppu));
                        else if (was_on == 0u && now_on != 0u && nes->ppu.corrupt != 0u)
                            corruption_apply(&nes->ppu);
                    }
                }
            }
            nes->ppu.busy = (uint8_t)((nes->ppu.mask_delay | nes->ppu.dp_wait) != 0u);
        }
        /* Vblank starts at scanline 241 dot 1 and ends at the regional pre-render dot 1.
           The flag and PPUCTRL enable derive the active-low /NMI output; the
           CPU bus samples that line separately. [HWP.03] */
        if (nes->ppu.dot == 1u) {
            if (nes->ppu.scanline == 241u) {
                if (nes->ppu.vblank_suppress == 0u)
                    nes->ppu.status |= 0x80u;
                nes->ppu.vblank_suppress = 0u;
            } else if (nes->ppu.scanline == pre_render_line) {
                nes->ppu.status &= 0x1fu;
                /* Rendering enabled in vblank applies at once, so its pending corruption
                   lands on the first dot of the pre-render line. */
                if (nes->ppu.corrupt != 0u && (nes->ppu.mask & 0x18u) != 0u)
                    corruption_apply(&nes->ppu);
                /* The reset signal clears with VBlank, sprite 0 and overflow.
                   [NESdev Wiki, PPU power up state] */
                nes->ppu.reset_flag = 0u;
            }
        }
        sprite_evaluate(nes, pre_render_line, pal);
        /* Rendering skips pre-render dot 340 on odd NTSC frames. [HWP.03] The skip lands on
           scanline 0 dot 0 without the dot-340 read, so the bus keeps the dot-339 nametable
           address. NESdev "PPU rendering" describes the last dummy fetch replacing the idle
           tick instead; the read is hash-neutral and A12-neutral (a nametable address has
           A12 low), but with PPUCTRL bit 4 set an even frame rises at dot 0 and an odd one does
           not. */
        if (nes->ppu.scanline == pre_render_line && nes->ppu.dot == 340u &&
            nes->ppu.odd_frame != 0u && (nes->ppu.mask & 0x18u) != 0u && pal == 0u) {
            nes->ppu.scanline = 0u;
            nes->ppu.dot = 0u;
            nes->ppu.odd_frame = 0u;
            /* The skipped dot leaves every sprite unit drawing at dot 1, so each unit's first
               pixel is output at x = 0; the event at x = 1 puts the units back in place. */
            nes->ppu.spr_skip = 1u;
            nes->ppu.spr_halted = SPR_LANE_TOP;
            nes->ppu.spr_next = 1u;
            continue;
        }
        if (nes->ppu.spr_zero != 0u && (nes->ppu.mask & 0x18u) == 0x18u &&
            (nes->ppu.status & 0x40u) == 0u && nes->ppu.scanline < NESTURBATOR_HEIGHT &&
            nes->ppu.dot >= 2u && nes->ppu.dot <= 257u)
            detect_sprite_zero_hit(nes, (uint32_t)nes->ppu.dot - 2u);
        fetch_step(nes, pre_render_line);
        if (nes->ppu.spr_live != 0u && nes->ppu.scanline < NESTURBATOR_HEIGHT &&
            nes->ppu.dot <= 257u)
            sprite_units_step(&nes->ppu, nes->ppu.dot);
        if (nes->ppu.dot == 341u) {
            nes->ppu.dot = 0;
            nes->ppu.scanline++;
            if (nes->ppu.scanline == scanline_count) {
                nes->ppu.scanline = 0;
                nes->ppu.odd_frame ^= 1u;
            }
            /* Dot 0 is idle; on a visible rendering line the bus shows the low-plane address
               of the pending tile, otherwise v. The pre-render line is excluded: it follows
               lines that show v, and blargg's mmc3_test_2 4-scanline_timing (tests 8 and 9) puts
               the first clock for PPUCTRL bit 4 at dot 5, not dot 0. [NESdev Wiki, PPU
               rendering; blargg mmc3_test_2] */
            if (rendering_active_on_line(&nes->ppu, pre_render_line) &&
                nes->ppu.scanline != pre_render_line)
                set_bus(nes, bg_pattern_address(nes, 0u));
            else
                set_bus(nes, nes->ppu.v);
        }
        /* Visible pixels are produced as the PPU crosses each visible dot.
           Background tile/attribute addressing follows the 2C02 scroll fields. [HWP.02][HWP.05] */
        if (nes->ppu.scanline < NESTURBATOR_HEIGHT && nes->ppu.dot >= 1u &&
            nes->ppu.dot <= NESTURBATOR_WIDTH && nes->ppu.video_output != NULL) {
            uint32_t x = (uint32_t)nes->ppu.dot - 1u;
            uint32_t y = nes->ppu.scanline;
            nes->ppu.video_output[(size_t)y * nes->ppu.video_pitch + x] = compose_pixel(nes, x);
        }
    }
}

void nesturbator__ppu_run_until(struct nesturbator *nes, uint64_t ticks)
{
    /* Keep separate constant timing arguments at these call sites. The dot
       loop can then retain the NTSC constant increments and comparisons. */
    if (nes->cart.region == NESTURBATOR_REGION_PAL)
        run_dots(nes, ticks, 1u);
    else
        run_dots(nes, ticks, 0u);
}

/* A $2007 access adds 1 or 32 to v. While rendering it instead applies a coarse X and a Y
   increment together, whatever PPUCTRL bit 2 says. [NESdev Wiki, PPU scrolling "$2007
   reads and writes"] With rendering off the bus follows v at once. */
static void advance_v_after_data_access(struct nesturbator *nes)
{
    if (rendering_active(nes)) {
        inc_coarse_x(nes);
        inc_y(nes);
    } else {
        nes->ppu.v = (uint16_t)((nes->ppu.v + ((nes->ppu.control & 4u) ? 32u : 1u)) & 0x7fffu);
        set_bus(nes, nes->ppu.v);
    }
}

/* The buffer load is four dots after a rendering-time read. That delay comes
   from AccuracyCoin TEST_2007_Stress's state-machine table and COMMON MISTAKES
   text; NESdev gives no cycle count. */
static void data_port_load(struct nesturbator *nes, uint16_t last)
{
    struct nesturbator__ppu *ppu = &nes->ppu;
    if (last >= 1u && last <= 340u && rendering_active(nes)) {
        if ((last & 1u) == 0u) {
            /* On a read dot, that fetch's bus byte supplies the buffer. */
            ppu->read_buffer = ppu->fetch_byte;
        } else {
            /* On an address dot, preserve the previous pin byte for the next ALE. */
            ppu->ale_latch = ppu->fetch_byte;
            set_bus(nes, (uint16_t)((ppu->bus_addr & 0x3f00u) | ppu->ale_latch));
            /* AccuracyCoin ALE + Read describes this real pattern read; its author
               notes the circuit explanation is uncertain (TEST_ALERead asm 13600-13633). */
            ppu->read_buffer = nesturbator__ppu_fetch(nes, ppu->bus_addr, NESTURBATOR__PPU_PPUDATA);
        }
    } else {
        /* If rendering stopped first, finish the pending access on the idle bus. */
        uint16_t addr = (uint16_t)(ppu->v & 0x3fffu);
        set_bus(nes, addr);
        ppu->read_buffer = nesturbator__ppu_fetch(
            nes, addr < 0x3f00u ? addr : (uint16_t)(addr - 0x1000u), NESTURBATOR__PPU_PPUDATA);
    }
    /* The increment belongs to this load. The ROM accepts dots 3 and 4; this
       model applies it with the selected four-dot load (Assumption A2). */
    advance_v_after_data_access(nes);
}

/* Record the M2-rise coincidence that suppresses the upcoming flag set. A
   sample before (241,0) must not clear a flag that rises later in the same
   bus cycle; status_read_finish applies the clear only to a sampled high bit. */
void nesturbator__ppu_status_read_begin(struct nesturbator *nes, uint8_t suppress_vblank)
{
    nesturbator__ppu_refresh_timing_profile(nes);
    if (suppress_vblank != 0u)
        nes->ppu.vblank_suppress = 1u;
}

uint8_t nesturbator__ppu_status_read_finish(struct nesturbator *nes, uint8_t early_vblank)
{
    nesturbator__ppu_refresh_timing_profile(nes);
    uint8_t value = (uint8_t)((early_vblank & 0x80u) | (nes->ppu.status & 0x60u) |
                              (nesturbator__ppu_io_bus(&nes->ppu) & 0x1fu));
    if ((early_vblank & 0x80u) != 0u)
        nes->ppu.status &= 0x7fu;
    nes->ppu.address_latch = 0u;
    nesturbator__ppu_io_set(&nes->ppu, value);
    return value;
}

uint8_t nesturbator__ppu_status_read(struct nesturbator *nes, uint8_t early_vblank)
{
    uint8_t suppress_vblank = (uint8_t)(nes->ppu.scanline == 241u && nes->ppu.dot == 0u);
    nesturbator__ppu_status_read_begin(nes, suppress_vblank);
    return nesturbator__ppu_status_read_finish(nes, early_vblank);
}

uint8_t nesturbator__ppu_register_read(struct nesturbator *nes, uint16_t reg)
{
    nesturbator__ppu_refresh_timing_profile(nes);
    if (reg == 0x2002u)
        return nesturbator__ppu_status_read(nes, (uint8_t)(nes->ppu.status & 0x80u));

    uint8_t value = nesturbator__ppu_io_bus(&nes->ppu);
    if (reg == 0x2004u) {
        /* While rendering, $2004 shows what the chip is doing with sprite memory on this dot,
           derived here from the evaluation state: $FF on dots 1-64 (the clear), the OAM data bus
           on dots 65-256, and on dots 257-320 the secondary-OAM byte of the slot being fetched
           (Y, tile, attributes, then X for the last five dots); dots 321-340 and 0 read at the
           secondary-OAM address. A latched address counter reads index 0. Dot 320's own step
           can raise the latch, so that dot returns the X byte its fetch took. Secondary-OAM bytes
           are not masked here: attributes were masked on the way in, and a cleared byte reads $FF.
           On the pre-render line, which evaluates nothing, dots 65-256 show the secondary-OAM byte
           at the counter (a model choice; no source states it). [NESdev Wiki, PPU sprite evaluation
           and PPU registers] */
        if (rendering_active(nes)) {
            uint16_t dot = nes->ppu.dot;
            if (dot == 0u || dot > 320u) {
                value = nes->ppu.secondary_oam[nes->ppu.oam2_addr];
            } else if (dot <= 64u) {
                value = 0xffu;
            } else if (dot <= 256u) {
                value = nes->ppu.eval_latch;
            } else if (dot == 320u) {
                value = nes->ppu.eval_latch;
            } else {
                unsigned offset = dot - 257u;
                unsigned byte = (offset & 7u) > 3u ? 3u : (offset & 7u);
                unsigned index = (offset >> 3) * 4u + byte;
                if (nes->ppu.oam2_overflow != 0u)
                    index = 0u;
                value = nes->ppu.secondary_oam[index];
            }
        } else {
            uint8_t addr = nes->ppu.oam_addr;
            value = nes->ppu.oam[addr];
            /* An OAM attribute byte (address & 3 == 2) reads bits 2-4 as
               zero, so a value written there reads back masked. [AccuracyCoin
               TEST_APURegActivation, test 6; NESdev Wiki, PPU OAM] */
            if ((addr & 3u) == 2u)
                value = (uint8_t)(value & 0xe3u);
        }
    } else if (reg == 0x2007u) {
        if (nes->ppu.dp_wait != 0u) {
            data_port_load(nes, nes->ppu.dot);
            nes->ppu.dp_wait = 0u;
            nes->ppu.busy = (uint8_t)(nes->ppu.mask_delay != 0u);
        }
        if (rendering_active(nes)) {
            /* v's top bit is fine-Y state, not part of the 14-bit PPU address.
               [NESdev Wiki, PPU scrolling and PPU rendering] */
            uint16_t addr = (uint16_t)(nes->ppu.v & 0x3fffu);
            if (addr >= 0x3f00u) {
                value = palette_read(&nes->ppu, addr);
                value = (uint8_t)((value & 0x3fu) | (nesturbator__ppu_io_bus(&nes->ppu) & 0xc0u));
                if ((nes->ppu.mask & 1u) != 0u)
                    value &= 0xf0u;
            } else {
                value = nes->ppu.read_buffer;
            }
            /* The register access does not drive the external bus or increment v. */
            nes->ppu.dp_wait = 5u;
            nes->ppu.busy = 1u;
        } else {
            uint8_t memory_value =
                nesturbator__ppu_fetch(nes, nes->ppu.v, NESTURBATOR__PPU_PPUDATA);
            if (nes->ppu.v < 0x3f00u) {
                value = nes->ppu.read_buffer;
                nes->ppu.read_buffer = memory_value;
            } else {
                /* Palette RAM returns immediately but the external PPU bus fetch
                   still fills the read buffer from its $2Fxx nametable mirror. [CF.01] */
                nes->ppu.read_buffer = nesturbator__ppu_fetch(nes, (uint16_t)(nes->ppu.v - 0x1000u),
                                                              NESTURBATOR__PPU_PPUDATA);
                value = nesturbator__ppu_fetch(nes, nes->ppu.v, NESTURBATOR__PPU_PPUDATA);
                value = (uint8_t)((value & 0x3fu) | (nesturbator__ppu_io_bus(&nes->ppu) & 0xc0u));
                if ((nes->ppu.mask & 1u) != 0u)
                    value &= 0xf0u;
            }
            advance_v_after_data_access(nes);
        }
    }
    nesturbator__ppu_io_set(&nes->ppu, value);
    return value;
}

/* Soft reset. NESdev Wiki "PPU power up state": "The PPU comes out of power and reset at the
   top of the picture", so the position becomes scanline 0 dot 0. Writes to PPUCTRL, PPUMASK,
   PPUSCROLL and PPUADDR "are ignored if earlier than ~29658 CPU clocks after reset"; this
   implementation ignores them until scanline 261 dot 1, which is 29,667 CPU cycles from the
   start of the reset (29,660 from the first instruction). The VBL flag is "unchanged by reset"
   and so are v, OAM address and video memory. Control, mask, the w latch, t, fine X, the read
   buffer and the CPU's sampled/captured NMI history are reset. vblank_suppress belongs to the
   position left behind and is cleared with it. The caller catches the PPU up to the CPU first. */
void nesturbator__ppu_reset(struct nesturbator *nes)
{
    nes->ppu.scanline = 0u;
    nes->ppu.dot = 0u;
    nes->ppu.control = 0u;
    nes->ppu.mask = 0u;
    nes->ppu.mask_pending = 0u;
    nes->ppu.mask_delay = 0u;
    /* A soft reset abandons an unfinished rendering-time data-port read. */
    nes->ppu.dp_wait = 0u;
    nes->ppu.busy = 0u;
    nes->ppu.corrupt = 0u;
    nes->ppu.address_latch = 0u;
    nes->ppu.t = 0u;
    nes->ppu.fine_x = 0u;
    nes->ppu.read_buffer = 0u;
    nes->ppu.odd_frame = 0u;
    nes->ppu.vblank_suppress = 0u;
    /* The PPU file may not call cpu.c (bus.unit link trap), so the CPU's latches are set here. */
    nes->cpu.nmi_pending = 0u;
    nes->cpu.nmi_prev = 0u;
    nes->ppu.reset_flag = 1u;
}

void nesturbator__ppu_register_write(struct nesturbator *nes, uint16_t reg, uint8_t value)
{
    nesturbator__ppu_refresh_timing_profile(nes);
    /* PPU I/O retains its last register write independently of CPU bus traffic. [HWP.04] */
    nesturbator__ppu_io_set(&nes->ppu, value);
    /* After a reset these four registers ignore writes, without touching the w latch. [NESdev
       Wiki, PPU registers and PPU power up state] */
    if (nes->ppu.reset_flag != 0u &&
        (reg == 0x2000u || reg == 0x2001u || reg == 0x2005u || reg == 0x2006u))
        return;
    if (reg == 0x2000u) {
        nes->ppu.control = value;
        nes->ppu.t = (uint16_t)((nes->ppu.t & 0xf3ffu) | ((value & 3u) << 10));
        /* The PPU owns control and flag state. A control write changes the
           derived /NMI output; the CPU detector samples it at the next M2 fall.
           An unchanged $80 write therefore creates no additional edge. [HWP.03] */
    } else if (reg == 0x2001u) {
        /* Changing the rendering enable on an active line takes effect after
           the documented effect delay; any other $2001 change, or a write
           outside the active lines, applies at once. A write that arrives
           while a transition is pending folds into the pending value so the
           rendering change is never applied early. [HWP.04] */
        int active_line = nes->ppu.scanline < 240u || nes->ppu.scanline == nes->ppu.pre_render_line;
        if (active_line && ((nes->ppu.mask ^ value) & 0x18u) != 0u) {
            nes->ppu.mask_pending = value;
            nes->ppu.mask_delay = PPU_MASK_EFFECT_DELAY;
            nes->ppu.busy = 1u;
        } else if (nes->ppu.mask_delay != 0u) {
            nes->ppu.mask_pending = value;
        } else {
            nes->ppu.mask = value;
            /* No transition is pending: keep the recorded pending value equal
               to the applied mask, so an idle save carries one canonical
               value. [HWP.04] */
            nes->ppu.mask_pending = value;
        }
    } else if (reg == 0x2003u) {
        nes->ppu.oam_addr = value;
    } else if (reg == 0x2004u) {
        /* PAL's independent 2C07 refresh window refuses writes without changing OAMADDR. During
           rendering, the 2C02 OAMDATA rule instead bumps only the high address bits. OAM DMA
           writes use this same register seam. [NESdev Wiki, OAM; PPU registers "OAMDATA"] */
        if (pal_oam_refresh_active(nes)) {
            /* Refresh owns primary OAM for this interval. */
        } else if (rendering_active(nes)) {
            nes->ppu.oam_addr = (uint8_t)((nes->ppu.oam_addr + 4u) & 0xfcu);
        } else {
            nes->ppu.oam[nes->ppu.oam_addr++] = value;
        }
    } else if (reg == 0x2005u) {
        if (nes->ppu.address_latch == 0u) {
            nes->ppu.fine_x = (uint8_t)(value & 7u);
            nes->ppu.t = (uint16_t)((nes->ppu.t & 0xffe0u) | (value >> 3));
        } else {
            nes->ppu.t =
                (uint16_t)((uint32_t)(nes->ppu.t & 0x8c1fu) | ((uint32_t)(value & 0xf8u) << 2) |
                           ((uint32_t)(value & 7u) << 12));
        }
        nes->ppu.address_latch ^= 1u;
    } else if (reg == 0x2006u) {
        if (nes->ppu.address_latch == 0u) {
            nes->ppu.t =
                (uint16_t)((uint32_t)(nes->ppu.t & 0x00ffu) | ((uint32_t)(value & 0x3fu) << 8));
        } else {
            nes->ppu.t = (uint16_t)((nes->ppu.t & 0x7f00u) | value);
            nes->ppu.v = nes->ppu.t;
            if (!rendering_active(nes))
                set_bus(nes, nes->ppu.v);
        }
        nes->ppu.address_latch ^= 1u;
    } else if (reg == 0x2007u) {
        nesturbator__ppu_write(nes, nes->ppu.v, value);
        advance_v_after_data_access(nes);
    }
}
