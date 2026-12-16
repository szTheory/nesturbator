/* bus.unit: the library bus in src/bus.c, compiled in directly with no CPU
   (D-12). One call is one CPU cycle of 24 ticks; RAM is 2048 bytes mirrored
   over 0x0000 to 0x1FFF; any other read returns the last value on the bus,
   and any other write changes no RAM. */
#include <stdlib.h>
#include <string.h>

#include "../check.h"
#include "internal.h"

static struct nesturbator bus_test_nes;

static void reset(void)
{
    memset(&bus_test_nes, 0, sizeof bus_test_nes);
}

/* 24 ticks per read and per write, counted from zero. */
static void test_ticks(void)
{
    reset();
    nesturbator__bus_read(&bus_test_nes, 0x0000u);
    CHECK_EQ_U64(bus_test_nes.ticks, 24u);
    for (int i = 1; i < 10; i++) {
        nesturbator__bus_read(&bus_test_nes, 0x0000u);
    }
    CHECK_EQ_U64(bus_test_nes.ticks, 240u);
    nesturbator__bus_write(&bus_test_nes, 0x0000u, 1u);
    CHECK_EQ_U64(bus_test_nes.ticks, 264u);
}

/* A byte written at 0x0001 reads back at each of its three mirrors. */
static void test_mirror(void)
{
    reset();
    nesturbator__bus_write(&bus_test_nes, 0x0001u, 0x5Au);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x0801u), 0x5Au);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x1001u), 0x5Au);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x1801u), 0x5Au);
    /* A write through a mirror lands in the same byte. */
    nesturbator__bus_write(&bus_test_nes, 0x1FFFu, 0x3Cu);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x07FFu), 0x3Cu);
}

/* An unmapped read returns the last value written or read. */
static void test_open_bus(void)
{
    reset();
    nesturbator__bus_write(&bus_test_nes, 0x0002u, 0x77u);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x4020u), 0x77u);
    nesturbator__bus_write(&bus_test_nes, 0x0001u, 0x5Au);
    nesturbator__bus_write(&bus_test_nes, 0x0003u, 0x11u);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x0001u), 0x5Au);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x8000u), 0x5Au);
}

/* A write outside RAM changes no RAM byte. */
static void test_unmapped_write(void)
{
    reset();
    for (uint32_t i = 0u; i < sizeof bus_test_nes.bus.ram; i++) {
        bus_test_nes.bus.ram[i] = (uint8_t)i;
    }
    uint8_t before[sizeof bus_test_nes.bus.ram];
    memcpy(before, bus_test_nes.bus.ram, sizeof before);
    nesturbator__bus_write(&bus_test_nes, 0x6000u, 0xA5u);
    CHECK(memcmp(before, bus_test_nes.bus.ram, sizeof before) == 0);
    CHECK_EQ_HEX(bus_test_nes.bus.open_bus, 0xA5u);
}

/* A $4015 CPU read returns the internal latch's bit 5 and leaves the external
   open bus unchanged. Every other CPU read and every CPU write drives both
   latches. The superseded model merged bit 5 from the external latch; the
   test computes that value too, so it fails if that model is restored. */
static void test_external_internal_latch_4015(void)
{
    reset();
    bus_test_nes.apu.frame_irq = 0u;
    bus_test_nes.apu.dmc.irq = 0u;
    bus_test_nes.bus.internal_bus = 0x20u;
    bus_test_nes.bus.open_bus = 0x40u;
    uint8_t status = nesturbator__apu_status_read(&bus_test_nes);
    uint8_t superseded = (uint8_t)((status & 0xdfu) | (bus_test_nes.bus.open_bus & 0x20u));
    CHECK_EQ_HEX(superseded, 0x00u);
    uint8_t value = nesturbator__bus_read(&bus_test_nes, 0x4015u);
    CHECK_EQ_HEX(value, 0x20u);
    CHECK_EQ_HEX(bus_test_nes.bus.internal_bus, 0x20u);
    CHECK_EQ_HEX(bus_test_nes.bus.open_bus, 0x40u);
    CHECK(value != superseded);

    /* A CPU write drives both latches; a RAM read returns the same value on
       both, and an unmapped read keeps both at the last value. */
    nesturbator__bus_write(&bus_test_nes, 0x0001u, 0x5Au);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x0001u), 0x5Au);
    CHECK_EQ_HEX(bus_test_nes.bus.open_bus, 0x5Au);
    CHECK_EQ_HEX(bus_test_nes.bus.internal_bus, 0x5Au);
    CHECK_EQ_HEX(nesturbator__bus_read(&bus_test_nes, 0x4020u), 0x5Au);
    CHECK_EQ_HEX(bus_test_nes.bus.open_bus, 0x5Au);
    CHECK_EQ_HEX(bus_test_nes.bus.internal_bus, 0x5Au);
}

/* ---- DMC DMA during OAM DMA (HWC.01 rev 23450) ----
   A 16 KiB NROM image with one sample byte at $C040 (mirrored from $8040).
   The DMC output unit schedules one request at a chosen OAM cycle so the
   halt lands where the test wants it; the OAM page holds a unique byte per
   index, so a lost or duplicated transfer fails the content check. */
static nesturbator *make_loaded_region(uint8_t sample,
                                       enum nesturbator_region_preference preference)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = (uint8_t *)calloc(1u, image_size);
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    CHECK(image != NULL);
    if (image == NULL)
        return NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    memset(image, 0, image_size);
    memcpy(image, "NES\032", 4u);
    image[4] = 1u; /* 16 KiB PRG, mirrored */
    image[5] = 1u; /* 8 KiB CHR */
    image[16u + 0x40u] = sample;
    if (preference == NESTURBATOR_REGION_PREFERENCE_PAL)
        image[16u] = 0xeau; /* NOP for the real dispatch-path fixture. */
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, image_size, preference),
                 NESTURBATOR_OK);
    free(image);
    return inst;
}

static nesturbator *make_loaded(uint8_t sample)
{
    return make_loaded_region(sample, NESTURBATOR_REGION_PREFERENCE_AUTO);
}

static uint8_t oam_pattern(uint16_t i)
{
    return (uint8_t)(i * 7u + 3u); /* coprime with 256: every byte unique */
}

/* The output unit clocks every other CPU cycle. Schedule its next output
   clock at the end of OAM cycle `schedule` (0 is the first cycle inside
   oam_dma): pulse_clock_phase 1 runs the block on even cycles, 0 on odd. */
