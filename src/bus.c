/* The CPU's bus: time, address decode and the open-bus latch (D-12).

   Each call is one CPU cycle. NTSC uses 9+15 ticks; PAL uses 13+19 ticks,
   with data moving while M2 is high (NES-HARDWARE-CPU-APU, section 2, part 1).
   The call catches the PPU up at M2's rise before sampling PPUSTATUS.7, then
   advances through M2's high interval. At an equal PPU/CPU timestamp,
   the selected global model order is bus side effect, detector sample, then
   PPU transition. A $2006 write is the one write that applies its register
   side effect at M2's rise instead of after the cycle: the PPU catches up to
   the address dot, v takes t, and the read dot that follows rebuilds its high
   bits from the new v while ALE keeps the latched low byte, producing the
   hybrid address the console shows. When the write's own cycle ends exactly
   on a tile boundary, the side effect is instead deferred to after the next
   tile's address dot, so that address dot still latches the old v. [NESdev
   Wiki, PPU scrolling; AccuracyCoin TEST_HybridAddresses] This is
   a deterministic model policy; finite-margin circuit cases support the
   phase endpoints, but do not establish physical setup/hold or paired-chip
   propagation at a tie. AccuracyCoin describes the split PPUSTATUS samples
   (TEST_2002FlagTiming, pinned at 6bee919); Visual2A03 measures internal phi2
   separately from widened M2 (Phase 20 oracle research). */
#include "internal.h"

static void ppu_catch_up(struct nesturbator *nes)
{
    nesturbator__ppu_run_until(nes, nes->ticks);
}

static void ppu_catch_up_before_close(struct nesturbator *nes)
{
    /* cycle() has advanced a complete regional CPU cycle before this call. */
    nesturbator__ppu_run_until(nes, nes->ticks - 1u);
}

/* Both interrupt inputs are sampled at internal phi2 close: NMI retains a
   recognized edge, while IRQ retains the level. Ordinary instruction polls read this
   captured history at phi2 opening; staged entry samples capture lines but
   do not create another instruction poll [HWC.02, HWC.17, Phase 21 D-08]. */
static void sample_interrupt_lines(struct nesturbator *nes)
{
    uint8_t nmi_line = nesturbator__ppu_nmi_line(nes);
    if (nmi_line != nes->cpu.nmi_prev) {
        if (nmi_line != 0u && nes->cpu.nmi_pending != NESTURBATOR_NMI_RECOGNIZED) {
            /* The vector-command pipe inhibits stage1 recognition after the C4
               choice. A newly sampled input there is only a candidate: it must
               stay asserted through the next T1, unlike an already recognized
               edge. Visual6502 Interrupt Hijacking, node1368; annex section three,
               arrival and hold expectations. */
            nes->cpu.nmi_pending =
                nes->cpu.entry_origin != NESTURBATOR_ENTRY_NONE && nes->cpu.entry_next_action >= 5u
                    ? NESTURBATOR_NMI_INHIBITED
                    : NESTURBATOR_NMI_RECOGNIZED;
        } else if (nmi_line == 0u && nes->cpu.nmi_pending == NESTURBATOR_NMI_INHIBITED) {
            nes->cpu.nmi_pending = NESTURBATOR_NMI_NONE;
        }
        nes->cpu.nmi_prev = nmi_line;
    }
    nes->cpu.irq_captured = nes->cpu.irq_line;
}

static uint8_t is_ppu_status_address(uint16_t addr)
{
    return (uint8_t)(addr >= 0x2000u && addr < 0x4000u && (addr & 7u) == 2u);
}

/* Time for one CPU cycle, bringing the PPU up to just before close. Only a
   status read needs the earlier M2-rise catch-up. Return its composed status
   byte; callers apply bus side effects and capture before a tied PPU
   transition. A write completes FC-GMK audio after its bus effects.
   A non-NULL ppu_2006_write is a $2006 write's own cycle: the PPU
   catches up to M2's rise and the register side effect applies there, after
   the address dot and before the read dot (BUS-03). The tile-boundary
   alignment passes NULL here; bus_write applies that side effect after the
   next address dot instead. */
