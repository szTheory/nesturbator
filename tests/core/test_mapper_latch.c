#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "../latch_fixture.h"

#define GXROM_CAP (16u + INES_TRAINER_SIZE + 8u * INES_PRG_BANK + 8u * INES_CHR_BANK)

static size_t gxrom_image(uint8_t *image, uint8_t vertical, const uint8_t *trainer)
{
    const uint8_t code[] = {0x4cu, 0x00u, 0x80u}; /* JMP $8000 */
    struct ines_spec spec = {
        .mapper = 66u,
        .prg_16k = 4u,
        .chr_8k = 2u,
        .mirroring_vertical = vertical,
        .trainer = trainer,
        .prg_code = code,
        .prg_code_len = sizeof code,
    };
    const size_t size = ines_build(image, GXROM_CAP, &spec);
    const size_t base = 16u + (trainer == NULL ? 0u : INES_TRAINER_SIZE);
    const size_t bank_size = 2u * INES_PRG_BANK;
    for (size_t bank = 0; bank < 2u; ++bank) {
        uint8_t *prg = image + base + bank * bank_size;
        memcpy(prg, code, sizeof code);
        for (size_t page = 0; page < 32u; ++page)
            prg[page * 1024u + 0x10u] = (uint8_t)(bank * 32u + page);
        prg[0x100u] = 0xffu;
        prg[0x101u] = 0x0fu;
        prg[0x102u] = 0xf0u;
        prg[0x7ffcu] = 0x00u;
        prg[0x7ffdu] = 0x80u;
        prg[0x7fffu] = 0xffu;
        image[base + 2u * bank_size + bank * INES_CHR_BANK] = (uint8_t)(0x20u + bank);
    }
    return size;
}

static struct nesturbator *create(void)
{
    const nesturbator_config config = {.size = (uint32_t)sizeof config,
                                       .abi = NESTURBATOR_ABI_VERSION};
    nesturbator *nes = NULL;
    CHECK_EQ_U64(nesturbator_create(&config, &nes), NESTURBATOR_OK);
    return nes;
}

static void expect_bank(struct nesturbator *nes, uint8_t byte, uint8_t prg, uint8_t chr)
{
    CHECK_EQ_HEX(nes->mapper.reg.gxrom.bank, byte);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8010u), (uint8_t)(prg * 32u));
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xfc10u), (uint8_t)(prg * 32u + 31u));
    CHECK_EQ_HEX(nes->map.chr_r[0][0], (uint8_t)(0x20u + chr));
}

static void run_video_frame(struct nesturbator *nes, uint16_t *pixels, int16_t *audio)
{
    nesturbator_frame frame = {
        .size = (uint32_t)sizeof frame,
        .video = pixels,
        .video_pitch = 256u,
        .audio = audio,
        .audio_capacity = 1024u,
    };
    CHECK_EQ_U64(nesturbator_run_frame(nes, &frame), NESTURBATOR_OK);
}

