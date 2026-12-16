/* D-14: nesturbator_get_palette's copy rules and the palette invariants. */
#include <stdint.h>
#include <string.h>

#include "nesturbator.h"
#include "../check.h"
#include "../ines.h"
#include "../../runner/sha256.h"

#define SENTINEL 0xDEADBEEFu

static uint32_t red(uint32_t c)
{
    return (c >> 16) & 0xFFu;
}
static uint32_t green(uint32_t c)
{
    return (c >> 8) & 0xFFu;
}
static uint32_t blue(uint32_t c)
{
    return c & 0xFFu;
}
static uint32_t luma(uint32_t c)
{
    return 299u * red(c) + 587u * green(c) + 114u * blue(c);
}

static void check_pal_palette(nesturbator *inst, const uint32_t *ntsc)
{
    static uint8_t rom[16u + INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec = {0};
    spec.nes2 = 1u;
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.reset_vector = 0x8000u;
    CHECK_EQ_U64(ines_build(rom, sizeof rom, &spec), sizeof rom);
    rom[12] = 1u;
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, rom, sizeof rom,
                                                   NESTURBATOR_REGION_PREFERENCE_AUTO),
                 NESTURBATOR_OK);
    uint32_t pal[513];
    pal[512] = SENTINEL;
    nesturbator_get_palette(inst, pal, 513u);
    CHECK_EQ_HEX(pal[512], SENTINEL);
    CHECK_EQ_HEX(pal[0x016], 0x932824u);
    CHECK_EQ_HEX(pal[0x056], 0x8e1914u);
    CHECK_EQ_HEX(pal[0x096], 0x6f2304u);
    CHECK_EQ_HEX(pal[0x116], 0x75172eu);
    /* The published 2C07 RGB digest uses packed RGB bytes, independent of host byte order. */
    uint8_t rgb[512u * 3u], digest[32];
    char hex[65];
    nesturbator_run_sha256 hash;
    for (unsigned i = 0u; i < 512u; ++i) {
        CHECK(pal[i] <= 0xffffffu);
        rgb[i * 3u] = (uint8_t)(pal[i] >> 16);
        rgb[i * 3u + 1u] = (uint8_t)(pal[i] >> 8);
        rgb[i * 3u + 2u] = (uint8_t)pal[i];
    }
    nesturbator_run_sha256_init(&hash);
    nesturbator_run_sha256_update(&hash, rgb, sizeof rgb);
    nesturbator_run_sha256_final(&hash, digest);
    nesturbator_run_sha256_hex(digest, hex);
    CHECK(strcmp(hex, "cb052e4ef8c738c19c2304804e3851d5afd2ba8bf68ed810cabd69de0fe9e9e5") == 0);
    CHECK_EQ_U64(nesturbator_reset(inst), NESTURBATOR_OK);
    nesturbator_get_palette(inst, pal, 512u);
    CHECK_EQ_HEX(pal[0x056], 0x8e1914u);
    nesturbator_unload_cartridge(inst);
    nesturbator_get_palette(inst, pal, 512u);
    CHECK(memcmp(pal, ntsc, 512u * sizeof pal[0]) == 0);
    nesturbator_get_palette(NULL, pal, 512u);
    CHECK(memcmp(pal, ntsc, 512u * sizeof pal[0]) == 0);
}

int main(void)
{
    nesturbator_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    nesturbator *inst = NULL;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);

    /* Copy rules: count is clipped to 512, and nothing beyond it is written. */
    uint32_t pal[513];
    uint32_t buf[513];
    for (uint32_t i = 0; i < 513u; i++) {
        pal[i] = SENTINEL;
    }
    nesturbator_get_palette(inst, pal, 600u);
    CHECK_EQ_HEX(pal[512], SENTINEL);
    for (uint32_t i = 0; i < 512u; i++) {
        CHECK(pal[i] <= 0xFFFFFFu);
    }

    for (uint32_t i = 0; i < 513u; i++) {
        buf[i] = SENTINEL;
    }
    nesturbator_get_palette(inst, buf, 3u);
    CHECK_EQ_HEX(buf[0], pal[0]);
    CHECK_EQ_HEX(buf[2], pal[2]);
    CHECK_EQ_HEX(buf[3], SENTINEL);

    nesturbator_get_palette(inst, buf, 512u);
    for (uint32_t i = 0; i < 512u; i++) {
        CHECK_EQ_HEX(buf[i], pal[i]);
    }

    buf[0] = SENTINEL;
    nesturbator_get_palette(inst, buf, 0u);
    CHECK_EQ_HEX(buf[0], SENTINEL);
    nesturbator_get_palette(inst, NULL, 512u); /* must not crash */

    /* $20 and $30 are white. */
    CHECK_EQ_HEX(pal[0x20], 0xFFFFFFu);
    CHECK_EQ_HEX(pal[0x30], 0xFFFFFFu);

    /* Fixed NTSC-to-sRGB calibration samples. These pin both transfer and
       primary conversion at black, neutral, hue, emphasis, and table edges. */
    CHECK_EQ_HEX(pal[0x00], 0x5A5A5Au);
    CHECK_EQ_HEX(pal[0x0D], 0x000000u);
    CHECK_EQ_HEX(pal[0x16], 0xBA3100u);
    CHECK_EQ_HEX(pal[0x56], 0xBC2700u);
    CHECK_EQ_HEX(pal[0x100], 0x463E7Au);
    CHECK_EQ_HEX(pal[0x1FF], 0x000000u);

    /* $xE/$xF are black under every emphasis. */
    for (uint32_t e = 0; e < 8u; e++) {
        for (uint32_t r = 0; r < 4u; r++) {
            CHECK_EQ_HEX(pal[(e << 6) | (r << 4) | 0xEu], 0u);
            CHECK_EQ_HEX(pal[(e << 6) | (r << 4) | 0xFu], 0u);
        }
    }

    /* Pin the calibrated red- and blue-emphasis outputs directly. */
    CHECK_EQ_HEX(pal[0x56], 0xBC2700u);
    CHECK_EQ_HEX(pal[0x116], 0x991900u);

    /* Integer luma never falls down a column ($0x, $1x, $2x, $3x). */
    for (uint32_t e = 0; e < 8u; e++) {
        for (uint32_t h = 0; h < 16u; h++) {
            for (uint32_t r = 1; r < 4u; r++) {
                uint32_t above = pal[(e << 6) | ((r - 1u) << 4) | h];
                uint32_t here = pal[(e << 6) | (r << 4) | h];
                CHECK(luma(here) >= luma(above));
            }
        }
    }

    check_pal_palette(inst, pal);
    nesturbator_destroy(inst);
    CHECK_DONE();
}
