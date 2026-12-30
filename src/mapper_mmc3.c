/* Mapper 4, MMC3 (Sharp and NEC revisions): eight bank registers behind a
   select/data pair at $8000-$9FFF, mirroring and RAM control at $A000-$BFFF,
   and a scanline counter at $C000-$FFFF that is clocked by rises of PPU A12.
   Source: NESdev Wiki "MMC3" (oldid 24268), "NES 2 submappers" (mapper 004)
   and "Mirroring". MMC3 has no bus conflict, so the watch is the CPU write and
   the PPU A12 edge only.

   Registers decode by addr & $E001, so each 8 KiB range is an even/odd pair
   mirrored across the range. R0/R1 are 2 KiB CHR banks (low bit ignored), R2-R5
   are 1 KiB CHR banks, R6/R7 are 8 KiB PRG banks (top two bits ignored). Every
   bank number wraps by true modulo against the validated size, so a 16 KiB PRG
   aliases its two 8 KiB banks and no register value can point outside the
   allocation.

   Power-on is a zeroed block (see mapper.h): PRG mode 0, no CHR inversion,
   vertical mirroring, IRQ disabled, and RAM enabled and writable. */
#include "internal.h"
#include "state.h"

#define MMC3_PRG_PAGES 8u /* 1 KiB pages in one 8 KiB window */

static void mmc3_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE | NESTURBATOR_WATCH_PPU_A12;
}

/* One 1 KiB CHR page; writable only for CHR-RAM, as the shared 4 KiB helper does. */
static void map_chr_1k(struct nesturbator *nes, uint32_t page, uint32_t bank_1k)
{
    nes->map.chr_r[page] = nesturbator__map_chr(nes, bank_1k);
    nes->map.chr_w[page] = nes->cart.chr_is_ram != 0u ? nesturbator__map_chr(nes, bank_1k) : NULL;
}

/* One 8 KiB PRG window (window 0 is $8000) from an 8 KiB bank number. */
static void map_prg_window(struct nesturbator *nes, uint32_t window, uint32_t bank_8k)
{
    for (uint32_t i = 0u; i < MMC3_PRG_PAGES; ++i) {
        nes->map.cpu_r[16u + window * MMC3_PRG_PAGES + i] =
            nesturbator__map_prg(nes, bank_8k * MMC3_PRG_PAGES + i);
        nes->map.cpu_w[16u + window * MMC3_PRG_PAGES + i] = NULL;
    }
}

/* The part of the ROM that the MMC3's bank numbers reach: each number, the two
   fixed banks included, is ANDed with the mask and ORed with the base. A CHR
   number with the chr_ram bit set reaches CHR RAM instead. */
struct mmc3_window {
    uint32_t prg_and, prg_or; /* 8 KiB banks */
    uint32_t chr_and, chr_or; /* 1 KiB banks */
    uint32_t chr_ram;         /* the bank bit that selects CHR RAM, or 0 */
};

static void mmc3_prg(struct nesturbator *nes, const struct mmc3_window *w, uint32_t window,
                     uint32_t bank_8k)
{
    map_prg_window(nes, window, (bank_8k & w->prg_and) | w->prg_or);
}

static void mmc3_chr(struct nesturbator *nes, const struct mmc3_window *w, uint32_t page,
                     uint32_t bank_1k)
{
    if ((bank_1k & w->chr_ram) != 0u) {
        /* The low three bits reach all of the 8 KiB, whatever the value. */
        uint8_t *ram = nes->cart.chr_ram + (size_t)(bank_1k & 7u) * 1024u;
        nes->map.chr_r[page] = ram;
        nes->map.chr_w[page] = ram;
        return;
    }
    map_chr_1k(nes, page, (bank_1k & w->chr_and) | w->chr_or);
}

