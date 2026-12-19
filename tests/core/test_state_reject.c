/* STATE-04 (D-03, D-04, D-16): a hostile or damaged state is refused with the right status and
   changes nothing. For each ROM a state is made after 20 frames, then:
     1. cross-ROM matrix and no-cartridge: ERR_STATE_CARTRIDGE
     2. format_version 0 through 12: FORMAT; header_size 63 and 65: CHECKSUM, then INVALID
   with the CRC recomputed
     3. truncation to every length below S, S + 1 bytes, NULL arguments, S itself loads
     4. flip every header byte and body byte: the D-04 class per offset (RAM bytes with a stride
        under --short)
     5. two faults at once report the first failing D-04 step
     6. field sweep with the CRC recomputed: every bounded field just past each bound and at the
        type's limits gives INVALID; reserved bytes 49-63 and status bits 0-4 as well
     7. at-bound table: every bounded field at its bound loads (or is refused for the named
        cross-field reason) and the next frame returns the named status
     8. the ppu_ticks catch-up bound on both sides, and the 2^62 ceiling on ticks
   Every refusal is checked against a snapshot of the whole instance and save_generation.
   The fields come from nesturbator__state_bounds, which walks the same field list the load uses,
   so this file keeps no second copy of the layout; only the names of the rows are written here.
   Usage: core.state_reject [--short] <rom>...  (dabg.nes, M1_P512K_CR8K_S32K.nes,
   M4_P128K_CR8K.nes and mmc5.nes among them supply the at-bound rows; two NROM ROMs give the
   same-board pair).
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "nesturbator.h"
#include "../check.h"
#include "../state_test.h"

#define H_VERSION 8u
#define H_HEADER_SIZE 10u
#define H_ROM_CRC 24u
#define H_TICKS 40u
#define H_BOARD 48u
#define H_RESERVED 49u
#define HEADER 64u
#define MAX_BOUNDS 512u

static int g_short;
static size_t g_flip_ram_stride = 1u;

struct rom {
    const char *path;
    uint8_t *data;
    size_t size;
    nesturbator *inst;
    uint8_t *state;
    size_t state_size;
    size_t ram_bytes; /* PRG-RAM plus CHR-RAM at the end of the state */
};

static void put_raw(uint8_t *p, uint64_t v, unsigned width)
{
    for (unsigned i = 0u; i < width; ++i)
        p[i] = (uint8_t)(v >> (8u * i));
}

static int64_t rd_i64(const uint8_t *p)
{
    uint64_t u = le64(p);
    int64_t v;
    memcpy(&v, &u, sizeof v);
    return v;
}

static void wr_i64(uint8_t *p, int64_t v)
{
    uint64_t u;
    memcpy(&u, &v, sizeof u);
    put_raw(p, u, 8u);
}

static int32_t rd_i32(const uint8_t *p)
{
    uint32_t u = le32(p);
    int32_t v;
    memcpy(&v, &u, sizeof v);
    return v;
}

static const char *base_name(const char *path)
{
    const char *s = strrchr(path, '/');
    const char *b = strrchr(path, '\\');
    if (b != NULL && (s == NULL || b > s))
        s = b;
    return s != NULL ? s + 1 : path;
}

static void rom_open(struct rom *r, const char *path)
{
    memset(r, 0, sizeof *r);
    r->path = path;
    if (!st_read_file(path, &r->data, &r->size)) {
        fprintf(stderr, "cannot read %s\n", path);
        exit(2);
    }
    r->inst = st_make_instance();
    st_load(r->inst, r->data, r->size);
    for (uint32_t n = 1u; n <= 20u; ++n)
        CHECK_EQ_U64(st_frame(r->inst, st_buttons(n), NULL, NULL, NULL, NULL), NESTURBATOR_OK);
    r->state_size = nesturbator_state_size(r->inst);
    CHECK(r->state_size > HEADER);
    r->state = (uint8_t *)malloc(r->state_size + 1u);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, r->state, r->state_size), NESTURBATOR_OK);
    r->ram_bytes = r->inst->cart.prg_ram_size + (r->inst->cart.chr_is_ram != 0u ? 8192u : 0u);
}

static void rom_close(struct rom *r)
{
    nesturbator_destroy(r->inst);
    free(r->state);
    free(r->data);
}

/* A scratch copy of the state, for a case to damage. */
static uint8_t *copy_state(const struct rom *r)
{
    uint8_t *b = (uint8_t *)malloc(r->state_size + 1u);
    memcpy(b, r->state, r->state_size);
    return b;
}

/* Wraps the snapshot taken once per case group. */
struct guard {
    nesturbator *inst;
    struct st_snap snap;
    uint64_t gen;
};

static void guard_open(struct guard *g, nesturbator *inst)
{
    g->inst = inst;
    st_snapshot(inst, &g->snap);
    g->gen = nesturbator_save_generation(inst);
}

static void guard_close(struct guard *g)
{
    st_snap_free(&g->snap);
}

static int refuse(struct guard *g, const uint8_t *buf, size_t size, nesturbator_status want,
                  const char *what, const char *rom)
{
    char label[200];
    snprintf(label, sizeof label, "%s [%s]", what, base_name(rom));
    return st_refused_with(g->inst, &g->snap, g->gen, buf, size, want, label);
}

/* ---- Cases 1 to 5 ---- */

static void case_cross_rom(struct rom *roms, size_t n)
{
    for (size_t i = 0u; i < n; ++i) {
        nesturbator *empty = st_make_instance();
        struct guard g;
        guard_open(&g, empty);
        refuse(&g, roms[i].state, roms[i].state_size, NESTURBATOR_ERR_STATE_CARTRIDGE,
               "no cartridge", roms[i].path);
        guard_close(&g);
        nesturbator_destroy(empty);
        for (size_t j = 0u; j < n; ++j) {
            char what[100];
            if (i == j)
                continue;
            guard_open(&g, roms[j].inst);
            snprintf(what, sizeof what, "state of %s into %s", base_name(roms[i].path),
                     base_name(roms[j].path));
            refuse(&g, roms[i].state, roms[i].state_size, NESTURBATOR_ERR_STATE_CARTRIDGE, what,
                   roms[i].path);
            guard_close(&g);
        }
    }
}

static void case_header(struct rom *r)
{
    struct guard g;
    uint8_t *b = copy_state(r);
    guard_open(&g, r->inst);
    for (unsigned v = 0u; v < NESTURBATOR_STATE_FORMAT_VERSION; ++v) {
        put_raw(b + H_VERSION, v, 2u);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_FORMAT, "format_version", r->path);
    }
    put_raw(b + H_VERSION, NESTURBATOR_STATE_FORMAT_VERSION + 1u, 2u);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_FORMAT, "format_version", r->path);
    put_raw(b + H_VERSION, NESTURBATOR_STATE_FORMAT_VERSION, 2u);
    for (unsigned hs = 63u; hs <= 65u; hs += 2u) {
        put_raw(b + H_HEADER_SIZE, hs, 2u);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_CHECKSUM, "header_size, old CRC",
               r->path);
        st_recrc(b, r->state_size);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, "header_size, new CRC",
               r->path);
    }
    put_raw(b + H_HEADER_SIZE, 64u, 2u);
    st_recrc(b, r->state_size);
    CHECK(memcmp(b, r->state, r->state_size) == 0);
    CHECK_EQ_HEX(b[H_BOARD], r->inst->mapper.board);
    b[H_BOARD] = r->inst->mapper.board == NESTURBATOR_BOARD_FC_GMK ? NESTURBATOR_BOARD_DEFAULT
                                                                   : NESTURBATOR_BOARD_FC_GMK;
    st_recrc(b, r->state_size);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_CARTRIDGE, "wrong board identity", r->path);
    b[H_BOARD] = r->inst->mapper.board;
    st_recrc(b, r->state_size);
    for (size_t i = H_RESERVED; i < HEADER; ++i) {
        b[i] = 1u;
        st_recrc(b, r->state_size);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, "reserved byte", r->path);
        b[i] = 0u;
    }
    guard_close(&g);
    free(b);
}

static void case_truncation(struct rom *r)
{
    struct guard g;
    uint8_t *b = copy_state(r);
    b[r->state_size] = 0u;
    guard_open(&g, r->inst);
    for (size_t len = 0u; len < r->state_size; ++len)
        refuse(&g, b, len, NESTURBATOR_ERR_STATE_SIZE, "short", r->path);
    refuse(&g, b, r->state_size + 1u, NESTURBATOR_ERR_STATE_SIZE, "long", r->path);
    CHECK_EQ_U64(nesturbator_load_state(r->inst, NULL, 0u), NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(nesturbator_load_state(r->inst, NULL, r->state_size), NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(nesturbator_load_state(NULL, b, r->state_size), NESTURBATOR_ERR_ARGUMENT);
    CHECK(st_same(r->inst, &g.snap));
    guard_close(&g);
    /* S itself loads. */
    CHECK_EQ_U64(nesturbator_load_state(r->inst, b, r->state_size), NESTURBATOR_OK);
    free(b);
}

static nesturbator_status flip_class(size_t off)
{
    if (off == H_BOARD)
        return NESTURBATOR_ERR_STATE_CARTRIDGE;
    if (off < 10u)
        return NESTURBATOR_ERR_STATE_FORMAT;
    if (off < 12u)
        return NESTURBATOR_ERR_STATE_CHECKSUM;
    if (off < 16u)
        return NESTURBATOR_ERR_STATE_SIZE;
    if (off < 20u)
        return NESTURBATOR_ERR_STATE_CHECKSUM;
    if (off < 28u)
        return NESTURBATOR_ERR_STATE_CARTRIDGE;
    return NESTURBATOR_ERR_STATE_CHECKSUM;
}

static void case_flip(struct rom *r)
{
    struct guard g;
    uint8_t *b = copy_state(r);
    size_t ram_start = r->state_size - r->ram_bytes;
    guard_open(&g, r->inst);
    for (size_t off = 0u; off < r->state_size; ++off) {
        char what[64];
        if (off >= ram_start && (off - ram_start) % g_flip_ram_stride != 0u)
            continue;
        b[off] ^= 0xffu;
        snprintf(what, sizeof what, "flip offset %zu", off);
        refuse(&g, b, r->state_size, flip_class(off), what, r->path);
        b[off] ^= 0xffu;
    }
    guard_close(&g);
    free(b);
}

static void case_two_faults(struct rom *r)
{
    struct guard g;
    uint8_t *b = copy_state(r);
    guard_open(&g, r->inst);
    for (unsigned version = 1u; version <= 3u; ++version) {
        put_raw(b + H_VERSION, version, 2u);
        put_raw(b + H_HEADER_SIZE, 63u, 2u);
        b[H_ROM_CRC] ^= 0xffu;
        st_recrc(b, r->state_size);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_FORMAT,
               "old version + bad header + ROM CRC", r->path);
        b[H_ROM_CRC] ^= 0xffu;
        put_raw(b + H_HEADER_SIZE, 64u, 2u);
    }
    put_raw(b + H_VERSION, NESTURBATOR_STATE_FORMAT_VERSION + 1u, 2u);
    st_recrc(b, r->state_size);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_FORMAT, "future version", r->path);
    put_raw(b + H_VERSION, NESTURBATOR_STATE_FORMAT_VERSION, 2u);
    b[H_ROM_CRC] ^= 0xffu;
    refuse(&g, b, r->state_size - 1u, NESTURBATOR_ERR_STATE_CARTRIDGE, "ROM CRC + short", r->path);
    b[H_ROM_CRC] ^= 0xffu;
    b[HEADER + 3u] ^= 0xffu;
    refuse(&g, b, r->state_size - 1u, NESTURBATOR_ERR_STATE_SIZE, "short + bad CRC", r->path);
    guard_close(&g);
    free(b);
}

