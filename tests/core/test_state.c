/* STATE-01, STATE-02 (D-01 to D-08, D-16): save states of the library. The tracer saves dabg.nes
   (NROM) at frame 60, loads the state into a fresh instance and checks that the next 60 frames,
   their audio, their ticks and the final state bytes equal the uninterrupted run's. argv[1] is
   tests/roms/dabg.nes. White box: includes internal.h to compare whole instances. The st_*
   helpers live in tests/state_test.h, shared with the fork and sweep tests. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "nesturbator.h"
#include "../check.h"
#include "../ines.h"
#include "../state_test.h"

/* ---- Cases ---- */

#define TRACER_FRAMES 60u

/* Tracer: save dabg at frame 60, load it into a fresh instance, run the next 60 frames on both,
   and compare every digest, every tick count, every frame number and the final state bytes. */
static void tracer_round_trip(const uint8_t *rom, size_t rom_size)
{
    uint32_t video_a[TRACER_FRAMES], audio_a[TRACER_FRAMES];
    uint64_t ticks_a[TRACER_FRAMES], frame_a[TRACER_FRAMES];
    nesturbator *a = st_make_instance();
    nesturbator *b = st_make_instance();
    size_t size;
    uint8_t *state, *final_a, *final_b;
    struct st_snap snap;
    st_load(a, rom, rom_size);
    for (uint32_t n = 1u; n <= TRACER_FRAMES; ++n)
        CHECK_EQ_U64(st_frame(a, st_buttons(n), NULL, NULL, NULL, NULL), NESTURBATOR_OK);
    size = nesturbator_state_size(a);
    CHECK(size > 64u);
    state = (uint8_t *)malloc(size);
    final_a = (uint8_t *)malloc(size);
    final_b = (uint8_t *)malloc(size);
    st_snapshot(a, &snap);
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
    /* D-01: save takes a const instance and changes nothing. */
    CHECK(st_same(a, &snap));
    st_snap_free(&snap);
    for (uint32_t i = 0u; i < TRACER_FRAMES; ++i)
        CHECK_EQ_U64(st_frame(a, st_buttons(TRACER_FRAMES + 1u + i), &video_a[i], &audio_a[i],
                              &ticks_a[i], &frame_a[i]),
                     NESTURBATOR_OK);

    st_load(b, rom, rom_size);
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    for (uint32_t i = 0u; i < TRACER_FRAMES; ++i) {
        uint32_t video = 0u, audio = 0u;
        uint64_t ticks = 0u, frame_number = 0u;
        CHECK_EQ_U64(
            st_frame(b, st_buttons(TRACER_FRAMES + 1u + i), &video, &audio, &ticks, &frame_number),
            NESTURBATOR_OK);
        CHECK_EQ_HEX(video, video_a[i]);
        CHECK_EQ_HEX(audio, audio_a[i]);
        CHECK_EQ_U64(ticks, ticks_a[i]);
        CHECK_EQ_U64(frame_number, frame_a[i]);
        CHECK_EQ_U64(frame_number, TRACER_FRAMES + 1u + i);
    }
    CHECK_EQ_U64(nesturbator_save_state(a, final_a, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(b, final_b, size), NESTURBATOR_OK);
    CHECK(memcmp(final_a, final_b, size) == 0);
    free(state);
    free(final_a);
    free(final_b);
    nesturbator_destroy(a);
    nesturbator_destroy(b);
}

/* A dabg instance at frame 60 and its state; shared by the cases below. */
struct fixture {
    nesturbator *inst;
    size_t size;
    uint8_t *state;
    uint64_t frame_number, ticks;
};

static void fixture_make(struct fixture *fx, const uint8_t *rom, size_t rom_size)
{
    fx->inst = st_make_instance();
    st_load(fx->inst, rom, rom_size);
    for (uint32_t n = 1u; n <= TRACER_FRAMES; ++n)
        CHECK_EQ_U64(st_frame(fx->inst, st_buttons(n), NULL, NULL, &fx->ticks, &fx->frame_number),
                     NESTURBATOR_OK);
    fx->size = nesturbator_state_size(fx->inst);
    fx->state = (uint8_t *)malloc(fx->size);
    CHECK_EQ_U64(nesturbator_save_state(fx->inst, fx->state, fx->size), NESTURBATOR_OK);
}

static void fixture_free(struct fixture *fx)
{
    free(fx->state);
    nesturbator_destroy(fx->inst);
}

/* CRC vector (IEEE 802.3): the check value, the empty input and the update property. */
static void crc_vector(void)
{
    static const uint8_t digits[9] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    CHECK_EQ_HEX(nesturbator__crc32(0u, digits, 9u), 0xcbf43926u);
    CHECK_EQ_HEX(nesturbator__crc32(0u, NULL, 0u), 0u);
    CHECK_EQ_HEX(nesturbator__crc32(nesturbator__crc32(0u, digits, 4u), digits + 4, 5u),
                 0xcbf43926u);
}

/* STATE-02: the documented header, byte by byte. */
static void header_layout(const struct fixture *fx)
{
    static const uint8_t magic[8] = {0x89u, 0x4eu, 0x54u, 0x53u, 0x0du, 0x0au, 0x1au, 0x0au};
    const uint8_t *s = fx->state;
    uint32_t crc;
    CHECK(memcmp(s, magic, sizeof magic) == 0);
    CHECK_EQ_U64(le16(s + 8), NESTURBATOR_STATE_FORMAT_VERSION);
    CHECK_EQ_U64(le16(s + 10), 64u);
    CHECK_EQ_U64(le32(s + 12), fx->size);
    CHECK_EQ_U64(le32(s + 16), NESTURBATOR_BEHAVIOUR_REVISION);
    CHECK_EQ_U64(le16(s + 20), 0u); /* dabg is mapper 0 */
    CHECK_EQ_U64(s[22], 0u);
    CHECK_EQ_U64(s[23], 0u);
    CHECK_EQ_HEX(le32(s + 24), ((const struct nesturbator *)fx->inst)->cart.rom_crc32);
    crc = nesturbator__crc32(0u, s, 28u);
    crc = nesturbator__crc32(crc, s + 32, fx->size - 32u);
    CHECK_EQ_HEX(le32(s + 28), crc);
    CHECK_EQ_U64(le64(s + 32), fx->frame_number);
    CHECK_EQ_U64(le64(s + 40), fx->ticks);
    for (size_t i = 48u; i < 64u; ++i)
        CHECK_EQ_U64(s[i], 0u);
    /* The ROM CRC-32 is of the file's PRG and CHR ROM, not of the whole file: it is not zero. */
    CHECK(le32(s + 24) != 0u);
}

/* D-05: save checks in order and writes only on OK. */
static void save_order(const struct fixture *fx)
{
    uint8_t *buf = (uint8_t *)malloc(fx->size + 32u);
    nesturbator *empty = st_make_instance();
    memset(buf, 0xcc, fx->size + 32u);
    CHECK_EQ_U64(nesturbator_save_state(NULL, buf, fx->size), NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(nesturbator_save_state(fx->inst, NULL, fx->size), NESTURBATOR_ERR_ARGUMENT);
    /* No cartridge: the cartridge check comes before the capacity check. */
    CHECK_EQ_U64(nesturbator_save_state(empty, buf, 0u), NESTURBATOR_ERR_STATE_CARTRIDGE);
    CHECK_EQ_U64(nesturbator_save_state(fx->inst, buf, fx->size - 1u),
                 NESTURBATOR_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ_U64(nesturbator_save_state(fx->inst, buf, 0u), NESTURBATOR_ERR_BUFFER_TOO_SMALL);
    /* D-02: no error wrote a byte. */
    for (size_t i = 0u; i < fx->size + 32u; ++i)
        CHECK_EQ_HEX(buf[i], 0xccu);
    /* A larger capacity writes exactly the state size. */
    CHECK_EQ_U64(nesturbator_save_state(fx->inst, buf, fx->size + 32u), NESTURBATOR_OK);
    CHECK(memcmp(buf, fx->state, fx->size) == 0);
    for (size_t i = fx->size; i < fx->size + 32u; ++i)
        CHECK_EQ_HEX(buf[i], 0xccu);
    nesturbator_destroy(empty);
    free(buf);
}

/* Loads a (possibly altered) state, checks the status and, on a refusal, that the instance is
   byte for byte as it was (D-04). */
static void expect_load(nesturbator *inst, const uint8_t *state, size_t size,
                        nesturbator_status want, const char *what)
{
    struct st_snap snap;
    nesturbator_status got;
    st_snapshot(inst, &snap);
    got = nesturbator_load_state(inst, state, size);
    if (got != want)
        fprintf(stderr, "case %s: status %d, wanted %d\n", what, (int)got, (int)want);
    CHECK_EQ_U64(got, want);
    if (want != NESTURBATOR_OK) {
        if (!st_same(inst, &snap))
            fprintf(stderr, "case %s: instance changed by a refused load\n", what);
        CHECK(st_same(inst, &snap));
    }
    st_snap_free(&snap);
}

/* D-04: one case per step, in the order of the checks. The target instance is a fresh one with the
   same cartridge, so a successful load would be visible. */
static void load_order(const struct fixture *fx, const uint8_t *rom, size_t rom_size)
{
    nesturbator *t = st_make_instance();
    uint8_t *s = (uint8_t *)malloc(fx->size + 1u);
    st_load(t, rom, rom_size);

    /* 1: arguments. */
    CHECK_EQ_U64(nesturbator_load_state(NULL, fx->state, fx->size), NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(nesturbator_load_state(t, NULL, fx->size), NESTURBATOR_ERR_ARGUMENT);
    /* 2: shorter than the header. */
    expect_load(t, fx->state, 63u, NESTURBATOR_ERR_STATE_SIZE, "63 bytes");
    expect_load(t, fx->state, 0u, NESTURBATOR_ERR_STATE_SIZE, "0 bytes");
    /* 3: magic and version. */
    memcpy(s, fx->state, fx->size);
    s[0] ^= 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_FORMAT, "magic byte 0");
    memcpy(s, fx->state, fx->size);
    s[7] ^= 0x80u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_FORMAT, "magic byte 7");
    memcpy(s, fx->state, fx->size);
    s[8] = 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_FORMAT, "version 1");
    /* 4: identity, before the length. */
    memcpy(s, fx->state, fx->size);
    s[20] ^= 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CARTRIDGE, "mapper id");
    memcpy(s, fx->state, fx->size);
    s[22] = 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CARTRIDGE, "submapper");
    memcpy(s, fx->state, fx->size);
    s[23] = 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CARTRIDGE, "region");
    memcpy(s, fx->state, fx->size);
    s[24] ^= 0x10u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CARTRIDGE, "rom crc");
    memcpy(s, fx->state, fx->size);
    s[20] ^= 1u;
    expect_load(t, s, 100u, NESTURBATOR_ERR_STATE_CARTRIDGE, "wrong game and wrong length");
    /* 5: lengths. */
    expect_load(t, fx->state, fx->size - 1u, NESTURBATOR_ERR_STATE_SIZE, "one byte short");
    memcpy(s, fx->state, fx->size);
    s[fx->size] = 0u;
    expect_load(t, s, fx->size + 1u, NESTURBATOR_ERR_STATE_SIZE, "one byte long");
    memcpy(s, fx->state, fx->size);
    s[12] ^= 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_SIZE, "total size field");
    /* 6: checksum: a body byte, the behaviour revision, the CRC field, a reserved byte and
       header_size, none with the CRC recomputed. */
    memcpy(s, fx->state, fx->size);
    s[100] ^= 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CHECKSUM, "body byte");
    memcpy(s, fx->state, fx->size);
    s[16] ^= 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CHECKSUM, "behaviour revision");
    memcpy(s, fx->state, fx->size);
    s[28] ^= 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CHECKSUM, "crc field");
    memcpy(s, fx->state, fx->size);
    s[50] ^= 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CHECKSUM, "reserved byte, crc stale");
    memcpy(s, fx->state, fx->size);
    s[10] ^= 1u;
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_CHECKSUM, "header_size, crc stale");
    /* 7: invalid, with the CRC recomputed. A header_size flip is INVALID, never FORMAT. */
    memcpy(s, fx->state, fx->size);
    s[49] = 1u; /* byte 48 now carries the board identity */
    st_recrc(s, fx->size);
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_INVALID, "reserved byte 49");
    memcpy(s, fx->state, fx->size);
    s[63] = 1u;
    st_recrc(s, fx->size);
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_INVALID, "reserved byte 63");
    memcpy(s, fx->state, fx->size);
    s[10] = 63u;
    st_recrc(s, fx->size);
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_INVALID, "header_size 63");
    memcpy(s, fx->state, fx->size);
    s[10] = 65u;
    st_recrc(s, fx->size);
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_INVALID, "header_size 65");
    /* A field out of range: cpu.jammed is body offset 28 (after the 14 core bytes and 14 cpu
       bytes), so byte 64 + 26. */
    memcpy(s, fx->state, fx->size);
    s[64 + 28] = 2u;
    st_recrc(s, fx->size);
    expect_load(t, s, fx->size, NESTURBATOR_ERR_STATE_INVALID, "cpu.jammed 2");
    /* The unaltered state loads. */
    expect_load(t, fx->state, fx->size, NESTURBATOR_OK, "valid state");
    free(s);
    nesturbator_destroy(t);
}