static inline uint8_t cycle(struct nesturbator *nes, uint8_t status_read, uint8_t write_cycle,
                            uint8_t dmc_sample_ready, const uint8_t *ppu_2006_write)
{
    uint8_t vblank = 0u;
    uint8_t status_value = 0u;
    const uint8_t pal = nes->cart.region;
    /* PAL adds four half-master ticks to each M2 interval. */
    const uint32_t m2_delta = nes->cart.m2_delta;
    if (nes->cpu.nmi_pending == NESTURBATOR_NMI_INHIBITED &&
        nes->cpu.entry_origin == NESTURBATOR_ENTRY_NONE) {
        /* First handler T1: qualify before its C1 branch poll. Only this
           unrecognized candidate consults the held input; ordinary captured
           edges keep Phase20's sticky history and close/open timing. */
        nes->cpu.nmi_pending = nesturbator__ppu_nmi_line(nes) != 0u ? NESTURBATOR_NMI_RECOGNIZED
                                                                    : NESTURBATOR_NMI_NONE;
    }
    nes->ticks += 9u + m2_delta;
    if (status_read != 0u) {
        ppu_catch_up(nes);
        vblank = (uint8_t)(nes->ppu.status & 0x80u);
        uint8_t suppress_vblank = (uint8_t)(nes->ppu.scanline == 241u && nes->ppu.dot == 0u);
        nesturbator__ppu_status_read_begin(nes, suppress_vblank);
    }
    /* CPU cycles alternate the APU's get and put slots. Keep this phase at
       the bus seam so register races and DMA alignment use the same cycle
       state as reads and writes. [HWC.01, HWC.09] */
    nes->bus.apu_get_put_phase ^= 1u;
    /* The controller shift register is loaded while the $4016 strobe is high
       on the cycle that resolves to the pinned PUT strobe. The post-toggle
       phase names the write's own cycle, and the pinned AccuracyCoin row's
       one-cycle PUT strobe is value 1 after that toggle. A normal game holds
       the strobe high for several cycles, so a later value-1 cycle loads it
       even if the high write itself resolved to value 0. A one-cycle high
       pulse that resolves to value 0 (the AccuracyCoin `DEC $4016` case) has
       no value-1 cycle while high and does not load. The high write's own
       cycle sees the new strobe level because nesturbator__bus_write applies
       it before calling cycle(). */
    if (nes->bus.controller_strobe != 0u && nes->bus.apu_get_put_phase == 1u) {
        nes->bus.controller_latch[0] = nes->bus.input_buttons[0];
        nes->bus.controller_latch[1] = nes->bus.input_buttons[1];
        nes->bus.controller_shift[0] = nes->bus.controller_latch[0];
        nes->bus.controller_shift[1] = nes->bus.controller_latch[1];
    }
    nesturbator__apu_clock(nes, dmc_sample_ready);
    /* M2 rises at +9 NTSC or +13 PAL ticks, while the circuit oracle places
       internal phi2 three ticks later. The CPU polls the request captured by
       the preceding close here; the physical PPU line itself is sampled at
       phi2 close. */
    /* Only PPUSTATUS observes M2 rise. Other accesses and this history-only
       poll can defer PPU work until the pre-close catch-up. APU and mapper
       IRQ sources combine before the close-edge sample. */
    /* IRQ must use the preceding close sample too: a tied PPU A12 transition
       after that detector sample cannot feed this poll. [HWC.02, HWC.17] */
    if (nes->cpu.entry_origin == NESTURBATOR_ENTRY_NONE) {
        nes->cpu.poll_latch = nes->cpu.irq_captured;
        nes->cpu.nmi_polled = (uint8_t)(nes->cpu.nmi_pending == NESTURBATOR_NMI_RECOGNIZED);
    }
    if (ppu_2006_write != NULL) {
        /* M2 has risen. Decide whether the dot the catch-up is about to
           process is a background nametable read dot. At this point ppu.dot
           still names the previous dot, so (ppu.dot & 7) == 1 means the next
           processed dot is a read dot. A read dot must see the new v: apply
           v = t before the catch-up so it mixes the new high bits with the
           ALE low byte. Otherwise the address dot runs first and the side
           effect follows it, before the read dot. The shipped order applied
           this after the whole catch-up, so a campaign-aligned read dot saw
           the old v. [NESdev Wiki, PPU scrolling; AccuracyCoin
           TEST_HybridAddresses] */
        uint8_t nt_read_at_m2 =
            (uint8_t)((nes->ppu.mask & 0x18u) != 0u &&
                      (nes->ppu.scanline < 240u ||
                       nes->ppu.scanline == (pal != 0u ? 311u : 261u)) &&
                      (nes->ppu.dot & 7u) == 1u &&
                      (nes->ppu.dot <= 256u || (nes->ppu.dot >= 321u && nes->ppu.dot <= 336u)));
        if (nt_read_at_m2 != 0u) {
            nesturbator__ppu_register_write(nes, 0x2006u, *ppu_2006_write);
            ppu_catch_up(nes);
        } else {
            ppu_catch_up(nes);
            nesturbator__ppu_register_write(nes, 0x2006u, *ppu_2006_write);
        }
    }
    /* No timed helper runs between the history-only opening poll and close.
       Advance the remaining 3 + 12 ticks together rather than materializing
       an otherwise unobservable intermediate timestamp on every cycle. */
    nes->ticks += 15u + m2_delta;
    ppu_catch_up_before_close(nes);
    if ((nes->map.watch & NESTURBATOR_WATCH_CPU_CLOCK) != 0u) {
        nes->map.ops.cpu_clock(nes, nes->cpu_cycle);
        /* Reads cannot change the mixed level at close. Commit now, even when
           a held read enters another cycle without sampling interrupt lines. */
        if (write_cycle == 0u && nes->mapper.board == NESTURBATOR_BOARD_FC_GMK)
            nesturbator__apu_finish_fc_gmk_clock(nes, nes->cpu_cycle);
    }
    if (status_read != 0u)
        status_value = nesturbator__ppu_status_read_finish(nes, vblank);
    /* Count the cycle that just ran. A mapper write stamp is this count minus
       one: the zero-based index of the write's own cycle (D-14). */
    nes->cpu_cycle++;
    return status_value;
}