/* ---- Locating fields ---- */

/* The io_bus age has no member: the core keeps a stamp, and locate() finds the saved age through
   the set-age helper when it is given this marker as the member offset. */
#define IO_AGE_MEMBER ((size_t) - 1)

/* The state offset of the width bytes at member_off in the instance: save, change the field,
   save again, and find the first byte that differs. Returns 0 when the field is not in the
   state. */
static size_t locate(struct rom *r, size_t member_off, size_t width)
{
    uint8_t *a = (uint8_t *)malloc(r->state_size);
    uint8_t *c = (uint8_t *)malloc(r->state_size);
    uint8_t save[8];
    size_t found = 0u;
    if (member_off == IO_AGE_MEMBER) {
        /* The saved age is derived from a stamp, so it is changed through the helper: 0 and then 7,
           both inside the bound, and put back afterwards. */
        struct nesturbator__ppu *ppu = &((struct nesturbator *)r->inst)->ppu;
        uint32_t old = nesturbator__ppu_io_age(ppu);
        nesturbator__ppu_io_set_age(ppu, 0u);
        CHECK_EQ_U64(nesturbator_save_state(r->inst, a, r->state_size), NESTURBATOR_OK);
        nesturbator__ppu_io_set_age(ppu, 7u);
        CHECK_EQ_U64(nesturbator_save_state(r->inst, c, r->state_size), NESTURBATOR_OK);
        nesturbator__ppu_io_set_age(ppu, old);
        for (size_t i = HEADER; i < r->state_size; ++i) {
            if (a[i] != c[i]) {
                found = i;
                break;
            }
        }
        free(a);
        free(c);
        return found;
    }
    /* The baseline is the instance as it is now: earlier cases may have run a frame on it. */
    CHECK_EQ_U64(nesturbator_save_state(r->inst, a, r->state_size), NESTURBATOR_OK);
    if (member_off == offsetof(struct nesturbator, ppu.ppu_ticks)) {
        /* The saved age is the distance from ppu_ticks to the bus stamp, so the clock is moved
           through the helper, which keeps the age: only the saved clock changes. */
        struct nesturbator__ppu *ppu = &((struct nesturbator *)r->inst)->ppu;
        uint64_t old = ppu->ppu_ticks;
        nesturbator__ppu_set_ticks(ppu, ~old);
        CHECK_EQ_U64(nesturbator_save_state(r->inst, c, r->state_size), NESTURBATOR_OK);
        nesturbator__ppu_set_ticks(ppu, old);
        for (size_t i = HEADER; i < r->state_size; ++i) {
            if (a[i] != c[i]) {
                found = i;
                break;
            }
        }
        free(a);
        free(c);
        return found;
    }
    uint8_t *field = (uint8_t *)r->inst + member_off;
    memcpy(save, field, width);
    for (size_t i = 0u; i < width; ++i)
        field[i] ^= 0xffu;
    CHECK_EQ_U64(nesturbator_save_state(r->inst, c, r->state_size), NESTURBATOR_OK);
    memcpy(field, save, width);
    for (size_t i = HEADER; i < r->state_size; ++i) {
        if (a[i] != c[i]) {
            found = i;
            break;
        }
    }
    free(a);
    free(c);
    return found;
}

struct row {
    const char *name;
    size_t member, width, count;
    int64_t hi;
    int board; /* 0: any, else the mapper id */
    int sgn;
    nesturbator_status next;
};

/* clang-format 18.1.3 and 18.1.8 lay out a braced initializer in a macro differently. */
/* clang-format off */
#define ROW(m, hi_)                                                                                \
    {#m,                                                                                           \
     offsetof(struct nesturbator, m),                                                              \
     sizeof(((struct nesturbator *)0)->m),                                                         \
     1u,                                                                                           \
     (hi_),                                                                                        \
     0,                                                                                            \
     0,                                                                                            \
     NESTURBATOR_OK}
#define ARR(m, n_, hi_)                                                                            \
    {#m,                                                                                           \
     offsetof(struct nesturbator, m[0]),                                                           \
     sizeof(((struct nesturbator *)0)->m[0]),                                                      \
     (n_),                                                                                         \
     (hi_),                                                                                        \
     0,                                                                                            \
     0,                                                                                            \
     NESTURBATOR_OK}
#define SGN(m, n_, hi_)                                                                            \
    {#m,                                                                                           \
     offsetof(struct nesturbator, m[0]),                                                           \
     sizeof(((struct nesturbator *)0)->m[0]),                                                      \
     (n_),                                                                                         \
     (hi_),                                                                                        \
     0,                                                                                            \
     1,                                                                                            \
     NESTURBATOR_OK}
#define BROW(b_, m, hi_)                                                                           \
    {#m,                                                                                           \
     offsetof(struct nesturbator, m),                                                              \
     sizeof(((struct nesturbator *)0)->m),                                                         \
     1u,                                                                                           \
     (hi_),                                                                                        \
     (b_),                                                                                         \
     0,                                                                                            \
     NESTURBATOR_OK}
#define BARR(b_, m, n_, hi_)                                                                       \
    {#m,                                                                                           \
     offsetof(struct nesturbator, m[0]),                                                           \
     sizeof(((struct nesturbator *)0)->m[0]),                                                      \
     (n_),                                                                                         \
     (hi_),                                                                                        \
     (b_),                                                                                         \
     0,                                                                                            \
     NESTURBATOR_OK}
/* clang-format on */
#define PULSE(i)                                                                                   \
    ROW(apu.pulse[i].timer, 0x7ff), ROW(apu.pulse[i].counter, 0x7ff), ROW(apu.pulse[i].phase, 7),  \
        ROW(apu.pulse[i].env_divider, 15), ROW(apu.pulse[i].env_decay, 15),                        \
        ROW(apu.pulse[i].env_start, 1), ROW(apu.pulse[i].sweep_divider, 7),                        \
        ROW(apu.pulse[i].sweep_reload, 1)