/* STATE-03 edge: with no cartridge the size is 0 and both calls say so. */
static void empty_instance(const struct fixture *fx)
{
    nesturbator *e = st_make_instance();
    uint8_t buf[64];
    CHECK_EQ_U64(nesturbator_state_size(NULL), 0u);
    CHECK_EQ_U64(nesturbator_state_size(e), 0u);
    CHECK_EQ_U64(nesturbator_save_state(e, buf, sizeof buf), NESTURBATOR_ERR_STATE_CARTRIDGE);
    expect_load(e, fx->state, fx->size, NESTURBATOR_ERR_STATE_CARTRIDGE, "load with no cartridge");
    expect_load(e, fx->state, 64u, NESTURBATOR_ERR_STATE_CARTRIDGE, "header only, no cartridge");
    nesturbator_destroy(e);
}

/* D-08: a load restores frame_number and ticks; the first frame after it is the next one. */
static void position_restored(const struct fixture *fx, const uint8_t *rom, size_t rom_size)
{
    nesturbator *t = st_make_instance();
    uint64_t ticks_resumed, frame_resumed, ticks_next, frame_next;
    st_load(t, rom, rom_size);
    CHECK_EQ_U64(nesturbator_load_state(t, fx->state, fx->size), NESTURBATOR_OK);
    CHECK_EQ_U64(
        st_frame(t, st_buttons(TRACER_FRAMES + 1u), NULL, NULL, &ticks_resumed, &frame_resumed),
        NESTURBATOR_OK);
    CHECK_EQ_U64(frame_resumed, fx->frame_number + 1u);
    CHECK_EQ_U64(fx->frame_number, TRACER_FRAMES);
    CHECK_EQ_U64(
        st_frame(fx->inst, st_buttons(TRACER_FRAMES + 1u), NULL, NULL, &ticks_next, &frame_next),
        NESTURBATOR_OK);
    CHECK_EQ_U64(ticks_resumed, ticks_next);
    CHECK_EQ_U64(frame_resumed, frame_next);
    nesturbator_destroy(t);
}

/* ---- Board registers (STATE-02, STATE-03) ---- */

#define BOARD_PAGES (48u + 48u + 8u + 8u)

/* Where every page pointer lands, as an offset: -1 for NULL, the PRG, CHR or PRG-RAM offset with a
   tag in the high bits otherwise, so two instances holding the same image compare equal. */
static void board_pages(const nesturbator *inst, int64_t *out)
{
    const uint8_t *p[BOARD_PAGES];
    size_t n = 0u;
    for (size_t i = 0u; i < 48u; ++i)
        p[n++] = inst->map.cpu_r[i];
    for (size_t i = 0u; i < 48u; ++i)
        p[n++] = inst->map.cpu_w[i];
    for (size_t i = 0u; i < 8u; ++i)
        p[n++] = inst->map.chr_r[i];
    for (size_t i = 0u; i < 8u; ++i)
        p[n++] = inst->map.chr_w[i];
    for (size_t i = 0u; i < n; ++i) {
        if (p[i] == NULL)
            out[i] = -1;
        else if (p[i] >= inst->cart.prg && p[i] < inst->cart.prg + inst->cart.prg_size)
            out[i] = (int64_t)(p[i] - inst->cart.prg);
        else if (p[i] >= inst->cart.chr && p[i] < inst->cart.chr + inst->cart.chr_size)
            out[i] = ((int64_t)1 << 40) + (int64_t)(p[i] - inst->cart.chr);
        else if (inst->cart.prg_ram_size != 0u && p[i] >= inst->cart.prg_ram &&
                 p[i] < inst->cart.prg_ram + inst->cart.prg_ram_size)
            out[i] = ((int64_t)2 << 40) + (int64_t)(p[i] - inst->cart.prg_ram);
        else
            out[i] = ((int64_t)3 << 40);
    }
    for (size_t i = 0u; i < 4u; ++i)
        out[n + i] = inst->map.nt[i];
}