/* A controller serial-port read: D0 is the serial bit and D5-D7 retain the
   external open bus. The usual D6 high comes from the preceding address byte,
   not the controller. AccuracyCoin 6bee919 TEST_ImpliedDummyRead uses
   stack-driven $20/$00 operands. */
static inline uint8_t controller_read(struct nesturbator *nes, uint16_t addr)
{
    uint8_t port = (uint8_t)(addr - 0x4016u);
    uint8_t bit;
    if (nes->bus.controller_strobe != 0u) {
        bit = (uint8_t)(nes->bus.input_buttons[port] & 1u);
    } else {
        bit = (uint8_t)(nes->bus.controller_shift[port] & 1u);
        nes->bus.controller_shift[port] = (uint8_t)((nes->bus.controller_shift[port] >> 1) | 0x80u);
    }
    return (uint8_t)((nes->bus.open_bus & 0xe0u) | bit);
}

/* The page-table read plus the board's side-effecting read hook. A board that
   sets NESTURBATOR_WATCH_CPU_READ hears $2002 and $4020-$FFFF, the addresses
   the MMC5 decodes; its handler may change the byte (the multiplier product,
   the $5204 acknowledge). The cheat table applies last, as it always has. */
static inline uint8_t cpu_read_value(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    if ((nes->map.watch & NESTURBATOR_WATCH_CPU_READ) != 0u && (addr == 0x2002u || addr >= 0x4020u))
        value = nes->map.ops.cpu_read(nes, addr, value);
    return nesturbator__cheat_read(nes, addr, value);
}

/* A CPU read cycle: RAM mirrors, the controller ports, $4015, the PPU
   registers and the mapper decode. Every read drives the returned value onto
   both the external open-bus latch and the internal data-bus latch, except
   $4015: it returns the APU status with bit 5 taken from the internal latch
   and updates only that latch, leaving the external bus unchanged. [HWC.01;
   NESdev Wiki Open bus behavior] */
static inline uint8_t bus_read_cpu(struct nesturbator *nes, uint16_t addr, uint8_t status_value)
{
    if (addr >= 0x4020u) {
        nes->bus.open_bus = cpu_read_value(nes, addr, nesturbator__map_cpu_read(nes, addr));
    } else if (addr == 0x4016u || addr == 0x4017u) {
        nes->bus.open_bus = controller_read(nes, addr);
    } else if (addr == 0x4015u) {
        uint8_t value = (uint8_t)((nesturbator__apu_status_read(nes) & 0xdfu) |
                                  (nes->bus.internal_bus & 0x20u));
        nes->bus.internal_bus = value;
        return value;
    } else if (addr < 0x2000u) {
        nes->bus.open_bus = nes->bus.ram[addr & 0x7FFu];
    } else if (addr < 0x4000u) {
        uint16_t reg = (uint16_t)(0x2000u | (addr & 7u));
        nes->bus.open_bus = reg == 0x2002u ? cpu_read_value(nes, addr, status_value)
                                           : nesturbator__ppu_register_read(nes, reg);
    }
    nes->bus.internal_bus = nes->bus.open_bus;
    return nes->bus.open_bus;
}

/* A DMA source read: the same memory decode as a CPU read, driving both the
   external open-bus latch and the internal data-bus latch, but without any
   APU register side effect. APU register activation depends on the parked CPU
   address and is applied separately by dma_register_activation, so
   $4000-$401F falls through here as open bus. Driving the internal latch too
   is what lets a later $4015 activation take its bit 5 from the fetched byte. */