static const struct row ROWS[] = {
    ROW(audio_rem, 314999),
    ROW(apu.sample_phase, 314999),
    ROW(cpu.nmi_prev, 1),
    ROW(cpu.nmi_polled, 1),
    ROW(cpu.irq_line, 1),
    ROW(cpu.irq_captured, 1),
    ROW(cpu.poll_latch, 1),
    ROW(cpu.irq_accepted, 1),
    ROW(cpu.halted_in_read, 1),
    {"cpu.jammed", offsetof(struct nesturbator, cpu.jammed), 1u, 1u, 1, 0, 0, NESTURBATOR_STOP_JAM},
    ROW(bus.apu_get_put_phase, 1),
    ROW(bus.oam_dma_pending, 1),
    ROW(bus.controller_strobe, 1),
    PULSE(0),
    PULSE(1),
    ROW(apu.triangle.timer, 0x7ff),
    ROW(apu.triangle.counter, 0x7ff),
    ROW(apu.triangle.phase, 31),
    ROW(apu.triangle.linear, 0x7f),
    ROW(apu.triangle.linear_reload, 0x7f),
    ROW(apu.triangle.linear_reload_flag, 1),
    ROW(apu.noise.lfsr, 0x7fff),
    ROW(apu.noise.counter, 0xfff),
    ROW(apu.noise.env_divider, 15),
    ROW(apu.noise.env_decay, 15),
    ROW(apu.noise.env_start, 1),
    ROW(apu.dmc.timer, 214),
    ROW(apu.dmc.counter, 214),
    ROW(apu.dmc.remaining, 4081),
    ROW(apu.dmc.output, 127),
    ROW(apu.dmc.bits, 8),
    ROW(apu.dmc.silence, 1),
    ROW(apu.dmc.buffer_empty, 1),
    ROW(apu.dmc.irq, 1),
    ROW(apu.dmc.dma_pending, 1),
    ROW(apu.dmc.dma_halt_phase, 1),
    ROW(apu.dmc.dma_load_waiting, 1),
    ROW(apu.dmc.enable_delay, 4),
    ROW(apu.dmc.abort_delay, 3),
    ROW(apu.enabled, 0x1f),
    ROW(apu.pulse_clock_phase, 1),
    ROW(apu.frame_mode, 1),
    ROW(apu.frame_pending_mode, 1),
    ROW(apu.frame_irq_inhibit, 1),
    ROW(apu.frame_irq, 1),
    ROW(apu.frame_irq_clear_pending, 1),
    ROW(apu.frame_reset_delay, 4),
    ROW(apu.frame_cycle, 37281),
    ROW(synth.impulse_head, 15),
    SGN(synth.hp_input_q30, 2u, INT64_C(1) << 52),
    SGN(synth.hp_output_q30, 2u, INT64_C(1) << 52),
    {"synth.lp_output_q30", offsetof(struct nesturbator, synth.lp_output_q30), 8u, 1u,
     INT64_C(1) << 52, 0, 1, NESTURBATOR_OK},
    ROW(ppu.address_latch, 1),
    ROW(ppu.fine_x, 7),
    {"ppu.io_bus_age", IO_AGE_MEMBER, 4u, 1u, 160000, 0, 0, NESTURBATOR_OK},
    ROW(ppu.vblank_suppress, 1),
    ROW(ppu.v, 0x7fff),
    ROW(ppu.t, 0x7fff),
    ARR(ppu.palette, 32u, 0x3f),
    ROW(ppu.eval_count, 8),
    ROW(ppu.eval_n, 63),
    ROW(ppu.eval_m, 3),
    ROW(ppu.eval_remaining, 3),
    ROW(ppu.eval_done, 1),
    ROW(ppu.mask_delay, 3),
    ROW(ppu.dp_wait, 5),
    ROW(ppu.eval_sprite_zero, 1),
    ROW(ppu.spr_zero, 1),
    ROW(ppu.bus_addr, 0x3fff),
    ROW(ppu.bg_at, 3),
    ROW(ppu.at_latch_lo, 1),
    ROW(ppu.at_latch_hi, 1),
    ROW(ppu.scanline, 261),
    ROW(ppu.dot, 340),
    ROW(ppu.odd_frame, 1),
    ROW(ppu.reset_flag, 1),
    ROW(mapper.irq, 1),
    BROW(1, mapper.reg.mmc1.shift, 0x1f),
    BROW(1, mapper.reg.mmc1.count, 4),
    BROW(1, mapper.reg.mmc1.control_x, 0x1f),
    BROW(1, mapper.reg.mmc1.chr0, 0x1f),
    BROW(1, mapper.reg.mmc1.chr1, 0x1f),
    BROW(1, mapper.reg.mmc1.prg, 0x1f),
    BROW(4, mapper.reg.mmc3.reload, 1),
    BROW(4, mapper.reg.mmc3.irq_enable, 1),
    BROW(4, mapper.reg.mmc3.a12, 1),
    BROW(69, mapper.reg.fc_gmk.command, 15),
    BROW(69, mapper.reg.fc_gmk.prg_low, 0x5f),
    BARR(69, mapper.reg.fc_gmk.prg, 3u, 31),
    BARR(69, mapper.reg.fc_gmk.chr, 8u, 127),
    BROW(69, mapper.reg.fc_gmk.mirror, 3),
    BROW(69, mapper.reg.fc_gmk.irq_counter, UINT16_MAX),
    BROW(69, mapper.reg.fc_gmk.irq_control, 0x81),
    BROW(69, mapper.reg.fc_gmk.psg.regs[0], 0xff),
    BROW(69, mapper.reg.fc_gmk.psg.regs[1], 0x0f),
    BROW(69, mapper.reg.fc_gmk.psg.regs[2], 0xff),
    BROW(69, mapper.reg.fc_gmk.psg.regs[3], 0x0f),
    BROW(69, mapper.reg.fc_gmk.psg.regs[4], 0xff),
    BROW(69, mapper.reg.fc_gmk.psg.regs[5], 0x0f),
    BROW(69, mapper.reg.fc_gmk.psg.regs[6], 0x1f),
    BROW(69, mapper.reg.fc_gmk.psg.regs[7], 0x3f),
    BROW(69, mapper.reg.fc_gmk.psg.regs[8], 0x1f),
    BROW(69, mapper.reg.fc_gmk.psg.regs[9], 0x1f),
    BROW(69, mapper.reg.fc_gmk.psg.regs[10], 0x1f),
    BROW(69, mapper.reg.fc_gmk.psg.regs[13], 0x0f),
    BARR(69, mapper.reg.fc_gmk.psg.tone_count, 3u, 4094),
    BROW(69, mapper.reg.fc_gmk.psg.tone_outputs, 7),
    BROW(69, mapper.reg.fc_gmk.psg.noise_count, 30),
    BROW(69, mapper.reg.fc_gmk.psg.noise_lfsr, 0x1ffff),
    BROW(69, mapper.reg.fc_gmk.psg.envelope_subcycle, 15),
    BROW(69, mapper.reg.fc_gmk.psg.envelope_count, 65534),
    BROW(69, mapper.reg.fc_gmk.psg.envelope_level, 31),
    BROW(69, mapper.reg.fc_gmk.psg.envelope_up, 1),
    BROW(69, mapper.reg.fc_gmk.psg.envelope_hold, 1),
    /* MMC5 (mapper 5): every serialized field with a bound below its type's maximum. */
    BROW(5, mapper.reg.mmc5_board.prg_mode, 3),
    BROW(5, mapper.reg.mmc5_board.chr_mode, 3),
    BROW(5, mapper.reg.mmc5_board.protect1, 3),
    BROW(5, mapper.reg.mmc5_board.protect2, 3),
    BROW(5, mapper.reg.mmc5_board.exram_mode, 3),
    BROW(5, mapper.reg.mmc5_board.fill_palette, 3),
    BARR(5, mapper.reg.mmc5_board.chr, 12u, 1023),
    BROW(5, mapper.reg.mmc5_board.chr_upper, 3),
    BROW(5, mapper.reg.mmc5_board.irq_enable, 1),
    BROW(5, mapper.reg.mmc5_board.irq_pending, 1),
    BROW(5, mapper.reg.mmc5_board.in_frame, 1),
    BROW(5, mapper.reg.mmc5_board.match, 2),
    BROW(5, mapper.reg.mmc5_board.idle, 3),
    BROW(5, mapper.reg.mmc5_board.ppu_read_seen, 1),
    BROW(5, mapper.reg.mmc5_board.last_chr_set, 1),
};
#define NROWS (sizeof ROWS / sizeof ROWS[0])

/* The fields with a dedicated case below, located by the same method. */
struct special {
    const char *name;
    size_t member, width;
};
static const struct special SPECIALS[] = {
    /* The maximum2 needs recognition/entry history; case_entry_history tests
       its reachable siblings and CRC-correct invalid combinations. */
    {"cpu.nmi_pending", offsetof(struct nesturbator, cpu.nmi_pending), 1u},
    {"cpu.entry_origin", offsetof(struct nesturbator, cpu.entry_origin), 1u},
    {"cpu.entry_next_action", offsetof(struct nesturbator, cpu.entry_next_action), 1u},
    {"cpu.entry_vector", offsetof(struct nesturbator, cpu.entry_vector), 1u},
    {"cpu.entry_vector_low", offsetof(struct nesturbator, cpu.entry_vector_low), 1u},
    {"synth.mixed_level", offsetof(struct nesturbator, synth.mixed_level), 4u},
    {"synth.integrator_q15", offsetof(struct nesturbator, synth.integrator_q15), 8u},
    {"ppu.status", offsetof(struct nesturbator, ppu.status), 1u},
    {"ppu.eval_copy_remaining", offsetof(struct nesturbator, ppu.eval_copy_remaining), 1u},
    {"ppu.oam2_addr", offsetof(struct nesturbator, ppu.oam2_addr), 1u},
    {"ppu.oam2_overflow", offsetof(struct nesturbator, ppu.oam2_overflow), 1u},
    {"ppu.mask_pending", offsetof(struct nesturbator, ppu.mask_pending), 1u},
    {"ppu.ppu_ticks", offsetof(struct nesturbator, ppu.ppu_ticks), 8u},
    /* Sprite output units: case_unit_fields covers the bit pattern and cross-field rules. */
    {"ppu.spr_halted", offsetof(struct nesturbator, ppu.spr_halted), 8u},
    {"ppu.spr_skip", offsetof(struct nesturbator, ppu.spr_skip), 1u},
    {"ppu.corrupt", offsetof(struct nesturbator, ppu.corrupt), 1u},
};

static const struct special *special(const char *name)
{
    for (size_t i = 0u; i < sizeof SPECIALS / sizeof SPECIALS[0]; ++i)
        if (strcmp(SPECIALS[i].name, name) == 0)
            return &SPECIALS[i];
    return NULL;
}

static size_t special_off(struct rom *r, const char *name)
{
    const struct special *s = special(name);
    size_t off = locate(r, s->member, s->width);
    CHECK(off != 0u);
    return off;
}

/* The poll result is reachable independently of the current PPU line: a late
   capture may await the next instruction poll, or a poll may await service,
   after status/control have lowered the live input. */
static void case_nmi_history(struct rom *r)
{
    uint8_t *b = (uint8_t *)malloc(r->state_size);
    uint8_t *early = (uint8_t *)malloc(r->state_size);
    uint8_t *roundtrip = (uint8_t *)malloc(r->state_size);
    struct nesturbator *nes = (struct nesturbator *)r->inst;
    CHECK(b != NULL && early != NULL && roundtrip != NULL);
    if (b == NULL || early == NULL || roundtrip == NULL) {
        free(b);
        free(early);
        free(roundtrip);
        return;
    }

    /* Produce a captured edge and its later poll through the production bus
       sampler, then lower the live PPU input without clearing either latch. */
    CHECK_EQ_U64(nesturbator_reset(r->inst), NESTURBATOR_OK);
    st_assert_nmi_pin(nes); /* test pin stimulus; the CPU latch is not seeded */
    (void)nesturbator__bus_read(nes, nes->cpu.pc);
    CHECK_EQ_U64(nes->cpu.nmi_pending, 1u);
    CHECK_EQ_U64(nes->cpu.nmi_polled, 0u);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, early, r->state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(r->inst, early, r->state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, roundtrip, r->state_size), NESTURBATOR_OK);
    CHECK(memcmp(roundtrip, early, r->state_size) == 0);

    nes->ppu.control &= 0x7fu; /* the live input falls; the captured edge remains */
    (void)nesturbator__bus_read(nes, nes->cpu.pc);
    CHECK_EQ_U64(nes->cpu.nmi_prev, 0u);
    CHECK_EQ_U64(nes->cpu.nmi_pending, 1u);
    CHECK_EQ_U64(nes->cpu.nmi_polled, 1u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(nes), 0u);

    CHECK_EQ_U64(nesturbator_save_state(r->inst, b, r->state_size), NESTURBATOR_OK);
    memcpy(r->state, b, r->state_size);
    CHECK_EQ_U64(nesturbator_load_state(r->inst, b, r->state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, roundtrip, r->state_size), NESTURBATOR_OK);
    CHECK(memcmp(roundtrip, b, r->state_size) == 0);
    printf("row nmi-history production-edge live-line=low pending/polled=(1,0),(1,1) "
           "roundtrip=equal\n");

    /* A polled bit without its captured request is still an invalid candidate. */
    {
        uint8_t *bad = copy_state(r);
        size_t pending = locate(r, offsetof(struct nesturbator, cpu.nmi_pending), 1u);
        size_t polled = locate(r, offsetof(struct nesturbator, cpu.nmi_polled), 1u);
        struct guard g;
        CHECK(pending != 0u && polled != 0u);
        bad[pending] = 0u;
        st_recrc(bad, r->state_size);
        guard_open(&g, r->inst);
        refuse(&g, bad, r->state_size, NESTURBATOR_ERR_STATE_INVALID,
               "nmi_polled requires captured request", r->path);
        guard_close(&g);
        CHECK_EQ_U64(b[polled], 1u);
        free(bad);
    }
    free(roundtrip);
    free(early);
    free(b);
}

