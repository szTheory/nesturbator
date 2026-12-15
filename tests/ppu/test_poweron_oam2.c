/* WR-01 of the Phase 41 review: secondary OAM at power-on. Rendering that is switched on during
   the first vblank reaches the pre-render line without any clear or evaluation having run, so
   its fetch loads whatever secondary OAM holds. Power-on holds $FF in every byte, the value the
   clear writes and the value of a slot that holds no sprite: nothing is drawn on line 0 and, in
   8x16 mode, every slot fetches tile $FF (A12 high), so an MMC3 clocks once on the pre-render
   line. A zero-filled secondary OAM reads as Y 0, tile 0 on every slot, which draws tile 0 row 5
   at X = 0 on line 0 and keeps A12 low. The real power-on contents are not documented; the
   choice follows the cleared state the pre-render line otherwise sees. */
#include <stdint.h>
#include <string.h>

#include "../check.h"
#include "internal.h"
#include "nesturbator.h"
#include "ppu_fixture.h"

#define BACKDROP 0x0fu
#define SPRITE_COLOUR 0x2au

static uint16_t pixels[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];

static void test_line0_of_the_first_frame_is_empty(void)
{
    struct nesturbator *nes = ppu_fixture_load(0u, 0u);
    unsigned drawn = 0u;
    memset(nes->cart.chr, 0, 8192u);
    for (unsigned row = 0u; row < 8u; ++row)
        nes->cart.chr[0x1000u + row] = 0xffu; /* sprite tile 0 at $1000, every row solid */
    memset(nes->ppu.palette, 0, sizeof nes->ppu.palette);
    nes->ppu.palette[0] = BACKDROP;
    nes->ppu.palette[0x11] = SPRITE_COLOUR;
    nes->ppu.video_output = pixels;
    nes->ppu.video_pitch = NESTURBATOR_WIDTH;
    memset(pixels, 0, sizeof pixels);
    nes->ppu.control = 0x08u; /* sprites at $1000 */
    ppu_fixture_step_to(nes, NULL, 245u, 10u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    ppu_fixture_step_to(nes, NULL, 1u, 5u); /* the first rendered frame's line 0 is complete */
    for (unsigned x = 0u; x < NESTURBATOR_WIDTH; ++x) {
        if (pixels[x] == SPRITE_COLOUR)
            drawn++;
    }
    CHECK_EQ_U64(drawn, 0u);
    ppu_fixture_free(nes);
}

/* Latch $FF and a reload request, as test_mmc3.c does; after n clocks the counter reads 256 - n. */
static unsigned prerender_clocks(uint8_t control)
{
    struct nesturbator *nes = ppu_fixture_load_mmc3(0u);
    unsigned clocks;
    unsigned dots = 0u; /* the board's A12 filter counts CPU cycles */
    nes->ppu.control = control;
    ppu_fixture_step_to(nes, &dots, 245u, 10u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x1eu);
    nes->map.ops.cpu_write(nes, 0xc000u, 0xffu, nes->cpu_cycle);
    nes->map.ops.cpu_write(nes, 0xc001u, 0x00u, nes->cpu_cycle);
    ppu_fixture_step_to(nes, &dots, 261u, 330u);
    clocks = nes->mapper.reg.mmc3.reload != 0u ? 0u : 256u - nes->mapper.reg.mmc3.counter;
    ppu_fixture_free(nes);
    return clocks;
}

static void test_mmc3_8x16_a12_on_the_first_pre_render_line(void)
{
    /* 8x16, background at $0000: only the sprite fetch can raise A12, and tile $FF is odd. */
    CHECK_EQ_U64(prerender_clocks(0x20u), 1u);
    /* 8x8 sprites at $0000 never raise it. */
    CHECK_EQ_U64(prerender_clocks(0x00u), 0u);
}

int main(void)
{
    test_line0_of_the_first_frame_is_empty();
    test_mmc3_8x16_a12_on_the_first_pre_render_line();
    CHECK_DONE();
}
