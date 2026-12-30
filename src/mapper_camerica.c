/* Mapper 71, Camerica and Codemasters boards: a switchable 16 KiB PRG bank at
   $8000-$BFFF, the last 16 KiB bank fixed at $C000-$FFFF, and 8 KiB of CHR
   RAM. A CPU write to $C000-$FFFF selects the bank from the low four bits.
   There are no bus conflicts, so the written value is used as it is. Source:
   NESdev Wiki "INES Mapper 071".

   Mirroring is soldered on most boards. The Fire Hawk board (NES 2
   submapper 1) instead shows one CIRAM page in all four nametables, chosen by
   bit 4 of a write to $8000-$9FFF. Submapper 0 never changes mirroring. An
   iNES 1 header cannot say which board it is: it keeps the header mirroring
   until the first write to $9000-$9FFF and follows that range from then on.
   That rule is a documented heuristic for Fire Hawk, not hardware; the
   narrower range leaves alone the games that write to $8000 by habit.

   NESdev leaves the power-on bank and page unspecified. Zero for both is an
   owned choice; the reset vector is read from the fixed last bank whatever the
   bank register holds. The loader starts submapper 1 on page 0. A soft reset
   keeps both, because the cartridge sees no reset line. */
#include "internal.h"
#include "state.h"

#define CAMERICA_BANK_MASK 0x0fu
/* mirror: 0 is the header arrangement, 1 is one-screen page 0, 2 is page 1. */
#define CAMERICA_MIRROR_MAX 2u

static void camerica_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE;
}

static void camerica_rebuild(struct nesturbator *nes)
{
    struct nesturbator__map *map = &nes->map;
    const uint32_t bank = nes->mapper.reg.camerica.prg;
    const uint32_t last_1k = (uint32_t)(nes->cart.prg_size / 1024u) - 16u;
    for (uint32_t i = 16u; i < 32u; ++i) {
        map->cpu_r[i] = nesturbator__map_prg(nes, bank * 16u + (i - 16u));
        map->cpu_w[i] = NULL;
    }
    for (uint32_t i = 32u; i < 48u; ++i) {
        map->cpu_r[i] = nesturbator__map_prg(nes, last_1k + (i - 32u));
        map->cpu_w[i] = NULL;
    }
    nesturbator__map_chr_8k(nes, 0u);
    if (nes->mapper.reg.camerica.mirror == 0u) {
        nesturbator__map_header_mirroring(nes);
    } else {
        const uint8_t page = (uint8_t)(nes->mapper.reg.camerica.mirror - 1u);
        for (uint32_t k = 0u; k < 4u; ++k)
            map->nt[k] = page;
    }
}

/* Whether a write to addr sets the one-screen page on this cartridge. */
static int camerica_is_mirror_write(const struct nesturbator *nes, uint16_t addr)
{
    if (addr < 0x8000u || addr > 0x9fffu)
        return 0;
    if (nes->mapper.submapper == 1u)
        return 1;
    /* Submapper 0 of a NES 2 header is fixed; iNES 1 gets the heuristic. */
    return (nes->cart.bytes[7] & 0x0cu) != 0x08u && addr >= 0x9000u;
}

static void camerica_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                               uint64_t cpu_cycle)
{
    (void)cpu_cycle;
    if (addr >= 0xc000u)
        nes->mapper.reg.camerica.prg = (uint8_t)(value & CAMERICA_BANK_MASK);
    else if (camerica_is_mirror_write(nes, addr))
        nes->mapper.reg.camerica.mirror = (uint8_t)(1u + ((value >> 4) & 1u));
    else
        return;
    nes->map.ops.rebuild(nes);
}

/* State: the bank register, then the mirroring choice. Fire Hawk starts on a
   one-screen page and no write returns it to the header arrangement, so a
   state that holds 0 there is not one this board can reach. */
static void camerica_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    nesturbator__sio_u8(io, &m->reg.camerica.prg, CAMERICA_BANK_MASK);
    const uint8_t mirror = nesturbator__sio_u8(io, &m->reg.camerica.mirror, CAMERICA_MIRROR_MAX);
    nesturbator__sio_check(io, m->submapper != 1u || mirror != 0u);
}

void nesturbator__mapper_camerica_ops(struct nesturbator__mapper_ops *out)
{
    out->init = camerica_init;
    out->rebuild = camerica_rebuild;
    out->cpu_write = camerica_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = camerica_state;
}
