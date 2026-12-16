/* Focused CPU-visible PPU register and dot-boundary checks. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../check.h"
#include "internal.h"
#include "io_decay_model.h"
#include "nesturbator.h"
#include "ppu_fixture.h"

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

/* ---- I/O bus decay (QUAL-06): the byte decays when it is read, not per dot ---- */

#define IOD_BYTE 0xa5u

static void iod_dots(struct nesturbator *n, uint64_t dots)
{
    nesturbator__ppu_run_until(n, n->ppu.ppu_ticks + 8u * dots);
}

/* The CPU clock follows the PPU, so the state is one a running core could have saved. */
static void iod_sync(struct nesturbator *n)
{
    n->ticks = n->ppu.ppu_ticks;
}

static uint64_t iod_mix(uint64_t sig, uint64_t v)
{
    return sig * 1000003u + v + 1u;
}

/* Scenarios: 0-4 write then N dots then read; 5 read restarts the count; 6 a status read restarts
   it; 7-11 the saved pair at an age; 12 the soft-reset clamp. */
static const uint64_t iod_boundary_dots[5] = {0u, 1u, 159999u, 160000u, 160001u};
static const uint64_t iod_save_ages[5] = {0u, 7u, 159999u, 160000u, 400000u};
#define IOD_SCENARIOS 13u

/* The saved age and io_bus offsets, found by saving with two values and diffing the bytes. */
static void iod_offsets(struct nesturbator *n, size_t size, size_t *age_off, size_t *bus_off)
{
    uint8_t *a = (uint8_t *)malloc(size);
    uint8_t *c = (uint8_t *)malloc(size);
    uint8_t old = n->ppu.io_bus;
    uint32_t age = nesturbator__ppu_io_age(&n->ppu);
    *age_off = 0u;
    *bus_off = 0u;
    nesturbator__ppu_io_set_age(&n->ppu, 0u);
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)n, a, size), NESTURBATOR_OK);
    nesturbator__ppu_io_set_age(&n->ppu, 7u);
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)n, c, size), NESTURBATOR_OK);
    for (size_t i = 64u; i < size; ++i)
        if (a[i] != c[i]) {
            *age_off = i;
            break;
        }
    nesturbator__ppu_io_set_age(&n->ppu, 0u);
    n->ppu.io_bus = 0x11u;
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)n, a, size), NESTURBATOR_OK);
    n->ppu.io_bus = 0x22u;
    CHECK_EQ_U64(nesturbator_save_state((nesturbator *)n, c, size), NESTURBATOR_OK);
    for (size_t i = 64u; i < size; ++i)
        if (a[i] != c[i]) {
            *bus_off = i;
            break;
        }
    n->ppu.io_bus = old;
    nesturbator__ppu_io_set_age(&n->ppu, age);
    free(a);
    free(c);
    CHECK(*age_off != 0u && *bus_off != 0u);
}

