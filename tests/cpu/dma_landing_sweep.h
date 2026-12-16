/* Owned CPU-executed oracle for AccuracyCoin's "DMA Landing on Write"
   (raw 0x26, so sub-check 9) at pin 6bee919529289c555803b612b8c9e4f7eaaeeabb.
   The guest is an owned re-implementation adapted from the diagnostic branch
   at commit a12a79a, not emulator source and not a committed ROM. It drives
   the production CPU and bus entry points so the real DMC request scheduler,
   enable delay and GET/PUT phase produce the answer. Nothing here injects
   counter, pulse_clock_phase, bits or buffer_empty to shape the result.

   The pinned sequence: a one-write-delayed DMC load halts on the put phase
   and costs the four-cycle put-halt form (dummy, alignment, memory get,
   resumed read). The sample GET is $FFC0 and its byte is 0, so the final
   $4000 read (the open bus) returns 0.

   A second machine runs test-local copies of src/bus.c and src/cpu.c with the
   same sources, so the oracle can prove the observed copy matches the linked
   production code and can apply a named wrong model: skipping the continuous
   silent eight-bit cycles. The wrong model must change the landing
   observation. [HWC.01 rev 23450; HWC.19; NES-HARDWARE-CPU-APU.md 2.2] */
#ifndef NESTURBATOR_TESTS_DMA_LANDING_SWEEP_H
#define NESTURBATOR_TESTS_DMA_LANDING_SWEEP_H

#include <stdint.h>
#include <string.h>

#include "internal.h"

/* ---- Test-local observed copies of the production bus and CPU ----
   Renaming the entry points keeps these definitions apart from the linked
   src/bus.c and src/cpu.c. The copy calls the linked apu.c, so only the bus
   seam and the named wrong model differ. */
uint8_t test_observed_bus_read_production(struct nesturbator *machine, uint16_t address);
uint8_t test_observed_bus_read_sync_production(struct nesturbator *machine, uint16_t address);
void test_observed_bus_write_production(struct nesturbator *machine, uint16_t address,
                                        uint8_t data);
void test_observed_apu_clock(struct nesturbator *machine, uint8_t dmc_sample_ready);
void test_observed_cpu_step(struct nesturbator *machine);
void test_observed_cpu_reset(struct nesturbator *machine);
void test_observed_cpu_entry_begin(struct nesturbator *machine,
                                   enum nesturbator_entry_origin origin);
uint8_t test_observed_cpu_entry_action(struct nesturbator *machine);
void test_observed_cpu_entry_drain(struct nesturbator *machine);

static uint8_t dma_landing_wrong_skip_silent;
static uint8_t dma_landing_wrong_immediate_sample;

void test_observed_apu_clock(struct nesturbator *machine, uint8_t dmc_sample_ready)
{
    struct nesturbator__dmc *dmc = &machine->apu.dmc;
    /* A silent eight-bit cycle starts when the counter reaches its output
       edge with no buffered byte. The wrong model leaves bits at zero, which
       is the pre-correction output unit. */
    uint8_t silent_start = (uint8_t)(dmc->bits == 0u && dmc->buffer_empty != 0u);
    nesturbator__apu_clock(machine,
                           dma_landing_wrong_immediate_sample != 0u ? 1u : dmc_sample_ready);
    if (dma_landing_wrong_skip_silent != 0u && silent_start != 0u)
        dmc->bits = 0u;
}

#define nesturbator__bus_read test_observed_bus_read_production
#define nesturbator__bus_read_sync test_observed_bus_read_sync_production
#define nesturbator__bus_write test_observed_bus_write_production
#define nesturbator__apu_clock test_observed_apu_clock
#include "../../src/bus.c"
#undef nesturbator__apu_clock
#undef nesturbator__bus_read
#undef nesturbator__bus_read_sync
#undef nesturbator__bus_write

/* The CPU copy calls these seams. A later test header can install a named
   wrong model for the OAM arbiter or the abort write rule without a second
   include of src/bus.c; with no hook installed the observed copy runs the
   linked production algorithm. */
