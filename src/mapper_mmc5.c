/* Mapper 5, MMC5, within the bounded NTSC profile this project claims. The
   board owns the documented register set and the 1 KiB ExRAM. Source for every
   register and reset value: NESdev Wiki "MMC5" (project pin oldid=24805).

   This slice implements all four PRG modes, PRG RAM protect, all four CHR
   modes with the write-time 10-bit assembly, the 8x16 sprite/background split,
   the multiplier, the four nametable sources with the fill and ExRAM access
   rules, the $5C00-$5FFF CPU window, the scanline detector with every documented
   clear condition and the state block. Every hook is watch-gated: a board that
   does not set a bit pays nothing. */

#include "internal.h"
#include "state.h"

#define MMC5_PRG_PAGES 8u

/* The IRQ line is pending AND enable. Every pending or enable change goes
   through the one IRQ writer, so the APU's own source stays ORed in. */
static void mmc5_sync_irq(struct nesturbator *nes)
{
    struct nesturbator__mapper *m = &nes->mapper;
    m->irq =
        (uint8_t)((m->reg.mmc5_board.irq_pending != 0u && m->reg.mmc5_board.irq_enable != 0u) ? 1u
                                                                                              : 0u);
    nesturbator__irq_update(nes);
}

/* Reading $5204 and detecting scanline 0 acknowledge pending only; in-frame and
   the scanline counter are untouched. [NESdev Wiki "MMC5" clear conditions] */
static void mmc5_ack(struct nesturbator *nes)
{
    nes->mapper.reg.mmc5_board.irq_pending = 0u;
    mmc5_sync_irq(nes);
}

static void mmc5_set_pending(struct nesturbator *nes)
{
    nes->mapper.reg.mmc5_board.irq_pending = 1u;
    mmc5_sync_irq(nes);
}

/* The full clear: in-frame false, acknowledge, counter and match reset, last
   address undefined. The IRQ line follows. [NESdev Wiki "MMC5" clear
   conditions] */
static void mmc5_full_clear(struct nesturbator *nes)
{
    struct nesturbator__mapper *m = &nes->mapper;
    m->reg.mmc5_board.in_frame = 0u;
    m->reg.mmc5_board.irq_pending = 0u;
    m->reg.mmc5_board.scanline = 0u;
    m->reg.mmc5_board.match = 0u;
    m->reg.mmc5_board.last_addr = 0xffffu;
    mmc5_sync_irq(nes);
}

/* Every PPU read feeds the detector in order. Three consecutive same-address
   reads in $2000-$2FFF arm it; the next read, whatever its address, is the
   detection at the attribute fetch (PPU cycle 4). The first detection starts
   the frame and zeroes the counter; later detections increment and compare with
   $5203, where $00 never matches. [NESdev Wiki "MMC5" scanline detection] */
static void mmc5_observe_ppu_read(struct nesturbator *nes, uint16_t addr)
{
    struct nesturbator__mapper *m = &nes->mapper;
    m->reg.mmc5_board.ppu_read_seen = 1u;
    if (m->reg.mmc5_board.match == 2u) {
        m->reg.mmc5_board.match = 0u;
        if (m->reg.mmc5_board.in_frame == 0u) {
            m->reg.mmc5_board.in_frame = 1u;
            m->reg.mmc5_board.scanline = 0u;
            mmc5_ack(nes);
        } else {
            m->reg.mmc5_board.scanline = (uint8_t)(m->reg.mmc5_board.scanline + 1u);
            if (m->reg.mmc5_board.irq_compare != 0u &&
                m->reg.mmc5_board.scanline == m->reg.mmc5_board.irq_compare)
                mmc5_set_pending(nes);
            if (m->reg.mmc5_board.scanline == 241u) {
                mmc5_full_clear(nes);
                return;
            }
        }
    }
    if (addr >= 0x2000u && addr <= 0x2fffu && addr == m->reg.mmc5_board.last_addr)
        m->reg.mmc5_board.match = (uint8_t)(m->reg.mmc5_board.match + 1u);
    else
        m->reg.mmc5_board.match = 0u;
    m->reg.mmc5_board.last_addr = addr;
}