static void entry_state(struct rom *r, uint8_t *baseline, uint8_t *state,
                        enum nesturbator_entry_origin origin, uint8_t next_action,
                        uint8_t select_nmi)
{
    struct nesturbator *nes = (struct nesturbator *)r->inst;
    uint8_t first = origin == NESTURBATOR_ENTRY_NONE  ? 0u
                    : origin == NESTURBATOR_ENTRY_BRK ? 2u
                                                      : 1u;
    CHECK_EQ_U64(nesturbator_load_state(r->inst, baseline, r->state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_reset(r->inst), NESTURBATOR_OK);
    nesturbator__cpu_entry_begin(nes, origin);
    while (nes->cpu.entry_origin != NESTURBATOR_ENTRY_NONE &&
           nes->cpu.entry_next_action < next_action) {
        if (select_nmi != 0u && nes->cpu.entry_next_action == 4u)
            st_assert_nmi_pin(nes);
        CHECK_EQ_U64(nesturbator__cpu_entry_action(nes), 1u);
    }
    CHECK_EQ_U64(nes->cpu.entry_origin, origin);
    CHECK_EQ_U64(nes->cpu.entry_next_action, next_action);
    if (origin == NESTURBATOR_ENTRY_NMI)
        CHECK_EQ_U64(nes->cpu.entry_vector, NESTURBATOR_ENTRY_VECTOR_NMI);
    else if (next_action < 5u)
        CHECK_EQ_U64(nes->cpu.entry_vector, NESTURBATOR_ENTRY_VECTOR_NONE);
    else
        CHECK_EQ_U64(nes->cpu.entry_vector, select_nmi != 0u ? NESTURBATOR_ENTRY_VECTOR_NMI
                                                             : NESTURBATOR_ENTRY_VECTOR_IRQ);
    CHECK(first <= next_action);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, state, r->state_size), NESTURBATOR_OK);
}

static void reject_entry_control(struct rom *r, const uint8_t *valid, size_t field, uint8_t value,
                                 const char *what)
{
    uint8_t *bad = (uint8_t *)malloc(r->state_size);
    uint8_t *actual = (uint8_t *)malloc(r->state_size);
    uint8_t *expected = (uint8_t *)malloc(r->state_size);
    nesturbator *control = st_make_instance();
    struct guard g;
    CHECK(bad != NULL && actual != NULL && expected != NULL && control != NULL);
    if (bad == NULL || actual == NULL || expected == NULL || control == NULL)
        goto done;

    memcpy(bad, valid, r->state_size);
    bad[field] = value;
    st_recrc(bad, r->state_size);
    CHECK_EQ_U64(nesturbator_load_state(r->inst, valid, r->state_size), NESTURBATOR_OK);
    st_load(control, r->data, r->size);
    CHECK_EQ_U64(nesturbator_load_state(control, valid, r->state_size), NESTURBATOR_OK);
    guard_open(&g, r->inst);
    refuse(&g, bad, r->state_size, NESTURBATOR_ERR_STATE_INVALID, what, r->path);
    guard_close(&g);

    /* A refused candidate must leave the next real entry action identical. */
    CHECK_EQ_U64(nesturbator__cpu_entry_action((struct nesturbator *)r->inst),
                 nesturbator__cpu_entry_action((struct nesturbator *)control));
    CHECK_EQ_U64(nesturbator_save_state(r->inst, actual, r->state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(control, expected, r->state_size), NESTURBATOR_OK);
    CHECK(memcmp(actual, expected, r->state_size) == 0);
    CHECK_EQ_U64(nesturbator_load_state(r->inst, valid, r->state_size), NESTURBATOR_OK);

done:
    if (control != NULL)
        nesturbator_destroy(control);
    free(expected);
    free(actual);
    free(bad);
}

static void check_entry_roundtrip(struct rom *r, const uint8_t *state, const char *label)
{
    uint8_t *roundtrip = (uint8_t *)malloc(r->state_size);
    struct nesturbator *nes = (struct nesturbator *)r->inst;
    CHECK(roundtrip != NULL);
    if (roundtrip == NULL)
        return;
    CHECK_EQ_U64(nesturbator_load_state(r->inst, state, r->state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, roundtrip, r->state_size), NESTURBATOR_OK);
    CHECK(memcmp(roundtrip, state, r->state_size) == 0);
    printf("row entry %-28s origin=%u next=%u vector=%u low=%02x load=0 roundtrip=equal\n", label,
           (unsigned)nes->cpu.entry_origin, (unsigned)nes->cpu.entry_next_action,
           (unsigned)nes->cpu.entry_vector, (unsigned)nes->cpu.entry_vector_low);
    free(roundtrip);
}

static void case_entry_history(struct rom *r)
{
    uint8_t *baseline = (uint8_t *)malloc(r->state_size);
    uint8_t *valid = (uint8_t *)malloc(r->state_size);
    struct nesturbator *nes = (struct nesturbator *)r->inst;
    size_t origin = locate(r, offsetof(struct nesturbator, cpu.entry_origin), 1u);
    size_t action = locate(r, offsetof(struct nesturbator, cpu.entry_next_action), 1u);
    size_t vector = locate(r, offsetof(struct nesturbator, cpu.entry_vector), 1u);
    size_t low = locate(r, offsetof(struct nesturbator, cpu.entry_vector_low), 1u);
    size_t jammed = locate(r, offsetof(struct nesturbator, cpu.jammed), 1u);
    size_t nmi_polled = locate(r, offsetof(struct nesturbator, cpu.nmi_polled), 1u);
    size_t nmi_pending = locate(r, offsetof(struct nesturbator, cpu.nmi_pending), 1u);
    size_t nmi_prev = locate(r, offsetof(struct nesturbator, cpu.nmi_prev), 1u);
    size_t poll_latch = locate(r, offsetof(struct nesturbator, cpu.poll_latch), 1u);
    size_t irq_accepted = locate(r, offsetof(struct nesturbator, cpu.irq_accepted), 1u);
    CHECK(baseline != NULL && valid != NULL);
    CHECK(origin != 0u && action != 0u && vector != 0u && low != 0u && jammed != 0u &&
          nmi_polled != 0u && nmi_pending != 0u && nmi_prev != 0u && poll_latch != 0u &&
          irq_accepted != 0u);
    if (baseline == NULL || valid == NULL || origin == 0u || action == 0u || vector == 0u ||
        low == 0u || jammed == 0u || nmi_polled == 0u || poll_latch == 0u || nmi_pending == 0u ||
        nmi_prev == 0u || irq_accepted == 0u) {
        free(valid);
        free(baseline);
        return;
    }

    CHECK_EQ_U64(nesturbator_reset(r->inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, baseline, r->state_size), NESTURBATOR_OK);

    /* Every source-reachable completed action cutpoint has a public-loader
       sibling. This is independent of the existing interrupt-entry suite's
       instruction/stack assertions. */
    for (enum nesturbator_entry_origin o = NESTURBATOR_ENTRY_BRK; o <= NESTURBATOR_ENTRY_NMI; ++o) {
        uint8_t first = o == NESTURBATOR_ENTRY_BRK ? 2u : 1u;
        for (uint8_t select_nmi = 0u; select_nmi <= 1u; ++select_nmi) {
            if (o == NESTURBATOR_ENTRY_NMI && select_nmi != 0u)
                continue;
            for (uint8_t next = first; next <= 7u; ++next) {
                if (select_nmi != 0u && next < 5u)
                    continue;
                entry_state(r, baseline, valid, o, next, select_nmi);
                check_entry_roundtrip(r, valid,
                                      o == NESTURBATOR_ENTRY_BRK   ? "BRK"
                                      : o == NESTURBATOR_ENTRY_IRQ ? "IRQ"
                                                                   : "NMI");
            }
        }
    }

    /* A distinct NMI edge after IRQ's C4 vector choice stays pending while
       the older selected IRQ pair remains live. The bus action samples the
       event; the CPU latch itself is never injected. */
    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_IRQ, 5u, 0u);
    CHECK_EQ_U64(nes->cpu.entry_vector, NESTURBATOR_ENTRY_VECTOR_IRQ);
    st_assert_nmi_pin(nes);
    CHECK_EQ_U64(nesturbator__cpu_entry_action(nes), 1u); /* C5 */
    CHECK_EQ_U64(nes->cpu.entry_next_action, 6u);
    CHECK_EQ_U64(nes->cpu.entry_vector, NESTURBATOR_ENTRY_VECTOR_IRQ);
    CHECK_EQ_U64(nes->cpu.nmi_pending, NESTURBATOR_NMI_INHIBITED);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, valid, r->state_size), NESTURBATOR_OK);
    check_entry_roundtrip(r, valid, "IRQ C6 + new edge");
    reject_entry_control(r, valid, nmi_prev, 0u, "inhibited input was sampled asserted");
    reject_entry_control(r, valid, nmi_polled, 1u, "inhibited input is not recognized");
    reject_entry_control(r, valid, nmi_pending, NESTURBATOR_NMI_RECOGNIZED,
                         "IRQ post-choice input cannot already be recognized");
    reject_entry_control(r, valid, action, 5u, "inhibited input starts only after C5");
    reject_entry_control(r, valid, jammed, 1u, "inhibited input contradicts JAM");
    /* A released live input can still differ from the last sampled high at a
       saved cutpoint. Its next entry sample cancels the unrecognized candidate. */
    nes->ppu.control &= 0x7fu;
    CHECK_EQ_U64(nesturbator_save_state(r->inst, valid, r->state_size), NESTURBATOR_OK);
    check_entry_roundtrip(r, valid, "IRQ C6 inhibited, live released");

    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_IRQ, 5u, 0u);
    reject_entry_control(r, valid, nmi_pending, NESTURBATOR_NMI_INHIBITED,
                         "pre-C5 cannot contain inhibited candidate");

    /* C7 can leave a real inhibited candidate while continuation is idle.
       No ordinary poll or JAM executes between C7 and handler T1. Retain a
       released live line to cover raw/history divergence at this handoff. */
    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_IRQ, 7u, 0u);
    st_assert_nmi_pin(nes);
    CHECK_EQ_U64(nesturbator__cpu_entry_action(nes), 1u);
    CHECK_EQ_U64(nes->cpu.entry_origin, NESTURBATOR_ENTRY_NONE);
    CHECK_EQ_U64(nes->cpu.nmi_pending, NESTURBATOR_NMI_INHIBITED);
    nes->ppu.control &= 0x7fu;
    CHECK_EQ_U64(nesturbator_save_state(r->inst, valid, r->state_size), NESTURBATOR_OK);
    check_entry_roundtrip(r, valid, "idle after C7 inhibited, released");
    reject_entry_control(r, valid, irq_accepted, 1u, "idle candidate precedes IRQ arbitration");
    reject_entry_control(r, valid, jammed, 1u, "idle candidate precedes handler JAM");
    reject_entry_control(r, valid, poll_latch, 1u, "idle candidate has no ordinary IRQ poll");
    reject_entry_control(r, valid, nmi_polled, 1u, "idle candidate has no recognized NMI poll");
    reject_entry_control(r, valid, nmi_prev, 0u, "idle candidate retains sampled high");

    /* Each failed control is a one-byte, CRC-correct mutation of a real legal
       sibling. reject_entry_control also runs and compares its next action. */
    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_NONE, 0u, 0u);
    reject_entry_control(r, valid, action, 1u, "idle has empty continuation");
    reject_entry_control(r, valid, vector, 3u, "idle vector enum range");
    reject_entry_control(r, valid, low, 1u, "idle low byte canonical zero");

    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_IRQ, 1u, 0u);
    reject_entry_control(r, valid, origin, 4u, "entry origin enum range");
    reject_entry_control(r, valid, action, 0u, "active action lower bound");
    reject_entry_control(r, valid, action, 8u, "active action upper bound");
    reject_entry_control(r, valid, vector, 3u, "active vector enum range");

    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_BRK, 2u, 0u);
    reject_entry_control(r, valid, action, 1u, "BRK starts after opcode fetch");
    reject_entry_control(r, valid, vector, NESTURBATOR_ENTRY_VECTOR_IRQ,
                         "BRK vector is unselected through C4");
    reject_entry_control(r, valid, jammed, 1u, "active entry contradicts JAM");
    reject_entry_control(r, valid, nmi_polled, 1u, "active entry cannot retain NMI poll");
    reject_entry_control(r, valid, poll_latch, 1u, "active entry cannot retain IRQ poll");
    reject_entry_control(r, valid, irq_accepted, 1u, "active entry cannot retain accepted IRQ");

    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_IRQ, 5u, 0u);
    reject_entry_control(r, valid, vector, NESTURBATOR_ENTRY_VECTOR_NONE,
                         "IRQ vector is selected after C4");
    reject_entry_control(r, valid, low, 1u, "IRQ low byte absent before C6");

    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_NMI, 1u, 0u);
    reject_entry_control(r, valid, vector, NESTURBATOR_ENTRY_VECTOR_IRQ,
                         "NMI origin keeps NMI vector");
    reject_entry_control(r, valid, vector, NESTURBATOR_ENTRY_VECTOR_NONE,
                         "NMI vector cannot be unselected");

    entry_state(r, baseline, valid, NESTURBATOR_ENTRY_NMI, 6u, 0u);
    reject_entry_control(r, valid, low, 1u, "NMI low byte absent before C6");
    printf("CASE entry-reject CRC-correct controls no-mutation and future-action equal\n");
    free(valid);
    free(baseline);
}

