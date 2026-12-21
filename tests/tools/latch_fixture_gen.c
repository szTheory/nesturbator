/* Writes a fresh owned fixture for the committed-byte identity check. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "latch_fixture.h"

int main(int argc, char **argv)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    size_t size;
    FILE *out;

    if (argc != 3 || (strcmp(argv[1], "nina") != 0 && strcmp(argv[1], "j87") != 0)) {
        fprintf(stderr, "usage: latch_fixture_gen nina|j87 FILE\n");
        return 2;
    }
    size = strcmp(argv[1], "nina") == 0 ? latch_nina_build(image, sizeof image, 0u)
                                        : latch_j87_build(image, sizeof image, 0u);
    if (size == 0u) {
        fprintf(stderr, "latch_fixture_gen: cannot build the owned fixture\n");
        return 1;
    }
    out = fopen(argv[2], "wb");
    if (out == NULL) {
        fprintf(stderr, "latch_fixture_gen: cannot write %s\n", argv[2]);
        return 1;
    }
    if (fwrite(image, 1u, size, out) != size) {
        fprintf(stderr, "latch_fixture_gen: short write to %s\n", argv[2]);
        (void)fclose(out);
        return 1;
    }
    if (fclose(out) != 0) {
        fprintf(stderr, "latch_fixture_gen: cannot close %s\n", argv[2]);
        return 1;
    }
    return 0;
}