/* On every completed CPU cycle the read flag is consumed. Three cycles without
   a PPU read clear the in-frame flag and forget the last address and the match
   count; the counter and pending are untouched. [NESdev Wiki "MMC5" detector
   pseudo-code] */
static void mmc5_cpu_clock(struct nesturbator *nes, uint64_t cpu_cycle)
{
    struct nesturbator__mapper *m = &nes->mapper;
    (void)cpu_cycle;
    if (m->reg.mmc5_board.ppu_read_seen != 0u) {
        m->reg.mmc5_board.idle = 0u;
    } else if (m->reg.mmc5_board.idle < 3u) {
        m->reg.mmc5_board.idle = (uint8_t)(m->reg.mmc5_board.idle + 1u);
        if (m->reg.mmc5_board.idle == 3u) {
            m->reg.mmc5_board.in_frame = 0u;
            m->reg.mmc5_board.last_addr = 0xffffu;
            m->reg.mmc5_board.match = 0u;
        }
    }
    m->reg.mmc5_board.ppu_read_seen = 0u;
}

/* A PRG RAM window is writable only when $5102 == 2 and $5103 == 1. The gate
   covers every PRG RAM window, including RAM mapped into $8000-$DFFF in modes
   0 and 1. [NESdev Wiki "MMC5"] */
static int mmc5_ram_writable(const struct nesturbator *nes)
{
    return nes->mapper.reg.mmc5_board.protect1 == 2u && nes->mapper.reg.mmc5_board.protect2 == 1u;
}

/* $5104 modes 0 and 1 lend ExRAM to the PPU as a nametable source and make the
   CPU window write-only while rendering (closed while blanked). Modes 2 and 3
   give the CPU window read/write or read-only access and take ExRAM away from
   the PPU, where a nametable mapped to it reads as $00 and drops writes.
   [NESdev Wiki "MMC5" ExRAM modes] */
static int mmc5_exram_nt_enabled(const struct nesturbator *nes)
{
    return nes->mapper.reg.mmc5_board.exram_mode <= 1u;
}

/* The board listens to the CPU bus, not the PPU's delayed mask, so it keeps
   its own belief from the last exact $2001 write. Background or sprite
   rendering enabled means the $5C00-$5FFF window is write-only in modes 0 and
   1. [NESdev Wiki "MMC5" ExRAM modes] */
static int mmc5_exram_rendering(const struct nesturbator *nes)
{
    return (nes->mapper.reg.mmc5_board.ppu_mask & 0x18u) != 0u;
}

/* One 8 KiB PRG RAM window at $6000-$7FFF ($5113 always maps RAM; bits 7-4 are
   ignored). With 8 KiB declared, every RAM bank bit mirrors the same 8 KiB, so
   the window starts at page 0. [NESdev Wiki "MMC5"] */
static void mmc5_map_ram(struct nesturbator *nes)
{
    const int writable = mmc5_ram_writable(nes);
    uint8_t *ram = nes->cart.prg_ram;
    for (uint32_t i = 8u; i < 16u; ++i) {
        uint8_t *page = ram != NULL ? ram + (size_t)(i - 8u) * 1024u : NULL;
        nes->map.cpu_r[i] = page;
        nes->map.cpu_w[i] = writable != 0 ? page : NULL;
    }
}

/* One PRG window of pages (8, 16 or 32) KiB from a register byte. Bit 7 set
   selects ROM; bits 6-0 are PRG A19-A13, and a wider window drops the low bits
   so the CPU's own A13/A14 drive them. Bit 7 clear selects the 8 KiB PRG RAM,
   repeated by modulo across a 16 or 32 KiB window (the NESdev page does not
   spell out the mirror for a single 8 KiB bank; this is the owned model
   choice). $5117 is ROM only. [NESdev Wiki "MMC5"] */
