/* Synthetic secondary-OAM counter, overflow-latch and $2004 readback cases;
   no copyrighted ROM content. Expected values come from the pinned AccuracyCoin
   Frozen OAM2 Increment and Misaligned OAM2 Address assembly, HWP.18's decap
   analysis and the NESdev Wiki's sprite-evaluation description; each counter or
   readback case also checks the owned correct/wrong step model so removing the
   correction fails the case. */
#include <string.h>

#include "../check.h"
#include "../mmc2_fixture.h"
#include "internal.h"
#include "oam_eval_model.h"
#include "ppu_fixture.h"

static struct nesturbator nes;
static uint8_t chr[8192];

/* These cases switch rendering by assigning `nes.ppu.mask` directly. That skips the delayed
   $2001 landing where a rendering change arms OAM corruption (ppu.oam_corruption covers that),
   so no seed is ever pending here and the toggles across dots 64-66 below corrupt nothing. With a
   register write the seed would be the secondary-OAM address after the landing dot's step: 31 or
   0 at dots 63-64 (rows 31 and 0) and the rounded-up address at dots 65-66. */
static void setup(void)
{
    memset(&nes, 0, sizeof nes);
    memset(nes.ppu.oam, 0xff, sizeof nes.ppu.oam);
    memset(nes.ppu.secondary_oam, 0xff, sizeof nes.ppu.secondary_oam);
    memset(chr, 0, sizeof chr);
    nes.ppu.scanline = 0u;
    /* The PPU reads pattern data through the board's page map. */
    for (unsigned i = 0u; i < 8u; ++i)
        nes.map.chr_r[i] = chr + i * 1024u;
    nes.ppu.mask = 0x1eu; /* background, sprites and leftmost pixels */
    nes.ppu.palette[0] = 0x0fu;
    chr[16] = 0x80u; /* sprite tile 1, row 0 */
}

static void put_eight_in_range_sprites(void)
{
    for (uint16_t sprite = 0u; sprite < 8u; ++sprite)
        nes.ppu.oam[sprite * 4u] = 0u; /* Y 0 is in range for line 1 */
}

static void check_counter_step(struct oam2_step *correct, struct oam2_step *wrong, uint8_t addr,
                               uint8_t overflow)
{
    CHECK_EQ_U64(nes.ppu.oam2_addr, addr);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, overflow);
    CHECK_EQ_U64(nes.ppu.oam2_addr, correct->addr);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, correct->overflow);
    CHECK_EQ_U64(oam2_step_equal(*correct, *wrong), 0u);
}

/* Dots 257-264 are one fetch slot. The counter advances at offsets 0, 1, 2 and
   7 only, so after the slot it holds 4; the wrong step (every offset) holds 8. */
static void test_counter_advances_four_per_fetch_slot(void)
{
    setup();
    struct oam2_step correct = {0u, 0u};
    struct oam2_step wrong = {0u, 0u};
    for (unsigned offset = 0u; offset <= 7u; ++offset) {
        correct = oam2_correct_step(correct, offset);
        wrong = oam2_wrong_step(wrong, offset);
        nesturbator__ppu_run_until(&nes, (257u + offset) * 8u);
        CHECK_EQ_U64(nes.ppu.oam2_addr, correct.addr);
        CHECK_EQ_U64(nes.ppu.oam2_overflow, correct.overflow);
    }
    CHECK_EQ_U64(nes.ppu.oam2_addr, 4u);
    CHECK_EQ_U64(wrong.addr, 8u);
    CHECK_EQ_U64(oam2_step_equal(correct, wrong), 0u);
}

/* A full fetch (eight slots) advances 32 times, wraps to 0 and raises the
   latch. The wrong step wraps without ever latching, so its overflow differs. */
static void test_counter_wraps_and_latches_after_full_fetch(void)
{
    setup();
    struct oam2_step correct = {0u, 0u};
    struct oam2_step wrong = {0u, 0u};
    for (unsigned increment = 0u; increment < 32u; ++increment) {
        correct = oam2_correct_step(correct, 0u);
        wrong = oam2_wrong_step(wrong, 0u);
    }
    nesturbator__ppu_run_until(&nes, 320u * 8u);
    CHECK_EQ_U64(correct.addr, 0u);
    CHECK_EQ_U64(correct.overflow, 1u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, correct.addr);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, correct.overflow);
    CHECK_EQ_U64(oam2_step_equal(correct, wrong), 0u);
    CHECK_EQ_U64(wrong.overflow, 0u);
}

/* A latched counter does not advance; a step from 31 with the latch clear
   wraps and raises it. The wrong step keeps moving past the wrap. */
static void test_latched_counter_inhibits_increments(void)
{
    setup();
    nesturbator__ppu_run_until(&nes, 257u * 8u); /* reset to 0, then offset 0 -> 1 */
    nes.ppu.oam2_addr = 31u;
    nes.ppu.oam2_overflow = 0u;
    struct oam2_step correct = {31u, 0u};
    struct oam2_step wrong = {31u, 0u};
    correct = oam2_correct_step(correct, 1u);
    wrong = oam2_wrong_step(wrong, 1u);
    nesturbator__ppu_run_until(&nes, 258u * 8u);
    check_counter_step(&correct, &wrong, 0u, 1u);
    /* Offsets 2 and 7 attempt more steps; the latch inhibits them. */
    nesturbator__ppu_run_until(&nes, 264u * 8u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, 0u);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
}

/* Eight copied sprites are exactly 32 secondary-OAM writes: the counter wraps
   to 0 and raises the latch during evaluation, before the dot-255 clear. */