static void arm_dmc_request(struct nesturbator *n, unsigned schedule, uint8_t halt_phase)
{
    struct nesturbator__dmc *dmc = &n->apu.dmc;
    dmc->reg[0] = 0u; /* no loop, no IRQ */
    dmc->reg[2] = 0u;
    dmc->reg[3] = 0u;
    dmc->address = 0xc040u;
    dmc->remaining = 1u;
    dmc->buffer_empty = 1u;
    dmc->bits = 0u;
    dmc->shift = 0u;
    dmc->dma_pending = 0u;
    dmc->dma_load_waiting = (uint8_t)(halt_phase == 1u ? 1u : 0u);
    dmc->enable_delay = 0u;
    dmc->timer = 0xffffu;
    if ((schedule & 1u) == 0u) {
        n->apu.pulse_clock_phase = 1u;
        dmc->counter = (uint16_t)(schedule / 2u + 1u);
    } else {
        n->apu.pulse_clock_phase = 0u;
        dmc->counter = (uint16_t)((schedule + 1u) / 2u);
    }
}

/* One OAM DMA with one DMC request scheduled at `schedule`, or no request
   when `arm` is zero. The read call covers the whole transfer plus the
   resumed CPU read. */
static void run_overlap(const char *name, int arm, unsigned schedule, uint8_t halt_phase,
                        uint64_t expected_cycles)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    n->ppu.mask = 0u; /* keep OAMADDR: rendering is off */
    n->ppu.oam_addr = 0u;
    for (uint16_t i = 0u; i < 256u; i++)
        n->bus.ram[0x200u + i] = oam_pattern(i);
    nesturbator__bus_write(n, 0x4014u, 0x02u);
    if (arm != 0)
        arm_dmc_request(n, schedule, halt_phase);
    uint64_t before = n->ticks;
    (void)nesturbator__bus_read(n, 0x0000u);
    uint64_t cycles = (n->ticks - before) / 24u;
    if (cycles != expected_cycles)
        printf("%s: cycles %llu, expected %llu\n", name, (unsigned long long)cycles,
               (unsigned long long)expected_cycles);
    CHECK_EQ_U64(cycles, expected_cycles);
    if (arm != 0) {
        CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0x5au);
        CHECK_EQ_U64(n->apu.dmc.remaining, 0u);
        CHECK_EQ_U64(n->apu.dmc.dma_pending, 0u);
        CHECK_EQ_U64(n->apu.dmc.address, 0xc041u);
    }
    for (uint16_t i = 0u; i < 256u; i++) {
        if (n->ppu.oam[i] != oam_pattern(i)) {
            printf("%s: OAM[%u]=%02x expected %02x\n", name, (unsigned)i, n->ppu.oam[i],
                   oam_pattern(i));
            check_failures++;
            break;
        }
    }
    CHECK_EQ_U64(n->ppu.oam_addr, 0u);
    nesturbator_destroy(inst);
}

/* Baseline: no DMC request, 513 transfer cycles plus the resumed read. */
static void test_oam_dma_baseline(void)
{
    run_overlap("baseline", 0, 0u, 0u, 514u);
}

/* Interior overlap: the DMC get takes one OAM get and OAM idles the
   following put, costing two cycles. A load halts on a get, a reload on a
   put; both cost the same. The old independent-steal model cost three on a
   get halt and four on a put halt, so the cycle oracle rejects it. */
static void test_dmc_oam_overlap_interior(void)
{
    run_overlap("interior-load", 1, 100u, 1u, 516u);
    run_overlap("interior-reload", 1, 101u, 0u, 516u);
}

/* Terminal overlap: a halt on the second-to-last put rides the last OAM
   get/put and exposes only the DMC get (+1); a halt on the last put leaves
   dummy, alignment and get after OAM (+3). A load on the last get is +1. */
static void test_dmc_oam_overlap_terminal(void)
{
    run_overlap("terminal-last-get-load", 1, 510u, 1u, 515u);
    run_overlap("terminal-second-last-put", 1, 509u, 0u, 515u);
    run_overlap("terminal-last-put", 1, 511u, 0u, 517u);
}

/* ---- DMC sample-fetch split address decode (HWC.01 rev 23450) ----
   The APU register select takes address bits 4-0 from the DMA fetch address
   and bits 15-5 from the parked CPU address. A fetch ending $15-$17 therefore
   hits $4015-$4017 while the CPU is parked in $4000-$401F, even though the
   fetched byte comes from the cartridge. Reading $4015 does not drive the
   external bus; $4016/$4017 combine the standard controller read with the
   fetched byte's D5-D7. */

/* The NROM image is 16 KiB mirrored at $8000 and $C000, so $C015-$C017 read
   the first PRG page's offsets $15-$17. */
static void set_fetch_bytes(struct nesturbator *n, uint8_t b15, uint8_t b16, uint8_t b17)
{
    n->cart.prg[0x15] = b15;
    n->cart.prg[0x16] = b16;
    n->cart.prg[0x17] = b17;
}

/* Arm one standalone DMC request that halts on `halt_phase`. bus_read_cycle
   clocks once before dmc_dma checks the phase, so start one phase earlier. */
static void arm_fetch(struct nesturbator *n, uint16_t address, uint8_t halt_phase)
{
    struct nesturbator__dmc *dmc = &n->apu.dmc;
    dmc->reg[0] = 0u;
    dmc->reg[1] = 0u;
    dmc->reg[2] = 0u;
    dmc->reg[3] = 0u;
    dmc->address = address;
    dmc->remaining = 2u;
    dmc->buffer_empty = 1u;
    dmc->bits = 0u;
    dmc->shift = 0u;
    dmc->irq = 0u;
    dmc->dma_pending = 1u;
    dmc->dma_halt_phase = halt_phase;
    dmc->dma_load_waiting = 0u;
    dmc->enable_delay = 0u;
    dmc->abort_delay = 0u;
    dmc->timer = 0xffffu;
    dmc->counter = 0xffffu;
    n->bus.apu_get_put_phase = (uint8_t)(halt_phase ^ 1u);
}

/* Parked in $4000-$401F: $15 clears the frame IRQ without changing the
   external bus; $16/$17 clock one controller and merge the fetched byte's
   D5-D7. A mapper-only fetch would skip every side effect; a full-address
   register decode would treat $C015 as not a register; a second controller
   model would advance the shift twice. */