static inline uint8_t bus_read_dma_source(struct nesturbator *nes, uint16_t addr,
                                          uint8_t status_value)
{
    if (addr >= 0x4020u) {
        nes->bus.open_bus = cpu_read_value(nes, addr, nesturbator__map_cpu_read(nes, addr));
    } else if (addr < 0x2000u) {
        nes->bus.open_bus = nes->bus.ram[addr & 0x7FFu];
    } else if (addr < 0x4000u) {
        uint16_t reg = (uint16_t)(0x2000u | (addr & 7u));
        nes->bus.open_bus = reg == 0x2002u ? cpu_read_value(nes, addr, status_value)
                                           : nesturbator__ppu_register_read(nes, reg);
    }
    nes->bus.internal_bus = nes->bus.open_bus;
    return nes->bus.open_bus;
}

/* Applies a DMA memory get's APU register activation and returns the byte the
   transfer drives. The register select takes address bits 4-0 from the DMA
   source address and bits 15-5 from the parked CPU address, so a fetch ending
   $15-$17 hits $4015-$4017 only while the CPU is parked in $4000-$401F.
   $4015 returns the APU status on the internal latch and leaves the external
   bus at the fetched byte; $4016/$4017 clock one controller and merge the
   fetched byte's D5-D7. Any other fetch drives the fetched byte unchanged.
   [HWC.01 rev 23450, "DMC DMA Bus Conflicts"; HWC.08; HWC.19] */
static uint8_t dma_register_activation(struct nesturbator *nes, uint16_t parked_addr,
                                       uint16_t source_addr, uint8_t fetched)
{
    uint16_t internal = (uint16_t)((parked_addr & 0xFFE0u) | (source_addr & 0x001Fu));
    nes->bus.open_bus = fetched;
    if (internal == 0x4015u) {
        uint8_t value = (uint8_t)((nesturbator__apu_status_read(nes) & 0xdfu) |
                                  (nes->bus.internal_bus & 0x20u));
        nes->bus.internal_bus = value;
        nes->bus.open_bus = fetched;
        return value;
    }
    if (internal == 0x4016u || internal == 0x4017u) {
        uint8_t reg = controller_read(nes, internal);
        nes->bus.open_bus = (uint8_t)((reg & 0x1fu) | (fetched & 0xe0u));
        return reg;
    }
    return fetched;
}

static uint8_t dmc_dma(struct nesturbator *nes, uint16_t parked_read, uint8_t *sample)
{
    struct nesturbator__dmc *dmc = &nes->apu.dmc;
    if (dmc->dma_pending == 0u || dmc->enable_delay != 0u ||
        nes->bus.apu_get_put_phase != dmc->dma_halt_phase || nes->cart.prg == NULL)
        return 0u;

    /* RDY halts the CPU only on reads. The first halted cycle repeats the
       parked CPU access, including controller and PPU register side effects. */
    uint8_t status_read = is_ppu_status_address(parked_read);
    (void)bus_read_cpu(nes, parked_read, *sample);
    sample_interrupt_lines(nes);
    ppu_catch_up(nes);
    *sample = cycle(nes, status_read, 0u, 1u, NULL); /* DMC dummy read cycle. [HWC.01, HWC.09] */
    (void)bus_read_cpu(nes, parked_read, *sample);
    sample_interrupt_lines(nes);
    ppu_catch_up(nes);
    if (nes->bus.apu_get_put_phase != 0u) {
        *sample =
            cycle(nes, status_read, 0u, 1u, NULL); /* Alignment read on PUT. [HWC.01, HWC.09] */
        (void)bus_read_cpu(nes, parked_read, *sample);
        sample_interrupt_lines(nes);
        ppu_catch_up(nes);
    }
    (void)cycle(nes, 0u, 0u, 1u, NULL); /* DMC memory get. [HWC.01, HWC.09] */
    uint8_t fetched =
        cpu_read_value(nes, dmc->address, nesturbator__map_cpu_read(nes, dmc->address));
    dmc->sample_buffer = fetched;
    /* The fetched byte and any register activation live in the shared DMA
       helper: a fetch ending $15-$17 hits $4015-$4017 while the CPU is
       parked in $4000-$401F. The DMC keeps the fetched sample byte itself.
       [HWC.01 rev 23450; HWC.08; HWC.19] */
    (void)dma_register_activation(nes, parked_read, dmc->address, fetched);
    sample_interrupt_lines(nes);
    ppu_catch_up(nes);
    dmc->buffer_empty = 0u;
    dmc->dma_pending = 0u;
    dmc->address = dmc->address == 0xffffu ? 0x8000u : (uint16_t)(dmc->address + 1u);
    /* An already armed request still finishes after a disable: it fills the
       sample buffer without advancing the stopped reader. A zero remaining
       count is not proof that no request was outstanding. */
    if (dmc->remaining == 0u)
        return 1u;
    dmc->remaining--;
    if (dmc->remaining == 0u) {
        if ((dmc->reg[0] & 0x40u) != 0u) {
            dmc->address = (uint16_t)(0xc000u | ((uint32_t)dmc->reg[2] << 6));
            dmc->remaining = (uint16_t)(((uint32_t)dmc->reg[3] << 4) | 1u);
        } else {
            /* A non-looping last byte leaves the same one-shot aborted halt
               an explicit stop does. [HWC.01 rev 23450, Bugs; HWC.19] */
            nesturbator__dmc_stop_window(nes);
            if ((dmc->reg[0] & 0x80u) != 0u) {
                dmc->irq = 1u;
                nesturbator__irq_update(nes);
            }
        }
    }
    return 1u;
}

