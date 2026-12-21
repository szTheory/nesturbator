#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "../ines.h"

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

int main(void)
{
    test_gxrom_latch();
    test_gxrom_admission();
    return check_failures != 0;
}
