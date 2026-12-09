/* Owned CPU-executed oracle for AccuracyCoin's "Explicit DMA Abort"
   (raw 0x0a, so sub-check 2) at pin 6bee919529289c555803b612b8c9e4f7eaaeeabb.
   The guest is an owned re-implementation adapted from the diagnostic branch
   at commit a12a79a, not emulator source and not a committed ROM. It drives
   the production CPU and bus entry points so the real DMC request scheduler,
   output unit and GET/PUT phase produce the answer. Nothing here injects
   counter, pulse_clock_phase, bits, buffer_empty or abort_delay to shape the
   result; the only injected-state tests live in core.apu as mechanism controls.

   The pinned test disables the DMC reader through $4015 at sixteen successive
   phase offsets and measures each resulting DMA duration with the pinned
   CalculateDMADuration open-bus method. The answer key is
   4,4,4,4,4,4,3,4,1,1,0,0,0,0,0,0.

   Two named wrong models run through the same guest on a test-local copy of
   the production bus seam:
     (a) the superseded 32-02 rule that any write in the abort window cancels
         the countdown;
     (b) dropping the one-clock offset-7 PUT pre-arm so the disable leaves no
         ordinary reload.
   Each must fail the key at its own offset. [HWC.01 rev 23450, Bugs; HWC.19;
   NES-HARDWARE-CPU-APU.md 2.2] */
#ifndef NESTURBATOR_TESTS_DMA_ABORT_SWEEP_H
#define NESTURBATOR_TESTS_DMA_ABORT_SWEEP_H

#include <stdint.h>
#include <string.h>

#include "internal.h"

#ifndef DMA_ABORT_SWEEP_WRONG_MODELS
#define DMA_ABORT_SWEEP_WRONG_MODELS 1
#endif

static const uint8_t dma_abort_key[16] = {4u, 4u, 4u, 4u, 4u, 4u, 3u, 4u,
                                          1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u};

static uint16_t dma_abort_done_pc;
static uint16_t dma_abort_check_return_pc;

/* Emitters reuse the landing sweep's PRG and the OAM sweep's clock helpers.
   dma_oam_put masks the 16 KiB NROM mirror so the clock tables at $FD00/$FF00
   land in the same PRG bytes the real CPU sees. */

/* The pinned compare loop keeps the guest's post-sweep shape. The harness also
   reads the stored durations directly, so the key is checked independently. */
static void dma_abort_emit_compare_loop(uint16_t *pc)
{
    uint16_t loop;
    uint16_t operand;
    dma_oam_emit8(pc, 0xa2u); /* LDX #0 */
    dma_oam_emit8(pc, 0u);
    loop = *pc;
    dma_oam_emit8(pc, 0xb5u); /* LDA $50,X */
    dma_oam_emit8(pc, 0x50u);
    dma_oam_emit_abs(pc, 0xddu, 0xa000u); /* CMP $A000,X */
    dma_oam_emit8(pc, 0xeau);             /* Two-cycle stand-in for a passing BNE. */
    dma_oam_emit8(pc, 0xe8u);             /* INX */
    dma_oam_emit8(pc, 0xe0u);             /* CPX #$10 */
    dma_oam_emit8(pc, 0x10u);
    dma_oam_emit8(pc, 0xd0u); /* BNE loop */
    operand = *pc;
    dma_oam_emit8(pc, 0u);
    dma_oam_put(operand, (uint8_t)(loop - (uint16_t)(operand + 1u)));
}

/* Emit the pinned Explicit DMA Abort program. The DMASync routine, the
   clockslide helpers and the duration measurement live at the same addresses
   the OAM sweep already emitted. */