static void mmc5_prg_window(struct nesturbator *nes, uint32_t window, uint8_t reg, uint32_t pages,
                            int rom_only)
{
    const uint32_t first = 16u + window * pages;

    if (rom_only == 0 && (reg & 0x80u) == 0u) {
        const int writable = mmc5_ram_writable(nes);
        const uint32_t ram_pages = (uint32_t)(nes->cart.prg_ram_size / 1024u);
        for (uint32_t i = 0u; i < pages; ++i) {
            uint8_t *ram = NULL;
            if (ram_pages != 0u)
                ram = nes->cart.prg_ram + (size_t)(i % ram_pages) * 1024u;
            nes->map.cpu_r[first + i] = ram;
            nes->map.cpu_w[first + i] = ram != NULL && writable != 0 ? ram : NULL;
        }
        return;
    }
    {
        const uint32_t shift = pages == 8u ? 0u : (pages == 16u ? 1u : 2u);
        const uint32_t bank = ((uint32_t)(reg & 0x7fu) >> shift) * pages;
        for (uint32_t i = 0u; i < pages; ++i) {
            nes->map.cpu_r[first + i] = nesturbator__map_prg(nes, bank + i);
            nes->map.cpu_w[first + i] = NULL;
        }
    }
}

static void mmc5_rebuild(struct nesturbator *nes)
{
    const struct nesturbator__mapper *m = &nes->mapper;
    struct nesturbator__map *map = &nes->map;

    /* $5000-$5FFF has no page: reads are open bus and writes are dropped. */
    for (uint32_t i = 4u; i < 8u; ++i) {
        map->cpu_r[i] = NULL;
        map->cpu_w[i] = NULL;
    }
    mmc5_map_ram(nes);

    switch (m->reg.mmc5_board.prg_mode) {
    case 0u:
        /* $8000-$FFFF is a 32 KiB window from $5117 (ROM only). */
        mmc5_prg_window(nes, 0u, m->reg.mmc5_board.prg[4], 32u, 1);
        break;
    case 1u:
        /* $8000 is a 16 KiB window from $5115; $C000 a 16 KiB ROM window
           from $5117. */
        mmc5_prg_window(nes, 0u, m->reg.mmc5_board.prg[2], 16u, 0);
        mmc5_prg_window(nes, 1u, m->reg.mmc5_board.prg[4], 16u, 1);
        break;
    case 2u:
        /* $8000 is a 16 KiB window ($5115); $C000 and $E000 are 8 KiB
           windows ($5116, $5117). $5117 is ROM only. */
        mmc5_prg_window(nes, 0u, m->reg.mmc5_board.prg[2], 16u, 0);
        mmc5_prg_window(nes, 2u, m->reg.mmc5_board.prg[3], 8u, 0);
        mmc5_prg_window(nes, 3u, m->reg.mmc5_board.prg[4], 8u, 1);
        break;
    default:
        /* Mode 3: four 8 KiB windows from $5114-$5117. */
        mmc5_prg_window(nes, 0u, m->reg.mmc5_board.prg[1], 8u, 0);
        mmc5_prg_window(nes, 1u, m->reg.mmc5_board.prg[2], 8u, 0);
        mmc5_prg_window(nes, 2u, m->reg.mmc5_board.prg[3], 8u, 0);
        mmc5_prg_window(nes, 3u, m->reg.mmc5_board.prg[4], 8u, 1);
        break;
    }

    /* $5105: four 2-bit nametable sources, one per 1 KiB table. */
    for (uint32_t i = 0u; i < 4u; ++i)
        map->nt[i] = (uint8_t)((m->reg.mmc5_board.nt_map >> (2u * i)) & 3u);

    /* A state load rebuilds the pages from the restored registers; recompute
       the IRQ line too, so a saved pending/enable pair cannot restore a
       mismatched cpu.irq_line. */
    mmc5_sync_irq(nes);
}

