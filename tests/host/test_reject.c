/* HOST-02: for each refused image the loader answers NESTURBATOR_ERR_CARTRIDGE
 * and the shared reason function gives the sentence a player should read. */
#include <stdint.h>
#include <string.h>

#include "../check.h"
#include "../ines.h"
#include "nesturbator.h"
#include "reject.h"

#define LIST                                                                                       \
    "supported mappers are 0, 1, 2, 3, 4, 5, 7, 9, 11, 23, 33, 37, 47, 66, 69, 71, 79, 87, 118 "   \
    "and 119"
#define GENERIC "malformed or unsupported cartridge (status 7); " LIST
#define FLAGS7 "unrecognised header format in flags 7"
#define DENDY "Dendy timing is not supported"
#define CONFLICT_PAL "region conflict: the header declares NTSC, the region preference is PAL"
#define CONFLICT_NTSC "region conflict: the header declares PAL, the region preference is NTSC"
#define DIRTY "iNES 1 header sets console type or reserved bytes"
#define LENGTH "file length does not match the header sizes"
#define HEADER_SENT                                                                                \
    "not an iNES image: the file is shorter than 16 bytes, above 64 MiB, or lacks the NES magic"
#define RESERVED "NES 2.0 header reserved bytes are not zero"
#define TIMING_STRICT "the strict loader requires NES 2.0 timing byte 12 to be zero"
#define SIZE_FIELD "the NES 2.0 size fields are out of range"
#define CHR_SHAPE "the NES 2.0 CHR RAM field is not supported"
#define M69_RUNNER                                                                                 \
    "this mapper 69 layout needs FC-GMK for its sound at NTSC (--board fc-gmk); a European "       \
    "release plays with Region set to PAL (--region pal)"
#define M69_LIBRETRO                                                                               \
    "this mapper 69 layout needs the core option Cartridge board set to FC-GMK for its NTSC "      \
    "sound (change it and reload); a European release plays with Region preference set to PAL"
#define M69_RAM_RUNNER                                                                             \
    "this mapper 69 header declares PRG RAM, which the FC-GMK board lacks, so no --board or "      \
    "--region choice loads it at NTSC; correct the header"
#define M69_RAM_LIBRETRO                                                                           \
    "this mapper 69 header declares PRG RAM, which the FC-GMK board lacks, so no Cartridge "       \
    "board or Region choice loads it at NTSC; correct the header and reload"
#define GMK_RUNNER                                                                                 \
    "FC-GMK profile refused (status 7); expected NTSC mapper 69/submapper 0, 256 KiB PRG, "        \
    "128 KiB CHR, and no trainer, battery, four-screen or cartridge RAM"
#define GMK_RUNNER_69                                                                              \
    "FC-GMK profile refused (status 7); it needs NTSC 256 KiB PRG, 128 KiB CHR and no RAM or "     \
    "trainer; use the Default board (omit --board) for other mapper 69 games"
#define GMK_69                                                                                     \
    "this mapper 69 load does not fit the FC-GMK profile (256 KiB PRG ROM, 128 KiB CHR ROM, no "   \
    "RAM, NTSC); check the Region preference, or set Cartridge board to Default for other "        \
    "mapper 69 games"
#define GMK_HDR_RUNNER                                                                             \
    "FC-GMK profile refused (status 7); it needs NES 2.0 header bytes 9 and 15 zero and NTSC "     \
    "timing (--region ntsc for a dual-region header); correct the header, or omit --board for "    \
    "another mapper 69 game"
#define GMK_HDR_LIBRETRO                                                                           \
    "this mapper 69 header does not fit FC-GMK: it needs NES 2.0 header bytes 9 and 15 zero and "  \
    "Region preference NTSC for a dual-region header; correct it, or set Cartridge board to "      \
    "Default for another game, and reload"
#define GMK_OTHER                                                                                  \
    "the Cartridge board option FC-GMK accepts only the NTSC FC-GMK profile (mapper 69); set it "  \
    "to Default for other games"

