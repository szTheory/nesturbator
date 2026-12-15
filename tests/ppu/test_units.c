/* The eight packed sprite output units (SPR-01, SPR-02). Expected values come from the
   documented rules in the comments, never from the core's own output. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../check.h"
#include "../state_test.h"
#include "internal.h"
#include "nesturbator.h"
#include "ppu_fixture.h"
#include "sprite_unit_model.h"

static uint16_t pixels[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
static uint16_t pixels_b[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];

/* Eight sprites on one line: slots 0-6 far to the right, slot 7 the sprite under test at
   `x`, with a solid pattern row (tile 1 low plane $FF, colour 1). */
static struct nesturbator *setup_line(uint8_t x)
{
    struct nesturbator *nes = ppu_fixture_load(0u, 0u);
    memset(pixels, 0, sizeof pixels);
    memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
    for (unsigned i = 0u; i < 8u; ++i) {
        nes->ppu.oam[i * 4u + 0u] = 9u; /* drawn on line 10 */
        nes->ppu.oam[i * 4u + 1u] = 1u;
        nes->ppu.oam[i * 4u + 2u] = 0u;
        nes->ppu.oam[i * 4u + 3u] = i == 7u ? x : (uint8_t)(0x90u + i * 8u);
    }
    memset(nes->cart.chr, 0, 8192u);
    for (unsigned row = 0u; row < 8u; ++row)
        nes->cart.chr[16u + row] = 0xffu;
    memset(nes->ppu.palette, 0, sizeof nes->ppu.palette);
    nes->ppu.palette[0] = 0x0fu;
    nes->ppu.palette[0x11] = 0x2au;
    nes->ppu.mask = 0x1eu;
    nes->ppu.mask_pending = 0x1eu;
    nes->ppu.mask_delay = 0u;
    nes->ppu.video_output = pixels;
    nes->ppu.video_pitch = NESTURBATOR_WIDTH;
    return nes;
}

/* One sprite goes OAM, fetch, packed unit, pixel and saved state. A sprite at X = $40 covers
   x = $40-$47 on its line [NESdev Wiki, PPU sprite evaluation: X is the left edge, eight
   pixels wide]. The $2004 read on dot 320 of the fetch line returns the X byte of slot 7, the
   byte that dot's fetch took [NESdev Wiki, PPU registers, OAMDATA during rendering]. */
