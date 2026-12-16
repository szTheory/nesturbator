/* Owned CPU-executed oracle for AccuracyCoin's "DMC DMA + OAM DMA"
   (raw 0x0a, so sub-check 2) at pin 6bee919529289c555803b612b8c9e4f7eaaeeabb.
   The guest is an owned re-implementation adapted from the diagnostic branch
   at commit a12a79a, not emulator source and not a committed ROM. It drives
   the production CPU and bus entry points so the real DMC request scheduler,
   output unit and GET/PUT phase produce the answer. Nothing here injects
   counter, pulse_clock_phase, bits or buffer_empty to shape the result.

   The pinned test runs 32 OAM transfers: sixteen with the DMC DMA near the
   start of the transfer, sixteen near the end. Each transfer's duration is
   measured with the pinned CalculateDMADuration method: an open-bus $4000
   read loop counts how late the next DMC fetch zeroes the bus. The answer key
   is 4,3,4,3,4,3,2,1,2,1,2,1,2,1,2,1,2,1,2,1,2,0,1,2,3,3,4,3,4,3,4,3.

   A named wrong model keeps the pre-correction arbiter: a locally started
   oam_get alternation and the (ticks/24)&1 half-cycle alignment. It is
   compiled in by default (DMA_OAM_SWEEP_WRONG_MODEL) and must fail the key.
   [HWC.01 rev 23450, "DMC DMA during OAM DMA"; HWC.19;
   NES-HARDWARE-CPU-APU.md 2.2] */
#ifndef NESTURBATOR_TESTS_DMA_OAM_DURATION_SWEEP_H
#define NESTURBATOR_TESTS_DMA_OAM_DURATION_SWEEP_H

#include <stdint.h>
#include <string.h>

#include "internal.h"

#ifndef DMA_OAM_SWEEP_WRONG_MODEL
#define DMA_OAM_SWEEP_WRONG_MODEL 1
#endif

/* ---- Addresses in the 16 KiB NROM image (mirrored at $8000 and $C000) ---- */
#define DMA_OAM_MAIN 0x8000u
#define DMA_OAM_SYNC 0x8200u
#define DMA_OAM_SYNC50 0x8400u
#define DMA_OAM_MINUS12 0x8500u
#define DMA_OAM_SLIDE500 0x8540u
#define DMA_OAM_SLIDE400 0x8543u
#define DMA_OAM_SLIDE64MA 0x8580u
#define DMA_OAM_SLIDE37PA 0x85A0u
#define DMA_OAM_WORD_SLIDE 0x8600u
#define DMA_OAM_DURATION 0x8700u
#define DMA_OAM_CYCLE_BEGIN 0x8740u
#define DMA_OAM_CYCLE_END 0x8780u
#define DMA_OAM_CHECK 0x87B0u
#define DMA_OAM_CLOCKS 0xFF00u
#define DMA_OAM_CSTABLE 0xFD00u

static uint16_t dma_oam_done_pc;

static const uint8_t dma_oam_key[32] = {
    4u, 3u, 4u, 3u, 4u, 3u, 2u, 1u, 2u, 1u, 2u, 1u, 2u, 1u, 2u, 1u,
    2u, 1u, 2u, 1u, 2u, 0u, 1u, 2u, 3u, 3u, 4u, 3u, 4u, 3u, 4u, 3u,
};

/* ---- Emitter helpers (reuse the landing sweep's owned PRG and emitters) ---- */
static void dma_oam_put(uint16_t address, uint8_t value)
{
    /* The 16 KiB NROM image mirrors over $8000-$FFFF; $FFC0 is offset $3FC0. */
    dma_landing_prg[(size_t)(address & 0x3fffu)] = value;
}

static void dma_oam_emit8(uint16_t *pc, uint8_t value)
{
    dma_landing_emit8(pc, value);
}

static void dma_oam_emit16(uint16_t *pc, uint16_t value)
{
    dma_landing_emit16(pc, value);
}

static void dma_oam_emit_jsr(uint16_t *pc, uint16_t target)
{
    dma_landing_emit_jsr(pc, target);
}

