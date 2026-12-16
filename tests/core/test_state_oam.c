/* OAM-06 (STATE-02, D-08): in-flight OAM evaluation save/load continuation.
   A state saved at each named cutpoint of sprite evaluation is loaded into a
   poisoned instance and must resume to the same complete state bytes and the
   same video and audio digests as the uninterrupted run. The cutpoints cover
   the first found sprite, a copy, the address walk, a fetch slot, the
   dots-321-340 $2004 read window, a frozen overflow latch and a pending $2001
   rendering-enable transition, the walk past the 64th entry and the
   secondary-OAM clear, and a pending and an applied OAM corruption. Field-omission controls zero
   the delay field, and the pending corruption byte, in one loaded copy and show the continuation
   diverges. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "nesturbator.h"
#include "../check.h"
#include "../state_test.h"
#include "../ppu/ppu_fixture.h"

#define CONTINUE_FRAMES 2u

struct cutpoint {
    const char *name;
    uint16_t scanline, dot;
    int eight; /* nonzero: eight in-range sprites, so evaluation latches */
    int read_2004;
};

static const struct cutpoint CUTPOINTS[] = {
    {"first found", 100u, 66u, 0, 0},
    {"copy", 100u, 70u, 0, 0},
    {"miss/full walk", 100u, 130u, 0, 0},
    {"fetch 258", 100u, 258u, 0, 0},
    {"fetch 262", 100u, 262u, 0, 0},
    {"read window", 100u, 324u, 0, 1},
    {"frozen latch", 100u, 140u, 1, 0},
    {"pending $2001", 100u, 200u, 0, 0},
    {"done state", 100u, 230u, 0, 0},
    {"mid clear", 100u, 32u, 0, 0},
    {"fetch $2004", 100u, 270u, 0, 1},
    /* Sprite output units in flight. Eight sprites sit at X 0-7, so at line 101 dot 5 the first
       units are drawing and part shifted, with the other lanes waiting; at line 100 dot 300
       every unit is loaded and drawing with its counter holding X; at dot 340 all are waiting. */
    {"units line 101 dot 5", 101u, 5u, 1, 0},
    {"units line 101 dot 12", 101u, 12u, 1, 0},
    {"units loaded, drawing", 100u, 300u, 1, 0},
    {"units waiting", 100u, 340u, 1, 0},
    /* OAM corruption. Rendering goes off with a write after dot 7 (landing on dot 10, seed 5,
       pending byte $85) and the state is taken on dot 20 with rendering off; rendering comes back
       after the load. The second state is taken after the copy was applied. */
    {"corrupt pending", 100u, 20u, 0, 0},
    {"corrupt applied", 100u, 30u, 0, 0},
    /* The pre-render fetch loaded a stale slot (Y 5, X $40) into a waiting unit and $2001 = 0
       landed on dot 327, before the dot-339 restart. The state is taken on line 0 dot 10 with
       rendering off; the unit must still start at X = $40 in both copies. */
    {"line 0 after 261 disable", 0u, 10u, 0, 0},
};

/* Two sprites are in range and the rest miss, so the primary address walk runs
   after the copies. With `eight`, every sprite is in range so eight copies fill
   secondary OAM and raise the overflow latch. */
static void setup_sprites(struct nesturbator *nes, int eight)
{
    for (uint16_t sprite = 0u; sprite < 64u; ++sprite) {
        uint16_t base = (uint16_t)(sprite * 4u);
        int in_range = eight != 0 ? sprite < 8u : sprite < 2u;
        nes->ppu.oam[base + 0u] = in_range != 0 ? 100u : 0u;
        nes->ppu.oam[base + 1u] = (uint8_t)(1u + (sprite & 7u));
        nes->ppu.oam[base + 2u] = 0u;
        nes->ppu.oam[base + 3u] = (uint8_t)(sprite & 7u);
    }
    /* Non-zero background and sprite pattern data, so enabling rendering
       changes visible pixels. CHR ROM is a writable copy in the fixture. */
    for (size_t i = 0u; i < 8192u; ++i)
        nes->cart.chr[i] = (uint8_t)(i & 0xffu);
    for (size_t i = 0u; i < sizeof nes->ppu.nametable; ++i)
        nes->ppu.nametable[i] = 0x00u;
    for (size_t i = 0u; i < sizeof nes->ppu.palette; ++i)
        nes->ppu.palette[i] = (uint8_t)((i & 0x3fu) | 1u);
    nes->ppu.palette[0] = 0x0fu;
    nes->ppu.mask = 0x1eu;                 /* background, sprites, leftmost pixels */
    nes->ppu.mask_pending = nes->ppu.mask; /* no transition pending */
    nes->ppu.mask_delay = 0u;
}

