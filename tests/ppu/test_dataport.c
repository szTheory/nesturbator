/* PDATA-01/02: rendering-time $2007 reads keep the old buffer until the
   fetch pipeline supplies the delayed value, including across save and load. */
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "../mapper_test.h"
#include "dataport_model.h"
#include "ppu_fixture.h"

static struct nesturbator *start_at(uint16_t dot)
{
    struct nesturbator *nes = ppu_fixture_load(0u, 0u);
    memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
    nes->ppu.scanline = 10u;
    nes->ppu.dot = 0u;
    nes->ppu.mask = 0x18u;
    nes->ppu.mask_pending = 0x18u;
    nes->ppu.nametable[0x3c0u] = 0x37u;
    ppu_fixture_step_to(nes, NULL, 10u, dot);
    return nes;
}

static struct nesturbator *start(void)
{
    return start_at(96u);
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
    const uint16_t modeled_v = dataport_model_access_v(nes->ppu.v, DATAPORT_MODEL);
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u),
                 dataport_model_return(0xa5u, 0x37u, DATAPORT_MODEL));
    CHECK_EQ_U64(nes->ppu.dp_wait, 5u);
    CHECK_EQ_HEX(nes->ppu.v, modeled_v);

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
    CHECK_EQ_HEX(nes->ppu.read_buffer, dataport_model_load_byte(1, 0x37u, 0u, DATAPORT_MODEL));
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

static void test_each_even_fetch_supplies_its_byte(void)
{
    static const struct {
        uint16_t dot;
        enum dataport_fetch_kind kind;
        uint8_t expected;
    } cases[] = {
        {98u, DATAPORT_FETCH_NAMETABLE, 0x11u},    {100u, DATAPORT_FETCH_ATTRIBUTE, 0x22u},
        {102u, DATAPORT_FETCH_PATTERN_LOW, 0x33u}, {104u, DATAPORT_FETCH_PATTERN_HIGH, 0x44u},
        {262u, DATAPORT_FETCH_SPRITE_SLOT, 0x55u},
    };

    for (size_t i = 0u; i < sizeof cases / sizeof cases[0]; ++i) {
        uint16_t access_dot = (uint16_t)(cases[i].dot - 4u);
        struct nesturbator *nes = ppu_fixture_load(0u, 0u);
        memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
        nes->ppu.scanline = 10u;
        nes->ppu.mask = 0x18u;
        nes->ppu.mask_pending = nes->ppu.mask;
        nes->ppu.nametable[0] = 3u;
        nes->ppu.nametable[1] = 3u;
        nes->ppu.nametable[0x3c0u] = 0x22u;
        nes->cart.chr[0x30u] = 0x33u;
        nes->cart.chr[0x38u] = 0x44u;
        if (cases[i].kind == DATAPORT_FETCH_SPRITE_SLOT) {
            ppu_fixture_step_to(nes, NULL, 10u, 256u);
            nes->ppu.secondary_oam[0] = 10u;
            nes->ppu.secondary_oam[1] = 2u;
            nes->ppu.secondary_oam[2] = 0u;
            nes->ppu.secondary_oam[3] = 0u;
            nes->cart.chr[0x20u] = cases[i].expected;
        }
        if (cases[i].kind == DATAPORT_FETCH_NAMETABLE)
            nes->ppu.nametable[0] = cases[i].expected;
        if (cases[i].kind == DATAPORT_FETCH_ATTRIBUTE)
            nes->ppu.nametable[0x3c0u] = cases[i].expected;
        if (cases[i].kind == DATAPORT_FETCH_PATTERN_LOW)
            nes->cart.chr[0x30u] = cases[i].expected;
        if (cases[i].kind == DATAPORT_FETCH_PATTERN_HIGH)
            nes->cart.chr[0x38u] = cases[i].expected;
        ppu_fixture_step_to(nes, NULL, 10u, access_dot);
        nes->ppu.v = cases[i].dot == 98u ? 0x041fu : 0u;
        if (cases[i].kind == DATAPORT_FETCH_PATTERN_LOW ||
            cases[i].kind == DATAPORT_FETCH_PATTERN_HIGH)
            nes->ppu.bg_nt = 3u;

        CHECK_EQ_U64(dataport_model_fetch_kind(cases[i].dot), cases[i].kind);
        nes->ppu.read_buffer = 0xa5u;
        CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
        ppu_fixture_step_to(nes, NULL, 10u, cases[i].dot);
        CHECK_EQ_HEX(nes->ppu.read_buffer, 0xa5u);
        ppu_fixture_step(nes, NULL);
        CHECK_EQ_HEX(nes->ppu.read_buffer,
                     dataport_model_load_byte(1, cases[i].expected, 0u, DATAPORT_MODEL));
        ppu_fixture_free(nes);
    }
}