static uint16_t dma_abort_emit_program(void)
{
    uint16_t pc;
    uint16_t loop;
    uint16_t branch_operand;

    memset(dma_landing_prg, 0xeau, sizeof dma_landing_prg);
    dma_oam_emit_clock_table();
    (void)dma_landing_emit_dmasync();
    dma_oam_emit_measurement_helpers();
    for (unsigned i = 0u; i < 16u; ++i)
        dma_oam_put((uint16_t)(0xa000u + i), dma_abort_key[i]);

    /* Reset entry: run the real open-bus pretest, then the explicit sweep. */
    pc = 0x8000u;
    dma_oam_emit_jsr(&pc, 0x8200u);
    dma_oam_emit_abs(&pc, 0x4cu, 0x9000u);

    pc = 0x9000u;
    dma_oam_emit_jsr(&pc, 0x87b0u); /* CheckDMATiming. */
    dma_abort_check_return_pc = pc;
    dma_oam_emit8(&pc, 0xc0u); /* CPY #4 */
    dma_oam_emit8(&pc, 4u);
    dma_oam_emit8(&pc, 0xa2u); /* LDX #0 */
    dma_oam_emit8(&pc, 0u);
    loop = pc;
    dma_oam_emit_jsr(&pc, 0x8400u); /* DMASync_50CyclesRemaining. */
    dma_oam_emit8(&pc, 0xa9u);
    dma_oam_emit8(&pc, 0x4eu); /* LDA #$4E: loop, second-fastest rate. */
    dma_oam_emit_abs(&pc, 0x8du, 0x4010u);
    dma_oam_emit_jsr(&pc, 0xff00u); /* Clockslide_50. */
    dma_oam_emit_jsr(&pc, 0x8540u); /* Clockslide_500. */
    dma_oam_emit8(&pc, 0x8au);      /* TXA */
    dma_oam_emit_jsr(&pc, 0x8580u); /* Clockslide64_Minus_A. */
    dma_oam_emit8(&pc, 0xeau);      /* NOP */
    dma_oam_emit8(&pc, 0xa9u);      /* LDA #0 */
    dma_oam_emit8(&pc, 0u);
    dma_oam_emit_abs(&pc, 0x8du, 0x4015u); /* STA $4015: stop the reader. */
    dma_oam_emit8(&pc, 0x8au);             /* TXA */
    dma_oam_emit_jsr(&pc, 0x85a0u);        /* Clockslide37_Plus_A. */
    dma_oam_emit_jsr(&pc, 0x8540u);
    dma_oam_emit_jsr(&pc, (uint16_t)(0xff00u + 27u)); /* Clockslide_23. */
    dma_oam_emit8(&pc, 0xa5u);                        /* LDA $00 */
    dma_oam_emit8(&pc, 0u);
    dma_oam_emit8(&pc, 0xa9u); /* LDA #$10 */
    dma_oam_emit8(&pc, 0x10u);
    dma_oam_emit_abs(&pc, 0x8du, 0x4015u); /* STA $4015: re-enable. */
    dma_oam_emit_jsr(&pc, 0x8540u);
    dma_oam_emit_jsr(&pc, (uint16_t)(0xff00u + 35u)); /* Clockslide_15. */
    dma_oam_emit_jsr(&pc, 0x8700u);                   /* CalculateDMADuration. */
    dma_oam_emit8(&pc, 0x94u);                        /* STY $50,X */
    dma_oam_emit8(&pc, 0x50u);
    dma_oam_emit8(&pc, 0xe8u); /* INX */
    dma_oam_emit8(&pc, 0xe0u); /* CPX #$10 */
    dma_oam_emit8(&pc, 0x10u);
    dma_oam_emit8(&pc, 0xd0u); /* BNE loop */
    branch_operand = pc;
    dma_oam_emit8(&pc, 0u);
    dma_oam_put(branch_operand, (uint8_t)(loop - (uint16_t)(branch_operand + 1u)));
    dma_oam_emit8(&pc, 0xe6u); /* INC ErrorCode ($11). */
    dma_oam_emit8(&pc, 0x11u);
    dma_abort_emit_compare_loop(&pc);
    dma_abort_done_pc = pc;
    dma_oam_emit_abs(&pc, 0x4cu, dma_abort_done_pc); /* JMP done. */

    /* The synchronized source samples $FFC0, PRG offset $3FC0, byte 0. */
    dma_oam_put(0xffc0u, 0u);
    return 0x9000u;
}