static uint8_t (*test_observed_bus_read_hook)(struct nesturbator *machine, uint16_t address);
static void (*test_observed_bus_write_hook)(struct nesturbator *machine, uint16_t address,
                                            uint8_t data);

static uint8_t test_observed_bus_read(struct nesturbator *machine, uint16_t address)
{
    if (test_observed_bus_read_hook != NULL)
        return test_observed_bus_read_hook(machine, address);
    return test_observed_bus_read_production(machine, address);
}

static uint8_t test_observed_bus_read_sync(struct nesturbator *machine, uint16_t address)
{
    if (test_observed_bus_read_hook != NULL)
        return test_observed_bus_read_hook(machine, address);
    return test_observed_bus_read_sync_production(machine, address);
}

static void test_observed_bus_write(struct nesturbator *machine, uint16_t address, uint8_t data)
{
    if (test_observed_bus_write_hook != NULL) {
        test_observed_bus_write_hook(machine, address, data);
        return;
    }
    test_observed_bus_write_production(machine, address, data);
}
#define nesturbator__bus_read test_observed_bus_read
#define nesturbator__bus_read_sync test_observed_bus_read_sync
#define nesturbator__bus_write test_observed_bus_write
#define nesturbator__cpu_step test_observed_cpu_step
#define nesturbator__cpu_reset test_observed_cpu_reset
#define nesturbator__cpu_entry_begin test_observed_cpu_entry_begin
#define nesturbator__cpu_entry_action test_observed_cpu_entry_action
#define nesturbator__cpu_entry_drain test_observed_cpu_entry_drain
#include "../../src/cpu.c"
#undef nesturbator__cpu_entry_drain
#undef nesturbator__cpu_entry_action
#undef nesturbator__cpu_entry_begin
#undef nesturbator__cpu_reset
#undef nesturbator__cpu_step
#undef nesturbator__bus_write
#undef nesturbator__bus_read
#undef nesturbator__bus_read_sync

/* ---- The owned Test 9 guest ---- */
#define DMA_LANDING_IMAGE_SIZE (16u + 16384u + 8192u)

static uint8_t dma_landing_prg[16u * 1024u];
static uint16_t dma_landing_final_read;

static void dma_landing_put(uint16_t address, uint8_t value)
{
    dma_landing_prg[(size_t)(address - 0x8000u)] = value;
}

static void dma_landing_emit8(uint16_t *pc, uint8_t value)
{
    dma_landing_put((*pc)++, value);
}

static void dma_landing_emit16(uint16_t *pc, uint16_t value)
{
    dma_landing_emit8(pc, (uint8_t)value);
    dma_landing_emit8(pc, (uint8_t)(value >> 8));
}

static void dma_landing_emit_jsr(uint16_t *pc, uint16_t target)
{
    dma_landing_emit8(pc, 0x20u);
    dma_landing_emit16(pc, target);
}

static void dma_landing_emit_abs(uint16_t *pc, uint8_t opcode, uint16_t address)
{
    dma_landing_emit8(pc, opcode);
    dma_landing_emit16(pc, address);
}

static void dma_landing_emit_slide(uint16_t address, uint16_t total_cycles)
{
    uint16_t pc = address;
    uint16_t body_cycles = (uint16_t)(total_cycles - 12u); /* JSR and RTS */
    if ((body_cycles & 1u) != 0u) {
        dma_landing_emit8(&pc, 0x24u); /* BIT $00: three cycles, A is unchanged. */
        dma_landing_emit8(&pc, 0x00u);
        body_cycles = (uint16_t)(body_cycles - 3u);
    }
    while (body_cycles != 0u) {
        dma_landing_emit8(&pc, 0xEAu); /* NOP: two cycles. */
        body_cycles = (uint16_t)(body_cycles - 2u);
    }
    dma_landing_emit8(&pc, 0x60u);
}