static void dma_oam_emit_abs(uint16_t *pc, uint8_t opcode, uint16_t address)
{
    dma_landing_emit_abs(pc, opcode, address);
}

static void dma_oam_emit_rel(uint16_t *pc, uint8_t opcode, uint16_t target)
{
    uint16_t operand;
    dma_oam_emit8(pc, opcode);
    operand = *pc;
    dma_oam_emit8(pc, 0u);
    dma_oam_put(operand, (uint8_t)(target - (uint16_t)(operand + 1u)));
}

/* The pinned Clockslide table: entering at $FF00 + (50 - n) wastes exactly n
   CPU cycles including the caller's JSR and the routine's RTS. */
static void dma_oam_emit_clock_table(void)
{
    uint16_t pc = DMA_OAM_CLOCKS;
    for (unsigned i = 0u; i < 35u; ++i)
        dma_oam_put(pc++, 0xc9u); /* Clockslide_50 through Clockslide_16. */
    dma_oam_put(pc++, 0xc5u);     /* Clockslide_15; $EA is its zero-page operand. */
    dma_oam_put(pc++, 0xeau);     /* Clockslide_14. */
    dma_oam_put(pc, 0x60u);       /* Clockslide_12. */
}

/* Clockslide_500/400/300/200/100 and the shared Clockslide_100Minus12. */
static void dma_oam_emit_clockslide500(void)
{
    const uint16_t minus12 = DMA_OAM_MINUS12;
    const uint16_t slide500 = DMA_OAM_SLIDE500;
    uint16_t pc = minus12;
    dma_oam_emit_jsr(&pc, (uint16_t)(DMA_OAM_CLOCKS + (50u - 26u)));
    dma_oam_emit_jsr(&pc, DMA_OAM_CLOCKS);
    dma_oam_emit8(&pc, 0x60u);

    pc = slide500;
    uint16_t hundred = (uint16_t)(slide500 + 12u);
    dma_oam_emit_jsr(&pc, hundred); /* Clockslide_500. */
    dma_oam_emit_jsr(&pc, hundred); /* Clockslide_400. */
    dma_oam_emit_jsr(&pc, hundred); /* Clockslide_300. */
    dma_oam_emit_jsr(&pc, hundred); /* Clockslide_200. */
    dma_oam_emit_jsr(&pc, minus12); /* Clockslide_100. */
    dma_oam_emit8(&pc, 0x60u);
}

/* Clockslide64_Minus_A and Clockslide37_Plus_A from the pinned phase slides. */
static void dma_oam_emit_phase_slides(void)
{
    uint16_t pc = DMA_OAM_SLIDE64MA;
    dma_oam_emit8(&pc, 0x85u); /* STA $00 */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0xa9u); /* LDA #$FF */
    dma_oam_emit8(&pc, 0xffu);
    dma_oam_emit8(&pc, 0x85u); /* STA $01 */
    dma_oam_emit8(&pc, 0x01u);
    dma_oam_emit8(&pc, 0x6cu); /* JMP ($0000): five cycles, matching the ROM. */
    dma_oam_emit16(&pc, 0u);

    pc = DMA_OAM_SLIDE37PA;
    dma_oam_emit8(&pc, 0x85u); /* STA $00 */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0xa9u); /* LDA #$FF */
    dma_oam_emit8(&pc, 0xffu);
    dma_oam_emit8(&pc, 0x85u); /* STA $01 */
    dma_oam_emit8(&pc, 0x01u);
    dma_oam_emit8(&pc, 0xa9u); /* LDA #36 */
    dma_oam_emit8(&pc, 36u);
    dma_oam_emit8(&pc, 0x38u); /* SEC */
    dma_oam_emit8(&pc, 0xe5u); /* SBC $00 */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0x85u); /* STA $00 */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0x6cu); /* JMP ($0000), five cycles. */
    dma_oam_emit16(&pc, 0u);
}