/* ---- Case 6: the CRC-recomputed sweep over the recorded bounds ---- */

static int hex_name(char *dst, size_t n, size_t off, const char *side, int64_t v)
{
    return snprintf(dst, n, "offset %zu %s value %lld", off, side, (long long)v);
}

static void sweep_value(struct rom *r, struct guard *g, uint8_t *b,
                        const struct nesturbator__state_bound *f, const char *side, int64_t v)
{
    char what[120];
    uint8_t old[8];
    memcpy(old, b + f->offset, f->width);
    put_raw(b + f->offset, (uint64_t)v, f->width);
    st_recrc(b, r->state_size);
    hex_name(what, sizeof what, f->offset, side, v);
    refuse(g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, what, r->path);
    memcpy(b + f->offset, old, f->width);
}

static void case_field_sweep(struct rom *r, const struct nesturbator__state_bound *bd, size_t nb)
{
    struct guard g;
    uint8_t *b = copy_state(r);
    guard_open(&g, r->inst);
    for (size_t i = 0u; i < nb; ++i) {
        const struct nesturbator__state_bound *f = &bd[i];
        int64_t tmax, tmin;
        if (f->width == 8u && !f->is_signed)
            continue; /* every 64-bit pattern is legal */
        if (f->is_signed) {
            tmax = f->width == 4u ? INT32_MAX : INT64_MAX;
            tmin = f->width == 4u ? INT32_MIN : INT64_MIN;
        } else {
            tmax = f->width == 1u ? 255 : f->width == 2u ? 65535 : (int64_t)UINT32_MAX;
            tmin = 0;
        }
        if (f->hi < tmax) {
            sweep_value(r, &g, b, f, "above", f->hi + 1);
            sweep_value(r, &g, b, f, "type max", tmax);
        }
        if (f->lo > tmin) {
            sweep_value(r, &g, b, f, "below", f->lo - 1);
            sweep_value(r, &g, b, f, "type min", tmin);
        }
    }
    {
        size_t status = special_off(r, "ppu.status");
        for (unsigned bit = 0u; bit < 5u; ++bit) {
            char what[40];
            uint8_t old = b[status];
            b[status] = (uint8_t)(old | (1u << bit));
            st_recrc(b, r->state_size);
            snprintf(what, sizeof what, "status bit %u", bit);
            refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, what, r->path);
            b[status] = old;
        }
    }
    guard_close(&g);
    free(b);
}

/* The saved offset of the I/O bus byte, found with the age at zero so the byte is not decayed. */
static size_t io_bus_off(struct rom *r)
{
    struct nesturbator__ppu *ppu = &((struct nesturbator *)r->inst)->ppu;
    uint32_t old = nesturbator__ppu_io_age(ppu);
    size_t off;
    nesturbator__ppu_io_set_age(ppu, 0u);
    off = locate(r, offsetof(struct nesturbator, ppu.io_bus), 1u);
    nesturbator__ppu_io_set_age(ppu, old);
    CHECK(off != 0u);
    return off;
}

/* The I/O bus age at its limit means the byte has decayed and is saved as zero, so a state with
   that age and a byte that is not zero could not save back to itself: it is invalid. A decayed
   state, and one a dot short of the limit with a byte, load and save back to the same bytes. */
static void case_io_age(struct rom *r)
{
    uint8_t *b = copy_state(r);
    uint8_t *again = (uint8_t *)malloc(r->state_size);
    size_t age = locate(r, IO_AGE_MEMBER, 4u);
    size_t bus = io_bus_off(r);
    struct guard g;
    CHECK(b != NULL && again != NULL && age != 0u && bus != 0u);
    if (b == NULL || again == NULL || age == 0u || bus == 0u) {
        free(b);
        free(again);
        return;
    }
    put_raw(b + age, 160000u, 4u);
    b[bus] = 0x5au;
    st_recrc(b, r->state_size);
    guard_open(&g, r->inst);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID,
           "io_bus age at limit, byte not zero", r->path);
    guard_close(&g);
    b[bus] = 0u;
    st_recrc(b, r->state_size);
    CHECK_EQ_U64(nesturbator_load_state(r->inst, b, r->state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, again, r->state_size), NESTURBATOR_OK);
    CHECK(memcmp(again, b, r->state_size) == 0);
    put_raw(b + age, 159999u, 4u);
    b[bus] = 0x5au;
    st_recrc(b, r->state_size);
    CHECK_EQ_U64(nesturbator_load_state(r->inst, b, r->state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(r->inst, again, r->state_size), NESTURBATOR_OK);
    CHECK(memcmp(again, b, r->state_size) == 0);
    printf("row io_bus age at limit with a byte load=%d\n", (int)NESTURBATOR_ERR_STATE_INVALID);
    free(again);
    free(b);
}