static void test_evaluation_wrap_latches_after_eight_sprites(void)
{
    setup();
    put_eight_in_range_sprites();
    struct oam2_step correct = {0u, 0u};
    struct oam2_step wrong = {0u, 0u};
    for (unsigned write = 0u; write < 32u; ++write) {
        correct = oam2_correct_step(correct, 0u);
        wrong = oam2_wrong_step(wrong, 0u);
    }
    nesturbator__ppu_run_until(&nes, 200u * 8u);
    CHECK_EQ_U64(nes.ppu.eval_count, 8u);
    CHECK_EQ_U64(correct.addr, 0u);
    CHECK_EQ_U64(correct.overflow, 1u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, correct.addr);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, correct.overflow);
    CHECK_EQ_U64(oam2_step_equal(correct, wrong), 0u);
}

/* Only the address resets at the evaluation start and dot 257; the latch
   survives both when its clear dots were missed. */
static void test_latch_survives_evaluation_start(void)
{
    setup();
    nes.ppu.mask = 0u;
    nes.ppu.oam2_overflow = 1u;
    nesturbator__ppu_run_until(&nes, 64u * 8u); /* dot 63 missed: rendering off */
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
    nes.ppu.oam2_addr = 0x1fu;
    nes.ppu.mask = 0x1eu;
    nesturbator__ppu_run_until(&nes, 66u * 8u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, 0u); /* address reset at dot 65 */
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
}

static void test_latch_survives_dot_257(void)
{
    setup();
    nes.ppu.mask = 0u;
    nes.ppu.oam2_overflow = 1u;
    nesturbator__ppu_run_until(&nes, 256u * 8u); /* dots 63 and 255 missed */
    nes.ppu.oam2_addr = 0x1fu;
    nes.ppu.mask = 0x1eu;
    nesturbator__ppu_run_until(&nes, 257u * 8u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, 0u); /* reset, and the latch inhibits offset 0 */
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
}

static void test_counter_resets_at_evaluation_start(void)
{
    setup();
    nes.ppu.oam2_addr = 0x1fu;
    nesturbator__ppu_run_until(&nes, 65u * 8u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, 0u);
}

static void test_counter_resets_at_dot_257(void)
{
    setup();
    nesturbator__ppu_run_until(&nes, 256u * 8u);
    nes.ppu.oam2_addr = 0x1fu;
    nesturbator__ppu_run_until(&nes, 257u * 8u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, 1u); /* not continued from 31 */
}

/* The latch clears at dots 63, 255 and 339 only while rendering is enabled. */
static void test_latch_clears_on_dot_63(void)
{
    setup();
    nes.ppu.oam2_overflow = 1u;
    nesturbator__ppu_run_until(&nes, 63u * 8u);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 0u);
}

static void test_latch_clears_on_dot_255(void)
{
    setup();
    nesturbator__ppu_run_until(&nes, 200u * 8u); /* past the dot-63 clear */
    nes.ppu.oam2_overflow = 1u;
    nesturbator__ppu_run_until(&nes, 255u * 8u);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 0u);
}

static void test_latch_clears_on_dot_339(void)
{
    setup();
    nesturbator__ppu_run_until(&nes, 300u * 8u);
    nes.ppu.oam2_overflow = 1u;
    nesturbator__ppu_run_until(&nes, 339u * 8u);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 0u);
}

static void test_latch_survives_disabled_dots(void)
{
    setup();
    nes.ppu.mask = 0u;
    nes.ppu.oam2_overflow = 1u;
    nesturbator__ppu_run_until(&nes, 341u * 8u); /* one whole line, rendering off */
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
}

/* With the latch set every fetch field reads OAM2[0]; the same slots without
   the latch read their own bytes. */
static void test_latched_fetch_reads_index_zero(void)
{
    setup();
    nesturbator__ppu_run_until(&nes, 256u * 8u); /* evaluation clears OAM2 */
    nes.ppu.secondary_oam[0] = 0x00u;            /* Y */
    nes.ppu.secondary_oam[1] = 0x01u;            /* tile */
    nes.ppu.secondary_oam[2] = 0x02u;            /* attr */
    nes.ppu.secondary_oam[3] = 0x03u;            /* X */
    nes.ppu.secondary_oam[4] = 0x00u;
    nes.ppu.secondary_oam[5] = 0x02u;
    nes.ppu.secondary_oam[6] = 0x04u;
    nes.ppu.secondary_oam[7] = 0x06u;
    nes.ppu.eval_count = 8u;
    nes.ppu.oam2_addr = 0u;
    nes.ppu.oam2_overflow = 1u;
    nesturbator__ppu_run_until(&nes, 272u * 8u);         /* slot 1 fetch complete */
    CHECK_EQ_U64(nes.ppu.sprite_attr[1], 0x00u);         /* OAM2[0], not OAM2[6] */
    CHECK_EQ_U64((nes.ppu.spr_cnt >> 8) & 0xffu, 0x00u); /* lane 1 X: OAM2[0], not OAM2[7] */
    CHECK_EQ_U64(nes.ppu.oam2_addr, 0u);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
}

static void test_unlatched_fetch_reads_own_slot(void)
{
    setup();
    nesturbator__ppu_run_until(&nes, 256u * 8u); /* evaluation clears OAM2 */
    nes.ppu.secondary_oam[0] = 0x00u;
    nes.ppu.secondary_oam[1] = 0x01u;
    nes.ppu.secondary_oam[2] = 0x02u;
    nes.ppu.secondary_oam[3] = 0x03u;
    nes.ppu.secondary_oam[4] = 0x00u;
    nes.ppu.secondary_oam[5] = 0x02u;
    nes.ppu.secondary_oam[6] = 0x04u;
    nes.ppu.secondary_oam[7] = 0x06u;
    nes.ppu.eval_count = 8u;
    nesturbator__ppu_run_until(&nes, 272u * 8u);
    CHECK_EQ_U64(nes.ppu.sprite_attr[1], 0x04u);
    CHECK_EQ_U64((nes.ppu.spr_cnt >> 8) & 0xffu, 0x06u); /* lane 1 holds its X */
}