/* ClockslideFromWord, a verbatim timing shape from the pinned MIT test. */
static void dma_oam_emit_clockslide_from_word(uint16_t helper)
{
    uint16_t pc = helper;
    uint16_t cstable_sync;
    uint16_t csx_loop, csx_mid, cszy_loop, cszy_249, cszy_mid, cs94_loop;

    dma_oam_emit8(&pc, 0x85u); /* STA $FF */
    dma_oam_emit8(&pc, 0xffu);
    dma_oam_emit8(&pc, 0x84u); /* STY $FE */
    dma_oam_emit8(&pc, 0xfeu);
    dma_oam_emit8(&pc, 0x86u); /* STX $FD */
    dma_oam_emit8(&pc, 0xfdu);
    dma_oam_emit8(&pc, 0xbau);             /* TSX */
    dma_oam_emit8(&pc, 0x18u);             /* CLC */
    dma_oam_emit_abs(&pc, 0xbdu, 0x0101u); /* LDA $101,X */
    dma_oam_emit8(&pc, 0x85u);             /* STA $00 */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0x69u); /* ADC #2 */
    dma_oam_emit8(&pc, 0x02u);
    dma_oam_emit_abs(&pc, 0x9du, 0x0101u); /* STA $101,X */
    dma_oam_emit_abs(&pc, 0xbdu, 0x0102u); /* LDA $102,X */
    dma_oam_emit8(&pc, 0x85u);             /* STA $01 */
    dma_oam_emit8(&pc, 0x01u);
    dma_oam_emit8(&pc, 0x69u); /* ADC #0 */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit_abs(&pc, 0x9du, 0x0102u); /* STA $102,X */
    dma_oam_emit8(&pc, 0xa9u);             /* LDA #1 */
    dma_oam_emit8(&pc, 0x01u);
    dma_oam_emit8(&pc, 0x38u); /* SEC */
    dma_oam_emit8(&pc, 0xe5u); /* SBC $3C (IncorrectReturnAddressOffset). */
    dma_oam_emit8(&pc, 0x3cu);
    dma_oam_emit8(&pc, 0xa8u); /* TAY */
    dma_oam_emit8(&pc, 0xb1u); /* LDA ($00),Y */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0x85u); /* STA $20 */
    dma_oam_emit8(&pc, 0x20u);
    dma_oam_emit8(&pc, 0xc8u); /* INY */
    dma_oam_emit8(&pc, 0xb1u); /* LDA ($00),Y */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0x85u); /* STA $21 */
    dma_oam_emit8(&pc, 0x21u);
    dma_oam_emit8(&pc, 0xa5u); /* Page-cross compensation, verbatim timing shape. */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0xc9u);
    dma_oam_emit8(&pc, 0xffu);
    dma_oam_emit_rel(&pc, 0xd0u, (uint16_t)(pc + 2u));
    dma_oam_emit_rel(&pc, 0xd0u, (uint16_t)(pc + 2u));
    dma_oam_emit8(&pc, 0xc9u);
    dma_oam_emit8(&pc, 0xfeu);
    dma_oam_emit_rel(&pc, 0xd0u, (uint16_t)(pc + 2u));
    dma_oam_emit8(&pc, 0xa5u); /* LDA $20 */
    dma_oam_emit8(&pc, 0x20u);
    dma_oam_emit8(&pc, 0x29u); /* AND #$0F */
    dma_oam_emit8(&pc, 0x0fu);
    dma_oam_emit8(&pc, 0x49u); /* EOR #$0F */
    dma_oam_emit8(&pc, 0x0fu);
    dma_oam_emit8(&pc, 0x85u); /* STA $00 */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0xa9u); /* LDA #HIGH(CSTable) */
    dma_oam_emit8(&pc, (uint8_t)(DMA_OAM_CSTABLE >> 8));
    dma_oam_emit8(&pc, 0x85u); /* STA $01 */
    dma_oam_emit8(&pc, 0x01u);
    dma_oam_emit8(&pc, 0x6cu); /* JMP ($0000) */
    dma_oam_emit16(&pc, 0u);

    cstable_sync = pc;
    for (unsigned i = 0u; i < 14u; ++i)
        dma_oam_put((uint16_t)(DMA_OAM_CSTABLE + i), 0xc9u); /* CSTable bytes. */
    dma_oam_put((uint16_t)(DMA_OAM_CSTABLE + 14u), 0xc5u);
    dma_oam_put((uint16_t)(DMA_OAM_CSTABLE + 15u), 0xeau);
    dma_oam_put((uint16_t)(DMA_OAM_CSTABLE + 16u), 0x4cu);
    dma_oam_put((uint16_t)(DMA_OAM_CSTABLE + 17u), (uint8_t)cstable_sync);
    dma_oam_put((uint16_t)(DMA_OAM_CSTABLE + 18u), (uint8_t)(cstable_sync >> 8));

    dma_oam_emit8(&pc, 0xa5u); /* LDA $20 */
    dma_oam_emit8(&pc, 0x20u);
    dma_oam_emit8(&pc, 0x4au); /* LSR A, four times. */
    dma_oam_emit8(&pc, 0x4au);
    dma_oam_emit8(&pc, 0x4au);
    dma_oam_emit8(&pc, 0x4au);
    dma_oam_emit8(&pc, 0xaau); /* TAX */
    dma_oam_emit8(&pc, 0x4cu); /* JMP CSXMid */
    uint16_t csx_mid_jmp_operand = pc;
    dma_oam_emit16(&pc, 0u);
    csx_loop = pc;
    dma_oam_emit8(&pc, 0x08u); /* PHP */
    dma_oam_emit8(&pc, 0x28u); /* PLP */
    dma_oam_emit8(&pc, 0xeau); /* NOP */
    dma_oam_emit8(&pc, 0xeau); /* NOP */
    csx_mid = pc;
    dma_oam_emit8(&pc, 0xcau);              /* DEX */
    dma_oam_emit_rel(&pc, 0x10u, csx_loop); /* BPL CSXLoop */

    dma_oam_emit8(&pc, 0xa6u); /* LDX $21 */
    dma_oam_emit8(&pc, 0x21u);
    dma_oam_emit8(&pc, 0x4cu); /* JMP CSZYLoop_Mid */
    uint16_t cszy_mid_jmp_operand = pc;
    dma_oam_emit16(&pc, 0u);
    cszy_loop = pc;
    dma_oam_emit8(&pc, 0xa0u); /* LDY #49 */
    dma_oam_emit8(&pc, 49u);
    cszy_249 = pc;
    dma_oam_emit8(&pc, 0x88u);              /* DEY */
    dma_oam_emit_rel(&pc, 0xd0u, cszy_249); /* BNE CSWaste249Cy */
    dma_oam_emit8(&pc, 0xa5u);              /* LDA $00 */
    dma_oam_emit8(&pc, 0x00u);
    cszy_mid = pc;
    dma_oam_emit8(&pc, 0xcau);               /* DEX */
    dma_oam_emit8(&pc, 0xeau);               /* NOP */
    dma_oam_emit_rel(&pc, 0xd0u, cszy_loop); /* BNE CSZYLoop */

    dma_oam_emit8(&pc, 0xa2u); /* LDX #18 */
    dma_oam_emit8(&pc, 18u);
    cs94_loop = pc;
    dma_oam_emit8(&pc, 0xcau);               /* DEX */
    dma_oam_emit_rel(&pc, 0xd0u, cs94_loop); /* BNE CSWaste94Cy */
    dma_oam_emit8(&pc, 0xa5u);               /* LDA $00 */
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit8(&pc, 0xa6u); /* LDX $FD */
    dma_oam_emit8(&pc, 0xfdu);
    dma_oam_emit8(&pc, 0xa4u); /* LDY $FE */
    dma_oam_emit8(&pc, 0xfeu);
    dma_oam_emit8(&pc, 0xa5u); /* LDA $FF */
    dma_oam_emit8(&pc, 0xffu);
    dma_oam_emit8(&pc, 0x60u); /* RTS */

    dma_oam_put(csx_mid_jmp_operand, (uint8_t)csx_mid);
    dma_oam_put((uint16_t)(csx_mid_jmp_operand + 1u), (uint8_t)(csx_mid >> 8));
    dma_oam_put(cszy_mid_jmp_operand, (uint8_t)cszy_mid);
    dma_oam_put((uint16_t)(cszy_mid_jmp_operand + 1u), (uint8_t)(cszy_mid >> 8));
}