#if DMA_ABORT_SWEEP_WRONG_MODELS
static uint8_t dma_abort_wrong_model; /* 1 any-write cancel, 2 no pre-arm, 3 uncond cancel */

/* Named wrong models at the write seam. The observed copy otherwise runs the
   linked production code, so each switch changes exactly one rule. */
static void dma_abort_wrong_bus_write(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    uint8_t before_abort = nes->apu.dmc.abort_delay;
    uint8_t before_pending = nes->apu.dmc.dma_pending;
    uint16_t before_remaining = nes->apu.dmc.remaining;
    uint8_t before_buffer_empty = nes->apu.dmc.buffer_empty;

    test_observed_bus_write_production(nes, addr, value);

    if (dma_abort_wrong_model == 1u) {
        /* Superseded 32-02 rule: any write in the window cancels the halt.
           The pinned explicit sweep places no CPU write inside the 2-3 clock
           window, so this probe is rejected by the corrected core.apu
           mechanism control rather than by the 16-entry key. */
        if (before_abort != 0u)
            nes->apu.dmc.abort_delay = 0u;
    } else if (dma_abort_wrong_model == 2u) {
        /* Drop the one-clock offset-7 PUT pre-arm. The disable has just
           zeroed the remaining count, so a full buffer and a post-clock GET
           phase identify the pre-armed request unambiguously. */
        if (addr == 0x4015u && (value & 0x10u) == 0u && before_pending == 0u &&
            before_remaining != 0u && before_buffer_empty == 0u &&
            nes->apu.pulse_clock_phase == 1u && nes->apu.dmc.dma_pending != 0u &&
            nes->apu.dmc.remaining == 0u)
            nes->apu.dmc.dma_pending = 0u;
    } else if (dma_abort_wrong_model == 3u) {
        /* Unconditional cancel: a reader stop discards every pending sample
           request, including one already armed. The pinned key rejects this
           at offset 6, where an armed GET load must still complete. */
        if (addr == 0x4015u && (value & 0x10u) == 0u)
            nes->apu.dmc.dma_pending = 0u;
    }
}
#endif

struct dma_abort_result {
    uint8_t reached_done;
    uint8_t check_dma_y;
    uint8_t pretest_done;
    uint8_t values[16];
    uint8_t first_mismatch; /* 0xff when the key matches */
    uint64_t steps;
    uint64_t cpu_cycles;
};

/* Run the guest through the linked production code, or through the test-local
   copies when use_observed is set. wrong_model installs a named wrong write
   rule in the observed copy; the linked copy ignores it. */
static void dma_abort_run(uint8_t use_observed, uint8_t wrong_model, struct dma_abort_result *out)
{
    uint8_t image[DMA_LANDING_IMAGE_SIZE];
    nesturbator_config config;
    nesturbator *instance = NULL;
    struct nesturbator *nes;

    memset(out, 0, sizeof *out);
    out->first_mismatch = 0xffu;
    dma_abort_emit_program();
    memset(&config, 0, sizeof config);
    config.size = (uint32_t)sizeof config;
    config.abi = NESTURBATOR_ABI_VERSION;
    if (nesturbator_create(&config, &instance) != NESTURBATOR_OK || instance == NULL)
        return;
    dma_landing_make_image(image);
    if (nesturbator_load_cartridge(instance, image, sizeof image) != NESTURBATOR_OK) {
        nesturbator_destroy(instance);
        return;
    }
    nes = (struct nesturbator *)instance;
#if DMA_ABORT_SWEEP_WRONG_MODELS
    dma_abort_wrong_model = wrong_model;
    test_observed_bus_write_hook =
        (use_observed != 0u && wrong_model != 0u) ? dma_abort_wrong_bus_write : NULL;
#else
    (void)wrong_model;
    test_observed_bus_write_hook = NULL;
#endif
    while (nes->cpu.pc != dma_abort_done_pc && out->steps < 5000000u) {
        if (nes->cpu.pc == dma_abort_check_return_pc && out->check_dma_y == 0u)
            out->check_dma_y = nes->cpu.y;
        if (use_observed != 0u)
            test_observed_cpu_step(nes);
        else
            nesturbator__cpu_step(nes);
        out->steps++;
        if (nes->cpu.pc == 0u || nes->cpu.jammed != 0u)
            break;
    }
#if DMA_ABORT_SWEEP_WRONG_MODELS
    test_observed_bus_write_hook = NULL;
    dma_abort_wrong_model = 0u;
#endif
    out->reached_done = (uint8_t)(nes->cpu.pc == dma_abort_done_pc);
    out->pretest_done = (uint8_t)(nes->bus.ram[0x12u] == 1u);
    for (unsigned i = 0u; i < 16u; ++i) {
        out->values[i] = nes->bus.ram[0x50u + i];
        if (out->values[i] != dma_abort_key[i] && out->first_mismatch == 0xffu)
            out->first_mismatch = (uint8_t)i;
    }
    out->cpu_cycles = nes->cpu_cycle;
    nesturbator_destroy(instance);
}

