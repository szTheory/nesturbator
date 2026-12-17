/* FC-GMK uses the Sunsoft 5B and has PRG and CHR ROM only. The command
   decoder follows NESdev Wiki "Sunsoft FME-7", revision 24262. */
#include <string.h>

#include "internal.h"
#include "state.h"

#define FC_GMK_IRQ_OUTPUT 0x01u
#define FC_GMK_IRQ_CLOCK 0x80u

static const uint8_t psg_masks[14] = {0xffu, 0x0fu, 0xffu, 0x0fu, 0xffu, 0x0fu, 0x1fu,
                                      0x3fu, 0x1fu, 0x1fu, 0x1fu, 0xffu, 0xffu, 0x0fu};

static void fc_gmk_init(struct nesturbator *nes)
{
    nes->map.watch = NESTURBATOR_WATCH_CPU_WRITE | NESTURBATOR_WATCH_CPU_CLOCK;
}

static void map_prg_window(struct nesturbator *nes, unsigned first_page, uint8_t bank)
{
    for (unsigned page = 0u; page < 8u; ++page) {
        nes->map.cpu_r[first_page + page] = nesturbator__map_prg(nes, bank * 8u + page);
    }
}

static void map_low_window(struct nesturbator *nes)
{
    const uint8_t control = nes->mapper.reg.fc_gmk.prg_low;
    if ((control & 0x40u) == 0u)
        map_prg_window(nes, 8u, control & 0x1fu);
    else {
        for (unsigned page = 8u; page < 16u; ++page)
            nes->map.cpu_r[page] = NULL;
    }
}

static void map_mirroring(struct nesturbator *nes)
{
    static const uint8_t ciram_page[4][4] = {
        {0u, 1u, 0u, 1u}, {0u, 0u, 1u, 1u}, {0u, 0u, 0u, 0u}, {1u, 1u, 1u, 1u}};
    memcpy(nes->map.nt, ciram_page[nes->mapper.reg.fc_gmk.mirror], sizeof nes->map.nt);
}

static void fc_gmk_rebuild(struct nesturbator *nes)
{
    const struct nesturbator__mapper *mapper = &nes->mapper;
    map_low_window(nes);
    for (unsigned window = 0u; window < 3u; ++window)
        map_prg_window(nes, 16u + window * 8u, mapper->reg.fc_gmk.prg[window]);
    map_prg_window(nes, 40u, 31u);
    for (unsigned page = 0u; page < 8u; ++page)
        nes->map.chr_r[page] = nesturbator__map_chr(nes, mapper->reg.fc_gmk.chr[page]);
    map_mirroring(nes);
}

/* NESdev Wiki "Sunsoft 5B audio", revision 24170. High select bits
   inhibit writes. The two unused I/O ports have no register storage. */
static void psg_write(struct nesturbator *nes, uint8_t value)
{
    struct nesturbator__psg_5b *psg = &nes->mapper.reg.fc_gmk.psg;
    if (psg->select >= sizeof psg->regs)
        return;
    const uint8_t reg = psg->select;
    psg->regs[reg] = value & psg_masks[reg];
    if (reg == 13u) {
        psg->envelope_subcycle = 0u;
        psg->envelope_count = 0u;
        psg->envelope_up = (uint8_t)((value >> 2) & 1u);
        psg->envelope_level = psg->envelope_up != 0u ? 0u : 31u;
        psg->envelope_hold = 0u;
    }
    nes->apu.mixed_level_valid = 0u;
}

static void fc_gmk_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                             uint64_t cpu_cycle)
{
    struct nesturbator__mapper *mapper = &nes->mapper;
    const uint16_t port = addr & 0xe000u;
    (void)cpu_cycle;
    if (port == 0x8000u) {
        mapper->reg.fc_gmk.command = value & 0x0fu;
    } else if (port == 0xa000u) {
        const unsigned command = mapper->reg.fc_gmk.command;
        if (command < 8u) {
            mapper->reg.fc_gmk.chr[command] = value & 0x7fu;
            nes->map.chr_r[command] = nesturbator__map_chr(nes, value & 0x7fu);
        } else if (command == 8u) {
            mapper->reg.fc_gmk.prg_low = value & 0x5fu;
            map_low_window(nes);
        } else if (command < 12u) {
            mapper->reg.fc_gmk.prg[command - 9u] = value & 0x1fu;
            map_prg_window(nes, 16u + (command - 9u) * 8u, value & 0x1fu);
        } else if (command == 12u) {
            mapper->reg.fc_gmk.mirror = value & 3u;
            map_mirroring(nes);
        } else if (command == 13u) {
            mapper->reg.fc_gmk.irq_control = value & (FC_GMK_IRQ_OUTPUT | FC_GMK_IRQ_CLOCK);
            /* On the FME-7, every command D write acknowledges. Under the
               FC-GMK close-edge model the write also wins over a tied wrap. */
            mapper->irq = 0u;
            nesturbator__irq_update(nes);
        } else if (command == 14u) {
            mapper->reg.fc_gmk.irq_counter =
                (uint16_t)((mapper->reg.fc_gmk.irq_counter & 0xff00u) | value);
        } else {
            mapper->reg.fc_gmk.irq_counter =
                (uint16_t)((mapper->reg.fc_gmk.irq_counter & 0x00ffu) | ((uint32_t)value << 8));
        }
    } else if (port == 0xc000u) {
        mapper->reg.fc_gmk.psg.select = value;
    } else if (port == 0xe000u) {
        psg_write(nes, value);
    }
}