static void mmc3_rebuild_window(struct nesturbator *nes, const struct mmc3_window *w)
{
    const struct nesturbator__mapper *m = &nes->mapper;
    struct nesturbator__map *map = &nes->map;
    const uint32_t banks_8k = (uint32_t)(nes->cart.prg_size / 8192u);
    const uint32_t second_last = banks_8k - 2u;
    const uint32_t last = banks_8k - 1u;
    const uint32_t r6 = (uint32_t)(m->reg.mmc3.r[6] & 0x3fu);
    const uint32_t r7 = (uint32_t)(m->reg.mmc3.r[7] & 0x3fu);
    /* PRG mode (select bit 6): 0 puts R6 at $8000 and the second-last bank at
       $C000; 1 swaps them. R7 at $A000 and the last bank at $E000 never move. */
    if ((m->reg.mmc3.select & 0x40u) == 0u) {
        mmc3_prg(nes, w, 0u, r6);
        mmc3_prg(nes, w, 2u, second_last);
    } else {
        mmc3_prg(nes, w, 0u, second_last);
        mmc3_prg(nes, w, 2u, r6);
    }
    mmc3_prg(nes, w, 1u, r7);
    mmc3_prg(nes, w, 3u, last);
    /* CHR (select bit 7): the two 2 KiB banks R0, R1 sit in the lower half
       ($0000) and the four 1 KiB banks R2-R5 in the upper half; inversion swaps
       the halves. */
    {
        const uint32_t two_kib = (m->reg.mmc3.select & 0x80u) != 0u ? 4u : 0u;
        const uint32_t one_kib = (m->reg.mmc3.select & 0x80u) != 0u ? 0u : 4u;
        const uint32_t r0 = (uint32_t)(m->reg.mmc3.r[0] & 0xfeu);
        const uint32_t r1 = (uint32_t)(m->reg.mmc3.r[1] & 0xfeu);
        mmc3_chr(nes, w, two_kib + 0u, r0);
        mmc3_chr(nes, w, two_kib + 1u, r0 | 1u);
        mmc3_chr(nes, w, two_kib + 2u, r1);
        mmc3_chr(nes, w, two_kib + 3u, r1 | 1u);
        for (uint32_t i = 0u; i < 4u; ++i)
            mmc3_chr(nes, w, one_kib + i, m->reg.mmc3.r[2u + i]);
    }
    /* $A000 bit 0 clear is vertical mirroring: a vertical arrangement of
       screens sharing columns, so nametables 0,1,0,1 (NESdev Wiki "Mirroring").
       Set is horizontal mirroring, nametables 0,0,1,1. NESdev now words the
       board's two settings as "arrangement", so both terms are given. */
    if ((m->reg.mmc3.mirror & 1u) == 0u) {
        map->nt[0] = 0u;
        map->nt[1] = 1u;
        map->nt[2] = 0u;
        map->nt[3] = 1u;
    } else {
        map->nt[0] = 0u;
        map->nt[1] = 0u;
        map->nt[2] = 1u;
        map->nt[3] = 1u;
    }
    /* PRG RAM at $6000-$7FFF. $A001 bit 7 enables it and bit 6 write-protects
       it; the field holds the byte XOR $80 (D-08), so here bit 7 set means
       disabled and bit 6 set means protected. A disabled RAM is NULL pages in
       both directions (open bus reads, dropped writes) and a protected RAM is
       NULL write pages only, so the bus needs no branch (NESdev Wiki "MMC3",
       "PRG RAM protect"). Bits 5-0 are not read.

       iNES 1 cannot name MMC6, the board on StarTropics, whose $A001 enables
       are the high nibble: $F0 enables both 512-byte banks (NESdev Wiki
       "MMC6"). Applying the MMC3 gate to that byte write-protects the 8 KiB
       window, so an iNES 1 mapper 4 image keeps its PRG RAM enabled and
       writable regardless of the written value. The workaround is deliberately
       independent of the value; NES 2-format MMC3 keeps the exact gating above. */
    if ((nes->cart.bytes[7] & 0x0cu) != 0x08u) {
        nesturbator__map_prg_ram_8k(nes, nes->cart.prg_ram);
    } else {
        nesturbator__map_prg_ram_8k(nes,
                                    (m->reg.mmc3.a001_x & 0x80u) == 0u ? nes->cart.prg_ram : NULL);
        if ((m->reg.mmc3.a001_x & 0x40u) != 0u) {
            for (uint32_t i = 8u; i < 16u; ++i)
                map->cpu_w[i] = NULL;
        }
    }
}

