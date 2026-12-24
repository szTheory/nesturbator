/* Helpers for tests/cmake/sweep.cmake, which needs two things no tracked ROM gives:
 *
 *   sweep_fixture jam FILE   writes an NROM image whose reset code is opcode $02, one of the
 *                            opcodes that halt the CPU.
 *                            Source: https://www.nesdev.org/wiki/CPU_unofficial_opcodes
 *   sweep_fixture pal FILE   writes a mapper 4, submapper 4 image with PAL timing, which the
 *                            loader refuses for its submapper
 *   sweep_fixture fallback FILE
 *                            writes a mapper 4, submapper 4 image with "either" timing: a
 *                            name-picked PAL is refused, and Auto loads it at NTSC with the
 *                            shared fallback notice
 *   sweep_fixture mapper15 FILE, mapper16 FILE
 *                            write an NROM-geometry image with mapper 15 or 16, which pins the
 *                            iNES 1 mapper-field boundary: 15 keeps byte 7's high nibble zero,
 *                            and 16 sets its bit 4
 *   sweep_fixture --version  answers as a runner does, so that this program can stand in for one
 *   sweep_fixture ... --frames N [--press BUTTON@FRAME] --info --audio-window FIRST:LAST
 *                            answers the sweep's probe as a runner does, with or without a press;
 *                            with SWEEP_FIXTURE_OLD set in the environment it exits 2, as a runner
 *                            without the option; with SWEEP_FIXTURE_NO_MAPPER set it prints the
 *                            line without the mapper= field, as a runner from before that field;
 *                            with SWEEP_FIXTURE_NO_SUBMAPPER set it prints the line without the
 *                            submapper= field, and with SWEEP_FIXTURE_BAD_SUBMAPPER set it prints
 *                            a submapper that is not a number
 *   sweep_fixture ... --rom FILE ... --press BUTTON@FRAME
 *                            answers a pressed title run: PAL from the name, and non-silent
 *   sweep_fixture ... --rom FILE ...
 *                            with a mapper override set in the environment, answers a title run
 *                            that reports mapper 5, so that a sweep can prove it compares the
 *                            runner's mapper with the one the image declares; with a bad-mapper
 *                            override it prints mapper=5x, with an extra-field override it prints
 *                            a trailing field, and with a title-no-mapper override it prints no
 *                            mapper= field
 *   sweep_fixture ...        anything else aborts: a runner that crashes
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ines.h"

static int has_argument(int argc, char **argv, const char *wanted)
{
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], wanted) == 0)
            return 1;
    }
    return 0;
}

static int write_image(const char *path, int pal)
{
    static const uint8_t code[] = {0x02u};
    static uint8_t image[16u + INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec;
    size_t size;
    FILE *file;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.prg_code = code;
    spec.prg_code_len = sizeof code;
    spec.reset_vector = 0x8000u;
    if (pal) {
        spec.mapper = 4u;
        spec.nes2 = 1u;
    }
    size = ines_build(image, sizeof image, &spec);
    if (pal) {
        image[8] = 0x40u; /* submapper 4 */
        image[12] = 1u;   /* PAL timing */
    }
    if (size == 0u || (file = fopen(path, "wb")) == NULL)
        return 1;
    if (fwrite(image, 1u, size, file) != size) {
        fclose(file);
        return 1;
    }
    return fclose(file) != 0;
}

/* An NROM-geometry image whose header names any mapper, so that a sweep can pin the iNES 1
 * mapper-field boundary: mapper 15 leaves byte 7's high nibble zero, and mapper 16 sets bit 4. */
static int write_mapper_image(const char *path, uint16_t mapper)
{
    static const uint8_t code[] = {0x02u};
    static uint8_t image[16u + INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec;
    size_t size;
    FILE *file;

    memset(&spec, 0, sizeof spec);
    spec.mapper = mapper;
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.prg_code = code;
    spec.prg_code_len = sizeof code;
    spec.reset_vector = 0x8000u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u || (file = fopen(path, "wb")) == NULL)
        return 1;
    if (fwrite(image, 1u, size, file) != size) {
        fclose(file);
        return 1;
    }
    return fclose(file) != 0;
}

