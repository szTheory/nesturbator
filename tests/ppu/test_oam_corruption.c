/* OAM corruption (OAM-09): turning rendering off on a visible or pre-render line leaves a
   pending corruption with a five-bit seed; the first later rendering dot copies OAM row 0 over
   row `seed` and secondary-OAM byte 0 over byte `seed`, once. Expected rows come from the
   documented rules in oam_corrupt_model.h, never from the core's own output or an AccuracyCoin
   result byte. */
#include <stdint.h>
#include <string.h>

#include "../check.h"
#include "internal.h"
#include "nesturbator.h"
#include "oam_corrupt_model.h"
#include "ppu_fixture.h"

/* Each named wrong model is told apart by at least one scenario below:
   wrong_apply_at_disable: OAM already changed when the disable lands (every scenario)
   wrong_seed_zero: any landing with a non-zero row, such as dot 10 (row 5)
   wrong_no_landing_step: dot 10 (row 4, not 5) and dot 267 (row 6, not 7)
   wrong_no_ceiling: dot 76 (row 5, not 8)
   wrong_delay_two: a landing that is one dot early, dot 10 (row 4, not 5)
   wrong_delay_four: a landing that is one dot late, dot 7 (row 4, not 3) */
static int told_apart[OC_FLAW_COUNT];

/* A fixture with distinct OAM bytes (every Y byte out of range of any test line, except the Y
   bytes of the first `sprites` sprites, which equal `line`) and a distinct secondary OAM.
   Rendering is on with the position at (0, 0). */
static struct nesturbator *setup(unsigned sprites, unsigned line)
{
    struct nesturbator *nes = ppu_fixture_load(0u, 0u);
    for (unsigned i = 0u; i < 256u; ++i)
        nes->ppu.oam[i] = (uint8_t)(0x80u + (i * 7u + 3u) % 0x40u);
    for (unsigned k = 0u; k < sprites; ++k)
        nes->ppu.oam[k * 4u] = (uint8_t)line;
    for (unsigned i = 0u; i < 32u; ++i)
        nes->ppu.secondary_oam[i] = (uint8_t)(0x40u + i);
    nes->ppu.mask = 0x1eu;
    nes->ppu.mask_pending = 0x1eu;
    return nes;
}

/* Row `row` of `now` must equal row 0 of `before`, every other row must be unchanged. */
static void check_oam_row(const uint8_t before[256], const uint8_t now[256], unsigned row)
{
    for (unsigned r = 0u; r < 32u; ++r)
        for (unsigned j = 0u; j < 8u; ++j)
            CHECK_EQ_U64(now[r * 8u + j], (r == row ? before[j] : before[r * 8u + j]));
}

/* Tracer. Rendering goes off with a write after line 0 dot 7, which lands on dot 10; the copy
   is made once rendering is back on, in vblank, at the pre-render line, and it hits row 5. */
