/* REG-02/REG-03: the shared region choice. The first table pins the base-name
 * matcher, the second the ordered choice, and the third that the choice agrees
 * with the loader's own region resolution and refusals. */
#include <stdint.h>
#include <string.h>

#include "../check.h"
#include "../ines.h"
#include "nesturbator.h"
#include "region.h"

#define AUTO NESTURBATOR_REGION_PREFERENCE_AUTO
#define NTSC NESTURBATOR_REGION_PREFERENCE_NTSC
#define PAL NESTURBATOR_REGION_PREFERENCE_PAL

static uint8_t image[16u + 8u * INES_PRG_BANK + 16u * INES_CHR_BANK];

static void name_row(int line, const char *path, int expected)
{
    int got = nesturbator_host_region_name_is_pal(path);

    if (got != expected) {
        fprintf(stderr, "%s:%d: name_is_pal(%s) = %d, expected %d\n", __FILE__, line,
                path != NULL ? path : "(null)", got, expected);
        check_failures++;
    }
}

#define NAME(path, expected) name_row(__LINE__, path, expected)

static void choice_row(int line, enum nesturbator_region_preference preference,
                       enum nesturbator_board board, const uint8_t *bytes, size_t size,
                       const char *name, enum nesturbator_region_preference want_preference,
                       enum nesturbator_host_region_source want_source)
{
    struct nesturbator_host_region_choice choice =
        nesturbator_host_region_choose(preference, board, bytes, size, name);

    if (choice.preference != want_preference || choice.source != want_source) {
        fprintf(stderr,
                "%s:%d: choose(%d, %d, %s) = preference %d, source %d; expected "
                "preference %d, source %d\n",
                __FILE__, line, (int)preference, (int)board, name != NULL ? name : "(null)",
                (int)choice.preference, (int)choice.source, (int)want_preference, (int)want_source);
        check_failures++;
    }
}

#define CHOICE(preference, board, bytes, size, name, want_preference, want_source)                 \
    choice_row(__LINE__, preference, board, bytes, size, name, want_preference, want_source)

/* Builds a mapper 0 image into image and returns its size. timing is written to
 * NES 2.0 byte 12; legacy iNES keeps it zero. */
static size_t build_image(uint8_t nes2, uint8_t timing)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0x80u}; /* JMP $8000 */
    struct ines_spec spec;
    size_t size;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.nes2 = nes2;
    spec.prg_code = jump;
    spec.prg_code_len = sizeof jump;
    spec.reset_vector = 0x8000u;
    size = ines_build(image, sizeof image, &spec);
    if (size != 0u)
        image[12] = timing;
    return size;
}

/* Builds the mapper 9 geometry the loader admits (128 KiB PRG and CHR ROM). */
static size_t build_mmc2(void)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0xe0u}; /* JMP $E000 */
    struct ines_segment segment;
    struct ines_spec spec;

    segment.prg_offset = 8u * INES_PRG_BANK - INES_CHR_BANK;
    segment.bytes = jump;
    segment.len = sizeof jump;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 9u;
    spec.prg_16k = 8u;
    spec.chr_8k = 16u;
    spec.segments = &segment;
    spec.segment_count = 1u;
    spec.reset_vector = 0xe000u;
    return ines_build(image, sizeof image, &spec);
}

/* The drift guard: the loader resolves the helper's preference to the expected
 * region, or refuses it, exactly as the choice promised. */
static void agreement_row(int line, size_t size, const char *name, int want_pal, int want_refused)
{
    struct nesturbator_host_region_choice choice =
        nesturbator_host_region_choose(AUTO, NESTURBATOR_BOARD_DEFAULT, image, size, name);
    const nesturbator_config config = NESTURBATOR_CONFIG_INIT;
    nesturbator *inst = NULL;
    nesturbator_status status = nesturbator_create(&config, &inst);

    if (status != NESTURBATOR_OK || inst == NULL) {
        fprintf(stderr, "%s:%d: cannot create the instance (status %d)\n", __FILE__, line,
                (int)status);
        check_failures++;
        nesturbator_destroy(inst);
        return;
    }
    status = nesturbator_load_cartridge_region(inst, image, size, choice.preference);
    if (want_refused) {
        if (status != NESTURBATOR_ERR_CARTRIDGE) {
            fprintf(stderr, "%s:%d: expected a refusal with preference %d, got status %d\n",
                    __FILE__, line, (int)choice.preference, (int)status);
            check_failures++;
        }
    } else if (status != NESTURBATOR_OK ||
               (nesturbator_get_region(inst) == NESTURBATOR_REGION_PAL) != (want_pal != 0)) {
        fprintf(stderr, "%s:%d: preference %d gave status %d and region %d; expected region %s\n",
                __FILE__, line, (int)choice.preference, (int)status,
                (int)nesturbator_get_region(inst), want_pal ? "PAL" : "NTSC");
        check_failures++;
    }
    nesturbator_destroy(inst);
}

#define AGREEMENT(size, name, want_pal, want_refused)                                              \
    agreement_row(__LINE__, size, name, want_pal, want_refused)