static void test_dmc_fetch_split_decode(void)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    uint8_t value;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    set_fetch_bytes(n, 0x00u, 0xa5u, 0x3cu);

    /* $4015: status side effect, external bus keeps the fetched byte. */
    n->apu.frame_irq = 1u;
    n->apu.frame_irq_inhibit = 0u;
    n->apu.frame_irq_clear_pending = 0u;
    n->bus.controller_shift[0] = 0x81u;
    n->bus.controller_shift[1] = 0x02u;
    n->bus.controller_strobe = 0u;
    n->bus.open_bus = 0x40u;
    arm_fetch(n, 0xc015u, 1u);
    value = nesturbator__bus_read(n, 0x4000u);
    CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0x00u);
    CHECK_EQ_HEX(value, 0x00u);
    CHECK_EQ_U64(n->apu.frame_irq_clear_pending, 1u);
    CHECK_EQ_HEX(n->bus.controller_shift[0], 0x81u);
    CHECK_EQ_HEX(n->bus.controller_shift[1], 0x02u);
    CHECK_EQ_U64(n->apu.dmc.address, 0xc016u);
    CHECK_EQ_U64(n->apu.dmc.dma_pending, 0u);
    /* The clear applies on the next GET clock. */
    (void)nesturbator__bus_read(n, 0x4000u);
    CHECK_EQ_U64(n->apu.frame_irq, 0u);

    /* $4016: one controller 1 clock; D0 is the controller bit and D5-D7 are
       the fetched byte's high bits. */
    n->bus.controller_shift[0] = 0x81u;
    n->bus.controller_shift[1] = 0x02u;
    n->bus.open_bus = 0x40u;
    arm_fetch(n, 0xc016u, 1u);
    value = nesturbator__bus_read(n, 0x4000u);
    CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0xa5u);
    CHECK_EQ_HEX(n->bus.controller_shift[0], 0xc0u);
    CHECK_EQ_HEX(n->bus.controller_shift[1], 0x02u);
    CHECK_EQ_HEX(value, 0xa1u);

    /* $4017: the same for controller 2. */
    n->bus.controller_shift[0] = 0x81u;
    n->bus.controller_shift[1] = 0x01u;
    n->bus.open_bus = 0x40u;
    arm_fetch(n, 0xc017u, 1u);
    value = nesturbator__bus_read(n, 0x4000u);
    CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0x3cu);
    CHECK_EQ_HEX(n->bus.controller_shift[0], 0x81u);
    CHECK_EQ_HEX(n->bus.controller_shift[1], 0x80u);
    CHECK_EQ_HEX(value, 0x21u);

    /* Parked at $4020 (outside $4000-$401F): the same fetch addresses hit no
       register. $4020 is an open-bus read, so the resumed CPU read exposes
       the fetched byte directly. */
    n->apu.frame_irq = 1u;
    n->apu.frame_irq_clear_pending = 0u;
    n->bus.controller_shift[0] = 0x81u;
    n->bus.controller_shift[1] = 0x02u;
    n->bus.open_bus = 0x40u;
    arm_fetch(n, 0xc015u, 1u);
    value = nesturbator__bus_read(n, 0x4020u);
    CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0x00u);
    CHECK_EQ_HEX(value, 0x00u);
    CHECK_EQ_U64(n->apu.frame_irq_clear_pending, 0u);
    CHECK_EQ_U64(n->apu.frame_irq, 1u);
    CHECK_EQ_HEX(n->bus.controller_shift[0], 0x81u);

    n->bus.open_bus = 0x40u;
    arm_fetch(n, 0xc016u, 1u);
    value = nesturbator__bus_read(n, 0x4020u);
    CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0xa5u);
    CHECK_EQ_HEX(value, 0xa5u);
    CHECK_EQ_HEX(n->bus.controller_shift[0], 0x81u);

    n->bus.open_bus = 0x40u;
    arm_fetch(n, 0xc017u, 1u);
    value = nesturbator__bus_read(n, 0x4020u);
    CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0x3cu);
    CHECK_EQ_HEX(value, 0x3cu);
    CHECK_EQ_HEX(n->bus.controller_shift[1], 0x02u);

    nesturbator_destroy(inst);
}

/* A DMC memory get drives only the external latch. The parked repeats of
   $4015 set the internal latch to the APU status, while the fetched byte
   reaches only open_bus. A both-latch memory get would leave the sample byte
   on the internal latch, so the case rejects that model. */
static void test_dmc_fetch_external_only(void)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    n->apu.frame_irq = 0u;
    n->apu.dmc.irq = 0u;
    n->bus.open_bus = 0x40u;
    n->bus.internal_bus = 0x11u;
    arm_fetch(n, 0xc040u, 1u);
    /* Zero remaining clears the $4015 status bit 4, so the internal latch
       resolves to 0x00; the fetch still completes through that path. */
    n->apu.dmc.remaining = 0u;
    (void)nesturbator__bus_read(n, 0x4015u);
    CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0x5au);
    CHECK_EQ_HEX(n->bus.open_bus, 0x5Au);
    CHECK_EQ_HEX(n->bus.internal_bus, 0x00u);
    /* The fetched byte must not reach the internal latch. */
    CHECK(n->bus.internal_bus != 0x5Au);
    nesturbator_destroy(inst);
}

/* An OAM source offset whose low five bits are $15 activates $4015 only when
   the parked CPU address is in $4000-$401F. The activation returns the APU
   status value to OAM at that index; every other offset still carries the
   fetched byte. The $4015 activation clears the frame IRQ on the next GET
   clock, so a cleared flag is the observable; parked at $4020 the flag
   survives and the fetched byte reaches OAM. */