/* Dots 321-340 read the secondary-OAM byte at the current address. */
static void test_readback_returns_oam2_byte_in_window(void)
{
    setup();
    nesturbator__ppu_run_until(&nes, 324u * 8u);
    nes.ppu.oam_addr = 0x05u;
    nes.ppu.oam[0x05u] = 0xaau;
    nes.ppu.eval_count = 8u;
    nes.ppu.secondary_oam[0] = 0xaau;
    nes.ppu.secondary_oam[24] = 0x06u;
    nes.ppu.oam2_addr = 24u;
    uint8_t value = nesturbator__ppu_register_read(&nes, 0x2004u);
    uint8_t correct = oam2_readback_correct(nes.ppu.secondary_oam, 24u);
    uint8_t wrong = oam2_readback_wrong(nes.ppu.secondary_oam, 24u);
    CHECK_EQ_U64(value, correct);
    CHECK_EQ_U64(correct, 0x06u);
    CHECK_EQ_U64(correct != wrong, 1u);
}

/* Dot 320 and the next line's dot 0 also show secondary OAM while rendering:
   dot 320 is the last dot of slot 7's fetch and dot 0 reads at the secondary-OAM
   address. An earlier form of this case expected primary OAM there, which the
   NESdev Wiki's per-dot description does not allow. With rendering off both
   dots read primary OAM. Wrong: primary OAM while rendering. */
static void test_readback_at_window_edges(void)
{
    setup();
    nes.ppu.oam[0x05u] = 0x77u;
    nesturbator__ppu_run_until(&nes, 319u * 8u);
    nes.ppu.secondary_oam[31] = 0x06u; /* slot 7's X, fetched on dot 320 */
    nesturbator__ppu_run_until(&nes, 320u * 8u);
    nes.ppu.oam_addr = 0x05u; /* the fetch interval resets OAMADDR to 0 */
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0x06u);
    nes.ppu.mask = 0u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0x77u);
    nes.ppu.mask = 0x1eu;
    /* Dot 341 has wrapped to line 1 dot 0. */
    nesturbator__ppu_run_until(&nes, 341u * 8u);
    nes.ppu.oam_addr = 0x05u;
    nes.ppu.oam2_addr = 24u;
    nes.ppu.secondary_oam[24] = 0x08u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0x08u);
    nes.ppu.mask = 0u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0x77u);
}

/* A CPU read cycle during dots 1-64 of a rendering line returns $FF. Wrong:
   primary OAM at OAMADDR, which holds a different marker. [NESdev Wiki, PPU
   sprite evaluation] */
static void test_cpu_read_during_clear_returns_ff(void)
{
    struct nesturbator *cpu = ppu_fixture_load(0u, 0u);
    cpu->ppu.mask = 0x1eu;
    cpu->ppu.mask_pending = cpu->ppu.mask;
    cpu->ppu.mask_delay = 0u;
    ppu_fixture_step_to(cpu, NULL, 100u, 10u);
    cpu->ticks = cpu->ppu.ppu_ticks; /* the CPU cycle starts where the PPU stands */
    cpu->ppu.oam_addr = 0u;
    cpu->ppu.oam[0] = 0x5au;
    CHECK_EQ_U64(nesturbator__bus_read(cpu, 0x2004u), 0xffu);
    CHECK(cpu->ppu.dot > 10u && cpu->ppu.dot <= 64u);
    ppu_fixture_free(cpu);
}

/* The OAM2 overflow latch is distinct from the $2002 sprite-overflow bit. */
static void test_overflow_latch_distinct_from_2002(void)
{
    setup();
    nes.ppu.status = 0u;
    nes.ppu.oam2_overflow = 1u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2002u) & 0x20u, 0u);
    nes.ppu.status = 0x20u;
    nes.ppu.oam2_overflow = 0u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2002u) & 0x20u, 0x20u);
}

/* Bounded Row 3 diagnostic cutpoint. With no selected sprite (eval_count 0),
   OAM2 address 0, rendering active at dot 324 and sprite 63's Y at OAM[252],
   OAM2[0] holds that Y, written on the miss, and the readback returns it
   ($5A). The wrong model (no write on a miss) leaves $FF there. */
static void test_empty_slot_readback_cutpoint(void)
{
    setup();
    nes.ppu.oam[252] = 0x5au;
    nesturbator__ppu_run_until(&nes, 324u * 8u);
    CHECK_EQ_U64(nes.ppu.eval_count, 0u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, 0u);
    CHECK_EQ_U64(nes.ppu.secondary_oam[0], 0x5au);
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0x5au);
}

/* Disabling rendering mid-line leaves secondary OAM, eval_count and the
   overflow latch intact, so a re-enable before the next fetch reads the
   preserved slots. [AccuracyCoin Frozen OAM2 Increment, test 2] */
static void test_disabled_line_preserves_oam2_and_latch(void)
{
    setup();
    put_eight_in_range_sprites();
    nesturbator__ppu_run_until(&nes, 200u * 8u); /* evaluation complete */
    CHECK_EQ_U64(nes.ppu.eval_count, 8u);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
    nes.ppu.mask = 0u;
    nesturbator__ppu_run_until(&nes, (341u + 255u) * 8u); /* line 1 dot 255 */
    CHECK_EQ_U64(nes.ppu.eval_count, 8u);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
    CHECK_EQ_U64(nes.ppu.secondary_oam[0], 0u);
    nes.ppu.mask = 0x1eu;
    nesturbator__ppu_run_until(&nes, (341u + 257u) * 8u);
    /* The eight slots stay filled: lane 0 holds the X of the frozen index 0. */
    CHECK_EQ_U64(nes.ppu.spr_cnt & 0xffu, nes.ppu.secondary_oam[0]);
}

