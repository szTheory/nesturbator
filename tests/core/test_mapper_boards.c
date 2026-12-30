/* Board behaviour tests, one group per mapper. Expected values are derived by
   hand from the NESdev page for the board. Every image is authored here through
   tests/latch_fixture.h; no third-party bytes are embedded. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "../fc_gmk_fixture.h"
#include "../latch_fixture.h"
#include "../state_test.h"

/* Room for the largest PRG a test here declares with CHR RAM: sixteen 16 KiB
   banks. Images with CHR ROM use LATCH_FIXTURE_CAP. */
#define BOARDS_CAP (16u + 16u * INES_PRG_BANK)

/* NULL after a failed check when the image does not load. */
static struct nesturbator *load(const uint8_t *image, size_t size)
{
    const nesturbator_config config = {.size = (uint32_t)sizeof config,
                                       .abi = NESTURBATOR_ABI_VERSION};
    nesturbator *nes = NULL;
    CHECK_EQ_U64(nesturbator_create(&config, &nes), NESTURBATOR_OK);
    const nesturbator_status status = nesturbator_load_cartridge(nes, image, size);
    CHECK_EQ_U64(status, NESTURBATOR_OK);
    if (status != NESTURBATOR_OK) {
        nesturbator_destroy(nes);
        return NULL;
    }
    return nes;
}

static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];

static void run_frame(struct nesturbator *nes)
{
    static int16_t audio[2048];
    nesturbator_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = video;
    io.video_pitch = NESTURBATOR_WIDTH;
    io.audio = audio;
    io.audio_capacity = 2048u;
    CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
}

/* The same bytes declared as another mapper below 256. */
static void declare_mapper(uint8_t *image, uint16_t mapper)
{
    image[6] = (uint8_t)((image[6] & 0x0fu) | ((mapper & 0x0fu) << 4));
    image[7] = (uint8_t)((image[7] & 0x0fu) | (mapper & 0xf0u));
}

/* ---- Mapper 71, Camerica (NESdev Wiki "INES Mapper 071") ---- */

/* The program reads the $8100 and $C100 page markers into RAM $10 onward around
   each bank write, then stores $A5 at $1F. A marker is the 1 KiB page number, so
   16 KiB bank b reads as b * 16 at $8100. */
static const uint8_t m71_banks_boot[] = {
    0x78u,                                                                /* SEI */
    0xadu, 0x00u, 0x81u, 0x85u, 0x10u,                                    /* $10 = power-on $8100 */
    0xadu, 0x00u, 0xc1u, 0x85u, 0x11u,                                    /* $11 = power-on $C100 */
    0xa9u, 0x03u, 0x8du, 0x00u, 0xc0u,                                    /* bank 3 at $C000 */
    0xadu, 0x00u, 0x81u, 0x85u, 0x12u, 0xadu, 0x00u, 0xc1u, 0x85u, 0x13u, /* $12, $13 */
    0xa9u, 0x05u, 0x8du, 0x00u, 0x80u, /* $8000: not a bank write */
    0xadu, 0x00u, 0x81u, 0x85u, 0x14u, /* $14 */
    0xa9u, 0x05u, 0x8du, 0xffu, 0xffu, /* bank 5 at $FFFF */
    0xadu, 0x00u, 0x81u, 0x85u, 0x15u, /* $15 */
    0xa9u, 0x0bu, 0x8du, 0x00u, 0xc0u, /* bank $0B */
    0xadu, 0x00u, 0x81u, 0x85u, 0x16u, /* $16 */
    0xa9u, 0xf6u, 0x8du, 0x00u, 0xd0u, /* $F6: low bits are 6 */
    0xadu, 0x00u, 0x81u, 0x85u, 0x17u, /* $17 */
    0xa9u, 0xa5u, 0x85u, 0x1fu,        /* done */
    0x4cu, 0x00u, 0x00u,               /* JMP loop (patched) */
};

static size_t m71_banks_image(uint8_t *image, size_t cap, uint16_t mapper, uint8_t prg_16k)
{
    const struct latch_fixture_spec spec = {
        .mapper = mapper,
        .prg_16k = prg_16k,
        .boot_addr = 0xe000u,
        .boot = m71_banks_boot,
        .boot_len = sizeof m71_banks_boot,
    };
    const size_t size = latch_fixture_build_spec(image, cap, &spec);
    if (size != 0u) {
        const size_t prg_size = (size_t)prg_16k * INES_PRG_BANK;
        const size_t at = 16u + (prg_size - 8192u) + sizeof m71_banks_boot;
        const uint16_t loop = (uint16_t)(0xe000u + sizeof m71_banks_boot - 3u);
        image[at - 2u] = (uint8_t)(loop & 0xffu);
        image[at - 1u] = (uint8_t)(loop >> 8u);
    }
    return size;
}

/* Runs the bank program and returns the number of markers that differ from
   expected[0..7]. */
static unsigned m71_bank_mismatches(struct nesturbator *nes, const uint8_t expected[8])
{
    unsigned wrong = 0u;
    run_frame(nes);
    CHECK_EQ_HEX(nes->bus.ram[0x1f], 0xa5u);
    for (unsigned i = 0u; i < 8u; ++i)
        wrong += nes->bus.ram[0x10u + i] != expected[i] ? 1u : 0u;
    return wrong;
}

static void test_m71_banks(void)
{
    static uint8_t image[BOARDS_CAP];
    /* 128 KiB, eight banks: the fixed bank is 7 (page 112), and bank $0B wraps
       to 3. The write to $8000 keeps bank 3. */
    static const uint8_t small[8] = {0u, 112u, 48u, 112u, 48u, 80u, 48u, 96u};
    /* 256 KiB, sixteen banks: the fixed bank is 15 (page 240) and $0B is bank
       11, so all four low bits are kept. */
    static const uint8_t large[8] = {0u, 240u, 48u, 240u, 48u, 80u, 176u, 96u};
    static const struct {
        uint8_t prg_16k;
        const uint8_t *expected;
    } rows[] = {{8u, small}, {16u, large}};
    for (size_t i = 0u; i < sizeof rows / sizeof rows[0]; ++i) {
        const size_t size = m71_banks_image(image, sizeof image, 71u, rows[i].prg_16k);
        CHECK(size != 0u);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        CHECK_EQ_HEX(nes->mapper.reg.camerica.prg, 0u);
        CHECK_EQ_U64(m71_bank_mismatches(nes, rows[i].expected), 0u);
        CHECK_EQ_HEX(nes->mapper.reg.camerica.prg, 6u);
        /* CHR is RAM: a write through the page table reads back. */
        CHECK(nes->map.chr_w[0] != NULL);
        nesturbator_destroy(nes);
    }
}

/* Four nametable sources as one value, one hex digit each, $2000 first. */
static unsigned nt_of(const struct nesturbator *nes)
{
    return (unsigned)nes->map.nt[0] << 12 | (unsigned)nes->map.nt[1] << 8 |
           (unsigned)nes->map.nt[2] << 4 | (unsigned)nes->map.nt[3];
}

#define NT_VERTICAL 0x0101u
#define NT_HORIZONTAL 0x0011u
#define NT_PAGE0 0x0000u
#define NT_PAGE1 0x1111u

/* A mapper 71 image in one of its three header forms. */
static size_t m71_image(uint8_t *image, size_t cap, uint8_t nes2, uint8_t submapper,
                        uint8_t vertical)
{
    const struct latch_fixture_spec spec = {
        .mapper = 71u,
        .nes2 = nes2,
        .submapper = submapper,
        .prg_16k = 8u,
        .mirroring_vertical = vertical,
        .boot_addr = 0xe000u,
        .boot = m71_banks_boot,
        .boot_len = sizeof m71_banks_boot,
    };
    return latch_fixture_build_spec(image, cap, &spec);
}

static void test_m71_mirroring(void)
{
    static uint8_t image[BOARDS_CAP];
    static const struct {
        uint16_t addr;
        uint8_t value;
        unsigned ines1, fixed, fire_hawk; /* nametables after the write */
    } writes[] = {
        {0x8000u, 0x10u, NT_VERTICAL, NT_VERTICAL, NT_PAGE1},
        {0x8fffu, 0x00u, NT_VERTICAL, NT_VERTICAL, NT_PAGE0},
        {0x9000u, 0x10u, NT_PAGE1, NT_VERTICAL, NT_PAGE1},
        {0x9fffu, 0xefu, NT_PAGE0, NT_VERTICAL, NT_PAGE0}, /* only bit 4 counts */
        {0x9abcu, 0xffu, NT_PAGE1, NT_VERTICAL, NT_PAGE1},
        {0x8000u, 0x00u, NT_PAGE1, NT_VERTICAL, NT_PAGE0},
        {0xa000u, 0x00u, NT_PAGE1, NT_VERTICAL, NT_PAGE0},
        {0xbfffu, 0x00u, NT_PAGE1, NT_VERTICAL, NT_PAGE0},
        {0xc000u, 0x00u, NT_PAGE1, NT_VERTICAL, NT_PAGE0},
    };
    static const struct {
        uint8_t nes2, submapper;
        unsigned power_on;
    } forms[] = {{0u, 0u, NT_VERTICAL}, {1u, 0u, NT_VERTICAL}, {1u, 1u, NT_PAGE0}};
    for (size_t f = 0u; f < sizeof forms / sizeof forms[0]; ++f) {
        const size_t size = m71_image(image, sizeof image, forms[f].nes2, forms[f].submapper, 1u);
        CHECK(size != 0u);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        CHECK_EQ_HEX(nt_of(nes), forms[f].power_on);
        for (size_t i = 0u; i < sizeof writes / sizeof writes[0]; ++i) {
            const unsigned want = f == 0u   ? writes[i].ines1
                                  : f == 1u ? writes[i].fixed
                                            : writes[i].fire_hawk;
            nesturbator__bus_write(nes, writes[i].addr, writes[i].value);
            CHECK_EQ_HEX(nt_of(nes), want);
        }
        /* Soft reset has no wire to the cartridge: the page stays. */
        const unsigned before = nt_of(nes);
        CHECK_EQ_U64(nesturbator_reset(nes), NESTURBATOR_OK);
        CHECK_EQ_HEX(nt_of(nes), before);
        nesturbator_destroy(nes);
    }
    /* iNES 1 keeps a horizontal header the same way. */
    {
        const size_t size = m71_image(image, sizeof image, 0u, 0u, 0u);
        struct nesturbator *nes = load(image, size);
        if (nes != NULL) {
            CHECK_EQ_HEX(nt_of(nes), NT_HORIZONTAL);
            nesturbator__bus_write(nes, 0x8000u, 0x10u);
            CHECK_EQ_HEX(nt_of(nes), NT_HORIZONTAL);
            nesturbator_destroy(nes);
        }
    }
}