static void test_oam_activation_gate(void)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    n->ppu.mask = 0u; /* keep OAMADDR: rendering is off */
    n->ppu.oam_addr = 0u;
    for (uint16_t i = 0u; i < 256u; i++)
        n->bus.ram[0x200u + i] = oam_pattern(i);
    n->apu.frame_irq = 1u;
    n->apu.frame_irq_inhibit = 0u;
    n->apu.frame_irq_clear_pending = 0u;
    n->bus.controller_strobe = 0u;
    nesturbator__bus_write(n, 0x4014u, 0x02u);
    (void)nesturbator__bus_read(n, 0x4000u);
    /* $4015 returns the APU status (frame IRQ set, internal bus bit 5 clear). */
    CHECK_EQ_HEX(n->ppu.oam[0x15], 0x40u);
    CHECK_EQ_U64(n->apu.frame_irq, 0u);
    CHECK_EQ_U64(n->apu.frame_irq_clear_pending, 0u);
    for (uint16_t i = 0u; i < 256u; i++) {
        uint8_t low = (uint8_t)(i & 0x1Fu);
        if (low == 0x15u || low == 0x16u || low == 0x17u)
            continue; /* the activated register offsets carry a register value */
        if (n->ppu.oam[i] != oam_pattern(i)) {
            printf("activation gate: OAM[%u]=%02x expected %02x\n", (unsigned)i, n->ppu.oam[i],
                   oam_pattern(i));
            check_failures++;
            break;
        }
    }
    CHECK_EQ_U64(n->ppu.oam_addr, 0u);

    /* Parked at $4020: the same source offset activates nothing, so the frame
       IRQ survives and the fetched byte reaches OAM. */
    n->apu.frame_irq = 1u;
    n->apu.frame_irq_clear_pending = 0u;
    nesturbator__bus_write(n, 0x4014u, 0x02u);
    (void)nesturbator__bus_read(n, 0x4020u);
    CHECK_EQ_HEX(n->ppu.oam[0x15], oam_pattern(0x15));
    CHECK_EQ_U64(n->apu.frame_irq, 1u);
    CHECK_EQ_U64(n->apu.frame_irq_clear_pending, 0u);
    CHECK_EQ_U64(n->ppu.oam_addr, 0u);
    nesturbator_destroy(inst);
}

/* An OAM source read is a memory-only read that drives both latches. A
   following $4015 activation takes its open-bus bit 5 from the fetched source
   byte, so the value written to OAM at that offset carries bit 5 from the
   source. The DMC memory get is external-only (test_dmc_fetch_external_only);
   this pins the OAM side and rejects the external-only OAM model, which would
   leave bit 5 from the parked halt read. */
static void test_oam_source_internal_latch(void)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    n->ppu.mask = 0u; /* keep OAMADDR: rendering is off */
    n->ppu.oam_addr = 0u;
    memset(n->bus.ram + 0x200u, 0x00, 256u);
    n->bus.ram[0x200u + 0x15u] = 0x20u; /* source byte with internal-bus bit 5 */
    n->apu.frame_irq = 0u;
    n->apu.frame_irq_inhibit = 0u;
    n->apu.frame_irq_clear_pending = 0u;
    n->apu.dmc.irq = 0u;
    n->bus.controller_strobe = 0u;
    n->bus.open_bus = 0x00u;
    n->bus.internal_bus = 0x00u;
    nesturbator__bus_write(n, 0x4014u, 0x02u);
    (void)nesturbator__bus_read(n, 0x4000u); /* parked in $4000-$401F */
    /* The $4015 status is $00; bit 5 comes from the internal latch the source
       read drove with the fetched $20. */
    CHECK_EQ_HEX(n->ppu.oam[0x15], 0x20u);
    CHECK(n->ppu.oam[0x15] != 0x00u);
    nesturbator_destroy(inst);
}

/* A page-$40 OAM source whose offset low bits are $15 does not activate $4015
   when the parked CPU address is outside $4000-$401F. The source reads are
   memory-only, so the frame IRQ and the controller shifts survive. The
   superseded decode read $4015/$4016/$4017 by raw source address and would
   clear the frame IRQ and clock a controller here. */
static void test_oam_source_4015_outside_parked_apubus(void)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    n->ppu.mask = 0u; /* keep OAMADDR: rendering is off */
    n->ppu.oam_addr = 0u;
    n->apu.frame_irq = 1u;
    n->apu.frame_irq_inhibit = 0u;
    n->apu.frame_irq_clear_pending = 0u;
    n->bus.controller_strobe = 0u;
    n->bus.controller_shift[0] = 0x81u;
    n->bus.controller_shift[1] = 0x02u;
    /* Page $40 source, parked $8000: the internal address is $8015-$8017,
       not a register. */
    nesturbator__bus_write(n, 0x4014u, 0x40u);
    (void)nesturbator__bus_read(n, 0x8000u);
    CHECK_EQ_U64(n->apu.frame_irq, 1u);
    CHECK_EQ_U64(n->apu.frame_irq_clear_pending, 0u);
    CHECK_EQ_HEX(n->bus.controller_shift[0], 0x81u);
    CHECK_EQ_HEX(n->bus.controller_shift[1], 0x02u);
    nesturbator_destroy(inst);
}

/* A page-$50 OAM source with the CPU parked at $4001: the source reads are
   open bus, but the split activation hits $4015/$4016/$4017 at offsets
   $15-$17, so the APU status and the controller ports reach OAM there. The
   triangle keeps status bit 2 set and the frame IRQ sets bit 6; the fetched
   byte's high bits supply the controller open bus. */
static void test_oam_mirror_values_reach_oam(void)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    n->ppu.mask = 0u;
    n->ppu.oam_addr = 0u;
    n->apu.frame_irq = 1u;
    n->apu.frame_irq_inhibit = 0u;
    n->apu.frame_irq_clear_pending = 0u;
    n->apu.triangle.length = 1u; /* APU status bit 2 */
    n->bus.controller_strobe = 0u;
    n->bus.controller_shift[0] = 0x01u; /* controller 1 bit 0 = 1 */
    n->bus.controller_shift[1] = 0x00u; /* controller 2 bit 0 = 0 */
    nesturbator__bus_write(n, 0x4014u, 0x50u);
    (void)nesturbator__bus_read(n, 0x4001u);
    CHECK_EQ_HEX(n->ppu.oam[0x15], 0x44u); /* status: frame IRQ $40 + triangle $04 */
    CHECK_EQ_HEX(n->ppu.oam[0x16], 0x41u); /* open bus $40 + controller 1 bit */
    CHECK_EQ_HEX(n->ppu.oam[0x17], 0x40u); /* open bus $40 + controller 2 bit 0 */
    nesturbator_destroy(inst);
}

/* ---- RDY halt on an unstable store's dummy read (BUS-06) ----
   The SH* stores make a dummy read at the uncorrected address and then write
   reg & (H + 1). When a DMC request halts the CPU during that dummy read the
   AND drops out and the register itself is stored; the page-cross high byte
   still uses the AND. These cases run one nesturbator__cpu_step through the
   real bus and the real DMC scheduler. */