/* An OAM attribute byte (oam_addr & 3 == 2) reads bits 2-4 as zero, so a value
   written there reads back masked; the non-attribute bytes are not masked.
   [AccuracyCoin TEST_APURegActivation, test 6; NESdev Wiki, PPU OAM] */
static void test_attribute_byte_readback_mask(void)
{
    setup();
    nes.ppu.mask = 0u; /* rendering off: the primary OAM path */
    memset(nes.ppu.oam, 0xff, sizeof nes.ppu.oam);
    nes.ppu.oam_addr = 0x02u; /* first sprite's attribute byte */
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0xe3u);
    nes.ppu.oam_addr = 0x06u; /* second sprite's attribute byte */
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0xe3u);
    /* Y, tile and X bytes read back unmasked. */
    nes.ppu.oam_addr = 0x00u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0xffu);
    nes.ppu.oam_addr = 0x03u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0xffu);
}

/* ---- Secondary OAM, dot by dot ----
   Expected values come from the NESdev Wiki pages "PPU sprite evaluation",
   "PPU rendering" and "PPU OAM"; each case names the wrong model it rejects.
   setup() leaves the PPU at dot 0, so run_dots(n) reaches dot n of the line
   set afterwards (341 dots a line). The rules apply on every rendering line,
   so most cases also run on visible lines. Plan 41-03: the pre-render line 261 neither
   clears nor evaluates, so these cases no longer run there; its own rules are in
   test_scanline0.c. */

static void run_dots(unsigned dots)
{
    nesturbator__ppu_run_until(&nes, (uint64_t)dots * 8u);
}

static void setup_line(uint16_t scanline, uint8_t fill)
{
    setup();
    nes.ppu.scanline = scanline;
    memset(nes.ppu.oam, fill, sizeof nes.ppu.oam);
}

/* A Y in range for the line being prepared. */
static uint8_t in_range_y(uint16_t scanline)
{
    return (uint8_t)scanline;
}

/* Secondary OAM is cleared on the even dots 2-64, so rendering turned off at
   dot 32 leaves the second half. Wrong: one clear at dot 65. */
static void test_clear_is_byte_by_byte(uint16_t scanline)
{
    setup_line(scanline, 0x50u);
    memset(nes.ppu.secondary_oam, 0x11, sizeof nes.ppu.secondary_oam);
    run_dots(32u);
    nes.ppu.mask = 0u;
    run_dots(256u);
    for (unsigned i = 0u; i < 32u; ++i)
        CHECK_EQ_U64(nes.ppu.secondary_oam[i], i < 16u ? 0xffu : 0x11u);
}

/* A missed Y is written at the secondary-OAM address, which does not advance,
   so OAM2[0] ends with sprite 63's Y. Wrong: no write, OAM2[0] stays $FF. */
static void test_missed_y_is_left_in_oam2(uint16_t scanline)
{
    setup_line(scanline, 0x50u);
    nes.ppu.oam[252] = 0x5au;
    run_dots(256u);
    CHECK_EQ_U64(nes.ppu.eval_count, 0u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, 0u);
    CHECK_EQ_U64(nes.ppu.secondary_oam[0], 0x5au);
}

/* After entry 63 the walk goes on from entry 0 with m = 0: nothing is written
   or flagged, and the even dot reads secondary OAM at its address (8 with two
   sprites found). Two 8-dot copies and 62 two-dot misses end on dot 204.
   Wrong: the walk stops at 64 and the latch keeps its last value. */
static void test_done_state_walks_on_without_writing(uint16_t scanline)
{
    uint8_t before[32];
    setup_line(scanline, 0x50u);
    nes.ppu.oam[0] = in_range_y(scanline);
    nes.ppu.oam[4] = in_range_y(scanline);
    run_dots(204u);
    CHECK_EQ_U64(nes.ppu.eval_count, 2u);
    CHECK_EQ_U64(nes.ppu.eval_done, 1u);
    CHECK_EQ_U64(nes.ppu.eval_n, 0u);
    CHECK_EQ_U64(nes.ppu.secondary_oam[8], 0x50u);
    memcpy(before, nes.ppu.secondary_oam, sizeof before);
    for (unsigned entry = 0u; entry < 3u; ++entry) {
        run_dots(205u + 2u * entry);
        CHECK_EQ_U64(nes.ppu.eval_latch, nes.ppu.oam[entry * 4u]);
        run_dots(206u + 2u * entry);
        CHECK_EQ_U64(nes.ppu.eval_latch, before[8]);
        CHECK_EQ_U64(nes.ppu.eval_n, entry + 1u);
        CHECK_EQ_U64(nes.ppu.eval_m, 0u);
    }
    CHECK_EQ_U64(memcmp(before, nes.ppu.secondary_oam, sizeof before), 0u);
    CHECK_EQ_U64(nes.ppu.eval_count, 2u);
    CHECK_EQ_U64(nes.ppu.status & 0x20u, 0u);
}

/* Attribute bits 2-4 do not exist, so the byte reaches secondary OAM without
   them. Wrong: $FF. */
static void test_attribute_is_masked_into_oam2(uint16_t scanline)
{
    setup_line(scanline, 0x50u);
    nes.ppu.oam[0] = in_range_y(scanline);
    nes.ppu.oam[2] = 0xffu;
    run_dots(256u);
    CHECK_EQ_U64(nes.ppu.secondary_oam[2], 0xe3u);
}