/* One frame, returning the CRC-32 of its pixels. */
static uint32_t frame_crc(struct nesturbator *nes)
{
    uint32_t video_crc = 0u;
    CHECK_EQ_U64(st_frame(nes, 0u, &video_crc, NULL, NULL, NULL), NESTURBATOR_OK);
    return video_crc;
}

/* The fixture draws tiles in page 0. Page 1 is empty, so a load that lost the
   mirroring choice would show the tiles again. */
static void test_m71_state(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = latch_m71_build(image, sizeof image, 0u);
    CHECK(size != 0u);
    struct nesturbator *source = load(image, size);
    struct nesturbator *peer = load(image, size);
    if (source == NULL || peer == NULL)
        return;
    for (unsigned i = 0u; i < 4u; ++i)
        (void)frame_crc(source);
    const uint32_t page0 = frame_crc(source);
    nesturbator__bus_write(source, 0x9000u, 0x10u);
    (void)frame_crc(source);

    const size_t state_size = nesturbator_state_size(source);
    uint8_t *state = (uint8_t *)malloc(state_size);
    uint8_t *after = (uint8_t *)malloc(state_size);
    uint8_t *peer_after = (uint8_t *)malloc(state_size);
    CHECK(state != NULL && after != NULL && peer_after != NULL);
    if (state != NULL && after != NULL && peer_after != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(source, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(peer->mapper.reg.camerica.prg, 0u);
        CHECK_EQ_HEX(nt_of(peer), NT_HORIZONTAL); /* the fixture's header */
        CHECK_EQ_U64(nesturbator_load_state(peer, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(peer->mapper.reg.camerica.prg, 5u);
        CHECK_EQ_HEX(nt_of(peer), NT_PAGE1);
        CHECK_EQ_HEX(nesturbator__map_cpu_read(peer, 0x8100u), 80u);
        for (unsigned i = 0u; i < 3u; ++i) {
            const uint32_t want = frame_crc(source);
            CHECK(want != page0);
            CHECK_EQ_HEX(frame_crc(peer), want);
        }
        CHECK_EQ_U64(nesturbator_save_state(source, after, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(peer, peer_after, state_size), NESTURBATOR_OK);
        CHECK(memcmp(after, peer_after, state_size) == 0);

        /* The two board fields are the last bounded ones: the bank, then the
           mirroring choice. One past either bound is refused. */
        static const unsigned maxima[2] = {15u, 2u};
        struct nesturbator__state_bound bounds[512];
        const size_t count =
            nesturbator__state_bounds(source, bounds, sizeof bounds / sizeof bounds[0]);
        CHECK(count >= 2u && count <= sizeof bounds / sizeof bounds[0]);
        if (count >= 2u && count <= sizeof bounds / sizeof bounds[0]) {
            for (size_t i = 0u; i < 2u; ++i) {
                const struct nesturbator__state_bound *bound = &bounds[count - 2u + i];
                CHECK_EQ_U64(bound->width, 1u);
                CHECK_EQ_U64(bound->hi, maxima[i]);
                memcpy(after, state, state_size);
                after[bound->offset] = (uint8_t)(maxima[i] + 1u);
                st_recrc(after, state_size);
                CHECK(st_refused(peer, after, state_size, NESTURBATOR_ERR_STATE_INVALID));
            }
            /* This iNES 1 board does hold choice 0, the header arrangement. */
            memcpy(after, state, state_size);
            after[bounds[count - 1u].offset] = 0u;
            st_recrc(after, state_size);
            CHECK_EQ_U64(nesturbator_load_state(peer, after, state_size), NESTURBATOR_OK);

            /* A Fire Hawk board starts on page 0 and can never return to the
               header arrangement, so a state that says it did is refused. */
            const size_t hawk_size = m71_image(image, sizeof image, 1u, 1u, 0u);
            CHECK(hawk_size != 0u);
            struct nesturbator *hawk = load(image, hawk_size);
            if (hawk != NULL) {
                CHECK_EQ_U64(nesturbator_save_state(hawk, after, state_size), NESTURBATOR_OK);
                CHECK_EQ_U64(nesturbator_load_state(hawk, after, state_size), NESTURBATOR_OK);
                after[bounds[count - 1u].offset] = 0u;
                st_recrc(after, state_size);
                CHECK(st_refused(hawk, after, state_size, NESTURBATOR_ERR_STATE_INVALID));
                nesturbator_destroy(hawk);
            }
        }
    }
    free(state);
    free(after);
    free(peer_after);
    nesturbator_destroy(source);
    nesturbator_destroy(peer);
}

/* The control: the same program declared as mapper 2 loads and finishes, and
   must not pass the mapper 71 check. */
static int negative_m71(void)
{
    static uint8_t image[BOARDS_CAP];
    static const uint8_t expected[8] = {0u, 112u, 48u, 112u, 48u, 80u, 48u, 96u};
    const size_t size = m71_banks_image(image, sizeof image, 2u, 8u);
    if (size == 0u)
        return 0;
    struct nesturbator *nes = load(image, size);
    if (nes == NULL)
        return 0;
    const unsigned wrong = m71_bank_mismatches(nes, expected);
    nesturbator_destroy(nes);
    return wrong != 0u && check_failures == 0;
}

/* ---- Mapper 118, TxSROM (NESdev Wiki "INES Mapper 118") ---- */

/* The board fixture, or the same bytes declared as another mapper. */
static size_t m118_image(uint8_t *image, size_t cap, uint8_t nes2, uint16_t mapper)
{
    const size_t size = latch_m118_build(image, cap, nes2);
    if (size != 0u)
        declare_mapper(image, mapper);
    return size;
}

/* Writes in order from power-on, each with the four nametable pages after it,
   one digit per slot from $2000. Bit 7 of the CHR register that covers a slot
   picks the CIRAM page, and $A000 changes nothing. */
static unsigned m118_nt_mismatches(struct nesturbator *nes)
{
    static const struct {
        uint16_t addr;
        uint8_t value;
        unsigned nt;
    } writes[] = {
        {0x8000u, 0x00u, 0x0000u}, /* select R0, CHR mode bit clear */
        {0x8001u, 0x80u, 0x1100u}, /* R0 covers $2000 and $2400 */
        {0x8000u, 0x01u, 0x1100u},
        {0x8001u, 0xffu, 0x1111u}, /* R1 covers $2800 and $2C00 */
        {0x8000u, 0x00u, 0x1111u},
        {0x8001u, 0x7fu, 0x0011u}, /* only bit 7 counts */
        {0xa000u, 0x00u, 0x0011u}, /* $A000 is not wired */
        {0xa000u, 0x01u, 0x0011u},
        {0x8000u, 0x02u, 0x0011u},
        {0x8001u, 0x80u, 0x0011u}, /* R2 covers no slot while the bit is clear */
        {0x8000u, 0x80u, 0x1000u}, /* bit set: R2 to R5 cover one slot each */
        {0x8000u, 0x83u, 0x1000u},
        {0x8001u, 0x80u, 0x1100u},
        {0x8000u, 0x84u, 0x1100u},
        {0x8001u, 0xffu, 0x1110u},
        {0x8000u, 0x85u, 0x1110u},
        {0x8001u, 0x80u, 0x1111u},
        {0x8000u, 0x82u, 0x1111u},
        {0x8001u, 0x00u, 0x0111u},
        {0x8000u, 0x84u, 0x0111u},
        {0x8001u, 0x00u, 0x0101u},
        {0xa000u, 0x01u, 0x0101u},
        {0x8000u, 0x00u, 0x0011u}, /* bit clear again: R0 is $7F, R1 $FF */
    };
    unsigned wrong = nt_of(nes) != NT_PAGE0 ? 1u : 0u;
    for (size_t i = 0u; i < sizeof writes / sizeof writes[0]; ++i) {
        nesturbator__bus_write(nes, writes[i].addr, writes[i].value);
        if (nt_of(nes) != writes[i].nt) {
            fprintf(stderr, "mapper 118 write %u: nametables %04x, want %04x\n", (unsigned)i,
                    nt_of(nes), writes[i].nt);
            wrong++;
        }
    }
    return wrong;
}

/* The fixture's picture: scrolled to (128, 120), each screen quarter shows one
   slot. Page 0 is drawn in $16 and page 1 in $2A, and the program puts pages
   0, 1, 1, 0 at $2000-$2C00. The backdrop is the marker of PRG bank 5. Returns
   the number of pixels with another colour. */
static unsigned m118_picture_mismatches(struct nesturbator *nes)
{
    static const struct {
        unsigned x, y, colour;
    } pixels[] = {
        {0u, 0u, 0x16u}, {128u, 0u, 0x2au}, {0u, 120u, 0x2au}, {128u, 120u, 0x16u}, {1u, 0u, 0x28u},
    };
    unsigned wrong = 0u;
    for (unsigned i = 0u; i < 10u; ++i)
        run_frame(nes);
    for (size_t i = 0u; i < sizeof pixels / sizeof pixels[0]; ++i)
        wrong += (video[pixels[i].y * NESTURBATOR_WIDTH + pixels[i].x] & 0x3fu) != pixels[i].colour
                     ? 1u
                     : 0u;
    return wrong;
}

static void test_m118_mirroring(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    for (uint8_t nes2 = 0u; nes2 < 2u; ++nes2) {
        const size_t size = m118_image(image, sizeof image, nes2, 118u);
        CHECK(size != 0u);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        CHECK_EQ_U64(m118_nt_mismatches(nes), 0u);
        /* Soft reset has no wire to the cartridge: the arrangement stays. */
        const unsigned before = nt_of(nes);
        CHECK_EQ_U64(nesturbator_reset(nes), NESTURBATOR_OK);
        CHECK_EQ_HEX(nt_of(nes), before);
        nesturbator_destroy(nes);
    }
    const size_t size = m118_image(image, sizeof image, 0u, 118u);
    struct nesturbator *nes = load(image, size);
    if (nes != NULL) {
        CHECK_EQ_U64(m118_picture_mismatches(nes), 0u);
        CHECK_EQ_HEX(nt_of(nes), 0x0110u);
        nesturbator_destroy(nes);
    }
}

/* 1 when both instances map the same ROM banks and allow the same accesses. */
static int same_pages(const struct nesturbator *a, const struct nesturbator *b)
{
    for (unsigned i = 0u; i < 48u; ++i) {
        if ((a->map.cpu_r[i] == NULL) != (b->map.cpu_r[i] == NULL) ||
            (a->map.cpu_w[i] == NULL) != (b->map.cpu_w[i] == NULL))
            return 0;
        if (i >= 16u && a->map.cpu_r[i] - a->cart.prg != b->map.cpu_r[i] - b->cart.prg)
            return 0;
    }
    for (unsigned i = 0u; i < 8u; ++i) {
        if (a->map.chr_r[i] - a->cart.chr != b->map.chr_r[i] - b->cart.chr)
            return 0;
    }
    return 1;
}

/* PRG, CHR, PRG RAM and the scanline counter are the MMC3's: the same bytes
   declared as mapper 4 and as mapper 118 agree after the same writes, and only
   the rebuild differs. */
static void test_m118_like_mmc3(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    struct nesturbator__mapper_ops mmc3, txsrom;
    memset(&mmc3, 0, sizeof mmc3);
    memset(&txsrom, 0, sizeof txsrom);
    CHECK(nesturbator__mapper_ops_for(4u, NESTURBATOR_BOARD_DEFAULT, &mmc3) == 1);
    CHECK(nesturbator__mapper_ops_for(118u, NESTURBATOR_BOARD_DEFAULT, &txsrom) == 1);
    CHECK(txsrom.init == mmc3.init);
    CHECK(txsrom.cpu_write == mmc3.cpu_write);
    CHECK(txsrom.ppu_a12 == mmc3.ppu_a12);
    CHECK(txsrom.state == mmc3.state);

    static const struct {
        uint16_t addr;
        uint8_t value;
    } writes[] = {
        {0x6000u, 0x5au}, {0x8000u, 0x06u}, {0x8001u, 0x05u}, {0x8000u, 0x47u}, {0x8001u, 0x09u},
        {0x8000u, 0x80u}, {0x8001u, 0x84u}, {0x8000u, 0xc5u}, {0x8001u, 0xfdu}, {0xa001u, 0x00u},
        {0x6000u, 0x11u}, {0xa001u, 0xc0u}, {0x6000u, 0x22u}, {0xa001u, 0x80u}, {0x6000u, 0x33u},
    };
    for (uint8_t nes2 = 0u; nes2 < 2u; ++nes2) {
        size_t size = m118_image(image, sizeof image, nes2, 4u);
        if (nes2 != 0u)
            image[10] = 0x07u; /* 8 KiB of work RAM, so $A001 gates it */
        struct nesturbator *plain = load(image, size);
        size = m118_image(image, sizeof image, nes2, 118u);
        if (nes2 != 0u)
            image[10] = 0x07u;
        struct nesturbator *nes = load(image, size);
        if (plain == NULL || nes == NULL)
            return;
        CHECK_EQ_U64(nesturbator_state_size(nes), nesturbator_state_size(plain));
        CHECK(same_pages(plain, nes));
        for (size_t i = 0u; i < sizeof writes / sizeof writes[0]; ++i) {
            nesturbator__bus_write(plain, writes[i].addr, writes[i].value);
            nesturbator__bus_write(nes, writes[i].addr, writes[i].value);
            CHECK(same_pages(plain, nes));
            CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6000u),
                         nesturbator__map_cpu_read(plain, 0x6000u));
        }
        /* A latch of 2 fires on the third filtered A12 rise. */
        struct nesturbator *both[2] = {plain, nes};
        for (unsigned b = 0u; b < 2u; ++b) {
            nesturbator__bus_write(both[b], 0xc000u, 2u);
            nesturbator__bus_write(both[b], 0xc001u, 0u);
            nesturbator__bus_write(both[b], 0xe001u, 0u);
        }
        for (unsigned clock = 1u; clock <= 3u; ++clock) {
            for (unsigned b = 0u; b < 2u; ++b) {
                both[b]->cpu_cycle = (uint64_t)clock * 100u;
                both[b]->map.ops.ppu_a12(both[b], 0u, 0u);
                both[b]->cpu_cycle += 5u;
                both[b]->map.ops.ppu_a12(both[b], 1u, 0u);
            }
            CHECK_EQ_U64(nes->mapper.irq, clock == 3u ? 1u : 0u);
            CHECK_EQ_U64(plain->mapper.irq, nes->mapper.irq);
        }
        nesturbator_destroy(plain);
        nesturbator_destroy(nes);
    }
}

/* A state taken after the CHR registers moved the nametables restores them: a
   load rebuilds through this board, so a peer that only ran the loader follows. */
static void test_m118_state(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = latch_m118_build(image, sizeof image, 0u);
    CHECK(size != 0u);
    struct nesturbator *source = load(image, size);
    struct nesturbator *peer = load(image, size);
    if (source == NULL || peer == NULL)
        return;
    for (unsigned i = 0u; i < 9u; ++i)
        (void)frame_crc(source);
    const uint32_t before = frame_crc(source);
    CHECK_EQ_HEX(nt_of(source), 0x0110u);
    /* R2 bit 7 set: $2000 joins page 1. */
    nesturbator__bus_write(source, 0x8000u, 0x82u);
    nesturbator__bus_write(source, 0x8001u, 0x80u);
    (void)frame_crc(source);

    const size_t state_size = nesturbator_state_size(source);
    uint8_t *state = (uint8_t *)malloc(state_size);
    uint8_t *after = (uint8_t *)malloc(state_size);
    uint8_t *peer_after = (uint8_t *)malloc(state_size);
    CHECK(state != NULL && after != NULL && peer_after != NULL);
    if (state != NULL && after != NULL && peer_after != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(source, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_HEX(nt_of(peer), NT_PAGE0);
        CHECK_EQ_U64(nesturbator_load_state(peer, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_HEX(nt_of(peer), 0x1110u);
        for (unsigned i = 0u; i < 3u; ++i) {
            const uint32_t want = frame_crc(source);
            CHECK(want != before);
            CHECK_EQ_HEX(frame_crc(peer), want);
        }
        CHECK_EQ_U64(nesturbator_save_state(source, after, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(peer, peer_after, state_size), NESTURBATOR_OK);
        CHECK(memcmp(after, peer_after, state_size) == 0);
    }
    free(state);
    free(after);
    free(peer_after);
    nesturbator_destroy(source);
    nesturbator_destroy(peer);
}

/* The control: the same bytes declared as mapper 4 load and run, and must pass
   neither the write table nor the picture. */
static int negative_m118(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = m118_image(image, sizeof image, 0u, 4u);
    if (size == 0u)
        return 0;
    struct nesturbator *written = load(image, size);
    struct nesturbator *drawn = load(image, size);
    if (written == NULL || drawn == NULL)
        return 0;
    const unsigned wrong_nt = m118_nt_mismatches(written);
    const unsigned wrong_pixels = m118_picture_mismatches(drawn);
    nesturbator_destroy(written);
    nesturbator_destroy(drawn);
    return wrong_nt != 0u && wrong_pixels != 0u && check_failures == 0;
}

/* ---- The MMC3 multicarts, mappers 37 and 47 (NESdev Wiki "INES Mapper 037"
   and "INES Mapper 047") ---- */

/* The block one value of the outer register reaches: its first 8 KiB PRG bank,
   its count of PRG banks and its first 1 KiB CHR page. CHR blocks hold 128
   pages. */
struct block {
    unsigned prg_first, prg_banks, chr_first;
};

/* Mapper 37's eight values, from the NESdev table. */
static const struct block m37_blocks[8] = {
    {0u, 8u, 0u},     {0u, 8u, 0u},     {0u, 8u, 0u},     {8u, 8u, 0u},
    {16u, 16u, 128u}, {16u, 16u, 128u}, {16u, 16u, 128u}, {24u, 8u, 128u},
};

/* Mapper 47's two halves. */
static const struct block m47_blocks[2] = {{0u, 16u, 0u}, {16u, 16u, 128u}};

/* R0 to R7 as the tests write them: the values reach past every block, so both
   the mask and the base show. */
static const uint8_t mmc3_regs[8] = {0xffu, 0x02u, 0x55u, 0x80u, 0x7fu, 0xaau, 0x3du, 0x2au};

/* Writes the registers and leaves $8000 holding `mode`, its bits 7 and 6. */
static void set_mmc3(struct nesturbator *nes, uint8_t mode)
{
    for (uint8_t i = 0u; i < 8u; ++i) {
        nesturbator__bus_write(nes, 0x8000u, i);
        nesturbator__bus_write(nes, 0x8001u, mmc3_regs[i]);
    }
    nesturbator__bus_write(nes, 0x8000u, mode);
}

/* The count of 1 KiB pages, PRG and CHR, that differ from the MMC3 layout of
   the registers above inside block `b`, the two fixed banks included. */
static unsigned block_mismatches(const struct nesturbator *nes, const struct block *b, uint8_t mode)
{
    const unsigned r6 = b->prg_first + (mmc3_regs[6] & 0x3fu) % b->prg_banks;
    const unsigned second_last = b->prg_first + b->prg_banks - 2u;
    const unsigned prg[4] = {
        (mode & 0x40u) != 0u ? second_last : r6,
        b->prg_first + (mmc3_regs[7] & 0x3fu) % b->prg_banks,
        (mode & 0x40u) != 0u ? r6 : second_last,
        b->prg_first + b->prg_banks - 1u,
    };
    const unsigned two = (mode & 0x80u) != 0u ? 4u : 0u;
    unsigned chr[8];
    unsigned wrong = 0u;
    for (unsigned i = 0u; i < 4u; ++i) {
        chr[two + i] = b->chr_first + (mmc3_regs[i / 2u] & 0xfeu) % 128u + (i & 1u);
        chr[4u - two + i] = b->chr_first + mmc3_regs[2u + i] % 128u;
    }
    for (unsigned i = 0u; i < 32u; ++i)
        wrong += nes->map.cpu_r[16u + i] !=
                         nes->cart.prg + (size_t)prg[i / 8u] * 8192u + (size_t)(i % 8u) * 1024u
                     ? 1u
                     : 0u;
    for (unsigned i = 0u; i < 8u; ++i)
        wrong += nes->map.chr_r[i] != nes->cart.chr + (size_t)chr[i] * 1024u ? 1u : 0u;
    return wrong;
}

/* 256 KiB of PRG and of CHR ROM. Each 8 KiB bank that ends a block (7, 15 and
   31) holds NOPs, a loop and its own vectors, $E000 plus the bank number, so
   the CPU's address after a reset names the bank it read the vector from. */
static size_t multicart_image(uint8_t *image, size_t cap, uint16_t mapper, uint8_t nes2)
{
    const struct ines_spec spec = {
        .mapper = mapper,
        .nes2 = nes2,
        .prg_16k = 16u,
        .chr_8k = 32u,
    };
    static const unsigned ends[3] = {7u, 15u, 31u};
    const size_t size = ines_build(image, cap, &spec);
    if (size == 0u)
        return 0u;
    for (unsigned i = 0u; i < 3u; ++i) {
        uint8_t *bank = image + 16u + (size_t)ends[i] * 8192u;
        static const uint8_t loop[3] = {0x4cu, 0x20u, 0xe0u}; /* JMP $E020 */
        memset(bank, 0xea, 32u);
        memcpy(bank + 32u, loop, sizeof loop);
        for (unsigned v = 0u; v < 3u; ++v) {
            bank[8192u - 6u + 2u * v] = (uint8_t)ends[i];
            bank[8192u - 5u + 2u * v] = 0xe0u;
        }
    }
    return size;
}

/* Every value of the register, both header forms, all four MMC3 modes. `bits`
   are the register bits the board wires. */
static void test_multicart_blocks(uint16_t mapper, const struct block *blocks, uint8_t bits)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    for (uint8_t nes2 = 0u; nes2 < 2u; ++nes2) {
        const size_t size = multicart_image(image, sizeof image, mapper, nes2);
        CHECK(size != 0u);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        /* No PRG RAM, although an iNES 1 MMC3 image gets 8 KiB. */
        CHECK(nes->cart.prg_ram == NULL);
        for (unsigned i = 8u; i < 16u; ++i)
            CHECK(nes->map.cpu_r[i] == NULL && nes->map.cpu_w[i] == NULL);
        /* Power-on reaches block 0. */
        set_mmc3(nes, 0u);
        CHECK_EQ_U64(block_mismatches(nes, &blocks[0], 0u), 0u);
        for (unsigned value = 0u; value < 8u; ++value) {
            nesturbator__bus_write(nes, 0x6000u, (uint8_t)value);
            for (unsigned mode = 0u; mode < 0x100u; mode += 0x40u) {
                set_mmc3(nes, (uint8_t)mode);
                const unsigned wrong = block_mismatches(nes, &blocks[value & bits], (uint8_t)mode);
                if (wrong != 0u)
                    fprintf(stderr, "mapper %u value %u mode %02x: %u pages wrong\n",
                            (unsigned)mapper, value, mode, wrong);
                CHECK_EQ_U64(wrong, 0u);
            }
        }
        /* The unwired bits are ignored, and only $6000-$7FFF is the register. */
        nesturbator__bus_write(nes, 0x6000u, 0u);
        nesturbator__bus_write(nes, 0x7fffu, 0xfbu);
        nesturbator__bus_write(nes, 0x5fffu, 0u);
        set_mmc3(nes, 0u);
        CHECK_EQ_U64(block_mismatches(nes, &blocks[0xfbu & bits], 0u), 0u);
        nesturbator_destroy(nes);
    }
}

/* The register is written only while $A001 leaves PRG RAM enabled and
   unprotected, in both header forms (D-08). */
static void test_multicart_gate(uint16_t mapper, const struct block *blocks, uint8_t first,
                                uint8_t second)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    static const uint8_t closed[3] = {0xc0u, 0x00u, 0x40u}; /* protected, disabled, both */
    for (uint8_t nes2 = 0u; nes2 < 2u; ++nes2) {
        const size_t size = multicart_image(image, sizeof image, mapper, nes2);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        set_mmc3(nes, 0u);
        /* Writable before any $A001 write, an owned choice. */
        nesturbator__bus_write(nes, 0x6000u, first);
        CHECK_EQ_U64(block_mismatches(nes, &blocks[first], 0u), 0u);
        for (unsigned i = 0u; i < 3u; ++i) {
            nesturbator__bus_write(nes, 0xa001u, closed[i]);
            nesturbator__bus_write(nes, 0x6000u, second);
            CHECK_EQ_U64(block_mismatches(nes, &blocks[first], 0u), 0u);
        }
        nesturbator__bus_write(nes, 0xa001u, 0x80u);
        nesturbator__bus_write(nes, 0x6000u, second);
        CHECK_EQ_U64(block_mismatches(nes, &blocks[second], 0u), 0u);
        nesturbator_destroy(nes);
    }
}

/* Console reset returns to block 0, keeps the MMC3 registers and reads the
   vector through block 0, whose last bank is `vector_bank` (D-02). */
static void test_multicart_reset(uint16_t mapper, const struct block *blocks, uint8_t value,
                                 uint8_t vector_bank)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    for (uint8_t nes2 = 0u; nes2 < 2u; ++nes2) {
        const size_t size = multicart_image(image, sizeof image, mapper, nes2);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        CHECK_EQ_HEX(nes->cpu.pc, 0xe000u + vector_bank);
        set_mmc3(nes, 0xc0u);
        nesturbator__bus_write(nes, 0xa000u, 1u);
        nesturbator__bus_write(nes, 0x6000u, value);
        CHECK_EQ_U64(block_mismatches(nes, &blocks[value], 0xc0u), 0u);
        /* A protected register is cleared all the same. */
        nesturbator__bus_write(nes, 0xa001u, 0xc0u);
        CHECK_EQ_U64(nesturbator_reset(nes), NESTURBATOR_OK);
        CHECK_EQ_U64(block_mismatches(nes, &blocks[0], 0xc0u), 0u);
        CHECK_EQ_HEX(nt_of(nes), NT_HORIZONTAL);
        CHECK_EQ_HEX(nes->cpu.pc, 0xe000u + vector_bank);
        /* $A001 is an MMC3 register, so the protection stays too. */
        nesturbator__bus_write(nes, 0x6000u, value);
        CHECK_EQ_U64(block_mismatches(nes, &blocks[0], 0xc0u), 0u);
        nesturbator_destroy(nes);
    }
}

/* The committed fixture's picture: the backdrop is the second block's PRG bank
   1, tile colour 3 is the first block's fixed bank, and row 1 of each tile
   shows the CHR page. Returns the number of pixels with another colour. */
static unsigned multicart_picture_mismatches(struct nesturbator *nes, unsigned backdrop)
{
    const struct {
        unsigned x, y, colour;
    } pixels[] = {
        {0u, 0u, 0x2au}, {1u, 0u, 0x16u}, {0u, 2u, 0x10u}, {1u, 2u, backdrop}, {6u, 1u, 0x16u},
    };
    unsigned wrong = 0u;
    for (unsigned i = 0u; i < 10u; ++i)
        run_frame(nes);
    for (size_t i = 0u; i < sizeof pixels / sizeof pixels[0]; ++i)
        wrong += (video[pixels[i].y * NESTURBATOR_WIDTH + pixels[i].x] & 0x3fu) != pixels[i].colour
                     ? 1u
                     : 0u;
    return wrong;
}

typedef size_t (*multicart_builder)(uint8_t *out, size_t cap, uint8_t nes2);

/* The fixture runs its menu into the second block, and a state saved there
   restores the block in a peer that only ran the loader. `top` is the largest
   value the board holds. */
static void test_multicart_state(multicart_builder build, unsigned backdrop, unsigned top)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = build(image, sizeof image, 0u);
    CHECK(size != 0u);
    struct nesturbator *source = load(image, size);
    struct nesturbator *peer = load(image, size);
    if (source == NULL || peer == NULL)
        return;
    CHECK_EQ_U64(multicart_picture_mismatches(source, backdrop), 0u);
    const uint32_t want_picture = frame_crc(source);

    const size_t state_size = nesturbator_state_size(source);
    uint8_t *state = (uint8_t *)malloc(state_size);
    uint8_t *after = (uint8_t *)malloc(state_size);
    uint8_t *peer_after = (uint8_t *)malloc(state_size);
    CHECK(state != NULL && after != NULL && peer_after != NULL);
    if (state != NULL && after != NULL && peer_after != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(source, state, state_size), NESTURBATOR_OK);
        CHECK(peer->map.chr_r[0] == peer->cart.chr);
        CHECK_EQ_U64(nesturbator_load_state(peer, state, state_size), NESTURBATOR_OK);
        CHECK(peer->map.chr_r[0] == peer->cart.chr + 132u * 1024u);
        CHECK(same_pages(source, peer));
        for (unsigned i = 0u; i < 3u; ++i) {
            CHECK_EQ_HEX(frame_crc(source), want_picture);
            CHECK_EQ_HEX(frame_crc(peer), want_picture);
        }
        CHECK_EQ_U64(nesturbator_save_state(source, after, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(peer, peer_after, state_size), NESTURBATOR_OK);
        CHECK(memcmp(after, peer_after, state_size) == 0);

        /* The outer value is the last bounded field; one past it is refused. */
        struct nesturbator__state_bound bounds[512];
        const size_t count =
            nesturbator__state_bounds(source, bounds, sizeof bounds / sizeof bounds[0]);
        CHECK(count >= 1u && count <= sizeof bounds / sizeof bounds[0]);
        if (count >= 1u && count <= sizeof bounds / sizeof bounds[0]) {
            const struct nesturbator__state_bound *bound = &bounds[count - 1u];
            CHECK_EQ_U64(bound->width, 1u);
            CHECK_EQ_U64(bound->hi, top);
            memcpy(after, state, state_size);
            after[bound->offset] = (uint8_t)(top + 1u);
            st_recrc(after, state_size);
            CHECK(st_refused(peer, after, state_size, NESTURBATOR_ERR_STATE_INVALID));
        }
    }
    free(state);
    free(after);
    free(peer_after);
    nesturbator_destroy(source);
    nesturbator_destroy(peer);
}

/* The control: the fixture's bytes declared as mapper 4 load and run, and must
   pass neither the block nor the picture. */
static int negative_multicart(multicart_builder build, const struct block *block, uint8_t value,
                              unsigned backdrop)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = build(image, sizeof image, 0u);
    if (size == 0u)
        return 0;
    declare_mapper(image, 4u);
    struct nesturbator *written = load(image, size);
    struct nesturbator *drawn = load(image, size);
    if (written == NULL || drawn == NULL)
        return 0;
    set_mmc3(written, 0u);
    nesturbator__bus_write(written, 0x6000u, value);
    const unsigned wrong_pages = block_mismatches(written, block, 0u);
    const unsigned wrong_pixels = multicart_picture_mismatches(drawn, backdrop);
    nesturbator_destroy(written);
    nesturbator_destroy(drawn);
    return wrong_pages != 0u && wrong_pixels != 0u && check_failures == 0;
}

/* ---- Mapper 119, TQROM (NESdev Wiki "INES Mapper 119") ---- */

/* The fixture, 128 KiB PRG and 64 KiB CHR ROM, or the same bytes declared as
   another mapper. Only a NES 2.0 image that stays mapper 119 declares CHR RAM. */
static size_t m119_image(uint8_t *image, size_t cap, uint8_t nes2, uint16_t mapper)
{
    const size_t size = latch_m119_build(image, cap, nes2);
    if (size != 0u && mapper != 119u) {
        declare_mapper(image, mapper);
        if (nes2 != 0u)
            image[11] = 0u;
    }
    return size;
}

/* The count of pattern pages that differ from the TQROM layout of R0 to R5:
   bit 6 of the 1 KiB bank number picks CHR RAM page (value & 7), writable,
   else CHR ROM page (value & $3F), read only. `inverted` is $8000 bit 7. */
static unsigned m119_page_mismatches(struct nesturbator *nes, const uint8_t regs[6],
                                     uint8_t inverted)
{
    const unsigned two = inverted != 0u ? 4u : 0u;
    const unsigned rom_pages = (unsigned)(nes->cart.chr_size / 1024u);
    unsigned bank[8];
    unsigned wrong = 0u;
    for (uint8_t i = 0u; i < 6u; ++i) {
        nesturbator__bus_write(nes, 0x8000u, (uint8_t)(i | (inverted != 0u ? 0x80u : 0u)));
        nesturbator__bus_write(nes, 0x8001u, regs[i]);
    }
    for (unsigned i = 0u; i < 4u; ++i) {
        bank[two + i] = (regs[i / 2u] & 0xfeu) | (i & 1u);
        bank[4u - two + i] = regs[2u + i];
    }
    for (unsigned i = 0u; i < 8u; ++i) {
        const int ram = (bank[i] & 0x40u) != 0u;
        const uint8_t *want = ram ? nes->cart.chr_ram + (size_t)(bank[i] & 7u) * 1024u
                                  : nes->cart.chr + (size_t)((bank[i] & 0x3fu) % rom_pages) * 1024u;
        if (nes->map.chr_r[i] != want || nes->map.chr_w[i] != (ram ? want : NULL))
            wrong++;
    }
    return wrong;
}

/* Register sets that put every kind of value in a 2 KiB and a 1 KiB register:
   ROM, RAM, odd 2 KiB numbers, bit 7 and the last RAM page. */
static const uint8_t m119_reg_sets[][6] = {
    {0x00u, 0x02u, 0x04u, 0x05u, 0x06u, 0x07u}, {0x40u, 0x42u, 0x44u, 0x45u, 0x46u, 0x47u},
    {0x41u, 0x0bu, 0x7fu, 0x3fu, 0x48u, 0x09u}, {0x87u, 0xc7u, 0x80u, 0xc0u, 0xbfu, 0xffu},
    {0x3eu, 0x7eu, 0x00u, 0x40u, 0x3fu, 0x7du},
};

static unsigned m119_chr_mismatches(struct nesturbator *nes)
{
    unsigned wrong = 0u;
    for (size_t set = 0u; set < sizeof m119_reg_sets / sizeof m119_reg_sets[0]; ++set) {
        wrong += m119_page_mismatches(nes, m119_reg_sets[set], 0u);
        wrong += m119_page_mismatches(nes, m119_reg_sets[set], 1u);
    }
    return wrong;
}

/* The fixture's picture. Row 0 is tile 0 of CHR ROM page 4 and row 8 the CHR
   RAM tile, a copy of tile 0 of page 9; the two differ in row 0 of the tile.
   The backdrop is the marker of PRG bank 5. Returns the number of pixels with
   another colour. */
static unsigned m119_picture_mismatches(struct nesturbator *nes)
{
    static const struct {
        unsigned x, y, colour;
    } pixels[] = {
        {0u, 0u, 0x2au},  {1u, 0u, 0x16u},  {4u, 0u, 0x28u},  {5u, 0u, 0x16u},
        {0u, 64u, 0x2au}, {1u, 64u, 0x16u}, {4u, 64u, 0x16u}, {5u, 64u, 0x28u},
        {7u, 64u, 0x16u}, {0u, 66u, 0x30u}, {1u, 66u, 0x28u},
    };
    unsigned wrong = 0u;
    for (unsigned i = 0u; i < 10u; ++i)
        run_frame(nes);
    for (size_t i = 0u; i < sizeof pixels / sizeof pixels[0]; ++i)
        wrong += (video[pixels[i].y * NESTURBATOR_WIDTH + pixels[i].x] & 0x3fu) != pixels[i].colour
                     ? 1u
                     : 0u;
    return wrong;
}

/* Both CHR memories, both header forms, both CHR modes; CHR RAM starts zeroed
   at every load and a reset keeps it. */
static void test_m119_chr(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    for (uint8_t nes2 = 0u; nes2 < 2u; ++nes2) {
        const size_t size = m119_image(image, sizeof image, nes2, 119u);
        CHECK(size != 0u);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        CHECK_EQ_U64(nes->cart.chr_size, 65536u);
        CHECK_EQ_U64(nes->cart.chr_ram_size, 8192u);
        CHECK_EQ_U64(nes->cart.chr_is_ram, 0u);
        CHECK(nes->cart.prg_ram == NULL);
        CHECK(nes->cart.chr_ram != NULL);
        if (nes->cart.chr_ram == NULL) {
            nesturbator_destroy(nes);
            continue;
        }
        unsigned dirty = 0u;
        for (unsigned i = 0u; i < 8192u; ++i)
            dirty += nes->cart.chr_ram[i] != 0u ? 1u : 0u;
        CHECK_EQ_U64(dirty, 0u);
        CHECK_EQ_U64(m119_chr_mismatches(nes), 0u);

        /* The identity is the header, PRG ROM and CHR ROM, not CHR RAM. */
        uint8_t header[16];
        memcpy(header, image, sizeof header);
        header[15] = 0u;
        const uint32_t identity = nesturbator__crc32(nesturbator__crc32(0u, header, sizeof header),
                                                     image + 16u, size - 16u);
        CHECK_EQ_HEX(nes->cart.rom_crc32, identity);

        /* RAM page 5 at $1000 (R2) and ROM page 9 at $1400 (R3): a PPU write
           lands in the first and is dropped by the second. */
        static const uint8_t regs[6] = {0x00u, 0x02u, 0x45u, 0x09u, 0x0au, 0x0bu};
        CHECK_EQ_U64(m119_page_mismatches(nes, regs, 0u), 0u);
        nesturbator__ppu_write(nes, 0x1003u, 0x5au);
        nesturbator__ppu_write(nes, 0x1403u, 0xc3u);
        CHECK_EQ_HEX(nes->cart.chr_ram[5u * 1024u + 3u], 0x5au);
        CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x1003u), 0x5au);
        CHECK_EQ_HEX(nes->cart.chr[9u * 1024u + 3u], 0x80u);
        CHECK_EQ_HEX(nes->cart.rom_crc32, identity);

        /* The console's reset line does not reach the cartridge. */
        CHECK_EQ_U64(nesturbator_reset(nes), NESTURBATOR_OK);
        CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x1003u), 0x5au);

        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
        CHECK_EQ_HEX(nes->cart.chr_ram[5u * 1024u + 3u], 0u);
        nesturbator_destroy(nes);
    }
    /* 8 KiB of CHR ROM: a ROM bank number wraps to its eight pages. */
    {
        const struct ines_spec spec = {
            .mapper = 119u, .prg_16k = 2u, .chr_8k = 1u, .reset_vector = 0x8000u};
        const size_t size = ines_build(image, sizeof image, &spec);
        CHECK(size != 0u);
        struct nesturbator *nes = load(image, size);
        if (nes != NULL) {
            CHECK_EQ_U64(m119_chr_mismatches(nes), 0u);
            nesturbator_destroy(nes);
        }
    }
    /* The fixture copies a tile and draws both memories. */
    {
        const size_t size = m119_image(image, sizeof image, 0u, 119u);
        struct nesturbator *nes = load(image, size);
        if (nes != NULL) {
            CHECK_EQ_U64(m119_picture_mismatches(nes), 0u);
            CHECK(memcmp(nes->cart.chr_ram + 2u * 1024u,
                         image + 16u + 8u * INES_PRG_BANK + 9u * 1024u, 16u) == 0);
            nesturbator_destroy(nes);
        }
    }
}