static void test_dot_7_write_corrupts_row_5(void)
{
    struct nesturbator *nes = setup(0u, 0u);
    uint8_t before[256];
    ppu_fixture_step_to(nes, NULL, 0u, 7u);
    memcpy(before, nes->ppu.oam, sizeof before);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step_to(nes, NULL, 0u, 10u);
    CHECK_EQ_U64(oc_row(OC_CORRECT, 10u, 0u), oc_anchor_row(10u));
    ppu_fixture_step_to(nes, NULL, 245u, 0u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    ppu_fixture_step_to(nes, NULL, 261u, 2u);
    check_oam_row(before, nes->ppu.oam, 5u);
    CHECK_EQ_U64(nes->ppu.corrupt, 0u);
    ppu_fixture_free(nes);
}

/* ---- Per-band rows against the model ---- */

#define LINE 50u

struct scenario {
    unsigned line;    /* a visible line, or 261; the line the change lands on */
    unsigned landing; /* the dot the change lands on; the write comes three dots earlier */
    unsigned sprites; /* sprites 0..sprites-1 of primary OAM are in range of the line */
};

/* Documented rows: landing dots 7, 9, 10 are the ROM anchors (rows 3, 4, 5); dots 1, 2 give rows
   0, 1; a landing on dot 63 gives row 31. Dots 65-256: three sprites copied and no copy in
   progress (landing dot 100) is row 12; landing during the second sprite's copy (dot 76) is row
   8. Dots 257-320: loop offset 2 with address 6 (slot 1, dot 267) is row 7. Dots 321-340 and the
   idle dot after 340: nothing. The pre-render line copies nothing, so its counter stays 0 after
   dot 65. */
static const struct scenario SCENARIOS[] = {
    {LINE, 0u, 0u},   {LINE, 1u, 0u},   {LINE, 2u, 0u},   {LINE, 3u, 0u},   {LINE, 7u, 0u},
    {LINE, 9u, 0u},   {LINE, 10u, 0u},  {LINE, 63u, 0u},  {LINE, 64u, 0u},  {LINE, 65u, 3u},
    {LINE, 76u, 3u},  {LINE, 100u, 3u}, {LINE, 153u, 3u}, {LINE, 256u, 3u}, {LINE, 257u, 3u},
    {LINE, 267u, 3u}, {LINE, 273u, 3u}, {LINE, 319u, 3u}, {LINE, 320u, 3u}, {LINE, 321u, 3u},
    {LINE, 340u, 3u}, {261u, 10u, 0u},  {261u, 100u, 0u}, {261u, 267u, 0u}, {0u, 10u, 0u},
};
#define SCENARIO_COUNT (sizeof SCENARIOS / sizeof SCENARIOS[0])

/* Steps to the position from which three more dots land the change on `landing`, writes `value`
   to $2001 there, and steps the three dots. A landing on dots 0-2 is written on the line before. */
static void write_for_landing(struct nesturbator *nes, unsigned line, unsigned landing,
                              uint8_t value)
{
    if (landing >= 3u) {
        ppu_fixture_step_to(nes, NULL, (uint16_t)line, (uint16_t)(landing - 3u));
    } else {
        ppu_fixture_step_to(nes, NULL, (uint16_t)(line - 1u), (uint16_t)(landing + 338u));
    }
    nesturbator__ppu_register_write(nes, 0x2001u, value);
}

static void land(struct nesturbator *nes)
{
    for (unsigned i = 0u; i < 3u; ++i)
        ppu_fixture_step(nes, NULL);
}

static void run_scenario(const struct scenario *sc)
{
    struct nesturbator *nes = setup(sc->sprites, sc->line);
    uint8_t before[256], at_land[256], sec[32];
    unsigned row = oc_row(OC_CORRECT, sc->landing, sc->sprites);
    write_for_landing(nes, sc->line, sc->landing, 0x00u);
    memcpy(before, nes->ppu.oam, sizeof before);
    /* Nothing is corrupt at the instant of the disable. */
    CHECK_EQ_U64(nes->ppu.corrupt, 0u);
    land(nes);
    /* The seed is pending; the copy has not been made at the disable. */
    CHECK_EQ_U64(nes->ppu.corrupt, 0x80u | row);
    memcpy(at_land, nes->ppu.oam, sizeof at_land);
    memcpy(sec, nes->ppu.secondary_oam, sizeof sec);
    CHECK_EQ_U64(memcmp(before, at_land, sizeof before) != 0, oc_applied_at_disable(OC_CORRECT));
    if (oc_applied_at_disable(OC_WRONG_APPLY_AT_DISABLE) != oc_applied_at_disable(OC_CORRECT))
        told_apart[OC_WRONG_APPLY_AT_DISABLE] = 1;

    ppu_fixture_step_to(nes, NULL, 245u, 0u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    ppu_fixture_step_to(nes, NULL, 261u, 2u);
    check_oam_row(before, nes->ppu.oam, row);
    for (unsigned i = 0u; i < 32u; ++i)
        CHECK_EQ_U64(nes->ppu.secondary_oam[i], (i == row ? sec[0] : sec[i]));
    CHECK_EQ_U64(nes->ppu.corrupt, 0u);

    for (int f = OC_WRONG_SEED_ZERO; f < OC_FLAW_COUNT; ++f)
        if (oc_row((enum oc_flaw)f, sc->landing, sc->sprites) != row)
            told_apart[f] = 1;
    ppu_fixture_free(nes);
}

static void test_rows_per_band(void)
{
    /* The documented rows, from the ROM comment and its anchors, before the core is involved. */
    CHECK_EQ_U64(oc_row(OC_CORRECT, 7u, 0u), oc_anchor_row(7u));
    CHECK_EQ_U64(oc_row(OC_CORRECT, 9u, 0u), oc_anchor_row(9u));
    CHECK_EQ_U64(oc_row(OC_CORRECT, 10u, 0u), oc_anchor_row(10u));
    CHECK_EQ_U64(oc_row(OC_CORRECT, 1u, 0u), 0u);
    CHECK_EQ_U64(oc_row(OC_CORRECT, 2u, 0u), 1u);
    CHECK_EQ_U64(oc_row(OC_CORRECT, 63u, 0u), 31u);
    CHECK_EQ_U64(oc_row(OC_CORRECT, 76u, 3u), 8u);
    CHECK_EQ_U64(oc_row(OC_CORRECT, 100u, 3u), 12u);
    CHECK_EQ_U64(oc_row(OC_CORRECT, 267u, 3u), 7u);
    CHECK_EQ_U64(oc_row(OC_CORRECT, 321u, 3u), 0u);
    CHECK_EQ_U64(oc_row(OC_CORRECT, 340u, 3u), 0u);
    for (unsigned i = 0u; i < SCENARIO_COUNT; ++i)
        run_scenario(&SCENARIOS[i]);
}

/* Rendering goes off in vblank: nothing is corrupted when it comes back. */
static void test_disable_in_vblank_corrupts_nothing(void)
{
    struct nesturbator *nes = setup(0u, LINE);
    uint8_t before[256];
    ppu_fixture_step_to(nes, NULL, 245u, 10u);
    memcpy(before, nes->ppu.oam, sizeof before);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    CHECK_EQ_U64(nes->ppu.corrupt, 0u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    ppu_fixture_step_to(nes, NULL, 261u, 2u);
    CHECK(memcmp(before, nes->ppu.oam, sizeof before) == 0);
    CHECK_EQ_U64(nes->ppu.corrupt, 0u);
    ppu_fixture_free(nes);
}

/* A disable and an enable inside the three-dot delay fold into one pending value, so nothing
   changes: no transition lands. */
static void test_disable_and_reenable_inside_the_delay(void)
{
    struct nesturbator *nes = setup(0u, LINE);
    uint8_t before[256];
    ppu_fixture_step_to(nes, NULL, LINE, 7u);
    memcpy(before, nes->ppu.oam, sizeof before);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step(nes, NULL);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    ppu_fixture_step_to(nes, NULL, LINE, 20u);
    CHECK_EQ_U64(nes->ppu.mask, 0x1eu);
    CHECK_EQ_U64(nes->ppu.corrupt, 0u);
    ppu_fixture_step_to(nes, NULL, 261u, 2u);
    CHECK(memcmp(before, nes->ppu.oam, sizeof before) == 0);
    ppu_fixture_free(nes);
}

/* Rendering back on, on the same line, applies the copy at that landing dot, and only once. A
   second change off then on in vblank, with the first still pending, copies a single row. */
static void test_reenable_on_the_line_applies_once(void)
{
    struct nesturbator *nes = setup(0u, LINE);
    uint8_t before[256];
    ppu_fixture_step_to(nes, NULL, LINE, 7u);
    memcpy(before, nes->ppu.oam, sizeof before);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step_to(nes, NULL, LINE, 100u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    land(nes); /* lands on dot 103 */
    CHECK_EQ_U64(nes->ppu.corrupt, 0u);
    check_oam_row(before, nes->ppu.oam, oc_row(OC_CORRECT, 10u, 0u));
    /* Nothing copies again: change row 0 and run on. */
    nes->ppu.oam[0] = 0x77u;
    ppu_fixture_step_to(nes, NULL, LINE + 3u, 0u);
    CHECK(nes->ppu.oam[5u * 8u] != 0x77u);
    ppu_fixture_free(nes);

    nes = setup(0u, LINE);
    ppu_fixture_step_to(nes, NULL, LINE, 7u);
    memcpy(before, nes->ppu.oam, sizeof before);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step_to(nes, NULL, 245u, 0u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    ppu_fixture_step_to(nes, NULL, 261u, 2u);
    check_oam_row(before, nes->ppu.oam, 5u);
    nes->ppu.oam[0] = 0x77u;
    ppu_fixture_step_to(nes, NULL, 3u, 0u);
    CHECK(nes->ppu.oam[5u * 8u] != 0x77u);
    ppu_fixture_free(nes);
}

/* A soft reset clears a pending corruption. */
static void test_reset_clears_pending(void)
{
    struct nesturbator *nes = setup(0u, LINE);
    ppu_fixture_step_to(nes, NULL, LINE, 7u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    land(nes);
    CHECK_EQ_U64(nes->ppu.corrupt, 0x85u);
    nesturbator__ppu_reset(nes);
    CHECK_EQ_U64(nes->ppu.corrupt, 0u);
    ppu_fixture_free(nes);
}

/* The secondary-OAM overflow latch freezes the counter, so a landing in dots 2-64 with the latch
   up keeps the address it has and a landing on dot 10 does not take the step. */
static void test_latch_up_freezes_the_seed(void)
{
    struct nesturbator *nes = setup(0u, LINE);
    ppu_fixture_step_to(nes, NULL, LINE, 7u);
    nes->ppu.oam2_overflow = 1u;
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    land(nes);
    CHECK_EQ_U64(nes->ppu.corrupt, 0x83u); /* dots 2, 4 and 6 stepped; 8 and 10 did not */
    ppu_fixture_free(nes);
}

int main(void)
{
    test_dot_7_write_corrupts_row_5();
    test_rows_per_band();
    test_disable_in_vblank_corrupts_nothing();
    test_disable_and_reenable_inside_the_delay();
    test_reenable_on_the_line_applies_once();
    test_reset_clears_pending();
    test_latch_up_freezes_the_seed();
    /* Every wrong model gives a different row in at least one scenario. */
    for (int f = OC_WRONG_APPLY_AT_DISABLE; f < OC_FLAW_COUNT; ++f) {
        if (told_apart[f] == 0)
            printf("%s is not told apart\n", OC_FLAW_NAME[f]);
        CHECK(told_apart[f] != 0);
    }
    CHECK_DONE();
}