static void dma_landing_emit_frame_irq_wait(uint16_t address)
{
    uint16_t pc = address;
    dma_landing_emit8(&pc, 0xA9u); /* The source helper resets $4017 before its delay. */
    dma_landing_emit8(&pc, 0u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4017u);
    dma_landing_emit_jsr(&pc, 0x8900u);
    dma_landing_emit8(&pc, 0x60u);
    pc = 0x8900u;
    dma_landing_emit8(&pc, 0xA0u); /* LDY #100 */
    dma_landing_emit8(&pc, 100u);
    uint16_t outer = pc;
    dma_landing_emit8(&pc, 0xA2u); /* LDX #58 */
    dma_landing_emit8(&pc, 58u);
    uint16_t inner = pc;
    dma_landing_emit8(&pc, 0xCAu); /* DEX */
    dma_landing_emit8(&pc, 0xD0u); /* BNE inner */
    uint16_t inner_operand = pc++;
    dma_landing_emit8(&pc, 0x88u); /* DEY */
    dma_landing_emit8(&pc, 0xD0u); /* BNE outer */
    uint16_t outer_operand = pc++;
    /* 29,601 loop cycles + 387 padding + JSR/RTS = exactly 30,000.
       There is no enabled DMA or NMI in this pre-sync delay. */
    dma_landing_emit8(&pc, 0x24u);
    dma_landing_emit8(&pc, 0u);
    for (unsigned i = 0u; i < 192u; ++i)
        dma_landing_emit8(&pc, 0xEAu);
    dma_landing_emit8(&pc, 0x60u); /* RTS */
    dma_landing_prg[(size_t)(inner_operand - 0x8000u)] = (uint8_t)(inner - (inner_operand + 1u));
    dma_landing_prg[(size_t)(outer_operand - 0x8000u)] = (uint8_t)(outer - (outer_operand + 1u));
}