/* PRG, mirroring and the scanline counter are the MMC3's: only the rebuild of
   the pattern pages differs. */
static void test_m119_like_mmc3(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    struct nesturbator__mapper_ops mmc3, tqrom;
    memset(&mmc3, 0, sizeof mmc3);
    memset(&tqrom, 0, sizeof tqrom);
    CHECK(nesturbator__mapper_ops_for(4u, NESTURBATOR_BOARD_DEFAULT, &mmc3) == 1);
    CHECK(nesturbator__mapper_ops_for(119u, NESTURBATOR_BOARD_DEFAULT, &tqrom) == 1);
    CHECK(tqrom.init == mmc3.init);
    CHECK(tqrom.cpu_write == mmc3.cpu_write);
    CHECK(tqrom.ppu_a12 == mmc3.ppu_a12);
    CHECK(tqrom.state == mmc3.state);

    static const struct {
        uint16_t addr;
        uint8_t value;
    } writes[] = {
        {0x8000u, 0x06u}, {0x8001u, 0x05u}, {0x8000u, 0x47u}, {0x8001u, 0x09u},
        {0x8000u, 0x80u}, {0x8001u, 0x44u}, {0xa000u, 0x01u}, {0xa000u, 0x00u},
        {0xa001u, 0x00u}, {0x6000u, 0x11u}, {0xa001u, 0xc0u}, {0xa000u, 0x01u},
    };
    size_t size = m119_image(image, sizeof image, 1u, 4u);
    struct nesturbator *plain = load(image, size);
    size = m119_image(image, sizeof image, 1u, 119u);
    struct nesturbator *nes = load(image, size);
    if (plain == NULL || nes == NULL)
        return;
    for (size_t i = 0u; i < sizeof writes / sizeof writes[0]; ++i) {
        nesturbator__bus_write(plain, writes[i].addr, writes[i].value);
        nesturbator__bus_write(nes, writes[i].addr, writes[i].value);
        unsigned wrong = 0u;
        for (unsigned p = 0u; p < 48u; ++p) {
            if (p >= 16u)
                wrong += nes->map.cpu_r[p] - nes->cart.prg != plain->map.cpu_r[p] - plain->cart.prg
                             ? 1u
                             : 0u;
            else
                wrong += nes->map.cpu_r[p] != NULL || nes->map.cpu_w[p] != NULL ? 1u : 0u;
        }
        CHECK_EQ_U64(wrong, 0u);
        CHECK_EQ_HEX(nt_of(nes), nt_of(plain));
    }
    nesturbator_destroy(plain);
    nesturbator_destroy(nes);
}