/* Arm one DMC request so its halt lands on read `reads` of the next
   instruction (read 1 is the opcode fetch). bus_read_cycle clocks once before
   dmc_dma checks the phase, so the halt phase starts one toggle earlier and
   the enable delay counts the same clocks down. */
static void arm_store_halt(struct nesturbator *n, unsigned reads)
{
    struct nesturbator__dmc *dmc = &n->apu.dmc;
    for (unsigned i = 0u; i < 4u; i++)
        dmc->reg[i] = 0u;
    dmc->address = 0xc040u;
    dmc->remaining = 2u;
    dmc->buffer_empty = 1u;
    dmc->bits = 0u;
    dmc->shift = 0u;
    dmc->irq = 0u;
    dmc->dma_pending = 1u;
    dmc->dma_load_waiting = 0u;
    dmc->abort_delay = 0u;
    dmc->timer = 0xffffu;
    dmc->counter = 0xffffu;
    dmc->enable_delay = (uint8_t)reads;
    dmc->dma_halt_phase = (uint8_t)(n->bus.apu_get_put_phase ^ (reads & 1u));
}

/* SHY abs,X with Y = 0xA5 at $0500, X = 0: masked 0x04, halt value 0xA5. */
struct unstable_store_row {
    const char *name;
    uint8_t opcode;
    uint8_t a, x, y;
    uint8_t s_after; /* S after the instruction (TAS loads it) */
    uint8_t zp;      /* zero-page pointer for $93, unused otherwise */
    unsigned reads;  /* read the halt lands on (1 is the opcode fetch) */
    uint8_t masked;  /* reg & (hi + 1) with hi = 0x05 */
    uint8_t halt;    /* the un-ANDed register stored under the halt */
};

static const struct unstable_store_row unstable_rows[] = {
    {"SHY abs,X", 0x9cu, 0x00u, 0x00u, 0xa5u, 0xfdu, 0x00u, 4u, 0x04u, 0xa5u},
    {"SHX abs,Y", 0x9eu, 0x00u, 0xa5u, 0x00u, 0xfdu, 0x00u, 4u, 0x04u, 0xa5u},
    {"SHA abs,Y", 0x9fu, 0xafu, 0x8fu, 0x00u, 0xfdu, 0x00u, 4u, 0x06u, 0x8fu},
    {"SHS abs,Y", 0x9bu, 0xafu, 0x8fu, 0x00u, 0x8fu, 0x00u, 4u, 0x06u, 0x8fu},
    {"SHA (zp),Y", 0x93u, 0xafu, 0x8fu, 0x00u, 0xfdu, 0x10u, 5u, 0x06u, 0x8fu},
};

/* Run one row at base hi = 0x05, lo = 0x00 (dummy read and write at $0500),
   armed at its dummy read or with no request at all. */
static void run_unstable_store(const struct unstable_store_row *row, int arm)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    n->cart.prg[0] = row->opcode;
    if (row->opcode == 0x93u) {
        n->cart.prg[1] = row->zp;
        n->bus.ram[row->zp] = 0x00u;
        n->bus.ram[(uint8_t)(row->zp + 1u)] = 0x05u;
    } else {
        n->cart.prg[1] = 0x00u;
        n->cart.prg[2] = 0x05u;
    }
    n->cpu.pc = 0x8000u;
    n->cpu.p = 0x24u;
    n->cpu.s = 0xfdu;
    n->cpu.a = row->a;
    n->cpu.x = row->x;
    n->cpu.y = row->y;
    n->bus.ram[0x0500] = 0x00u;
    n->bus.ram[0x0501] = 0x11u;
    if (arm != 0)
        arm_store_halt(n, row->reads);
    nesturbator__cpu_step(n);
    if (arm != 0) {
        CHECK_EQ_HEX(n->bus.ram[0x0500], row->halt);
        CHECK_EQ_U64(n->apu.dmc.dma_pending, 0u);
        CHECK_EQ_HEX(n->apu.dmc.sample_buffer, 0x5au);
        CHECK_EQ_U64(n->apu.dmc.address, 0xc041u);
        CHECK_EQ_U64(n->cpu.halted_in_read, 1u);
    } else {
        CHECK_EQ_HEX(n->bus.ram[0x0500], row->masked);
        CHECK_EQ_U64(n->apu.dmc.dma_pending, 0u);
        CHECK_EQ_U64(n->cpu.halted_in_read, 0u);
    }
    CHECK_EQ_HEX(n->bus.ram[0x0501], 0x11u);
    CHECK_EQ_HEX(n->cpu.s, row->s_after);
    nesturbator_destroy(inst);
}

/* Every SH* row stores the register under a halt on its dummy read and the
   masked value with no request, so removing the store_sh halt branch or the
   per-read clear fails the matching control. */
static void test_unstable_stores_rdy(void)
{
    for (size_t i = 0u; i < sizeof unstable_rows / sizeof unstable_rows[0]; i++) {
        run_unstable_store(&unstable_rows[i], 1);
        run_unstable_store(&unstable_rows[i], 0);
    }
}

/* $9C SHY abs,X with lo = 0xFF, hi = 0x05 and X = 0x02: sum = 0x101, so the
   dummy read is $0501, masked = 0x04 and the write address is $0401. The halt
   drops the AND from the value but the page-cross high byte stays masked, so
   the uncorrected target $0601 is never written. */
static void test_unstable_store_page_cross(void)
{
    for (int arm = 0; arm < 2; arm++) {
        nesturbator *inst = make_loaded(0x5au);
        struct nesturbator *n = (struct nesturbator *)inst;
        CHECK(inst != NULL);
        if (inst == NULL)
            return;
        n->cart.prg[0] = 0x9cu;
        n->cart.prg[1] = 0xffu;
        n->cart.prg[2] = 0x05u;
        n->cpu.pc = 0x8000u;
        n->cpu.p = 0x24u;
        n->cpu.s = 0xfdu;
        n->cpu.y = 0xa5u;
        n->cpu.x = 0x02u;
        n->bus.ram[0x0400] = 0x22u;
        n->bus.ram[0x0401] = 0x00u;
        n->bus.ram[0x0402] = 0x33u;
        n->bus.ram[0x0501] = 0x44u;
        n->bus.ram[0x0601] = 0x55u;
        if (arm != 0)
            arm_store_halt(n, 4u);
        nesturbator__cpu_step(n);
        CHECK_EQ_HEX(n->bus.ram[0x0401], arm != 0 ? 0xa5u : 0x04u);
        CHECK_EQ_HEX(n->bus.ram[0x0400], 0x22u);
        CHECK_EQ_HEX(n->bus.ram[0x0402], 0x33u);
        CHECK_EQ_HEX(n->bus.ram[0x0501], 0x44u);
        CHECK_EQ_HEX(n->bus.ram[0x0601], 0x55u);
        nesturbator_destroy(inst);
    }
}