/* The third read after the ninth sprite ($28) realigns when it is out of
   range: the address becomes (address + 1) & $FC. This is an ASSUMPTION, not a
   documented rule: it applies the copied-X-byte rule of AccuracyCoin.asm
   (commit 6bee919, line 7574) by analogy, with lines 2324-2326 saying only
   that the walk continues normally after the ninth object; neither line, nor
   NESdev, states it for this read. Wrong: plain +1 in both cases. */
static void test_third_overflow_read_realigns_when_out_of_range(void)
{
    for (unsigned in_range = 0u; in_range < 2u; ++in_range) {
        setup_line(0u, 0xffu);
        put_eight_in_range_sprites();
        nes.ppu.oam[0x25u] = 0u;
        nes.ppu.oam[0x28u] = in_range != 0u ? 0u : 0xffu;
        run_dots(138u);
        CHECK_EQ_U64(nes.ppu.eval_done, 1u);
        CHECK_EQ_U64(nes.ppu.eval_n, 10u);
        CHECK_EQ_U64(nes.ppu.eval_m, in_range);
    }
}

/* A stale third-read state sets the flag only with rendering on, and never on
   pre-render. Wrong: the flag check runs before the rendering test. */
static void test_disabled_line_sets_no_overflow(uint16_t scanline)
{
    for (unsigned on = 0u; on < 2u; ++on) {
        setup_line(scanline, 0xffu);
        nes.ppu.mask = on != 0u ? 0x1eu : 0u;
        nes.ppu.eval_remaining = 3u;
        nes.ppu.eval_count = 8u;
        nes.ppu.eval_n = 9u;
        nes.ppu.dot = 128u;
        run_dots(1u);
        CHECK_EQ_U64(nes.ppu.status & 0x20u, on != 0u ? 0x20u : 0u);
    }
}

/* Rendering off at dot 65 only, then on: evaluation continues from the state
   the clear left and tests each Y against the current line. What hardware does
   here is undocumented; keeping the state is the model's choice. The dot-66
   compare sees the old latch ($50, a miss), so sprite 1 is found on dot 68.
   Wrong: a target line stored at dot 65 and left stale. */
static void test_rendering_off_across_dot_65(uint16_t scanline)
{
    setup_line(scanline, 0x50u);
    nes.ppu.oam[4] = in_range_y(scanline);
    nes.ppu.eval_latch = 0x50u;
    run_dots(64u);
    nes.ppu.mask = 0u;
    run_dots(65u);
    nes.ppu.mask = 0x1eu;
    CHECK_EQ_U64(nes.ppu.eval_count, 0u);
    run_dots(68u);
    CHECK_EQ_U64(nes.ppu.eval_count, 1u);
    CHECK_EQ_U64(nes.ppu.secondary_oam[0], in_range_y(scanline));
    CHECK_EQ_U64(nes.ppu.eval_sprite_zero, 0u);
    CHECK_EQ_U64(nes.ppu.status & 0x20u, 0u);
}

/* Off for dot 64 or dot 66 only. Missing dot 64 keeps the last OAM2 byte;
   missing dot 66 delays the first compare, so the sprite is not sprite zero.
   Wrong: a clear or a compare that ignores the toggle. */
static void test_rendering_off_across_dots_64_and_66(void)
{
    for (unsigned missed = 64u; missed <= 66u; missed += 2u) {
        setup_line(100u, 0x50u);
        nes.ppu.oam[0] = 100u;
        memset(nes.ppu.secondary_oam, 0x11, sizeof nes.ppu.secondary_oam);
        run_dots(missed - 1u);
        nes.ppu.mask = 0u;
        run_dots(missed);
        nes.ppu.mask = 0x1eu;
        run_dots(68u);
        CHECK_EQ_U64(nes.ppu.eval_count, 1u);
        CHECK_EQ_U64(nes.ppu.secondary_oam[0], 100u);
        CHECK_EQ_U64(nes.ppu.secondary_oam[31], missed == 64u ? 0x11u : 0xffu);
        CHECK_EQ_U64(nes.ppu.eval_sprite_zero, missed == 64u ? 1u : 0u);
        CHECK_EQ_U64(nes.ppu.status & 0x20u, 0u);
    }
}

/* Rendering off in the middle of a copy, then a new line's clear with dot 65
   skipped. The clear resets the copy count with the sprite count. Wrong: only
   the sprite count resets, and the copy indexes before secondary OAM (the asan
   run reports it). */
static void test_clear_resets_an_interrupted_copy(void)
{
    setup();
    nes.ppu.oam[0] = 0u;
    run_dots(66u);
    CHECK_EQ_U64(nes.ppu.eval_copy_remaining, 3u);
    nes.ppu.mask = 0u;
    run_dots(341u);
    nes.ppu.mask = 0x1eu;
    run_dots(341u + 64u);
    nes.ppu.mask = 0u;
    run_dots(341u + 65u);
    nes.ppu.mask = 0x1eu;
    CHECK_EQ_U64(nes.ppu.eval_count, 0u);
    CHECK_EQ_U64(nes.ppu.eval_copy_remaining, 0u);
    CHECK_EQ_U64(nes.ppu.eval_remaining, 0u);
    CHECK_EQ_U64(nes.ppu.eval_done, 0u);
    run_dots(341u + 256u);
    CHECK(nes.ppu.eval_count <= 8u);
    CHECK(nes.ppu.eval_copy_remaining <= 3u);
}

