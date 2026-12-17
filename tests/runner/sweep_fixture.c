/* Helpers for tests/cmake/sweep.cmake, which needs two things no tracked ROM gives:
 *
 *   sweep_fixture jam FILE   writes an NROM image whose reset code is opcode $02, one of the
 *                            opcodes that halt the CPU.
 *                            Source: https://www.nesdev.org/wiki/CPU_unofficial_opcodes
 *   sweep_fixture pal FILE   writes a mapper 4, submapper 4 image with PAL timing, which the
 *                            loader refuses for its submapper
 *   sweep_fixture --version  answers as a runner does, so that this program can stand in for one
 *   sweep_fixture --frames 1 --audio-window 1:1
 *                            answers the sweep's probe as a runner does; with SWEEP_FIXTURE_OLD
 *                            set in the environment it exits 2, as a runner without the option
 *   sweep_fixture ...        anything else aborts: a runner that crashes
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ines.h"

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

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "jam") == 0)
        return write_image(argv[2], 0);
    if (argc == 3 && strcmp(argv[1], "pal") == 0)
        return write_image(argv[2], 1);
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("nesturbator-run 0.0.0");
        return 0;
    }
    if (argc == 5 && strcmp(argv[1], "--frames") == 0 && strcmp(argv[3], "--audio-window") == 0) {
        if (getenv("SWEEP_FIXTURE_OLD") != NULL)
            return 2;
        puts("audio frames 1-1 silent");
        return 0;
    }
#ifdef _MSC_VER
    /* No dialog and no error report: the test waits for this process to end. */
    _set_abort_behavior(0u, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    abort();
}