/* Every recorded field is either a named row or a special: no field escapes the at-bound table. */
static void case_coverage(struct rom *r, const struct nesturbator__state_bound *bd, size_t nb)
{
    size_t known[MAX_BOUNDS], nk = 0u;
    for (size_t i = 0u; i < NROWS; ++i) {
        for (size_t k = 0u; k < ROWS[i].count; ++k) {
            size_t off = locate(r, ROWS[i].member + k * ROWS[i].width, ROWS[i].width);
            if (off != 0u && nk < MAX_BOUNDS)
                known[nk++] = off;
            else if (off == 0u &&
                     (ROWS[i].board == 0 || ROWS[i].board == (int)r->inst->mapper.id)) {
                fprintf(stderr, "row %s is not in the state of %s\n", ROWS[i].name, r->path);
                check_failures++;
            }
        }
    }
    for (size_t i = 0u; i < sizeof SPECIALS / sizeof SPECIALS[0]; ++i)
        known[nk++] = special_off(r, SPECIALS[i].name);
    for (size_t k = 0u; k < NESTURBATOR_SYNTH_TAPS; ++k)
        known[nk++] = locate(r, offsetof(struct nesturbator, synth.impulse[0]) + 8u * k, 8u);
    for (size_t i = 0u; i < nb; ++i) {
        int hit = 0;
        for (size_t k = 0u; k < nk; ++k)
            if (known[k] == bd[i].offset)
                hit = 1;
        if (!hit) {
            fprintf(stderr, "recorded field at offset %zu of %s has no row\n", bd[i].offset,
                    r->path);
            check_failures++;
        }
    }
}

/* ---- Case 7: the at-bound table ---- */

static void load_expect(struct rom *r, uint8_t *b, nesturbator_status want_load,
                        nesturbator_status want_next, const char *what)
{
    nesturbator_status st;
    st_recrc(b, r->state_size);
    if (want_load != NESTURBATOR_OK) {
        struct guard g;
        guard_open(&g, r->inst);
        if (refuse(&g, b, r->state_size, want_load, what, r->path))
            printf("row %-44s load=%d\n", what, (int)want_load);
        guard_close(&g);
        return;
    }
    st = nesturbator_load_state(r->inst, b, r->state_size);
    if (st != NESTURBATOR_OK) {
        fprintf(stderr, "at-bound %s [%s]: load status %d\n", what, base_name(r->path), (int)st);
        check_failures++;
        return;
    }
    st = st_frame(r->inst, st_buttons(21u), NULL, NULL, NULL, NULL);
    if (st == want_next)
        printf("row %-44s load=0 next=%d\n", what, (int)st);
    if (st != want_next) {
        fprintf(stderr, "at-bound %s [%s]: next frame status %d, wanted %d\n", what,
                base_name(r->path), (int)st, (int)want_next);
        check_failures++;
    }
}

static void case_at_bound(struct rom *r, int which, const struct nesturbator__state_bound *bd,
                          size_t nb)
{
    uint8_t *b = copy_state(r);
    for (size_t i = 0u; i < NROWS; ++i) {
        const struct row *w = &ROWS[i];
        if (w->board != which)
            continue;
        for (size_t k = 0u; k < w->count; ++k) {
            size_t off = locate(r, w->member + k * w->width, w->width);
            const struct nesturbator__state_bound *f = NULL;
            int64_t vals[2];
            size_t nv = 1u;
            char what[96];
            for (size_t j = 0u; j < nb; ++j)
                if (bd[j].offset == off)
                    f = &bd[j];
            if (off == 0u || f == NULL) {
                fprintf(stderr, "row %s[%zu] has no recorded bound\n", w->name, k);
                check_failures++;
                continue;
            }
            if (f->hi != w->hi || f->width != w->width) {
                fprintf(stderr, "row %s: recorded hi %lld width %u, table %lld width %zu\n",
                        w->name, (long long)f->hi, (unsigned)f->width, (long long)w->hi, w->width);
                check_failures++;
            }
            vals[0] = w->hi;
            if (w->sgn) {
                vals[1] = -w->hi;
                nv = 2u;
            }
            for (size_t v = 0u; v < nv; ++v) {
                uint8_t old[8];
                /* Plan 41-03: an odd frame's skipped dot 340 leaves spr_skip set until dot 257 of
                   line 0, and a state is saved at that point. spr_skip is valid only on line 0 up
                   to dot 257, so the at-bound line and dot values (261, 340) load only with it
                   clear; the cross-field refusal itself is checked in case_unit_fields. */
                int line_row =
                    strcmp(w->name, "ppu.scanline") == 0 || strcmp(w->name, "ppu.dot") == 0;
                /* An age at the limit means the byte has decayed, so the saved byte must be zero:
                   the cross-field refusal itself is checked in case_io_age. */
                int age_row = strcmp(w->name, "ppu.io_bus_age") == 0;
                size_t bus = age_row ? io_bus_off(r) : 0u;
                uint8_t bus_old = bus != 0u ? b[bus] : 0u;
                size_t skip = line_row ? special_off(r, "ppu.spr_skip") : 0u;
                if (bus != 0u)
                    b[bus] = 0u;
                uint8_t skip_old = skip != 0u ? b[skip] : 0u;
                if (skip != 0u)
                    b[skip] = 0u;
                memcpy(old, b + off, w->width);
                put_raw(b + off, (uint64_t)vals[v], (unsigned)w->width);
                snprintf(what, sizeof what, "%s[%zu]=%lld", w->name, k, (long long)vals[v]);
                load_expect(r, b, NESTURBATOR_OK, w->next, what);
                memcpy(b + off, old, w->width);
                if (skip != 0u)
                    b[skip] = skip_old;
                if (bus != 0u)
                    b[bus] = bus_old;
            }
        }
    }
    free(b);
}

/* Synthesis rows: the sum invariant in the at-bound table. */
static void case_synth(struct rom *r)
{
    uint8_t *b = copy_state(r);
    size_t lvl = special_off(r, "synth.mixed_level");
    size_t integ = special_off(r, "synth.integrator_q15");
    size_t imp[NESTURBATOR_SYNTH_TAPS];
    int32_t old_lvl = rd_i32(b + lvl);
    int64_t old_int = rd_i64(b + integ);
    struct guard g;
    const int64_t B = INT64_C(1) << 40;
    for (size_t k = 0u; k < NESTURBATOR_SYNTH_TAPS; ++k)
        imp[k] = locate(r, offsetof(struct nesturbator, synth.impulse[0]) + 8u * k, 8u);
    guard_open(&g, r->inst);

    /* mixed_level at its bound, alone: the sum no longer holds. */
    if (old_lvl != 32767) {
        put_raw(b + lvl, 32767u, 4u);
        st_recrc(b, r->state_size);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, "mixed_level alone", r->path);
        wr_i64(b + integ, old_int + (int64_t)(32767 - old_lvl) * 32768);
        load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "mixed_level=32767 + integrator");
        put_raw(b + lvl, (uint64_t)(uint32_t)old_lvl, 4u);
        wr_i64(b + integ, old_int);
    }
    guard_close(&g);
    for (size_t k = 0u; k < NESTURBATOR_SYNTH_TAPS; ++k) {
        int64_t old_imp = rd_i64(b + imp[k]);
        int64_t x = old_int + old_imp;
        int64_t nv = x >= 0 ? B : -B;
        char what[64];
        guard_open(&g, r->inst);
        wr_i64(b + imp[k], nv);
        st_recrc(b, r->state_size);
        snprintf(what, sizeof what, "impulse[%zu] alone", k);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, what, r->path);
        guard_close(&g);
        wr_i64(b + integ, x - nv);
        snprintf(what, sizeof what, "impulse[%zu]=+-2^40 + integrator", k);
        load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, what);
        wr_i64(b + imp[k], old_imp);
        wr_i64(b + integ, old_int);
    }
    {
        int64_t old_imp = rd_i64(b + imp[0]);
        int64_t x = old_int + old_imp;
        int64_t nv = x >= 0 ? B : -B;
        guard_open(&g, r->inst);
        wr_i64(b + integ, nv);
        st_recrc(b, r->state_size);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, "integrator alone", r->path);
        guard_close(&g);
        wr_i64(b + imp[0], x - nv);
        load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "integrator=+-2^40 + impulse[0]");
    }
    free(b);
}

/* eval_copy_remaining and its pairing rule. */
static void case_eval(struct rom *r)
{
    uint8_t *b = copy_state(r);
    size_t ecr = special_off(r, "ppu.eval_copy_remaining");
    size_t ec = locate(r, offsetof(struct nesturbator, ppu.eval_count), 1u);
    struct guard g;
    b[ecr] = 3u;
    b[ec] = 0u;
    st_recrc(b, r->state_size);
    guard_open(&g, r->inst);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID,
           "eval_copy_remaining 3 needs eval_count >= 1", r->path);
    guard_close(&g);
    b[ec] = 1u;
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "eval_copy_remaining=3 eval_count=1");
    {
        size_t st = special_off(r, "ppu.status");
        b[ecr] = 0u;
        b[ec] = 0u;
        b[st] = 0xe0u;
        load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "ppu.status=0xe0");
    }
    free(b);
}

/* The secondary-OAM address counter/latch and the $2001 pending-mask rules. */
static void case_oam2(struct rom *r)
{
    uint8_t *b = copy_state(r);
    size_t addr = special_off(r, "ppu.oam2_addr");
    size_t ovf = special_off(r, "ppu.oam2_overflow");
    size_t pending = special_off(r, "ppu.mask_pending");
    size_t delay = locate(r, offsetof(struct nesturbator, ppu.mask_delay), 1u);
    size_t mask = locate(r, offsetof(struct nesturbator, ppu.mask), 1u);
    struct guard g;
    CHECK(addr != 0u && ovf != 0u && pending != 0u && delay != 0u && mask != 0u);
    if (addr == 0u || ovf == 0u || pending == 0u || delay == 0u || mask == 0u) {
        free(b);
        return;
    }

    /* Start from a canonical idle transition so each rule is tested alone. */
    b[delay] = 0u;
    b[pending] = b[mask];

    /* A latched increment leaves the address at 0. */
    b[ovf] = 1u;
    b[addr] = 1u;
    st_recrc(b, r->state_size);
    guard_open(&g, r->inst);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, "oam2_overflow needs address 0",
           r->path);
    guard_close(&g);
    b[addr] = 0u;
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "oam2_overflow=1 address=0");

    /* With no transition pending the pending mask equals the applied mask. */
    b[ovf] = 0u;
    b[pending] = (uint8_t)(b[mask] ^ 0xffu);
    st_recrc(b, r->state_size);
    guard_open(&g, r->inst);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, "mask_delay 0 needs pending = mask",
           r->path);
    guard_close(&g);
    b[pending] = b[mask];
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "mask_delay=0 pending=mask");

    /* A pending transition may carry any value. */
    b[delay] = 3u;
    b[pending] = (uint8_t)(b[mask] ^ 0xffu);
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "mask_delay=3 pending free");
    free(b);
}