static uint8_t bus_read_cycle(struct nesturbator *nes, uint16_t addr, uint8_t dmc_sample_ready,
                              uint8_t sync_read)
{
    uint8_t status_read = is_ppu_status_address(addr);
    uint8_t aborted;
    /* Give the ordinary and split-status timings constant arguments. This
       keeps PPUSTATUS-only temporaries out of every other read's hot path. */
    uint8_t sample;
    /* Only a read that actually stalls may report it to store_sh; a stale flag
       from an earlier read would drop the AND on the next unstable store. */
    nes->cpu.halted_in_read = 0u;
    /* Capture before this cycle's APU clock expires the countdown. A write or
       an OAM cycle expires it without a retry or a sample fetch. */
    aborted = (uint8_t)(nes->apu.dmc.abort_delay == 1u);
    if (status_read != 0u)
        sample = cycle(nes, 1u, 0u, dmc_sample_ready, NULL);
    else
        sample = cycle(nes, 0u, 0u, dmc_sample_ready, NULL);
    if (aborted != 0u) {
        /* One halted read: repeat the parked CPU access, then resume it. No
           sample fetch and no wrong-phase alignment. [HWC.01 rev 23450,
           Bugs; HWC.19] */
        nes->cpu.halted_in_read = 1u;
        (void)bus_read_cpu(nes, addr, sample);
        sample = cycle(nes, status_read, 0u, 1u, NULL);
    }
    /* Reported 2A07 traces support a regular DMC halt only while SYNC is
       asserted. Later held no-op bus addresses and PAL abort behavior
       remain uncertain. https://forums.nesdev.org/viewtopic.php?p=300930 */
    if (nes->apu.dmc.dma_pending != 0u && (sync_read != 0u || nesturbator__is_pal(nes) == 0u) &&
        dmc_dma(nes, addr, &sample) != 0u) {
        /* The CPU repeats its parked read once more when RDY is released.
           This is the resumed bus cycle after the DMC memory get, and is
           distinct from the GET cycle that filled the sample buffer. The
           fresh byte is not yet output-visible on this immediate cycle
           (inferred early-G Loop3 ordering, HWC.19). [HWC.01] */
        nes->cpu.halted_in_read = 1u;
        sample = cycle(nes, status_read, 0u, 0u, NULL);
    }
    uint8_t value = bus_read_cpu(nes, addr, sample);
    sample_interrupt_lines(nes);
    ppu_catch_up(nes);
    return value;
}

/* One OAM-DMA read cycle. This is the ordinary read path without the
   standalone DMC arbiter: the transfer owns the bus and the DMC is stepped
   alongside it in oam_dma. A source read is a memory-only read that drives
   both latches, so a following $4015 activation takes its open-bus bit 5 from
   the fetched byte; the halt repeat is a CPU read and also drives both. */
static uint8_t oam_bus_read(struct nesturbator *nes, uint16_t addr, uint8_t *dmc_sample_ready,
                            uint8_t source_read)
{
    uint8_t status_read = is_ppu_status_address(addr);
    uint8_t sample = cycle(nes, status_read, 0u, *dmc_sample_ready, NULL);
    *dmc_sample_ready = 1u;
    uint8_t value = source_read != 0u ? bus_read_dma_source(nes, addr, sample)
                                      : bus_read_cpu(nes, addr, sample);
    sample_interrupt_lines(nes);
    ppu_catch_up(nes);
    return value;
}