/* An empty slot's dummy fetch takes its row from what secondary OAM holds, and
   a board such as the MMC2 sees that address. Slot 0 holds sprite 63's Y ($50)
   with attribute $FF (vertical flip): $1FF3 on line 100.
   The NESdev sprite-evaluation page gives the Y byte; taking the row from it is
   inferred. A12 is the same either way. Wrong: a slot still all $FF, $1FF2 and
   $1FF7. */
static void test_empty_slot_fetch_row(uint16_t scanline, uint16_t address)
{
    setup_line(scanline, 0x50u);
    nes.ppu.control = 0x08u; /* 8x8 sprites from $1000 */
    run_dots(261u);
    CHECK_EQ_HEX(nes.ppu.bus_addr, address);
}

/* In 8x16 mode an empty slot's row picks tile $FE or $FF, and reading tile $FE
   sets the MMC2's $1000 latch to FE. Line 100 has slot 0 alone on tile $FE when
   sprite 63's Y is $48 ($1FEB) and not when it is $50 ($1FFB). Line 103 has the
   later slots, all $FF, on tile $FE ($1FEF), as the NESdev MMC2 page describes
   for lines 7-14, 23-30 and so on. `address` is the high-plane address of
   `slot`. The latch is FD before the slot's two pattern reads and `latched`
   after them; no later slot changes it. */
static void test_empty_slot_reaches_mmc2_latch(uint16_t scanline, uint8_t y63, unsigned slot,
                                               uint16_t address, uint8_t latched)
{
    static uint8_t image[MMC2_FIXTURE_CAP];
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    const size_t size = mmc2_fixture_build(image, sizeof image, 0u);
    CHECK(size != 0u);
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);

    struct nesturbator *mmc2 = (struct nesturbator *)inst;
    memset(mmc2->ppu.oam, y63, sizeof mmc2->ppu.oam); /* no sprite is in range */
    mmc2->ppu.scanline = scanline;
    mmc2->ppu.mask = 0x1eu;
    mmc2->ppu.control = 0x20u; /* 8x16 sprites; the background reads $0000 */
    mmc2->mapper.reg.mmc2.latch[1] = 0u;
    mmc2->map.ops.rebuild(mmc2);

    const uint64_t slot_start = 257u + 8u * slot;
    nesturbator__ppu_run_until(mmc2, (slot_start + 4u) * 8u); /* before the pattern reads */
    CHECK_EQ_U64(mmc2->mapper.reg.mmc2.latch[1], 0u);
    nesturbator__ppu_run_until(mmc2, (slot_start + 6u) * 8u); /* high-plane address */
    CHECK_EQ_HEX(mmc2->ppu.bus_addr, address);
    nesturbator__ppu_run_until(mmc2, 320u * 8u);
    CHECK_EQ_U64(mmc2->mapper.reg.mmc2.latch[1], latched);
    nesturbator_destroy(inst);
}

/* Plan 41-03 replaces the old rule that the sprite count drops to zero when rendering goes off
   during the clear. Line 100 is disabled at dot 32 and enabled again at dot 200: the clear has
   reached bytes 0-15 of secondary OAM and no further, so a stale in-range sprite in slot 5
   (bytes 20-23) is still there and the fetch loads it, because the fetch range-tests whatever
   secondary OAM holds. [NESdev forum t=26291, Fiskbit, 9 Oct 2025] Wrong: the old model, which
   loads nothing. */
static void test_interrupted_clear_keeps_unreached_slots(void)
{
    setup_line(100u, 0x50u);
    nes.ppu.secondary_oam[20] = 100u; /* Y: in range for line 101 */
    nes.ppu.secondary_oam[21] = 1u;
    nes.ppu.secondary_oam[22] = 0u;
    nes.ppu.secondary_oam[23] = 0x40u;
    run_dots(32u);
    nes.ppu.mask = 0u;
    run_dots(200u);
    nes.ppu.mask = 0x1eu;
    run_dots(257u);
    CHECK_EQ_U64(nes.ppu.secondary_oam[0], 0xffu); /* the clear reached slot 0 */
    nes.ppu.spr_lo = ~0ull;
    nes.ppu.spr_hi = ~0ull;
    nes.ppu.spr_live = 1u;
    run_dots(321u);
    /* Slot 5 loaded the row of tile 1 (only its leftmost pixel); every other slot is empty. */
    CHECK_EQ_U64(nes.ppu.spr_lo, 0x80ull << 40);
    CHECK_EQ_U64(nes.ppu.spr_hi, 0u);
    CHECK_EQ_U64((nes.ppu.spr_cnt >> 40) & 0xffu, 0x40u);
}

static void test_secondary_oam_rules(void)
{
    /* Plan 41-03: line 261 is left out; it does not clear or evaluate. */
    static const uint16_t lines[] = {0u, 100u};
    for (unsigned i = 0u; i < sizeof lines / sizeof lines[0]; ++i) {
        test_clear_is_byte_by_byte(lines[i]);
        test_missed_y_is_left_in_oam2(lines[i]);
        test_done_state_walks_on_without_writing(lines[i]);
        test_attribute_is_masked_into_oam2(lines[i]);
        test_disabled_line_sets_no_overflow(lines[i]);
        test_rendering_off_across_dot_65(lines[i]);
    }
    test_third_overflow_read_realigns_when_out_of_range();
    test_rendering_off_across_dots_64_and_66();
    test_clear_resets_an_interrupted_copy();
    test_empty_slot_fetch_row(100u, 0x1ff3u);
    test_empty_slot_reaches_mmc2_latch(100u, 0x48u, 0u, 0x1febu, 1u);
    test_empty_slot_reaches_mmc2_latch(100u, 0x50u, 0u, 0x1ffbu, 0u);
    test_empty_slot_reaches_mmc2_latch(103u, 0x50u, 1u, 0x1fefu, 1u);
    test_interrupted_clear_keeps_unreached_slots();
}