static void test_gxrom_latch(void)
{
    static uint8_t image[GXROM_CAP];
    static uint16_t first[256u * 240u], replay[256u * 240u];
    static int16_t audio[1024u];
    static const uint8_t vertical[] = {0u, 1u, 0u, 1u};
    static const uint8_t horizontal[] = {0u, 0u, 1u, 1u};
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
    static const struct {
        uint8_t value, prg, chr;
    } banks[] = {
        {0x00u, 0u, 0u}, {0x10u, 1u, 0u}, {0x01u, 0u, 1u}, {0x11u, 1u, 1u},
        {0x20u, 0u, 0u}, {0x02u, 0u, 0u}, {0x33u, 1u, 1u}, {0xcfu, 0u, 1u},
    };

    size_t size = gxrom_image(image, 1u, NULL);
    struct nesturbator *nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    expect_bank(nes, 0u, 0u, 0u);
    CHECK_EQ_HEX(nes->cpu.pc, 0x8000u);
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);

    for (size_t i = 0; i < sizeof banks / sizeof banks[0]; ++i) {
        nesturbator__bus_write(nes, 0x8100u, banks[i].value);
        expect_bank(nes, banks[i].value, banks[i].prg, banks[i].chr);
    }
    nesturbator__bus_write(nes, 0x8101u, 0x1fu);
    expect_bank(nes, 0x0fu, 0u, 1u);
    nesturbator__bus_write(nes, 0x8102u, 0xffu);
    expect_bank(nes, 0xf0u, 1u, 0u);
    nesturbator__bus_write(nes, 0x7fffu, 0x00u);
    expect_bank(nes, 0xf0u, 1u, 0u);
    nesturbator__bus_write(nes, 0xffffu, 0x11u);
    expect_bank(nes, 0x11u, 1u, 1u);
    /* $8000 supplies the opcode $4C, so an all-ones write latches $4C. */
    nesturbator__bus_write(nes, 0x8000u, 0xffu);
    expect_bank(nes, 0x4cu, 0u, 0u);
    nesturbator__bus_write(nes, 0x8100u, 0x11u);
    const size_t state_size = nesturbator_state_size(nes);
    uint8_t *state = malloc(state_size);
    CHECK(state != NULL);
    if (state != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(nes, state, state_size), NESTURBATOR_OK);
        run_video_frame(nes, first, audio);
        nesturbator__bus_write(nes, 0x8100u, 0u);
        CHECK_EQ_U64(nesturbator_load_state(nes, state, state_size), NESTURBATOR_OK);
        expect_bank(nes, 0x11u, 1u, 1u);
        run_video_frame(nes, replay, audio);
        CHECK(memcmp(first, replay, sizeof first) == 0);
        free(state);
    }
    size = gxrom_image(image, 0u, trainer);
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x7000u), 0x6du);
    CHECK(memcmp(nes->map.nt, horizontal, sizeof horizontal) == 0);
    nesturbator_destroy(nes);
}