/* One OAM-DMA put cycle: the controller drives the byte it read onto the bus
   and writes it to $2004. [HWC.01] */
static void oam_bus_put(struct nesturbator *nes, uint8_t value, uint8_t *dmc_sample_ready)
{
    (void)cycle(nes, 0u, 0u, *dmc_sample_ready, NULL);
    *dmc_sample_ready = 1u;
    nes->bus.open_bus = value;
    nesturbator__ppu_register_write(nes, 0x2004u, value);
    sample_interrupt_lines(nes);
    ppu_catch_up(nes);
}

/* The DMC's memory get takes the get slot from OAM DMA. [HWC.01] */
static void oam_dmc_get(struct nesturbator *nes, uint8_t *dmc_sample_ready)
{
    struct nesturbator__dmc *dmc = &nes->apu.dmc;
    (void)cycle(nes, 0u, 0u, *dmc_sample_ready, NULL);
    /* A fetched byte is not visible to the immediately following output edge,
       so the next OAM cycle's APU clock gets sample_ready 0. */
    *dmc_sample_ready = 0u;
    dmc->sample_buffer =
        cpu_read_value(nes, dmc->address, nesturbator__map_cpu_read(nes, dmc->address));
    nes->bus.open_bus = dmc->sample_buffer;
    sample_interrupt_lines(nes);
    ppu_catch_up(nes);
    dmc->buffer_empty = 0u;
    dmc->dma_pending = 0u;
    dmc->address = dmc->address == 0xffffu ? 0x8000u : (uint16_t)(dmc->address + 1u);
    if (dmc->remaining == 0u)
        return;
    dmc->remaining--;
    if (dmc->remaining == 0u) {
        if ((dmc->reg[0] & 0x40u) != 0u) {
            dmc->address = (uint16_t)(0xc000u | ((uint32_t)dmc->reg[2] << 6));
            dmc->remaining = (uint16_t)(((uint32_t)dmc->reg[3] << 4) | 1u);
        } else {
            nesturbator__dmc_stop_window(nes);
            if ((dmc->reg[0] & 0x80u) != 0u) {
                dmc->irq = 1u;
                nesturbator__irq_update(nes);
            }
        }
    }
}

/* RDY takes effect after the $4014 write. The transfer begins with one halt
   cycle that repeats the parked CPU read; every later cycle takes the slot
   the global APU GET/PUT phase names: a source read on GET, a destination
   write on PUT. The arbiter keeps no local alternation of its own, so a
   half-cycle offset cannot shift the transfer. [HWC.01]

   A DMC request runs during the transfer instead of waiting for it. Its halt
   and dummy cycles ride OAM's own bus cycles; only the DMC memory get takes
   a GET slot, and OAM spends the following PUT idle, aligning back to a GET.
   Every OAM byte is still read and written once and in order. The arbiter is
   loop-local and is not serialized. [HWC.01 rev 23450, "DMC DMA during OAM
   DMA"; NES-HARDWARE-CPU-APU section 2, part 2] */
static uint8_t oam_dma(struct nesturbator *nes, uint8_t page, uint16_t halted_read,
                       uint8_t sync_read)
{
    struct nesturbator__dmc *dmc = &nes->apu.dmc;
    uint16_t offset = 0u;
    uint8_t byte = 0u;
    uint8_t have_byte = 0u;
    uint8_t oam_halt = 1u;
    uint8_t dmc_stage = 0u; /* 0: idle, 1: dummy next, 2: memory get when aligned */
    /* The resumed CPU read after the transfer must not see a byte the last
       OAM cycle fetched. */
    uint8_t dmc_sample_ready = 1u;

    for (;;) {
        /* cycle() toggles the phase, so the upcoming cycle's phase is the
           complement of the current global APU phase. */
        uint8_t phase = (uint8_t)(nes->bus.apu_get_put_phase ^ 1u);
        uint8_t dmc_get = (uint8_t)(dmc_stage == 2u && phase != 0u);
        uint8_t source = (uint8_t)(oam_halt == 0u && offset < 256u && phase != 0u &&
                                   dmc_get == 0u && have_byte == 0u);
        uint8_t destination = (uint8_t)(oam_halt == 0u && phase == 0u && have_byte != 0u);

        if (dmc_get != 0u) {
            /* The DMC get owns this GET slot; OAM does not read here. The
               fetched byte is not visible to the immediately following
               output edge, so the next OAM cycle's APU clock gets 0. */
            oam_dmc_get(nes, &dmc_sample_ready);
        } else if (source != 0u) {
            uint16_t source_addr = (uint16_t)(((uint16_t)page << 8) | offset);
            uint8_t fetched = oam_bus_read(nes, source_addr, &dmc_sample_ready, 1u);
            /* The parked CPU address selects the APU register, if any; the
               returned byte is what the transfer writes to $2004. */
            byte = dma_register_activation(nes, halted_read, source_addr, fetched);
            have_byte = 1u;
            offset++;
        } else if (destination != 0u) {
            oam_bus_put(nes, byte, &dmc_sample_ready);
            have_byte = 0u;
        } else {
            /* The one-cycle halt and any alignment slot repeat the parked CPU
               read; OAM does not touch its source on the wrong phase. */
            (void)oam_bus_read(nes, halted_read, &dmc_sample_ready, 0u);
        }

        if (dmc_get != 0u) {
            dmc_stage = 0u;
        } else if (dmc_stage == 1u) {
            dmc_stage = 2u;
        } else if (dmc_stage == 0u && dmc->dma_pending != 0u && dmc->enable_delay == 0u &&
                   phase == dmc->dma_halt_phase && nes->cart.prg != NULL &&
                   (sync_read != 0u || nesturbator__is_pal(nes) == 0u)) {
            /* Halt this cycle. The dummy and any alignment ride OAM's own bus
               cycles; only the memory get steals a GET slot. */
            dmc_stage = 1u;
        }
        oam_halt = 0u;

        if (offset == 256u && have_byte == 0u && dmc_stage == 0u)
            break;
    }
    return dmc_sample_ready;
}