/* A halt on the high operand fetch is a different case: the following dummy
   read clears the flag and the store keeps the masked value. */
static void test_unstable_store_halt_operand(void)
{
    nesturbator *inst = make_loaded(0x5au);
    struct nesturbator *n = (struct nesturbator *)inst;
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    n->cart.prg[0] = 0x9cu;
    n->cart.prg[1] = 0x00u;
    n->cart.prg[2] = 0x05u;
    n->cpu.pc = 0x8000u;
    n->cpu.p = 0x24u;
    n->cpu.s = 0xfdu;
    n->cpu.y = 0xa5u;
    n->cpu.x = 0x00u;
    n->bus.ram[0x0500] = 0x00u;
    arm_store_halt(n, 3u); /* halt on the high operand fetch */
    nesturbator__cpu_step(n);
    CHECK_EQ_HEX(n->bus.ram[0x0500], 0x04u);
    CHECK_EQ_U64(n->cpu.halted_in_read, 0u);
    nesturbator_destroy(inst);
}

/* The aborted-halt branch records its stalled read for exactly that read; the
   next read clears the flag. */
static void test_halted_in_read_lifecycle(void)
{
    reset();
    bus_test_nes.apu.dmc.abort_delay = 1u;
    (void)nesturbator__bus_read(&bus_test_nes, 0x0000u);
    CHECK_EQ_U64(bus_test_nes.cpu.halted_in_read, 1u);
    (void)nesturbator__bus_read(&bus_test_nes, 0x0000u);
    CHECK_EQ_U64(bus_test_nes.cpu.halted_in_read, 0u);
}

#include "dma_landing_sweep.h"
#include "dma_oam_duration_sweep.h"
#include "dma_abort_sweep.h"

/* ---- DMA Landing on Write (0x26, sub-check 9): real-scheduler oracle ----
   The owned Test 9 guest runs through nesturbator__cpu_step and the ordinary
   bus entry points, so the real DMC request scheduler, enable delay and
   GET/PUT phase decide the result. The pinned answer: the one-write-delayed
   load halts on PUT and costs the four-cycle put-halt form; the sample GET is
   $FFC0 with byte 0, so the final $4000 open-bus read is 0. Injected-state
   tests in core.apu remain mechanism controls only. */
static void test_dma_landing_on_write_real_scheduler(void)
{
    struct dma_landing_result real;
    struct dma_landing_result observed;
    struct dma_landing_result wrong;

    dma_landing_run(0u, 0u, &real);
    CHECK_EQ_U64(real.reached_final, 1u);
    CHECK_EQ_U64(real.pretest_done, 1u);
    CHECK_EQ_U64(real.wait_cycles, 30012u);
    /* The one-write-delayed load halted on PUT. */
    CHECK_EQ_U64(real.load_halt_seen, 1u);
    CHECK_EQ_U64(real.load_halt_phase, 0u);
    CHECK(real.load_halt_cycles >= 6u);
    /* The final $4000 read takes the four-cycle PUT-halt form: four ordinary
       instruction cycles plus four DMA cycles (dummy, alignment, get, resume). */
    CHECK_EQ_U64(real.final_cycles, 8u);
    CHECK_EQ_HEX(real.final_a, 0u);
    CHECK_EQ_U64(real.dma_pending_after, 0u);
    CHECK_EQ_HEX(real.sample_buffer_after, 0u);
    CHECK_EQ_HEX(real.open_bus_after, 0u);

    /* The test-local copies run the same sources, so they must agree. */
    dma_landing_run(1u, 0u, &observed);
    CHECK(memcmp(&real, &observed, sizeof real) == 0);

    /* Named wrong model: skip the continuous silent eight-bit cycles. The
       same oracle must reject it by changing the landing observation. */
    dma_landing_run(1u, 1u, &wrong);
    CHECK(wrong.reached_final != real.reached_final ||
          wrong.load_halt_seen != real.load_halt_seen ||
          wrong.load_halt_phase != real.load_halt_phase ||
          wrong.final_cycles != real.final_cycles || wrong.final_a != real.final_a);
}

/* ---- DMC DMA + OAM DMA (0x0a, sub-check 2): real-scheduler oracle ----
   The owned pinned guest starts $4014 at 32 successive phase offsets with a
   real looping DMC sample enabled through $4015/$4010/$4012/$4013 and the
   output unit. Each transfer is measured through a real $4000 open-bus read
   (CalculateDMADuration), so the real DMC request scheduler, output unit and
   GET/PUT phase decide the durations. The pinned answer key is asserted
   exactly and the first differing offset is retained. The named wrong model
   keeps the pre-correction local oam_get alternation and (ticks/24)&1
   alignment; it must fail the key. The injected-state overlap controls above
   remain mechanism controls only. */
static void print_dma_oam_values(const char *label, const struct dma_oam_result *r)
{
    printf("%s first=%d values:", label, (int)r->first_mismatch);
    for (unsigned i = 0u; i < 32u; ++i)
        printf(" %u", (unsigned)r->values[i]);
    putchar('\n');
}

static void test_dmc_oam_duration_sweep_real_scheduler(void)
{
    struct dma_oam_result real;
    struct dma_oam_result observed;
    struct dma_oam_result wrong;

    dma_oam_run(0u, 0u, &real);
    printf("dmc+oam real: reached=%u check=%u pretest=%u steps=%llu cycles=%llu\n",
           (unsigned)real.reached_done, (unsigned)real.check_dma_y, (unsigned)real.pretest_done,
           (unsigned long long)real.steps, (unsigned long long)real.cpu_cycles);
    print_dma_oam_values("dmc+oam real", &real);
    printf("dmc+oam key:  values:");
    for (unsigned i = 0u; i < 32u; ++i)
        printf(" %u", (unsigned)dma_oam_key[i]);
    putchar('\n');
    CHECK_EQ_U64(real.reached_done, 1u);
    CHECK_EQ_U64(real.check_dma_y, 4u);
    CHECK_EQ_U64(real.pretest_done, 1u);
    CHECK_EQ_U64(real.first_mismatch, 0xffu);
    for (unsigned i = 0u; i < 32u; ++i)
        CHECK_EQ_U64(real.values[i], dma_oam_key[i]);

    /* The test-local copies run the same sources, so they must agree. */
    dma_oam_run(1u, 0u, &observed);
    CHECK(memcmp(real.values, observed.values, sizeof real.values) == 0);
    CHECK_EQ_U64(observed.first_mismatch, real.first_mismatch);

    /* Named wrong model: keep the local oam_get alternation and the
       (ticks/24)&1 alignment. The same oracle must reject it. */
#if DMA_OAM_SWEEP_WRONG_MODEL
    dma_oam_run(1u, 1u, &wrong);
    print_dma_oam_values("dmc+oam wrong", &wrong);
    CHECK(wrong.first_mismatch != 0xffu);
#else
    (void)wrong;
#endif
}

