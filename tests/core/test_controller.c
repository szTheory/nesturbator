/* Controller serial-port behavior through the CPU bus and size-tagged API. */
#include <string.h>

#include "internal.h"
#include "../check.h"

static nesturbator *make(void)
{
    nesturbator_config cfg;
    nesturbator *nes = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    return nes;
}

static void latch(nesturbator *nes)
{
    /* The high write must land on a cycle that resolves to the pinned PUT
       strobe (phase value 1 after the toggle). A normal game holds the strobe
       high for several cycles, so a two-cycle high pulse always finds one; a
       one-cycle pulse would depend on the free-running phase. */
    nesturbator__bus_write(nes, 0x4016u, 0u);
    nesturbator__bus_write(nes, 0x4016u, 1u);
    nesturbator__bus_write(nes, 0x4016u, 1u);
    nesturbator__bus_write(nes, 0x4016u, 0u);
}

static void test_two_ports_shift_independently(void)
{
    nesturbator *nes = make();
    nesturbator_input input;
    static const uint8_t expected0[] = {1u, 0u, 1u, 0u, 0u, 1u, 0u, 1u};
    static const uint8_t expected1[] = {0u, 1u, 1u, 0u, 1u, 0u, 1u, 0u};
    memset(&input, 0, sizeof input);
    input.size = (uint32_t)sizeof input;
    input.buttons[0] = (uint8_t)(NESTURBATOR_BUTTON_A | NESTURBATOR_BUTTON_SELECT |
                                 NESTURBATOR_BUTTON_DOWN | NESTURBATOR_BUTTON_RIGHT);
    input.buttons[1] = (uint8_t)(NESTURBATOR_BUTTON_B | NESTURBATOR_BUTTON_SELECT |
                                 NESTURBATOR_BUTTON_UP | NESTURBATOR_BUTTON_LEFT);
    CHECK_EQ_U64(nesturbator_set_input(nes, &input), NESTURBATOR_OK);
    nesturbator__controller_begin_frame(nes);
    latch(nes);
    for (uint32_t i = 0; i < 8u; i++) {
        CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4016u) & 1u, expected0[i]);
        CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4017u) & 1u, expected1[i]);
    }
    CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4016u) & 1u, 1u);
    CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4017u) & 1u, 1u);
    CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4016u) & 1u, 1u);
    input.buttons[0] = NESTURBATOR_BUTTON_START;
    input.buttons[1] = NESTURBATOR_BUTTON_RIGHT;
    CHECK_EQ_U64(nesturbator_set_input(nes, &input), NESTURBATOR_OK);
    nesturbator__controller_begin_frame(nes);
    latch(nes);
    for (uint32_t i = 0; i < 7u; i++) {
        CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4016u) & 1u, i == 3u ? 1u : 0u);
        CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4017u) & 1u, 0u);
    }
    CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4016u) & 1u, 0u);
    CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4017u) & 1u, 1u);
    CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4016u) & 1u, 1u);
    nesturbator_destroy(nes);
}

static void test_high_strobe_tracks_a_and_invalid_input_is_unchanged(void)
{
    nesturbator *nes = make();
    nesturbator_input input, invalid;
    memset(&input, 0, sizeof input);
    input.size = (uint32_t)sizeof input;
    input.buttons[0] = NESTURBATOR_BUTTON_A;
    input.buttons[1] = NESTURBATOR_BUTTON_B;
    CHECK_EQ_U64(nesturbator_set_input(nes, &input), NESTURBATOR_OK);
    nesturbator__controller_begin_frame(nes);
    nesturbator__bus_write(nes, 0x4016u, 1u);
    CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4016u) & 1u, 1u);
    input.buttons[0] = 0u;
    CHECK_EQ_U64(nesturbator_set_input(nes, &input), NESTURBATOR_OK);
    nesturbator__controller_begin_frame(nes);
    CHECK_EQ_U64(nesturbator__bus_read(nes, 0x4016u) & 1u, 0u);
    memset(&invalid, 0, sizeof invalid);
    invalid.size = 0u;
    CHECK_EQ_U64(nesturbator_set_input(nes, &invalid), NESTURBATOR_ERR_STRUCT_SIZE);
    CHECK_EQ_U64(nes->bus.input_pending[0], 0u);
    CHECK_EQ_U64(nes->bus.input_pending[1], NESTURBATOR_BUTTON_B);
    CHECK_EQ_U64(nesturbator_set_input(nes, NULL), NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(nesturbator_set_input(NULL, &input), NESTURBATOR_ERR_ARGUMENT);
    nesturbator_destroy(nes);
}