/* A state holds the CHR RAM: a peer that only ran the loader gets the copied
   tile and the pages back. */
static void test_m119_state(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    size_t size = m119_image(image, sizeof image, 1u, 4u);
    struct nesturbator *plain = load(image, size);
    size = m119_image(image, sizeof image, 1u, 119u);
    struct nesturbator *source = load(image, size);
    struct nesturbator *peer = load(image, size);
    if (plain == NULL || source == NULL || peer == NULL)
        return;
    const size_t state_size = nesturbator_state_size(source);
    /* The same bytes as mapper 4 have no CHR RAM and no PRG RAM. */
    CHECK_EQ_U64(state_size, nesturbator_state_size(plain) + 8192u);
    nesturbator_destroy(plain);
    if (source->cart.chr_ram == NULL) {
        nesturbator_destroy(source);
        nesturbator_destroy(peer);
        return;
    }
    CHECK_EQ_U64(m119_picture_mismatches(source), 0u);
    /* A byte of the last RAM page, which no register selects here. */
    source->cart.chr_ram[8191] = 0x99u;
    const uint32_t picture = frame_crc(source);

    uint8_t *state = (uint8_t *)malloc(state_size);
    uint8_t *after = (uint8_t *)malloc(state_size);
    uint8_t *peer_after = (uint8_t *)malloc(state_size);
    CHECK(state != NULL && after != NULL && peer_after != NULL);
    if (state != NULL && after != NULL && peer_after != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(source, state, state_size), NESTURBATOR_OK);
        /* A state without the CHR RAM's bytes is too short, and changes nothing. */
        CHECK(st_refused(peer, state, state_size - 8192u, NESTURBATOR_ERR_STATE_SIZE));
        CHECK(st_refused(peer, state, state_size - 1u, NESTURBATOR_ERR_STATE_SIZE));
        CHECK_EQ_U64(peer->cart.chr_ram[2u * 1024u], 0u);
        CHECK_EQ_U64(nesturbator_load_state(peer, state, state_size), NESTURBATOR_OK);
        CHECK(memcmp(peer->cart.chr_ram, source->cart.chr_ram, 8192u) == 0);
        CHECK_EQ_HEX(peer->cart.chr_ram[8191], 0x99u);
        CHECK(peer->map.chr_w[2] == peer->cart.chr_ram + 2u * 1024u);
        for (unsigned i = 0u; i < 3u; ++i) {
            CHECK_EQ_HEX(frame_crc(source), picture);
            CHECK_EQ_HEX(frame_crc(peer), picture);
        }
        CHECK_EQ_U64(nesturbator_save_state(source, after, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(peer, peer_after, state_size), NESTURBATOR_OK);
        CHECK(memcmp(after, peer_after, state_size) == 0);
    }
    free(state);
    free(after);
    free(peer_after);
    nesturbator_destroy(source);
    nesturbator_destroy(peer);
}