static uint16_t dma_landing_emit_dmasync(void)
{
    const uint16_t base = 0x8200u;
    uint16_t pc = base;
    dma_landing_emit8(&pc, 0xA5u); /* LDA <result_DMCDMASync_PreTest */
    dma_landing_emit8(&pc, 0x12u);
    dma_landing_emit8(&pc, 0xF0u); /* BEQ open-bus self-test (not selected). */
    uint16_t first_beq_operand = pc++;
    dma_landing_emit8(&pc, 0xC9u); /* CMP #1 */
    dma_landing_emit8(&pc, 0x01u);
    dma_landing_emit8(&pc, 0xF0u); /* BEQ DMASync_TheGoodOne */
    uint16_t good_beq_operand = pc++;
    dma_landing_emit8(&pc, 0x4Cu); /* JMP unselected fallback. */
    uint16_t fallback_jmp_operand = pc;
    dma_landing_emit16(&pc, 0u);

    uint16_t good = pc;
    dma_landing_emit8(&pc, 0x85u); /* STA Copy_A ($13). */
    dma_landing_emit8(&pc, 0x13u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #$4F */
    dma_landing_emit8(&pc, 0x4Fu);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4010u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #0 */
    dma_landing_emit8(&pc, 0x00u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4011u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #$FF */
    dma_landing_emit8(&pc, 0xFFu);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4012u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #0 */
    dma_landing_emit8(&pc, 0x00u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4013u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #$10 */
    dma_landing_emit8(&pc, 0x10u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4015u);
    dma_landing_emit8(&pc, 0xEAu); /* NOP */
    dma_landing_emit8(&pc, 0xEAu); /* NOP */
    uint16_t loop = pc;
    dma_landing_emit_abs(&pc, 0xADu, 0x4000u); /* LDA open bus, wait for the DMC GET. */
    dma_landing_emit8(&pc, 0xD0u);             /* BNE loop */
    int16_t loop_delta = (int16_t)loop - (int16_t)(pc + 1u);
    dma_landing_emit8(&pc, (uint8_t)loop_delta);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #$0F: stop looping. */
    dma_landing_emit8(&pc, 0x0Fu);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4010u);
    dma_landing_emit8(&pc, 0xA5u); /* LDA $00 */
    dma_landing_emit8(&pc, 0x00u);
    dma_landing_emit_abs(&pc, 0xADu, 0x0013u); /* LDA Copy_A (absolute, four cycles). */
    dma_landing_emit8(&pc, 0x60u);             /* RTS */
    uint16_t fallback = pc;
    dma_landing_emit8(&pc, 0x85u); /* TEST_DoesTheDMAUpdateOpenBus: save A. */
    dma_landing_emit8(&pc, 0x13u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #$4F */
    dma_landing_emit8(&pc, 0x4Fu);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4010u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #0 */
    dma_landing_emit8(&pc, 0x00u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4011u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #$FF */
    dma_landing_emit8(&pc, 0xFFu);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4012u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #0 */
    dma_landing_emit8(&pc, 0x00u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4013u);
    dma_landing_emit8(&pc, 0xA9u); /* LDA #$10 */
    dma_landing_emit8(&pc, 0x10u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4015u);
    dma_landing_emit8(&pc, 0xA2u); /* LDX #0 */
    dma_landing_emit8(&pc, 0x00u);
    dma_landing_emit8(&pc, 0xA0u); /* LDY #0 */
    dma_landing_emit8(&pc, 0x00u);
    uint16_t open_bus_loop = pc;
    dma_landing_emit8(&pc, 0xCAu); /* DEX */
    dma_landing_emit8(&pc, 0xD0u); /* BNE loop post-decrement. */
    uint16_t x_branch_operand = pc++;
    dma_landing_emit8(&pc, 0x88u); /* DEY */
    dma_landing_emit8(&pc, 0xF0u); /* BEQ fail after all attempts. */
    uint16_t y_branch_operand = pc++;
    uint16_t loop_post_decrement = pc;
    dma_landing_emit_abs(&pc, 0xADu, 0x4000u);
    dma_landing_emit8(&pc, 0xD0u); /* BNE loop until DMA updates open bus. */
    uint16_t open_bus_branch_operand = pc++;
    dma_landing_emit_abs(&pc, 0xADu, 0x4000u);
    dma_landing_emit8(&pc, 0xF0u); /* BEQ fail if the next open-bus read is 0. */
    uint16_t verify_branch_operand = pc++;
    dma_landing_emit8(&pc, 0xA9u); /* LDA #1; store successful pre-test result. */
    dma_landing_emit8(&pc, 0x01u);
    dma_landing_emit8(&pc, 0x85u);
    dma_landing_emit8(&pc, 0x12u);
    dma_landing_emit8(&pc, 0x4Cu); /* JMP DMASync. */
    dma_landing_emit16(&pc, base);
    uint16_t fail = pc;
    dma_landing_emit8(&pc, 0xA9u); /* LDA #2; the unselected failure outcome. */
    dma_landing_emit8(&pc, 0x02u);
    dma_landing_emit8(&pc, 0x85u);
    dma_landing_emit8(&pc, 0x12u);
    dma_landing_emit8(&pc, 0x4Cu);
    dma_landing_emit16(&pc, base);

    dma_landing_prg[(size_t)(first_beq_operand - 0x8000u)] =
        (uint8_t)(fallback - (first_beq_operand + 1u));
    dma_landing_prg[(size_t)(good_beq_operand - 0x8000u)] =
        (uint8_t)(good - (good_beq_operand + 1u));
    dma_landing_prg[(size_t)(fallback_jmp_operand - 0x8000u)] = (uint8_t)fallback;
    dma_landing_prg[(size_t)(fallback_jmp_operand - 0x8000u + 1u)] = (uint8_t)(fallback >> 8);
    dma_landing_prg[(size_t)(x_branch_operand - 0x8000u)] =
        (uint8_t)(loop_post_decrement - (x_branch_operand + 1u));
    dma_landing_prg[(size_t)(y_branch_operand - 0x8000u)] =
        (uint8_t)(fail - (y_branch_operand + 1u));
    dma_landing_prg[(size_t)(open_bus_branch_operand - 0x8000u)] =
        (uint8_t)(open_bus_loop - (open_bus_branch_operand + 1u));
    dma_landing_prg[(size_t)(verify_branch_operand - 0x8000u)] =
        (uint8_t)(fail - (verify_branch_operand + 1u));
    return base;
}

static void dma_landing_emit_program(void)
{
    memset(dma_landing_prg, 0, sizeof dma_landing_prg);
    const uint16_t sync50 = 0x8100u;
    const uint16_t sync = dma_landing_emit_dmasync();
    const uint16_t slide50 = 0x8300u;
    const uint16_t slide350 = 0x8400u;
    const uint16_t slide422 = 0x8500u;
    const uint16_t slide432 = 0x8600u;
    const uint16_t slide409 = 0x8700u;
    const uint16_t frame_wait = 0x8800u;

    uint16_t pc = 0x8000u;
    /* Test 8's frame-IRQ/OAM/write sequence immediately before Test 9. The
       helper's 30,000-cycle delay has an independently checked duration. */
    dma_landing_emit8(&pc, 0xA9u);
    dma_landing_emit8(&pc, 0x00u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4015u); /* Disable DMC. */
    dma_landing_emit_jsr(&pc, frame_wait);
    dma_landing_emit8(&pc, 0xA9u);
    dma_landing_emit8(&pc, 0x10u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4014u); /* Align using OAM DMA. */
    dma_landing_emit8(&pc, 0xA5u);
    dma_landing_emit8(&pc, 0x00u); /* LDA $00, three cycles. */
    dma_landing_emit_abs(&pc, 0x8Du, 0x4015u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4015u);
    dma_landing_emit_abs(&pc, 0xADu, 0x4015u);
    dma_landing_emit8(&pc, 0x29u); /* AND #$40; preserve the source assertion. */
    dma_landing_emit8(&pc, 0x40u);
    dma_landing_emit8(&pc, 0xF0u); /* BEQ fail if frame IRQ was cleared. */
    uint16_t test8_fail_operand = pc++;
    dma_landing_emit8(&pc, 0xE6u); /* INC ErrorCode (RAM $11). */
    dma_landing_emit8(&pc, 0x11u);
    dma_landing_emit_jsr(&pc, sync50);
    dma_landing_emit_jsr(&pc, slide50);
    dma_landing_emit8(&pc, 0xA9u);
    dma_landing_emit8(&pc, 0x00u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4015u);
    dma_landing_emit_jsr(&pc, slide422);
    dma_landing_emit_jsr(&pc, slide432);
    dma_landing_emit8(&pc, 0xA9u);
    dma_landing_emit8(&pc, 0x4Fu);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4010u);
    dma_landing_emit8(&pc, 0xA9u);
    dma_landing_emit8(&pc, 0x10u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x4015u);
    dma_landing_emit_abs(&pc, 0x8Du, 0x5000u); /* the one write that delays the load */
    dma_landing_emit_jsr(&pc, slide409);
    dma_landing_final_read = pc;
    dma_landing_emit_abs(&pc, 0xADu, 0x4000u);
    dma_landing_emit8(&pc, 0xD0u); /* Pinned assertion: BNE on nonzero open bus fails. */
    uint16_t test9_fail_operand = pc++;
    uint16_t fail = pc;
    dma_landing_emit8(&pc, 0x02u); /* JAM is an observable stop for either failed assertion. */
    dma_landing_prg[(size_t)(test8_fail_operand - 0x8000u)] =
        (uint8_t)(fail - (test8_fail_operand + 1u));
    dma_landing_prg[(size_t)(test9_fail_operand - 0x8000u)] =
        (uint8_t)(fail - (test9_fail_operand + 1u));

    pc = frame_wait;
    dma_landing_emit_frame_irq_wait(frame_wait);
    dma_landing_emit_slide(slide50, 50u);
    dma_landing_emit_slide(slide350, 350u);
    dma_landing_emit_slide(slide422, 422u);
    dma_landing_emit_slide(slide432, 432u);
    dma_landing_emit_slide(slide409, 409u);
    pc = sync50;
    dma_landing_emit_jsr(&pc, sync);
    dma_landing_emit_jsr(&pc, slide350);
    dma_landing_emit8(&pc, 0x60u);
    /* The synchronized source samples $FFC0, which maps to this byte. */
    dma_landing_prg[0x3FC0u] = 0u;
}

static void dma_landing_make_image(uint8_t *image)
{
    memset(image, 0, DMA_LANDING_IMAGE_SIZE);
    memcpy(image, "NES\032", 4u);
    image[4] = 1u; /* 16 KiB PRG, mirrored */
    image[5] = 1u; /* 8 KiB CHR */
    memcpy(image + 16u, dma_landing_prg, sizeof dma_landing_prg);
    image[16u + 0x3FFCu] = 0x00u;
    image[16u + 0x3FFDu] = 0x80u;
}

struct dma_landing_result {
    uint8_t reached_final;
    uint8_t pretest_done;
    uint64_t wait_cycles;
    uint64_t steps;
    uint8_t load_halt_seen;
    uint8_t load_halt_phase;
    uint64_t load_halt_cycles;
    uint64_t final_cycles;
    uint8_t final_a;
    uint8_t dma_pending_after;
    uint8_t sample_buffer_after;
    uint16_t address_after;
    uint8_t open_bus_after;
    uint16_t remaining_after;
};

/* Run the guest through the linked production code, or through the
   test-local copies when use_observed is set. wrong_model selects the named
   wrong output-unit model in the observed copy; the linked copy ignores it. */
static void dma_landing_run(uint8_t use_observed, uint8_t wrong_model,
                            struct dma_landing_result *out)
{
    uint8_t image[DMA_LANDING_IMAGE_SIZE];
    nesturbator_config config;
    nesturbator *instance = NULL;
    struct nesturbator *nes;

    memset(out, 0, sizeof *out);
    dma_landing_emit_program();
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
    dma_landing_wrong_skip_silent = wrong_model;

    uint64_t wait_enter = 0u;
    uint8_t armed = 0u;
    while (nes->cpu.pc != dma_landing_final_read && out->steps < 1000000u) {
        if (nes->cpu.pc == 0x8800u)
            wait_enter = nes->cpu_cycle;
        if (nes->cpu.pc == 0x8008u && wait_enter != 0u)
            out->wait_cycles = nes->cpu_cycle - wait_enter;
        if (out->pretest_done == 0u && nes->cpu.pc == 0x8200u && nes->bus.ram[0x12u] == 1u)
            out->pretest_done = 1u;
        /* The one-write-delayed load is armed after the STA $5000 write; its
           halt lands on the first eligible read in the following slide. */
        if (nes->cpu.pc == 0x803cu)
            armed = 1u;
        uint8_t pending_before = nes->apu.dmc.dma_pending;
        uint8_t halt_phase_before = nes->apu.dmc.dma_halt_phase;
        uint8_t enable_delay_before = nes->apu.dmc.enable_delay;
        uint64_t tick_before = nes->ticks;
        if (use_observed != 0u)
            test_observed_cpu_step(nes);
        else
            nesturbator__cpu_step(nes);
        out->steps++;
        if (armed != 0u && out->load_halt_seen == 0u && pending_before != 0u &&
            enable_delay_before == 0u && nes->apu.dmc.dma_pending == 0u) {
            out->load_halt_seen = 1u;
            out->load_halt_phase = halt_phase_before;
            out->load_halt_cycles = (nes->ticks - tick_before) / 24u;
        }
        if (nes->cpu.pc == 0u)
            break;
    }
    out->reached_final = (uint8_t)(nes->cpu.pc == dma_landing_final_read);
    if (out->reached_final != 0u) {
        uint64_t before = nes->ticks;
        if (use_observed != 0u)
            test_observed_cpu_step(nes);
        else
            nesturbator__cpu_step(nes);
        out->final_cycles = (nes->ticks - before) / 24u;
        out->final_a = nes->cpu.a;
        out->dma_pending_after = nes->apu.dmc.dma_pending;
        out->sample_buffer_after = nes->apu.dmc.sample_buffer;
        out->address_after = nes->apu.dmc.address;
        out->open_bus_after = nes->bus.open_bus;
        out->remaining_after = nes->apu.dmc.remaining;
    }
    dma_landing_wrong_skip_silent = 0u;
    nesturbator_destroy(instance);
}

#endif /* NESTURBATOR_TESTS_DMA_LANDING_SWEEP_H */
