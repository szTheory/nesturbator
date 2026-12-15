/* Scanline 0 (SPR-03): the pre-render line neither clears nor evaluates secondary OAM, its
   sprite fetch loads whatever secondary OAM holds through a range test on the low eight bits of
   the line, and the skipped dot 340 draws each sprite unit's first pixel at x = 0. Expected
   values come from the documented rules in scanline0_model.h, never from the core's own output;
   each named wrong model must give a different result in at least one scenario. */
#include <stdint.h>
#include <string.h>

#include "../check.h"
#include "internal.h"
#include "nesturbator.h"
#include "oam_corrupt_model.h"
#include "ppu_fixture.h"
#include "scanline0_model.h"

#define BACKDROP 0x0fu
#define SPRITE_COLOUR 0x2au

static uint16_t pixels[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];

/* A fixture with hidden primary OAM (Y = $FF everywhere), cleared secondary OAM, a background of
   tile 0 (empty) and sprite tile 1 whose rows are `pattern` (low plane only, colour 1). Rendering
   is off; the caller turns it on. */
static struct nesturbator *setup(const uint8_t pattern[8])
{
    struct nesturbator *nes = ppu_fixture_load(0u, 0u);
    memset(pixels, 0, sizeof pixels);
    memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
    memset(nes->ppu.secondary_oam, 0xff, sizeof nes->ppu.secondary_oam);
    memset(nes->cart.chr, 0, 8192u);
    for (unsigned row = 0u; row < 8u; ++row)
        nes->cart.chr[16u + row] = pattern[row];
    memset(nes->ppu.palette, 0, sizeof nes->ppu.palette);
    nes->ppu.palette[0] = BACKDROP;
    nes->ppu.palette[0x11] = SPRITE_COLOUR;
    nes->ppu.video_output = pixels;
    nes->ppu.video_pitch = NESTURBATOR_WIDTH;
    return nes;
}

/* Writes one stale slot straight into secondary OAM, as the pre-render line leaves it. */
static void stale_slot(struct nesturbator *nes, unsigned slot, uint8_t y, uint8_t x)
{
    nes->ppu.secondary_oam[slot * 4u + 0u] = y;
    nes->ppu.secondary_oam[slot * 4u + 1u] = 1u;
    nes->ppu.secondary_oam[slot * 4u + 2u] = 0u;
    nes->ppu.secondary_oam[slot * 4u + 3u] = x;
}

static void turn_rendering_on_after_dot_66(struct nesturbator *nes)
{
    ppu_fixture_step_to(nes, NULL, 261u, 70u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu); /* lands on dot 73 */
}

/* Tracer. Line 261 is range-tested as line 5, so a stale slot with Y = 3 shows its row 5 - 3 = 2
   on line 0 [NESdev forum t=26291, Fiskbit, 9 Oct 2025: "the in-range check only uses the bottom
   8 bits of the vertical counter"]. Rendering is turned on after dot 66 of line 261, so the
   clear and evaluation of that line have not run and the stale slot survives. Row 2 of the tile
   has only its leftmost pixel, at x = $20 on line 0. */
static void test_stale_slot_draws_on_line_zero(void)
{
    static const uint8_t pattern[8] = {0, 0, 0x80u, 0, 0, 0, 0, 0};
    struct nesturbator *nes = setup(pattern);
    stale_slot(nes, 0u, 3u, 0x20u);
    turn_rendering_on_after_dot_66(nes);
    ppu_fixture_step_to(nes, NULL, 1u, 5u);
    for (unsigned x = 0u; x < NESTURBATOR_WIDTH; ++x)
        CHECK_EQ_U64(pixels[x], (x == 0x20u ? SPRITE_COLOUR : BACKDROP));
    ppu_fixture_free(nes);
}

/* ---- Line 0 pixels against the model: stale fetch, range test and skip pixel ---- */

struct line0_scenario {
    const char *name;
    int odd;
    struct s0_slot slot;
    int solid; /* pattern rows all $FF, else an uneven pattern per row */
};