static void mmc3_rebuild(struct nesturbator *nes)
{
    static const struct mmc3_window all = {UINT32_MAX, 0u, UINT32_MAX, 0u, 0u};
    mmc3_rebuild_window(nes, &all);
}

static void mmc3_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                           uint64_t cpu_cycle)
{
    struct nesturbator__mapper *m = &nes->mapper;
    (void)cpu_cycle;
    if (addr < 0x8000u)
        return;
    switch (addr & 0xe001u) {
    case 0x8000u:
        m->reg.mmc3.select = value;
        break;
    case 0x8001u:
        m->reg.mmc3.r[m->reg.mmc3.select & 7u] = value;
        break;
    case 0xa000u:
        m->reg.mmc3.mirror = value;
        break;
    case 0xc000u:
        m->reg.mmc3.latch = value; /* the latch only: no reload, no IRQ change */
        return;
    case 0xc001u:
        /* Clears the counter and sets the reload flag; the next clock loads the latch. */
        m->reg.mmc3.counter = 0u;
        m->reg.mmc3.reload = 1u;
        return;
    case 0xe000u:
        /* Disables and acknowledges the board's IRQ; the counter keeps running. Only the
           board's own source is cleared: nesturbator__irq_update ORs in the APU's. */
        m->reg.mmc3.irq_enable = 0u;
        m->irq = 0u;
        nesturbator__irq_update(nes);
        return;
    case 0xe001u:
        m->reg.mmc3.irq_enable = 1u;
        return;
    case 0xa001u:
        /* Stored XOR $80 so a zeroed block is RAM enabled and writable (D-08); NESdev
           Wiki "MMC3" leaves the $A001 power-on state unspecified. */
        m->reg.mmc3.a001_x = (uint8_t)(value ^ 0x80u);
        break;
    default:
        return;
    }
    nes->map.ops.rebuild(nes);
}

/* One counter clock (NESdev Wiki "MMC3", "IRQ Specifics"; blargg 5-MMC3 and 6-MMC3_alt).
   The counter reloads from the latch when it is zero or the reload flag is set, else it
   decrements. It fires when it reaches zero with the IRQ enabled. The Sharp revision (submapper
   0, and every iNES 1 image) fires on that rule alone, so a latch of 0 fires on every clock. The
   NEC revision (submapper 4) fires only if the counter was not already zero or the reload flag
   was set, so a reload to 0 from a zero counter stays silent. */
static void clock_counter(struct nesturbator *nes)
{
    struct nesturbator__mapper *m = &nes->mapper;
    const uint8_t old = m->reg.mmc3.counter;
    const uint8_t reload_seen = m->reg.mmc3.reload;
    const int nec = m->submapper == 4u;
    if (old == 0u || reload_seen != 0u)
        m->reg.mmc3.counter = m->reg.mmc3.latch;
    else
        m->reg.mmc3.counter = (uint8_t)(old - 1u);
    m->reg.mmc3.reload = 0u;
    if (m->reg.mmc3.counter == 0u && m->reg.mmc3.irq_enable != 0u &&
        (!nec || old != 0u || reload_seen != 0u)) {
        m->irq = 1u;
        nesturbator__irq_update(nes);
    }
}

/* The counter clocks on a rise of A12 only after A12 has "remained low for three falling edges
   of M2" (NESdev Wiki "MMC3"), which filters the short low windows between sprite fetches. The
   M2 fall clock is nes->cpu_cycle, correct on every region: inside a hook it counts the M2
   falls strictly before the dot, so cpu_cycle(rise) - cpu_cycle(A12 fall) is the number of M2
   falls between the two edges and three or more clocks (D-05). The board keeps its own A12
   level and fall record, never map.a12; a repeated level is ignored, so only the A12 falling
   edge sets the record. The tick argument is not used (it is NTSC-only arithmetic). */