/* The control: the same bytes declared as mapper 4 load and run, and must pass
   neither the page rule nor the picture. */
static int negative_m119(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = m119_image(image, sizeof image, 0u, 4u);
    if (size == 0u)
        return 0;
    struct nesturbator *written = load(image, size);
    struct nesturbator *drawn = load(image, size);
    if (written == NULL || drawn == NULL)
        return 0;
    /* Mapper 4 has no CHR RAM: give the page rule somewhere else to point. */
    static uint8_t absent[8192];
    written->cart.chr_ram = absent;
    const unsigned wrong_pages = m119_chr_mismatches(written);
    written->cart.chr_ram = NULL;
    const unsigned wrong_pixels = m119_picture_mismatches(drawn);
    nesturbator_destroy(written);
    nesturbator_destroy(drawn);
    return wrong_pages != 0u && wrong_pixels != 0u && check_failures == 0;
}

static int negative_m37(void)
{
    return negative_multicart(latch_m37_build, &m37_blocks[3], 3u, 0x1bu);
}

static int negative_m47(void)
{
    return negative_multicart(latch_m47_build, &m47_blocks[1], 1u, 0x13u);
}

/* ---- Mapper 69, Sunsoft FME-7 on the default board (NESdev Wiki "Sunsoft
   FME-7"). The tests drive the registers over the bus; every bus call is one
   CPU cycle, which the IRQ counter counts. ---- */

