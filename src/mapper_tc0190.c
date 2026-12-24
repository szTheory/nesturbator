/* Mapper 33, Taito TC0190: the registers decode only in $8000-$BFFF on A0-A1
   with A2-A13 ignored (mask $A003). $8000/$8001 are the two 6-bit PRG bank
   registers and $8002/$8003 the two 2 KiB CHR registers (each value is the
   bank number unshifted: the lower half maps bank*2 and bank*2+1). $A000-$A003
   are the four 1 KiB CHR registers over the upper half. $8000 bit 6 selects
   mirroring (0 vertical, 1 horizontal), and $C000 and $E000 are fixed to the
   last two 8 KiB banks. $C000-$FFFF is not decoded at all. No IRQ, RAM,
   battery, CHR RAM or bus conflicts. Source: NESdev Wiki "iNES Mapper 033" and
   "Taito TC0190 pinout".

   A mapper-48 dump headed 33 loads and runs with no IRQ, wrong mirroring and
   its upper-bank register writes ignored, producing shaking or graphical
   quirks rather than a refusal; no header field reveals it. That is a
   documented limit, never a heuristic: the loader cannot tell the two apart,
   so mapper 48 is not inferred. */
#include "internal.h"
#include "state.h"

#define TC0190_PRG_PAGES 8u /* 1 KiB pages in one 8 KiB window */

static void tc0190_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE;
}

/* One 8 KiB PRG window (window 0 is $8000) from an 8 KiB bank number. Every
   page wraps by true modulo against the validated size, so a 6-bit register
   value cannot point outside the allocation. */
static void map_prg_window(struct nesturbator *nes, uint32_t window, uint32_t bank_8k)
{
    for (uint32_t i = 0u; i < TC0190_PRG_PAGES; ++i) {
        nes->map.cpu_r[16u + window * TC0190_PRG_PAGES + i] =
            nesturbator__map_prg(nes, bank_8k * TC0190_PRG_PAGES + i);
        nes->map.cpu_w[16u + window * TC0190_PRG_PAGES + i] = NULL;
    }
}

/* One 1 KiB CHR page; writable only for CHR-RAM, as the shared helpers are. */
static void map_chr_1k(struct nesturbator *nes, uint32_t page, uint32_t bank_1k)
{
    nes->map.chr_r[page] = nesturbator__map_chr(nes, bank_1k);
    nes->map.chr_w[page] = nes->cart.chr_is_ram != 0u ? nesturbator__map_chr(nes, bank_1k) : NULL;
}

static void tc0190_rebuild(struct nesturbator *nes)
{
    const struct nesturbator__mapper *m = &nes->mapper;
    const uint32_t banks_8k = (uint32_t)(nes->cart.prg_size / 8192u);
    map_prg_window(nes, 0u, (uint32_t)(m->reg.tc0190.prg[0] & 0x3fu));
    map_prg_window(nes, 1u, (uint32_t)(m->reg.tc0190.prg[1] & 0x3fu));
    /* The loader admits PRG in 8 KiB units, so banks_8k can be 1.
       The banks_8k >= 2u test guards banks_8k - 2u. The profile requires
       nonzero PRG, so banks_8k - 1u is safe. */
    map_prg_window(nes, 2u, banks_8k >= 2u ? banks_8k - 2u : 0u);
    map_prg_window(nes, 3u, banks_8k - 1u);
    /* The two 2 KiB registers hold the bank number unshifted: the lower half
       maps bank*2 and bank*2+1, not the 4 KiB helper. The four 1 KiB registers
       cover the upper half. */
    for (uint32_t i = 0u; i < 2u; ++i) {
        const uint32_t bank = (uint32_t)m->reg.tc0190.chr[i];
        map_chr_1k(nes, i * 2u + 0u, bank * 2u + 0u);
        map_chr_1k(nes, i * 2u + 1u, bank * 2u + 1u);
    }
    for (uint32_t i = 0u; i < 4u; ++i)
        map_chr_1k(nes, 4u + i, (uint32_t)m->reg.tc0190.chr[2u + i]);
    /* $8000 bit 6 clear is vertical mirroring: nametables 0,1,0,1. Set is
       horizontal: 0,0,1,1. NESdev Wiki "Mirroring". */
    if ((m->reg.tc0190.mirror & 1u) == 0u) {
        nes->map.nt[0] = 0u;
        nes->map.nt[1] = 1u;
        nes->map.nt[2] = 0u;
        nes->map.nt[3] = 1u;
    } else {
        nes->map.nt[0] = 0u;
        nes->map.nt[1] = 0u;
        nes->map.nt[2] = 1u;
        nes->map.nt[3] = 1u;
    }
}

static void tc0190_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                             uint64_t cpu_cycle)
{
    struct nesturbator__mapper *m = &nes->mapper;
    (void)cpu_cycle;
    /* The registers decode only in $8000-$BFFF, on A0-A1 with A2-A13 ignored
       ($A003): $8000-$8003 are PRG 0/1 and the two 2 KiB CHR registers, and
       $A000-$A003 are the four 1 KiB CHR registers. $C000-$FFFF is not decoded
       (NESdev Wiki "iNES Mapper 033"). */
    if (addr < 0x8000u || addr >= 0xc000u)
        return;
    switch (addr & 0xa003u) {
    case 0x8000u:
        m->reg.tc0190.prg[0] = (uint8_t)(value & 0x3fu);
        m->reg.tc0190.mirror = (uint8_t)((value >> 6) & 1u);
        break;
    case 0x8001u:
        m->reg.tc0190.prg[1] = (uint8_t)(value & 0x3fu);
        break;
    case 0x8002u:
        m->reg.tc0190.chr[0] = value;
        break;
    case 0x8003u:
        m->reg.tc0190.chr[1] = value;
        break;
    case 0xa000u:
        m->reg.tc0190.chr[2] = value;
        break;
    case 0xa001u:
        m->reg.tc0190.chr[3] = value;
        break;
    case 0xa002u:
        m->reg.tc0190.chr[4] = value;
        break;
    case 0xa003u:
        m->reg.tc0190.chr[5] = value;
        break;
    default:
        return;
    }
    nes->map.ops.rebuild(nes);
}

/* State: the two PRG banks, the six CHR registers and the mirror bit, in
   struct field order (66-CONTEXT.md). The board has no IRQ, so a state that
   carries the line up cannot have come from it. */
static void tc0190_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    for (unsigned i = 0u; i < 2u; ++i)
        nesturbator__sio_u8(io, &m->reg.tc0190.prg[i], 63u);
    for (unsigned i = 0u; i < 6u; ++i)
        nesturbator__sio_u8(io, &m->reg.tc0190.chr[i], 255u);
    nesturbator__sio_u8(io, &m->reg.tc0190.mirror, 1u);
    nesturbator__sio_check(io, io->irq == 0u);
}

void nesturbator__mapper_tc0190_ops(struct nesturbator__mapper_ops *out)
{
    out->init = tc0190_init;
    out->rebuild = tc0190_rebuild;
    out->cpu_write = tc0190_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = tc0190_state;
}
