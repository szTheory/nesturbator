/* HOST-02: for each refused image the loader answers NESTURBATOR_ERR_CARTRIDGE
 * and the shared reason function gives the sentence a player should read. */
#include <stdint.h>
#include <string.h>

#include "../check.h"
#include "../ines.h"
#include "nesturbator.h"
#include "reject.h"

#define LIST "supported mappers are 0, 1, 2, 3, 4, 5, 7 and 9"
#define GENERIC "malformed or unsupported cartridge (status 7); " LIST
#define FLAGS7 "unrecognised header format in flags 7"
#define DENDY "Dendy timing is not supported"
#define CONFLICT_PAL "region conflict: the header declares NTSC, the region preference is PAL"
#define CONFLICT_NTSC "region conflict: the header declares PAL, the region preference is NTSC"
#define DIRTY "iNES 1 header sets console type or reserved bytes"
#define LENGTH "file length does not match the header sizes"
#define GMK_RUNNER                                                                                 \
    "FC-GMK profile refused (status 7); expected NTSC mapper 69/submapper 0, 256 KiB PRG, "        \
    "128 KiB CHR, and no trainer, battery, four-screen or cartridge RAM"
#define GMK_69                                                                                     \
    "this mapper 69 load does not fit the FC-GMK profile (256 KiB PRG ROM, 128 KiB CHR ROM, no "   \
    "RAM, NTSC); check the cartridge and the Region preference"
#define GMK_OTHER                                                                                  \
    "the Cartridge board option FC-GMK accepts only the NTSC FC-GMK profile (mapper 69); set it "  \
    "to Default for other games"

#define AUTO NESTURBATOR_REGION_PREFERENCE_AUTO
#define NTSC NESTURBATOR_REGION_PREFERENCE_NTSC
#define PAL NESTURBATOR_REGION_PREFERENCE_PAL

static uint8_t image[16u + INES_TRAINER_SIZE + 16u * INES_PRG_BANK + 16u * INES_CHR_BANK + 1u];
static nesturbator *inst;

static void row(int line, size_t size, enum nesturbator_board board,
                enum nesturbator_region_preference preference, enum nesturbator_host_front front,
                const char *expected)
{
    char reason[256];
    nesturbator_cartridge_check_info info;
    int status = (int)nesturbator_load_cartridge_board(inst, image, size, board, preference);
    int diag;

    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    diag = (int)nesturbator_check_cartridge_image(image, size, board, preference,
                                                  NESTURBATOR_LOAD_MODE_REGIONAL, &info);
    memset(reason, 'x', sizeof reason);
    nesturbator_host_reject_reason(image, size, board, preference, front, reason, sizeof reason);
    if (status != NESTURBATOR_ERR_CARTRIDGE || strcmp(reason, expected) != 0 ||
        strlen(reason) >= 200u) {
        fprintf(stderr, "%s:%d: status %d, reason \"%s\", expected \"%s\"\n", __FILE__, line,
                status, reason, expected);
        check_failures++;
    }
    if (diag != NESTURBATOR_OK || info.check == NESTURBATOR_CART_CHECK_OK) {
        fprintf(stderr, "%s:%d: diagnostic status %d, check %u\n", __FILE__, line, diag,
                (unsigned)info.check);
        check_failures++;
    }
}

/* A default-board row; the sentence is the same on both fronts. */
#define ROW(size, preference, expected)                                                            \
    do {                                                                                           \
        row(__LINE__, size, NESTURBATOR_BOARD_DEFAULT, preference, NESTURBATOR_HOST_RUNNER,        \
            expected);                                                                             \
        row(__LINE__, size, NESTURBATOR_BOARD_DEFAULT, preference, NESTURBATOR_HOST_LIBRETRO,      \
            expected);                                                                             \
    } while (0)

/* A positive row: the image loads through the real loader. */
static void expect_load(size_t size, enum nesturbator_region_preference preference)
{
    CHECK_EQ_U64(
        nesturbator_load_cartridge_board(inst, image, size, NESTURBATOR_BOARD_DEFAULT, preference),
        NESTURBATOR_OK);
}

/* An FC-GMK board row: each front has its own sentence. */
#define GMK_ROW(size, preference, runner, libretro)                                                \
    do {                                                                                           \
        row(__LINE__, size, NESTURBATOR_BOARD_FC_GMK, preference, NESTURBATOR_HOST_RUNNER,         \
            runner);                                                                               \
        row(__LINE__, size, NESTURBATOR_BOARD_FC_GMK, preference, NESTURBATOR_HOST_LIBRETRO,       \
            libretro);                                                                             \
    } while (0)

