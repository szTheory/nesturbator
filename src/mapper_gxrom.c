/* Mapper 66, GxROM: the xxPP xxCC latch selects 32 KiB of PRG ROM and
   8 KiB of CHR ROM. Writes at $8000-$FFFF are subject to AND bus conflicts.
   Header mirroring is fixed. Source: NESdev Wiki "GxROM", "INES Mapper 066"
   and "Bus conflict". Power-on bank zero is a model choice, as with CNROM. */
#include "internal.h"
#include "state.h"

static void gxrom_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE | NESTURBATOR_WATCH_BUS_CONFLICT;
}

static void gxrom_rebuild(struct nesturbator *nes)
{
    struct nesturbator__map *map = &nes->map;
    const uint8_t value = nes->mapper.reg.gxrom.bank;
    const uint32_t bank = (value >> 4) & 3u;
    nesturbator__map_prg_ram(nes);
    for (uint32_t i = 16u; i < 48u; ++i) {
        map->cpu_r[i] = nesturbator__map_prg(nes, bank * 32u + (i - 16u));
        map->cpu_w[i] = NULL;
    }
    nesturbator__map_chr_8k(nes, value & 3u);
    nesturbator__map_header_mirroring(nes);
}

static void gxrom_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                            uint64_t cpu_cycle)
{
    (void)cpu_cycle;
    if (addr < 0x8000u)
        return;
    nes->mapper.reg.gxrom.bank = value;
    nes->map.ops.rebuild(nes);
}

static void gxrom_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    nesturbator__sio_u8(io, &m->reg.gxrom.bank, 0xffu);
}

void nesturbator__mapper_gxrom_ops(struct nesturbator__mapper_ops *out)
{
    out->init = gxrom_init;
    out->rebuild = gxrom_rebuild;
    out->cpu_write = gxrom_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = gxrom_state;
}
