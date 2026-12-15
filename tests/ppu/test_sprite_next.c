/* The derived spr_next cache (SPR-01, SPR-02, CR-01 and WR-02 of the Phase 41 review): the
   earliest X at which a waiting sprite unit starts. It is not saved, a load rebuilds it from the
   counters, so a running instance is right only when its own cache always equals that rebuild.
   One case reproduces the pre-render line after the dot 257-320 fetch rewrote the counters and
   rendering went off before dot 339; the matrix compares the live cache with a rebuild after every
   dot of rendering toggles at dots 257, 300, 330 and 339 of a visible and the pre-render line on
   odd and even frames, both directions. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../check.h"
#include "internal.h"
#include "nesturbator.h"
#include "ppu_fixture.h"

/* What a loaded copy would hold: the rebuild of this instance's counters and halted bits. */
static uint16_t rebuilt_next(const struct nesturbator *nes)
{
    struct nesturbator__ppu copy = nes->ppu;
    nesturbator__ppu_rebuild_sprite_next(&copy);
    return copy.spr_next;
}

/* The derived spr_live flag a loaded copy would hold: whether any shifter bit is set. */
static uint8_t rebuilt_live(const struct nesturbator *nes)
{
    struct nesturbator__ppu copy = nes->ppu;
    nesturbator__ppu_rebuild_sprite_next(&copy);
    return copy.spr_live;
}

static void fill_patterns(struct nesturbator *nes)
{
    for (size_t i = 0u; i < 8192u; ++i)
        nes->cart.chr[i] = (uint8_t)(i & 0xffu);
    for (size_t i = 0u; i < sizeof nes->ppu.palette; ++i)
        nes->ppu.palette[i] = (uint8_t)((i & 0x3fu) | 1u);
}

/* CR-01. Rendering is on across the pre-render fetch, so slot 0 (Y 5, tile 1, X $40) is fetched
   into a waiting unit, and $2001 = 0 written at dot 324 lands at dot 327, before the dot-339
   restart. Line 0 then runs with rendering off: the unit must still start at X = $40, in the
   running instance and in a save and load copy taken at line 0 dot 10. */