/* ---- Explicit DMA Abort (0x0a, sub-check 2): real-scheduler oracle ----
   The owned pinned guest disables the DMC reader through $4015 at sixteen
   successive phase offsets and measures each resulting duration with the
   pinned CalculateDMADuration open-bus method, so the real DMC request
   scheduler, output unit and GET/PUT phase decide the answer. The pinned key
   is asserted exactly and the first differing offset is retained. Two named
   wrong models run through the same guest on a test-local copy of the bus
   seam: any-write cancellation (the superseded 32-02 rule) and a missing
   one-clock offset-7 pre-arm. Each must fail the key. The injected-state
   abort controls in core.apu remain mechanism controls only. */
static void print_dma_abort_values(const char *label, const struct dma_abort_result *r)
{
    printf("%s first=%d values:", label, (int)r->first_mismatch);
    for (unsigned i = 0u; i < 16u; ++i)
        printf(" %u", (unsigned)r->values[i]);
    putchar('\n');
}

static void test_dma_abort_real_scheduler(void)
{
    struct dma_abort_result real;
    struct dma_abort_result observed;

    dma_abort_run(0u, 0u, &real);
    printf("dma abort real: reached=%u check=%u pretest=%u steps=%llu cycles=%llu\n",
           (unsigned)real.reached_done, (unsigned)real.check_dma_y, (unsigned)real.pretest_done,
           (unsigned long long)real.steps, (unsigned long long)real.cpu_cycles);
    print_dma_abort_values("dma abort real", &real);
    printf("dma abort key:  values:");
    for (unsigned i = 0u; i < 16u; ++i)
        printf(" %u", (unsigned)dma_abort_key[i]);
    putchar('\n');
    CHECK_EQ_U64(real.reached_done, 1u);
    CHECK_EQ_U64(real.check_dma_y, 4u);
    CHECK_EQ_U64(real.pretest_done, 1u);
    CHECK_EQ_U64(real.first_mismatch, 0xffu);
    for (unsigned i = 0u; i < 16u; ++i)
        CHECK_EQ_U64(real.values[i], dma_abort_key[i]);

    /* The test-local copies run the same sources, so they must agree. */
    dma_abort_run(1u, 0u, &observed);
    CHECK(memcmp(real.values, observed.values, sizeof real.values) == 0);
    CHECK_EQ_U64(observed.first_mismatch, real.first_mismatch);

#if DMA_ABORT_SWEEP_WRONG_MODELS
    struct dma_abort_result wrong_any_write;
    struct dma_abort_result wrong_no_prearm;
    struct dma_abort_result wrong_uncond_cancel;

    /* (a) Unconditional cancel of an already-armed request. The pinned key
       rejects it at offset 6, where the armed GET load must still complete. */
    dma_abort_run(1u, 3u, &wrong_uncond_cancel);
    print_dma_abort_values("dma abort wrong-uncond-cancel", &wrong_uncond_cancel);
    CHECK(wrong_uncond_cancel.first_mismatch != 0xffu);
    CHECK_EQ_U64(wrong_uncond_cancel.first_mismatch, 6u);

    /* (b) Missing one-clock offset-7 PUT pre-arm: offset 7 loses its reload. */
    dma_abort_run(1u, 2u, &wrong_no_prearm);
    print_dma_abort_values("dma abort wrong-no-prearm", &wrong_no_prearm);
    CHECK(wrong_no_prearm.first_mismatch != 0xffu);
    CHECK_EQ_U64(wrong_no_prearm.first_mismatch, 7u);

    /* Probe: the literal superseded 32-02 rule that any write in the window
       cancels the countdown. The pinned explicit sweep places no CPU write
       inside the two-or-three-clock window, so this probe reproduces the key;
       the corrected core.apu mechanism control is where that rule is
       rejected. It is compiled so the coverage gap is explicit, not assumed. */
    dma_abort_run(1u, 1u, &wrong_any_write);
    print_dma_abort_values("dma abort wrong-any-write", &wrong_any_write);
    CHECK_EQ_U64(wrong_any_write.first_mismatch, 0xffu);

    /* Once production reproduces the key, the required wrong models must
       change the observed durations. Before the correction production itself
       is one of the wrong models, so this comparison is meaningful only on
       the GREEN run. */
    if (real.first_mismatch == 0xffu) {
        CHECK(memcmp(wrong_uncond_cancel.values, real.values, sizeof real.values) != 0);
        CHECK(memcmp(wrong_no_prearm.values, real.values, sizeof real.values) != 0);
    }
#endif
}

/* ---- Implicit DMA Abort (0x0a, sub-check 2): three real-scheduler sweeps ----
   The owned pinned guest stops and re-enables the DMC reader with a
   non-looping one-byte sample (loops 1 and 2) and a looping one (loop 3), so
   the final fetch itself schedules the one-shot halt. The three pre-1990
   answer keys pin the early-G ordering. The wrong model makes the fresh byte
   visible at the immediate output edge and must first differ at Loop3 offset
   8. The injected-state implicit control in core.apu remains a mechanism
   control only. */
static void print_dma_abort_implicit_values(const char *label,
                                            const struct dma_abort_implicit_result *r)
{
    for (unsigned kind = 0u; kind < 3u; ++kind) {
        printf("%s%u first=%d values:", label, kind + 1u, (int)r->first_mismatch[kind]);
        for (unsigned i = 0u; i < 16u; ++i)
            printf(" %u", (unsigned)r->values[kind][i]);
        putchar('\n');
    }
}