static void mmc3_ppu_a12(struct nesturbator *nes, uint8_t level, uint64_t tick)
{
    struct nesturbator__mapper *m = &nes->mapper;
    (void)tick;
    if (level == m->reg.mmc3.a12)
        return;
    m->reg.mmc3.a12 = level;
    if (level == 0u)
        m->reg.mmc3.low_cycle = nes->cpu_cycle;
    else if (nes->cpu_cycle - m->reg.mmc3.low_cycle >= 3u)
        clock_counter(nes);
}

/* State: NESdev Wiki "MMC3": bank select, R0-R7, mirroring, PRG RAM protect and the scanline
 * counter. */
static void mmc3_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    nesturbator__sio_u8(io, &m->reg.mmc3.select, 0xffu);
    for (unsigned i = 0u; i < 8u; ++i)
        nesturbator__sio_u8(io, &m->reg.mmc3.r[i], 0xffu);
    nesturbator__sio_u8(io, &m->reg.mmc3.mirror, 0xffu);
    nesturbator__sio_u8(io, &m->reg.mmc3.a001_x, 0xffu);
    nesturbator__sio_u8(io, &m->reg.mmc3.latch, 0xffu);
    nesturbator__sio_u8(io, &m->reg.mmc3.counter, 0xffu);
    nesturbator__sio_u8(io, &m->reg.mmc3.reload, 1u);
    nesturbator__sio_u8(io, &m->reg.mmc3.irq_enable, 1u);
    nesturbator__sio_u8(io, &m->reg.mmc3.a12, 1u);
    nesturbator__sio_u64(io, &m->reg.mmc3.low_cycle);
}

/* Mapper 118, TxSROM: an MMC3 whose CHR A17 output drives CIRAM A10, so the
   CHR bank register that covers a nametable slot picks its CIRAM page with bit 7
   and $A000 is not connected (NESdev Wiki "INES Mapper 118"). The MMC3 sees PPU
   A12 as 0 at $2000-$2FFF, so the registers of the $0000-$0FFF half cover the
   slots: R0 for $2000 and $2400 and R1 for $2800 and $2C00, or with the CHR
   mode bit set R2 to R5 for one slot each. Through $2007, $3000-$3EFF has A12
   set, so by that wiring the board would take the $1000 registers there; the
   core keeps the $2000 map, which is not modelled further. */
static void txsrom_rebuild(struct nesturbator *nes)
{
    const struct nesturbator__mapper *m = &nes->mapper;
    const int inverted = (m->reg.mmc3.select & 0x80u) != 0u;
    mmc3_rebuild(nes);
    for (uint32_t slot = 0u; slot < 4u; ++slot) {
        const uint8_t bank = inverted ? m->reg.mmc3.r[2u + slot] : m->reg.mmc3.r[slot >> 1u];
        nes->map.nt[slot] = (uint8_t)(bank >> 7u);
    }
}

/* Mapper 119, TQROM: an MMC3 with CHR ROM and 8 KiB of CHR RAM. Bit 6 of a CHR
   bank value is the chip select, 1 for CHR RAM; the other bits are the bank, so
   CHR ROM is at most 64 KiB (NESdev Wiki "INES Mapper 119"). */
static void tqrom_rebuild(struct nesturbator *nes)
{
    static const struct mmc3_window chips = {UINT32_MAX, 0u, 0x3fu, 0u, 0x40u};
    mmc3_rebuild_window(nes, &chips);
}

/* The multicarts, mappers 37 and 47: an MMC3 without PRG RAM, and a block
   register in its place at $6000-$7FFF. The MMC3 takes a write there for a RAM
   write, so the register hears it only while $A001 leaves RAM enabled and
   unprotected; reads are open bus (NESdev Wiki "INES Mapper 037" and "INES
   Mapper 047"). The console's reset line clears mapper 37's register, which
   brings the menu back (mapper 037 page). The mapper 047 page does not say what
   reset does, so clearing it there is an owned choice (D-02). The power-on value
   is zero, and the register is writable before any $A001 write; both are owned
   choices. */