static void psg_envelope_step(struct nesturbator__psg_5b *psg)
{
    const uint8_t shape = psg->regs[13];
    const uint8_t terminal = psg->envelope_up != 0u ? 31u : 0u;
    if (psg->envelope_level != terminal) {
        if (psg->envelope_up != 0u)
            psg->envelope_level++;
        else
            psg->envelope_level--;
    } else if ((shape & 8u) == 0u) {
        /* Both one-shots settle at the floor (YM2149 data sheet, Table 4). */
        psg->envelope_level = 0u;
        psg->envelope_hold = 1u;
    } else if ((shape & 1u) != 0u) {
        if ((shape & 2u) != 0u)
            psg->envelope_level ^= 31u;
        psg->envelope_hold = 1u;
    } else if ((shape & 2u) != 0u) {
        psg->envelope_up ^= 1u;
    } else {
        psg->envelope_level ^= 31u;
    }
}

static void psg_clock(struct nesturbator *nes, uint64_t cpu_cycle)
{
    struct nesturbator__psg_5b *psg = &nes->mapper.reg.fc_gmk.psg;
    /* Each elapsed divider phase survives period changes. The first
       comparison under a shorter period takes place at its next tick. */
    if ((cpu_cycle & 15u) == 15u) {
        for (unsigned channel = 0u; channel < 3u; ++channel) {
            uint16_t period =
                (uint16_t)(psg->regs[channel * 2u] | ((uint16_t)psg->regs[channel * 2u + 1u] << 8));
            if (++psg->tone_count[channel] >= period) {
                psg->tone_count[channel] = 0u;
                psg->tone_outputs ^= (uint8_t)(1u << channel);
                nes->apu.mixed_level_valid = 0u;
            }
        }
    }
    if ((cpu_cycle & 31u) == 31u && ++psg->noise_count >= psg->regs[6]) {
        const uint32_t bits = psg->noise_lfsr;
        psg->noise_count = 0u;
        psg->noise_lfsr = ((bits << 1) & 0x1ffffu) | (((bits >> 16) ^ (bits >> 13)) & 1u);
        nes->apu.mixed_level_valid = 0u;
    }
    if (++psg->envelope_subcycle == 16u) {
        const uint16_t period = (uint16_t)(psg->regs[11] | ((uint16_t)psg->regs[12] << 8));
        psg->envelope_subcycle = 0u;
        if (psg->envelope_hold == 0u && ++psg->envelope_count >= period) {
            psg->envelope_count = 0u;
            psg_envelope_step(psg);
            nes->apu.mixed_level_valid = 0u;
        }
    }
}

uint32_t nesturbator__mapper_fc_gmk_audio_level(const struct nesturbator *nes)
{
    /* Integer relative DAC steps from the measured moderate-level anchor.
       Code 25 represents volume 12, scaled to 4216 native mixer units. */
    static const uint16_t levels[32] = {0u,   0u,    19u,   23u,   27u,   32u,   38u,   46u,
                                        54u,  65u,   77u,   91u,   108u,  129u,  153u,  182u,
                                        216u, 257u,  306u,  363u,  432u,  513u,  610u,  725u,
                                        862u, 1024u, 1217u, 1446u, 1719u, 2043u, 2428u, 2886u};
    const struct nesturbator__psg_5b *psg = &nes->mapper.reg.fc_gmk.psg;
    const uint8_t mixer = psg->regs[7];
    const uint8_t tone_mask = (uint8_t)(mixer | psg->tone_outputs);
    const uint8_t noise_mask = (psg->noise_lfsr & 1u) != 0u ? 7u : (uint8_t)(mixer >> 3);
    const uint8_t audible = tone_mask & noise_mask;
    uint32_t sum = 0u;
    for (unsigned channel = 0u; channel < 3u; ++channel) {
        if ((audible & (1u << channel)) != 0u) {
            const uint8_t volume = psg->regs[8u + channel];
            const unsigned level = (volume & 16u) != 0u ? psg->envelope_level : 2u * volume + 1u;
            sum += levels[level];
        }
    }
    return (sum * 4216u + 512u) >> 10;
}

