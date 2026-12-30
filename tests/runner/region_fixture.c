/* Writes the owned images the runner region cases load. Every byte is authored
 * through tests/ines.h; no commercial or third-party data is embedded. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ines.h"

static int write_image(const char *dir, const char *name, const uint8_t *image, size_t size)
{
    char path[1024];
    FILE *file;
    int ok;

    if (snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path)
        return 0;
    file = fopen(path, "wb");
    if (file == NULL)
        return 0;
    ok = fwrite(image, 1u, size, file) == size;
    if (fclose(file) != 0)
        ok = 0;
    return ok;
}

/* A mapper 0 image whose reset vector points at a JMP to itself. timing is
 * written to NES 2.0 byte 12; it is zero for legacy iNES. */
static int nrom(const char *dir, const char *name, uint8_t nes2, uint8_t timing)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0x80u}; /* JMP $8000 */
    static uint8_t image[16u + INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec;
    size_t size;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.nes2 = nes2;
    spec.prg_code = jump;
    spec.prg_code_len = sizeof jump;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    image[12] = timing;
    return write_image(dir, name, image, size);
}

/* A legacy NROM image with the four-screen flag set. The loader refuses it
 * under every region, so a name-picked PAL retry with AUTO also fails. */
static int nrom_four_screen(const char *dir, const char *name)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0x80u}; /* JMP $8000 */
    static uint8_t image[16u + INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec;
    size_t size;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.prg_code = jump;
    spec.prg_code_len = sizeof jump;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    image[6] |= 0x08u; /* four-screen */
    return write_image(dir, name, image, size);
}

/* A mapper 9 image. MMC2 maps its fixed last 8 KiB bank (bank 15) at $E000 and
 * bank 14 at $C000, so the entry sits at the start of the last 8 KiB. */
static int mmc2(const char *dir, const char *name)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0xe0u}; /* JMP $E000 */
    static uint8_t image[16u + 8u * INES_PRG_BANK + 16u * INES_CHR_BANK];
    struct ines_segment segment;
    struct ines_spec spec;
    size_t size;

    segment.prg_offset = 8u * INES_PRG_BANK - INES_CHR_BANK;
    segment.bytes = jump;
    segment.len = sizeof jump;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 9u;
    spec.prg_16k = 8u;
    spec.chr_8k = 16u;
    spec.segments = &segment;
    spec.segment_count = 1u;
    spec.nmi_vector = 0xe000u;
    spec.reset_vector = 0xe000u;
    spec.irq_vector = 0xe000u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    return write_image(dir, name, image, size);
}

/* A mapper 4/submapper 4 NES 2.0 image with "either" timing (byte 12 = 2). Under
 * a PAL preference the timing resolves PAL and the board is refused; under Auto
 * it resolves NTSC and the board loads, which is the name-picked fallback path. */
static int mmc3_sub4(const char *dir, const char *name)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0x80u}; /* JMP $8000 */
    static uint8_t image[16u + 2u * INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec;
    size_t size;

    memset(&spec, 0, sizeof spec);
    spec.mapper = 4u;
    spec.submapper = 4u;
    spec.nes2 = 1u;
    spec.prg_16k = 2u;
    spec.chr_8k = 1u;
    spec.prg_code = jump;
    spec.prg_code_len = sizeof jump;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    image[12] = 2u; /* NES 2.0 timing "either" */
    return write_image(dir, name, image, size);
}

/* A mapper 69 image for the FC-GMK profile. It maps its fixed last 8 KiB bank
 * (bank 31) at $E000, prg[1] at $A000 and prg[2] at $C000, so the entry sits at
 * the start of the last 8 KiB. */
static int fc_gmk(const char *dir, const char *name)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0xe0u}; /* JMP $E000 */
    static uint8_t image[16u + 16u * INES_PRG_BANK + 16u * INES_CHR_BANK];
    struct ines_segment segment;
    struct ines_spec spec;
    size_t size;

    segment.prg_offset = 16u * INES_PRG_BANK - INES_CHR_BANK;
    segment.bytes = jump;
    segment.len = sizeof jump;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 69u;
    spec.prg_16k = 16u;
    spec.chr_8k = 16u;
    spec.segments = &segment;
    spec.segment_count = 1u;
    spec.nmi_vector = 0xe000u;
    spec.reset_vector = 0xe000u;
    spec.irq_vector = 0xe000u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    return write_image(dir, name, image, size);
}