static void test_one_sprite_end_to_end(void)
{
    struct nesturbator *a = setup_line(0x40u);
    struct nesturbator *b = ppu_fixture_load(0u, 0u);
    uint8_t *state;
    size_t size;

    ppu_fixture_step_to(a, NULL, 9u, 320u);
    CHECK_EQ_U64(nesturbator__ppu_register_read(a, 0x2004u), 0x40u);

    ppu_fixture_step_to(a, NULL, 10u, 0x45u);
    /* The unit for pixel x = $44 has been output, so a mid-sprite save has drawing units. */
    a->ticks = a->ppu.ppu_ticks;
    size = nesturbator_state_size(a);
    state = (uint8_t *)malloc(size);
    CHECK(state != NULL);
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
    memcpy(b->cart.chr, a->cart.chr, 8192u);
    st_poison(b);
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    memset(pixels_b, 0, sizeof pixels_b);
    b->ppu.video_output = pixels_b;
    b->ppu.video_pitch = NESTURBATOR_WIDTH;

    ppu_fixture_step_to(a, NULL, 11u, 5u);
    ppu_fixture_step_to(b, NULL, 11u, 5u);
    for (unsigned x = 0u; x < 0x100u; ++x) {
        uint16_t expect = (x >= 0x40u && x <= 0x47u) ? 0x2au : 0x0fu;
        if (x >= 0x90u && x < 0xd0u)
            continue; /* the other seven sprites */
        CHECK_EQ_U64(pixels[10u * NESTURBATOR_WIDTH + x], expect);
        if (x >= 0x45u)
            CHECK_EQ_U64(pixels_b[10u * NESTURBATOR_WIDTH + x], expect);
    }
    a->ticks = a->ppu.ppu_ticks;
    b->ticks = b->ppu.ppu_ticks;
    {
        uint8_t *sa = (uint8_t *)malloc(size);
        uint8_t *sb = (uint8_t *)malloc(size);
        CHECK(sa != NULL && sb != NULL);
        CHECK_EQ_U64(nesturbator_save_state(a, sa, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(b, sb, size), NESTURBATOR_OK);
        CHECK(memcmp(sa, sb, size) == 0);
        free(sb);
        free(sa);
    }
    free(state);
    ppu_fixture_free(b);
    ppu_fixture_free(a);
}

/* ---- Scenarios checked against the model in sprite_unit_model.h ---- */

#define PATTERN 0xd2u /* 1101 0010: an uneven pattern shows a lost or repeated bit */

struct scenario {
    const char *name;
    uint8_t x;
    int off_start; /* pixel x where rendering goes off, or -1: off since before dot 339 */
    int off_end;   /* pixel x where rendering is on again */
};

/* One sprite in slot 0 on line 10 with the pattern above in colour 1, nothing else on the line. */
static struct nesturbator *setup_single(uint8_t x, int solid_background)
{
    struct nesturbator *nes = setup_line(x);
    memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
    nes->ppu.oam[0] = 9u;
    nes->ppu.oam[1] = 1u;
    nes->ppu.oam[2] = 0u;
    nes->ppu.oam[3] = x;
    for (unsigned row = 0u; row < 8u; ++row)
        nes->cart.chr[16u + row] = PATTERN;
    if (solid_background != 0)
        for (unsigned row = 0u; row < 8u; ++row)
            nes->cart.chr[row] = 0xffu; /* background tile 0 is opaque everywhere */
    return nes;
}

/* $2001 written when the PPU stands after `dot` lands PPU_MASK_EFFECT_DELAY = 3 dots later, on
   dot + 3 [HWP.04], so a change meant for pixel x (dot x + 1) is written after dot x - 2. */
/* Corruption (41-04): each rendering change here lands on an active line, so turning rendering
   off arms a corruption with a seed from the secondary-OAM address (dot / 2 up to dot 64, rounded
   up from the copy count in dots 65-256, the loop address in 257-320), and turning it back on
   copies OAM row 0 over that row. Every sprite this test draws on line 10 was fetched before the
   toggles and the row checked is line 10, so the copy cannot change the pixels asserted; its
   effects on line 11 are not examined here (ppu.oam_corruption owns them). */
static void write_mask_for_pixel(struct nesturbator *nes, uint16_t line, int x, uint8_t value)
{
    ppu_fixture_step_to(nes, NULL, line, (uint16_t)(x - 2));
    nesturbator__ppu_register_write(nes, 0x2001u, value);
}

static void run_scenario(const struct scenario *sc, uint8_t row[NESTURBATOR_WIDTH])
{
    struct nesturbator *nes = setup_single(sc->x, 0);
    if (sc->off_start >= 0) {
        write_mask_for_pixel(nes, 10u, sc->off_start, 0x00u);
    } else {
        ppu_fixture_step_to(nes, NULL, 9u, 325u); /* lands on dot 328, before dot 339 */
        nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    }
    write_mask_for_pixel(nes, 10u, sc->off_end, 0x1eu);
    ppu_fixture_step_to(nes, NULL, 11u, 5u);
    for (unsigned x = 0u; x < NESTURBATOR_WIDTH; ++x)
        row[x] = pixels[10u * NESTURBATOR_WIDTH + x] == 0x2au;
    ppu_fixture_free(nes);
}

static void model_row(const struct scenario *sc,
                      void (*model)(const struct sprite_model_line *, uint8_t[256]),
                      uint8_t out[256])
{
    struct sprite_model_line in;
    uint8_t bit[256];
    memset(&in, 0, sizeof in);
    in.pattern = PATTERN;
    in.x = sc->x;
    in.render_at_339 = sc->off_start >= 0;
    for (int x = 0; x < 256; ++x)
        in.render_on[x] =
            sc->off_start >= 0 ? !(x >= sc->off_start && x < sc->off_end) : x >= sc->off_end;
    model(&in, bit);
    /* A sprite pixel shows only while rendering is on. */
    for (unsigned x = 0u; x < 256u; ++x)
        out[x] = (uint8_t)(bit[x] != 0u && in.render_on[x] != 0u);
}

static const struct scenario SCENARIOS[] = {
    /* The counter expires during forced blanking and the unit draws its stale bits when
       rendering returns (counters keep counting while off). */
    {"counter expires while off", 0x40u, 0x38, 0x50},
    /* The shifter holds its bits while off: all eight pixels are drawn, four before the blank
       and four after it. */
    {"shifter holds while off", 0x40u, 0x44, 0x4c},
    /* Rendering off across dot 339: the unit stays drawing and draws as soon as rendering
       returns, not at its X. */
    {"dot 339 with rendering off", 0x20u, -1, 0x10},
};

static void test_scenarios_match_model(void)
{
    typedef void (*model_fn)(const struct sprite_model_line *, uint8_t[256]);
    static const struct {
        const char *name;
        model_fn fn;
    } WRONG[] = {
        {"wrong_counters_need_rendering", sprite_model_wrong_counters_need_rendering},
        {"wrong_shift_while_off", sprite_model_wrong_shift_while_off},
        {"wrong_never_arm_at_339", sprite_model_wrong_never_arm_at_339},
        {"wrong_arm_always", sprite_model_wrong_arm_always},
    };
    int differs[sizeof WRONG / sizeof WRONG[0]] = {0};
    for (size_t i = 0u; i < sizeof SCENARIOS / sizeof SCENARIOS[0]; ++i) {
        uint8_t core[NESTURBATOR_WIDTH], want[256], other[256];
        unsigned drawn = 0u;
        run_scenario(&SCENARIOS[i], core);
        model_row(&SCENARIOS[i], sprite_model_correct, want);
        for (unsigned x = 0u; x < 256u; ++x) {
            drawn += want[x];
            CHECK_EQ_U64(core[x], want[x]);
        }
        CHECK(drawn != 0u); /* a scenario that draws nothing would pass any model */
        for (size_t w = 0u; w < sizeof WRONG / sizeof WRONG[0]; ++w) {
            model_row(&SCENARIOS[i], WRONG[w].fn, other);
            if (memcmp(want, other, 256u) != 0)
                differs[w] = 1;
        }
    }
    /* Every wrong model gives a different row in at least one scenario. */
    for (size_t w = 0u; w < sizeof WRONG / sizeof WRONG[0]; ++w) {
        if (differs[w] == 0)
            printf("wrong model %s is not told apart\n", WRONG[w].name);
        CHECK(differs[w] != 0);
    }
}

/* A sprite at X = $FF draws one pixel at x = 255 and never sets the sprite-zero hit, even over an
   opaque background [NESdev Wiki, PPU OAM: the hit does not happen at x = 255; AccuracyCoin
   Stale Sprite Shift Regs subtest 4]. */
static void test_x_ff_draws_one_pixel_and_never_hits(void)
{
    struct nesturbator *nes = setup_single(0xffu, 1);
    ppu_fixture_step_to(nes, NULL, 11u, 5u);
    CHECK_EQ_U64(pixels[10u * NESTURBATOR_WIDTH + 255u], 0x2au);
    CHECK(pixels[10u * NESTURBATOR_WIDTH + 254u] != 0x2au);
    CHECK_EQ_U64(nes->ppu.status & 0x40u, 0u);
    ppu_fixture_free(nes);
}

/* The background shifters hold their bits while rendering is off (SPR-02). Rendering is off on
   dots 22-59 of line 10, a stretch with no background fetch, so the 16-bit pattern shifters read
   at the last off dot what they read at the last dot before it. The wrong model shifts them on
   every dot. [AccuracyCoin Stale BG Shift Registers subtest 3: the BG shifters are not clocked
   in HBlank] */
static void test_background_shifters_hold_while_off(void)
{
    struct nesturbator *nes = setup_single(0x80u, 1);
    uint16_t before_lo, before_hi, after_lo, after_hi;
    ppu_fixture_step_to(nes, NULL, 10u, 19u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u); /* lands on dot 22 */
    ppu_fixture_step_to(nes, NULL, 10u, 21u);
    before_lo = nes->ppu.bg_shift_lo;
    before_hi = nes->ppu.bg_shift_hi;
    CHECK(before_lo != 0u);
    ppu_fixture_step_to(nes, NULL, 10u, 57u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu); /* lands on dot 60 */
    ppu_fixture_step_to(nes, NULL, 10u, 59u);
    CHECK_EQ_U64(nes->ppu.mask & 0x18u, 0u); /* still off on the last dot of the interval */
    after_lo = nes->ppu.bg_shift_lo;
    after_hi = nes->ppu.bg_shift_hi;
    CHECK_EQ_U64(after_lo, sprite_model_bg_hold(before_lo, 38u));
    CHECK_EQ_U64(after_hi, sprite_model_bg_hold(before_hi, 38u));
    CHECK(after_lo != sprite_model_wrong_bg_shift_while_off(before_lo, 38u));
    ppu_fixture_free(nes);
}

int main(void)
{
    test_one_sprite_end_to_end();
    test_scenarios_match_model();
    test_x_ff_draws_one_pixel_and_never_hits();
    test_background_shifters_hold_while_off();
    CHECK_DONE();
}
