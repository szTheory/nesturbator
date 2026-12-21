/* Mapper 87, J87: writes at $6000-$7FFF select an 8 KiB CHR bank with
   the low two latch bits reversed. The CPU reads open bus there because
   the model maps no PRG RAM. Trainers are refused because that range
   includes $7000. NESdev Wiki "INES Mapper 087" and "J87".
   Power-on bank zero is a model choice. */
#include "internal.h"
#include "state.h"

static void j87_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE;
}

static void j87_rebuild(struct nesturbator *nes)
{
    struct nesturbator__map *map = &nes->map;
    const uint8_t value = nes->mapper.reg.j87.bank;
    const uint32_t prg_pages = (uint32_t)(nes->cart.prg_size / 1024u);
    nesturbator__map_prg_ram(nes);
    for (uint32_t i = 16u; i < 48u; ++i) {
        map->cpu_r[i] = nesturbator__map_prg(nes, (i - 16u) % prg_pages);
        map->cpu_w[i] = NULL;
    }
    nesturbator__map_chr_8k(nes, ((value & 1u) << 1) | ((value >> 1) & 1u));
    nesturbator__map_header_mirroring(nes);
}

static void j87_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value, uint64_t cpu_cycle)
{
    (void)cpu_cycle;
    if (addr >= 0x6000u && addr <= 0x7fffu) {
        nes->mapper.reg.j87.bank = value;
        nes->map.ops.rebuild(nes);
    }
}

static void j87_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    nesturbator__sio_u8(io, &m->reg.j87.bank, 0xffu);
}

void nesturbator__mapper_j87_ops(struct nesturbator__mapper_ops *out)
{
    out->init = j87_init;
    out->rebuild = j87_rebuild;
    out->cpu_write = j87_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = j87_state;
}