/* DMASync_50CyclesRemaining, CalculateDMADuration, CycleClockBegin/End and
   CheckDMATiming, matching the pinned test's measurement method. */
static void dma_oam_emit_measurement_helpers(void)
{
    const uint16_t sync50 = DMA_OAM_SYNC50;
    const uint16_t word_slide = DMA_OAM_WORD_SLIDE;
    const uint16_t clock500 = DMA_OAM_SLIDE500;
    const uint16_t duration = DMA_OAM_DURATION;
    const uint16_t cycle_begin = DMA_OAM_CYCLE_BEGIN;
    const uint16_t cycle_end = DMA_OAM_CYCLE_END;
    const uint16_t check_dma = DMA_OAM_CHECK;
    uint16_t pc;

    dma_oam_emit_clockslide500();
    dma_oam_emit_phase_slides();
    dma_oam_emit_clockslide_from_word(word_slide);

    pc = sync50;
    dma_oam_emit_jsr(&pc, DMA_OAM_SYNC);
    dma_oam_emit_jsr(&pc, word_slide);
    dma_oam_emit16(&pc, 350u);
    dma_oam_emit8(&pc, 0x60u);

    pc = duration;
    dma_oam_emit8(&pc, 0xa0u); /* LDY #0 */
    dma_oam_emit8(&pc, 0u);
    dma_oam_emit_jsr(&pc, (uint16_t)(DMA_OAM_CLOCKS + (50u - 45u)));
    uint16_t duration_loop = pc;
    dma_oam_emit_abs(&pc, 0xadu, 0x4000u); /* LDA $4000 */
    dma_oam_emit_rel(&pc, 0xf0u, 0u);      /* Patched to CalculateDMADuration_End. */
    uint16_t duration_end_operand = (uint16_t)(pc - 1u);
    dma_oam_emit_jsr(&pc, word_slide);
    dma_oam_emit16(&pc, 560u);
    dma_oam_emit8(&pc, 0xc8u);                   /* INY */
    dma_oam_emit_abs(&pc, 0x4cu, duration_loop); /* JMP CalculateDMADuration_Loop. */
    uint16_t duration_end = pc;
    dma_oam_emit8(&pc, 0x60u);
    dma_oam_put(duration_end_operand,
                (uint8_t)(duration_end - (uint16_t)(duration_end_operand + 1u)));

    pc = cycle_begin;
    dma_oam_emit_jsr(&pc, sync50);
    dma_oam_emit8(&pc, 0xa9u);
    dma_oam_emit8(&pc, 0x4eu);
    dma_oam_emit_abs(&pc, 0x8du, 0x4010u);
    dma_oam_emit_jsr(&pc, (uint16_t)(DMA_OAM_CLOCKS + (50u - 44u)));
    dma_oam_emit_jsr(&pc, clock500);
    dma_oam_emit_jsr(&pc, DMA_OAM_CLOCKS);
    dma_oam_emit_jsr(&pc, (uint16_t)(DMA_OAM_CLOCKS + (50u - 16u)));
    dma_oam_emit8(&pc, 0x60u);

    pc = cycle_end;
    dma_oam_emit8(&pc, 0x78u); /* SEI */
    dma_oam_emit_jsr(&pc, clock500);
    for (unsigned i = 0u; i < 4u; ++i)
        dma_oam_emit8(&pc, 0xeau); /* Four NOPs in the pinned helper. */
    dma_oam_emit_jsr(&pc, duration);
    dma_oam_emit8(&pc, 0x60u);

    pc = check_dma;
    dma_oam_emit_jsr(&pc, cycle_begin);
    dma_oam_emit8(&pc, 0xeau);
    dma_oam_emit8(&pc, 0xeau);
    dma_oam_emit_jsr(&pc, cycle_end);
    dma_oam_emit8(&pc, 0x60u);
}