static void test_dma_abort_implicit_real_scheduler(void)
{
    struct dma_abort_implicit_result real;
    struct dma_abort_implicit_result observed;
    struct dma_abort_implicit_result wrong;

    dma_abort_implicit_run(0u, 0u, &real);
    printf("dma implicit real: reached=%u check=%u pretest=%u steps=%llu cycles=%llu\n",
           (unsigned)real.reached_done, (unsigned)real.check_dma_y, (unsigned)real.pretest_done,
           (unsigned long long)real.steps, (unsigned long long)real.cpu_cycles);
    print_dma_abort_implicit_values("dma implicit real", &real);
    for (unsigned kind = 0u; kind < 3u; ++kind) {
        printf("dma implicit key%u: values:", kind + 1u);
        for (unsigned i = 0u; i < 16u; ++i)
            printf(" %u", (unsigned)dma_abort_implicit_key[kind][i]);
        putchar('\n');
    }
    CHECK_EQ_U64(real.reached_done, 1u);
    CHECK_EQ_U64(real.check_dma_y, 4u);
    CHECK_EQ_U64(real.pretest_done, 1u);
    CHECK_EQ_U64(real.late_selected, 0u);
    for (unsigned kind = 0u; kind < 3u; ++kind) {
        CHECK_EQ_U64(real.first_mismatch[kind], 0xffu);
        for (unsigned i = 0u; i < 16u; ++i)
            CHECK_EQ_U64(real.values[kind][i], dma_abort_implicit_key[kind][i]);
    }

    /* The test-local copies run the same sources, so they must agree. */
    dma_abort_implicit_run(1u, 0u, &observed);
    CHECK(memcmp(real.values, observed.values, sizeof real.values) == 0);

    /* Named wrong model: consume the fresh byte at the immediate output edge.
       The early profile must reject its extra Loop3 X8/X9 reloads. */
    dma_abort_implicit_run(1u, 1u, &wrong);
    print_dma_abort_implicit_values("dma implicit wrong-immediate", &wrong);
    CHECK_EQ_U64(wrong.first_mismatch[2], 8u);
    CHECK_EQ_U64(wrong.values[2][8], 4u);
    CHECK_EQ_U64(wrong.values[2][9], 4u);
}

/* Put the same real, armed request immediately before a GET CPU read. */
static void ready_sync_fixture(struct nesturbator *n)
{
    arm_dmc_request(n, 0u, 1u);
    n->apu.dmc.dma_pending = 1u;
    n->apu.dmc.dma_load_waiting = 0u;
    n->apu.dmc.dma_halt_phase = 1u;
    n->apu.dmc.counter = UINT16_MAX;
    n->bus.apu_get_put_phase = 0u;
}

static void test_pal_sync_dmc(void)
{
    nesturbator *pal = make_loaded_region(0x5au, NESTURBATOR_REGION_PREFERENCE_PAL);
    nesturbator *ntsc = make_loaded(0x5au);
    if (pal == NULL || ntsc == NULL)
        goto done;
    ready_sync_fixture(pal);
    ready_sync_fixture(ntsc);
    (void)nesturbator__bus_read(pal, 0u);
    (void)nesturbator__bus_read(ntsc, 0u);
    CHECK_EQ_U64(pal->cpu_cycle, 1u);
    CHECK_EQ_U64(pal->apu.dmc.dma_pending, 1u);
    CHECK_EQ_U64(ntsc->apu.dmc.dma_pending, 0u);
    CHECK_EQ_HEX(ntsc->apu.dmc.sample_buffer, 0x5au);
    (void)nesturbator__bus_read(pal, 0u); /* PUT, then the next opcode is GET. */
    pal->cpu.pc = 0x8000u;
    nesturbator__cpu_step(pal);
    CHECK_EQ_U64(pal->apu.dmc.dma_pending, 0u);
    CHECK_EQ_HEX(pal->apu.dmc.sample_buffer, 0x5au);
    CHECK_EQ_HEX(pal->cpu.pc, 0x8001u);

    for (unsigned kind = 0u; kind < 2u; ++kind) {
        ready_sync_fixture(pal);
        pal->cpu.pc = 0x8000u;
        nesturbator__cpu_entry_begin(pal, NESTURBATOR_ENTRY_NMI);
        if (kind == 0u)
            pal->cpu.entry_next_action = 2u;
        (void)nesturbator__cpu_entry_action(pal);
        CHECK_EQ_U64(pal->apu.dmc.dma_pending, kind == 0u ? 1u : 0u);
        pal->cpu.entry_origin = NESTURBATOR_ENTRY_NONE;
    }
    for (unsigned kind = 0u; kind < 2u; ++kind) {
        ready_sync_fixture(pal);
        pal->ppu.mask = 0u;
        pal->ppu.oam_addr = 0u;
        pal->bus.oam_dma_pending = 1u;
        pal->bus.oam_dma_page = 0u;
        for (uint16_t i = 0u; i < 256u; ++i)
            pal->bus.ram[i] = oam_pattern(i);
        if (kind != 0u)
            (void)nesturbator__bus_read_sync(pal, 0x8000u);
        else
            (void)nesturbator__bus_read(pal, 0u);
        CHECK_EQ_U64(pal->apu.dmc.dma_pending, kind == 0u ? 1u : 0u);
        for (uint16_t i = 0u; i < 256u; ++i)
            CHECK_EQ_HEX(pal->ppu.oam[i], oam_pattern(i));
    }
done:
    nesturbator_destroy(pal);
    nesturbator_destroy(ntsc);
}

int main(void)
{
    test_pal_sync_dmc();
    test_ticks();
    test_mirror();
    test_open_bus();
    test_unmapped_write();
    test_external_internal_latch_4015();
    test_oam_dma_baseline();
    test_dmc_oam_overlap_interior();
    test_dmc_oam_overlap_terminal();
    test_dmc_fetch_split_decode();
    test_dmc_fetch_external_only();
    test_oam_activation_gate();
    test_oam_source_internal_latch();
    test_oam_source_4015_outside_parked_apubus();
    test_oam_mirror_values_reach_oam();
    test_unstable_stores_rdy();
    test_unstable_store_page_cross();
    test_unstable_store_halt_operand();
    test_halted_in_read_lifecycle();
    test_dma_landing_on_write_real_scheduler();
    test_dmc_oam_duration_sweep_real_scheduler();
    test_dma_abort_real_scheduler();
    test_dma_abort_implicit_real_scheduler();
    CHECK_DONE();
}