static void test_odd_address_dot_uses_ale_latch_and_real_read(void)
{
    struct nesturbator *nes = start_at(95u);
    nes->ppu.v = 0u;
    /* Dot 98 reads NT byte $2A. Dot 99 presents the attribute address; the
       ALE + Read mechanism replaces its low byte with $2A and reads $232A. */
    nes->ppu.nametable[1u] = 0x2au;
    nes->ppu.nametable[0x32au] = 0x6bu;
    nes->ppu.read_buffer = 0xa5u;
    CHECK_EQ_U64(dataport_model_fetch_kind(99u), DATAPORT_FETCH_ADDRESS);
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
    ppu_fixture_step_to(nes, NULL, 10u, 99u);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0xa5u);
    CHECK_EQ_HEX(nes->ppu.fetch_byte, 0x2au);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x23c0u);
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.ale_latch, dataport_model_ale_latch(0x2au, 0u, DATAPORT_MODEL));
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x232au);
    CHECK_EQ_HEX(nes->ppu.read_buffer, dataport_model_load_byte(0, 0x2au, 0x6bu, DATAPORT_MODEL));
    ppu_fixture_free(nes);
}

static void test_palette_return_keeps_palette_alias_and_delays_buffer(void)
{
    for (unsigned greyscale = 0u; greyscale < 2u; ++greyscale) {
        struct nesturbator *nes = start();
        nes->ppu.v = 0x7f10u; /* fine-Y bit 14 plus mirrored palette address $3F10 */
        nes->ppu.palette[0] = 0x2du;
        nes->ppu.nametable[0x7f4u] = 0x37u;
        nes->ppu.mask = (uint8_t)(0x18u | greyscale);
        nesturbator__ppu_io_set(&nes->ppu, 0xc0u);
        nes->ppu.read_buffer = 0xa5u;
        const uint16_t bus_before = nes->ppu.bus_addr;
        const uint16_t v_before = nes->ppu.v;
        uint8_t expected =
            dataport_model_palette_return(0x2du, 0xc0u, (int)greyscale, DATAPORT_MODEL, 0xa5u);
        CHECK_EQ_HEX(expected, greyscale != 0u ? 0xe0u : 0xedu);
        CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), expected);
        CHECK_EQ_HEX(nes->ppu.read_buffer, 0xa5u);
        CHECK_EQ_U64(nes->ppu.dp_wait, 5u);
        CHECK_EQ_HEX(nes->ppu.v, v_before);
        CHECK_EQ_HEX(nes->ppu.bus_addr, bus_before);
        ppu_fixture_step_to(nes, NULL, 10u, 100u);
        CHECK_EQ_HEX(nes->ppu.read_buffer, 0xa5u);
        ppu_fixture_step(nes, NULL);
        CHECK_EQ_HEX(nes->ppu.read_buffer, 0x37u);
        ppu_fixture_free(nes);
    }
}

static void test_render_off_finishes_pending_load(void)
{
    struct nesturbator *nes = start();
    nes->ppu.v = 0x2000u;
    nes->ppu.nametable[0] = 0x5au;
    nes->ppu.read_buffer = 0xa5u;
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step_to(nes, NULL, 10u, 100u);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0xa5u);
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.mask & 0x18u, 0u);
    CHECK_EQ_HEX(nes->ppu.read_buffer,
                 dataport_model_render_off_load(0x5au, 0xa5u, DATAPORT_MODEL));
    CHECK_EQ_HEX(nes->ppu.v, 0x2001u);
    ppu_fixture_free(nes);
}