static const uint8_t SOLID[8] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
static const uint8_t UNEVEN[8] = {0x81, 0xc3, 0x7e, 0xf0, 0x0f, 0xaa, 0x55, 0x18};

static const struct line0_scenario LINE0[] = {
    /* Y = 3 at line 5: row 2 of the uneven pattern, so a wrong row is seen. */
    {"stale slot draws", 0, {3u, 0x20u}, 0},
    /* A hidden Y = $FF is out of range; an eight-bit wrap would test it as row 6. */
    {"hidden Y = $FF is not drawn", 0, {0xffu, 0x40u}, 0},
    {"hidden Y = $FF is not drawn (odd)", 1, {0xffu, 0x40u}, 0},
    /* Odd frame: first pixel at x = 0, the other seven in place, nothing at X. */
    {"odd frame X=$80", 1, {5u, 0x80u}, 1},
    {"even frame X=$80", 0, {5u, 0x80u}, 1},
    {"odd frame X=0", 1, {5u, 0x00u}, 1},
    {"odd frame X=$FE", 1, {5u, 0xfeu}, 1},
    {"odd frame X=$FF", 1, {5u, 0xffu}, 1},
    {"even frame X=$FF", 0, {5u, 0xffu}, 1},
    {"odd frame uneven pattern", 1, {1u, 0x30u}, 0},
};

static void run_line0(const struct line0_scenario *sc, uint8_t row[256])
{
    struct nesturbator *nes = setup(sc->solid != 0 ? SOLID : UNEVEN);
    stale_slot(nes, 0u, sc->slot.y, sc->slot.x);
    ppu_fixture_step_to(nes, NULL, 261u, 70u);
    nes->ppu.odd_frame = (uint8_t)sc->odd;
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    ppu_fixture_step_to(nes, NULL, 1u, 5u);
    for (unsigned x = 0u; x < NESTURBATOR_WIDTH; ++x)
        row[x] = pixels[x] == SPRITE_COLOUR;
    ppu_fixture_free(nes);
}

static void model_line0(const struct line0_scenario *sc, enum s0_flaw flaw, uint8_t out[256])
{
    struct s0_slot slots[8];
    for (unsigned i = 0u; i < 8u; ++i) {
        slots[i].y = 0xffu;
        slots[i].x = 0u;
    }
    slots[0] = sc->slot;
    s0_model_line0(flaw, slots, sc->solid != 0 ? SOLID : UNEVEN, sc->odd, out);
}

static const char *const FLAW_NAME[S0_FLAW_COUNT] = {"correct",
                                                     "wrong_prerender_clear",
                                                     "wrong_wrap8",
                                                     "wrong_no_latch_clear",
                                                     "wrong_no_skip_pixel",
                                                     "wrong_shift_left",
                                                     "wrong_count_drops",
                                                     "wrong_view_ff"};

static int told_apart[S0_FLAW_COUNT];

static void test_line0_rows_match_model(void)
{
    for (size_t i = 0u; i < sizeof LINE0 / sizeof LINE0[0]; ++i) {
        uint8_t core[256], want[256], other[256];
        unsigned drawn = 0u;
        run_line0(&LINE0[i], core);
        model_line0(&LINE0[i], S0_CORRECT, want);
        for (unsigned x = 0u; x < 256u; ++x) {
            drawn += want[x];
            CHECK_EQ_U64(core[x], want[x]);
        }
        if (LINE0[i].slot.y != 0xffu)
            CHECK(drawn != 0u); /* a scenario that draws nothing would pass any model */
        for (int w = S0_WRONG_PRERENDER_CLEAR; w <= S0_WRONG_SHIFT_LEFT; ++w) {
            if (w == S0_WRONG_NO_LATCH_CLEAR)
                continue;
            model_line0(&LINE0[i], (enum s0_flaw)w, other);
            if (memcmp(want, other, 256u) != 0)
                told_apart[w] = 1;
        }
    }
}