/* ---- Implicit DMA Abort (0x0a, sub-check 2): three non-looping sweeps ----
   The same pinned guest shape as the explicit sweep, but the reader is
   disabled and re-enabled with a non-looping one-byte sample (loops 1 and 2)
   or a looping one (loop 3), so the final fetch itself empties the remaining
   count and schedules the one-shot halt. The three pre-1990 answer keys pin
   the early-G ordering: a fresh byte is not visible to the immediately
   following output edge, so Loop3 offsets 8/9 are 0 rather than the later
   RP2A03G/H model's 4. The wrong-model switch forces the fresh byte visible
   at the immediate edge; it must first differ at Loop3 offset 8. [HWC.01 rev
   23450, Bugs; HWC.19; NES-HARDWARE-CPU-APU.md 2.2] */
static const uint8_t dma_abort_implicit_key[3][16] = {
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 1u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 4u, 4u, 4u, 4u, 4u, 4u},
};

/* The later RP2A03G/H profile the owned oracle must reject at offsets 8/9. */
static const uint8_t dma_abort_implicit_late_key[3][16] = {
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 4u, 4u, 1u, 1u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 4u, 4u, 1u, 0u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 4u, 4u, 4u, 4u, 4u, 4u, 4u, 4u},
};

static void dma_abort_emit_implicit_sweep(uint16_t *pc, unsigned kind)
{
    uint16_t loop;
    uint16_t branch_operand;
    uint16_t out = (uint16_t)(0x0500u + kind * 0x20u);

    dma_oam_emit8(pc, 0xa2u); /* LDX #0 */
    dma_oam_emit8(pc, 0u);
    loop = *pc;
    dma_oam_emit_jsr(pc, 0x8400u); /* DMASync_50CyclesRemaining. */
    dma_oam_emit8(pc, 0xa9u);      /* LDA #0; STA $4015: stop the reader. */
    dma_oam_emit8(pc, 0u);
    dma_oam_emit_abs(pc, 0x8du, 0x4015u);
    dma_oam_emit8(pc, 0xa9u); /* Loop 3 stays active; loops 1/2 do not loop. */
    dma_oam_emit8(pc, (uint8_t)(kind == 2u ? 0x4eu : 0x0eu));
    dma_oam_emit_abs(pc, 0x8du, 0x4010u);
    dma_oam_emit_jsr(pc, (uint16_t)(0xff00u + 6u)); /* Clockslide_44. */
    dma_oam_emit8(pc, 0x8au);                       /* TXA */
    dma_oam_emit_jsr(pc, 0x8580u);                  /* Clockslide64_Minus_A. */
    dma_oam_emit_jsr(pc, 0x8540u);                  /* Clockslide_500. */

    if (kind == 1u) {
        dma_oam_emit8(pc, 0xeau); /* NOP */
        dma_oam_emit8(pc, 0xa9u);
        dma_oam_emit8(pc, 0x10u);
        dma_oam_emit_abs(pc, 0x8du, 0x4015u); /* A one-cycle halt on a write is canceled. */
        dma_oam_emit8(pc, 0x8au);             /* TXA */
        dma_oam_emit_jsr(pc, 0x85a0u);        /* Clockslide37_Plus_A. */
        dma_oam_emit_jsr(pc, 0x8540u);
        dma_oam_emit_jsr(pc, (uint16_t)(0xff00u + 32u)); /* Clockslide_18. */
        dma_oam_emit8(pc, 0xa5u);                        /* LDA $00 */
        dma_oam_emit8(pc, 0u);
        dma_oam_emit8(pc, 0xa9u); /* LDA #$4E */
        dma_oam_emit8(pc, 0x4eu);
        dma_oam_emit_abs(pc, 0x8du, 0x4010u);
        dma_oam_emit8(pc, 0xa9u); /* LDA #$10 */
        dma_oam_emit8(pc, 0x10u);
        dma_oam_emit_abs(pc, 0x8du, 0x4015u);
        dma_oam_emit_jsr(pc, 0x8540u);
        dma_oam_emit_jsr(pc, (uint16_t)(0xff00u + 35u)); /* Clockslide_15. */
    } else {
        dma_oam_emit8(pc, 0xeau); /* NOP */
        dma_oam_emit8(pc, 0xa9u); /* LDA #$10 */
        dma_oam_emit8(pc, 0x10u);
        dma_oam_emit_abs(pc, 0x8du, 0x4015u);
        dma_oam_emit8(pc, 0xeau); /* Three NOPs before the re-alignment. */
        dma_oam_emit8(pc, 0xeau);
        dma_oam_emit8(pc, 0xeau);
        dma_oam_emit8(pc, 0x8au); /* TXA */
        dma_oam_emit_jsr(pc, 0x8540u);
        dma_oam_emit_jsr(pc, 0x85a0u);                   /* Clockslide37_Plus_A. */
        dma_oam_emit_jsr(pc, (uint16_t)(0xff00u + 27u)); /* Clockslide_23. */
        dma_oam_emit8(pc, 0xa5u);                        /* LDA $00 */
        dma_oam_emit8(pc, 0u);
        dma_oam_emit8(pc, 0xa9u); /* LDA #$4E */
        dma_oam_emit8(pc, 0x4eu);
        dma_oam_emit_abs(pc, 0x8du, 0x4010u);
        dma_oam_emit8(pc, 0xa9u); /* LDA #$10 */
        dma_oam_emit8(pc, 0x10u);
        dma_oam_emit_abs(pc, 0x8du, 0x4015u);
        dma_oam_emit_jsr(pc, 0x8540u);
        if (kind == 0u) {
            dma_oam_emit8(pc, 0xeau); /* Two NOPs before CalculateDMADuration. */
            dma_oam_emit8(pc, 0xeau);
        } else {
            dma_oam_emit8(pc, 0xa5u); /* LDA $00 */
            dma_oam_emit8(pc, 0u);
        }
    }

    dma_oam_emit_jsr(pc, 0x8700u);    /* CalculateDMADuration. */
    dma_oam_emit8(pc, 0x98u);         /* TYA */
    dma_oam_emit_abs(pc, 0x9du, out); /* STA out,X */
    dma_oam_emit8(pc, 0xe8u);         /* INX */
    dma_oam_emit8(pc, 0xe0u);
    dma_oam_emit8(pc, 0x10u); /* CPX #$10 */
    dma_oam_emit8(pc, 0xd0u); /* BNE loop */
    branch_operand = *pc;
    dma_oam_emit8(pc, 0u);
    dma_oam_put(branch_operand, (uint8_t)(loop - (uint16_t)(branch_operand + 1u)));
    dma_oam_emit8(pc, 0xe6u); /* INC ErrorCode ($11). */
    dma_oam_emit8(pc, 0x11u);
}