/* ---- The $2004 view, dot by dot ----
   Dot numbers and values come from the NESdev Wiki pages "PPU sprite
   evaluation" and "PPU registers". Every byte is compared exactly. The view
   applies on line 0 as on any other visible rendering line, so each case runs
   on both kinds (plan 41-03: not on line 261, which evaluates nothing). OAMADDR points at a marker
   that no expected value uses, so a read of primary OAM fails every rendering case. */
#define MARKER_ADDR 0xf5u
#define MARKER 0x77u

/* Reads $2004 with OAMADDR on the marker and checks the read moved nothing. */
static uint8_t read_2004(void)
{
    nes.ppu.oam_addr = MARKER_ADDR;
    uint8_t value = nesturbator__ppu_register_read(&nes, 0x2004u);
    CHECK_EQ_U64(nes.ppu.oam_addr, MARKER_ADDR);
    return value;
}

/* The same read with rendering off on this dot: primary OAM. */
static uint8_t read_2004_disabled(void)
{
    uint8_t mask = nes.ppu.mask;
    nes.ppu.mask = 0u;
    uint8_t value = read_2004();
    nes.ppu.mask = mask;
    return value;
}

/* Sprite 0 is in range with a tile, an attribute of $FF and an X; every other
   Y misses, and sprite 63's is told apart from the rest. */
static void setup_view(uint16_t scanline)
{
    setup_line(scanline, 0x50u);
    nes.ppu.oam[0] = in_range_y(scanline);
    nes.ppu.oam[1] = 0x21u;
    nes.ppu.oam[2] = 0xffu;
    nes.ppu.oam[3] = 0x33u;
    nes.ppu.oam[252] = 0x5au;
    nes.ppu.oam[MARKER_ADDR] = MARKER;
}

/* Dots 1-64, the secondary-OAM clear: $FF. Wrong: primary OAM. */
static void test_view_during_clear(uint16_t scanline)
{
    static const unsigned dots[] = {1u, 2u, 63u, 64u};
    setup_view(scanline);
    for (unsigned i = 0u; i < sizeof dots / sizeof dots[0]; ++i) {
        run_dots(dots[i]);
        CHECK_EQ_U64(read_2004(), 0xffu);
        CHECK_EQ_U64(read_2004_disabled(), MARKER);
    }
}

/* Dots 65-256: the OAM data bus. An odd dot shows the primary byte being
   evaluated, and the even dot of a write cycle shows the same byte; attribute
   bits 2-4 read zero. Once the walk has passed entry 63 writes are disabled and
   the even dot shows secondary OAM at its address, here sprite 63's Y. Sprite 0
   takes dots 65-72 and the 63 misses dots 73-198. Wrong: primary OAM at
   OAMADDR, or the primary byte on the last even dot. */
static void test_view_during_evaluation(uint16_t scanline)
{
    const uint8_t copy[] = {in_range_y(scanline), 0x21u, 0xe3u, 0x33u};
    setup_view(scanline);
    for (unsigned i = 0u; i < 4u; ++i) {
        run_dots(65u + 2u * i);
        CHECK_EQ_U64(read_2004(), copy[i]);
        run_dots(66u + 2u * i);
        CHECK_EQ_U64(read_2004(), copy[i]);
    }
    run_dots(197u);
    CHECK_EQ_U64(read_2004(), 0x5au);
    run_dots(198u);
    CHECK_EQ_U64(read_2004(), 0x5au);
    run_dots(199u);
    CHECK_EQ_U64(read_2004(), in_range_y(scanline));
    run_dots(200u);
    CHECK_EQ_U64(read_2004(), 0x5au);
    CHECK_EQ_U64(read_2004_disabled(), MARKER);
}

/* With eight sprites found the writes stop too: the even dot shows secondary
   OAM[0], not the ninth Y just read. Sprites 0-7 take dots 65-128. Wrong: the
   primary byte on dot 130. */
static void test_view_with_secondary_oam_full(uint16_t scanline)
{
    setup_view(scanline);
    for (unsigned i = 0u; i < 8u; ++i)
        nes.ppu.oam[i * 4u] = in_range_y(scanline);
    run_dots(129u);
    CHECK_EQ_U64(read_2004(), 0x50u);
    run_dots(130u);
    CHECK_EQ_U64(read_2004(), in_range_y(scanline));
}

/* Dots 257-320, eight per slot: Y, tile, attribute, then X five times. Slot 0
   holds sprite 0, slot 1 holds sprite 63's Y and three cleared bytes, slot 2 is
   all cleared. Wrong: the byte at the advanced secondary-OAM address, which on
   dot 257 is already the tile. */
static void test_view_during_sprite_fetch(uint16_t scanline)
{
    const uint8_t y = in_range_y(scanline);
    const uint8_t slots[3][8] = {
        {y, 0x21u, 0xe3u, 0x33u, 0x33u, 0x33u, 0x33u, 0x33u},
        {0x5au, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu},
        {0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu},
    };
    setup_view(scanline);
    for (unsigned i = 0u; i < 24u; ++i) {
        run_dots(257u + i);
        CHECK_EQ_U64(read_2004(), slots[i >> 3][i & 7u]);
        if (i == 0u) {
            CHECK(nes.ppu.secondary_oam[nes.ppu.oam2_addr] != y);
            CHECK_EQ_U64(read_2004_disabled(), MARKER);
        }
    }
}

/* A latched address counter reads secondary OAM[0], as the fetch does. Dot 320
   returns the byte its fetch took: OAM2[0] when the latch was already up, slot
   7's X when the fetch's own last step raises it. Dots 321-340 show the byte at
   the secondary-OAM address. Wrong: the slot's byte while latched, or OAM[0] on
   an unlatched dot 320. */