static uint32_t iod_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* What the core gives in scenario i. */
static uint64_t iod_core(unsigned i)
{
    struct nesturbator *n = ppu_fixture_load(0u, 0u);
    uint64_t sig = 0u;
    if (i < 5u) {
        nesturbator__ppu_register_write(n, 0x2003u, IOD_BYTE);
        iod_dots(n, iod_boundary_dots[i]);
        sig = iod_mix(sig, nesturbator__ppu_register_read(n, 0x2000u));
    } else if (i == 5u) {
        nesturbator__ppu_register_write(n, 0x2003u, IOD_BYTE);
        iod_dots(n, 100000u);
        sig = iod_mix(sig, nesturbator__ppu_register_read(n, 0x2000u));
        iod_dots(n, 100000u);
        sig = iod_mix(sig, nesturbator__ppu_register_read(n, 0x2000u));
    } else if (i == 6u) {
        nesturbator__ppu_register_write(n, 0x2003u, IOD_BYTE);
        iod_dots(n, 100000u);
        n->ppu.status = 0u; /* the flags are not the subject: only the bus bits 0-4 are */
        sig = iod_mix(sig, nesturbator__ppu_register_read(n, 0x2002u));
        iod_dots(n, 100000u);
        n->ppu.status = 0u;
        sig = iod_mix(sig, nesturbator__ppu_register_read(n, 0x2000u));
    } else if (i < 12u) {
        size_t size = nesturbator_state_size((nesturbator *)n);
        uint8_t *b = (uint8_t *)malloc(size);
        size_t age_off, bus_off;
        iod_offsets(n, size, &age_off, &bus_off);
        nesturbator__ppu_register_write(n, 0x2003u, IOD_BYTE);
        iod_dots(n, iod_save_ages[i - 7u]);
        iod_sync(n);
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)n, b, size), NESTURBATOR_OK);
        sig = iod_mix(sig, b[bus_off]);
        sig = iod_mix(sig, iod_le32(b + age_off));
        free(b);
    } else {
        /* The PPU stands one dot ahead of the CPU, as after the deferred second $2006 write. */
        nesturbator__ppu_register_write(n, 0x2003u, IOD_BYTE);
        iod_dots(n, 40u);
        n->ticks = n->ppu.ppu_ticks - 8u;
        nesturbator__ppu_io_set_age(&n->ppu, 7u);
        uint64_t clamp = n->ticks; /* the reset lowers the PPU clock to here */
        CHECK_EQ_U64(nesturbator_reset((nesturbator *)n), NESTURBATOR_OK);
        /* The reset then runs the CPU's seven reset cycles, which carry the PPU on by whole dots;
           those dots add to the age, and what the clamp itself leaves is the rest. */
        uint64_t later = (n->ppu.ppu_ticks - clamp) / 8u;
        CHECK(nesturbator__ppu_io_age(&n->ppu) >= later);
        sig = iod_mix(sig, nesturbator__ppu_io_age(&n->ppu) - later);
    }
    ppu_fixture_free(n);
    return sig;
}

/* What the model gives in scenario i, with one rule broken. */
static uint64_t iod_model(unsigned i, enum iod_flaw flaw)
{
    uint64_t sig = 0u;
    if (i < 5u) {
        sig = iod_mix(sig, iod_read(IOD_BYTE, iod_boundary_dots[i], flaw));
    } else if (i == 5u) {
        sig = iod_mix(sig, iod_read(IOD_BYTE, 100000u, flaw));
        sig =
            iod_mix(sig, iod_read(IOD_BYTE, iod_age_at_second_read(100000u, 100000u, flaw), flaw));
    } else if (i == 6u) {
        /* The status read returns the bus bits 0-4 of the byte and puts them back on the bus. */
        uint8_t first = (uint8_t)(iod_read(IOD_BYTE, 100000u, flaw) & 0x1fu);
        sig = iod_mix(sig, first);
        sig = iod_mix(sig, iod_read(first, iod_age_at_second_read(100000u, 100000u, flaw), flaw));
    } else if (i < 12u) {
        uint64_t dots = iod_save_ages[i - 7u];
        sig = iod_mix(sig, iod_saved_byte(IOD_BYTE, dots, flaw));
        sig = iod_mix(sig, iod_saved_age(dots, flaw));
    } else {
        sig = iod_mix(sig, iod_age_after_reset(7u, 1u, flaw));
    }
    return sig;
}

/* A state saved and loaded into an instance with another clock gives the same bytes and decays on
   the same dot as the instance that kept running. */
