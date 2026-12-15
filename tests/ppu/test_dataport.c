/* PDATA-01/02: rendering-time $2007 reads keep the old buffer until the
   fetch pipeline supplies the delayed value, including across save and load. */
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "ppu_fixture.h"

static struct nesturbator *start(void)
{
    struct nesturbator *nes = ppu_fixture_load(0u, 0u);
    memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
    nes->ppu.scanline = 10u;
    nes->ppu.dot = 0u;
    nes->ppu.mask = 0x18u;
    nes->ppu.mask_pending = 0x18u;
    nes->ppu.nametable[0x3c0u] = 0x37u;
    ppu_fixture_step_to(nes, NULL, 10u, 96u);
    return nes;
}

static void test_pending_read_and_state(void)
{
    struct nesturbator *nes = start();
    nes->ppu.v = 0u;
    nes->ppu.read_buffer = 0xa5u;

    /* NESdev PPU rendering places the attribute read on dot 100 (the even
       D+4 read dot here); its address is $23C0 | (v & $0C00) | ((v >> 4) & $38)
       | ((v >> 2) & 7), so this fixture supplies $37. No normal v increment
       dot falls between 97 and 100. */
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
    CHECK_EQ_U64(nes->ppu.dp_wait, 5u);
    CHECK_EQ_HEX(nes->ppu.v, 0u);

    ppu_fixture_step_to(nes, NULL, 10u, 98u);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0xa5u);
    CHECK_EQ_HEX(nes->ppu.v, 0u);

    size_t state_size = nesturbator_state_size((nesturbator *)nes);
    uint8_t *state = malloc(state_size);
    uint8_t *continued = malloc(state_size);
    uint8_t *resumed = malloc(state_size);
    CHECK(state != NULL && continued != NULL && resumed != NULL);
    if (state == NULL || continued == NULL || resumed == NULL) {
        free(state);
        free(continued);
        free(resumed);
        ppu_fixture_free(nes);
        return;
    }

    /* Two later dots have run, leaving dp_wait=3. */
    CHECK_EQ_U64(nes->ppu.dp_wait, 3u);
    nes->ticks = nes->ppu.ppu_ticks;
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)nes, state, state_size), NESTURBATOR_OK);

    struct nesturbator *copy = start();
    CHECK_EQ_U64(nesturbator_load_state((nesturbator *)copy, state, state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(copy->ppu.dp_wait, 3u);

    ppu_fixture_step_to(nes, NULL, 10u, 100u);
    ppu_fixture_step_to(copy, NULL, 10u, 100u);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0xa5u);
    CHECK_EQ_HEX(copy->ppu.read_buffer, nes->ppu.read_buffer);
    CHECK_EQ_HEX(nes->ppu.v, 0u);

    ppu_fixture_step(nes, NULL);
    ppu_fixture_step(copy, NULL);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0x37u);
    CHECK_EQ_HEX(copy->ppu.read_buffer, nes->ppu.read_buffer);
    CHECK_EQ_HEX(nes->ppu.v, 0x1001u); /* the chosen load dot applies coarse X and Y */
    CHECK_EQ_HEX(copy->ppu.v, nes->ppu.v);
    nes->ticks = nes->ppu.ppu_ticks;
    copy->ticks = copy->ppu.ppu_ticks;
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)nes, continued, state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)copy, resumed, state_size), NESTURBATOR_OK);
    CHECK(memcmp(continued, resumed, state_size) == 0);

    free(state);
    free(continued);
    free(resumed);
    ppu_fixture_free(copy);
    ppu_fixture_free(nes);
}

int main(void)
{
    test_pending_read_and_state();
    CHECK_DONE();
}