/* A mapper 5/submapper 0 image with the MMC5 profile's 256 KiB PRG and 128 KiB
 * CHR. The board powers on in PRG mode 3 with $5117 = $FF, so the last 8 KiB
 * bank (PRG offset 16 * INES_PRG_BANK - INES_CHR_BANK) maps at $E000; a JMP
 * to itself there is the entry. */
static int mmc5(const char *dir, const char *name)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0xe0u}; /* JMP $E000 */
    static uint8_t image[16u + 16u * INES_PRG_BANK + 16u * INES_CHR_BANK];
    struct ines_segment segment;
    struct ines_spec spec;
    size_t size;

    segment.prg_offset = 16u * INES_PRG_BANK - INES_CHR_BANK;
    segment.bytes = jump;
    segment.len = sizeof jump;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 5u;
    spec.prg_16k = 16u;
    spec.chr_8k = 16u;
    spec.segments = &segment;
    spec.segment_count = 1u;
    spec.nmi_vector = 0xe000u;
    spec.reset_vector = 0xe000u;
    spec.irq_vector = 0xe000u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    return write_image(dir, name, image, size);
}

/* A legacy mapper 71 image with CHR RAM. The last 16 KiB bank is fixed at
   $C000, so a JMP to itself at its start is the entry. */
static int camerica(const char *dir, const char *name)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0xc0u}; /* JMP $C000 */
    static uint8_t image[16u + 2u * INES_PRG_BANK];
    struct ines_segment segment;
    struct ines_spec spec;
    size_t size;

    segment.prg_offset = INES_PRG_BANK;
    segment.bytes = jump;
    segment.len = sizeof jump;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 71u;
    spec.prg_16k = 2u;
    spec.segments = &segment;
    spec.segment_count = 1u;
    spec.nmi_vector = 0xc000u;
    spec.reset_vector = 0xc000u;
    spec.irq_vector = 0xc000u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    return write_image(dir, name, image, size);
}

static int gxrom(const char *dir, const char *name, uint8_t timing)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0x80u}; /* JMP $8000 */
    static uint8_t image[16u + 4u * INES_PRG_BANK + 2u * INES_CHR_BANK];
    const struct ines_spec spec = {
        .mapper = 66u,
        .nes2 = 1u,
        .prg_16k = 4u,
        .chr_8k = 2u,
        .prg_code = jump,
        .prg_code_len = sizeof jump,
    };
    const size_t size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    image[16u + 2u * INES_PRG_BANK - 4u] = 0x00u;
    image[16u + 2u * INES_PRG_BANK - 3u] = 0x80u;
    image[12] = timing;
    return write_image(dir, name, image, size);
}

int main(int argc, char **argv)
{
    if (argc != 3 || strcmp(argv[1], "setup") != 0) {
        fprintf(stderr, "usage: runner.region_fixture setup <dir>\n");
        return 2;
    }
    if (!nrom(argv[2], "Game (Europe).nes", 0u, 0u) || !nrom(argv[2], "Game.nes", 0u, 0u) ||
        !nrom(argv[2], "Game (USA, Europe).nes", 0u, 0u) ||
        !nrom(argv[2], "Game (Europe) Header NTSC.nes", 1u, 0u) ||
        !nrom(argv[2], "Game (Europe) Either.nes", 1u, 2u) ||
        !nrom_four_screen(argv[2], "Game (Europe) Four Screen.nes") ||
        !mmc2(argv[2], "Game (Europe) MMC2.nes") || !mmc2(argv[2], "Game MMC2.nes") ||
        !mmc3_sub4(argv[2], "Game (Europe) MMC3 Sub4.nes") ||
        !mmc5(argv[2], "Game (Europe) MMC5.nes") || !mmc5(argv[2], "Game MMC5.nes") ||
        !gxrom(argv[2], "Game (Europe) GxROM.nes", 1u) ||
        !gxrom(argv[2], "Game (Europe) GxROM Name.nes", 2u) ||
        !camerica(argv[2], "Game (Europe) Camerica.nes") ||
        !fc_gmk(argv[2], "Game (Europe) FC-GMK.nes")) {
        fprintf(stderr, "runner.region_fixture: cannot write the images\n");
        return 1;
    }
    return 0;
}
