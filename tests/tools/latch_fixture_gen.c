/* Writes a fresh owned fixture for the committed-byte identity check.
 *
 * This table is the single fixture-board allowlist. `--boards` prints it and
 * latch_fixture_identity.cmake reads that output, so the generator and the
 * identity test cannot disagree about which boards exist. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "latch_fixture.h"

struct board_builder {
    const char *name;
    size_t (*build)(uint8_t *out, size_t cap, uint8_t nes2);
};

static const struct board_builder boards[] = {
    {"nina", latch_nina_build}, {"j87", latch_j87_build}, {"m33", latch_m33_build},
    {"m23", latch_m23_build},   {"m71", latch_m71_build}, {"m118", latch_m118_build},
    {"m37", latch_m37_build},   {"m47", latch_m47_build}, {"m119", latch_m119_build},
    {"m69", latch_m69_build},
};

static const struct board_builder *find_board(const char *name)
{
    for (size_t i = 0u; i < sizeof boards / sizeof boards[0]; ++i) {
        if (strcmp(boards[i].name, name) == 0)
            return &boards[i];
    }
    return NULL;
}

int main(int argc, char **argv)
{
    static uint8_t image[LATCH_FIXTURE_CAP];
    const struct board_builder *board;
    size_t size;
    FILE *out;

    if (argc == 2 && strcmp(argv[1], "--boards") == 0) {
        for (size_t i = 0u; i < sizeof boards / sizeof boards[0]; ++i)
            printf("%s\n", boards[i].name);
        return 0;
    }
    if (argc != 3) {
        fprintf(stderr, "usage: latch_fixture_gen --boards | <board> FILE\n");
        return 2;
    }
    board = find_board(argv[1]);
    if (board == NULL) {
        fprintf(stderr, "latch_fixture_gen: unsupported board %s\n", argv[1]);
        return 2;
    }
    size = board->build(image, sizeof image, 0u);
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