/* Advance the PPU one dot at a time until it reaches (scanline, dot). */
static void run_to(struct nesturbator *nes, uint16_t scanline, uint16_t dot)
{
    unsigned guard = 0u;
    while (!(nes->ppu.scanline == scanline && nes->ppu.dot == dot)) {
        nesturbator__ppu_run_until(nes, nes->ppu.ppu_ticks + 8u);
        CHECK(++guard < 200000u);
    }
}

static void save_compare(struct nesturbator *a, struct nesturbator *b, uint32_t *video_a,
                         uint32_t *audio_a, uint32_t *video_b, uint32_t *audio_b)
{
    size_t size = nesturbator_state_size(a);
    uint8_t *final_a = (uint8_t *)malloc(size);
    uint8_t *final_b = (uint8_t *)malloc(size);
    CHECK(final_a != NULL && final_b != NULL);
    for (uint32_t frame = 0u; frame < CONTINUE_FRAMES; ++frame) {
        uint16_t buttons = st_buttons(frame + 1u);
        CHECK_EQ_U64(st_frame(a, buttons, &video_a[frame], &audio_a[frame], NULL, NULL),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(st_frame(b, buttons, &video_b[frame], &audio_b[frame], NULL, NULL),
                     NESTURBATOR_OK);
    }
    CHECK_EQ_U64(nesturbator_save_state(a, final_a, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(b, final_b, size), NESTURBATOR_OK);
    CHECK(memcmp(final_a, final_b, size) == 0);
    free(final_b);
    free(final_a);
}

static void run_cutpoint(const struct cutpoint *cut)
{
    struct nesturbator *a = ppu_fixture_load(0u, 0u);
    struct nesturbator *b = ppu_fixture_load(0u, 0u);
    size_t size;
    uint8_t *state;
    uint8_t window_a = 0u, window_b = 0u;
    uint32_t video_a[CONTINUE_FRAMES], audio_a[CONTINUE_FRAMES];
    uint32_t video_b[CONTINUE_FRAMES], audio_b[CONTINUE_FRAMES];

    setup_sprites(a, cut->eight);
    /* CHR ROM is cartridge identity, not saved state: give the twin the same
       pattern data the reference renders with. */
    memcpy(b->cart.chr, a->cart.chr, 8192u);
    if (strncmp(cut->name, "corrupt", 7u) == 0) {
        run_to(a, 100u, 7u);
        nesturbator__ppu_register_write(a, 0x2001u, 0x00u);
        if (strcmp(cut->name, "corrupt applied") == 0) {
            run_to(a, 100u, 20u);
            nesturbator__ppu_register_write(a, 0x2001u, 0x1eu); /* lands on dot 23 */
        }
    }
    if (strcmp(cut->name, "line 0 after 261 disable") == 0) {
        run_to(a, 261u, 70u);
        a->ppu.secondary_oam[0] = 5u;
        a->ppu.secondary_oam[1] = 1u;
        a->ppu.secondary_oam[2] = 0u;
        a->ppu.secondary_oam[3] = 0x40u;
        run_to(a, 261u, 324u);
        nesturbator__ppu_register_write(a, 0x2001u, 0x00u); /* lands on dot 327 */
    }
    run_to(a, cut->scanline, cut->dot);

    /* The cutpoint's in-flight values are the ones the state must carry. */
    if (strcmp(cut->name, "first found") == 0) {
        CHECK_EQ_U64(a->ppu.eval_count, 1u);
        CHECK_EQ_U64(a->ppu.eval_copy_remaining, 3u);
        CHECK_EQ_U64(a->ppu.oam2_addr, 1u);
        CHECK_EQ_U64(a->ppu.oam2_overflow, 0u);
    } else if (strcmp(cut->name, "frozen latch") == 0) {
        CHECK_EQ_U64(a->ppu.eval_count, 8u);
        CHECK_EQ_U64(a->ppu.oam2_overflow, 1u);
        CHECK_EQ_U64(a->ppu.oam2_addr, 0u);
    } else if (strcmp(cut->name, "mid clear") == 0) {
        CHECK_EQ_U64(a->ppu.eval_count, 0u);
        CHECK_EQ_U64(a->ppu.oam2_addr, 16u);
    } else if (strcmp(cut->name, "units line 101 dot 5") == 0) {
        /* Lanes 0-3 (X 0-3) have started, the rest wait: some drawing, some waiting. */
        CHECK(a->ppu.spr_halted != 0u && a->ppu.spr_halted != 0x8080808080808080ull);
    } else if (strcmp(cut->name, "units loaded, drawing") == 0) {
        CHECK_EQ_U64(a->ppu.spr_halted, 0x8080808080808080ull);
    } else if (strcmp(cut->name, "units waiting") == 0) {
        CHECK_EQ_U64(a->ppu.spr_halted, 0u);
    } else if (strcmp(cut->name, "corrupt pending") == 0) {
        CHECK_EQ_U64(a->ppu.corrupt, 0x85u);
        CHECK_EQ_U64(a->ppu.mask & 0x18u, 0u);
    } else if (strcmp(cut->name, "corrupt applied") == 0) {
        CHECK_EQ_U64(a->ppu.corrupt, 0u);
        CHECK_EQ_U64(a->ppu.mask & 0x18u, 0x18u);
        CHECK(memcmp(&a->ppu.oam[5u * 8u], &a->ppu.oam[0], 8u) == 0);
    } else if (strcmp(cut->name, "line 0 after 261 disable") == 0) {
        CHECK_EQ_U64(a->ppu.mask & 0x18u, 0u);
        CHECK_EQ_U64(a->ppu.spr_halted, 0u);
        CHECK_EQ_U64(a->ppu.spr_next, 0x40u);
    } else if (strcmp(cut->name, "done state") == 0) {
        CHECK_EQ_U64(a->ppu.eval_done, 1u);
    } else if (strcmp(cut->name, "pending $2001") == 0) {
        CHECK_EQ_U64(a->ppu.mask, 0x1eu);
        /* A rendering-enable change on an active line is pending for three dots. */
        nesturbator__ppu_register_write(a, 0x2001u, 0x00u);
        CHECK_EQ_U64(a->ppu.mask, 0x1eu);
        CHECK_EQ_U64(a->ppu.mask_pending, 0x00u);
        CHECK_EQ_U64(a->ppu.mask_delay, 3u);
    }
    if (cut->read_2004 != 0)
        window_a = nesturbator__ppu_register_read(a, 0x2004u);
    if (strcmp(cut->name, "fetch $2004") == 0)
        CHECK_EQ_U64(window_a, 1u); /* dot 270 is in slot 1's X dots; sprite 1's X is 1 */

    /* The state needs a tick count that covers the PPU position. */
    a->ticks = a->ppu.ppu_ticks;
    size = nesturbator_state_size(a);
    state = (uint8_t *)malloc(size);
    CHECK(state != NULL);
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);

    /* Load into a poisoned instance holding the same cartridge. */
    st_poison(b);
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    /* Every new in-flight field survives the round trip byte for byte. The
       behavioral omission control below can only exercise a field that changes
       a rendered pixel within the window: oam2_addr is read only by the $2004
       window (zero once the latch has frozen it) and by the fetch-counter
       wrap, so it is asserted directly here rather than through a digest. */
    CHECK_EQ_U64(b->ppu.oam2_addr, a->ppu.oam2_addr);
    CHECK_EQ_U64(b->ppu.oam2_overflow, a->ppu.oam2_overflow);
    CHECK_EQ_U64(b->ppu.mask_pending, a->ppu.mask_pending);
    CHECK_EQ_U64(b->ppu.mask_delay, a->ppu.mask_delay);
    CHECK_EQ_U64(b->ppu.eval_done, a->ppu.eval_done);
    CHECK_EQ_U64(b->ppu.corrupt, a->ppu.corrupt);
    /* The derived cache of the loaded copy is the running instance's. */
    CHECK_EQ_U64(b->ppu.spr_next, a->ppu.spr_next);
    /* A pending corruption lands when rendering comes back, in both copies. */
    if (strcmp(cut->name, "corrupt pending") == 0) {
        nesturbator__ppu_register_write(a, 0x2001u, 0x1eu);
        nesturbator__ppu_register_write(b, 0x2001u, 0x1eu);
    }
    if (cut->read_2004 != 0)
        window_b = nesturbator__ppu_register_read(b, 0x2004u);
    if (cut->read_2004 != 0)
        CHECK_EQ_U64(window_a, window_b);

    save_compare(a, b, video_a, audio_a, video_b, audio_b);
    for (uint32_t frame = 0u; frame < CONTINUE_FRAMES; ++frame) {
        CHECK_EQ_HEX(video_a[frame], video_b[frame]);
        CHECK_EQ_HEX(audio_a[frame], audio_b[frame]);
    }

    /* Behavioral field-omission control: the pending-$2001 cutpoint proves the
       serialized delay is live. Dropping it (the previous rebuild-from-mask
       workaround) makes the resumed copy keep rendering enabled and diverge in
       both video and the final state. */
    if (strcmp(cut->name, "pending $2001") == 0) {
        struct nesturbator *c = ppu_fixture_load(0u, 0u);
        uint8_t *final_a;
        uint8_t *final_c;
        st_poison(c);
        memcpy(c->cart.chr, a->cart.chr, 8192u);
        CHECK_EQ_U64(nesturbator_load_state(c, state, size), NESTURBATOR_OK);
        c->ppu.mask_delay = 0u;
        c->ppu.mask_pending = c->ppu.mask;
        final_a = (uint8_t *)malloc(size);
        final_c = (uint8_t *)malloc(size);
        CHECK(final_a != NULL && final_c != NULL);
        for (uint32_t frame = 0u; frame < CONTINUE_FRAMES; ++frame) {
            uint32_t v = 0u, au = 0u;
            CHECK_EQ_U64(st_frame(c, st_buttons(frame + 1u), &v, &au, NULL, NULL), NESTURBATOR_OK);
            if (frame == 0u)
                CHECK(v != video_a[0]);
        }
        CHECK_EQ_U64(nesturbator_save_state(a, final_a, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(c, final_c, size), NESTURBATOR_OK);
        CHECK(memcmp(final_a, final_c, size) != 0);
        free(final_c);
        free(final_a);
        ppu_fixture_free(c);
    }

    /* Corruption omission control: the pending byte is live. Dropping it from one loaded copy
       leaves OAM row 5 as it was, so the continuation's final state differs. */
    if (strcmp(cut->name, "corrupt pending") == 0) {
        struct nesturbator *c = ppu_fixture_load(0u, 0u);
        uint8_t *final_a = (uint8_t *)malloc(size);
        uint8_t *final_c = (uint8_t *)malloc(size);
        CHECK(final_a != NULL && final_c != NULL);
        st_poison(c);
        memcpy(c->cart.chr, a->cart.chr, 8192u);
        CHECK_EQ_U64(nesturbator_load_state(c, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(c->ppu.corrupt, 0x85u);
        c->ppu.corrupt = 0u;
        nesturbator__ppu_register_write(c, 0x2001u, 0x1eu);
        for (uint32_t frame = 0u; frame < CONTINUE_FRAMES; ++frame) {
            uint32_t v = 0u, au = 0u;
            CHECK_EQ_U64(st_frame(c, st_buttons(frame + 1u), &v, &au, NULL, NULL), NESTURBATOR_OK);
        }
        CHECK(memcmp(&a->ppu.oam[5u * 8u], &a->ppu.oam[0], 8u) == 0);
        CHECK(memcmp(&c->ppu.oam[5u * 8u], &c->ppu.oam[0], 8u) != 0);
        CHECK_EQ_U64(nesturbator_save_state(a, final_a, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(c, final_c, size), NESTURBATOR_OK);
        CHECK(memcmp(final_a, final_c, size) != 0);
        free(final_c);
        free(final_a);
        ppu_fixture_free(c);
    }

    free(state);
    ppu_fixture_free(b);
    ppu_fixture_free(a);
}

static void setup_dataport_cutpoint(struct nesturbator *nes)
{
    setup_sprites(nes, 0);
    nes->ppu.mask = 0x18u;
    nes->ppu.mask_pending = nes->ppu.mask;
    nes->ppu.mask_delay = 0u;
    nes->ppu.nametable[1u] = 0x2au;
    nes->ppu.nametable[0x32au] = 0x6bu;
    nes->ppu.nametable[0x3d5u] = 0x19u;
    nes->ppu.scanline = 10u;
    nes->ppu.dot = 0u;
    run_to(nes, 10u, 95u);
    nes->ppu.v = 0u;
    nes->ppu.read_buffer = 0xa5u;
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
    CHECK_EQ_U64(nes->ppu.dp_wait, 5u);
}

static void run_dataport_state_cutpoint(uint8_t want_wait, int omission_control)
{
    struct nesturbator *a = ppu_fixture_load(0u, 0u);
    struct nesturbator *b = ppu_fixture_load(0u, 0u);
    struct nesturbator *c = NULL;
    uint32_t video_a[CONTINUE_FRAMES], audio_a[CONTINUE_FRAMES];
    uint32_t video_b[CONTINUE_FRAMES], audio_b[CONTINUE_FRAMES];
    uint8_t *state = NULL, *expected_final = NULL, *control_final = NULL;
    size_t size = 0u;

    setup_dataport_cutpoint(a);
    for (uint8_t wait = 5u; wait > want_wait; --wait)
        ppu_fixture_step(a, NULL);
    CHECK_EQ_U64(a->ppu.dp_wait, want_wait);
    if (want_wait == 1u) {
        CHECK_EQ_HEX(a->ppu.fetch_byte, 0x2au);
        CHECK_EQ_HEX(a->ppu.bus_addr, 0x23c0u);
    } else if (want_wait == 0u) {
        CHECK_EQ_HEX(a->ppu.read_buffer, 0x6bu);
        CHECK_EQ_HEX(a->ppu.v, 0x1002u);
    }

    a->ticks = a->ppu.ppu_ticks;
    size = nesturbator_state_size((nesturbator *)a);
    state = (uint8_t *)malloc(size);
    expected_final = (uint8_t *)malloc(size);
    if (state == NULL || expected_final == NULL) {
        CHECK(0);
        goto done;
    }
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)a, state, size), NESTURBATOR_OK);

    st_poison(b);
    memcpy(b->cart.chr, a->cart.chr, 8192u);
    CHECK_EQ_U64(nesturbator_load_state((nesturbator *)b, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(b->ppu.dp_wait, want_wait);
    CHECK_EQ_HEX(b->ppu.fetch_byte, a->ppu.fetch_byte);
    save_compare(a, b, video_a, audio_a, video_b, audio_b);
    for (uint32_t frame = 0u; frame < CONTINUE_FRAMES; ++frame) {
        CHECK_EQ_HEX(video_a[frame], video_b[frame]);
        CHECK_EQ_HEX(audio_a[frame], audio_b[frame]);
    }
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)a, expected_final, size), NESTURBATOR_OK);

    if (omission_control != 0) {
        c = ppu_fixture_load(0u, 0u);
        st_poison(c);
        memcpy(c->cart.chr, a->cart.chr, 8192u);
        CHECK_EQ_U64(nesturbator_load_state((nesturbator *)c, state, size), NESTURBATOR_OK);
        if (omission_control == 1) {
            c->ppu.dp_wait = 0u;
            c->ppu.busy = c->ppu.mask_delay != 0u;
        } else {
            CHECK_EQ_U64(omission_control, 2u);
            CHECK_EQ_U64(c->ppu.dp_wait, 1u);
            c->ppu.fetch_byte ^= 0xffu;
        }
        for (uint32_t frame = 0u; frame < CONTINUE_FRAMES; ++frame) {
            uint32_t video = 0u, audio = 0u;
            CHECK_EQ_U64(
                st_frame((nesturbator *)c, st_buttons(frame + 1u), &video, &audio, NULL, NULL),
                NESTURBATOR_OK);
        }
        control_final = (uint8_t *)malloc(size);
        if (control_final == NULL) {
            CHECK(0);
        } else {
            CHECK_EQ_U64(nesturbator_save_state((nesturbator *)c, control_final, size),
                         NESTURBATOR_OK);
            CHECK(memcmp(expected_final, control_final, size) != 0);
        }
    }

done:
    free(control_final);
    free(expected_final);
    free(state);
    if (c != NULL)
        ppu_fixture_free(c);
    ppu_fixture_free(b);
    ppu_fixture_free(a);
}

static void test_dataport_state_cutpoints(void)
{
    /* Each pending countdown value resumes byte-identically, as does a state
       taken just after the ALE + Read load. The omissions prove both saved
       bytes affect continuation: dp_wait and the prior fetch pin byte. */
    run_dataport_state_cutpoint(5u, 0);
    run_dataport_state_cutpoint(3u, 1);
    run_dataport_state_cutpoint(1u, 2);
    run_dataport_state_cutpoint(0u, 0);
}

int main(void)
{
    for (size_t i = 0u; i < sizeof CUTPOINTS / sizeof CUTPOINTS[0]; ++i) {
        printf("cutpoint %s\n", CUTPOINTS[i].name);
        run_cutpoint(&CUTPOINTS[i]);
    }
    test_dataport_state_cutpoints();
    CHECK_DONE();
}
