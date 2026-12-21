/* Mapper 11, Color Dreams: CCCC LLPP selects a 32 KiB PRG bank and
   an 8 KiB CHR bank. Bits 3-2 control the lockout and have no mapper effect.
   NESdev Wiki "Color Dreams", "INES Mapper 011" and "Bus conflict".
   Submappers 0 and 1 have no bus conflict; submapper 2 ANDs each write with
   the ROM byte at the same address, which is the only submapper NESdev lists
   as conflicting. Power-on bank zero is a model choice. A bank value beyond
   the validated size wraps modulo it, as every board's PRG page does (D-03). */
#include "internal.h"
#include "state.h"

static void colordreams_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE;
    if (nes->mapper.submapper == 2u)
        nes->map.watch |= NESTURBATOR_WATCH_BUS_CONFLICT;
}

static void colordreams_rebuild(struct nesturbator *nes)
{
    struct nesturbator__map *map = &nes->map;
    const uint8_t value = nes->mapper.reg.colordreams.bank;
    const uint32_t bank = value & 3u;
    nesturbator__map_prg_ram(nes);
    for (uint32_t i = 16u; i < 48u; ++i) {
        map->cpu_r[i] = nesturbator__map_prg(nes, bank * 32u + (i - 16u));
        map->cpu_w[i] = NULL;
    }
    nesturbator__map_chr_8k(nes, (value >> 4) & 15u);
    nesturbator__map_header_mirroring(nes);
}

static void colordreams_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                                  uint64_t cpu_cycle)
{
    (void)cpu_cycle;
    if (addr >= 0x8000u) {
        nes->mapper.reg.colordreams.bank = value;
        nes->map.ops.rebuild(nes);
    }
}

static void colordreams_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    nesturbator__sio_u8(io, &m->reg.colordreams.bank, 0xffu);
}

void nesturbator__mapper_colordreams_ops(struct nesturbator__mapper_ops *out)
{
    out->init = colordreams_init;
    out->rebuild = colordreams_rebuild;
    out->cpu_write = colordreams_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = colordreams_state;
}