static uint8_t bus_read_kind(struct nesturbator *nes, uint16_t addr, uint8_t sync_read)
{
    uint8_t dmc_sample_ready = 1u;
    if (nes->bus.oam_dma_pending != 0u) {
        uint8_t page = nes->bus.oam_dma_page;
        nes->bus.oam_dma_pending = 0u;
        dmc_sample_ready = oam_dma(nes, page, addr, sync_read);
    }
    return bus_read_cycle(nes, addr, dmc_sample_ready, sync_read);
}

uint8_t nesturbator__bus_read(struct nesturbator *nes, uint16_t addr)
{
    return bus_read_kind(nes, addr, 0u);
}

uint8_t nesturbator__bus_read_sync(struct nesturbator *nes, uint16_t addr)
{
    return bus_read_kind(nes, addr, 1u);
}

void nesturbator__bus_write(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    /* A $2006 write applies its register side effect at M2's rise inside
       cycle(), between the address dot and the read dot. Every other write
       keeps the side effect after the cycle. [NESdev Wiki, PPU scrolling] */
    uint16_t ppu_reg = (uint16_t)(0x2000u | (addr & 7u));
    uint8_t split_2006 = (uint8_t)(addr >= 0x2000u && addr < 0x4000u && ppu_reg == 0x2006u);
    /* When the write's own cycle ends exactly on a tile-fetch boundary (its
       start dot is 5 mod 8, so the three dots it runs are 6, 7 and 0), the next
       dot is the next tile's nametable address dot. The second write must then
       take effect after that address dot, not at M2's rise: the address dot
       latches the old v's low byte and the read dot after it rebuilds the high
       bits from the new v, which is the hybrid address the console shows.
       Defer the side effect to after the address dot in that one alignment;
       every other alignment keeps the M2-rise order. [NESdev Wiki, PPU
       scrolling; AccuracyCoin TEST_HybridAddresses] */
    uint8_t pal = (uint8_t)(nes->cart.region == NESTURBATOR_REGION_PAL);
    uint8_t defer_2006 =
        (uint8_t)(split_2006 != 0u && nes->ppu.address_latch == 1u &&
                  (nes->ppu.mask & 0x18u) != 0u &&
                  (nes->ppu.scanline < 240u || nes->ppu.scanline == (pal != 0u ? 311u : 261u)) &&
                  (nes->ppu.dot & 7u) == 5u &&
                  (nes->ppu.dot + 4u <= 256u ||
                   (nes->ppu.dot + 4u >= 321u && nes->ppu.dot + 4u <= 336u)));
    /* Apply the $4016 strobe level before this write's own cycle so the
       controller load in cycle() sees the new level on a PUT cycle, and a
       low write's cycle sees the strobe already cleared. A CPU write drives
       the bit-0-high level while the register holds it. */
    if (addr == 0x4016u)
        nes->bus.controller_strobe = (uint8_t)(value & 1u);
    /* RDY cannot halt a write, so a write whose own cycle is the abort's halt
       clock consumes the countdown through the ordinary APU clock below. A
       write earlier in the window leaves the countdown to expire on the later
       read; only the halt-delaying write suppresses the aborted halt. An
       already armed request still completes. [HWC.01 rev 23450, Bugs] */
    (void)cycle(nes, 0u, 1u, 1u, (split_2006 != 0u && defer_2006 == 0u) ? &value : NULL);
    if (nes->apu.dmc.dma_pending != 0u && nes->apu.dmc.enable_delay == 0u &&
        nes->bus.apu_get_put_phase == nes->apu.dmc.dma_halt_phase) {
        /* RDY cannot halt this write. Its failed attempt retries on the next
           CPU cycle, even when that cycle has the opposite GET/PUT phase.
           NESdev DMA, Cadence and DMC DMA. */
        nes->apu.dmc.dma_halt_phase ^= 1u;
    }
    /* The board hears the write's fully decoded address before the register or
       store side effect applies. Only $2000, $2001 and $4014 are reported: the
       MMC5 does not hear the $2008/$2009 mirrors. */
    if ((nes->map.watch & NESTURBATOR_WATCH_CPU_NOTIFY) != 0u &&
        (addr == 0x2000u || addr == 0x2001u || addr == 0x4014u))
        nes->map.ops.cpu_notify(nes, addr, value);
    nes->bus.open_bus = value;
    /* A CPU write drives the value onto both latches. */
    nes->bus.internal_bus = value;
    if (addr < 0x2000u) {
        nes->bus.ram[addr & 0x7FFu] = value;
    } else if (addr < 0x4000u) {
        /* $2006 already applied at M2's rise; every other PPU register applies
           here, after the cycle. */
        if (split_2006 == 0u)
            nesturbator__ppu_register_write(nes, ppu_reg, value);
    } else if (addr == 0x4014u) {
        nes->bus.oam_dma_page = value;
        nes->bus.oam_dma_pending = 1u;
    } else if (addr == 0x4016u) {
        /* The strobe level and shift-register load are applied in cycle();
           this write has no further side effect. */
    } else if (addr >= 0x4000u && addr <= 0x4017u) {
        nesturbator__apu_write(nes, addr, value);
    } else if (addr >= 0x4020u) {
        uint8_t *page = nes->map.cpu_w[(addr - 0x4000u) >> 10];
        if (page != NULL) {
            page[addr & 0x3ffu] = value;
            /* D-12: count every write that reaches the battery span, changed
               byte or not. The NULL test comes first because a relational
               compare against a null pointer is undefined in C17; every
               non-NULL page here lies inside the cart.bytes allocation. */
            if (nes->cart.save_size != 0u && page >= nes->cart.save &&
                page < nes->cart.save + nes->cart.save_size)
                nes->save_generation++;
        }
        /* The hook follows the store and is not part of it, so a write that
           lands on a NULL page (NROM's ROM) still reaches the board. With bus
           conflicts the ROM drives the bus too, so the board sees the AND of
           both (NESdev "Bus conflict"). */
        if ((nes->map.watch & NESTURBATOR_WATCH_CPU_WRITE) != 0u) {
            uint8_t v = value;
            if ((nes->map.watch & NESTURBATOR_WATCH_BUS_CONFLICT) != 0u)
                v = (uint8_t)(value & nesturbator__map_cpu_read(nes, addr));
            /* cycle() has already counted this write's cycle, so the stamp is
               the zero-based index of that cycle: the first write after load
               carries 0 plus the cycles run before it (D-14, Phase 6 WR-01). */
            nes->map.ops.cpu_write(nes, addr, v, nes->cpu_cycle - 1u);
        }
    }
    if (nes->mapper.board == NESTURBATOR_BOARD_FC_GMK)
        nesturbator__apu_finish_fc_gmk_clock(nes, nes->cpu_cycle - 1u);
    /* The close-edge detector sample shares the CPU write's M2-fall
       timestamp. Apply the register side effect first under the global model
       policy documented above. */
    sample_interrupt_lines(nes);
    ppu_catch_up(nes);
    if (defer_2006 != 0u) {
        /* The write cycle ended on a dot that is 0 mod 8. Process the next
           tile's nametable address dot (1 mod 8), then apply v = t so the read
           dot that follows mixes the new high bits with the low byte the
           address dot latched from the old v. */
        for (unsigned guard = 0u; guard < 8u && (nes->ppu.dot & 7u) != 1u; guard++)
            nesturbator__ppu_run_until(nes, nes->ppu.ppu_ticks + (pal != 0u ? 10u : 8u));
        nesturbator__ppu_register_write(nes, 0x2006u, value);
    }
}