/* ---- The sprite-zero flag ---- */

/* A stale sprite-zero flag does not make a hit on line 0 when rendering is on at dot 65 of the
   pre-render line, and does when rendering comes on only after it (the flag is then not cleared).
   The sprite and the opaque background overlap at x >= 8. Wrong: no clear at dot 65. */
static int hit_on_line_zero(int rendering_on_at_65)
{
    struct nesturbator *nes = setup(SOLID);
    int hit;
    memset(nes->cart.chr, 0xff, 8u); /* background tile 0 is opaque */
    stale_slot(nes, 0u, 5u, 0x20u);  /* row 0 on line 0 */
    nes->ppu.eval_sprite_zero = 1u;
    ppu_fixture_step_to(nes, NULL, 261u, 0u);
    nes->ppu.status = (uint8_t)(nes->ppu.status & ~0x40u);
    if (rendering_on_at_65 != 0) {
        nes->ppu.mask = 0x1eu;
        nes->ppu.mask_pending = 0x1eu;
    } else {
        turn_rendering_on_after_dot_66(nes);
    }
    ppu_fixture_step_to(nes, NULL, 0u, 100u);
    hit = (nes->ppu.status & 0x40u) != 0u;
    ppu_fixture_free(nes);
    return hit;
}

static void test_stale_sprite_zero_flag(void)
{
    for (int on = 0; on < 2; ++on) {
        int want = s0_model_hit(S0_CORRECT, on);
        CHECK_EQ_U64(hit_on_line_zero(on), (uint64_t)want);
        if (s0_model_hit(S0_WRONG_NO_LATCH_CLEAR, on) != want)
            told_apart[S0_WRONG_NO_LATCH_CLEAR] = 1;
    }
}

/* ---- Rendering off during the secondary-OAM clear (replaces the Phase 40 sprite-count drop) ----
 */

#define CLEAR_LINE 50u

/* On a visible line with every primary Y out of range, a stale in-range sprite sits in slot 5
   (bytes 20-23). $2001 is written to 0 after dot 7 (it lands on dot 10, when the clear has
   written bytes 0-3) and back on after dot 60 (it lands on dot 63, before the evaluation, which
   writes only the missed Y into byte 0). The clear never reached slot 5, so the fetch loads it
   and it draws on the next line. Slot 0 was reached: its bytes read $FF. The sprite shows row 3
   of the tile on the next line, so its Y is the line minus 3. */