static const uint8_t m69_idle_boot[] = {0x78u, 0x4cu, 0x01u, 0xe0u}; /* SEI; JMP $E001 */

static size_t m69_image(uint8_t *image, size_t cap, uint8_t nes2, uint8_t prg_16k, uint8_t chr_8k)
{
    const struct latch_fixture_spec spec = {
        .mapper = 69u,
        .nes2 = nes2,
        .prg_16k = prg_16k,
        .chr_8k = chr_8k,
        .boot_addr = 0xe000u,
        .boot = m69_idle_boot,
        .boot_len = sizeof m69_idle_boot,
    };
    return latch_fixture_build_spec(image, cap, &spec);
}

/* The command register, then its parameter. */
static void fme7(struct nesturbator *nes, uint8_t command, uint8_t parameter)
{
    nesturbator__bus_write(nes, 0x8000u, command);
    nesturbator__bus_write(nes, 0xa000u, parameter);
}

/* 1 when the eight pages from `first` show 8 KiB PRG ROM bank `bank`, read only. */
static int m69_rom_at(const struct nesturbator *nes, unsigned first, unsigned bank)
{
    for (unsigned i = 0u; i < 8u; ++i)
        if (nes->map.cpu_r[first + i] != nes->cart.prg + ((size_t)bank * 8u + i) * 1024u ||
            nes->map.cpu_w[first + i] != NULL)
            return 0;
    return 1;
}

/* 1 when $6000-$7FFF reads and writes `ram`, or nothing at all when it is NULL. */
static int m69_ram_at(const struct nesturbator *nes, const uint8_t *ram)
{
    for (unsigned i = 0u; i < 8u; ++i) {
        const uint8_t *want = ram != NULL ? ram + i * 1024u : NULL;
        if (nes->map.cpu_r[8u + i] != want || nes->map.cpu_w[8u + i] != want)
            return 0;
    }
    return 1;
}