/* The 10-bit CHR value assembled at write time from the written byte D and the
   current mode. $5130 supplies the upper bits in 1 KiB and 2 KiB modes; the
   "unchanged" register bits the NESdev table marks keep their stored value.
   A later $5130 write does not re-assemble a stored register. [NESdev Wiki
   "MMC5" CHR banking tables] */
static uint16_t mmc5_assemble_chr(uint8_t mode, uint8_t upper, uint16_t old, uint8_t value)
{
    const uint16_t d = value;
    switch (mode) {
    case 3u: /* 1 KiB */
        return (uint16_t)((((uint16_t)upper & 3u) << 8) | d);
    case 2u: /* 2 KiB */
        return (uint16_t)((((uint16_t)upper & 1u) << 9) | ((uint32_t)d << 1) | (d & 1u));
    case 1u: /* 4 KiB: bit 1 unchanged */
        return (uint16_t)((old & 0x002u) | ((uint32_t)d << 2) | (d & 1u));
    default: /* 0: 8 KiB, D7 dropped, bits 2-1 unchanged */
        return (uint16_t)((old & 0x006u) | (((uint32_t)d & 0x7fu) << 3) | (d & 1u));
    }
}

/* The register index that serves a 1 KiB page. In 8x16 mode the background set
   is $5128-$512B; otherwise both fetches use $5120-$5127. [NESdev Wiki
   "MMC5"] */
static uint32_t mmc5_chr_index(uint8_t mode, uint32_t page, int background)
{
    switch (mode) {
    case 3u:
        return background != 0 ? 8u + (page & 3u) : page;
    case 2u:
        return background != 0 ? 9u + 2u * ((page & 3u) >> 1u) : 1u + 2u * (page >> 1u);
    case 1u:
        return background != 0 ? 11u : ((page >> 2u) != 0u ? 7u : 3u);
    default:
        return background != 0 ? 11u : 7u;
    }
}

/* The 1 KiB CHR bank for a page and register set, then true modulo by the CHR
   size. [NESdev Wiki "MMC5" CHR address mapping] */
static uint32_t mmc5_chr_bank_1k(const struct nesturbator *nes, uint8_t mode, uint32_t page,
                                 int background)
{
    const uint32_t stored =
        (uint32_t)nes->mapper.reg.mmc5_board.chr[mmc5_chr_index(mode, page, background)] & 0x3ffu;
    uint32_t bank;
    switch (mode) {
    case 3u:
        bank = stored;
        break;
    case 2u:
        bank = (stored & ~1u) + (page & 1u);
        break;
    case 1u:
        bank = (stored & ~3u) + (page & 3u);
        break;
    default:
        bank = (stored & ~7u) + (page & 7u);
        break;
    }
    return bank % (uint32_t)(nes->cart.chr_size / 1024u);
}