static void test_rendering_off_during_clear_keeps_unreached_slots(void)
{
    uint8_t on[65];
    struct nesturbator *nes = setup(SOLID);
    for (unsigned dot = 0u; dot < 65u; ++dot)
        on[dot] = !(dot >= 10u && dot <= 62u);
    memset(nes->ppu.secondary_oam, 0x11, sizeof nes->ppu.secondary_oam);
    stale_slot(nes, 5u, (uint8_t)(CLEAR_LINE - 3u), 0x30u);
    ppu_fixture_step_to(nes, NULL, CLEAR_LINE, 0u);
    nes->ppu.mask = 0x1eu;
    nes->ppu.mask_pending = 0x1eu;
    ppu_fixture_step_to(nes, NULL, CLEAR_LINE, 7u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step_to(nes, NULL, CLEAR_LINE, 60u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    ppu_fixture_step_to(nes, NULL, CLEAR_LINE + 2u, 5u);

    /* Corruption (41-04): the write after dot 7 lands on dot 10 and arms a seed, and the write
       after dot 60 lands on dot 63 and applies it. The seed is the secondary-OAM address after
       dot 10's step, from the documented rule (dot / 2 in dots 2-64) and not from the core: 5. The
       copy overwrites secondary-OAM byte 5, a byte of slot 1, with byte 0, and OAM row 5 with row
       0 (every Y there is out of range), so slot 5's bytes 20-23 and everything asserted below
       are untouched. The assertion keeps the scenario discriminating: a seed inside 20-23 would
       overwrite the stale slot and the sprite would not draw. */
    unsigned seed = oc_row(OC_CORRECT, 10u, 0u);
    CHECK_EQ_U64(seed, 5u);
    CHECK(seed < 20u || seed > 23u);
    CHECK_EQ_U64(nes->ppu.corrupt, 0u); /* applied once at dot 63 */
    for (unsigned b = 0u; b < 4u; ++b)
        if (s0_model_clear_reached(on, b) != 0)
            CHECK_EQ_U64(nes->ppu.secondary_oam[b], 0xffu);
    CHECK_EQ_U64(s0_model_clear_reached(on, 4u), 1u); /* dot 64, after the toggle */
    CHECK_EQ_U64(s0_model_clear_reached(on, 20u), 0u);
    for (unsigned x = 0u; x < NESTURBATOR_WIDTH; ++x) {
        int drawn = s0_model_slot_survives(S0_CORRECT, on, 20u) != 0 && x >= 0x30u && x <= 0x37u;
        CHECK_EQ_U64(pixels[(CLEAR_LINE + 1u) * NESTURBATOR_WIDTH + x],
                     (drawn ? SPRITE_COLOUR : BACKDROP));
    }
    CHECK_EQ_U64(s0_model_slot_survives(S0_CORRECT, on, 20u), 1u);
    CHECK_EQ_U64(s0_model_slot_survives(S0_CORRECT, on, 0u), 0u);
    if (s0_model_slot_survives(S0_WRONG_COUNT_DROPS, on, 20u) !=
        s0_model_slot_survives(S0_CORRECT, on, 20u))
        told_apart[S0_WRONG_COUNT_DROPS] = 1;
    ppu_fixture_free(nes);
}

/* ---- The $2004 view on the pre-render line ---- */

/* Dots 1-64 read $FF; on dots 65-256 the secondary-OAM byte at the counter, which stays 0. A
   model choice (no source states it), pinned here. Wrong: $FF. */
static void test_prerender_2004_view(void)
{
    struct nesturbator *nes = setup(SOLID);
    nes->ppu.secondary_oam[0] = 0x5au;
    nes->ppu.eval_latch = 0x33u;
    ppu_fixture_step_to(nes, NULL, 261u, 0u);
    nes->ppu.mask = 0x1eu;
    nes->ppu.mask_pending = 0x1eu;
    ppu_fixture_step_to(nes, NULL, 261u, 30u);
    CHECK_EQ_U64(nesturbator__ppu_register_read(nes, 0x2004u), 0xffu);
    ppu_fixture_step_to(nes, NULL, 261u, 100u);
    CHECK_EQ_U64(nesturbator__ppu_register_read(nes, 0x2004u),
                 s0_model_view(S0_CORRECT, nes->ppu.secondary_oam[0]));
    CHECK_EQ_U64(nesturbator__ppu_register_read(nes, 0x2004u), 0x5au);
    if (s0_model_view(S0_WRONG_VIEW_FF, 0x5au) != 0x5au)
        told_apart[S0_WRONG_VIEW_FF] = 1;
    /* The pre-render line left secondary OAM alone. */
    CHECK_EQ_U64(nes->ppu.secondary_oam[0], 0x5au);
    ppu_fixture_free(nes);
}

int main(void)
{
    test_stale_slot_draws_on_line_zero();
    test_line0_rows_match_model();
    test_stale_sprite_zero_flag();
    test_rendering_off_during_clear_keeps_unreached_slots();
    test_prerender_2004_view();
    /* Every wrong model gives a different result in at least one scenario. */
    for (int w = S0_WRONG_PRERENDER_CLEAR; w < S0_FLAW_COUNT; ++w) {
        if (told_apart[w] == 0)
            printf("wrong model %s is not told apart\n", FLAW_NAME[w]);
        CHECK(told_apart[w] != 0);
    }
    CHECK_DONE();
}