static void test_gxrom_admission(void)
{
    static uint8_t image[GXROM_CAP];
    static const struct {
        uint8_t prg_16k, chr_8k, submapper, flags6, ram_size;
        enum nesturbator_cartridge_check check;
    } profiles[] = {
        {2u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {4u, 2u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {8u, 4u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {1u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {6u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {4u, 8u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {4u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {4u, 2u, 1u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {4u, 2u, 0u, 2u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {4u, 2u, 0u, 0u, 7u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
    };
    for (size_t i = 0; i < sizeof profiles / sizeof profiles[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = 66u,
            .nes2 = 1u,
            .submapper = profiles[i].submapper,
            .prg_16k = profiles[i].prg_16k,
            .chr_8k = profiles[i].chr_8k,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        CHECK(size > 0u);
        image[6] |= profiles[i].flags6;
        image[10] = profiles[i].ram_size;
        nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
        CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO,
                                                       NESTURBATOR_LOAD_MODE_STRICT, &info),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(info.check, profiles[i].check);
    }

    struct nesturbator *nes = create();
    const size_t size = gxrom_image(image, 0u, NULL);
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(nes, image, size, NESTURBATOR_REGION_PREFERENCE_PAL),
        NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_region(nes), NESTURBATOR_REGION_PAL);
    image[7] |= 8u;
    image[12] = 1u;
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(nes, image, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_region(nes), NESTURBATOR_REGION_PAL);
    image[12] = 0u;
    nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
    CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                   NESTURBATOR_REGION_PREFERENCE_PAL,
                                                   NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(info.check, NESTURBATOR_CART_CHECK_REGION_CONFLICT);
    nesturbator_destroy(nes);
}

static void check_state_latch(struct nesturbator *nes, const uint8_t *latch, uint16_t address,
                              uint8_t expected, uint8_t prg, uint8_t chr)
{
    const size_t size = nesturbator_state_size(nes);
    uint8_t *state = malloc(size);
    CHECK(state != NULL);
    if (state != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(nes, state, size), NESTURBATOR_OK);
        nesturbator__bus_write(nes, address, 0u);
        CHECK_EQ_HEX(*latch, 0u);
        CHECK_EQ_U64(nesturbator_load_state(nes, state, size), NESTURBATOR_OK);
        CHECK_EQ_HEX(*latch, expected);
        CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), prg);
        CHECK_EQ_HEX(nes->map.chr_r[0][0], chr);
        free(state);
    }
}

static void check_pal(struct nesturbator *nes, uint8_t *image, size_t size)
{
    if ((image[7] & 0x0cu) == 8u)
        image[12] = 1u;
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(nes, image, size, NESTURBATOR_REGION_PREFERENCE_PAL),
        NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_region(nes), NESTURBATOR_REGION_PAL);
    image[7] |= 8u;
    image[12] = 1u;
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(nes, image, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_region(nes), NESTURBATOR_REGION_PAL);
}

static void test_colordreams_latch(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const uint8_t horizontal[] = {0u, 0u, 1u, 1u};
    const uint8_t vertical[] = {0u, 1u, 0u, 1u};
    static const struct {
        uint8_t value, prg, chr;
    } banks[] = {
        {0x01u, 0x21u, 0x20u}, {0x02u, 0x00u, 0x20u}, {0x03u, 0x21u, 0x20u}, {0x10u, 0x00u, 0x21u},
        {0x20u, 0x00u, 0x22u}, {0xf0u, 0x00u, 0x27u}, {0xffu, 0x21u, 0x27u}, {0x0cu, 0x00u, 0x20u},
    };
    const size_t size = latch_nina_build(image, sizeof image, 1u);
    struct nesturbator *nes = create();
    image[6] = 0xb0u;
    image[7] = 8u;
    image[16u] = 0x03u;
    image[16u + 2u * INES_PRG_BANK] = 0x03u;
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nes->mapper.reg.colordreams.bank, 0u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 0u);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x20u);
    CHECK(memcmp(nes->map.nt, horizontal, sizeof horizontal) == 0);
    for (size_t i = 0; i < sizeof banks / sizeof banks[0]; ++i) {
        nesturbator__bus_write(nes, 0xffffu, banks[i].value);
        CHECK_EQ_HEX(nes->mapper.reg.colordreams.bank, banks[i].value);
        CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), banks[i].prg);
        CHECK_EQ_HEX(nes->map.chr_r[0][0], banks[i].chr);
    }
    nesturbator__bus_write(nes, 0x7fffu, 0x07u);
    CHECK_EQ_HEX(nes->mapper.reg.colordreams.bank, 0x0cu);
    nesturbator__bus_write(nes, 0x8000u, 0x07u);
    CHECK_EQ_HEX(nes->mapper.reg.colordreams.bank, 0x07u);
    nesturbator__bus_write(nes, 0xffffu, 0x71u);
    check_state_latch(nes, &nes->mapper.reg.colordreams.bank, 0xffffu, 0x71u, 0x21u, 0x27u);

    image[6] |= 1u;
    for (uint8_t submapper = 1u; submapper <= 2u; ++submapper) {
        image[8] = (uint8_t)(submapper << 4);
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
        CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);
        nesturbator__bus_write(nes, 0x8000u, 0x07u);
        CHECK_EQ_HEX(nes->mapper.reg.colordreams.bank, submapper == 2u ? 0x03u : 0x07u);
        check_pal(nes, image, size);
        image[12] = 0u;
    }
    image[7] = 0u;
    image[8] = 0u;
    check_pal(nes, image, size);
    nesturbator_destroy(nes);
}