static void mmc5_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                           uint64_t cpu_cycle)
{
    struct nesturbator__mapper *m = &nes->mapper;
    (void)cpu_cycle;
    if (addr >= 0x5c00u && addr <= 0x5fffu) {
        /* Mode 2 is read/write; modes 0 and 1 store only while rendering;
           mode 3 is read-only. [NESdev Wiki "MMC5" ExRAM modes] */
        const uint8_t mode = m->reg.mmc5_board.exram_mode;
        if (mode == 2u || (mode <= 1u && mmc5_exram_rendering(nes)))
            m->reg.mmc5_board.exram[addr & 0x03ffu] = value;
        return;
    }
    if (addr >= 0x5000u && addr <= 0x5015u)
        return; /* expansion audio: not decoded */
    switch (addr) {
    case 0x5100u:
        m->reg.mmc5_board.prg_mode = (uint8_t)(value & 3u);
        break;
    case 0x5101u:
        m->reg.mmc5_board.chr_mode = (uint8_t)(value & 3u);
        break;
    case 0x5102u:
        m->reg.mmc5_board.protect1 = (uint8_t)(value & 3u);
        break;
    case 0x5103u:
        m->reg.mmc5_board.protect2 = (uint8_t)(value & 3u);
        break;
    case 0x5104u:
        m->reg.mmc5_board.exram_mode = (uint8_t)(value & 3u);
        break;
    case 0x5105u:
        m->reg.mmc5_board.nt_map = value;
        break;
    case 0x5106u:
        m->reg.mmc5_board.fill_tile = value;
        break;
    case 0x5107u:
        m->reg.mmc5_board.fill_palette = (uint8_t)(value & 3u);
        break;
    case 0x5113u:
        m->reg.mmc5_board.prg[0] = value;
        break;
    case 0x5114u:
        m->reg.mmc5_board.prg[1] = value;
        break;
    case 0x5115u:
        m->reg.mmc5_board.prg[2] = value;
        break;
    case 0x5116u:
        m->reg.mmc5_board.prg[3] = value;
        break;
    case 0x5117u:
        m->reg.mmc5_board.prg[4] = value;
        break;
    case 0x5130u:
        /* Applied only when $5120-$512B are written; existing banks keep the
           value they stored. */
        m->reg.mmc5_board.chr_upper = (uint8_t)(value & 3u);
        break;
    case 0x5200u:
        m->reg.mmc5_board.split_control = value;
        break;
    case 0x5201u:
        m->reg.mmc5_board.split_scroll = value;
        break;
    case 0x5202u:
        m->reg.mmc5_board.split_bank = value;
        break;
    case 0x5203u:
        m->reg.mmc5_board.irq_compare = value;
        break;
    case 0x5204u:
        /* Bit 7 is the enable; the other bits are ignored. */
        m->reg.mmc5_board.irq_enable = (uint8_t)((value >> 7) & 1u);
        mmc5_sync_irq(nes);
        break;
    case 0x5205u:
        m->reg.mmc5_board.multiplicand = value;
        break;
    case 0x5206u:
        m->reg.mmc5_board.multiplier = value;
        break;
    default:
        if (addr >= 0x5120u && addr <= 0x512bu) {
            const uint32_t i = (uint32_t)(addr - 0x5120u);
            m->reg.mmc5_board.chr[i] =
                mmc5_assemble_chr(m->reg.mmc5_board.chr_mode, m->reg.mmc5_board.chr_upper,
                                  m->reg.mmc5_board.chr[i], value);
            m->reg.mmc5_board.last_chr_set = (uint8_t)(i >= 8u ? 1u : 0u);
        } else {
            return;
        }
        break;
    }
    nes->map.ops.rebuild(nes);
}

/* The byte a PPU fetch returns. Pattern reads select the CHR bank for the
   current mode and register set. Nametable and attribute reads return the
   ExRAM byte or the fill byte; CIRAM keeps the core byte. The wrapper filters
   palette reads before this hook, so $3F00-$3FFF never arrives. [NESdev Wiki
   "MMC5"] */
