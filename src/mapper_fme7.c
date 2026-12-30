/* Mapper 69 on the default board: the Sunsoft FME-7 as the standard cartridges
   wire it, without the 5B's sound. The registers, bank windows and IRQ follow
   NESdev Wiki "Sunsoft FME-7". $C000-$FFFF, the 5B's ports, do nothing here, and
   every register powers on as zero, an owned choice where the hardware is not
   documented. The FC-GMK board has its own code in mapper_fc_gmk.c. */
#include <string.h>

#include "internal.h"
#include "state.h"

/* Command $D. */
#define FME7_IRQ_OUTPUT 0x01u
#define FME7_IRQ_COUNT 0x80u

static void fme7_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE | NESTURBATOR_WATCH_CPU_CLOCK;
}

static void map_prg_window(struct nesturbator *nes, unsigned first_page, uint32_t bank)
{
    for (unsigned page = 0u; page < 8u; ++page)
        nes->map.cpu_r[first_page + page] = nesturbator__map_prg(nes, bank * 8u + page);
}

/* $6000-$7FFF, command $8 (ERbB BBBB). With R (bit 6) clear it shows a PRG ROM
   bank, read only. With R set it is the RAM, which E (bit 7) enables; a disabled
   or absent RAM leaves the bus open. */
static void map_low_window(struct nesturbator *nes)
{
    const uint8_t control = nes->mapper.reg.fme7.prg_low;
    if ((control & 0x40u) != 0u) {
        nesturbator__map_prg_ram_8k(nes, (control & 0x80u) != 0u ? nes->cart.prg_ram : NULL);
        return;
    }
    map_prg_window(nes, 8u, control & 0x3fu);
    for (unsigned page = 8u; page < 16u; ++page)
        nes->map.cpu_w[page] = NULL;
}

/* Command $C: vertical, horizontal, one-screen page 0, one-screen page 1. */
static void map_mirroring(struct nesturbator *nes)
{
    static const uint8_t ciram_page[4][4] = {
        {0u, 1u, 0u, 1u}, {0u, 0u, 1u, 1u}, {0u, 0u, 0u, 0u}, {1u, 1u, 1u, 1u}};
    memcpy(nes->map.nt, ciram_page[nes->mapper.reg.fme7.mirror], sizeof nes->map.nt);
}

static void fme7_rebuild(struct nesturbator *nes)
{
    map_low_window(nes);
    for (unsigned window = 0u; window < 3u; ++window)
        map_prg_window(nes, 16u + window * 8u, nes->mapper.reg.fme7.prg[window]);
    /* $E000-$FFFF is fixed to the last 8 KiB bank. */
    map_prg_window(nes, 40u, (uint32_t)(nes->cart.prg_size / 8192u) - 1u);
    for (unsigned page = 0u; page < 8u; ++page)
        nes->map.chr_r[page] = nesturbator__map_chr(nes, nes->mapper.reg.fme7.chr[page]);
    map_mirroring(nes);
}

/* $8000-$9FFF selects a command and $A000-$BFFF writes its parameter. */
static void fme7_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                           uint64_t cpu_cycle)
{
    struct nesturbator__mapper *mapper = &nes->mapper;
    const uint16_t port = addr & 0xe000u;
    (void)cpu_cycle;
    if (port == 0x8000u) {
        mapper->reg.fme7.command = value & 0x0fu;
        return;
    }
    if (port != 0xa000u)
        return;
    const unsigned command = mapper->reg.fme7.command;
    if (command < 8u) {
        mapper->reg.fme7.chr[command] = value;
        nes->map.chr_r[command] = nesturbator__map_chr(nes, value);
    } else if (command == 8u) {
        mapper->reg.fme7.prg_low = value;
        map_low_window(nes);
    } else if (command < 12u) {
        mapper->reg.fme7.prg[command - 9u] = value & 0x3fu;
        map_prg_window(nes, 16u + (command - 9u) * 8u, value & 0x3fu);
    } else if (command == 12u) {
        mapper->reg.fme7.mirror = value & 3u;
        map_mirroring(nes);
    } else if (command == 13u) {
        /* Every write here acknowledges the IRQ, whatever it enables. One in the
           cycle that wraps also wins: the counter has already stepped. */
        mapper->reg.fme7.irq_control = value & (FME7_IRQ_OUTPUT | FME7_IRQ_COUNT);
        mapper->irq = 0u;
        nesturbator__irq_update(nes);
    } else if (command == 14u) {
        mapper->reg.fme7.irq_counter = (uint16_t)((mapper->reg.fme7.irq_counter & 0xff00u) | value);
    } else {
        mapper->reg.fme7.irq_counter =
            (uint16_t)((mapper->reg.fme7.irq_counter & 0x00ffu) | ((uint32_t)value << 8));
    }
}

/* While counting is on the 16-bit counter steps down once per CPU cycle, and the
   step from $0000 to $FFFF raises the IRQ if its output is on. */
static void fme7_cpu_clock(struct nesturbator *nes, uint64_t cpu_cycle)
{
    struct nesturbator__mapper *mapper = &nes->mapper;
    (void)cpu_cycle;
    if ((mapper->reg.fme7.irq_control & FME7_IRQ_COUNT) == 0u)
        return;
    mapper->reg.fme7.irq_counter--;
    if (mapper->reg.fme7.irq_counter == UINT16_MAX &&
        (mapper->reg.fme7.irq_control & FME7_IRQ_OUTPUT) != 0u) {
        mapper->irq = 1u;
        nesturbator__irq_update(nes);
    }
}

static void fme7_state(struct nesturbator__mapper *mapper, struct nesturbator__sio *io)
{
    nesturbator__sio_u8(io, &mapper->reg.fme7.command, 15u);
    nesturbator__sio_u8(io, &mapper->reg.fme7.prg_low, UINT8_MAX);
    for (unsigned i = 0u; i < 3u; ++i)
        nesturbator__sio_u8(io, &mapper->reg.fme7.prg[i], 63u);
    for (unsigned i = 0u; i < 8u; ++i)
        nesturbator__sio_u8(io, &mapper->reg.fme7.chr[i], UINT8_MAX);
    nesturbator__sio_u8(io, &mapper->reg.fme7.mirror, 3u);
    const uint8_t control =
        nesturbator__sio_u8(io, &mapper->reg.fme7.irq_control, FME7_IRQ_OUTPUT | FME7_IRQ_COUNT);
    nesturbator__sio_check(io, (control & 0x7eu) == 0u);
    /* The IRQ is up only while counting with its output on. */
    nesturbator__sio_check(io, io->irq == 0u || control == (FME7_IRQ_OUTPUT | FME7_IRQ_COUNT));
    nesturbator__sio_u16(io, &mapper->reg.fme7.irq_counter, UINT16_MAX);
}

void nesturbator__mapper_fme7_ops(struct nesturbator__mapper_ops *out)
{
    out->init = fme7_init;
    out->rebuild = fme7_rebuild;
    out->cpu_write = fme7_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = fme7_state;
    out->cpu_clock = fme7_cpu_clock;
}