static void test_render_off_pending_load_uses_the_physical_address(void)
{
    struct nesturbator *nes = start();
    nes->ppu.v = 0x4fd8u; /* The fine-Y bit leaves physical CHR address $0FD8. */
    nes->cart.chr[0x0fd8u] = 0x5au;
    nes->ppu.read_buffer = 0xa5u;
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step_to(nes, NULL, 10u, 101u);
    CHECK_EQ_HEX(nes->ppu.mask & 0x18u, 0u);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0x5au);
    CHECK_EQ_HEX(nes->ppu.v, 0x4fd9u);
    ppu_fixture_free(nes);
}

static void test_immediate_read_flushes_pending_load(void)
{
    struct nesturbator *nes = start();
    nes->ppu.v = 0x2000u;
    nes->ppu.nametable[0] = 0x5au;
    nes->ppu.nametable[1] = 0x6bu;
    nes->ppu.read_buffer = 0xa5u;
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step_to(nes, NULL, 10u, 99u);
    CHECK_EQ_HEX(nes->ppu.mask & 0x18u, 0u);
    CHECK_EQ_U64(nes->ppu.dp_wait, 2u);

    /* The pending load supplies the return byte and advances v before the
       ordinary read fetches the next byte. Neither action stays pending. */
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0x5au);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0x6bu);
    CHECK_EQ_HEX(nes->ppu.v, 0x2002u);
    CHECK_EQ_U64(nes->ppu.dp_wait, 0u);
    CHECK_EQ_U64(nes->ppu.busy, 0u);
    ppu_fixture_step_to(nes, NULL, 10u, 101u);
    CHECK_EQ_HEX(nes->ppu.v, 0x2002u);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0x6bu);
    ppu_fixture_free(nes);
}

static void test_second_read_flushes_first_and_keeps_both_increments(void)
{
    struct nesturbator *nes = start_at(94u);
    nes->ppu.v = 0u;
    nes->ppu.read_buffer = 0xa5u;
    nes->cart.chr[0x0008u] = 0x2au;
    nes->ppu.nametable[0x002au] = 0x5au;
    nes->ppu.nametable[0x03c0u] = 0x37u;
    nes->cart.chr[0x0537u] = 0x6au;
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
    ppu_fixture_step_to(nes, NULL, 10u, 97u);
    const uint16_t before_flush = nes->ppu.v;
    const uint16_t after_first = dataport_model_increment(before_flush);
    CHECK_EQ_HEX(nes->ppu.fetch_byte, 0x2au);
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0x5au);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0x5au);
    CHECK_EQ_HEX(nes->ppu.v, after_first);
    CHECK_EQ_U64(nes->ppu.dp_wait, 5u);
    CHECK_EQ_U64(dataport_model_overlap_increment_count(DATAPORT_MODEL), 2u);
    ppu_fixture_step_to(nes, NULL, 10u, 101u);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0x5au);
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0x6au);
    CHECK_EQ_HEX(nes->ppu.v, dataport_model_increment(after_first));
    CHECK_EQ_U64(nes->ppu.dp_wait, 0u);
    ppu_fixture_free(nes);
}

static void test_rendering_write_and_render_off_paths_are_immediate(void)
{
    struct nesturbator *nes = start();
    nes->ppu.v = 0x2001u;
    nes->ppu.nametable[1] = 0x12u;
    nesturbator__ppu_register_write(nes, 0x2007u, 0x6au);
    CHECK_EQ_HEX(nes->ppu.nametable[1], 0x6au);
    CHECK_EQ_U64(nes->ppu.dp_wait, 0u);
    CHECK(dataport_model_write_visible_at_access(DATAPORT_MODEL));
    ppu_fixture_free(nes);

    nes = start();
    nes->ppu.mask = 0u;
    nes->ppu.v = 0x2000u;
    nes->ppu.nametable[0] = 0x5cu;
    nes->ppu.read_buffer = 0xa5u;
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0xa5u);
    CHECK_EQ_HEX(nes->ppu.read_buffer, 0x5cu);
    CHECK_EQ_HEX(nes->ppu.v, 0x2001u);
    CHECK_EQ_U64(nes->ppu.dp_wait, 0u);
    ppu_fixture_free(nes);
}