/* The two pinned loops. Loop 1 places the DMC DMA near the start of the OAM
   transfer, loop 2 near the end (512 cycles removed from the pre-write
   slide). Each result is stored at $50,X or $60,X. */
static void dma_oam_emit_main(void)
{
    uint16_t pc = DMA_OAM_MAIN;
    uint16_t loop, operand;

    dma_oam_emit_jsr(&pc, DMA_OAM_CHECK);
    dma_oam_emit8(&pc, 0x84u); /* STY $70: CheckDMATiming result. */
    dma_oam_emit8(&pc, 0x70u);

    dma_oam_emit8(&pc, 0xa2u); /* LDX #0 */
    dma_oam_emit8(&pc, 0u);
    loop = pc;
    dma_oam_emit_jsr(&pc, DMA_OAM_SYNC50);
    dma_oam_emit8(&pc, 0xa9u);
    dma_oam_emit8(&pc, 0x4eu); /* LDA #$4E: loop, second fastest rate. */
    dma_oam_emit_abs(&pc, 0x8du, 0x4010u);
    dma_oam_emit_jsr(&pc, DMA_OAM_CLOCKS);    /* Clockslide_50. */
    dma_oam_emit_jsr(&pc, DMA_OAM_SLIDE500);  /* Clockslide_500. */
    dma_oam_emit8(&pc, 0x8au);                /* TXA */
    dma_oam_emit_jsr(&pc, DMA_OAM_SLIDE64MA); /* Clockslide64_Minus_A. */
    dma_oam_emit8(&pc, 0xeau);                /* NOP */
    dma_oam_emit8(&pc, 0xa9u);
    dma_oam_emit8(&pc, 0x02u);                /* LDA #2 */
    dma_oam_emit_abs(&pc, 0x8du, 0x4014u);    /* STA $4014 */
    dma_oam_emit8(&pc, 0x8au);                /* TXA */
    dma_oam_emit_jsr(&pc, DMA_OAM_SLIDE37PA); /* Clockslide37_Plus_A. */
    dma_oam_emit_jsr(&pc, DMA_OAM_SLIDE500);
    dma_oam_emit_jsr(&pc, (uint16_t)(DMA_OAM_CLOCKS + (50u - 29u)));
    dma_oam_emit8(&pc, 0xa5u);
    dma_oam_emit8(&pc, 0x00u); /* LDA $00 */
    dma_oam_emit_jsr(&pc, DMA_OAM_DURATION);
    dma_oam_emit8(&pc, 0x94u); /* STY $50,X */
    dma_oam_emit8(&pc, 0x50u);
    dma_oam_emit8(&pc, 0xe8u); /* INX */
    dma_oam_emit8(&pc, 0xe0u);
    dma_oam_emit8(&pc, 0x10u); /* CPX #$10 */
    dma_oam_emit8(&pc, 0xd0u); /* BNE loop1 */
    operand = pc;
    dma_oam_emit8(&pc, 0u);
    dma_oam_put(operand, (uint8_t)(loop - (uint16_t)(operand + 1u)));

    dma_oam_emit8(&pc, 0xa2u); /* LDX #0 */
    dma_oam_emit8(&pc, 0u);
    loop = pc;
    dma_oam_emit_jsr(&pc, DMA_OAM_SYNC50);
    dma_oam_emit8(&pc, 0xa9u);
    dma_oam_emit8(&pc, 0x4eu);
    dma_oam_emit_abs(&pc, 0x8du, 0x4010u);
    dma_oam_emit_jsr(&pc, (uint16_t)(DMA_OAM_CLOCKS + (50u - 40u))); /* Clockslide_40. */
    dma_oam_emit8(&pc, 0x8au);                                       /* TXA */
    dma_oam_emit_jsr(&pc, DMA_OAM_SLIDE64MA);
    dma_oam_emit8(&pc, 0xa9u);
    dma_oam_emit8(&pc, 0x02u);
    dma_oam_emit_abs(&pc, 0x8du, 0x4014u);
    dma_oam_emit8(&pc, 0x8au);
    dma_oam_emit_jsr(&pc, DMA_OAM_SLIDE37PA);
    dma_oam_emit_jsr(&pc, DMA_OAM_SLIDE400);
    dma_oam_emit_jsr(&pc, DMA_OAM_CLOCKS);
    dma_oam_emit_jsr(&pc, (uint16_t)(DMA_OAM_CLOCKS + (50u - 19u))); /* Clockslide_19. */
    dma_oam_emit8(&pc, 0xa5u);
    dma_oam_emit8(&pc, 0x00u);
    dma_oam_emit_jsr(&pc, DMA_OAM_DURATION);
    dma_oam_emit8(&pc, 0x94u); /* STY $60,X */
    dma_oam_emit8(&pc, 0x60u);
    dma_oam_emit8(&pc, 0xe8u);
    dma_oam_emit8(&pc, 0xe0u);
    dma_oam_emit8(&pc, 0x10u);
    dma_oam_emit8(&pc, 0xd0u);
    operand = pc;
    dma_oam_emit8(&pc, 0u);
    dma_oam_put(operand, (uint8_t)(loop - (uint16_t)(operand + 1u)));

    dma_oam_done_pc = pc;
    dma_oam_emit8(&pc, 0x02u); /* JAM: an observable stop after the sweep. */
}