/* The sprite output unit fields: spr_halted holds only bit 7 of each lane, corrupt is 0 or bit 7
   with a five-bit seed, and spr_skip is set only on scanline 0 up to dot 257. */
static void case_unit_fields(struct rom *r)
{
    uint8_t *b = copy_state(r);
    size_t halted = special_off(r, "ppu.spr_halted");
    size_t skip = special_off(r, "ppu.spr_skip");
    size_t corrupt = special_off(r, "ppu.corrupt");
    size_t line = locate(r, offsetof(struct nesturbator, ppu.scanline), 2u);
    size_t dot = locate(r, offsetof(struct nesturbator, ppu.dot), 2u);
    static const uint8_t bad_lanes[][2] = {{0u, 0x01u}, {3u, 0x7fu}, {7u, 0x40u}, {5u, 0x81u}};
    static const uint8_t bad_corrupt[] = {0x01u, 0x40u, 0xa0u, 0xe0u};
    static const uint8_t good_corrupt[] = {0x00u, 0x80u, 0x9fu};
    struct guard g;
    CHECK(halted != 0u && skip != 0u && corrupt != 0u && line != 0u && dot != 0u);
    if (halted == 0u || skip == 0u || corrupt == 0u || line == 0u || dot == 0u) {
        free(b);
        return;
    }
    memset(b + halted, 0, 8u);
    b[skip] = 0u;
    b[corrupt] = 0u;
    for (size_t i = 0u; i < sizeof bad_lanes / sizeof bad_lanes[0]; ++i) {
        char what[48];
        b[halted + bad_lanes[i][0]] = bad_lanes[i][1];
        st_recrc(b, r->state_size);
        snprintf(what, sizeof what, "spr_halted lane %u byte %02x", (unsigned)bad_lanes[i][0],
                 (unsigned)bad_lanes[i][1]);
        guard_open(&g, r->inst);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, what, r->path);
        guard_close(&g);
        b[halted + bad_lanes[i][0]] = 0u;
    }
    memset(b + halted, 0x80, 8u);
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "spr_halted all lanes drawing");
    memset(b + halted, 0, 8u);
    b[halted + 4u] = 0x80u;
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "spr_halted lane 4 drawing");
    b[halted + 4u] = 0u;

    for (size_t i = 0u; i < sizeof bad_corrupt; ++i) {
        char what[48];
        b[corrupt] = bad_corrupt[i];
        st_recrc(b, r->state_size);
        snprintf(what, sizeof what, "corrupt %02x", (unsigned)bad_corrupt[i]);
        guard_open(&g, r->inst);
        refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, what, r->path);
        guard_close(&g);
    }
    for (size_t i = 0u; i < sizeof good_corrupt; ++i) {
        char what[48];
        b[corrupt] = good_corrupt[i];
        snprintf(what, sizeof what, "corrupt %02x", (unsigned)good_corrupt[i]);
        load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, what);
    }
    b[corrupt] = 0u;

    /* spr_skip: line 5 is refused, line 0 past dot 257 is refused, line 0 dot 257 is accepted. */
    b[skip] = 1u;
    b[line] = 5u;
    b[line + 1u] = 0u;
    b[dot] = 100u;
    b[dot + 1u] = 0u;
    st_recrc(b, r->state_size);
    guard_open(&g, r->inst);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, "spr_skip off scanline 0", r->path);
    guard_close(&g);
    b[line] = 0u;
    b[dot] = 0x02u; /* dot 258 */
    b[dot + 1u] = 0x01u;
    st_recrc(b, r->state_size);
    guard_open(&g, r->inst);
    refuse(&g, b, r->state_size, NESTURBATOR_ERR_STATE_INVALID, "spr_skip past dot 257", r->path);
    guard_close(&g);
    b[dot] = 0x01u; /* dot 257 */
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "spr_skip scanline 0 dot 257");
    free(b);
}

/* ---- Case 8: the ppu_ticks gap ---- */

static void case_ppu_gap(struct rom *r)
{
    uint8_t *b = copy_state(r);
    size_t pt_off = special_off(r, "ppu.ppu_ticks");
    uint64_t pt = le64(b + pt_off);
    uint64_t tpf = NESTURBATOR_TICKS_PER_FRAME;
    put_raw(b + H_TICKS, pt + tpf - 1u, 8u);
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "ticks - ppu_ticks = TPF - 1");
    put_raw(b + H_TICKS, pt + tpf, 8u);
    load_expect(r, b, NESTURBATOR_ERR_STATE_INVALID, NESTURBATOR_OK, "ticks - ppu_ticks = TPF");
    put_raw(b + H_TICKS, pt + tpf + 1u, 8u);
    load_expect(r, b, NESTURBATOR_ERR_STATE_INVALID, NESTURBATOR_OK, "ticks - ppu_ticks = TPF + 1");
    put_raw(b + H_TICKS, pt, 8u);
    put_raw(b + pt_off, pt + 1u, 8u);
    load_expect(r, b, NESTURBATOR_ERR_STATE_INVALID, NESTURBATOR_OK, "ppu_ticks = ticks + 1");
    /* The deferred second $2006 write leaves the PPU exactly one dot (8 ticks)
       ahead; that one-dot lead loads, and a larger lead does not. */
    put_raw(b + pt_off, pt + 8u, 8u);
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "ppu_ticks = ticks + 8 (one deferred dot)");
    put_raw(b + pt_off, pt + 9u, 8u);
    load_expect(r, b, NESTURBATOR_ERR_STATE_INVALID, NESTURBATOR_OK, "ppu_ticks = ticks + 9");
    put_raw(b + pt_off, 0u, 8u);
    put_raw(b + H_TICKS, UINT64_C(1) << 50, 8u);
    load_expect(r, b, NESTURBATOR_ERR_STATE_INVALID, NESTURBATOR_OK, "ppu_ticks = 0, ticks = 2^50");
    /* CR-01: ticks near 2^64 wrapped the frame loop and never returned. */
    put_raw(b + pt_off, UINT64_MAX, 8u);
    put_raw(b + H_TICKS, UINT64_MAX, 8u);
    load_expect(r, b, NESTURBATOR_ERR_STATE_INVALID, NESTURBATOR_OK, "ticks = ppu_ticks = 2^64-1");
    put_raw(b + pt_off, (UINT64_C(1) << 62) + 1u, 8u);
    put_raw(b + H_TICKS, (UINT64_C(1) << 62) + 1u, 8u);
    load_expect(r, b, NESTURBATOR_ERR_STATE_INVALID, NESTURBATOR_OK,
                "ticks = ppu_ticks = 2^62 + 1");
    put_raw(b + pt_off, UINT64_C(1) << 62, 8u);
    put_raw(b + H_TICKS, UINT64_C(1) << 62, 8u);
    load_expect(r, b, NESTURBATOR_OK, NESTURBATOR_OK, "ticks = ppu_ticks = 2^62");
    free(b);
}

static uint8_t generated_fcgmk_image[16u + 262144u + 131072u];

static size_t fcgmk_state_field(struct rom *r, size_t member, size_t width)
{
    size_t off = locate(r, member, width);
    CHECK(off != 0u);
    return off;
}

static void reject_fcgmk_value(struct rom *r, struct guard *g, uint8_t *bad, size_t off,
                               size_t width, uint64_t value, const char *what)
{
    memcpy(bad, r->state, r->state_size);
    put_raw(bad + off, value, (unsigned)width);
    st_recrc(bad, r->state_size);
    refuse(g, bad, r->state_size, NESTURBATOR_ERR_STATE_INVALID, what, r->path);
}

