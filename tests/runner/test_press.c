/* The --press grammar, its one-frame hold and its equivalence to a movie's
   scripted input. Runs nesturbator-run in children. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "test_process.h"
#include "../../runner/press.h"

static void check_parse(const char *text, uint32_t frame, uint8_t mask)
{
    nesturbator_press press = {0u, 0u};
    int parsed = nesturbator_press_parse(text, &press);
    CHECK(parsed);
    if (!parsed) {
        return; /* a failed parse leaves press unset; do not read it */
    }
    CHECK_EQ_U64(press.frame, frame);
    CHECK_EQ_HEX(press.mask, mask);
}

static void check_rejected(const char *text)
{
    nesturbator_press press;
    CHECK(!nesturbator_press_parse(text, &press));
}

static int read_line(const char *path, const char *prefix, char *out, size_t size)
{
    FILE *file = fopen(path, "rb");
    char line[512];
    int found = 0;
    if (file == NULL) {
        return 0;
    }
    while (fgets(line, sizeof line, file) != NULL) {
        if (strncmp(line, prefix, strlen(prefix)) == 0) {
            size_t len = strlen(line);
            if (len >= size) {
                len = size - 1u;
            }
            memcpy(out, line, len);
            out[len] = '\0';
            found = 1;
            break;
        }
    }
    fclose(file);
    return found;
}

static int read_all(const char *path, char *out, size_t size)
{
    FILE *file = fopen(path, "rb");
    size_t used;
    if (file == NULL) {
        return -1;
    }
    used = fread(out, 1u, size - 1u, file);
    fclose(file);
    out[used] = '\0';
    return (int)used;
}

int main(int argc, char **argv)
{
    const char *runner;
    const char *movie;
    const char *rom;
    const char *output;
    char movie_line[256];
    char press_line[256];
    char none_line[256];
    char plain[1024];
    char pressed[1024];
    int plain_len;
    int pressed_len;
    const char *movie_args[6];
    const char *press_args[18];
    const char *none_args[8];
    const char *card_args[6];
    const char *card_press_args[8];

    CHECK(argc == 5);
    if (argc != 5) {
        CHECK_DONE();
    }
    runner = argv[1];
    movie = argv[2];
    rom = argv[3];
    output = argv[4];

    /* Every libretro player-1 name, in exact and lower case, with its bit. */
    check_parse("Up@7", 7u, 0x10u);
    check_parse("up@7", 7u, 0x10u);
    check_parse("Down@7", 7u, 0x20u);
    check_parse("Left@7", 7u, 0x40u);
    check_parse("Right@7", 7u, 0x80u);
    check_parse("Select@7", 7u, 0x04u);
    check_parse("Start@7", 7u, 0x08u);
    check_parse("start@7", 7u, 0x08u);
    check_parse("B@7", 7u, 0x02u);
    check_parse("A@7", 7u, 0x01u);

    /* Every malformed shape is refused. */
    check_rejected("");
    check_rejected("Start");
    check_rejected("Start@");
    check_rejected("@5");
    check_rejected("Start@0");
    check_rejected("Start@x");
    check_rejected("Turbo@5");
    check_rejected("Start@5x");
    check_rejected("Start@-1");

    /* Two presses on one frame combine; their neighbours hold nothing. */
    {
        nesturbator_press presses[2];
        CHECK(nesturbator_press_parse("Start@100", &presses[0]));
        CHECK(nesturbator_press_parse("A@100", &presses[1]));
        CHECK_EQ_HEX(nesturbator_press_mask(presses, 2u, 100u), 0x09u);
        CHECK_EQ_HEX(nesturbator_press_mask(presses, 2u, 99u), 0x00u);
        CHECK_EQ_HEX(nesturbator_press_mask(presses, 2u, 101u), 0x00u);
    }

    movie_args[0] = runner;
    movie_args[1] = "--movie";
    movie_args[2] = movie;
    movie_args[3] = "--rom";
    movie_args[4] = rom;
    movie_args[5] = NULL;

    press_args[0] = runner;
    press_args[1] = "--frames";
    press_args[2] = "600";
    press_args[3] = "--rom";
    press_args[4] = rom;
    press_args[5] = "--press";
    press_args[6] = "Start@61";
    press_args[7] = "--press";
    press_args[8] = "Start@62";
    press_args[9] = "--press";
    press_args[10] = "Start@63";
    press_args[11] = "--press";
    press_args[12] = "Start@64";
    press_args[13] = "--hash-frame";
    press_args[14] = "200";
    press_args[15] = NULL;

    none_args[0] = runner;
    none_args[1] = "--frames";
    none_args[2] = "600";
    none_args[3] = "--rom";
    none_args[4] = rom;
    none_args[5] = "--hash-frame";
    none_args[6] = "200";
    none_args[7] = NULL;

    card_args[0] = runner;
    card_args[1] = "--frames";
    card_args[2] = "3";
    card_args[3] = "--hash-frame";
    card_args[4] = "3";
    card_args[5] = NULL;

    card_press_args[0] = runner;
    card_press_args[1] = "--frames";
    card_press_args[2] = "3";
    card_press_args[3] = "--hash-frame";
    card_press_args[4] = "3";
    card_press_args[5] = "--press";
    card_press_args[6] = "Start@1";
    card_press_args[7] = NULL;

    /* Four Start presses are exactly the startonly movie's scripted input. */
    CHECK_EQ_U64(test_process_run(movie_args, output), 0);
    CHECK(read_line(output, "frame 200 ticks ", movie_line, sizeof movie_line));
    CHECK_EQ_U64(test_process_run(press_args, output), 0);
    CHECK(read_line(output, "frame 200 ticks ", press_line, sizeof press_line));
    CHECK(strcmp(movie_line, press_line) == 0);

    /* The press reaches the guest: the no-input run differs at frame 200. */
    CHECK_EQ_U64(test_process_run(none_args, output), 0);
    CHECK(read_line(output, "frame 200 ticks ", none_line, sizeof none_line));
    CHECK(strcmp(none_line, press_line) != 0);

    /* An input the built-in test card ignores changes nothing. */
    CHECK_EQ_U64(test_process_run(card_args, output), 0);
    plain_len = read_all(output, plain, sizeof plain);
    CHECK(plain_len >= 0);
    CHECK_EQ_U64(test_process_run(card_press_args, output), 0);
    pressed_len = read_all(output, pressed, sizeof pressed);
    CHECK(pressed_len >= 0);
    CHECK(plain_len == pressed_len);
    CHECK(plain_len < 0 || strcmp(plain, pressed) == 0);

    CHECK_DONE();
}