#define BOARD_SLOTS (BOARD_PAGES + 4u)

static uint8_t board_image[16u + 16384u * 16u + 8192u * 16u];

static size_t board_build(uint16_t mapper, uint8_t prg_16k, uint8_t chr_8k, uint8_t ram_shift)
{
    struct ines_spec spec;
    memset(&spec, 0, sizeof spec);
    spec.mapper = mapper;
    spec.prg_16k = prg_16k;
    spec.chr_8k = chr_8k;
    spec.nes2 = ram_shift != 0u ? 1u : 0u;
    spec.prg_ram_shift = ram_shift;
    spec.reset_vector = 0x8000u;
    return ines_build(board_image, sizeof board_image, &spec);
}

/* Registers set by the case, before the save. */
typedef void (*board_set_fn)(struct nesturbator__mapper *m);

/* Saves A with set() applied, loads into a fresh B holding the same image, and requires the
   registers and the rebuilt page tables to be equal. extra is the register bytes the board adds
   and the 8 KiB of PRG RAM a board has to the state over an NROM image with the same CHR kind.
   Returns A for the caller to destroy. */
static void board_case(uint16_t mapper, uint8_t prg_16k, uint8_t chr_8k, uint8_t ram_shift,
                       board_set_fn set, size_t extra)
{
    static int64_t pages_a[BOARD_SLOTS], pages_b[BOARD_SLOTS], pages_0[BOARD_SLOTS];
    nesturbator *a = st_make_instance();
    nesturbator *b = st_make_instance();
    nesturbator *twin = st_make_instance();
    nesturbator *fresh = st_make_instance();
    size_t image = board_build(mapper, prg_16k, chr_8k, ram_shift), size, twin_size;
    uint8_t *state;
    CHECK(image != 0u);
    st_load(a, board_image, image);
    st_load(fresh, board_image, image);
    set(&a->mapper);
    CHECK(nesturbator__mapper_load(a) == 1);
    size = nesturbator_state_size(a);
    state = (uint8_t *)malloc(size);
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
    st_load(b, board_image, image);
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    CHECK(memcmp(&a->mapper, &b->mapper, sizeof a->mapper) == 0);
    board_pages(a, pages_a);
    board_pages(b, pages_b);
    CHECK(memcmp(pages_a, pages_b, sizeof pages_a) == 0);
    if (mapper != 0u) {
        /* The case moved the pages: a load that dropped the registers would differ. */
        board_pages(fresh, pages_0);
        CHECK(memcmp(pages_a, pages_0, sizeof pages_a) != 0);
    }
    /* The state is the NROM state of the same shape plus the board's register bytes. */
    image = board_build(0u, 2u, chr_8k != 0u ? 1u : 0u, 0u);
    st_load(twin, board_image, image);
    twin_size = nesturbator_state_size(twin);
    CHECK_EQ_U64(size - twin_size, extra);
    free(state);
    nesturbator_destroy(a);
    nesturbator_destroy(b);
    nesturbator_destroy(twin);
    nesturbator_destroy(fresh);
}

static void set_uxrom(struct nesturbator__mapper *m)
{
    m->reg.uxrom.bank = 0xa7u;
}
static void set_cnrom(struct nesturbator__mapper *m)
{
    m->reg.cnrom.bank = 0xa7u;
}
static void set_axrom(struct nesturbator__mapper *m)
{
    m->reg.axrom.bank = 0xa7u;
}
static void set_nrom(struct nesturbator__mapper *m)
{
    (void)m;
}

static void set_mmc1(struct nesturbator__mapper *m)
{
    m->reg.mmc1.shift = 0x13u;
    m->reg.mmc1.count = 3u;
    m->reg.mmc1.control_x = 0x1fu;
    m->reg.mmc1.chr0 = 0x05u;
    m->reg.mmc1.chr1 = 0x1eu;
    m->reg.mmc1.prg = 0x0cu;
    m->reg.mmc1.last_write = 0x0123456789abcdefu;
}

static void set_mmc3(struct nesturbator__mapper *m)
{
    m->irq = 1u;
    m->reg.mmc3.select = 0xc5u;
    for (unsigned i = 0u; i < 8u; ++i)
        m->reg.mmc3.r[i] = (uint8_t)(0x11u * (i + 1u) + 3u);
    m->reg.mmc3.mirror = 0xfdu;
    m->reg.mmc3.a001_x = 0x40u;
    m->reg.mmc3.latch = 0x6bu;
    m->reg.mmc3.counter = 0x2eu;
    m->reg.mmc3.reload = 1u;
    m->reg.mmc3.irq_enable = 1u;
    m->reg.mmc3.a12 = 1u;
    m->reg.mmc3.low_cycle = 0xfedcba9876543210u;
}

/* STATE-02: all six boards of the loader provide the mandatory state op. */
static void ops_table(void)
{
    static const uint16_t ids[6] = {0u, 1u, 2u, 3u, 4u, 7u};
    for (size_t i = 0u; i < 6u; ++i) {
        struct nesturbator__mapper_ops ops;
        memset(&ops, 0, sizeof ops);
        CHECK(nesturbator__mapper_ops_for(ids[i], NESTURBATOR_BOARD_DEFAULT, &ops) == 1);
        CHECK(ops.state != NULL);
    }
    {
        struct nesturbator__mapper_ops ops;
        memset(&ops, 0, sizeof ops);
        CHECK(nesturbator__mapper_ops_for(69u, NESTURBATOR_BOARD_FC_GMK, &ops) == 1);
        CHECK(ops.state != NULL);
    }
}

/* NROM adds nothing after irq: the twin is the NROM, so the extra is 0. */
static void board_nrom(void)
{
    board_case(0u, 2u, 1u, 0u, set_nrom, 0u);
}
static void board_uxrom(void)
{
    board_case(2u, 8u, 0u, 0u, set_uxrom, 1u);
}
static void board_cnrom(void)
{
    board_case(3u, 2u, 4u, 0u, set_cnrom, 1u);
}
static void board_axrom(void)
{
    board_case(7u, 8u, 0u, 0u, set_axrom, 1u);
}
static void board_mmc1(void)
{
    board_case(1u, 16u, 0u, 7u, set_mmc1, 14u + 8192u);
}
static void board_mmc3(void)
{
    board_case(4u, 8u, 16u, 0u, set_mmc3, 24u + 8192u);
}

/* Pitfall P1: map.a12 is derived from ppu.bus_addr, not saved. */
static void mmc3_a12_derived(void)
{
    static const uint16_t addrs[2] = {0x1000u, 0x0000u};
    for (size_t i = 0u; i < 2u; ++i) {
        nesturbator *a = st_make_instance();
        nesturbator *b = st_make_instance();
        size_t image = board_build(4u, 8u, 16u, 0u), size;
        uint8_t *state;
        st_load(a, board_image, image);
        a->ppu.bus_addr = addrs[i];
        size = nesturbator_state_size(a);
        state = (uint8_t *)malloc(size);
        CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
        st_load(b, board_image, image);
        b->map.a12 = (uint8_t)(1u - ((addrs[i] >> 12) & 1u));
        CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(b->map.a12, (b->ppu.bus_addr >> 12) & 1u);
        CHECK_EQ_U64(b->map.a12, addrs[i] >> 12);
        free(state);
        nesturbator_destroy(a);
        nesturbator_destroy(b);
    }
}

/* The derived next-start X must be rebuilt from the saved counters and halted bits, not taken
   from the destination's cache, and the sprite-zero hit must follow lane 0 after the load. */