static uint16_t dma_abort_emit_implicit_program(void)
{
    uint16_t pc;

    memset(dma_landing_prg, 0xeau, sizeof dma_landing_prg);
    dma_oam_emit_clock_table();
    (void)dma_landing_emit_dmasync();
    dma_oam_emit_measurement_helpers();

    pc = 0x8000u;
    dma_oam_emit_jsr(&pc, 0x8200u);
    dma_oam_emit_abs(&pc, 0x4cu, 0x9000u);

    pc = 0x9000u;
    dma_oam_emit_jsr(&pc, 0x87b0u); /* CheckDMATiming. */
    dma_abort_check_return_pc = pc;
    dma_abort_emit_implicit_sweep(&pc, 0u);
    dma_abort_emit_implicit_sweep(&pc, 1u);
    dma_abort_emit_implicit_sweep(&pc, 2u);
    dma_abort_done_pc = pc;
    dma_oam_emit8(&pc, 0x02u); /* JAM: observable stop after the sweeps. */

    /* The synchronized source samples $FFC0, PRG offset $3FC0, byte 0. */
    dma_oam_put(0xffc0u, 0u);
    return 0x9000u;
}

struct dma_abort_implicit_result {
    uint8_t reached_done;
    uint8_t check_dma_y;
    uint8_t pretest_done;
    uint8_t values[3][16];
    uint8_t first_mismatch[3]; /* 0xff when that key matches */
    uint8_t late_selected;     /* 1 when any Loop offset 8/9 shows the later key */
    uint64_t steps;
    uint64_t cpu_cycles;
};