/* A mapper 4/submapper 4 NES 2.0 image with "either" timing (byte 12 = 2). Under a PAL
 * preference the timing resolves PAL and the board is refused; under Auto it resolves NTSC and
 * the board loads, which is the name-picked fallback path. */
static int write_fallback(const char *path)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0x80u}; /* JMP $8000 */
    static uint8_t image[16u + 2u * INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec;
    size_t size;
    FILE *file;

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
        return 1;
    image[12] = 2u; /* NES 2.0 timing "either" */
    if ((file = fopen(path, "wb")) == NULL)
        return 1;
    if (fwrite(image, 1u, size, file) != size) {
        fclose(file);
        return 1;
    }
    return fclose(file) != 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "jam") == 0)
        return write_image(argv[2], 0);
    if (argc == 3 && strcmp(argv[1], "pal") == 0)
        return write_image(argv[2], 1);
    if (argc == 3 && strcmp(argv[1], "fallback") == 0)
        return write_fallback(argv[2]);
    if (argc == 3 && strcmp(argv[1], "mapper15") == 0)
        return write_mapper_image(argv[2], 15u);
    if (argc == 3 && strcmp(argv[1], "mapper16") == 0)
        return write_mapper_image(argv[2], 16u);
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("nesturbator-run 0.0.0");
        return 0;
    }
    /* The probe carries no title and may carry the configured press. */
    if (!has_argument(argc, argv, "--rom")) {
        if (getenv("SWEEP_FIXTURE_OLD") != NULL)
            return 2;
        if (getenv("SWEEP_FIXTURE_NO_MAPPER") != NULL)
            puts("info region=ntsc fps=39375000/655171 sample_rate=48000/1 source=default");
        else if (getenv("SWEEP_FIXTURE_NO_SUBMAPPER") != NULL)
            puts("info region=ntsc fps=39375000/655171 sample_rate=48000/1 source=default "
                 "mapper=none");
        else if (getenv("SWEEP_FIXTURE_BAD_SUBMAPPER") != NULL)
            puts("info region=ntsc fps=39375000/655171 sample_rate=48000/1 source=default "
                 "mapper=0 submapper=5x");
        else
            puts("info region=ntsc fps=39375000/655171 sample_rate=48000/1 source=default "
                 "mapper=none submapper=0");
        puts("audio frames 1-1 silent");
        return 0;
    }
    /* A title run whose reported mapper differs from the image's own, so that the sweep's
     * header-versus-runner comparison is exercised. */
    if (getenv("SWEEP_FIXTURE_WRONG_MAPPER") != NULL) {
        puts("info region=ntsc fps=39375000/655171 sample_rate=48000/1 "
             "source=default mapper=5 submapper=0");
        puts("audio frames 1-1 silent");
        return 0;
    }
    /* Title runs whose info line the sweep's anchored parser must reject. */
    if (getenv("SWEEP_FIXTURE_BAD_MAPPER") != NULL) {
        puts("info region=ntsc fps=39375000/655171 sample_rate=48000/1 source=default mapper=5x");
        puts("audio frames 1-1 silent");
        return 0;
    }
    if (getenv("SWEEP_FIXTURE_EXTRA_FIELD") != NULL) {
        puts("info region=ntsc fps=39375000/655171 sample_rate=48000/1 source=default mapper=0 "
             "submapper=0 extra");
        puts("audio frames 1-1 silent");
        return 0;
    }
    if (getenv("SWEEP_FIXTURE_TITLE_NO_MAPPER") != NULL) {
        puts("info region=ntsc fps=39375000/655171 sample_rate=48000/1 source=default");
        puts("audio frames 1-1 silent");
        return 0;
    }
    /* A pressed title run stands in for a game that answers Start and is heard. */
    if (has_argument(argc, argv, "--press")) {
        puts("info region=pal fps=322445/6448 sample_rate=48000/1 "
             "source=name mapper=0 submapper=0");
        puts("audio frames 1-1 non-silent");
        return 0;
    }
#ifdef _MSC_VER
    /* No dialog and no error report: the test waits for this process to end. */
    _set_abort_behavior(0u, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    abort();
}