static uint8_t mmc5_ppu_fetch(struct nesturbator *nes, uint16_t addr, uint8_t source, uint8_t value)
{
    const struct nesturbator__mapper *m = &nes->mapper;
    uint32_t page;
    int background;

    /* The scanline detector hears every PPU read, in fetch order. */
    mmc5_observe_ppu_read(nes, addr);

    if (addr >= 0x2000u) {
        const uint16_t offset = (uint16_t)((addr - 0x2000u) & 0x0fffu);
        const uint16_t table = (uint16_t)(offset >> 10);
        const uint16_t within = (uint16_t)(offset & 0x03ffu);
        switch ((m->reg.mmc5_board.nt_map >> (2u * table)) & 3u) {
        case NESTURBATOR__NT_EXRAM:
            /* In modes 2 and 3 ExRAM belongs to the CPU: a nametable mapped to
               it reads as $00, not stale bytes. [NESdev Wiki "MMC5" ExRAM
               modes] */
            return mmc5_exram_nt_enabled(nes) != 0 ? m->reg.mmc5_board.exram[within] : 0u;
        case NESTURBATOR__NT_FILL:
            /* The MMC5 sees only the PPU address, not the core's fetch label:
               offset $3C0-$3FF within each 1 KiB table is the attribute region,
               so a $2007 read of one returns the replicated palette too.
               [NESdev Wiki "MMC5"] */
            return (within & 0x3c0u) == 0x3c0u ? (uint8_t)(m->reg.mmc5_board.fill_palette * 0x55u)
                                               : m->reg.mmc5_board.fill_tile;
        default:
            return value;
        }
    }

    page = (uint32_t)(addr >> 10) & 7u;
    if (source == NESTURBATOR__PPU_BG_PATTERN)
        background = (m->reg.mmc5_board.ppu_ctrl & 0x20u) != 0u;
    else if (source == NESTURBATOR__PPU_SPR_PATTERN)
        background = 0;
    else /* PPUDATA and OTHER use the set written last (sprite or background) */
        background = m->reg.mmc5_board.last_chr_set != 0u;

    return nesturbator__map_chr(
        nes, mmc5_chr_bank_1k(nes, m->reg.mmc5_board.chr_mode, page, background))[addr & 0x3ffu];
}

/* A write to a table mapped to ExRAM stores the byte in modes 0 and 1 and is
   dropped in modes 2 and 3, where the PPU has no ExRAM. Fill has no writable
   storage. [NESdev Wiki "MMC5" ExRAM modes] */
static void mmc5_ppu_nt_write(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    struct nesturbator__mapper *m = &nes->mapper;
    const uint16_t offset = (uint16_t)((addr - 0x2000u) & 0x0fffu);
    const uint16_t table = (uint16_t)(offset >> 10);
    const uint8_t source = (uint8_t)((m->reg.mmc5_board.nt_map >> (2u * table)) & 3u);
    if (source == NESTURBATOR__NT_EXRAM && mmc5_exram_nt_enabled(nes) != 0)
        m->reg.mmc5_board.exram[offset & 0x03ffu] = value;
}

/* $2000 and $2001 are heard only at the exact address; the $2008/$2009
   mirrors are not reported, so a mirror write does not change the board's
   8x16 belief. A $2001 write that turns rendering on after both bits 3 and 4
   were clear is a full clear, and so is a $4014 write. [NESdev Wiki "MMC5"] */
static void mmc5_cpu_notify(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    struct nesturbator__mapper *m = &nes->mapper;
    if (addr == 0x2000u) {
        m->reg.mmc5_board.ppu_ctrl = value;
    } else if (addr == 0x2001u) {
        const uint8_t old = m->reg.mmc5_board.ppu_mask;
        if ((old & 0x18u) == 0u && (value & 0x18u) != 0u)
            mmc5_full_clear(nes);
        m->reg.mmc5_board.ppu_mask = value;
    } else if (addr == 0x4014u) {
        /* The page groups this with the full clears but marks it "believed but
           not tested"; the caveat is recorded in the claim ladder. */
        mmc5_full_clear(nes);
    }
}

/* The multiplier product is available immediately, in either write order: a
   read of $5205 returns the low byte and $5206 the high byte. Modes 2 and 3
   return the ExRAM byte from $5C00-$5FFF; modes 0 and 1 leave the window on
   open bus, so the value passed in is returned unchanged. [NESdev Wiki
   "MMC5"] */