/* Run the three implicit sweeps through the linked production code, or through
   the test-local copies when use_observed is set. wrong_immediate installs the
   named wrong model that consumes a fresh byte at the immediate output edge;
   the linked copy ignores it. */
static void dma_abort_implicit_run(uint8_t use_observed, uint8_t wrong_immediate,
                                   struct dma_abort_implicit_result *out)
{
    uint8_t image[DMA_LANDING_IMAGE_SIZE];
    nesturbator_config config;
    nesturbator *instance = NULL;
    struct nesturbator *nes;

    memset(out, 0, sizeof *out);
    memset(out->first_mismatch, 0xff, sizeof out->first_mismatch);
    dma_abort_emit_implicit_program();
    memset(&config, 0, sizeof config);
    config.size = (uint32_t)sizeof config;
    config.abi = NESTURBATOR_ABI_VERSION;
    if (nesturbator_create(&config, &instance) != NESTURBATOR_OK || instance == NULL)
        return;
    dma_landing_make_image(image);
    if (nesturbator_load_cartridge(instance, image, sizeof image) != NESTURBATOR_OK) {
        nesturbator_destroy(instance);
        return;
    }
    nes = (struct nesturbator *)instance;
    dma_landing_wrong_immediate_sample = wrong_immediate;
    while (nes->cpu.pc != dma_abort_done_pc && out->steps < 12000000u) {
        if (nes->cpu.pc == dma_abort_check_return_pc && out->check_dma_y == 0u)
            out->check_dma_y = nes->cpu.y;
        if (use_observed != 0u)
            test_observed_cpu_step(nes);
        else
            nesturbator__cpu_step(nes);
        out->steps++;
        if (nes->cpu.pc == 0u || nes->cpu.jammed != 0u)
            break;
    }
    dma_landing_wrong_immediate_sample = 0u;
    out->reached_done = (uint8_t)(nes->cpu.pc == dma_abort_done_pc);
    out->pretest_done = (uint8_t)(nes->bus.ram[0x12u] == 1u);
    for (unsigned kind = 0u; kind < 3u; ++kind) {
        for (unsigned i = 0u; i < 16u; ++i) {
            uint8_t value = nes->bus.ram[0x0500u + kind * 0x20u + i];
            out->values[kind][i] = value;
            if (value != dma_abort_implicit_key[kind][i] && out->first_mismatch[kind] == 0xffu)
                out->first_mismatch[kind] = (uint8_t)i;
        }
    }
    for (unsigned kind = 0u; kind < 3u; ++kind) {
        if (out->values[kind][8] == dma_abort_implicit_late_key[kind][8] ||
            out->values[kind][9] == dma_abort_implicit_late_key[kind][9])
            out->late_selected = 1u;
    }
    out->cpu_cycles = nes->cpu_cycle;
    nesturbator_destroy(instance);
}

#endif /* NESTURBATOR_TESTS_DMA_ABORT_SWEEP_H */