#define AUTO NESTURBATOR_REGION_PREFERENCE_AUTO
#define NTSC NESTURBATOR_REGION_PREFERENCE_NTSC
#define PAL NESTURBATOR_REGION_PREFERENCE_PAL

static uint8_t image[16u + INES_TRAINER_SIZE + 16u * INES_PRG_BANK + 32u * INES_CHR_BANK + 1u];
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
    nesturbator_host_reject_reason_info(&info, board, preference, front, reason, sizeof reason);
    if (status != NESTURBATOR_ERR_CARTRIDGE || diag != NESTURBATOR_OK ||
        info.check == NESTURBATOR_CART_CHECK_OK || strcmp(reason, expected) != 0 ||
        strlen(reason) >= 200u || strstr(reason, "malformed or unsupported") != NULL) {
        fprintf(stderr, "%s:%d: status %d, check %u, reason \"%s\", expected \"%s\"\n", __FILE__,
                line, status, (unsigned)info.check, reason, expected);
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

/* A default-board row whose two fronts name their own controls. */
#define SPLIT_ROW(size, preference, runner, libretro)                                              \
    do {                                                                                           \
        row(__LINE__, size, NESTURBATOR_BOARD_DEFAULT, preference, NESTURBATOR_HOST_RUNNER,        \
            runner);                                                                               \
        row(__LINE__, size, NESTURBATOR_BOARD_DEFAULT, preference, NESTURBATOR_HOST_LIBRETRO,      \
            libretro);                                                                             \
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

/* Distinct refusal causes seen by the cause table. MAPPER_UNSUPPORTED is
   defensive: board_profile_ok admits only mappers 0, 1, 2, 3, 4, 5, 7, 9, 11,
   23, 33, 37, 47, 66, 69, 71, 79, 87, 118 and 119, and nesturbator__mapper_ops_for handles every
   one of those (the FC-GMK board handles only 69), so no image reaches the probe failure. */
static int seen[NESTURBATOR_CART_CHECK_MAPPER_UNSUPPORTED + 1];

/* Asserts one image's exact diagnostic check, that the matching loader
   refuses it, and the sentence that check produces. Records the cause for the
   distinct-coverage check in main. */
static void cause_row(int line, size_t size, enum nesturbator_board board,
                      enum nesturbator_region_preference preference,
                      enum nesturbator_load_mode mode,
                      enum nesturbator_cartridge_check expected_check,
                      const char *expected_sentence)
{
    char reason[256];
    nesturbator_cartridge_check_info info;
    nesturbator_status diag;
    nesturbator_status load;

    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    diag = nesturbator_check_cartridge_image(image, size, board, preference, mode, &info);
    load = mode == NESTURBATOR_LOAD_MODE_STRICT
               ? nesturbator_load_cartridge(inst, image, size)
               : nesturbator_load_cartridge_board(inst, image, size, board, preference);
    memset(reason, 'x', sizeof reason);
    nesturbator_host_reject_reason_info(&info, board, preference, NESTURBATOR_HOST_RUNNER, reason,
                                        sizeof reason);
    if (diag != NESTURBATOR_OK || info.check != (uint32_t)expected_check ||
        load != NESTURBATOR_ERR_CARTRIDGE || strcmp(reason, expected_sentence) != 0 ||
        strstr(reason, "malformed or unsupported") != NULL) {
        fprintf(stderr,
                "%s:%d: diagnostic %d check %u (expected %u), loader %d, reason \"%s\", "
                "expected \"%s\"\n",
                __FILE__, line, (int)diag, (unsigned)info.check, (unsigned)expected_check,
                (int)load, reason, expected_sentence);
        check_failures++;
    }
    if (info.check <= NESTURBATOR_CART_CHECK_MAPPER_UNSUPPORTED)
        seen[info.check] = 1;
}

#define CAUSE_ROW(size, board, preference, mode, expected, sentence)                               \
    cause_row(__LINE__, size, board, preference, mode, expected, sentence)

/* One row per reachable refusal cause: the exact check the diagnostic reports,
   with the loader's status agreeing and the sentence that check produces. */
static void check_causes(void)
{
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0};
    struct ines_spec spec;
    size_t size;

    /* HEADER: a short file and a wrong magic. */
    size = nrom(0u);
    CAUSE_ROW(15u, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_HEADER, HEADER_SENT);
    image[0] = 'X';
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_HEADER, HEADER_SENT);

    /* FLAGS7. */
    size = nrom(0u);
    image[7] = 0x04u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_FLAGS7, FLAGS7);

    /* FOUR_SCREEN. */
    size = nrom(0u);
    image[6] |= 0x08u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_FOUR_SCREEN, "four-screen cartridges are not supported");

    /* MAPPER_RANGE: the mapper 69 shape that needs FC-GMK at NTSC, and mapper
       206, on the default board. */
    size = build(69u, 16u, 16u, 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_MAPPER_RANGE, M69_RUNNER);
    size = build(206u, 1u, 1u, 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_MAPPER_RANGE, "mapper 206 is not supported; " LIST);

    /* NES2_RESERVED: byte 13 and, for the regional loader, byte 12 bits 2-7. */
    size = nrom(1u);
    image[13] = 1u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_NES2_RESERVED, RESERVED);
    size = nrom(1u);
    image[12] = 0x04u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_NES2_RESERVED, RESERVED);

    /* NES2_TIMING_STRICT: the strict loader with a declared NTSC timing. */
    size = nrom(1u);
    image[12] = 1u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_STRICT,
              NESTURBATOR_CART_CHECK_NES2_TIMING_STRICT, TIMING_STRICT);

    /* DENDY. */
    size = nrom(1u);
    image[12] = 3u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_DENDY, DENDY);

    /* REGION_CONFLICT: both directions. */
    size = nrom(1u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, PAL, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_REGION_CONFLICT, CONFLICT_PAL);
    size = nrom(1u);
    image[12] = 1u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, NTSC, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_REGION_CONFLICT, CONFLICT_NTSC);

    /* SIZE_FIELD: the NES 2.0 exponent form with a multiplier that overflows. */
    size = nrom(1u);
    image[4] = 0xfdu;
    image[9] = 0x0fu;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_SIZE_FIELD, SIZE_FIELD);

    /* CHR_RAM_SHAPE: a NES 2.0 CHR size and a CHR RAM field together. */
    size = nrom(1u);
    image[11] = 0x07u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_CHR_RAM_SHAPE, CHR_SHAPE);

    /* INES1_DIRTY: byte 7 low bits and byte 15. */
    size = nrom(0u);
    image[7] |= 1u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_INES1_DIRTY, DIRTY);
    size = nrom(0u);
    image[15] = 1u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_INES1_DIRTY, DIRTY);

    /* FC_GMK_HEADER: a mapper 69 NES 2.0 image with byte 15 set. */
    size = build(69u, 16u, 16u, 1u);
    image[15] = 1u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_FC_GMK, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_FC_GMK_HEADER, GMK_HDR_RUNNER);

    /* FC_GMK_MAPPER: NROM on the FC-GMK board. */
    size = nrom(0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_FC_GMK, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_FC_GMK_MAPPER, GMK_RUNNER);

    /* TRAINER: mapper 5 and mapper 9. */
    memset(&spec, 0, sizeof spec);
    spec.mapper = 5u;
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.trainer = trainer;
    size = ines_build(image, sizeof image, &spec);
    CHECK(size != 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_TRAINER, "mapper 5 trainer is not supported");
    memset(&spec, 0, sizeof spec);
    spec.mapper = 9u;
    spec.prg_16k = 8u;
    spec.chr_8k = 16u;
    spec.trainer = trainer;
    size = ines_build(image, sizeof image, &spec);
    CHECK(size != 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_TRAINER, "mapper 9 trainer is not supported");

    /* PROFILE_MAPPER: mapper 6 has no board row. */
    size = build(6u, 1u, 1u, 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_MAPPER, "mapper 6 is not supported; " LIST);

    /* PROFILE_SUBMAPPER: mapper 5 submapper 1 and mapper 4 submapper 1. */
    size = build(5u, 1u, 1u, 1u);
    image[8] = 0x10u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER, "mapper 5 submapper 1 is not supported");
    size = build(4u, 2u, 1u, 1u);
    image[8] = 0x10u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER,
              "MMC6 (mapper 4, submapper 1) is not supported");

    /* PROFILE_CHR_RAM: mapper 5 with CHR RAM, and mapper 7 with CHR ROM. */
    size = build(5u, 1u, 0u, 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM, "mapper 5 CHR RAM is not supported");
    size = build(7u, 1u, 1u, 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM, "mapper 7 needs CHR RAM");

    /* PROFILE_CHR_SIZE: mapper 5 with a NES 2.0 exponent-form 512-byte CHR. */
    size = build(5u, 8u, 16u, 1u);
    image[5] = 0x24u;
    image[9] = (uint8_t)((image[9] & 0x0fu) | 0xf0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE, "mapper 5 CHR size 512 is not supported");

    /* PROFILE_PRG_SIZE: mapper 5 with PRG 0 and PRG 2,113,536. */
    size = build(5u, 1u, 1u, 0u);
    image[4] = 0u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE, "mapper 5 PRG size 0 is not supported");
    size = build(5u, 1u, 1u, 0u);
    image[4] = 129u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE,
              "mapper 5 PRG size 2113536 is not supported");

    /* PROFILE_RAM: mapper 2 with 8 KiB of declared PRG RAM. */
    memset(&spec, 0, sizeof spec);
    spec.mapper = 2u;
    spec.prg_16k = 2u;
    spec.chr_8k = 1u;
    spec.nes2 = 1u;
    spec.prg_ram_shift = 7u;
    size = ines_build(image, sizeof image, &spec);
    CHECK(size != 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_RAM, "mapper 2 cartridge RAM shape is not supported");

    /* PROFILE_BATTERY: NROM with the battery bit. */
    memset(&spec, 0, sizeof spec);
    spec.mapper = 0u;
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.battery = 1u;
    size = ines_build(image, sizeof image, &spec);
    CHECK(size != 0u);
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_BATTERY,
              "mapper 0 battery-backed RAM is not supported");

    /* PAL_BOARD: mapper 2 submapper 2 and mapper 4 submapper 4 at PAL. */
    size = build(2u, 2u, 0u, 1u);
    image[8] = 0x20u;
    image[11] = 0x07u;
    image[12] = 1u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PAL_BOARD,
              "mapper 2 submapper 2 is not supported with PAL timing");
    size = build(4u, 2u, 1u, 1u);
    image[8] = 0x40u;
    image[12] = 1u;
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PAL_BOARD,
              "mapper 4 submapper 4 is not supported with PAL timing");

    /* FILE_LENGTH: one byte short and one byte long. */
    size = nrom(0u);
    CAUSE_ROW(size - 1u, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_FILE_LENGTH, LENGTH);
    CAUSE_ROW(size + 1u, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_FILE_LENGTH, LENGTH);

    /* The info's size fields saturate rather than wrap: a NES 2.0 exponent-form header that
       declares 4 GiB is refused, and the sentence must not report "PRG size 0" about it. */
    size = build(0u, 1u, 1u, 1u);
    image[4] = 0x80u;                                 /* exponent 32, multiplier 1 => 4 GiB */
    image[9] = (uint8_t)((image[9] & 0xf0u) | 0x0fu); /* exponent form for the PRG size */
    CAUSE_ROW(size, NESTURBATOR_BOARD_DEFAULT, AUTO, NESTURBATOR_LOAD_MODE_REGIONAL,
              NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE,
              "mapper 0 PRG size 4294967295 is not "
              "supported");

    /* The declared mapper is read before the flags-7 refusal, so that info carries it too. */
    size = build(2u, 2u, 1u, 0u);
    image[7] = (uint8_t)((image[7] & 0x0fu) | 0x04u);
    {
        nesturbator_cartridge_check_info info;

        memset(&info, 0, sizeof info);
        info.size = (uint32_t)sizeof info;
        CHECK(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT, AUTO,
                                                NESTURBATOR_LOAD_MODE_REGIONAL,
                                                &info) == NESTURBATOR_OK);
        CHECK(info.check == NESTURBATOR_CART_CHECK_FLAGS7);
        CHECK(info.mapper == 2u);
    }
}