static void dma_oam_emit_program(void)
{
    memset(dma_landing_prg, 0xeau, sizeof dma_landing_prg);
    dma_oam_emit_clock_table();
    dma_oam_emit_measurement_helpers();
    (void)dma_landing_emit_dmasync();
    dma_oam_emit_main();
    /* The synchronized source samples $FFC0 (PRG offset $3FC0), byte 0. */
    dma_oam_put(0xffc0u, 0u);
}

/* ---- Named wrong model: the pre-correction arbiter ----
   A locally started oam_get alternation plus the (ticks/24)&1 alignment.
   This is a test-local copy of the superseded src/bus.c implementation; the
   observed copy's production arbiter is used for the real-model run. */
#if DMA_OAM_SWEEP_WRONG_MODEL
static uint8_t dma_oam_wrong_arbiter(struct nesturbator *nes, uint8_t page, uint16_t halted_read)
{
    struct nesturbator__dmc *dmc = &nes->apu.dmc;
    enum oam_dmc_state { OAM_DMC_IDLE, OAM_DMC_DUMMY, OAM_DMC_ALIGN, OAM_DMC_GET };
    enum oam_dmc_state dmc_state = OAM_DMC_IDLE;
    uint8_t align = (uint8_t)(((nes->ticks / 24u) & 1u) == 0u);
    unsigned initial = 1u + (unsigned)align;
    uint16_t offset = 0u;
    uint8_t latched = 0u;
    uint8_t have_latched = 0u;
    uint8_t oam_get = 1u;
    uint8_t dmc_sample_ready = 1u;

    for (;;) {
        uint8_t phase = (uint8_t)(nes->bus.apu_get_put_phase ^ 1u);
        uint8_t halt = 0u;

        if (dmc_state == OAM_DMC_IDLE && dmc->dma_pending != 0u && dmc->enable_delay == 0u &&
            dmc->remaining != 0u && nes->cart.prg != NULL && phase == dmc->dma_halt_phase)
            halt = 1u;

        if (dmc_state == OAM_DMC_GET) {
            oam_dmc_get(nes, &dmc_sample_ready);
            if (initial == 0u)
                oam_get = 0u;
        } else if (initial != 0u) {
            (void)oam_bus_read(nes, halted_read, &dmc_sample_ready, 0u);
        } else if (oam_get != 0u) {
            if (have_latched == 0u && offset < 256u) {
                uint16_t source = (uint16_t)(((uint16_t)page << 8) | offset);
                latched = oam_bus_read(nes, source, &dmc_sample_ready, 1u);
                dma_register_activation(nes, halted_read, source, latched);
                have_latched = 1u;
                offset++;
            } else {
                (void)oam_bus_read(nes, halted_read, &dmc_sample_ready, 0u);
            }
            oam_get = 0u;
        } else {
            if (have_latched != 0u) {
                oam_bus_put(nes, latched, &dmc_sample_ready);
                have_latched = 0u;
            } else {
                (void)oam_bus_read(nes, halted_read, &dmc_sample_ready, 0u);
            }
            oam_get = 1u;
        }

        if (initial != 0u)
            initial--;

        if (halt != 0u) {
            dmc_state = OAM_DMC_DUMMY;
        } else if (dmc_state == OAM_DMC_DUMMY) {
            dmc_state = (uint8_t)((phase ^ 1u) == 1u) ? OAM_DMC_GET : OAM_DMC_ALIGN;
        } else if (dmc_state == OAM_DMC_ALIGN) {
            dmc_state = OAM_DMC_GET;
        } else if (dmc_state == OAM_DMC_GET) {
            dmc_state = OAM_DMC_IDLE;
        }

        if (offset == 256u && have_latched == 0u && dmc_state == OAM_DMC_IDLE)
            break;
    }
    return dmc_sample_ready;
}