/* Builds into image and returns the size. */
static size_t build(uint16_t mapper, uint8_t prg_16k, uint8_t chr_8k, uint8_t nes2)
{
    struct ines_spec spec = {0};
    size_t size;

    spec.mapper = mapper;
    spec.prg_16k = prg_16k;
    spec.chr_8k = chr_8k;
    spec.nes2 = nes2;
    memset(image, 0, sizeof image);
    size = ines_build(image, sizeof image, &spec);
    CHECK(size != 0u);
    return size;
}

static size_t nrom(uint8_t nes2)
{
    return build(0u, 1u, 1u, nes2);
}

static void check_malformed(void)
{
    size_t size = nrom(0u);

    ROW(15u, AUTO, GENERIC);
    GMK_ROW(15u, AUTO, GENERIC, GENERIC);
    image[0] = 'X';
    ROW(size, AUTO, GENERIC);
    GMK_ROW(size, AUTO, GENERIC, GENERIC);
    image[0] = 'N';
    image[7] = 0x04u;
    ROW(size, AUTO, FLAGS7);
    GMK_ROW(size, AUTO, GENERIC, GENERIC);
    /* An unrecognised format is reported before anything read from the other flags. */
    image[6] |= 0x08u;
    image[7] = 0x0cu;
    ROW(size, AUTO, FLAGS7);
}

static void check_boards(void)
{
    struct ines_spec spec = {0};
    size_t size = nrom(0u);

    image[6] |= 0x08u;
    ROW(size, AUTO, "four-screen cartridges are not supported");
    /* The diagnostic names the cause and still carries the declared mapper. */
    {
        nesturbator_cartridge_check_info info;

        memset(&info, 0, sizeof info);
        info.size = (uint32_t)sizeof info;
        CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT, AUTO,
                                                       NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(info.check, NESTURBATOR_CART_CHECK_FOUR_SCREEN);
        CHECK_EQ_U64(info.mapper, 0u);
    }
    size = build(4u, 2u, 1u, 1u);
    image[8] = 0x10u;
    ROW(size, AUTO, "MMC6 (mapper 4, submapper 1) is not supported");
    size = build(69u, 16u, 16u, 0u);
    row(__LINE__, size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_HOST_RUNNER,
        "mapper 69 is not supported by default; for the NTSC FC-GMK profile use --board fc-gmk");
    row(__LINE__, size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_HOST_LIBRETRO,
        "this is mapper 69; it may load with the core option Cartridge board set to FC-GMK; change "
        "it and reload");

    /* Mapper 5: the bounded MMC5 profile. Both header forms load; every named
       refusal the header alone can establish has its own sentence. */
    size = build(5u, 1u, 1u, 0u);
    expect_load(size, AUTO);
    size = build(5u, 1u, 1u, 1u);
    expect_load(size, AUTO);
    size = build(5u, 1u, 1u, 1u);
    image[8] = 0x10u; /* submapper 1 */
    ROW(size, AUTO, "mapper 5 submapper 1 is not supported");
    size = build(5u, 1u, 0u, 0u); /* an iNES 1 CHR count of zero is CHR RAM */
    ROW(size, AUTO, "mapper 5 CHR RAM is not supported");
    {
        static const uint8_t trainer[INES_TRAINER_SIZE] = {0};
        struct ines_spec spec5 = {0};
        spec5.mapper = 5u;
        spec5.prg_16k = 1u;
        spec5.chr_8k = 1u;
        spec5.trainer = trainer;
        size = ines_build(image, sizeof image, &spec5);
        CHECK(size != 0u);
    }
    ROW(size, AUTO, "mapper 5 trainer is not supported");
    size = build(5u, 1u, 1u, 0u);
    image[4] = 0u; /* PRG size zero */
    ROW(size, AUTO, "mapper 5 PRG size 0 is not supported");
    size = build(5u, 1u, 1u, 0u);
    image[4] = 129u; /* 129 * 16 KiB = 2,113,536 bytes, above 2 MiB */
    ROW(size, AUTO, "mapper 5 PRG size 2113536 is not supported");
    size = build(5u, 8u, 16u, 1u);
    image[5] = 0x24u; /* NES 2.0 exponent form: 2^9 = 512-byte CHR */
    image[9] = (uint8_t)((image[9] & 0x0fu) | 0xf0u);
    ROW(size, AUTO, GENERIC); /* the header cannot name the computed size */
    size = build(5u, 8u, 16u, 0u);
    image[6] |= 0x02u; /* battery-backed 8 KiB PRG RAM */
    expect_load(size, AUTO);
    size = build(5u, 8u, 16u, 0u); /* 8 KiB work PRG RAM */
    expect_load(size, AUTO);
    size = build(5u, 8u, 16u, 0u);
    expect_load(size, PAL);
    /* A valid PAL 5/0 image is never described as a mapper-5 PAL refusal. */
    {
        char reason[256];
        nesturbator_host_reject_reason(image, size, NESTURBATOR_BOARD_DEFAULT, PAL,
                                       NESTURBATOR_HOST_RUNNER, reason, sizeof reason);
        CHECK(strstr(reason, "mapper 5 is not supported with PAL timing") == NULL);
    }
    /* A PAL mapper-5 image outside the profile still names the submapper.
       Timing "either" keeps the explicit PAL choice free of a region conflict. */
    size = build(5u, 8u, 16u, 1u);
    image[8] = 0x10u; /* submapper 1 */
    image[12] = 2u;
    ROW(size, PAL, "mapper 5 submapper 1 is not supported");

    /* A listed mapper with a layout its board refuses stays generic. */
    size = nrom(0u);
    image[6] |= 0x02u;
    ROW(size, AUTO, GENERIC);

    spec.mapper = 69u;
    spec.prg_16k = 16u;
    spec.chr_8k = 16u;
    {
        static const uint8_t trainer[INES_TRAINER_SIZE] = {0};
        spec.trainer = trainer;
        size = ines_build(image, sizeof image, &spec);
    }
    CHECK(size != 0u);
    GMK_ROW(size, AUTO, GMK_RUNNER, GMK_69);
    size = nrom(0u);
    GMK_ROW(size, AUTO, GMK_RUNNER, GMK_OTHER);
}