static void test_reset_clears_pending_load(void)
{
    struct nesturbator *nes = start();
    nes->ppu.v = 0u;
    CHECK_EQ_HEX(nesturbator__ppu_register_read(nes, 0x2007u), 0u);
    CHECK_EQ_U64(nes->ppu.dp_wait, 5u);
    nesturbator__ppu_reset(nes);
    CHECK_EQ_U64(nes->ppu.dp_wait, 0u);
    CHECK_EQ_U64(nes->ppu.busy, 0u);
    ppu_fixture_free(nes);
}

static void test_mmc3_edge_log_matches_control_run(void)
{
    struct mapper_test_edge baseline[MAPPER_TEST_EDGE_CAP];
    unsigned baseline_first, baseline_count;
    struct nesturbator *control = ppu_fixture_load_mmc3(0u);
    memset(control->ppu.oam, 0xff, sizeof control->ppu.oam);
    control->ppu.scanline = 10u;
    control->ppu.control = 0x10u; /* background pattern table $1000 */
    control->ppu.mask = 0x18u;
    control->ppu.mask_pending = control->ppu.mask;
    control->ppu.nametable[0x3c0u] = 0x37u;
    control->ppu.v = 0u;
    mapper_test_install(control, NESTURBATOR_WATCH_PPU_A12);
    ppu_fixture_step_to(control, NULL, 10u, 102u);
    CHECK_EQ_HEX(control->ppu.bus_addr & 0x1000u, 0x1000u);
    CHECK_EQ_U64(control->map.a12, 1u);
    baseline_first = mapper_test_edge_count;
    ppu_fixture_step_to(control, NULL, 10u, 107u);
    baseline_count = mapper_test_edge_count - baseline_first;
    CHECK(baseline_count > 0u);
    CHECK(baseline_count <= MAPPER_TEST_EDGE_CAP);
    memcpy(baseline, &mapper_test_edges[baseline_first], baseline_count * sizeof baseline[0]);

    struct nesturbator *with_read = ppu_fixture_load_mmc3(0u);
    memset(with_read->ppu.oam, 0xff, sizeof with_read->ppu.oam);
    with_read->ppu.scanline = 10u;
    with_read->ppu.control = 0x10u;
    with_read->ppu.mask = 0x18u;
    with_read->ppu.mask_pending = with_read->ppu.mask;
    with_read->ppu.nametable[0x3c0u] = 0x37u;
    with_read->ppu.v = 0u;
    mapper_test_install(with_read, NESTURBATOR_WATCH_PPU_A12);
    ppu_fixture_step_to(with_read, NULL, 10u, 102u);
    CHECK_EQ_HEX(with_read->ppu.bus_addr & 0x1000u, 0x1000u);
    CHECK_EQ_U64(with_read->map.a12, 1u);
    unsigned with_read_first = mapper_test_edge_count;
    with_read->ppu.read_buffer = 0xa5u;
    CHECK_EQ_HEX(nesturbator__ppu_register_read(with_read, 0x2007u), 0xa5u);
    ppu_fixture_step_to(with_read, NULL, 10u, 107u);
    CHECK_EQ_U64(mapper_test_edge_count - with_read_first, baseline_count);
    for (unsigned i = 0u; i < baseline_count && with_read_first + i < mapper_test_edge_count; ++i) {
        CHECK_EQ_U64(mapper_test_edges[with_read_first + i].level, baseline[i].level);
        CHECK_EQ_U64(mapper_test_edges[with_read_first + i].tick, baseline[i].tick);
    }
    ppu_fixture_free(with_read);
    ppu_fixture_free(control);
}