static void test_upper_three_bits_retain_cpu_open_bus(void)
{
    nesturbator *nes = make();
    CHECK(nes != NULL);
    if (nes == NULL)
        return;
    /* AccuracyCoin 6bee919, TEST_ImpliedDummyRead, requires the controller
       operands after JSR $4015 to retain $20 and then $00 from stack writes.
       All three upper bits float; the usual $40 is the address high byte,
       rather than a bit driven high by the controller. */
    for (uint8_t port = 0u; port < 2u; port++) {
        for (uint8_t upper = 0u; upper < 8u; upper++) {
            for (uint8_t bit = 0u; bit < 2u; bit++) {
                nes->bus.controller_strobe = 0u;
                nes->bus.controller_shift[port] = bit;
                nes->bus.open_bus = (uint8_t)(((uint32_t)upper << 5) | 0x1fu);
                uint8_t expected = (uint8_t)(((uint32_t)upper << 5) | bit);
                CHECK_EQ_HEX(nesturbator__bus_read(nes, (uint16_t)(0x4016u + port)), expected);
                CHECK_EQ_HEX(nes->bus.open_bus, expected);
            }
        }
    }
    nesturbator_destroy(nes);
}

/* The controller shift register latches on the bit-0-high $4016 write only
   when that write's own cycle resolves to the pinned PUT strobe. cycle()
   toggles the phase before the write, so a pre-write seed of 0 becomes the
   value-1 cycle that loads, and a seed of 1 becomes value 0 that does not. */
static void test_strobe_put_phase_latches_and_get_phase_does_not(void)
{
    nesturbator *nes = make();
    nesturbator_input input;
    memset(&input, 0, sizeof input);
    input.size = (uint32_t)sizeof input;
    input.buttons[0] = (uint8_t)(NESTURBATOR_BUTTON_A | NESTURBATOR_BUTTON_B);
    input.buttons[1] = NESTURBATOR_BUTTON_START;
    CHECK_EQ_U64(nesturbator_set_input(nes, &input), NESTURBATOR_OK);
    nesturbator__controller_begin_frame(nes);
    nes->bus.controller_latch[0] = 0xAAu;
    nes->bus.controller_latch[1] = 0xAAu;
    nes->bus.controller_shift[0] = 0xAAu;
    nes->bus.controller_shift[1] = 0xAAu;

    /* A seed of 1 toggles to value 0: the high write does not latch. */
    nes->bus.apu_get_put_phase = 1u;
    nesturbator__bus_write(nes, 0x4016u, 1u);
    CHECK_EQ_HEX(nes->bus.controller_latch[0], 0xAAu);
    CHECK_EQ_HEX(nes->bus.controller_latch[1], 0xAAu);
    CHECK_EQ_HEX(nes->bus.controller_shift[0], 0xAAu);
    CHECK_EQ_HEX(nes->bus.controller_shift[1], 0xAAu);

    /* A seed of 0 toggles to value 1: the high write latches both ports. */
    nes->bus.apu_get_put_phase = 0u;
    nesturbator__bus_write(nes, 0x4016u, 1u);
    CHECK_EQ_HEX(nes->bus.controller_latch[0], input.buttons[0]);
    CHECK_EQ_HEX(nes->bus.controller_latch[1], input.buttons[1]);
    CHECK_EQ_HEX(nes->bus.controller_shift[0], input.buttons[0]);
    CHECK_EQ_HEX(nes->bus.controller_shift[1], input.buttons[1]);

    /* The trailing low write does not latch again. */
    nesturbator__bus_write(nes, 0x4016u, 0u);
    CHECK_EQ_HEX(nes->bus.controller_latch[0], input.buttons[0]);
    CHECK_EQ_HEX(nes->bus.controller_latch[1], input.buttons[1]);
    CHECK_EQ_U64(nes->bus.controller_strobe, 0u);
    nesturbator_destroy(nes);
}