static void check_timing(void)
{
    size_t size = nrom(1u);

    image[12] = 3u;
    ROW(size, AUTO, DENDY);
    image[12] = 0u;
    ROW(size, PAL, CONFLICT_PAL);
    image[12] = 1u;
    ROW(size, NTSC, CONFLICT_NTSC);

    size = nrom(0u);
    image[9] = 1u;
    ROW(size, AUTO, DIRTY);
    image[9] = 0u;
    image[15] = 1u;
    ROW(size, AUTO, DIRTY);
    image[15] = 0u;
    image[7] |= 0x01u;
    ROW(size, AUTO, DIRTY);

    /* A valid-geometry mapper 9 image now loads under PAL, so only the wrong
       geometry rows remain: the board profile refuses them generically. */
    size = build(9u, 2u, 16u, 1u);
    image[12] = 1u;
    ROW(size, AUTO, GENERIC);
    size = build(9u, 2u, 16u, 0u);
    ROW(size, PAL, GENERIC);

    /* PAL timing is the reason only when the same image loads with NTSC timing. */
    size = build(2u, 2u, 0u, 1u);
    image[8] = 0x20u;
    image[11] = 7u; /* 8 KiB of CHR RAM */
    image[12] = 1u;
    ROW(size, AUTO, "mapper 2 submapper 2 is not supported with PAL timing");
    size = build(4u, 2u, 1u, 1u);
    image[8] = 0x40u;
    image[12] = 1u;
    ROW(size, AUTO, "mapper 4 submapper 4 is not supported with PAL timing");
}

static void check_length(void)
{
    size_t size = nrom(0u);

    ROW(size - 1u, AUTO, LENGTH);
    ROW(size + 1u, AUTO, LENGTH);
    size = nrom(1u);
    ROW(size - 1u, AUTO, LENGTH);
    /* NES 2.0 exponent-form sizes are not recomputed, so these stay generic. */
    image[9] = 0x0fu;
    ROW(size, AUTO, GENERIC);
}

int main(void)
{
    const nesturbator_config template_config = NESTURBATOR_CONFIG_INIT;
    size_t size;

    CHECK_EQ_U64(nesturbator_create(&template_config, &inst), NESTURBATOR_OK);
    if (inst == NULL)
        CHECK_DONE();
    check_malformed();
    check_boards();
    check_timing();
    check_length();
    /* Positive control: the builder's plain NROM image loads, and the
       diagnostic agrees that the regional loader accepts it. */
    size = nrom(0u);
    CHECK_EQ_U64(
        nesturbator_load_cartridge_board(inst, image, size, NESTURBATOR_BOARD_DEFAULT, AUTO),
        NESTURBATOR_OK);
    {
        nesturbator_cartridge_check_info info;

        memset(&info, 0, sizeof info);
        info.size = (uint32_t)sizeof info;
        CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT, AUTO,
                                                       NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(info.check, NESTURBATOR_CART_CHECK_OK);
        CHECK_EQ_U64(info.mapper, 0u);
        CHECK_EQ_U64(info.prg_size, 16384u);
        CHECK_EQ_U64(info.chr_size, 8192u);
    }
    nesturbator_destroy(inst);
    CHECK_DONE();
}