static void test_disable_after_prerender_fetch(void)
{
    struct nesturbator *a = ppu_fixture_load(0u, 0u);
    struct nesturbator *b = ppu_fixture_load(0u, 0u);
    uint8_t *sa, *sb;
    size_t size;
    memset(a->ppu.oam, 0xff, sizeof a->ppu.oam);
    memset(a->ppu.secondary_oam, 0xff, sizeof a->ppu.secondary_oam);
    memset(a->cart.chr, 0, 8192u);
    a->cart.chr[16] = 0xffu; /* tile 1 row 0 */
    memcpy(b->cart.chr, a->cart.chr, 8192u);
    /* Rendering is on from the start, so line 239 dot 339 puts every unit in waiting; the stale
       slot is written after that, once the pre-render line is under way. */
    a->ppu.mask = 0x1eu;
    a->ppu.mask_pending = 0x1eu;
    ppu_fixture_step_to(a, NULL, 261u, 70u);
    CHECK_EQ_U64(a->ppu.spr_halted, 0u);
    a->ppu.secondary_oam[0] = 5u;
    a->ppu.secondary_oam[1] = 1u;
    a->ppu.secondary_oam[2] = 0u;
    a->ppu.secondary_oam[3] = 0x40u;
    ppu_fixture_step_to(a, NULL, 261u, 324u);
    nesturbator__ppu_register_write(a, 0x2001u, 0x00u); /* lands on dot 327 */
    ppu_fixture_step_to(a, NULL, 0u, 10u);
    CHECK_EQ_U64(a->ppu.mask & 0x18u, 0u);
    CHECK_EQ_U64(a->ppu.spr_next, 0x40u);
    CHECK_EQ_U64(a->ppu.spr_next, rebuilt_next(a));

    a->ticks = a->ppu.ppu_ticks;
    size = nesturbator_state_size(a);
    sa = (uint8_t *)malloc(size);
    sb = (uint8_t *)malloc(size);
    CHECK(sa != NULL && sb != NULL);
    CHECK_EQ_U64(nesturbator_save_state(a, sa, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(b, sa, size), NESTURBATOR_OK);
    CHECK_EQ_U64(b->ppu.spr_next, 0x40u);

    ppu_fixture_step_to(a, NULL, 0u, 100u);
    ppu_fixture_step_to(b, NULL, 0u, 100u);
    CHECK((a->ppu.spr_halted & 0x80u) != 0u); /* lane 0 started at X = $40 */
    CHECK_EQ_U64(a->ppu.spr_halted, b->ppu.spr_halted);
    CHECK_EQ_U64(a->ppu.spr_cnt, b->ppu.spr_cnt);
    CHECK_EQ_U64(a->ppu.spr_next, b->ppu.spr_next);
    a->ticks = a->ppu.ppu_ticks;
    b->ticks = b->ppu.ppu_ticks;
    CHECK_EQ_U64(nesturbator_save_state(a, sa, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(b, sb, size), NESTURBATOR_OK);
    CHECK(memcmp(sa, sb, size) == 0);
    free(sb);
    free(sa);
    ppu_fixture_free(b);
    ppu_fixture_free(a);
}

static const uint16_t TOGGLE_LINES[] = {100u, 261u};
static const uint16_t TOGGLE_DOTS[] = {257u, 300u, 330u, 339u};

/* Eight sprites in range of lines 100 and 261 at spread X, so lanes wait, start and end apart. */
static void matrix_setup(struct nesturbator *nes, uint8_t odd, uint8_t rendering)
{
    for (unsigned sprite = 0u; sprite < 64u; ++sprite) {
        unsigned base = sprite * 4u;
        int in_range = sprite < 8u;
        nes->ppu.oam[base + 0u] = in_range ? 100u : 0xffu;
        nes->ppu.oam[base + 1u] = (uint8_t)(1u + sprite);
        nes->ppu.oam[base + 2u] = 0u;
        nes->ppu.oam[base + 3u] = (uint8_t)(sprite * 29u + 3u);
    }
    fill_patterns(nes);
    nes->ppu.odd_frame = odd;
    nes->ppu.mask = rendering != 0u ? 0x1eu : 0x00u;
    nes->ppu.mask_pending = nes->ppu.mask;
    nes->ppu.mask_delay = 0u;
}

static void test_matrix(void)
{
    unsigned scenarios = 0u;
    for (unsigned li = 0u; li < 2u; ++li) {
        for (unsigned di = 0u; di < 4u; ++di) {
            for (unsigned odd = 0u; odd < 2u; ++odd) {
                for (unsigned rendering = 0u; rendering < 2u; ++rendering) {
                    struct nesturbator *nes = ppu_fixture_load(0u, 0u);
                    uint16_t line = TOGGLE_LINES[li];
                    uint16_t dot = TOGGLE_DOTS[di];
                    uint16_t after = (uint16_t)(line == 261u ? 0u : line + 1u);
                    matrix_setup(nes, (uint8_t)odd, (uint8_t)rendering);
                    ppu_fixture_step_to(nes, NULL, line, 200u);
                    if (line == 261u) {
                        /* Stale slots with spread X, as the pre-render fetch will load them. */
                        for (unsigned slot = 0u; slot < 8u; ++slot) {
                            nes->ppu.secondary_oam[slot * 4u + 0u] = 5u;
                            nes->ppu.secondary_oam[slot * 4u + 1u] = (uint8_t)(1u + slot);
                            nes->ppu.secondary_oam[slot * 4u + 2u] = 0u;
                            nes->ppu.secondary_oam[slot * 4u + 3u] = (uint8_t)(slot * 29u + 3u);
                        }
                    }
                    ppu_fixture_step_to(nes, NULL, line, (uint16_t)(dot - 1u));
                    nesturbator__ppu_register_write(nes, 0x2001u, rendering != 0u ? 0x00u : 0x1eu);
                    for (unsigned guard = 0u; guard < 800u; ++guard) {
                        ppu_fixture_step(nes, NULL);
                        if (nes->ppu.scanline == after && nes->ppu.dot >= 100u)
                            break;
                        if (nes->ppu.spr_live != rebuilt_live(nes)) {
                            printf("scenario line %u dot %u: spr_live %u at (%u,%u) after a "
                                   "shifter change\n",
                                   (unsigned)line, (unsigned)dot, (unsigned)nes->ppu.spr_live,
                                   (unsigned)nes->ppu.scanline, (unsigned)nes->ppu.dot);
                            CHECK(0);
                            break;
                        }
                        if (nes->ppu.spr_next != rebuilt_next(nes)) {
                            printf("scenario line %u dot %u odd %u rendering %u: at (%u,%u) live "
                                   "%u rebuilt %u\n",
                                   (unsigned)line, (unsigned)dot, odd, rendering,
                                   (unsigned)nes->ppu.scanline, (unsigned)nes->ppu.dot,
                                   (unsigned)nes->ppu.spr_next, (unsigned)rebuilt_next(nes));
                            CHECK(0);
                            break;
                        }
                    }
                    scenarios++;
                    ppu_fixture_free(nes);
                }
            }
        }
    }
    CHECK_EQ_U64(scenarios, 32u);
}

int main(void)
{
    test_disable_after_prerender_fetch();
    test_matrix();
    CHECK_DONE();
}