static void test_wrong_models_are_distinguishable(void)
{
    /* Named controls: wrong_delay_three, wrong_delay_five, wrong_inc_at_access,
       wrong_inc_at_third_dot, wrong_returns_new_byte, wrong_extra_read_at_v,
       wrong_no_real_read, wrong_no_latch_update, wrong_palette_buffer_return,
       wrong_abandon_on_render_off, wrong_overlap_override, wrong_delayed_write,
       wrong_state_not_saved. Each differs on the documented fixture below. */
    const uint16_t v = 0u;
    CHECK(dataport_model_load_offset(DATAPORT_WRONG_DELAY_THREE) !=
          dataport_model_load_offset(DATAPORT_MODEL));
    CHECK(dataport_model_load_offset(DATAPORT_WRONG_DELAY_FIVE) !=
          dataport_model_load_offset(DATAPORT_MODEL));
    CHECK(dataport_model_access_v(v, DATAPORT_WRONG_INC_AT_ACCESS) !=
          dataport_model_access_v(v, DATAPORT_MODEL));
    CHECK(dataport_model_incremented_by_dot_three(DATAPORT_WRONG_INC_AT_THIRD_DOT) != 0);
    CHECK(dataport_model_return(0xa5u, 0x37u, DATAPORT_WRONG_RETURNS_NEW_BYTE) !=
          dataport_model_return(0xa5u, 0x37u, DATAPORT_MODEL));
    CHECK(dataport_model_external_read_count(1, DATAPORT_WRONG_EXTRA_READ_AT_V) !=
          dataport_model_external_read_count(1, DATAPORT_MODEL));
    CHECK(dataport_model_load_byte(0, 0xffu, 0x5au, DATAPORT_WRONG_NO_REAL_READ) !=
          dataport_model_load_byte(0, 0xffu, 0x5au, DATAPORT_MODEL));
    CHECK(dataport_model_ale_latch(0xffu, 0x11u, DATAPORT_WRONG_NO_LATCH_UPDATE) !=
          dataport_model_ale_latch(0xffu, 0x11u, DATAPORT_MODEL));
    CHECK(dataport_model_palette_return(0x2du, 0xc0u, 0, DATAPORT_WRONG_PALETTE_BUFFER_RETURN,
                                        0xa5u) !=
          dataport_model_palette_return(0x2du, 0xc0u, 0, DATAPORT_MODEL, 0xa5u));
    CHECK(dataport_model_render_off_load(0x5au, 0xa5u, DATAPORT_WRONG_ABANDON_ON_RENDER_OFF) !=
          dataport_model_render_off_load(0x5au, 0xa5u, DATAPORT_MODEL));
    CHECK(dataport_model_overlap_increment_count(DATAPORT_WRONG_OVERLAP_OVERRIDE) !=
          dataport_model_overlap_increment_count(DATAPORT_MODEL));
    CHECK(dataport_model_write_visible_at_access(DATAPORT_WRONG_DELAYED_WRITE) !=
          dataport_model_write_visible_at_access(DATAPORT_MODEL));
    CHECK(dataport_model_pending_survives_save(DATAPORT_WRONG_STATE_NOT_SAVED) !=
          dataport_model_pending_survives_save(DATAPORT_MODEL));
    CHECK_EQ_U64(sizeof DATAPORT_WRONG_NAME / sizeof DATAPORT_WRONG_NAME[0],
                 DATAPORT_WRONG_MODEL_COUNT);
}

int main(void)
{
    test_pending_read_and_state();
    test_each_even_fetch_supplies_its_byte();
    test_odd_address_dot_uses_ale_latch_and_real_read();
    test_palette_return_keeps_palette_alias_and_delays_buffer();
    test_render_off_finishes_pending_load();
    test_render_off_pending_load_uses_the_physical_address();
    test_immediate_read_flushes_pending_load();
    test_second_read_flushes_first_and_keeps_both_increments();
    test_rendering_write_and_render_off_paths_are_immediate();
    test_reset_clears_pending_load();
    test_mmc3_edge_log_matches_control_run();
    test_wrong_models_are_distinguishable();
    CHECK_DONE();
}