static void sprite_zero_eligibility_restored(void)
{
    size_t image = board_build(0u, 2u, 1u, 0u);
    for (unsigned eligible = 0u; eligible < 2u; eligible++) {
        nesturbator *a = st_make_instance();
        nesturbator *b = st_make_instance();
        st_load(a, board_image, image);
        st_load(b, board_image, image);
        a->ticks = 0u;
        nesturbator__ppu_set_ticks(&a->ppu, 0u);
        a->ppu.scanline = 0u;
        a->ppu.dot = 1u;
        a->ppu.mask = 0x1eu;
        a->ppu.mask_pending = a->ppu.mask; /* no $2001 transition pending */
        a->ppu.status = 0u;
        a->ppu.bg_shift_lo = 0x8000u;
        a->ppu.bg_shift_hi = 0u;
        /* Lane 0 is drawing with its output bit set (it stood for the old slot 7 tag); the
           seven waiting lanes hold X = 0x80 + lane, except lane 3 at 0x20 (the smallest). */
        a->ppu.spr_lo = 0x80u;
        a->ppu.spr_hi = 0u;
        a->ppu.spr_halted = 0x80u;
        a->ppu.spr_cnt = 0u;
        for (unsigned lane = 1u; lane < 8u; lane++)
            a->ppu.spr_cnt |= (uint64_t)(lane == 3u ? 0x20u : 0x80u + lane) << (lane * 8u);
        a->ppu.spr_zero = (uint8_t)eligible;
        b->ppu.spr_next = 0xffu; /* the destination's stale cache */
        size_t size = nesturbator_state_size(a);
        uint8_t *state = (uint8_t *)malloc(size);
        uint8_t *again = (uint8_t *)malloc(size);
        CHECK(state != NULL && again != NULL);
        if (state != NULL && again != NULL) {
            CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
            CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
            CHECK_EQ_U64(nesturbator_save_state(b, again, size), NESTURBATOR_OK);
            CHECK_EQ_U64(memcmp(state, again, size), 0u);
            CHECK_EQ_U64(b->ppu.spr_next, 0x20u);
            nesturbator__ppu_run_until(b, 8u);
            CHECK_EQ_U64(b->ppu.status & 0x40u, eligible != 0u ? 0x40u : 0u);
        }
        free(state);
        free(again);
        nesturbator_destroy(a);
        nesturbator_destroy(b);
    }
}

/* ---- STATE-01 contract (D-01, D-02, D-05, D-06) ---- */

static uint8_t jam_image[16u + 16384u * 2u + 8192u];

static size_t jam_build(void)
{
    static const uint8_t jam_code[] = {0x02u};
    struct ines_spec spec;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 2u;
    spec.chr_8k = 1u;
    spec.prg_code = jam_code;
    spec.prg_code_len = sizeof jam_code;
    spec.reset_vector = 0x8000u;
    return ines_build(jam_image, sizeof jam_image, &spec);
}

/* Runs frames until the status is not OK or n frames passed; returns the last status. */
static nesturbator_status run_frames(nesturbator *inst, uint32_t n)
{
    nesturbator_status st = NESTURBATOR_OK;
    for (uint32_t i = 0u; i < n && st == NESTURBATOR_OK; ++i)
        st = st_frame(inst, st_buttons(i), NULL, NULL, NULL, NULL);
    return st;
}

/* D-01: the size is 0 with no instance or cartridge, constant from load to unload, and reading it
   changes nothing. */