static void check_malformed(void)
{
    size_t size = nrom(0u);

    ROW(15u, AUTO, HEADER_SENT);
    GMK_ROW(15u, AUTO, GMK_RUNNER, GMK_OTHER);
    image[0] = 'X';
    ROW(size, AUTO, HEADER_SENT);
    GMK_ROW(size, AUTO, GMK_RUNNER, GMK_OTHER);
    image[0] = 'N';
    image[7] = 0x04u;
    ROW(size, AUTO, FLAGS7);
    GMK_ROW(size, AUTO, GMK_RUNNER, GMK_OTHER);
    /* An unrecognised format is reported before anything read from the other flags. */
    image[6] |= 0x08u;
    image[7] = 0x0cu;
    ROW(size, AUTO, FLAGS7);

    /* The defensive default: a diagnostic that reports OK has no refusal to name. */
    {
        char reason[256];
        nesturbator_cartridge_check_info info;

        memset(&info, 0, sizeof info);
        info.size = (uint32_t)sizeof info;
        info.check = NESTURBATOR_CART_CHECK_OK;
        nesturbator_host_reject_reason_info(&info, NESTURBATOR_BOARD_DEFAULT, AUTO,
                                            NESTURBATOR_HOST_RUNNER, reason, sizeof reason);
        CHECK(strcmp(reason, GENERIC) == 0);
    }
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
    /* Mapper 69 on the default board: 256 KiB PRG, 128 KiB CHR and no battery
       is refused at NTSC only, and both hints name the Region choice (D-01). */
    size = build(69u, 16u, 16u, 0u);
    SPLIT_ROW(size, AUTO, M69_RUNNER, M69_LIBRETRO);
    SPLIT_ROW(size, NTSC, M69_RUNNER, M69_LIBRETRO);
    expect_load(size, PAL);
    size = build(69u, 16u, 16u, 1u);
    SPLIT_ROW(size, AUTO, M69_RUNNER, M69_LIBRETRO);
    image[12] = 1u;
    expect_load(size, AUTO);
    /* A NES 2.0 header that declares work RAM on that shape fits neither board at NTSC, so
       neither board's refusal may send the player to the other. */
    size = build(69u, 16u, 16u, 1u);
    image[10] = 0x07u; /* 8 KiB of work RAM */
    SPLIT_ROW(size, AUTO, M69_RAM_RUNNER, M69_RAM_LIBRETRO);
    SPLIT_ROW(size, NTSC, M69_RAM_RUNNER, M69_RAM_LIBRETRO);
    GMK_ROW(size, AUTO, M69_RAM_RUNNER, M69_RAM_LIBRETRO);
    GMK_ROW(size, NTSC, M69_RAM_RUNNER, M69_RAM_LIBRETRO);
    /* Any other shape with work RAM is still sent to the Default board, which loads it. */
    size = build(69u, 8u, 16u, 1u);
    image[10] = 0x07u;
    GMK_ROW(size, AUTO, GMK_RUNNER_69, GMK_69);
    expect_load(size, AUTO);
    size = build(69u, 8u, 16u, 0u);
    expect_load(size, AUTO);
    size = build(69u, 8u, 32u, 0u);
    expect_load(size, AUTO);
    size = build(69u, 8u, 16u, 1u);
    image[10] = 0x08u; /* 16 KiB of work RAM */
    ROW(size, AUTO, "mapper 69 cartridge RAM shape is not supported");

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
    ROW(size, AUTO, "mapper 5 CHR size 512 is not supported");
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

    /* Mapper 118 takes the MMC3 shapes up to 128 KiB of CHR ROM, submapper 0;
       CHR RAM, more CHR, a trainer and another submapper are each named. */
    size = build(118u, 8u, 16u, 0u);
    expect_load(size, AUTO);
    expect_load(size, PAL);
    size = build(118u, 8u, 32u, 0u);
    ROW(size, AUTO, "mapper 118 CHR size 262144 is not supported");
    size = build(118u, 8u, 0u, 0u);
    ROW(size, AUTO, "mapper 118 CHR RAM is not supported");
    size = build(118u, 8u, 16u, 1u);
    image[8] = 0x40u; /* submapper 4 */
    ROW(size, AUTO, "mapper 118 submapper 4 is not supported");
    {
        static const uint8_t trainer[INES_TRAINER_SIZE] = {0};
        struct ines_spec spec118 = {0};
        spec118.mapper = 118u;
        spec118.prg_16k = 8u;
        spec118.chr_8k = 16u;
        spec118.trainer = trainer;
        size = ines_build(image, sizeof image, &spec118);
        CHECK(size != 0u);
    }
    ROW(size, AUTO, "mapper 118 trainer is not supported");

    /* Mapper 119 takes CHR ROM of up to 64 KiB with CHR RAM beside it, which a
       NES 2.0 header must declare as 8 KiB. */
    size = build(119u, 8u, 8u, 0u);
    expect_load(size, AUTO);
    expect_load(size, PAL);
    size = build(119u, 8u, 8u, 1u);
    image[11] = 0x07u; /* 8 KiB of CHR RAM */
    expect_load(size, AUTO);
    size = build(119u, 8u, 8u, 1u);
    ROW(size, AUTO, "mapper 119 needs CHR RAM");
    image[11] = 0x08u; /* 16 KiB */
    ROW(size, AUTO, "the NES 2.0 CHR RAM field is not supported");
    size = build(119u, 8u, 16u, 0u);
    ROW(size, AUTO, "mapper 119 CHR size 131072 is not supported");
    size = build(119u, 8u, 0u, 0u);
    ROW(size, AUTO, "mapper 119 CHR size 0 is not supported");
    size = build(119u, 1u, 8u, 0u);
    ROW(size, AUTO, "mapper 119 PRG size 16384 is not supported");
    size = build(119u, 8u, 8u, 0u);
    image[6] |= 0x02u;
    ROW(size, AUTO, "mapper 119 battery-backed RAM is not supported");
    size = build(119u, 8u, 8u, 1u);
    image[11] = 0x07u;
    image[10] = 0x07u; /* 8 KiB of work RAM */
    ROW(size, AUTO, "mapper 119 cartridge RAM shape is not supported");
    size = build(119u, 8u, 8u, 1u);
    image[11] = 0x07u;
    image[8] = 0x10u; /* submapper 1 */
    ROW(size, AUTO, "mapper 119 submapper 1 is not supported");
    {
        static const uint8_t trainer[INES_TRAINER_SIZE] = {0};
        struct ines_spec spec119 = {0};
        spec119.mapper = 119u;
        spec119.prg_16k = 8u;
        spec119.chr_8k = 8u;
        spec119.trainer = trainer;
        size = ines_build(image, sizeof image, &spec119);
        CHECK(size != 0u);
    }
    ROW(size, AUTO, "mapper 119 trainer is not supported");

    /* Mapper 37 takes one shape, 256 KiB of PRG and of CHR ROM, at both timings;
       everything else is named. */
    size = build(37u, 16u, 32u, 0u);
    expect_load(size, AUTO);
    expect_load(size, PAL);
    size = build(37u, 8u, 32u, 0u);
    ROW(size, AUTO, "mapper 37 PRG size 131072 is not supported");
    size = build(37u, 16u, 16u, 0u);
    ROW(size, AUTO, "mapper 37 CHR size 131072 is not supported");
    size = build(37u, 16u, 0u, 0u);
    ROW(size, AUTO, "mapper 37 CHR RAM is not supported");
    size = build(37u, 16u, 32u, 0u);
    image[6] |= 0x02u;
    ROW(size, AUTO, "mapper 37 battery-backed RAM is not supported");
    size = build(37u, 16u, 32u, 1u);
    image[10] = 0x07u; /* 8 KiB of work RAM */
    ROW(size, AUTO, "mapper 37 cartridge RAM shape is not supported");
    size = build(37u, 16u, 32u, 1u);
    image[8] = 0x10u; /* submapper 1 */
    ROW(size, AUTO, "mapper 37 submapper 1 is not supported");
    {
        static const uint8_t trainer[INES_TRAINER_SIZE] = {0};
        struct ines_spec spec37 = {0};
        spec37.mapper = 37u;
        spec37.prg_16k = 16u;
        spec37.chr_8k = 32u;
        spec37.trainer = trainer;
        size = ines_build(image, sizeof image, &spec37);
        CHECK(size != 0u);
    }
    ROW(size, AUTO, "mapper 37 trainer is not supported");

    /* Mapper 47 takes the same shape, at NTSC only. */
    size = build(47u, 16u, 32u, 0u);
    expect_load(size, AUTO);
    ROW(size, PAL, "mapper 47 is not supported with PAL timing");
    size = build(47u, 8u, 32u, 0u);
    ROW(size, AUTO, "mapper 47 PRG size 131072 is not supported");
    size = build(47u, 16u, 16u, 0u);
    ROW(size, AUTO, "mapper 47 CHR size 131072 is not supported");

    /* A listed mapper with a layout its board refuses names the battery rule. */
    size = nrom(0u);
    image[6] |= 0x02u;
    ROW(size, AUTO, "mapper 0 battery-backed RAM is not supported");

    spec.mapper = 69u;
    spec.prg_16k = 16u;
    spec.chr_8k = 16u;
    {
        static const uint8_t trainer[INES_TRAINER_SIZE] = {0};
        spec.trainer = trainer;
        size = ines_build(image, sizeof image, &spec);
    }
    CHECK(size != 0u);
    GMK_ROW(size, AUTO, GMK_RUNNER_69, GMK_69);
    ROW(size, AUTO, "mapper 69 trainer is not supported");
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
       geometry rows remain: the board profile names the PRG size. */
    size = build(9u, 2u, 16u, 1u);
    image[12] = 1u;
    ROW(size, AUTO, "mapper 9 PRG size 32768 is not supported");
    size = build(9u, 2u, 16u, 0u);
    ROW(size, PAL, "mapper 9 PRG size 32768 is not supported");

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
    /* The exponent-form PRG field is a 3-byte size, so the PRG size is refused. */
    image[9] = 0x0fu;
    ROW(size, AUTO, "mapper 0 PRG size 3 is not supported");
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
    check_causes();
    /* Every reachable cause has a row, and the defensive value never appears. */
    for (int cause = 1; cause <= NESTURBATOR_CART_CHECK_FILE_LENGTH; ++cause) {
        if (seen[cause] != 1) {
            fprintf(stderr, "refusal cause %d has no row\n", cause);
            check_failures++;
        }
    }
    if (seen[NESTURBATOR_CART_CHECK_MAPPER_UNSUPPORTED] != 0) {
        fprintf(stderr, "MAPPER_UNSUPPORTED is defensive but was seen\n");
        check_failures++;
    }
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