static void case_fcgmk_state_fields(void)
{
    nesturbator *inst = st_make_instance();
    CHECK(inst != NULL);
    if (inst == NULL)
        return;

    memset(generated_fcgmk_image, 0, sizeof generated_fcgmk_image);
    memcpy(generated_fcgmk_image, "NES\032", 4u);
    generated_fcgmk_image[4] = 0x10u;
    generated_fcgmk_image[5] = 0x10u;
    generated_fcgmk_image[6] = 0x50u;
    generated_fcgmk_image[7] = 0x40u;
    generated_fcgmk_image[16u + 31u * 8192u + 0x1ffcu] = 0u;
    generated_fcgmk_image[16u + 31u * 8192u + 0x1ffdu] = 0x80u;
    CHECK_EQ_U64(nesturbator_load_cartridge_board(
                     inst, generated_fcgmk_image, sizeof generated_fcgmk_image,
                     NESTURBATOR_BOARD_FC_GMK, NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_OK);

    struct nesturbator *nes = (struct nesturbator *)inst;
    struct nesturbator__psg_5b *psg = &nes->mapper.reg.fc_gmk.psg;
    nes->mapper.reg.fc_gmk.command = 11u;
    nes->mapper.reg.fc_gmk.prg_low = 0x45u;
    nes->mapper.reg.fc_gmk.prg[0] = 5u;
    nes->mapper.reg.fc_gmk.prg[1] = 6u;
    nes->mapper.reg.fc_gmk.prg[2] = 7u;
    for (unsigned i = 0u; i < 8u; ++i)
        nes->mapper.reg.fc_gmk.chr[i] = (uint8_t)(i + 1u);
    nes->mapper.reg.fc_gmk.mirror = 2u;
    nes->mapper.reg.fc_gmk.irq_counter = 0x1234u;
    nes->mapper.reg.fc_gmk.irq_control = 0x81u;
    psg->select = 0xf1u; /* Raw high bits are valid and preserve write inhibit. */
    static const uint8_t psg_regs[14] = {0x34u, 0x02u, 0x56u, 0x01u, 0x78u, 0x03u, 0x1au,
                                         0x3bu, 0x1cu, 0x1du, 0x1eu, 0x23u, 0x45u, 0x0eu};
    memcpy(psg->regs, psg_regs, sizeof psg_regs);
    psg->tone_count[0] = 0x345u;
    psg->tone_count[1] = 0x567u;
    psg->tone_count[2] = 0x789u;
    psg->tone_outputs = 5u;
    psg->noise_count = 17u;
    psg->noise_lfsr = 0x12345u;
    psg->envelope_subcycle = 6u;
    psg->envelope_count = 0x1234u;
    psg->envelope_level = 27u;
    psg->envelope_up = 1u;
    psg->envelope_hold = 1u;
    CHECK_EQ_U64(nesturbator__mapper_load(nes), 1u);

    struct rom generated;
    memset(&generated, 0, sizeof generated);
    generated.path = "generated FC-GMK fixture";
    generated.inst = inst;
    generated.state_size = nesturbator_state_size(inst);
    CHECK(generated.state_size > HEADER);
    if (generated.state_size <= HEADER) {
        nesturbator_destroy(inst);
        return;
    }
    generated.state = (uint8_t *)malloc(generated.state_size);
    CHECK(generated.state != NULL);
    if (generated.state == NULL) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_save_state(inst, generated.state, generated.state_size),
                 NESTURBATOR_OK);
    CHECK_EQ_HEX(generated.state[H_BOARD], NESTURBATOR_BOARD_FC_GMK);

    /* All state-load refusals use the same instance guard and valid generated
       baseline, so the first status and byte-for-byte no-mutation claim are
       checked for every FC-GMK-specific control. */
    case_header(&generated);
    struct nesturbator__state_bound bounds[MAX_BOUNDS];
    size_t bound_count = nesturbator__state_bounds(inst, bounds, MAX_BOUNDS);
    CHECK(bound_count > 0u && bound_count <= MAX_BOUNDS);
    case_field_sweep(&generated, bounds, bound_count);
    case_coverage(&generated, bounds, bound_count);
    case_flip(&generated);

    uint8_t *bad = copy_state(&generated);
    uint8_t *roundtrip = (uint8_t *)malloc(generated.state_size);
    CHECK(bad != NULL && roundtrip != NULL);
    if (bad != NULL && roundtrip != NULL) {
        /* A high-nibble select is canonical serialized state, not a bad mask. */
        psg->select = 1u;
        CHECK_EQ_U64(nesturbator_load_state(inst, generated.state, generated.state_size),
                     NESTURBATOR_OK);
        CHECK_EQ_HEX(psg->select, 0xf1u);
        CHECK_EQ_U64(nesturbator_save_state(inst, roundtrip, generated.state_size), NESTURBATOR_OK);
        CHECK(memcmp(roundtrip, generated.state, generated.state_size) == 0);

        struct guard g;
        guard_open(&g, inst);
        size_t off = fcgmk_state_field(&generated,
                                       offsetof(struct nesturbator, mapper.reg.fc_gmk.prg_low), 1u);
        reject_fcgmk_value(&generated, &g, bad, off, 1u, 0x20u, "FC-GMK PRG control reserved bit");
        off = fcgmk_state_field(&generated,
                                offsetof(struct nesturbator, mapper.reg.fc_gmk.irq_control), 1u);
        reject_fcgmk_value(&generated, &g, bad, off, 1u, 0x02u, "FC-GMK IRQ control reserved bit");

        static const uint8_t masked_regs[] = {1u, 3u, 5u, 6u, 7u, 8u, 9u, 10u, 13u};
        static const uint8_t masked_values[] = {0x10u, 0x10u, 0x10u, 0x20u, 0x40u,
                                                0x20u, 0x20u, 0x20u, 0x10u};
        for (unsigned i = 0u; i < sizeof masked_regs; ++i) {
            const uint8_t reg = masked_regs[i];
            off = fcgmk_state_field(
                &generated, offsetof(struct nesturbator, mapper.reg.fc_gmk.psg.regs[0]) + reg, 1u);
            char what[72];
            snprintf(what, sizeof what, "FC-GMK PSG reg[%u] reserved bits", reg);
            reject_fcgmk_value(&generated, &g, bad, off, 1u, masked_values[i], what);
        }

        off = fcgmk_state_field(&generated,
                                offsetof(struct nesturbator, mapper.reg.fc_gmk.psg.noise_lfsr), 4u);
        reject_fcgmk_value(&generated, &g, bad, off, 4u, 0u, "FC-GMK PSG zero LFSR forbidden");
        reject_fcgmk_value(&generated, &g, bad, off, 4u, 0x20000u,
                           "FC-GMK PSG LFSR exceeds 17 bits");
        off = fcgmk_state_field(
            &generated, offsetof(struct nesturbator, mapper.reg.fc_gmk.psg.tone_count[0]), 2u);
        reject_fcgmk_value(&generated, &g, bad, off, 2u, 4095u, "FC-GMK tone divider range");
        off = fcgmk_state_field(
            &generated, offsetof(struct nesturbator, mapper.reg.fc_gmk.psg.noise_count), 1u);
        reject_fcgmk_value(&generated, &g, bad, off, 1u, 31u, "FC-GMK noise divider range");
        off = fcgmk_state_field(
            &generated, offsetof(struct nesturbator, mapper.reg.fc_gmk.psg.envelope_subcycle), 1u);
        reject_fcgmk_value(&generated, &g, bad, off, 1u, 16u, "FC-GMK envelope subcycle range");
        off = fcgmk_state_field(
            &generated, offsetof(struct nesturbator, mapper.reg.fc_gmk.psg.envelope_count), 2u);
        reject_fcgmk_value(&generated, &g, bad, off, 2u, 65535u, "FC-GMK envelope divider range");
        off = fcgmk_state_field(
            &generated, offsetof(struct nesturbator, mapper.reg.fc_gmk.psg.envelope_up), 1u);
        reject_fcgmk_value(&generated, &g, bad, off, 1u, 2u, "FC-GMK envelope direction flag");
        off = fcgmk_state_field(
            &generated, offsetof(struct nesturbator, mapper.reg.fc_gmk.psg.envelope_hold), 1u);
        reject_fcgmk_value(&generated, &g, bad, off, 1u, 2u, "FC-GMK envelope hold flag");

        /* A pending IRQ needs both command D bits: only then can the counter raise it, and
           every command D write clears it. */
        const size_t irq_off =
            fcgmk_state_field(&generated, offsetof(struct nesturbator, mapper.irq), 1u);
        const size_t control_off = fcgmk_state_field(
            &generated, offsetof(struct nesturbator, mapper.reg.fc_gmk.irq_control), 1u);
        static const uint8_t controls[4] = {0x00u, 0x01u, 0x80u, 0x81u};
        for (unsigned i = 0u; i < 3u; ++i) {
            char what[72];
            snprintf(what, sizeof what, "FC-GMK pending IRQ with control 0x%02x", controls[i]);
            memcpy(bad, generated.state, generated.state_size);
            bad[irq_off] = 1u;
            bad[control_off] = controls[i];
            st_recrc(bad, generated.state_size);
            refuse(&g, bad, generated.state_size, NESTURBATOR_ERR_STATE_INVALID, what,
                   generated.path);
        }
        guard_close(&g);

        /* The pairs the board can reach load: 0x81 pending, and every control not pending. */
        for (unsigned i = 0u; i < 5u; ++i) {
            const uint8_t pending = i == 4u ? 1u : 0u;
            const uint8_t control = i == 4u ? 0x81u : controls[i];
            char what[72];
            snprintf(what, sizeof what, "FC-GMK IRQ %u with control 0x%02x", pending, control);
            memcpy(bad, generated.state, generated.state_size);
            bad[irq_off] = pending;
            bad[control_off] = control;
            st_recrc(bad, generated.state_size);
            CHECK_EQ_U64(nesturbator_load_state(inst, bad, generated.state_size), NESTURBATOR_OK);
            CHECK_EQ_HEX(nes->mapper.irq, pending);
            CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.irq_control, control);
            load_expect(&generated, bad, NESTURBATOR_OK, NESTURBATOR_OK, what);
        }
    }
    free(roundtrip);
    free(bad);
    free(generated.state);
    nesturbator_destroy(inst);
}

/* ---- Driver ---- */

int main(int argc, char **argv)
{
    struct rom *roms;
    size_t n, first = 1u;
    if (argc > 1 && strcmp(argv[1], "--short") == 0) {
        g_short = 1;
        g_flip_ram_stride = 97u;
        first = 2u;
    }
    if (argc <= (int)first) {
        fprintf(stderr, "usage: core.state_reject [--short] <rom>...\n");
        return 2;
    }
    n = (size_t)argc - first;
    roms = (struct rom *)calloc(n, sizeof *roms);
    for (size_t i = 0u; i < n; ++i)
        rom_open(&roms[i], argv[first + i]);

    case_cross_rom(roms, n);
    for (size_t i = 0u; i < n; ++i) {
        struct nesturbator__state_bound bd[MAX_BOUNDS];
        size_t nb = nesturbator__state_bounds(roms[i].inst, bd, MAX_BOUNDS);
        const char *nm = base_name(roms[i].path);
        int which = -1;
        CHECK(nb > 0u && nb <= MAX_BOUNDS);
        if (strcmp(nm, "dabg.nes") == 0)
            which = 0;
        else if (strcmp(nm, "M1_P512K_CR8K_S32K.nes") == 0)
            which = 1;
        else if (strcmp(nm, "M4_P128K_CR8K.nes") == 0)
            which = 4;
        else if (strcmp(nm, "mmc5.nes") == 0)
            which = 5;
        printf("%s: %zu bytes, %zu bounded fields\n", nm, roms[i].state_size, nb);
        case_header(&roms[i]);
        case_truncation(&roms[i]);
        case_nmi_history(&roms[i]);
        case_entry_history(&roms[i]);
        case_two_faults(&roms[i]);
        case_flip(&roms[i]);
        case_field_sweep(&roms[i], bd, nb);
        case_coverage(&roms[i], bd, nb);
        if (which >= 0) {
            case_at_bound(&roms[i], which, bd, nb);
            if (which == 0) {
                case_synth(&roms[i]);
                case_eval(&roms[i]);
                case_oam2(&roms[i]);
                case_unit_fields(&roms[i]);
                case_ppu_gap(&roms[i]);
                case_io_age(&roms[i]);
            }
        }
    }
    case_fcgmk_state_fields();
    for (size_t i = 0u; i < n; ++i)
        rom_close(&roms[i]);
    free(roms);
    CHECK_DONE();
}