static void test_nina_latch(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    static uint16_t pixels[256u * 240u];
    static int16_t audio[1024u];
    const uint8_t vertical[] = {0u, 1u, 0u, 1u};
    const uint16_t excluded[] = {0x4000u, 0x40ffu, 0x4200u, 0x42ffu, 0x4400u,
                                 0x44ffu, 0x5000u, 0x5e00u, 0x6000u, 0x8000u};
    const uint8_t chr_markers[] = {0x20u, 0x21u, 0x22u, 0x23u, 0x24u, 0x25u, 0x26u, 0x27u};
    const size_t size = latch_nina_build(image, sizeof image, 0u);
    struct nesturbator *nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nes->mapper.reg.nina.bank, 0u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 0u);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x20u);
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);

    for (uint16_t address = 0x4100u; address <= 0x5f00u; address += 0x0200u) {
        const uint8_t chr = (uint8_t)((address >> 9) & 7u);
        const uint8_t high = (uint8_t)(0xa8u | chr);
        nesturbator__bus_write(nes, address, high);
        CHECK_EQ_HEX(nes->mapper.reg.nina.bank, high);
        CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 0x21u);
        CHECK_EQ_HEX(nes->map.chr_r[0][0], chr_markers[chr]);
        nesturbator__bus_write(nes, (uint16_t)(address + 0xffu), chr);
        CHECK_EQ_HEX(nes->mapper.reg.nina.bank, chr);
        CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 0u);
        CHECK_EQ_HEX(nes->map.chr_r[0][0], chr_markers[chr]);
    }
    nesturbator__bus_write(nes, 0x4100u, 0xfdu);
    for (size_t i = 0; i < sizeof excluded / sizeof excluded[0]; ++i) {
        nesturbator__bus_write(nes, excluded[i], 0u);
        CHECK_EQ_HEX(nes->mapper.reg.nina.bank, 0xfdu);
    }
    check_state_latch(nes, &nes->mapper.reg.nina.bank, 0x4100u, 0xfdu, 0x21u, 0x25u);
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    for (unsigned i = 0; i < 4u; ++i)
        run_video_frame(nes, pixels, audio);
    CHECK_EQ_HEX(nes->bus.ram[0], 0x21u);
    check_pal(nes, image, size);

    const struct ines_spec minimal = {.mapper = 79u, .prg_16k = 2u, .chr_8k = 1u};
    uint8_t *prg = image + 16u;
    const size_t minimal_size = ines_build(image, sizeof image, &minimal);
    prg[0x100u] = 0x11u;
    prg[2u * INES_PRG_BANK] = 0x33u;
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, minimal_size), NESTURBATOR_OK);
    nesturbator__bus_write(nes, 0x5fffu, 0x0fu);
    CHECK_EQ_HEX(nes->mapper.reg.nina.bank, 0x0fu);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 0x11u);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x33u);
    nesturbator_destroy(nes);
}

static void test_j87_latch(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    static uint16_t pixels[256u * 240u];
    static int16_t audio[1024u];
    const uint8_t vertical[] = {0u, 1u, 0u, 1u};
    const uint8_t reversed_chr_markers[] = {0x20u, 0x22u, 0x21u, 0x23u};
    const size_t size = latch_j87_build(image, sizeof image, 0u);
    struct nesturbator *nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nes->mapper.reg.j87.bank, 0u);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x20u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 0x00u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc100u), 0x10u);
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);
    for (uint8_t value = 0; value < 4u; ++value) {
        nesturbator__bus_write(nes, 0x6000u, value);
        CHECK_EQ_HEX(nes->mapper.reg.j87.bank, value);
        CHECK_EQ_HEX(nes->map.chr_r[0][0], reversed_chr_markers[value]);
    }
    nesturbator__bus_write(nes, 0x7fffu, 0xfcu);
    CHECK_EQ_HEX(nes->mapper.reg.j87.bank, 0xfcu);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x20u);
    nesturbator__bus_write(nes, 0x5fffu, 1u);
    nesturbator__bus_write(nes, 0x8000u, 1u);
    CHECK_EQ_HEX(nes->mapper.reg.j87.bank, 0xfcu);
    /* The latch does not drive reads; the window returns open bus. */
    nes->bus.open_bus = 0x5au;
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0x5au);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x7fffu), 0x5au);
    nesturbator__bus_write(nes, 0x6000u, 0x81u);
    check_state_latch(nes, &nes->mapper.reg.j87.bank, 0x6000u, 0x81u, 0x00u, 0x22u);

    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    for (unsigned i = 0; i < 4u; ++i)
        run_video_frame(nes, pixels, audio);
    CHECK_EQ_HEX(nes->bus.ram[0], 0x23u);
    check_pal(nes, image, size);

    const struct ines_spec minimal = {.mapper = 87u, .prg_16k = 1u, .chr_8k = 2u};
    const size_t minimal_size = ines_build(image, sizeof image, &minimal);
    image[16u] = 0x6bu;
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, minimal_size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), 0x6bu);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc000u), 0x6bu);
    nesturbator_destroy(nes);
}