static void fc_gmk_cpu_clock(struct nesturbator *nes, uint64_t cpu_cycle)
{
    struct nesturbator__mapper *mapper = &nes->mapper;
    psg_clock(nes, cpu_cycle);
    if ((mapper->reg.fc_gmk.irq_control & FC_GMK_IRQ_CLOCK) == 0u)
        return;
    mapper->reg.fc_gmk.irq_counter--;
    if (mapper->reg.fc_gmk.irq_counter == UINT16_MAX &&
        (mapper->reg.fc_gmk.irq_control & FC_GMK_IRQ_OUTPUT) != 0u) {
        mapper->irq = 1u;
        nesturbator__irq_update(nes);
    }
}

static void fc_gmk_state(struct nesturbator__mapper *mapper, struct nesturbator__sio *io)
{
    struct nesturbator__psg_5b *psg = &mapper->reg.fc_gmk.psg;
    nesturbator__sio_u8(io, &mapper->reg.fc_gmk.command, 15u);
    const uint8_t prg_low = nesturbator__sio_u8(io, &mapper->reg.fc_gmk.prg_low, 0x5fu);
    nesturbator__sio_check(io, (prg_low & 0x20u) == 0u);
    for (unsigned i = 0u; i < 3u; ++i)
        nesturbator__sio_u8(io, &mapper->reg.fc_gmk.prg[i], 31u);
    for (unsigned i = 0u; i < 8u; ++i)
        nesturbator__sio_u8(io, &mapper->reg.fc_gmk.chr[i], 127u);
    nesturbator__sio_u8(io, &mapper->reg.fc_gmk.mirror, 3u);
    nesturbator__sio_u16(io, &mapper->reg.fc_gmk.irq_counter, UINT16_MAX);
    const uint8_t control = nesturbator__sio_u8(io, &mapper->reg.fc_gmk.irq_control,
                                                FC_GMK_IRQ_OUTPUT | FC_GMK_IRQ_CLOCK);
    nesturbator__sio_check(io, (control & 0x7eu) == 0u);
    /* The board raises its IRQ only with both the counter-enable and output bits set, and any
       command D write acknowledges it (NESdev wiki, Sunsoft FME-7, IRQ). */
    nesturbator__sio_check(io, io->irq == 0u || control == (FC_GMK_IRQ_OUTPUT | FC_GMK_IRQ_CLOCK));
    nesturbator__sio_u8(io, &psg->select, UINT8_MAX);
    for (unsigned i = 0u; i < sizeof psg_masks; ++i)
        nesturbator__sio_u8(io, &psg->regs[i], psg_masks[i]);
    /* A period write can leave elapsed phase above the shortened period. */
    for (unsigned i = 0u; i < 3u; ++i)
        nesturbator__sio_u16(io, &psg->tone_count[i], 4094u);
    nesturbator__sio_u8(io, &psg->tone_outputs, 7u);
    nesturbator__sio_u8(io, &psg->noise_count, 30u);
    const uint32_t lfsr = nesturbator__sio_u32(io, &psg->noise_lfsr, 0x1ffffu);
    nesturbator__sio_check(io, lfsr != 0u);
    nesturbator__sio_u8(io, &psg->envelope_subcycle, 15u);
    nesturbator__sio_u16(io, &psg->envelope_count, 65534u);
    nesturbator__sio_u8(io, &psg->envelope_level, 31u);
    nesturbator__sio_u8(io, &psg->envelope_up, 1u);
    nesturbator__sio_u8(io, &psg->envelope_hold, 1u);
}

void nesturbator__mapper_fc_gmk_ops(struct nesturbator__mapper_ops *out)
{
    out->init = fc_gmk_init;
    out->rebuild = fc_gmk_rebuild;
    out->cpu_write = fc_gmk_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = fc_gmk_state;
    out->cpu_clock = fc_gmk_cpu_clock;
}