static void test_io_bus_decay_survives_save_and_load(void)
{
    static const uint64_t more[3] = {59999u, 60000u, 60001u};
    for (unsigned k = 0u; k < 3u; ++k) {
        struct nesturbator *a = ppu_fixture_load(0u, 0u);
        struct nesturbator *b = ppu_fixture_load(0u, 0u);
        size_t size = nesturbator_state_size((nesturbator *)a);
        uint8_t *s = (uint8_t *)malloc(size);
        uint8_t *sa = (uint8_t *)malloc(size);
        uint8_t *sb = (uint8_t *)malloc(size);
        nesturbator__ppu_register_write(a, 0x2003u, IOD_BYTE);
        iod_dots(a, 100000u);
        iod_sync(a);
        iod_dots(b, 12345u); /* another clock and another bus byte before the load */
        iod_sync(b);
        nesturbator__ppu_register_write(b, 0x2003u, 0x3cu);
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)a, s, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state((nesturbator *)b, s, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)b, sb, size), NESTURBATOR_OK);
        CHECK(memcmp(s, sb, size) == 0);
        iod_dots(a, more[k]);
        iod_dots(b, more[k]);
        iod_sync(a);
        iod_sync(b);
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)a, sa, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)b, sb, size), NESTURBATOR_OK);
        CHECK(memcmp(sa, sb, size) == 0);
        /* 100000 + more dots after the write: the byte holds up to 159999 dots, then reads zero. */
        CHECK_EQ_U64(nesturbator__ppu_register_read(a, 0x2000u),
                     iod_read(IOD_BYTE, 100000u + more[k], IOD_CORRECT));
        CHECK_EQ_U64(nesturbator__ppu_register_read(b, 0x2000u),
                     iod_read(IOD_BYTE, 100000u + more[k], IOD_CORRECT));
        free(s);
        free(sa);
        free(sb);
        ppu_fixture_free(a);
        ppu_fixture_free(b);
    }
}

/* The scenario that exposes each wrong model, named so a model cannot drift untested. */
static const struct {
    enum iod_flaw flaw;
    unsigned scenario;
    const char *name;
} iod_exposed_by[] = {
    {IOD_WRONG_DECAY_EARLY, 2u, "wrong_decay_early: byte gone at 159999 dots"},
    {IOD_WRONG_DECAY_LATE, 3u, "wrong_decay_late: byte kept at 160000 dots"},
    {IOD_WRONG_SAVE_UNDECAYED, 10u, "wrong_save_undecayed: decayed byte saved as it was"},
    {IOD_WRONG_SAVE_UNCAPPED, 11u, "wrong_save_uncapped: age 400000 saved as it is"},
    {IOD_WRONG_RESET_DROPS_DOT, 12u, "wrong_reset_drops_dot: the clamp loses a dot of age"},
    {IOD_WRONG_NO_REFRESH, 5u, "wrong_no_refresh: a read does not restart the count"},
};

static void test_io_bus_decay_against_model(void)
{
    for (size_t k = 0u; k < sizeof iod_exposed_by / sizeof iod_exposed_by[0]; ++k) {
        unsigned i = iod_exposed_by[k].scenario;
        CHECK(iod_model(i, iod_exposed_by[k].flaw) != iod_model(i, IOD_CORRECT));
        CHECK(iod_core(i) != iod_model(i, iod_exposed_by[k].flaw));
    }
    for (unsigned i = 0u; i < IOD_SCENARIOS; ++i)
        CHECK_EQ_U64(iod_core(i), iod_model(i, IOD_CORRECT));
    /* Every wrong model gives a different observation in some scenario, so none is untested. */
    for (unsigned f = 1u; f < IOD_FLAW_COUNT; ++f) {
        unsigned differs = 0u;
        for (unsigned i = 0u; i < IOD_SCENARIOS; ++i)
            if (iod_model(i, (enum iod_flaw)f) != iod_model(i, IOD_CORRECT))
                ++differs;
        printf("CASE io-decay %s differs-in=%u scenarios\n", IOD_FLAW_NAME[f], differs);
        CHECK(differs != 0u);
    }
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
    test_io_bus_decay_against_model();
    test_io_bus_decay_survives_save_and_load();
    CHECK_DONE();
}
