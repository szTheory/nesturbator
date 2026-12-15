/* Focused CPU-visible PPU register and dot-boundary checks. */
#include <string.h>

#include "../check.h"
#include "internal.h"

static struct nesturbator nes;

static void reset(void)
{
    memset(&nes, 0, sizeof nes);
}

/* Owned model of the $2001 rendering-enable effect delay. `correct` holds a
   mid-line rendering change for three dots (HWP.04); `wrong` is the superseded
   core behavior, which applied the write on its own dot. */
struct mask_delay_state {
    uint8_t mask, pending, delay;
};

static struct mask_delay_state correct_mask_delay_step(struct mask_delay_state s)
{
    if (s.delay != 0u) {
        s.delay--;
        if (s.delay == 0u)
            s.mask = s.pending;
    }
    return s;
}

static struct mask_delay_state wrong_mask_delay_step(struct mask_delay_state s)
{
    s.mask = s.pending;
    s.delay = 0u;
    return s;
}

static void test_register_latches_and_palette_aliases(void)
{
    reset();
    nesturbator__ppu_register_write(&nes, 0x2005u, 0x2du);
    CHECK_EQ_U64(nes.ppu.fine_x, 5u);
    CHECK_EQ_U64(nes.ppu.address_latch, 1u);
    (void)nesturbator__ppu_register_read(&nes, 0x2002u);
    nesturbator__ppu_register_write(&nes, 0x2006u, 0x3fu);
    nesturbator__ppu_register_write(&nes, 0x2006u, 0x00u);
    CHECK_EQ_U64(nes.ppu.address_latch, 0u);
    CHECK_EQ_U64(nes.ppu.v, 0x3f00u);
    nesturbator__ppu_write(&nes, 0x3f10u, 0x2au);
    CHECK_EQ_U64(nesturbator__ppu_read(&nes, 0x3f00u), 0x2au);
    nesturbator__ppu_write(&nes, 0x3f20u, 0x15u);
    CHECK_EQ_U64(nesturbator__ppu_read(&nes, 0x3f00u), 0x15u);
}

static void test_status_read_just_before_vblank_suppresses_flag(void)
{
    reset();
    nes.ppu.scanline = 241u;
    nes.ppu.dot = 0u;
    nes.ppu.control = 0x80u;
    nesturbator__ppu_run_until(&nes, 0u);
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2002u) & 0x80u, 0u);
    nesturbator__ppu_run_until(&nes, 8u);
    CHECK_EQ_U64(nes.ppu.status & 0x80u, 0u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(&nes), 0u);
    CHECK_EQ_U64(nes.cpu.nmi_pending, 0u);
}

static void test_status_read_on_vblank_dot_observes_then_clears_flag(void)
{
    reset();
    nes.ppu.scanline = 241u;
    nes.ppu.dot = 0u;
    nes.ppu.control = 0x80u;
    nesturbator__ppu_run_until(&nes, 8u);
    CHECK_EQ_U64(nes.ppu.status & 0x80u, 0x80u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(&nes), 1u);
    CHECK_EQ_U64(nes.cpu.nmi_pending, 0u); /* Direct PPU stepping does not clock CPU capture. */
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2002u) & 0x80u, 0x80u);
    CHECK_EQ_U64(nes.ppu.status & 0x80u, 0u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(&nes), 0u);
    CHECK_EQ_U64(nes.cpu.nmi_pending, 0u);
}

static void test_ppuctrl_nmi_edge(void)
{
    /* PPU register writes change the derived physical line. The CPU captures
       that line at a bus-cycle sample; direct register calls do not do so. */
    reset();
    nes.ppu.status = 0x80u;
    nesturbator__ppu_register_write(&nes, 0x2000u, 0x80u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(&nes), 1u);
    CHECK_EQ_U64(nes.cpu.nmi_pending, 0u);
    nes.cpu.nmi_pending = 0u;
    nesturbator__ppu_register_write(&nes, 0x2000u, 0x80u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(&nes), 1u);
    CHECK_EQ_U64(nes.cpu.nmi_pending, 0u);

    reset();
    nes.ppu.status = 0x80u;
    nes.cpu.nmi_pending = 1u;
    nesturbator__ppu_register_write(&nes, 0x2000u, 0x00u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(&nes), 0u);
    CHECK_EQ_U64(nes.cpu.nmi_pending, 1u); /* Lowering the line preserves capture. */

    reset();
    nesturbator__ppu_register_write(&nes, 0x2000u, 0x80u);
    CHECK_EQ_U64(nes.cpu.nmi_pending, 0u);

    reset();
    nes.ppu.status = 0x80u;
    nes.ppu.control = 0x80u;
    nes.cpu.nmi_pending = 1u;
    nesturbator__ppu_register_write(&nes, 0x2000u, 0x80u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(&nes), 1u);
    CHECK_EQ_U64(nes.cpu.nmi_pending, 1u);
}

static void test_nametable_reads_follow_board_map(void)
{
    static const uint8_t horizontal[4] = {0u, 0u, 1u, 1u};
    static const uint8_t vertical[4] = {0u, 1u, 0u, 1u};
    reset();
    memcpy(nes.map.nt, horizontal, sizeof horizontal);
    nesturbator__ppu_write(&nes, 0x2000u, 0x11u);
    CHECK_EQ_U64(nesturbator__ppu_read(&nes, 0x2400u), 0x11u);
    CHECK_EQ_U64(nesturbator__ppu_read(&nes, 0x2800u), 0u);

    memset(nes.ppu.nametable, 0, sizeof nes.ppu.nametable);
    memcpy(nes.map.nt, vertical, sizeof vertical);
    nesturbator__ppu_write(&nes, 0x2000u, 0x22u);
    CHECK_EQ_U64(nesturbator__ppu_read(&nes, 0x2800u), 0x22u);
    CHECK_EQ_U64(nesturbator__ppu_read(&nes, 0x2400u), 0u);
}

