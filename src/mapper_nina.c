/* Mapper 79, NINA-003-006: .... PCCC selects a 32 KiB PRG bank and an
   8 KiB CHR bank. The latch responds only when A15-A13 = 010 and A8 = 1,
   the sixteen odd pages from $4100 through $5FFF. Bus conflicts are absent.
   NESdev Wiki "NINA-003-006" and "INES Mapper 079".
   Power-on bank zero is a model choice. */
#include "internal.h"
#include "state.h"

static void nina_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE;
}

static void nina_rebuild(struct nesturbator *nes)
{
    struct nesturbator__map *map = &nes->map;
    const uint8_t value = nes->mapper.reg.nina.bank;
    const uint32_t bank = (value >> 3) & 1u;
    nesturbator__map_prg_ram(nes);
    for (uint32_t i = 16u; i < 48u; ++i) {
        map->cpu_r[i] = nesturbator__map_prg(nes, bank * 32u + (i - 16u));
        map->cpu_w[i] = NULL;
    }
    nesturbator__map_chr_8k(nes, value & 7u);
    nesturbator__map_header_mirroring(nes);
}

static void nina_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                           uint64_t cpu_cycle)
{
    (void)cpu_cycle;
    if ((addr & 0xE100u) == 0x4100u) {
        nes->mapper.reg.nina.bank = value;
        nes->map.ops.rebuild(nes);
    }
}

static void nina_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    nesturbator__sio_u8(io, &m->reg.nina.bank, 0xffu);
}

void nesturbator__mapper_nina_ops(struct nesturbator__mapper_ops *out)
{
    out->init = nina_init;
    out->rebuild = nina_rebuild;
    out->cpu_write = nina_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = nina_state;
}