int main(void)
{
    static const char *const pal_names[] = {
        "Europe",      "Australia", "France", "Germany", "Italy",
        "Netherlands", "Spain",     "Sweden", "PAL",     "E"};
    char buffer[128];
    size_t legacy, timing0, timing1, timing2, timing3, mmc2;
    uint8_t bad_magic[16];
    const char *notice;

    /* Table 1: the base-name matcher. */
    for (size_t i = 0u; i < sizeof pal_names / sizeof pal_names[0]; ++i) {
        snprintf(buffer, sizeof buffer, "Game (%s).nes", pal_names[i]);
        NAME(buffer, 1);
    }
    NAME("Game (Europe, Australia).nes", 1);
    NAME("Game (PAL).nes", 1);
    NAME("Game (E).nes", 1);
    NAME("Game (Europe) (En,Fr,De).nes", 1);
    NAME("Game (En,Fr,De) (Europe).nes", 1);
    NAME("Game (Europe) (USA).nes", 1);
    NAME("game (europe).nes", 1);
    NAME("Game ( Europe ).nes", 1);
    NAME("Game (USA, Europe).nes", 0);
    NAME("Game (World).nes", 0);
    NAME("Game (Japan, Europe).nes", 0);
    NAME("Game (En,Fr,De).nes", 0);
    NAME("Game (EU).nes", 0);
    NAME("Game (United Kingdom).nes", 0);
    NAME("Game (Unl).nes", 0);
    NAME("/roms/Europe/Game.nes", 0);
    NAME("/roms/Europe/Game (Europe).nes", 1);
    NAME("C:\\roms\\Europe\\Game (Europe).nes", 1);
    NAME("Game (Europe)", 1);
    /* A dot in the title before the region group is not an extension. */
    NAME("Super Mario Bros. (Europe)", 1);
    NAME("Super Mario Bros. (Europe).nes", 1);
    NAME("Game (Rev 1.1) (Europe)", 1);
    NAME("Game (Rev 1.1) (Europe).nes", 1);
    NAME("Game.nes", 0);
    NAME("Game (Europe).", 1);
    NAME(".nes", 0);
    NAME("", 0);
    NAME(NULL, 0);
    NAME("Game (Europe.nes", 0);
    NAME("Jeu \xc3\x89urope.nes", 0);
    NAME("Jeu (Europe) \xc3\x89.nes", 1);

    /* Table 2: the ordered choice. */
    legacy = build_image(0u, 0u);
    CHECK(legacy != 0u);
    CHOICE(NTSC, NESTURBATOR_BOARD_DEFAULT, image, legacy, "Game (Europe).nes", NTSC,
           NESTURBATOR_HOST_REGION_OPTION);
    CHOICE(PAL, NESTURBATOR_BOARD_DEFAULT, image, legacy, "Game.nes", PAL,
           NESTURBATOR_HOST_REGION_OPTION);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, image, legacy, "Game (Europe).nes", PAL,
           NESTURBATOR_HOST_REGION_NAME);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, image, legacy, "Game.nes", AUTO,
           NESTURBATOR_HOST_REGION_DEFAULT);
    timing0 = build_image(1u, 0u);
    CHECK(timing0 != 0u);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, image, timing0, "Game (Europe).nes", AUTO,
           NESTURBATOR_HOST_REGION_HEADER);
    timing1 = build_image(1u, 1u);
    CHECK(timing1 != 0u);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, image, timing1, "Game (Europe).nes", AUTO,
           NESTURBATOR_HOST_REGION_HEADER);
    timing2 = build_image(1u, 2u);
    CHECK(timing2 != 0u);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, image, timing2, "Game (Europe).nes", PAL,
           NESTURBATOR_HOST_REGION_NAME);
    timing3 = build_image(1u, 3u);
    CHECK(timing3 != 0u);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, image, timing3, "Game (Europe).nes", PAL,
           NESTURBATOR_HOST_REGION_NAME);
    CHOICE(AUTO, NESTURBATOR_BOARD_FC_GMK, image, timing2, "Game (Europe).nes", AUTO,
           NESTURBATOR_HOST_REGION_DEFAULT);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, image, 8u, "Game (Europe).nes", PAL,
           NESTURBATOR_HOST_REGION_NAME);
    memset(bad_magic, 0, sizeof bad_magic);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, bad_magic, sizeof bad_magic, "Game (Europe).nes", PAL,
           NESTURBATOR_HOST_REGION_NAME);
    CHOICE(AUTO, NESTURBATOR_BOARD_DEFAULT, NULL, 0u, "Game (Europe).nes", PAL,
           NESTURBATOR_HOST_REGION_NAME);

    /* Table 3: agreement with the loader. */
    legacy = build_image(0u, 0u);
    AGREEMENT(legacy, "Game.nes", 0, 0);
    timing0 = build_image(1u, 0u);
    AGREEMENT(timing0, "Game (Europe).nes", 0, 0);
    timing1 = build_image(1u, 1u);
    AGREEMENT(timing1, "Game (Europe).nes", 1, 0);
    timing2 = build_image(1u, 2u);
    AGREEMENT(timing2, "Game.nes", 0, 0);
    timing3 = build_image(1u, 3u);
    AGREEMENT(timing3, "Game.nes", 0, 1);
    mmc2 = build_mmc2();
    CHECK(mmc2 != 0u);
    AGREEMENT(mmc2, "Game (Europe).nes", 1, 0);

    /* The shared fallback notice reads as advice, not as a refusal. */
    notice = nesturbator_host_region_fallback_notice();
    CHECK(notice != NULL);
    if (notice != NULL) {
        CHECK(strlen(notice) > 0u);
        CHECK(strlen(notice) < 200u);
        CHECK(strstr(notice, "refused") == NULL);
        CHECK(strstr(notice, "not supported") == NULL);
        CHECK(strstr(notice, "region conflict") == NULL);
        CHECK(strstr(notice, "malformed") == NULL);
    }
    CHECK_DONE();
}