static void test_register_open_bus_and_ppudata_buffer(void)
{
    reset();
    nesturbator__ppu_register_write(&nes, 0x2001u, 0x1bu);
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2000u), 0x1bu);
    nes.ppu.status = 0x80u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2002u), 0x9bu);

    nesturbator__ppu_write(&nes, 0x2000u, 0x42u);
    nesturbator__ppu_register_write(&nes, 0x2006u, 0x20u);
    nesturbator__ppu_register_write(&nes, 0x2006u, 0x00u);
    nes.ppu.read_buffer = 0x11u;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2007u), 0x11u);
    CHECK_EQ_U64(nes.ppu.read_buffer, 0x42u);

    nesturbator__ppu_write(&nes, 0x2f00u, 0x35u);
    nesturbator__ppu_write(&nes, 0x3f00u, 0x2au);
    nes.ppu.mask = 0u;
    nesturbator__ppu_register_write(&nes, 0x2006u, 0x3fu);
    nesturbator__ppu_register_write(&nes, 0x2006u, 0x00u);
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2007u), 0x2au);
    CHECK_EQ_U64(nes.ppu.read_buffer, 0x35u);

    nes.ppu.mask = 1u;
    nesturbator__ppu_io_set(&nes.ppu, 0xc0u);
    nes.ppu.palette[0x0cu] = 0x1au;
    nes.ppu.v = 0x3f1cu;
    CHECK_EQ_U64(nesturbator__ppu_register_read(&nes, 0x2007u), 0xd0u);

    nesturbator__ppu_io_set(&nes.ppu, 0xffu);
    nesturbator__ppu_run_until(&nes, nes.ppu.ppu_ticks + 160000u * 8u);
    CHECK_EQ_U64(nesturbator__ppu_io_bus(&nes.ppu), 0u);
}

static void test_ppumask_render_enable_effect_delay(void)
{
    /* A mid-line rendering change takes effect about three dots after the
       write (HWP.04). The correct model holds the value for that countdown;
       the wrong model is the superseded core, which applied it at once. */
    struct mask_delay_state correct = {0u, 0x1eu, 3u};
    struct mask_delay_state wrong = {0u, 0x1eu, 3u};
    reset();
    nes.ppu.scanline = 100u;
    nes.ppu.dot = 0u;
    nesturbator__ppu_run_until(&nes, 200u * 8u);
    CHECK_EQ_U64(nes.ppu.dot, 200u);
    nesturbator__ppu_register_write(&nes, 0x2001u, 0x1eu);
    CHECK_EQ_U64(nes.ppu.mask, 0u); /* the old value is still in force */
    CHECK_EQ_U64(nes.ppu.mask_pending, 0x1eu);
    CHECK_EQ_U64(nes.ppu.mask_delay, 3u);
    wrong = wrong_mask_delay_step(wrong);
    CHECK_EQ_U64(wrong.mask, 0x1eu); /* the wrong model is visible now */
    CHECK_EQ_U64(nes.ppu.mask != wrong.mask, 1u);
    for (unsigned dot = 201u; dot <= 203u; ++dot) {
        correct = correct_mask_delay_step(correct);
        nesturbator__ppu_run_until(&nes, dot * 8u);
        CHECK_EQ_U64(nes.ppu.mask, correct.mask);
        CHECK_EQ_U64(nes.ppu.mask_delay, correct.delay);
    }
    CHECK_EQ_U64(nes.ppu.mask, 0x1eu); /* lands on dot 203, three dots later */
    CHECK_EQ_U64(nes.ppu.mask_delay, 0u);
    CHECK_EQ_U64(nes.ppu.mask, wrong.mask); /* both agree once applied */

    /* Outside the active lines there is no fetch pipeline to delay. */
    reset();
    nes.ppu.scanline = 250u;
    nes.ppu.dot = 0u;
    nesturbator__ppu_run_until(&nes, 100u * 8u);
    nesturbator__ppu_register_write(&nes, 0x2001u, 0x1eu);
    CHECK_EQ_U64(nes.ppu.mask, 0x1eu);
    CHECK_EQ_U64(nes.ppu.mask_delay, 0u);

    /* A non-rendering $2001 change on an active line is immediate too. */
    reset();
    nes.ppu.scanline = 100u;
    nes.ppu.dot = 0u;
    nes.ppu.mask = 0x1eu;
    nesturbator__ppu_run_until(&nes, 100u * 8u);
    nesturbator__ppu_register_write(&nes, 0x2001u, 0x3eu);
    CHECK_EQ_U64(nes.ppu.mask, 0x3eu);
    CHECK_EQ_U64(nes.ppu.mask_delay, 0u);
}

int main(void)
{
    test_register_latches_and_palette_aliases();
    test_status_read_just_before_vblank_suppresses_flag();
    test_status_read_on_vblank_dot_observes_then_clears_flag();
    test_ppuctrl_nmi_edge();
    test_nametable_reads_follow_board_map();
    test_register_open_bus_and_ppudata_buffer();
    test_ppumask_render_enable_effect_delay();
    CHECK_DONE();
}
