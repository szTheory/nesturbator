/* Synthetic secondary-OAM counter, overflow-latch and $2004 readback cases;
   no copyrighted ROM content. Expected values come from the pinned AccuracyCoin
   Frozen OAM2 Increment and Misaligned OAM2 Address assembly, HWP.18's decap
   analysis and the NESdev Wiki's sprite-evaluation description; each counter or
   readback case also checks the owned correct/wrong step model so removing the
   correction fails the case. */
#include <string.h>

#include "../check.h"
#include "internal.h"
#include "oam_eval_model.h"

static struct nesturbator nes;
static uint8_t chr[8192];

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
    nesturbator__ppu_run_until(&nes, 272u * 8u); /* slot 1 fetch complete */
    CHECK_EQ_U64(nes.ppu.sprite_attr[1], 0x00u); /* OAM2[0], not OAM2[6] */
    CHECK_EQ_U64(nes.ppu.sprite_x[1], 0x00u);    /* OAM2[0], not OAM2[7] */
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
    CHECK_EQ_U64(nes.ppu.sprite_x[1], 0x06u);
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

/* Outside dots 321-340 the primary OAM read is unchanged. */
static void test_readback_outside_window_returns_primary_oam(void)
{
    setup();
    nes.ppu.oam[0x05u] = 0x77u;
    nes.ppu.secondary_oam[24] = 0x06u;
    /* Dot 320 is one dot below the window. */
    nesturbator__ppu_run_until(&nes, 320u * 8u);
    nes.ppu.oam_addr = 0x05u; /* the fetch interval resets OAMADDR to 0 */
    nes.ppu.oam2_addr = 24u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0x77u);
    /* Dot 341 has wrapped to line 1 dot 0, above the window. */
    nesturbator__ppu_run_until(&nes, 341u * 8u);
    nes.ppu.oam_addr = 0x05u;
    nes.ppu.oam2_addr = 24u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2004u), 0x77u);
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
   the address-model-only readback returns the cleared OAM2[0] ($FF); the
   documented first-empty-slot fallback returns sprite 63's Y ($5A). */
static void test_empty_slot_readback_cutpoint(void)
{
    setup();
    nes.ppu.oam[252] = 0x5au;
    nesturbator__ppu_run_until(&nes, 324u * 8u);
    CHECK_EQ_U64(nes.ppu.eval_count, 0u);
    CHECK_EQ_U64(nes.ppu.oam2_addr, 0u);
    CHECK_EQ_U64(nes.ppu.secondary_oam[0], 0xffu);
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
    CHECK_EQ_U64(nes.ppu.sprite_count, 8u);
    CHECK_EQ_U64(nes.ppu.sprite_x[0], nes.ppu.secondary_oam[0]); /* frozen index 0 */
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
    test_readback_outside_window_returns_primary_oam();
    test_overflow_latch_distinct_from_2002();
    test_empty_slot_readback_cutpoint();
    test_disabled_line_preserves_oam2_and_latch();
    test_attribute_byte_readback_mask();
    CHECK_DONE();
}