static void test_m69_banks(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    for (uint8_t nes2 = 0u; nes2 < 2u; ++nes2) {
        /* 128 KiB of PRG is sixteen 8 KiB banks. 256 KiB of CHR makes all eight
           bits of a CHR register count. */
        const size_t size = m69_image(image, sizeof image, nes2, 8u, 32u);
        CHECK(size != 0u);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        /* Every register powers on as zero, an owned choice. */
        for (unsigned first = 8u; first < 40u; first += 8u)
            CHECK(m69_rom_at(nes, first, 0u));
        CHECK(m69_rom_at(nes, 40u, 15u));
        for (unsigned i = 0u; i < 8u; ++i)
            CHECK(nes->map.chr_r[i] == nes->cart.chr && nes->map.chr_w[i] == NULL);
        CHECK_EQ_HEX(nt_of(nes), NT_VERTICAL);

        for (uint8_t i = 0u; i < 8u; ++i)
            fme7(nes, i, (uint8_t)(0x81u + 9u * i));
        for (unsigned i = 0u; i < 8u; ++i)
            CHECK(nes->map.chr_r[i] == nes->cart.chr + (size_t)(0x81u + 9u * i) * 1024u);

        /* A PRG register has six bits: $C5 is bank 5, and $3F wraps to 15. */
        fme7(nes, 9u, 0xc5u);
        fme7(nes, 10u, 0x3fu);
        fme7(nes, 11u, 0x0au);
        CHECK(m69_rom_at(nes, 16u, 5u));
        CHECK(m69_rom_at(nes, 24u, 15u));
        CHECK(m69_rom_at(nes, 32u, 10u));
        CHECK(m69_rom_at(nes, 40u, 15u));
        CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 40u); /* 1 KiB page 40 */

        /* The command has four bits, and the ports repeat through their ranges. */
        nesturbator__bus_write(nes, 0x9fffu, 0xf9u);
        nesturbator__bus_write(nes, 0xbfffu, 0x03u);
        CHECK(m69_rom_at(nes, 16u, 3u));

        static const unsigned mirror[4] = {NT_VERTICAL, NT_HORIZONTAL, NT_PAGE0, NT_PAGE1};
        for (uint8_t value = 0u; value < 4u; ++value) {
            fme7(nes, 12u, (uint8_t)(0xfcu | value));
            CHECK_EQ_HEX(nt_of(nes), mirror[value]);
        }
        /* The console's reset line does not reach the cartridge. */
        CHECK_EQ_U64(nesturbator_reset(nes), NESTURBATOR_OK);
        CHECK(m69_rom_at(nes, 16u, 3u));
        CHECK_EQ_HEX(nt_of(nes), NT_PAGE1);
        nesturbator_destroy(nes);
    }
}

/* Command 8: bit 6 selects RAM over ROM, and bit 7 enables the RAM. */
static void test_m69_low_window(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    for (uint8_t nes2 = 0u; nes2 < 2u; ++nes2) {
        /* The iNES 1 image gets 8 KiB of RAM, the NES 2.0 one declares none. */
        const size_t size = m69_image(image, sizeof image, nes2, 8u, 16u);
        struct nesturbator *nes = load(image, size);
        if (nes == NULL)
            continue;
        CHECK_EQ_U64(nes->cart.prg_ram_size, nes2 != 0u ? 0u : 8192u);
        fme7(nes, 8u, 0x03u);
        CHECK(m69_rom_at(nes, 8u, 3u));
        CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6100u), 24u);
        nesturbator__bus_write(nes, 0x6100u, 0xaau); /* ROM ignores the write */
        CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6100u), 24u);
        fme7(nes, 8u, 0x85u); /* bit 7 alone changes nothing */
        CHECK(m69_rom_at(nes, 8u, 5u));
        fme7(nes, 8u, 0x40u); /* RAM selected but disabled: open bus */
        CHECK(m69_ram_at(nes, NULL));
        fme7(nes, 8u, 0xc0u);
        CHECK(m69_ram_at(nes, nes->cart.prg_ram));
        if (nes->cart.prg_ram != NULL) {
            nesturbator__bus_write(nes, 0x6000u, 0x5au);
            CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6000u), 0x5au);
        }
        fme7(nes, 8u, 0x01u);
        CHECK(m69_rom_at(nes, 8u, 1u));
        nesturbator_destroy(nes);
    }
}

/* Runs `cycles` CPU cycles and returns the mapper's IRQ output. */
static unsigned m69_irq_after(struct nesturbator *nes, unsigned cycles)
{
    for (unsigned i = 0u; i < cycles; ++i)
        (void)nesturbator__bus_read(nes, 0u);
    return nes->mapper.irq;
}

/* Command $D bit 7 counts down once per CPU cycle, bit 0 raises the IRQ on the
   wrap from $0000 to $FFFF, and every write to $D acknowledges it. */
