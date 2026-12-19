/* mmc5_fixture_gen -- writes the committed owned MMC5 hash fixture (60-07).
   Test-only: it builds the variant-4 image from tests/mmc5_fixture.h and writes
   it to the path in argv[1]. The committed tests/roms/mmc5.nes must equal a
   fresh run byte for byte; mmc5.fixture_identity runs this tool and compares.

   Usage:
     mmc5_fixture_gen FILE */
#include <stdint.h>
#include <stdio.h>

#include "mmc5_fixture.h"

int main(int argc, char **argv)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 4u);
    FILE *out;

    if (argc != 2) {
        fprintf(stderr, "usage: mmc5_fixture_gen FILE\n");
        return 2;
    }
    if (size != MMC5_FIXTURE_CAP) {
        fprintf(stderr, "mmc5_fixture_gen: cannot build the owned fixture\n");
        return 1;
    }
    out = fopen(argv[1], "wb");
    if (out == NULL) {
        fprintf(stderr, "mmc5_fixture_gen: cannot write %s\n", argv[1]);
        return 1;
    }
    if (fwrite(image, 1u, size, out) != size) {
        fprintf(stderr, "mmc5_fixture_gen: short write to %s\n", argv[1]);
        (void)fclose(out);
        return 1;
    }
    if (fclose(out) != 0) {
        fprintf(stderr, "mmc5_fixture_gen: cannot close %s\n", argv[1]);
        return 1;
    }
    return 0;
}