static void test_new_latch_admission(void)
{
    static uint8_t image[16u + INES_TRAINER_SIZE + 8u * INES_PRG_BANK + 32u * INES_CHR_BANK];
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
    static const struct {
        uint16_t mapper;
        uint8_t prg, chr, submapper, battery, ram;
        enum nesturbator_cartridge_check check;
    } rows[] = {
        {11u, 2u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {11u, 4u, 8u, 1u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {11u, 8u, 16u, 2u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {11u, 1u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {11u, 4u, 32u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {11u, 4u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {11u, 4u, 8u, 3u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {11u, 4u, 8u, 0u, 1u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {11u, 4u, 8u, 0u, 0u, 7u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {79u, 2u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {79u, 4u, 8u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {79u, 1u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {79u, 4u, 16u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {79u, 4u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {79u, 4u, 8u, 1u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {79u, 4u, 8u, 0u, 1u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {79u, 4u, 8u, 0u, 0u, 7u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {87u, 1u, 2u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {87u, 2u, 2u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {87u, 2u, 4u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {87u, 1u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {87u, 2u, 8u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {87u, 3u, 4u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {87u, 2u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {87u, 2u, 4u, 1u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {87u, 2u, 4u, 0u, 1u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {87u, 2u, 4u, 0u, 0u, 7u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {87u, 2u, 4u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_TRAINER},
    };
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = rows[i].mapper,
            .nes2 = 1u,
            .submapper = rows[i].submapper,
            .prg_16k = rows[i].prg,
            .chr_8k = rows[i].chr,
            .battery = rows[i].battery,
            .prg_ram_shift = rows[i].ram,
            .trainer = rows[i].check == NESTURBATOR_CART_CHECK_TRAINER ? trainer : NULL,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
        CHECK(size != 0u);
        CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO,
                                                       NESTURBATOR_LOAD_MODE_STRICT, &info),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(info.check, rows[i].check);
    }
}

static int expect_mismatch(uint64_t actual, uint64_t wrong)
{
    return actual != wrong;
}

static struct nesturbator *load_negative_image(const uint8_t *image, size_t size)
{
    const nesturbator_config config = {.size = (uint32_t)sizeof config,
                                       .abi = NESTURBATOR_ABI_VERSION};
    nesturbator *nes = NULL;
    if (size == 0u || nesturbator_create(&config, &nes) != NESTURBATOR_OK)
        return NULL;
    if (nesturbator_load_cartridge(nes, image, size) != NESTURBATOR_OK) {
        nesturbator_destroy(nes);
        return NULL;
    }
    return nes;
}

static int negative_m66(void)
{
    static uint8_t image[GXROM_CAP];
    const size_t size = gxrom_image(image, 1u, NULL);
    struct nesturbator *nes = load_negative_image(image, size);
    if (nes == NULL)
        return 0;
    const uint8_t wrong = nes->mapper.reg.gxrom.bank;
    nesturbator__bus_write(nes, 0x8100u, 0x11u);
    const uint8_t actual = nes->mapper.reg.gxrom.bank;
    nesturbator_destroy(nes);
    return actual == 0x11u && expect_mismatch(actual, wrong);
}

static int negative_m11(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = latch_nina_build(image, sizeof image, 1u);
    image[6] = 0xb1u;
    image[7] = 8u;
    struct nesturbator *nes = load_negative_image(image, size);
    if (nes == NULL)
        return 0;
    const uint8_t wrong = nes->mapper.reg.colordreams.bank;
    nesturbator__bus_write(nes, 0x8000u, 0x71u);
    const uint8_t actual = nes->mapper.reg.colordreams.bank;
    const int mapped =
        nesturbator__map_cpu_read(nes, 0x8100u) == 0x21u && nes->map.chr_r[0][0] == 0x27u;
    nesturbator_destroy(nes);
    return mapped && actual == 0x71u && expect_mismatch(actual, wrong);
}

static int negative_m79(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = latch_nina_build(image, sizeof image, 0u);
    struct nesturbator *nes = load_negative_image(image, size);
    if (nes == NULL)
        return 0;
    const uint8_t wrong = nes->mapper.reg.nina.bank;
    nesturbator__bus_write(nes, 0x4100u, 0x0fu);
    const uint8_t actual = nes->mapper.reg.nina.bank;
    const int mapped =
        nesturbator__map_cpu_read(nes, 0x8100u) == 0x21u && nes->map.chr_r[0][0] == 0x27u;
    nesturbator_destroy(nes);
    return mapped && actual == 0x0fu && expect_mismatch(actual, wrong);
}

static int negative_m87(void)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const size_t size = latch_j87_build(image, sizeof image, 0u);
    struct nesturbator *nes = load_negative_image(image, size);
    if (nes == NULL)
        return 0;
    const uint8_t wrong = nes->mapper.reg.j87.bank;
    nesturbator__bus_write(nes, 0x6000u, 0x01u);
    const uint8_t actual = nes->mapper.reg.j87.bank;
    const int mapped = nes->map.chr_r[0][0] == 0x22u;
    nesturbator_destroy(nes);
    return mapped && actual == 0x01u && expect_mismatch(actual, wrong);
}

static int negative_admission(void)
{
    static uint8_t image[GXROM_CAP];
    const struct ines_spec spec = {.mapper = 66u, .nes2 = 1u, .prg_16k = 2u};
    const size_t size = ines_build(image, sizeof image, &spec);
    nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
    if (size == 0u ||
        nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                          NESTURBATOR_REGION_PREFERENCE_AUTO,
                                          NESTURBATOR_LOAD_MODE_STRICT, &info) != NESTURBATOR_OK)
        return 0;
    return info.check == NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM &&
           expect_mismatch(info.check, NESTURBATOR_CART_CHECK_OK);
}

static int negative_state(void)
{
    static uint8_t image[GXROM_CAP];
    const size_t size = gxrom_image(image, 1u, NULL);
    struct nesturbator *nes = load_negative_image(image, size);
    if (nes == NULL)
        return 0;
    const size_t state_size = nesturbator_state_size(nes);
    uint8_t *state = malloc(state_size);
    int rejected = 0;
    if (state != NULL) {
        nesturbator__bus_write(nes, 0x8100u, 0x11u);
        if (nesturbator_save_state(nes, state, state_size) == NESTURBATOR_OK) {
            nesturbator__bus_write(nes, 0x8100u, 0u);
            const uint8_t wrong = nes->mapper.reg.gxrom.bank;
            if (nesturbator_load_state(nes, state, state_size) == NESTURBATOR_OK) {
                const uint8_t actual = nes->mapper.reg.gxrom.bank;
                rejected = wrong == 0u && actual == 0x11u && expect_mismatch(actual, wrong);
            }
        }
        free(state);
    }
    nesturbator_destroy(nes);
    return rejected;
}

static int run_negative(const char *group)
{
    const struct {
        const char *name;
        int (*test)(void);
    } controls[] = {
        {"m11", negative_m11},
        {"m66", negative_m66},
        {"m79", negative_m79},
        {"m87", negative_m87},
        {"admission", negative_admission},
        {"state", negative_state},
    };
    for (size_t i = 0; i < sizeof controls / sizeof controls[0]; ++i) {
        if (strcmp(group, controls[i].name) == 0) {
            if (controls[i].test())
                return 0;
            fprintf(stderr, "latch negative control %s did not reject the wrong expectation\n",
                    group);
            return 1;
        }
    }
    fprintf(stderr, "usage: core.mapper_latch --negative m11|m66|m79|m87|admission|state\n");
    return 2;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "--negative") == 0)
        return run_negative(argc == 3 ? argv[2] : "");
    test_gxrom_latch();
    test_gxrom_admission();
    test_colordreams_latch();
    test_nina_latch();
    test_j87_latch();
    test_new_latch_admission();
    return check_failures != 0;
}