/* A one-cycle strobe latches only when its own cycle resolves to value 1; the
   normal multi-cycle strobe loads on a later high cycle even when the first
   high write resolves to value 0. That second case is the Nesteroids path the
   36-03 regression fix must keep. */
static void test_one_cycle_strobe_phase_and_multi_cycle_strobe(void)
{
    nesturbator *nes = make();
    nesturbator_input input;
    memset(&input, 0, sizeof input);
    input.size = (uint32_t)sizeof input;
    input.buttons[0] = (uint8_t)(NESTURBATOR_BUTTON_A | NESTURBATOR_BUTTON_B);
    input.buttons[1] = NESTURBATOR_BUTTON_START;
    CHECK_EQ_U64(nesturbator_set_input(nes, &input), NESTURBATOR_OK);
    nesturbator__controller_begin_frame(nes);

    /* One-cycle high write that resolves to value 1 loads. */
    nes->bus.controller_latch[0] = 0xAAu;
    nes->bus.controller_shift[0] = 0xAAu;
    nes->bus.apu_get_put_phase = 0u; /* toggles to 1 */
    nesturbator__bus_write(nes, 0x4016u, 1u);
    CHECK_EQ_HEX(nes->bus.controller_latch[0], input.buttons[0]);
    CHECK_EQ_HEX(nes->bus.controller_shift[0], input.buttons[0]);

    /* One-cycle high write that resolves to value 0 does not load. */
    nes->bus.controller_latch[0] = 0xAAu;
    nes->bus.controller_shift[0] = 0xAAu;
    nes->bus.apu_get_put_phase = 1u; /* toggles to 0 */
    nesturbator__bus_write(nes, 0x4016u, 1u);
    CHECK_EQ_HEX(nes->bus.controller_latch[0], 0xAAu);
    CHECK_EQ_HEX(nes->bus.controller_shift[0], 0xAAu);

    /* Normal multi-cycle strobe: the first high write resolves to value 0 and
       misses, the next high cycle resolves to value 1 and loads. */
    nes->bus.controller_latch[0] = 0xAAu;
    nes->bus.controller_shift[0] = 0xAAu;
    nes->bus.apu_get_put_phase = 1u; /* first high write toggles to 0: miss */
    nesturbator__bus_write(nes, 0x4016u, 1u);
    CHECK_EQ_HEX(nes->bus.controller_latch[0], 0xAAu);
    nesturbator__bus_write(nes, 0x4016u, 1u); /* toggles to 1: load */
    CHECK_EQ_HEX(nes->bus.controller_latch[0], input.buttons[0]);
    CHECK_EQ_HEX(nes->bus.controller_shift[0], input.buttons[0]);
    /* The trailing low write clears the strobe without reloading. */
    nesturbator__bus_write(nes, 0x4016u, 0u);
    CHECK_EQ_U64(nes->bus.controller_strobe, 0u);
    CHECK_EQ_HEX(nes->bus.controller_latch[0], input.buttons[0]);
    nesturbator_destroy(nes);
}

int main(void)
{
    test_two_ports_shift_independently();
    test_high_strobe_tracks_a_and_invalid_input_is_unchanged();
    test_upper_three_bits_retain_cpu_open_bus();
    test_strobe_put_phase_latches_and_get_phase_does_not();
    test_one_cycle_strobe_phase_and_multi_cycle_strobe();
    CHECK_DONE();
}