static void test_view_with_latched_counter(uint16_t scanline)
{
    setup_view(scanline);
    run_dots(264u);
    nes.ppu.oam2_overflow = 1u;
    run_dots(265u);
    CHECK_EQ_U64(read_2004(), in_range_y(scanline)); /* slot 1's own byte is $5A */
    run_dots(319u);
    CHECK_EQ_U64(read_2004(), in_range_y(scanline));
    nes.ppu.secondary_oam[31] = 0x6bu;
    run_dots(320u);
    CHECK_EQ_U64(nes.ppu.spr_cnt >> 56, in_range_y(scanline)); /* lane 7 X */
    CHECK_EQ_U64(read_2004(), in_range_y(scanline));

    setup_view(scanline);
    run_dots(319u);
    nes.ppu.secondary_oam[31] = 0x6bu;
    run_dots(320u);
    CHECK_EQ_U64(nes.ppu.oam2_overflow, 1u);
    CHECK_EQ_U64(read_2004(), 0x6bu);
    run_dots(321u);
    CHECK_EQ_U64(read_2004(), nes.ppu.secondary_oam[nes.ppu.oam2_addr]);
    run_dots(340u);
    nes.ppu.oam2_addr = 1u;
    CHECK_EQ_U64(read_2004(), 0x21u);
    CHECK_EQ_U64(read_2004_disabled(), MARKER);
}

/* Line 241 is in vertical blank: primary OAM although rendering is enabled.
   Wrong: the rendering view, $FF on dot 1. */
static void test_view_outside_rendering_lines(void)
{
    static const unsigned dots[] = {1u, 100u, 260u, 330u};
    setup_view(241u);
    for (unsigned i = 0u; i < sizeof dots / sizeof dots[0]; ++i) {
        run_dots(dots[i]);
        CHECK_EQ_U64(read_2004(), MARKER);
    }
}

static void test_2004_view(void)
{
    /* Plan 41-03: line 261 is left out; it evaluates nothing, so the evaluation views do not
       apply there. Its own view is checked in test_scanline0.c. */
    static const uint16_t lines[] = {0u, 100u};
    for (unsigned i = 0u; i < sizeof lines / sizeof lines[0]; ++i) {
        test_view_during_clear(lines[i]);
        test_view_during_evaluation(lines[i]);
        test_view_with_secondary_oam_full(lines[i]);
        test_view_during_sprite_fetch(lines[i]);
        test_view_with_latched_counter(lines[i]);
    }
    test_view_outside_rendering_lines();
}

/* ---- A $2004 write ----
   NESdev Wiki "PPU registers": a write during rendering does not modify OAM and
   increments only the high six bits of OAMADDR. */

/* Writes $2004 at OAMADDR addr on the current line and checks that primary OAM
   did not change. Wrong models: store at addr and add one (OAM changes, 1 gives
   2); add four without clearing the low bits (1 gives 5, $FD gives 1). */
static void check_blocked_write(uint8_t addr, uint8_t expected)
{
    uint8_t before[sizeof nes.ppu.oam];
    memcpy(before, nes.ppu.oam, sizeof before);
    nes.ppu.oam_addr = addr;
    nesturbator__ppu_register_write(&nes, 0x2004u, 0x42u);
    CHECK(memcmp(before, nes.ppu.oam, sizeof before) == 0);
    CHECK_EQ_U64(nes.ppu.oam_addr, expected);
    CHECK_EQ_U64(nes.ppu.io_bus, 0x42u);
}

/* Rendering off, or vertical blank with rendering enabled: the byte is stored
   and OAMADDR goes up by one. Wrong: the rendering rule. */
static void check_stored_write(void)
{
    nes.ppu.oam_addr = 1u;
    nesturbator__ppu_register_write(&nes, 0x2004u, 0x42u);
    CHECK_EQ_U64(nes.ppu.oam[1], 0x42u);
    CHECK_EQ_U64(nes.ppu.oam_addr, 2u);
}

static void test_2004_write(void)
{
    static const uint16_t lines[] = {0u, 100u, 261u};
    for (unsigned i = 0u; i < sizeof lines / sizeof lines[0]; ++i) {
        setup();
        nes.ppu.scanline = lines[i];
        check_blocked_write(1u, 4u);
        check_blocked_write(0xfdu, 0u);
        nes.ppu.mask = 0u;
        check_stored_write();
    }
    setup();
    nes.ppu.scanline = 241u;
    check_stored_write();
}

int main(void)
{
    test_counter_advances_four_per_fetch_slot();
    test_counter_wraps_and_latches_after_full_fetch();
    test_latched_counter_inhibits_increments();
    test_evaluation_wrap_latches_after_eight_sprites();
    test_latch_survives_evaluation_start();
    test_latch_survives_dot_257();
    test_counter_resets_at_evaluation_start();
    test_counter_resets_at_dot_257();
    test_latch_clears_on_dot_63();
    test_latch_clears_on_dot_255();
    test_latch_clears_on_dot_339();
    test_latch_survives_disabled_dots();
    test_latched_fetch_reads_index_zero();
    test_unlatched_fetch_reads_own_slot();
    test_readback_returns_oam2_byte_in_window();
    test_readback_at_window_edges();
    test_cpu_read_during_clear_returns_ff();
    test_overflow_latch_distinct_from_2002();
    test_empty_slot_readback_cutpoint();
    test_disabled_line_preserves_oam2_and_latch();
    test_attribute_byte_readback_mask();
    test_secondary_oam_rules();
    test_2004_view();
    test_2004_write();
    CHECK_DONE();
}