static uint8_t dma_oam_wrong_bus_read(struct nesturbator *nes, uint16_t addr)
{
    uint8_t dmc_sample_ready = 1u;
    if (nes->bus.oam_dma_pending != 0u) {
        uint8_t page = nes->bus.oam_dma_page;
        nes->bus.oam_dma_pending = 0u;
        dmc_sample_ready = dma_oam_wrong_arbiter(nes, page, addr);
    }
    return bus_read_cycle(nes, addr, dmc_sample_ready, 0u);
}
#endif

/* ---- Harness ---- */
struct dma_oam_result {
    uint8_t reached_done;
    uint8_t check_dma_y;
    uint8_t pretest_done;
    uint8_t values[32];
    uint8_t first_mismatch; /* 0xff when the key matches */
    uint64_t steps;
    uint64_t cpu_cycles;
};

/* Run the guest through the linked production code, or through the test-local
   copies when use_observed is set. wrong_model installs the named wrong
   arbiter in the observed copy; the linked copy ignores it. */
static void dma_oam_run(uint8_t use_observed, uint8_t wrong_model, struct dma_oam_result *out)
{
    uint8_t image[DMA_LANDING_IMAGE_SIZE];
    nesturbator_config config;
    nesturbator *instance = NULL;
    struct nesturbator *nes;

    memset(out, 0, sizeof *out);
    out->first_mismatch = 0xffu;
    dma_oam_emit_program();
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
#if DMA_OAM_SWEEP_WRONG_MODEL
    test_observed_bus_read_hook =
        (use_observed != 0u && wrong_model != 0u) ? dma_oam_wrong_bus_read : NULL;
#else
    (void)wrong_model;
    test_observed_bus_read_hook = NULL;
#endif
    while (nes->cpu.pc != dma_oam_done_pc && out->steps < 5000000u) {
        if (use_observed != 0u)
            test_observed_cpu_step(nes);
        else
            nesturbator__cpu_step(nes);
        out->steps++;
        if (nes->cpu.pc == 0u || nes->cpu.jammed != 0u)
            break;
    }
    test_observed_bus_read_hook = NULL;
    out->reached_done = (uint8_t)(nes->cpu.pc == dma_oam_done_pc);
    out->check_dma_y = nes->bus.ram[0x70u];
    out->pretest_done = (uint8_t)(nes->bus.ram[0x12u] == 1u);
    for (unsigned i = 0u; i < 32u; ++i) {
        out->values[i] = nes->bus.ram[0x50u + i];
        if (out->values[i] != dma_oam_key[i] && out->first_mismatch == 0xffu)
            out->first_mismatch = (uint8_t)i;
    }
    out->cpu_cycles = nes->cpu_cycle;
    nesturbator_destroy(instance);
}

#endif /* NESTURBATOR_TESTS_DMA_OAM_DURATION_SWEEP_H */