static uint8_t multicart_bits(const struct nesturbator__mapper *m)
{
    return m->id == 47u ? 1u : 7u; /* mapper 37 wires three bits, mapper 47 one */
}

static void multicart_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                                uint64_t cpu_cycle)
{
    struct nesturbator__mapper *m = &nes->mapper;
    /* a001_x holds the byte XOR $80, so both bits clear is enabled and unprotected. This is the
       written value for both header forms: the iNES 1 rule that keeps RAM open in mmc3_rebuild
       does not reach the register. */
    if (addr >= 0x6000u && addr < 0x8000u && (m->reg.mmc3.a001_x & 0xc0u) == 0u) {
        m->reg.mmc3.outer = (uint8_t)(value & multicart_bits(m));
        nes->map.ops.rebuild(nes);
        return;
    }
    mmc3_cpu_write(nes, addr, value, cpu_cycle);
}

static void multicart_reset(struct nesturbator *nes)
{
    nes->mapper.reg.mmc3.outer = 0u;
}

/* The MMC3's fields, then the block register. */
static void multicart_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    mmc3_state(m, io);
    nesturbator__sio_u8(io, &m->reg.mmc3.outer, multicart_bits(m));
}

/* Value 0-2 is the first 64 KiB of PRG, 3 the second, 4-6 the 128 KiB from
   $20000 and 7 the last 64 KiB; 4-7 take the upper 128 KiB of CHR ROM. */
static void m37_rebuild(struct nesturbator *nes)
{
    static const struct mmc3_window blocks[8] = {
        {7u, 0u, 127u, 0u, 0u},     {7u, 0u, 127u, 0u, 0u},     {7u, 0u, 127u, 0u, 0u},
        {7u, 8u, 127u, 0u, 0u},     {15u, 16u, 127u, 128u, 0u}, {15u, 16u, 127u, 128u, 0u},
        {15u, 16u, 127u, 128u, 0u}, {7u, 24u, 127u, 128u, 0u},
    };
    mmc3_rebuild_window(nes, &blocks[nes->mapper.reg.mmc3.outer & 7u]);
}

/* Bit 0 picks a 128 KiB half of PRG and of CHR ROM. */
static void m47_rebuild(struct nesturbator *nes)
{
    const uint32_t half = nes->mapper.reg.mmc3.outer & 1u;
    const struct mmc3_window block = {15u, half * 16u, 127u, half * 128u, 0u};
    mmc3_rebuild_window(nes, &block);
}

void nesturbator__mapper_mmc3_ops(struct nesturbator__mapper_ops *out)
{
    out->init = mmc3_init;
    out->rebuild = mmc3_rebuild;
    out->cpu_write = mmc3_cpu_write;
    out->ppu_a12 = mmc3_ppu_a12;
    out->ppu_read = NULL;
    out->state = mmc3_state;
}

/* Every other member is the MMC3's, so the state bytes have the mapper 4 layout. */
void nesturbator__mapper_txsrom_ops(struct nesturbator__mapper_ops *out)
{
    nesturbator__mapper_mmc3_ops(out);
    out->rebuild = txsrom_rebuild;
}

void nesturbator__mapper_tqrom_ops(struct nesturbator__mapper_ops *out)
{
    nesturbator__mapper_mmc3_ops(out);
    out->rebuild = tqrom_rebuild;
}

/* The IRQ and A12 members are the MMC3's; the two boards differ in rebuild
   and in multicart_bits. */
void nesturbator__mapper_m37_ops(struct nesturbator__mapper_ops *out)
{
    nesturbator__mapper_mmc3_ops(out);
    out->rebuild = m37_rebuild;
    out->cpu_write = multicart_cpu_write;
    out->state = multicart_state;
    out->reset = multicart_reset;
}

void nesturbator__mapper_m47_ops(struct nesturbator__mapper_ops *out)
{
    nesturbator__mapper_m37_ops(out);
    out->rebuild = m47_rebuild;
}