static uint8_t mmc5_cpu_read(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    struct nesturbator__mapper *m = &nes->mapper;
    const uint16_t product = (uint16_t)((uint16_t)m->reg.mmc5_board.multiplicand *
                                        (uint16_t)m->reg.mmc5_board.multiplier);
    /* An NMI-vector read is a full clear; the value is returned unchanged.
       [NESdev Wiki "MMC5" clear conditions] */
    if (addr == 0xfffau || addr == 0xfffbu) {
        mmc5_full_clear(nes);
        return value;
    }
    /* A $2002 read with vblank set resets the scanline counter only, leaving
       in-frame, pending, match and the last address alone. [NESdev Wiki
       "MMC5" $2002 scanline counter reset] */
    if (addr == 0x2002u) {
        if ((value & 0x80u) != 0u)
            m->reg.mmc5_board.scanline = 0u;
        return value;
    }
    /* $5204 reads bit 7 pending, bit 6 in-frame and zero everywhere else, then
       acknowledges pending without touching in-frame or the counter. [NESdev
       Wiki "MMC5" $5204] */
    if (addr == 0x5204u) {
        const uint8_t status = (uint8_t)((m->reg.mmc5_board.irq_pending != 0u ? 0x80u : 0u) |
                                         (m->reg.mmc5_board.in_frame != 0u ? 0x40u : 0u));
        mmc5_ack(nes);
        return status;
    }
    if (addr == 0x5205u)
        return (uint8_t)(product & 0xffu);
    if (addr == 0x5206u)
        return (uint8_t)(product >> 8u);
    if (addr >= 0x5c00u && addr <= 0x5fffu && m->reg.mmc5_board.exram_mode >= 2u)
        return m->reg.mmc5_board.exram[addr & 0x03ffu];
    return value;
}

static void mmc5_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE | NESTURBATOR_WATCH_CPU_READ |
                     NESTURBATOR_WATCH_CPU_NOTIFY | NESTURBATOR_WATCH_CPU_CLOCK |
                     NESTURBATOR_WATCH_PPU_FETCH | NESTURBATOR_WATCH_PPU_NT_WRITE;
}

/* The registers in struct field order, each with its legal maximum, then the
   1 KiB ExRAM. Derived page pointers and the multiplier product are rebuilt,
   never serialized. */
static void mmc5_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    nesturbator__sio_u8(io, &m->reg.mmc5_board.prg_mode, 3u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.chr_mode, 3u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.protect1, 3u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.protect2, 3u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.exram_mode, 3u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.nt_map, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.fill_tile, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.fill_palette, 3u);
    for (unsigned i = 0u; i < 5u; ++i)
        nesturbator__sio_u8(io, &m->reg.mmc5_board.prg[i], 255u);
    for (unsigned i = 0u; i < 12u; ++i)
        nesturbator__sio_u16(io, &m->reg.mmc5_board.chr[i], 1023u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.chr_upper, 3u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.irq_compare, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.irq_enable, 1u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.irq_pending, 1u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.in_frame, 1u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.scanline, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.match, 2u);
    nesturbator__sio_u16(io, &m->reg.mmc5_board.last_addr, 0xffffu);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.idle, 3u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.ppu_read_seen, 1u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.multiplicand, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.multiplier, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.ppu_ctrl, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.ppu_mask, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.last_chr_set, 1u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.split_control, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.split_scroll, 255u);
    nesturbator__sio_u8(io, &m->reg.mmc5_board.split_bank, 255u);
    nesturbator__sio_bytes(io, m->reg.mmc5_board.exram, sizeof m->reg.mmc5_board.exram);
}

void nesturbator__mapper_mmc5_ops(struct nesturbator__mapper_ops *out)
{
    out->init = mmc5_init;
    out->rebuild = mmc5_rebuild;
    out->cpu_write = mmc5_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = mmc5_state;
    out->cpu_clock = mmc5_cpu_clock;
    out->cpu_read = mmc5_cpu_read;
    out->cpu_notify = mmc5_cpu_notify;
    out->ppu_fetch = mmc5_ppu_fetch;
    out->ppu_nt_write = mmc5_ppu_nt_write;
}