static void size_shape(const uint8_t *rom, size_t rom_size)
{
    nesturbator *e = st_make_instance();
    nesturbator *inst = st_make_instance();
    nesturbator *jam = st_make_instance();
    nesturbator *nrom = st_make_instance();
    nesturbator *mmc1 = st_make_instance();
    size_t s, jam_size;
    struct st_snap snap;
    CHECK_EQ_U64(nesturbator_state_size(NULL), 0u);
    CHECK_EQ_U64(nesturbator_state_size(e), 0u);
    st_load(inst, rom, rom_size);
    st_snapshot(inst, &snap);
    s = nesturbator_state_size(inst);
    CHECK(s > 64u);
    CHECK(st_same(inst, &snap));
    st_snap_free(&snap);
    CHECK_EQ_U64(run_frames(inst, 1000u), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_state_size(inst), s);
    CHECK_EQ_U64(nesturbator_reset(inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_state_size(inst), s);
    CHECK_EQ_U64(run_frames(inst, 3u), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_state_size(inst), s);
    nesturbator_unload_cartridge(inst);
    CHECK_EQ_U64(nesturbator_state_size(inst), 0u);
    /* A reload of the same image gives the same constant. */
    st_load(inst, rom, rom_size);
    CHECK_EQ_U64(nesturbator_state_size(inst), s);

    /* Across a JAM. */
    CHECK(jam_build() != 0u);
    st_load(jam, jam_image, sizeof jam_image);
    jam_size = nesturbator_state_size(jam);
    CHECK(jam_size > 64u);
    CHECK_EQ_U64(run_frames(jam, 3u), NESTURBATOR_STOP_JAM);
    CHECK_EQ_U64(nesturbator_state_size(jam), jam_size);

    /* 8 KiB PRG RAM and CHR RAM add at least 16 KiB over a CHR-ROM NROM image. */
    st_load(nrom, board_image, board_build(0u, 2u, 1u, 0u));
    st_load(mmc1, board_image, board_build(1u, 16u, 0u, 7u));
    CHECK(nesturbator_state_size(mmc1) >= nesturbator_state_size(nrom) + 8192u + 8192u);

    nesturbator_destroy(e);
    nesturbator_destroy(inst);
    nesturbator_destroy(jam);
    nesturbator_destroy(nrom);
    nesturbator_destroy(mmc1);
}

/* D-02: the library never calls the allocator to save a state. */
static void save_never_allocates(const uint8_t *rom, size_t rom_size)
{
    struct st_counting_allocator c = {0u, 0u};
    nesturbator *inst = st_make_instance_counting(&c);
    size_t size;
    uint8_t *buf;
    unsigned allocs, frees;
    st_load(inst, rom, rom_size);
    CHECK_EQ_U64(run_frames(inst, 5u), NESTURBATOR_OK);
    size = nesturbator_state_size(inst);
    buf = (uint8_t *)malloc(size);
    allocs = c.allocs;
    frees = c.frees;
    CHECK(allocs > 0u);
    for (unsigned i = 0u; i < 100u; ++i) {
        CHECK_EQ_U64(nesturbator_save_state(inst, buf, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_state_size(inst), size);
    }
    CHECK_EQ_U64(nesturbator_load_state(inst, buf, size), NESTURBATOR_OK);
    CHECK_EQ_U64(c.allocs, allocs);
    CHECK_EQ_U64(c.frees, frees);
    free(buf);
    nesturbator_destroy(inst);
}

/* D-01: save takes a const instance and leaves every byte of it, and the cartridge RAM, alone. */
static void save_const(const uint8_t *rom, size_t rom_size)
{
    nesturbator *inst = st_make_instance();
    struct st_snap snap;
    size_t size;
    uint8_t *buf;
    st_load(inst, rom, rom_size);
    CHECK_EQ_U64(run_frames(inst, 20u), NESTURBATOR_OK);
    size = nesturbator_state_size(inst);
    buf = (uint8_t *)malloc(size);
    st_snapshot(inst, &snap);
    for (unsigned i = 0u; i < 3u; ++i)
        CHECK_EQ_U64(nesturbator_save_state(inst, buf, size), NESTURBATOR_OK);
    CHECK(st_same(inst, &snap));
    /* An error also leaves it alone. */
    CHECK_EQ_U64(nesturbator_save_state(inst, buf, size - 1u), NESTURBATOR_ERR_BUFFER_TOO_SMALL);
    CHECK(st_same(inst, &snap));
    st_snap_free(&snap);
    free(buf);
    nesturbator_destroy(inst);
}

/* D-05: exactly state_size bytes on OK; nothing on any error. */
static void buffer_rules(const uint8_t *rom, size_t rom_size)
{
    nesturbator *inst = st_make_instance();
    nesturbator *empty = st_make_instance();
    size_t size;
    uint8_t *buf;
    st_load(inst, rom, rom_size);
    CHECK_EQ_U64(run_frames(inst, 10u), NESTURBATOR_OK);
    size = nesturbator_state_size(inst);
    buf = (uint8_t *)malloc(size + 16u);
    memset(buf, 0xcc, size + 16u);
    CHECK_EQ_U64(nesturbator_save_state(inst, buf, size + 16u), NESTURBATOR_OK);
    for (size_t i = size; i < size + 16u; ++i)
        CHECK_EQ_HEX(buf[i], 0xccu);
    CHECK_EQ_HEX(buf[0], 0x89u);
    memset(buf, 0xcc, size + 16u);
    CHECK_EQ_U64(nesturbator_save_state(inst, buf, size - 1u), NESTURBATOR_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ_U64(nesturbator_save_state(empty, buf, size + 16u), NESTURBATOR_ERR_STATE_CARTRIDGE);
    for (size_t i = 0u; i < size + 16u; ++i)
        CHECK_EQ_HEX(buf[i], 0xccu);
    free(buf);
    nesturbator_destroy(inst);
    nesturbator_destroy(empty);
}

/* STATE-01 idempotency: saving twice, or save, load, save, gives the same bytes. */
static void idempotent(const uint8_t *rom, size_t rom_size)
{
    nesturbator *inst = st_make_instance();
    size_t size;
    uint8_t *a, *b, *c;
    st_load(inst, rom, rom_size);
    CHECK_EQ_U64(run_frames(inst, 40u), NESTURBATOR_OK);
    size = nesturbator_state_size(inst);
    a = (uint8_t *)malloc(size);
    b = (uint8_t *)malloc(size);
    c = (uint8_t *)malloc(size);
    CHECK_EQ_U64(nesturbator_save_state(inst, a, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(inst, b, size), NESTURBATOR_OK);
    CHECK(memcmp(a, b, size) == 0);
    CHECK_EQ_U64(run_frames(inst, 7u), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(inst, a, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(inst, c, size), NESTURBATOR_OK);
    CHECK(memcmp(a, c, size) == 0);
    free(a);
    free(b);
    free(c);
    nesturbator_destroy(inst);
}

/* STATE-01 concurrency: the state code has no shared writable data, so a second instance running
   frames between the calls of the first changes nothing in the first one's state. */
static void two_instances(const uint8_t *rom, size_t rom_size)
{
    nesturbator *a = st_make_instance();
    nesturbator *b = st_make_instance();
    size_t size;
    uint8_t *alone, *mixed, *b_state;
    st_load(a, rom, rom_size);
    st_load(b, rom, rom_size);
    CHECK_EQ_U64(run_frames(a, 30u), NESTURBATOR_OK);
    size = nesturbator_state_size(a);
    alone = (uint8_t *)malloc(size);
    mixed = (uint8_t *)malloc(size);
    b_state = (uint8_t *)malloc(size);
    CHECK_EQ_U64(nesturbator_save_state(a, alone, size), NESTURBATOR_OK);
    CHECK_EQ_U64(run_frames(b, 17u), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(b, b_state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(b, alone, size), NESTURBATOR_OK);
    CHECK_EQ_U64(run_frames(b, 5u), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(a, mixed, size), NESTURBATOR_OK);
    CHECK(memcmp(alone, mixed, size) == 0);
    /* B, loaded from A's state, is in A's state plus 5 frames, not in its own earlier one. */
    CHECK(memcmp(b_state, alone, size) != 0);
    free(alone);
    free(mixed);
    free(b_state);
    nesturbator_destroy(a);
    nesturbator_destroy(b);
}

/* D-06: a jammed instance saves, and the latch travels in both directions. The image waits in a
   loop while CPU RAM $10 is zero and runs a JAM opcode when it is not, so a test chooses the frame
   that jams: LDA $10; BEQ $8000; JAM. */
static size_t gated_jam_build(void)
{
    static const uint8_t code[] = {0xa5u, 0x10u, 0xf0u, 0xfcu, 0x02u};
    struct ines_spec spec;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 2u;
    spec.chr_8k = 1u;
    spec.prg_code = code;
    spec.prg_code_len = sizeof code;
    spec.reset_vector = 0x8000u;
    return ines_build(jam_image, sizeof jam_image, &spec);
}

static void jam_both_ways(void)
{
    nesturbator *jammed = st_make_instance();
    nesturbator *fresh = st_make_instance();
    nesturbator *twin = st_make_instance();
    size_t size, image = gated_jam_build();
    uint8_t *jam_state, *clean_state, *again;
    CHECK(image != 0u);
    st_load(jammed, jam_image, image);
    st_load(fresh, jam_image, image);
    st_load(twin, jam_image, image);
    size = nesturbator_state_size(jammed);
    jam_state = (uint8_t *)malloc(size);
    clean_state = (uint8_t *)malloc(size);
    again = (uint8_t *)malloc(size);
    CHECK_EQ_U64(run_frames(jammed, 3u), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(jammed, clean_state, size), NESTURBATOR_OK);
    jammed->bus.ram[0x10] = 1u;
    CHECK_EQ_U64(run_frames(jammed, 3u), NESTURBATOR_STOP_JAM);
    /* Saving a jammed instance is OK and never STOP_JAM. */
    CHECK_EQ_U64(nesturbator_save_state(jammed, jam_state, size), NESTURBATOR_OK);
    /* The jammed state is frame-invariant: further STOP_JAM frames leave every saved byte as it
       was, so a host that tracks the jammed state by its CRC sees one identity (phase 19). */
    CHECK_EQ_U64(run_frames(jammed, 3u), NESTURBATOR_STOP_JAM);
    CHECK_EQ_U64(nesturbator_save_state(jammed, again, size), NESTURBATOR_OK);
    CHECK(memcmp(again, jam_state, size) == 0);
    /* Loading the jammed state: OK, then the next frame returns STOP_JAM. */
    CHECK_EQ_U64(nesturbator_load_state(fresh, jam_state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(st_frame(fresh, 0u, NULL, NULL, NULL, NULL), NESTURBATOR_STOP_JAM);
    /* Loading it into an instance that is not jammed, then saving, gives the same bytes. */
    CHECK_EQ_U64(nesturbator_load_state(twin, jam_state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(twin, again, size), NESTURBATOR_OK);
    CHECK(memcmp(again, jam_state, size) == 0);
    /* A jammed instance loading the clean state is running again. */
    CHECK_EQ_U64(nesturbator_load_state(jammed, clean_state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(st_frame(jammed, 0u, NULL, NULL, NULL, NULL), NESTURBATOR_OK);
    /* The sprite-0 hit is set while pixels are composed, so a frame without a video buffer must
       be refused rather than run: otherwise emulation would depend on output (phase 19). */
    {
        static int16_t audio[1024];
        nesturbator_frame io;
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = NULL;
        io.video_pitch = 256u;
        io.audio = audio;
        io.audio_capacity = 1024u;
        CHECK_EQ_U64(nesturbator_save_state(jammed, again, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_run_frame(jammed, &io), NESTURBATOR_ERR_ARGUMENT);
        CHECK_EQ_U64(nesturbator_save_state(jammed, jam_state, size), NESTURBATOR_OK);
        CHECK(memcmp(again, jam_state, size) == 0);
    }
    free(jam_state);
    free(clean_state);
    free(again);
    nesturbator_destroy(jammed);
    nesturbator_destroy(fresh);
    nesturbator_destroy(twin);
}

/* Reset: a state saved right after nesturbator_reset loads and the next frames match. */
static void after_reset(const uint8_t *rom, size_t rom_size)
{
    nesturbator *a = st_make_instance();
    nesturbator *b = st_make_instance();
    size_t size;
    uint8_t *state;
    st_load(a, rom, rom_size);
    st_load(b, rom, rom_size);
    CHECK_EQ_U64(run_frames(a, 10u), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_reset(a), NESTURBATOR_OK);
    size = nesturbator_state_size(a);
    state = (uint8_t *)malloc(size);
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    for (uint32_t i = 0u; i < 5u; ++i) {
        uint32_t va = 0u, aa = 0u, vb = 0u, ab = 0u;
        uint64_t ta = 0u, fa = 0u, tb = 0u, fb = 0u;
        CHECK_EQ_U64(st_frame(a, st_buttons(i), &va, &aa, &ta, &fa), NESTURBATOR_OK);
        CHECK_EQ_U64(st_frame(b, st_buttons(i), &vb, &ab, &tb, &fb), NESTURBATOR_OK);
        CHECK_EQ_HEX(va, vb);
        CHECK_EQ_HEX(aa, ab);
        CHECK_EQ_U64(ta, tb);
        CHECK_EQ_U64(fa, fb);
    }
    free(state);
    nesturbator_destroy(a);
    nesturbator_destroy(b);
}

/* DMC one-shot abort countdown: the new serialized byte is bounded, every
   reachable value round-trips, a restored instance continues identically, and
   invalid or older formats are refused without mutating the destination. The
   field's body offset is found by diffing two saves (skipping the CRC-32),
   so the layout is checked rather than hardcoded. [HWC.01 rev 23450, Bugs;
   HWC.19] */
static void dmc_abort_round_trip(const uint8_t *rom, size_t rom_size)
{
    nesturbator *a = st_make_instance();
    nesturbator *b = st_make_instance();
    struct nesturbator *nes_a = (struct nesturbator *)a;
    size_t size, field = 0u;
    unsigned changed = 0u;
    uint8_t *state, *zero, *final_a, *final_b;

    st_load(a, rom, rom_size);
    st_load(b, rom, rom_size);
    /* Realistic neighbours: a stopped, looping one-byte sample with a full
       buffer is the state a one-shot abort is scheduled from. */
    nes_a->apu.dmc.reg[0] = 0x4fu; /* loop, second-fastest rate */
    nes_a->apu.dmc.reg[2] = 1u;
    nes_a->apu.dmc.reg[3] = 0u;
    nes_a->apu.dmc.address = 0xc040u;
    nes_a->apu.dmc.remaining = 1u;
    nes_a->apu.dmc.bits = 0u;
    nes_a->apu.dmc.buffer_empty = 0u;
    nes_a->apu.dmc.abort_delay = 0u;
    size = nesturbator_state_size(a);
    state = (uint8_t *)malloc(size);
    zero = (uint8_t *)malloc(size);
    final_a = (uint8_t *)malloc(size);
    final_b = (uint8_t *)malloc(size);
    CHECK(state != NULL && zero != NULL && final_a != NULL && final_b != NULL);
    if (state == NULL || zero == NULL || final_a == NULL || final_b == NULL) {
        free(state);
        free(zero);
        free(final_a);
        free(final_b);
        nesturbator_destroy(a);
        nesturbator_destroy(b);
        return;
    }
    CHECK_EQ_U64(nesturbator_save_state(a, zero, size), NESTURBATOR_OK);
    nes_a->apu.dmc.abort_delay = 3u;
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
    for (size_t i = 0u; i < size; ++i) {
        if (i >= 28u && i < 32u)
            continue; /* the CRC-32 follows the body byte */
        if (state[i] != zero[i]) {
            changed++;
            field = i;
        }
    }
    CHECK_EQ_U64(changed, 1u);

    /* Every reachable countdown value round-trips into the destination. */
    for (uint8_t v = 0u; v <= 3u; ++v) {
        nes_a->apu.dmc.abort_delay = v;
        CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(((struct nesturbator *)b)->apu.dmc.abort_delay, v);
    }

    /* A restored countdown continues exactly as the original machine does. */
    nes_a->apu.dmc.abort_delay = 3u;
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(((struct nesturbator *)b)->apu.dmc.abort_delay, 3u);
    for (uint32_t n = 0u; n < 2u; ++n) {
        uint32_t va = 0u, aa = 0u, vb = 0u, ab = 0u;
        uint64_t ta = 0u, fa = 0u, tb = 0u, fb = 0u;
        CHECK_EQ_U64(st_frame(a, st_buttons(n), &va, &aa, &ta, &fa), NESTURBATOR_OK);
        CHECK_EQ_U64(st_frame(b, st_buttons(n), &vb, &ab, &tb, &fb), NESTURBATOR_OK);
        CHECK_EQ_HEX(va, vb);
        CHECK_EQ_HEX(aa, ab);
        CHECK_EQ_U64(ta, tb);
        CHECK_EQ_U64(fa, fb);
    }
    CHECK_EQ_U64(nesturbator_save_state(a, final_a, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(b, final_b, size), NESTURBATOR_OK);
    CHECK(memcmp(final_a, final_b, size) == 0);

    /* An out-of-range countdown is refused with the instance unchanged. */
    memcpy(state, final_a, size);
    state[field] = 4u;
    st_recrc(state, size);
    st_refused(b, state, size, NESTURBATOR_ERR_STATE_INVALID);

    /* The previous format (4) is refused without conversion. */
    memcpy(state, final_a, size);
    state[8] = 4u;
    state[9] = 0u;
    st_refused(b, state, size, NESTURBATOR_ERR_STATE_FORMAT);

    free(state);
    free(zero);
    free(final_a);
    free(final_b);
    nesturbator_destroy(a);
    nesturbator_destroy(b);
}

/* A reachable one-shot abort survives save/load: the restored machine performs
   the same halted read, and dropping the countdown changes the continuation.
   The countdown is scheduled by a real $4015 disable, not injected. [HWC.01
   rev 23450, Bugs; HWC.19] */
static void dmc_abort_reachable_continuation(const uint8_t *rom, size_t rom_size)
{
    nesturbator *a = st_make_instance();
    nesturbator *b = st_make_instance();
    nesturbator *c = st_make_instance();
    struct nesturbator *na = (struct nesturbator *)a;
    struct nesturbator *nb = (struct nesturbator *)b;
    struct nesturbator *nc = (struct nesturbator *)c;
    size_t size;
    uint8_t *state, *final_a, *final_b;
    int diverged = 0;

    st_load(a, rom, rom_size);
    st_load(b, rom, rom_size);
    st_load(c, rom, rom_size);
    /* A stopped looping sample with a full buffer, two clocks before the
       output boundary that would arm the reload. */
    na->apu.dmc.reg[0] = 0x4eu;
    na->apu.dmc.reg[2] = 1u;
    na->apu.dmc.reg[3] = 0u;
    na->apu.dmc.address = 0xc040u;
    na->apu.dmc.remaining = 1u;
    na->apu.dmc.bits = 0u;
    na->apu.dmc.buffer_empty = 0u;
    na->apu.dmc.dma_pending = 0u;
    na->apu.dmc.enable_delay = 0u;
    na->apu.dmc.abort_delay = 0u;
    na->apu.dmc.counter = 1u;
    na->apu.dmc.timer = 100u;
    na->apu.pulse_clock_phase = 0u;
    nesturbator__apu_write(na, 0x4015u, 0u);
    CHECK_EQ_U64(na->apu.dmc.abort_delay, 2u);

    size = nesturbator_state_size(a);
    state = (uint8_t *)malloc(size);
    final_a = (uint8_t *)malloc(size);
    final_b = (uint8_t *)malloc(size);
    CHECK(state != NULL && final_a != NULL && final_b != NULL);
    if (state == NULL || final_a == NULL || final_b == NULL) {
        free(state);
        free(final_a);
        free(final_b);
        nesturbator_destroy(a);
        nesturbator_destroy(b);
        nesturbator_destroy(c);
        return;
    }
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(c, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nb->apu.dmc.abort_delay, 2u);
    /* The restored machine halts on the same read with the same value. */
    for (unsigned r = 0u; r < 4u; ++r) {
        uint64_t ta = na->ticks, tb = nb->ticks;
        uint8_t va = nesturbator__bus_read(na, 0x8000u);
        uint8_t vb = nesturbator__bus_read(nb, 0x8000u);
        CHECK_EQ_U64(na->ticks - ta, nb->ticks - tb);
        CHECK_EQ_HEX(va, vb);
    }
    CHECK_EQ_U64(na->apu.dmc.abort_delay, nb->apu.dmc.abort_delay);
    CHECK_EQ_U64(nesturbator_save_state(a, final_a, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(b, final_b, size), NESTURBATOR_OK);
    CHECK(memcmp(final_a, final_b, size) == 0);

    /* Dropping the serialized countdown changes the continuation: the same
       reads lose the one halted cycle. Reload the untouched state first. */
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(c, state, size), NESTURBATOR_OK);
    nc->apu.dmc.abort_delay = 0u;
    for (unsigned r = 0u; r < 4u; ++r) {
        uint64_t tb = nb->ticks, tc = nc->ticks;
        (void)nesturbator__bus_read(b, 0x8000u);
        (void)nesturbator__bus_read(c, 0x8000u);
        if (nb->ticks - tb != nc->ticks - tc)
            diverged = 1;
    }
    CHECK_EQ_U64(diverged, 1u);

    free(state);
    free(final_a);
    free(final_b);
    nesturbator_destroy(a);
    nesturbator_destroy(b);
    nesturbator_destroy(c);
}

/* A save can land inside a DMC eight-bit cycle. The latched silence meaning
   decides whether the remaining bits step the DAC, so a restored mid-byte
   state continues identically and dropping the field diverges. The cutpoint
   is reached through real bus reads, not an injected timer or CPU history. */
static void dmc_silence_reachable_continuation(const uint8_t *rom, size_t rom_size)
{
    nesturbator *a = st_make_instance();
    nesturbator *b = st_make_instance();
    nesturbator *c = st_make_instance();
    struct nesturbator *na = (struct nesturbator *)a;
    struct nesturbator *nb = (struct nesturbator *)b;
    struct nesturbator *nc = (struct nesturbator *)c;
    size_t size;
    uint8_t *state, *final_a, *final_b;
    int diverged = 0;

    st_load(a, rom, rom_size);
    st_load(b, rom, rom_size);
    st_load(c, rom, rom_size);
    /* A reachable mid-sample state: the last byte is buffered (remaining is
       zero) and the output unit is about to start an audible eight-bit cycle. */
    na->apu.dmc.reg[0] = 0x0fu; /* no loop, no IRQ */
    na->apu.dmc.reg[2] = 1u;
    na->apu.dmc.reg[3] = 0u;
    na->apu.dmc.address = 0xc040u;
    na->apu.dmc.remaining = 0u;
    na->apu.dmc.buffer_empty = 0u;
    na->apu.dmc.sample_buffer = 0xffu;
    na->apu.dmc.shift = 0u;
    na->apu.dmc.bits = 0u;
    na->apu.dmc.silence = 0u;
    na->apu.dmc.dma_pending = 0u;
    na->apu.dmc.enable_delay = 0u;
    na->apu.dmc.counter = 0u;
    na->apu.dmc.timer = 1u;
    na->apu.pulse_clock_phase = 1u;
    na->bus.apu_get_put_phase = 1u;
    for (unsigned i = 0u; i < 5u; ++i)
        (void)nesturbator__bus_read(na, 0x8000u);
    CHECK_EQ_U64(na->apu.dmc.bits, 5u);
    CHECK_EQ_U64(na->apu.dmc.silence, 0u);
    CHECK_EQ_U64(na->apu.dmc.buffer_empty, 1u);

    size = nesturbator_state_size(a);
    state = (uint8_t *)malloc(size);
    final_a = (uint8_t *)malloc(size);
    final_b = (uint8_t *)malloc(size);
    CHECK(state != NULL && final_a != NULL && final_b != NULL);
    if (state == NULL || final_a == NULL || final_b == NULL) {
        free(state);
        free(final_a);
        free(final_b);
        nesturbator_destroy(a);
        nesturbator_destroy(b);
        nesturbator_destroy(c);
        return;
    }
    CHECK_EQ_U64(nesturbator_save_state(a, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(b, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(c, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nb->apu.dmc.bits, 5u);
    CHECK_EQ_U64(nb->apu.dmc.silence, 0u);

    /* The restored machine clocks the same remaining bits. */
    for (unsigned r = 0u; r < 10u; ++r) {
        uint64_t ta = na->ticks, tb = nb->ticks;
        uint8_t va = nesturbator__bus_read(na, 0x8000u);
        uint8_t vb = nesturbator__bus_read(nb, 0x8000u);
        CHECK_EQ_U64(na->ticks - ta, nb->ticks - tb);
        CHECK_EQ_HEX(va, vb);
    }
    CHECK_EQ_U64(na->apu.dmc.output, nb->apu.dmc.output);
    CHECK_EQ_U64(nesturbator_save_state(a, final_a, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(b, final_b, size), NESTURBATOR_OK);
    CHECK(memcmp(final_a, final_b, size) == 0);

    /* Dropping the latched silence meaning changes the continuation: the
       remaining bits no longer step the DAC. */
    nc->apu.dmc.silence = 1u;
    for (unsigned r = 0u; r < 10u; ++r) {
        (void)nesturbator__bus_read(b, 0x8000u);
        (void)nesturbator__bus_read(c, 0x8000u);
        if (nb->apu.dmc.output != nc->apu.dmc.output)
            diverged = 1;
    }
    CHECK_EQ_U64(diverged, 1u);

    free(state);
    free(final_a);
    free(final_b);
    nesturbator_destroy(a);
    nesturbator_destroy(b);
    nesturbator_destroy(c);
}

#define FCGMK_STATE_IMAGE_SIZE (16u + 262144u + 131072u)
#define FCGMK_STATE_TRACE_CAP 8192u

static uint8_t fcgmk_state_image[FCGMK_STATE_IMAGE_SIZE];

struct fcgmk_state_trace {
    uint64_t cycle[FCGMK_STATE_TRACE_CAP];
    int32_t level[FCGMK_STATE_TRACE_CAP];
    uint32_t count;
    uint8_t overflow;
};

struct fcgmk_state_frame {
    uint16_t video[256u * 240u];
    int16_t audio[1024u];
    uint32_t audio_count;
    uint64_t ticks;
    uint64_t frame_number;
};

static void fcgmk_state_observe_transition(void *context, uint64_t cycle, int32_t level)
{
    struct fcgmk_state_trace *trace = context;
    if (trace->count >= FCGMK_STATE_TRACE_CAP) {
        trace->overflow = 1u;
        return;
    }
    trace->cycle[trace->count] = cycle;
    trace->level[trace->count] = level;
    trace->count++;
}

static void fcgmk_state_build_image(void)
{
    memset(fcgmk_state_image, 0, sizeof fcgmk_state_image);
    memcpy(fcgmk_state_image, "NES\032", 4u);
    fcgmk_state_image[4] = 0x10u;
    fcgmk_state_image[5] = 0x10u;
    fcgmk_state_image[6] = 0x50u;
    fcgmk_state_image[7] = 0x40u;
    for (uint32_t bank = 0u; bank < 32u; ++bank) {
        for (uint32_t offset = 0u; offset < 8192u; ++offset)
            fcgmk_state_image[16u + bank * 8192u + offset] = (uint8_t)((bank << 3) | (offset & 7u));
    }
    for (uint32_t bank = 0u; bank < 128u; ++bank) {
        for (uint32_t offset = 0u; offset < 1024u; ++offset)
            fcgmk_state_image[16u + 262144u + bank * 1024u + offset] =
                (uint8_t)((bank << 1) | (offset & 1u));
    }

    size_t fixed_bank = 16u + 31u * 8192u;
    static const uint8_t loop[] = {0x4cu, 0x00u, 0xe0u}; /* JMP $E000 */
    static const uint8_t irq_handler[] = {
        0x78u,               /* SEI */
        0xa9u, 0x0du,        /* LDA #$0D */
        0x8du, 0x00u, 0x80u, /* STA $8000: select IRQ control */
        0xa9u, 0x00u,        /* LDA #$00 */
        0x8du, 0x00u, 0xa0u, /* STA $A000: acknowledge and disable */
        0x40u,               /* RTI */
    };
    memcpy(fcgmk_state_image + fixed_bank, loop, sizeof loop);
    memcpy(fcgmk_state_image + fixed_bank + 0x100u, irq_handler, sizeof irq_handler);
    fcgmk_state_image[fixed_bank + 0x1ffau] = 0x00u;
    fcgmk_state_image[fixed_bank + 0x1ffbu] = 0xe0u;
    fcgmk_state_image[fixed_bank + 0x1ffcu] = 0x00u;
    fcgmk_state_image[fixed_bank + 0x1ffdu] = 0xe0u;
    fcgmk_state_image[fixed_bank + 0x1ffeu] = 0x00u;
    fcgmk_state_image[fixed_bank + 0x1fffu] = 0xe1u;
}

static struct nesturbator *fcgmk_state_make_instance(void)
{
    nesturbator *inst = st_make_instance();
    CHECK_EQ_U64(nesturbator_load_cartridge_board(inst, fcgmk_state_image, sizeof fcgmk_state_image,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_OK);
    return (struct nesturbator *)inst;
}

static void fcgmk_state_psg_write(struct nesturbator *nes, uint8_t reg, uint8_t value)
{
    nesturbator__bus_write(nes, 0xc000u, reg);
    nesturbator__bus_write(nes, 0xe000u, value);
}

static void fcgmk_state_render_frame(struct nesturbator *nes, uint16_t buttons,
                                     struct fcgmk_state_frame *out)
{
    nesturbator_input in;
    nesturbator_frame io;
    memset(&in, 0, sizeof in);
    in.size = (uint32_t)sizeof in;
    in.buttons[0] = (uint8_t)buttons;
    in.buttons[1] = (uint8_t)(buttons >> 8);
    CHECK_EQ_U64(nesturbator_set_input((nesturbator *)nes, &in), NESTURBATOR_OK);
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = out->video;
    io.video_pitch = 256u;
    io.audio = out->audio;
    io.audio_capacity = sizeof out->audio / sizeof out->audio[0];
    CHECK_EQ_U64(nesturbator_run_frame((nesturbator *)nes, &io), NESTURBATOR_OK);
    out->audio_count = io.audio_count;
    out->ticks = io.ticks;
    out->frame_number = io.frame_number;
}

static void fcgmk_state_stage_masked_irq(struct nesturbator *nes)
{
    /* Load a short down-count with output disabled, then arm it. The three
       ordinary reads clock 2 -> 1 -> 0 -> $FFFF and assert the mapper IRQ. */
    nesturbator__bus_write(nes, 0x8000u, 0x0eu);
    nesturbator__bus_write(nes, 0xa000u, 2u);
    nesturbator__bus_write(nes, 0x8000u, 0x0fu);
    nesturbator__bus_write(nes, 0xa000u, 0u);
    nesturbator__bus_write(nes, 0x8000u, 0x0du);
    nesturbator__bus_write(nes, 0xa000u, 0x81u);
    (void)nesturbator__bus_read(nes, 0x8000u);
    (void)nesturbator__bus_read(nes, 0x8000u);
    (void)nesturbator__bus_read(nes, 0x8000u);
}

static void fcgmk_state_unmask_enter_and_ack(struct nesturbator *nes)
{
    nes->cpu.p &= (uint8_t)~0x04u;
    nesturbator__cpu_step(nes); /* The loop instruction accepts the captured IRQ. */
    CHECK_EQ_U64(nes->cpu.irq_accepted, 1u);
    nesturbator__cpu_step(nes); /* Seven production bus actions enter the IRQ vector. */
    CHECK_EQ_HEX(nes->cpu.pc, 0xe100u);
    CHECK_EQ_U64(nes->mapper.irq, 1u);
    CHECK_EQ_U64(nes->cpu.entry_origin, NESTURBATOR_ENTRY_NONE);

    /* The handler's SEI, command select, and data write acknowledge the line. */
    for (unsigned instruction = 0u; instruction < 5u; ++instruction)
        nesturbator__cpu_step(nes);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_U64(nes->apu.frame_irq, 0u);
    CHECK_EQ_U64(nes->apu.dmc.irq, 0u);
    CHECK_EQ_U64(nes->cpu.irq_line, 0u);
    nesturbator__cpu_step(nes); /* RTI restores the interrupted loop and I flag. */
    CHECK_EQ_HEX(nes->cpu.pc, 0xe000u);
    CHECK_EQ_U64(nes->cpu.p & 0x04u, 0u);
}

/* Phase 51: public state fork with live PSG dividers and filters, a mapper IRQ
   hidden by I, byte-exact canonical resave, and identical IRQ/audio/video
   continuation through the mapper's acknowledgement handler. */
static void fcgmk_state_public_fork(void)
{
    static struct fcgmk_state_frame warm_frame, output_a, output_b;
    struct nesturbator *a;
    struct nesturbator *b;
    struct fcgmk_state_trace trace_a, trace_b;
    size_t size;
    uint8_t *state;
    uint8_t *resaved;
    fcgmk_state_build_image();
    a = fcgmk_state_make_instance();
    b = fcgmk_state_make_instance();

    /* Exercise period dividers, noise, and a rising envelope through normal
       select/data bus writes before creating nonzero synth filter history.
       Inhibit the unrelated frame-counter IRQ through its real register path. */
    nesturbator__bus_write(a, 0x4017u, 0x40u);
    fcgmk_state_psg_write(a, 0u, 45u);
    fcgmk_state_psg_write(a, 1u, 0u);
    fcgmk_state_psg_write(a, 2u, 77u);
    fcgmk_state_psg_write(a, 3u, 0u);
    fcgmk_state_psg_write(a, 4u, 119u);
    fcgmk_state_psg_write(a, 5u, 0u);
    fcgmk_state_psg_write(a, 6u, 5u);
    fcgmk_state_psg_write(a, 7u, 0u);
    fcgmk_state_psg_write(a, 8u, 12u);
    fcgmk_state_psg_write(a, 9u, 8u);
    fcgmk_state_psg_write(a, 10u, 0x10u);
    fcgmk_state_psg_write(a, 11u, 3u);
    fcgmk_state_psg_write(a, 12u, 0u);
    fcgmk_state_psg_write(a, 13u, 0x0eu);
    fcgmk_state_render_frame(a, st_buttons(1u), &warm_frame);
    fcgmk_state_render_frame(a, st_buttons(2u), &warm_frame);

    struct nesturbator__psg_5b *psg = &a->mapper.reg.fc_gmk.psg;
    for (unsigned guard = 0u;
         guard < 128u && (psg->tone_count[0] == 0u || psg->noise_count == 0u ||
                          psg->envelope_subcycle == 0u || psg->envelope_level == 0u);
         ++guard)
        (void)nesturbator__bus_read(a, 0x8000u);
    CHECK(psg->tone_count[0] != 0u);
    CHECK(psg->noise_count != 0u);
    CHECK(psg->envelope_subcycle != 0u);
    CHECK(psg->envelope_level != 0u);
    CHECK(a->synth.hp_output_q30[0] != 0);
    CHECK(a->synth.lp_output_q30 != 0);

    fcgmk_state_stage_masked_irq(a);
    CHECK_EQ_U64(a->cpu.p & 0x04u, 0x04u);
    CHECK_EQ_U64(a->mapper.irq, 1u);
    CHECK_EQ_U64(a->cpu.irq_line, 1u);
    CHECK_EQ_U64(a->cpu.irq_captured, 1u);
    CHECK_EQ_U64(a->cpu.irq_accepted, 0u);
    CHECK_EQ_U64(a->apu.frame_irq, 0u);
    CHECK_EQ_U64(a->apu.dmc.irq, 0u);

    size = nesturbator_state_size((nesturbator *)a);
    CHECK(size > 64u);
    state = (uint8_t *)malloc(size);
    resaved = (uint8_t *)malloc(size);
    CHECK(state != NULL && resaved != NULL);
    if (state != NULL && resaved != NULL) {
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)a, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_state_size((nesturbator *)b), size);
        CHECK_EQ_U64(nesturbator_load_state((nesturbator *)b, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)b, resaved, size), NESTURBATOR_OK);
        CHECK(memcmp(state, resaved, size) == 0);

        memset(&trace_a, 0, sizeof trace_a);
        memset(&trace_b, 0, sizeof trace_b);
        nesturbator__apu_set_transition_sink(a, fcgmk_state_observe_transition, &trace_a);
        nesturbator__apu_set_transition_sink(b, fcgmk_state_observe_transition, &trace_b);
        fcgmk_state_unmask_enter_and_ack(a);
        fcgmk_state_unmask_enter_and_ack(b);
        for (uint32_t frame = 0u; frame < 2u; ++frame) {
            fcgmk_state_render_frame(a, st_buttons(3u + frame), &output_a);
            fcgmk_state_render_frame(b, st_buttons(3u + frame), &output_b);
            CHECK_EQ_U64(output_a.audio_count, output_b.audio_count);
            CHECK_EQ_U64(output_a.ticks, output_b.ticks);
            CHECK_EQ_U64(output_a.frame_number, output_b.frame_number);
            CHECK(memcmp(output_a.video, output_b.video, sizeof output_a.video) == 0);
            CHECK(memcmp(output_a.audio, output_b.audio,
                         output_a.audio_count * sizeof output_a.audio[0]) == 0);
            CHECK_EQ_U64(a->ticks, b->ticks);
            CHECK_EQ_U64(a->cpu_cycle, b->cpu_cycle);
        }
        CHECK_EQ_U64(trace_a.overflow, 0u);
        CHECK_EQ_U64(trace_b.overflow, 0u);
        CHECK_EQ_U64(trace_a.count, trace_b.count);
        CHECK(memcmp(trace_a.cycle, trace_b.cycle, trace_a.count * sizeof trace_a.cycle[0]) == 0);
        CHECK(memcmp(trace_a.level, trace_b.level, trace_a.count * sizeof trace_a.level[0]) == 0);
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)a, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state((nesturbator *)b, resaved, size), NESTURBATOR_OK);
        CHECK(memcmp(state, resaved, size) == 0);
    }
    free(state);
    free(resaved);
    nesturbator_destroy((nesturbator *)a);
    nesturbator_destroy((nesturbator *)b);
}

int main(int argc, char **argv)
{
    uint8_t *rom = NULL;
    size_t rom_size = 0u;
    if (argc < 2 || !st_read_file(argv[1], &rom, &rom_size)) {
        fprintf(stderr, "usage: core.state dabg.nes\n");
        return 2;
    }
    tracer_round_trip(rom, rom_size);
    crc_vector();
    {
        struct fixture fx;
        fixture_make(&fx, rom, rom_size);
        header_layout(&fx);
        save_order(&fx);
        load_order(&fx, rom, rom_size);
        empty_instance(&fx);
        position_restored(&fx, rom, rom_size);
        fixture_free(&fx);
    }
    ops_table();
    board_nrom();
    board_uxrom();
    board_cnrom();
    board_axrom();
    board_mmc1();
    board_mmc3();
    mmc3_a12_derived();
    sprite_zero_eligibility_restored();
    size_shape(rom, rom_size);
    save_never_allocates(rom, rom_size);
    save_const(rom, rom_size);
    buffer_rules(rom, rom_size);
    idempotent(rom, rom_size);
    two_instances(rom, rom_size);
    jam_both_ways();
    after_reset(rom, rom_size);
    dmc_abort_round_trip(rom, rom_size);
    dmc_abort_reachable_continuation(rom, rom_size);
    dmc_silence_reachable_continuation(rom, rom_size);
    fcgmk_state_public_fork();
    free(rom);
    CHECK_DONE();
}