static void test_m69_irq(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = m69_image(image, sizeof image, 0u, 8u, 16u);
    struct nesturbator *nes = load(image, size);
    if (nes == NULL)
        return;
    CHECK_EQ_U64(m69_irq_after(nes, 70000u), 0u); /* nothing counts at power-on */

    fme7(nes, 14u, 0x02u);
    fme7(nes, 15u, 0x01u); /* $0102 */
    fme7(nes, 13u, 0x81u); /* counting starts with the next cycle */
    CHECK_EQ_U64(m69_irq_after(nes, 0x0102u), 0u);
    CHECK_EQ_U64(m69_irq_after(nes, 1u), 1u);
    /* It stays up, and the counter runs on from $FFFF without a reload. */
    CHECK_EQ_U64(m69_irq_after(nes, 10u), 1u);
    nesturbator__bus_write(nes, 0xa000u, 0x81u); /* $FFF4 after this cycle */
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_U64(m69_irq_after(nes, 0xfff4u), 0u);
    CHECK_EQ_U64(m69_irq_after(nes, 1u), 1u);
    fme7(nes, 13u, 0x00u); /* a write that stops everything acknowledges too */
    CHECK_EQ_U64(nes->mapper.irq, 0u);

    /* Output without counting: the counter holds. */
    fme7(nes, 14u, 0x02u);
    fme7(nes, 15u, 0x00u);
    fme7(nes, 13u, 0x01u);
    CHECK_EQ_U64(m69_irq_after(nes, 10u), 0u);
    fme7(nes, 13u, 0x81u);
    CHECK_EQ_U64(m69_irq_after(nes, 2u), 0u);
    CHECK_EQ_U64(m69_irq_after(nes, 1u), 1u);

    /* Counting without output: ten cycles take $0002 to $FFF8. */
    fme7(nes, 13u, 0x00u);
    fme7(nes, 14u, 0x02u);
    fme7(nes, 15u, 0x00u);
    fme7(nes, 13u, 0x80u);
    CHECK_EQ_U64(m69_irq_after(nes, 10u), 0u);
    nesturbator__bus_write(nes, 0xa000u, 0x81u); /* $FFF7 after this cycle */
    CHECK_EQ_U64(m69_irq_after(nes, 0xfff7u), 0u);
    CHECK_EQ_U64(m69_irq_after(nes, 1u), 1u);

    /* A $D write in the cycle that wraps leaves no IRQ, as on FC-GMK. */
    fme7(nes, 13u, 0x00u);
    fme7(nes, 14u, 0x01u);
    fme7(nes, 15u, 0x00u);
    fme7(nes, 13u, 0x81u);
    CHECK_EQ_U64(m69_irq_after(nes, 1u), 0u); /* $0000 */
    nesturbator__bus_write(nes, 0xa000u, 0x81u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_U64(m69_irq_after(nes, 0xffffu), 0u); /* the wrap did happen */
    CHECK_EQ_U64(m69_irq_after(nes, 1u), 1u);
    nesturbator_destroy(nes);
}

/* The 5B ports are not wired on this board: writes to $C000-$FFFF change no
   page, no state and no sound. The twin writes the same bytes to RAM, so both
   have run the same cycles with the same values on the bus. */
static void test_m69_no_audio(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    /* Tone A period, mixer and volume: audible on a 5B. */
    static const uint8_t psg[3][2] = {{0x00u, 0x17u}, {0x07u, 0x3eu}, {0x08u, 0x0cu}};
    const size_t size = m69_image(image, sizeof image, 0u, 8u, 16u);
    struct nesturbator *nes = load(image, size);
    struct nesturbator *twin = load(image, size);
    if (nes == NULL || twin == NULL)
        return;
    for (size_t i = 0u; i < 3u; ++i) {
        nesturbator__bus_write(nes, 0xc000u, psg[i][0]);
        nesturbator__bus_write(nes, i == 2u ? 0xffffu : 0xe000u, psg[i][1]);
        nesturbator__bus_write(twin, 0u, psg[i][0]);
        nesturbator__bus_write(twin, 0u, psg[i][1]);
    }
    nesturbator__bus_write(nes, 0u, 0u);
    nesturbator__bus_write(twin, 0u, 0u);
    CHECK(same_pages(nes, twin));
    for (unsigned i = 0u; i < 3u; ++i) {
        uint32_t audio = 0u, want = 1u;
        CHECK_EQ_U64(st_frame(nes, 0u, NULL, &audio, NULL, NULL), NESTURBATOR_OK);
        CHECK_EQ_U64(st_frame(twin, 0u, NULL, &want, NULL, NULL), NESTURBATOR_OK);
        CHECK_EQ_HEX(audio, want);
    }
    const size_t state_size = nesturbator_state_size(nes);
    uint8_t *state = (uint8_t *)malloc(state_size);
    uint8_t *other = (uint8_t *)malloc(state_size);
    CHECK(state != NULL && other != NULL);
    if (state != NULL && other != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(nes, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(twin, other, state_size), NESTURBATOR_OK);
        CHECK(memcmp(state, other, state_size) == 0);
    }
    free(state);
    free(other);
    nesturbator_destroy(nes);
    nesturbator_destroy(twin);
}

/* A state restores every register: a peer that only ran the loader gets the
   same pages, RAM and pending count, and the two runs stay identical. */
static void test_m69_state(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = m69_image(image, sizeof image, 0u, 8u, 16u);
    struct nesturbator *source = load(image, size);
    struct nesturbator *peer = load(image, size);
    if (source == NULL || peer == NULL)
        return;
    for (uint8_t i = 0u; i < 8u; ++i)
        fme7(source, i, (uint8_t)(0x11u * i + 3u));
    fme7(source, 8u, 0xc0u);
    nesturbator__bus_write(source, 0x6000u, 0x5au);
    fme7(source, 9u, 4u);
    fme7(source, 10u, 5u);
    fme7(source, 11u, 6u);
    fme7(source, 12u, 3u);
    fme7(source, 14u, 0x00u);
    fme7(source, 15u, 0x40u); /* the wrap comes inside the first frame after the load */
    fme7(source, 13u, 0x81u);

    const size_t state_size = nesturbator_state_size(source);
    uint8_t *state = (uint8_t *)malloc(state_size);
    uint8_t *after = (uint8_t *)malloc(state_size);
    uint8_t *peer_after = (uint8_t *)malloc(state_size);
    CHECK(state != NULL && after != NULL && peer_after != NULL);
    if (state != NULL && after != NULL && peer_after != NULL) {
        CHECK_EQ_U64(source->mapper.irq, 0u);
        CHECK_EQ_U64(nesturbator_save_state(source, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(peer, state, state_size), NESTURBATOR_OK);
        CHECK(same_pages(source, peer));
        CHECK(m69_ram_at(peer, peer->cart.prg_ram));
        CHECK(peer->cart.prg_ram != NULL && peer->cart.prg_ram[0] == 0x5au);
        CHECK_EQ_HEX(nt_of(peer), NT_PAGE1);
        for (unsigned i = 0u; i < 3u; ++i) {
            const uint32_t want = frame_crc(source);
            CHECK_EQ_HEX(frame_crc(peer), want);
        }
        CHECK_EQ_U64(source->mapper.irq, 1u);
        CHECK_EQ_U64(peer->mapper.irq, 1u);
        CHECK_EQ_U64(nesturbator_save_state(source, after, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(peer, peer_after, state_size), NESTURBATOR_OK);
        CHECK(memcmp(after, peer_after, state_size) == 0);

        /* The bounded board fields come last: the command, the three PRG banks,
           the mirroring choice and the IRQ control. One past a bound is refused. */
        static const unsigned maxima[6] = {15u, 63u, 63u, 63u, 3u, 0x81u};
        struct nesturbator__state_bound bounds[512];
        const size_t count =
            nesturbator__state_bounds(source, bounds, sizeof bounds / sizeof bounds[0]);
        CHECK(count >= 6u && count <= sizeof bounds / sizeof bounds[0]);
        if (count >= 6u && count <= sizeof bounds / sizeof bounds[0]) {
            for (size_t i = 0u; i < 6u; ++i) {
                const struct nesturbator__state_bound *bound = &bounds[count - 6u + i];
                CHECK_EQ_U64(bound->width, 1u);
                CHECK_EQ_U64(bound->hi, maxima[i]);
                memcpy(peer_after, state, state_size);
                peer_after[bound->offset] = (uint8_t)(maxima[i] + 1u);
                st_recrc(peer_after, state_size);
                CHECK(st_refused(peer, peer_after, state_size, NESTURBATOR_ERR_STATE_INVALID));
            }
            /* Bits 1 to 6 of the IRQ control do not exist, and a pending IRQ
               needs both counting and output. */
            static const uint8_t bad[3] = {0x02u, 0x80u, 0x01u};
            for (size_t i = 0u; i < 3u; ++i) {
                memcpy(peer_after, i == 0u ? state : after, state_size);
                peer_after[bounds[count - 1u].offset] = bad[i];
                st_recrc(peer_after, state_size);
                CHECK(st_refused(peer, peer_after, state_size, NESTURBATOR_ERR_STATE_INVALID));
            }
        }
    }
    free(state);
    free(after);
    free(peer_after);
    nesturbator_destroy(source);
    nesturbator_destroy(peer);
}

/* The state header's board byte keeps the two mapper 69 boards apart. The
   FC-GMK test image also loads on the default board at PAL, so both instances
   hold the same ROM, mapper and submapper. */
static void test_m69_state_board(void)
{
    static uint8_t image[FC_GMK_FIXTURE_IMAGE_SIZE];
    fc_gmk_fixture_make(image);
    nesturbator *plain = st_make_instance();
    nesturbator *gmk = st_make_instance();
    CHECK_EQ_U64(nesturbator_load_cartridge_region(plain, image, sizeof image,
                                                   NESTURBATOR_REGION_PREFERENCE_PAL),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge_board(gmk, image, sizeof image,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_AUTO),
                 NESTURBATOR_OK);
    const size_t state_size = nesturbator_state_size(plain);
    uint8_t *state = state_size != 0u ? (uint8_t *)malloc(state_size) : NULL;
    CHECK(state != NULL);
    if (state != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(plain, state, state_size), NESTURBATOR_OK);
        CHECK(st_refused(gmk, state, state_size, NESTURBATOR_ERR_STATE_CARTRIDGE));
        /* With the region byte made NTSC, the board byte is the one difference
           in identity left; matching it too gets as far as the length. */
        state[23] = (uint8_t)NESTURBATOR_REGION_NTSC;
        st_recrc(state, state_size);
        CHECK(st_refused(gmk, state, state_size, NESTURBATOR_ERR_STATE_CARTRIDGE));
        state[48] = (uint8_t)NESTURBATOR_BOARD_FC_GMK;
        st_recrc(state, state_size);
        CHECK(st_refused(gmk, state, state_size, NESTURBATOR_ERR_STATE_SIZE));
    }
    free(state);
    nesturbator_destroy(plain);
    nesturbator_destroy(gmk);
}

/* The six bits of a PRG register reach the sixty-four banks of 512 KiB, and the
   eight bits of a CHR register the 256 pages of 256 KiB. */
static void test_m69_largest(void)
{
    static uint8_t image[16u + 32u * INES_PRG_BANK + 32u * INES_CHR_BANK];
    const size_t size = m69_image(image, sizeof image, 1u, 32u, 32u);
    CHECK(size != 0u);
    struct nesturbator *nes = load(image, size);
    if (nes == NULL)
        return;
    CHECK(m69_rom_at(nes, 40u, 63u));
    fme7(nes, 9u, 0x3eu);
    fme7(nes, 10u, 0x3fu);
    fme7(nes, 8u, 0x3du);
    CHECK(m69_rom_at(nes, 16u, 62u));
    CHECK(m69_rom_at(nes, 24u, 63u));
    CHECK(m69_rom_at(nes, 8u, 61u));
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), (62u * 8u) & 0xffu);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6100u), (61u * 8u) & 0xffu);
    fme7(nes, 7u, 0xffu);
    CHECK(nes->map.chr_r[7] == nes->cart.chr + 255u * 1024u);
    nesturbator_destroy(nes);
}

/* The owned fixture's picture: CHR page 9 above the IRQ, page 70 below it, and
   four palette bytes read through the banks and the PRG RAM. */
static unsigned m69_picture_mismatches(struct nesturbator *nes)
{
    static const struct {
        unsigned x, y, colour;
    } pixels[] = {
        {0u, 0u, 0x30u}, {1u, 0u, 0x16u},   {4u, 0u, 0x16u},   {5u, 0u, 0x28u},   {0u, 2u, 0x10u},
        {1u, 2u, 0x28u}, {0u, 200u, 0x30u}, {1u, 200u, 0x16u}, {4u, 200u, 0x28u}, {5u, 200u, 0x16u},
    };
    unsigned wrong = 0u;
    for (unsigned i = 0u; i < 10u; ++i)
        run_frame(nes);
    for (size_t i = 0u; i < sizeof pixels / sizeof pixels[0]; ++i)
        wrong += (video[pixels[i].y * NESTURBATOR_WIDTH + pixels[i].x] & 0x3fu) != pixels[i].colour
                     ? 1u
                     : 0u;
    return wrong;
}

static void test_m69_fixture(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = latch_m69_build(image, sizeof image, 0u);
    CHECK(size != 0u);
    struct nesturbator *nes = load(image, size);
    if (nes == NULL)
        return;
    CHECK_EQ_U64(m69_picture_mismatches(nes), 0u);
    nesturbator_destroy(nes);
}

/* The same bytes on an MMC3 take no CPU-cycle IRQ and bank differently. */
static int negative_m69(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = latch_m69_build(image, sizeof image, 0u);
    if (size == 0u)
        return 0;
    declare_mapper(image, 4u);
    struct nesturbator *nes = load(image, size);
    if (nes == NULL)
        return 0;
    const unsigned wrong = m69_picture_mismatches(nes);
    nesturbator_destroy(nes);
    return wrong != 0u && check_failures == 0;
}

int main(int argc, char **argv)
{
    if (argc > 1) {
        int (*control)(void) = NULL;
        if (argc == 3 && strcmp(argv[1], "--negative") == 0) {
            if (strcmp(argv[2], "m71") == 0)
                control = negative_m71;
            else if (strcmp(argv[2], "m118") == 0)
                control = negative_m118;
            else if (strcmp(argv[2], "m37") == 0)
                control = negative_m37;
            else if (strcmp(argv[2], "m47") == 0)
                control = negative_m47;
            else if (strcmp(argv[2], "m119") == 0)
                control = negative_m119;
            else if (strcmp(argv[2], "m69") == 0)
                control = negative_m69;
        }
        if (control == NULL) {
            fprintf(stderr, "usage: core.mapper_boards [--negative m71|m118|m37|m47|m119|m69]\n");
            return 2;
        }
        if (control())
            return 0;
        fprintf(stderr, "negative control %s did not reject the wrong board\n", argv[2]);
        return 1;
    }
    test_m71_banks();
    test_m71_mirroring();
    test_m71_state();
    test_m118_mirroring();
    test_m118_like_mmc3();
    test_m118_state();
    test_multicart_blocks(37u, m37_blocks, 7u);
    test_multicart_gate(37u, m37_blocks, 7u, 3u);
    test_multicart_reset(37u, m37_blocks, 7u, 7u);
    test_multicart_state(latch_m37_build, 0x1bu, 7u);
    test_multicart_blocks(47u, m47_blocks, 1u);
    test_multicart_gate(47u, m47_blocks, 1u, 0u);
    test_multicart_reset(47u, m47_blocks, 1u, 15u);
    test_multicart_state(latch_m47_build, 0x13u, 1u);
    test_m119_chr();
    test_m119_like_mmc3();
    test_m119_state();
    test_m69_banks();
    test_m69_low_window();
    test_m69_irq();
    test_m69_no_audio();
    test_m69_state();
    test_m69_state_board();
    test_m69_largest();
    test_m69_fixture();
    return check_failures != 0;
}
