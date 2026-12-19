/* boot_trace -- the owned boot-to-play trace judge (61-02). Test-only: the
   shipped runner and the public API know nothing of it.

   The tool runs an image twice: a scripted run with one-frame button presses
   and an idle run with no presses. At six checkpoints it records a sanitized
   row per run: the milestone, the frame, the input mask, the SHA-256 of the
   whole frame and of the top and bottom bands, the SHA-256 of the PCM and APU
   transitions since the previous checkpoint, the PCM peak-to-peak and the
   pixels that changed from thirty frames earlier. The judge is a pure function
   over those rows: it returns a mask of failed predicates, so an idle title, a
   wrong mapper, a truncated trace, a mutated hash or a silent run each fails
   its own control. No path, title, ticks, PPM or frame byte is printed.

   The frame hash is the runner's exact row-major little-endian uint16 loop
   (runner/main.c:254-270). The PCM and transition streams are the runner's
   canonical hashes (runner/audio_hash.c). The checkpoints, press frames and
   band row are the fixture's observed values, recorded in the trace header.

   Usage:
     boot_trace --fixture boot --frames N [--press BUTTON@FRAME]... [--movie FILE] [--out FILE]
     boot_trace --fixture boot --frames N [--press ...] [--movie FILE] --check EXPECTED
     boot_trace --rom FILE --region auto|ntsc|pal --frames N [--press ...] [--movie FILE] [--out
   FILE] boot_trace --rom FILE --region auto|ntsc|pal --frames N [--press ...] [--movie FILE]
   --check EXPECTED boot_trace [--checkpoints NAME:FRAME,...] ... boot_trace --negative KIND
     boot_trace --check-shape FILE

   --checkpoints replaces the six default milestone frames with observed
   frames, in the fixed order title, start, stage, input, split, audio. The
   fixture trace uses the defaults; a release trace uses frames observed in
   that release's own run, so its milestone names describe the real path.

   --check compares the emitted trace with the expected file byte for byte and
   prints the first differing line. --check-shape parses a trace and rejects a
   path, a ticks token, a non-hex digest, fewer than one scripted/idle pair, a
   missing or duplicated # run header, a missing idle partner, a missing or
   out-of-order milestone, a title input that is not zero, equal scripted
   start/stage/input hashes, an idle stage that equals the scripted stage, an
   idle start that differs from the idle title (fixture mode), equal split
   bands, a p2p below 2048 or a stage/input changed value below 2048, printing
   the first contradiction with its line number and reason. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio_hash.h"
#include "internal.h"
#include "mmc5_fixture.h"
#include "movie.h"
#include "nesturbator.h"
#include "press.h"
#include "sha256.h"

#define PIXELS (NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT)
/* The split is at row 100. Both bands hash 100 rows: the top from row 0 and
   the bottom from row 104, an 8-row boundary just past the split. Starting the
   bottom band on a tile boundary makes a uniform title (no split) hash equal
   bands, while the IRQ's shifted bottom band hashes differently. Equal heights
   and aligned phases are what make the predicate non-vacuous. */
#define SPLIT_ROW 100u
#define BOTTOM_ROW0 104u
#define BAND_ROWS 100u
#define WINDOW 30u
#define AUDIO_CAPACITY 2048u
#define MAX_PRESSES 32u
#define MAX_ROWS 12u
#define MILESTONES 6u
#define SHAPE_ROWS 64u
#define IMAGE_CAP (4u << 20)
#define TEXT_CAP 16384u
#define DIGEST_LEN 64u
#define P2P_FLOOR 2048

/* The six milestones, their default fixture checkpoints and the mutable
   checkpoints a run uses. The names are fixed; only the frames move. */
struct milestone {
    const char *name;
    uint32_t frame;
};

static const struct milestone g_defaults[MILESTONES] = {
    {"title", 120u}, {"start", 360u}, {"stage", 720u},
    {"input", 900u}, {"split", 960u}, {"audio", 1200u},
};

static struct milestone g_checkpoints[MILESTONES] = {
    {"title", 120u}, {"start", 360u}, {"stage", 720u},
    {"input", 900u}, {"split", 960u}, {"audio", 1200u},
};

struct trace_row {
    char run[4];
    char milestone[8];
    uint32_t frame;
    uint32_t input;
    char frame_sha[65];
    char top_sha[65];
    char bottom_sha[65];
    char pcm_sha[65];
    char transitions_sha[65];
    int32_t p2p;
    uint32_t changed;
};

struct trace {
    uint32_t mapper;
    enum nesturbator_region region;
    size_t rows;
    struct trace_row row[MAX_ROWS];
};

struct run_header {
    char label[16];
    char region[8];
};

/* Failed predicates. B_ORDER short-circuits the structural checks: a missing
   milestone is reported as order alone, not as every downstream relation. */
enum {
    B_MAPPER = 1u,
    B_ORDER = 2u,
    B_TITLE = 4u,
    B_START = 8u,
    B_STAGE = 16u,
    B_INPUT = 32u,
    B_SPLIT = 64u,
    B_AUDIO = 128u
};

static uint16_t g_video[PIXELS];
static uint16_t g_history[WINDOW][PIXELS];
static int16_t g_audio[AUDIO_CAPACITY];
static uint8_t g_image[IMAGE_CAP];

static void hash_rows(const uint16_t *video, uint32_t row0, uint32_t row1, char hex[65])
{
    nesturbator_run_sha256 s;
    uint8_t row[NESTURBATOR_WIDTH * 2u];
    uint8_t digest[32];
    nesturbator_run_sha256_init(&s);
    for (uint32_t y = row0; y < row1; y++) {
        for (uint32_t x = 0u; x < NESTURBATOR_WIDTH; x++) {
            uint16_t px = video[y * NESTURBATOR_WIDTH + x];
            row[2u * x] = (uint8_t)(px & 0xffu);
            row[2u * x + 1u] = (uint8_t)(px >> 8u);
        }
        nesturbator_run_sha256_update(&s, row, sizeof row);
    }
    nesturbator_run_sha256_final(&s, digest);
    nesturbator_run_sha256_hex(digest, hex);
}

static const char *button_name(uint8_t mask)
{
    switch (mask) {
    case NESTURBATOR_BUTTON_A:
        return "A";
    case NESTURBATOR_BUTTON_B:
        return "B";
    case NESTURBATOR_BUTTON_SELECT:
        return "Select";
    case NESTURBATOR_BUTTON_START:
        return "Start";
    case NESTURBATOR_BUTTON_UP:
        return "Up";
    case NESTURBATOR_BUTTON_DOWN:
        return "Down";
    case NESTURBATOR_BUTTON_LEFT:
        return "Left";
    case NESTURBATOR_BUTTON_RIGHT:
        return "Right";
    default:
        return NULL;
    }
}

/* Records one run into trace rows [t->rows, t->rows + MILESTONES). Returns 1
   when every milestone was reached. */
static int collect_run(const uint8_t *image, size_t size,
                       enum nesturbator_region_preference preference,
                       const nesturbator_press *presses, uint32_t press_count,
                       const nesturbator_movie *movie, const char *run, uint32_t frames,
                       struct trace *t)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    nesturbator_run_audio_hash window;
    nesturbator_info info;
    int32_t low = 0;
    int32_t high = 0;
    int have_audio = 0;
    size_t next = 0u;

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    if (nesturbator_create(&cfg, &inst) != NESTURBATOR_OK)
        return 0;
    if (nesturbator_load_cartridge_region(inst, image, size, preference) != NESTURBATOR_OK) {
        nesturbator_destroy(inst);
        return 0;
    }
    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    nesturbator_get_info(inst, &info);
    t->mapper = info.mapper;
    t->region = nesturbator_get_region(inst);

    nesturbator_run_audio_hash_init(&window);
    nesturbator__apu_set_transition_sink(inst, nesturbator_run_audio_hash_transition, &window);
    memset(g_history, 0, sizeof g_history);

    for (uint32_t frame = 1u; frame <= frames; frame++) {
        nesturbator_input input;
        nesturbator_frame io;
        uint8_t mask = 0u;

        memset(&input, 0, sizeof input);
        input.size = (uint32_t)sizeof input;
        if (movie != NULL && frame <= movie->frame_count)
            mask = movie->masks[2u * (frame - 1u)];
        else if (presses != NULL)
            mask = nesturbator_press_mask(presses, press_count, frame);
        input.buttons[0] = mask;
        if (nesturbator_set_input(inst, &input) != NESTURBATOR_OK) {
            nesturbator_destroy(inst);
            return 0;
        }

        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = g_video;
        io.video_pitch = NESTURBATOR_WIDTH;
        io.audio = g_audio;
        io.audio_capacity = AUDIO_CAPACITY;
        if (nesturbator_run_frame(inst, &io) != NESTURBATOR_OK) {
            nesturbator_destroy(inst);
            return 0;
        }

        nesturbator_run_audio_hash_pcm(&window, g_audio, io.audio_count);
        for (uint32_t i = 0u; i < io.audio_count; i++) {
            if (g_audio[i] < low)
                low = g_audio[i];
            if (g_audio[i] > high)
                high = g_audio[i];
            have_audio = 1;
        }

        if (next < MILESTONES && frame == g_checkpoints[next].frame) {
            struct trace_row *r = &t->row[t->rows];
            uint32_t changed = 0u;
            if (frame > WINDOW) {
                const uint16_t *previous = g_history[frame % WINDOW];
                for (uint32_t p = 0u; p < PIXELS; p++)
                    changed += g_video[p] != previous[p];
            }
            memset(r, 0, sizeof *r);
            (void)snprintf(r->run, sizeof r->run, "%s", run);
            (void)snprintf(r->milestone, sizeof r->milestone, "%s", g_checkpoints[next].name);
            r->frame = frame;
            r->input = mask;
            hash_rows(g_video, 0u, NESTURBATOR_HEIGHT, r->frame_sha);
            hash_rows(g_video, 0u, BAND_ROWS, r->top_sha);
            hash_rows(g_video, BOTTOM_ROW0, BOTTOM_ROW0 + BAND_ROWS, r->bottom_sha);
            nesturbator_run_audio_hash_final(&window, r->transitions_sha, r->pcm_sha);
            r->p2p = have_audio ? high - low : 0;
            r->changed = changed;
            ++t->rows;
            nesturbator_run_audio_hash_init(&window);
            low = 0;
            high = 0;
            have_audio = 0;
            ++next;
        }

        memcpy(g_history[frame % WINDOW], g_video, sizeof g_video);
    }

    nesturbator_destroy(inst);
    return next == MILESTONES;
}

/* Builds the sanitized header and rows into buf; returns the byte length. The
   two recorded runs use the region the instance loaded, and a movie-driven
   scripted run is named as a movie rather than as a sanitized button list. */
static size_t emit_trace(const struct trace *t, const nesturbator_press *presses,
                         uint32_t press_count, int movie, char *buf, size_t cap)
{
    size_t n = 0u;
    size_t m;
    const char *region = t->region == NESTURBATOR_REGION_PAL ? "pal" : "ntsc";

    n += (size_t)snprintf(buf + n, cap - n,
                          "# Phase 61 boot-to-play trace. Sanitized: no ROM bytes, title, "
                          "path, frame content or cycle count.\n");
    n += (size_t)snprintf(buf + n, cap - n, "# split_row %u\n", (unsigned)SPLIT_ROW);
    n += (size_t)snprintf(buf + n, cap - n, "# checkpoints");
    for (m = 0u; m < MILESTONES; m++)
        n += (size_t)snprintf(buf + n, cap - n, " %s %u", g_checkpoints[m].name,
                              (unsigned)g_checkpoints[m].frame);
    n += (size_t)snprintf(buf + n, cap - n, "\n");
    n += (size_t)snprintf(buf + n, cap - n, "# run 1s region=%s\n", region);
    n += (size_t)snprintf(buf + n, cap - n, "# run 1i region=%s\n", region);
    n += (size_t)snprintf(buf + n, cap - n, "# input 1s");
    if (movie) {
        n += (size_t)snprintf(buf + n, cap - n, " movie");
    } else if (press_count == 0u) {
        n += (size_t)snprintf(buf + n, cap - n, " none");
    } else {
        for (m = 0u; m < press_count; m++) {
            const char *name = button_name(presses[m].mask);
            if (name != NULL)
                n += (size_t)snprintf(buf + n, cap - n, " %s@%u", name, (unsigned)presses[m].frame);
            else
                n += (size_t)snprintf(buf + n, cap - n, " $%02X@%u", (unsigned)presses[m].mask,
                                      (unsigned)presses[m].frame);
        }
    }
    n += (size_t)snprintf(buf + n, cap - n, "; 1i none\n");

    for (m = 0u; m < t->rows; m++) {
        const struct trace_row *r = &t->row[m];
        n += (size_t)snprintf(buf + n, cap - n, "%s\t%s\t%u\t%u\t%s\t%s\t%s\t%s\t%s\t%d\t%u\n",
                              r->run, r->milestone, (unsigned)r->frame, (unsigned)r->input,
                              r->frame_sha, r->top_sha, r->bottom_sha, r->pcm_sha,
                              r->transitions_sha, (int)r->p2p, (unsigned)r->changed);
    }
    return n;
}

static struct trace_row *find_row(struct trace *t, const char *run, const char *milestone)
{
    for (size_t i = 0u; i < t->rows; i++)
        if (strcmp(t->row[i].run, run) == 0 && strcmp(t->row[i].milestone, milestone) == 0)
            return &t->row[i];
    return NULL;
}

static size_t count_run(const struct trace *t, const char *run)
{
    size_t count = 0u;
    for (size_t i = 0u; i < t->rows; i++)
        if (strcmp(t->row[i].run, run) == 0)
            ++count;
    return count;
}

static int is_zero_digest(const char *hex)
{
    for (size_t i = 0u; i < DIGEST_LEN; i++)
        if (hex[i] != '0')
            return 0;
    return 1;
}

static const struct trace_row *find_shape(const struct trace_row *rows, size_t count,
                                          const char *run, const char *milestone)
{
    size_t i;
    for (i = 0u; i < count; i++)
        if (strcmp(rows[i].run, run) == 0 && strcmp(rows[i].milestone, milestone) == 0)
            return &rows[i];
    return NULL;
}

/* The pure judge: reads the two runs and returns the mask of failed predicates. */
static unsigned judge(const struct trace *t)
{
    static const char *const runs[2] = {"1s", "1i"};
    struct trace_row *title_s, *title_i, *start_s, *start_i, *stage_s, *stage_i;
    struct trace_row *input_s, *input_i, *split_s, *audio_s;
    unsigned failed = 0u;

    if (t->mapper != 5u)
        failed |= B_MAPPER;

    for (int k = 0; k < 2; k++) {
        uint32_t previous = 0u;
        if (count_run(t, runs[k]) != MILESTONES)
            return B_ORDER;
        for (size_t m = 0u; m < MILESTONES; m++) {
            struct trace_row *r = find_row((struct trace *)t, runs[k], g_defaults[m].name);
            if (r == NULL)
                return B_ORDER;
            if (m > 0u && r->frame <= previous)
                return B_ORDER;
            previous = r->frame;
        }
    }

    title_s = find_row((struct trace *)t, "1s", "title");
    title_i = find_row((struct trace *)t, "1i", "title");
    start_s = find_row((struct trace *)t, "1s", "start");
    start_i = find_row((struct trace *)t, "1i", "start");
    stage_s = find_row((struct trace *)t, "1s", "stage");
    stage_i = find_row((struct trace *)t, "1i", "stage");
    input_s = find_row((struct trace *)t, "1s", "input");
    input_i = find_row((struct trace *)t, "1i", "input");
    split_s = find_row((struct trace *)t, "1s", "split");
    audio_s = find_row((struct trace *)t, "1s", "audio");

    if (title_s->input != 0u || title_s->p2p < P2P_FLOOR)
        failed |= B_TITLE;
    if (strcmp(start_s->frame_sha, title_s->frame_sha) == 0 ||
        strcmp(start_i->frame_sha, title_i->frame_sha) != 0)
        failed |= B_START;
    if (strcmp(stage_s->frame_sha, start_s->frame_sha) == 0 ||
        strcmp(stage_i->frame_sha, stage_s->frame_sha) == 0 || stage_s->changed < 2048u)
        failed |= B_STAGE;
    if (strcmp(input_s->frame_sha, input_i->frame_sha) == 0)
        failed |= B_INPUT;
    if (strcmp(split_s->top_sha, split_s->bottom_sha) == 0)
        failed |= B_SPLIT;

    for (size_t i = 0u; i < t->rows; i++)
        if (t->row[i].p2p < P2P_FLOOR)
            failed |= B_AUDIO;
    if (is_zero_digest(audio_s->pcm_sha))
        failed |= B_AUDIO;

    return failed;
}

static int read_file(const char *path, char *buf, size_t cap)
{
    FILE *f = fopen(path, "rb");
    size_t n;
    if (f == NULL)
        return 0;
    n = fread(buf, 1u, cap - 1u, f);
    fclose(f);
    buf[n] = '\0';
    return 1;
}

static int check_expected(const char *path, const char *emitted)
{
    static char expected[TEXT_CAP];
    const char *a = expected;
    const char *b = emitted;
    unsigned line = 1u;

    if (!read_file(path, expected, sizeof expected)) {
        fprintf(stderr, "boot_trace: cannot read the expected trace\n");
        return 0;
    }
    while (*a != '\0' && *b != '\0' && *a == *b) {
        if (*a == '\n')
            ++line;
        ++a;
        ++b;
    }
    if (*a == '\0' && *b == '\0') {
        fprintf(stderr, "boot_trace: check ok, %u lines\n", line);
        return 1;
    }
    fprintf(stderr, "boot_trace: trace mismatch at line %u\n", line);
    return 0;
}

static int parse_region(const char *text, enum nesturbator_region_preference *out)
{
    if (strcmp(text, "auto") == 0)
        *out = NESTURBATOR_REGION_PREFERENCE_AUTO;
    else if (strcmp(text, "ntsc") == 0)
        *out = NESTURBATOR_REGION_PREFERENCE_NTSC;
    else if (strcmp(text, "pal") == 0)
        *out = NESTURBATOR_REGION_PREFERENCE_PAL;
    else
        return 0;
    return 1;
}

/* Reads the whole image, building the fixture when requested. */
static int load_image(const char *fixture, const char *rom, size_t *size)
{
    if (fixture != NULL) {
        if (strcmp(fixture, "boot") != 0)
            return 0;
        *size = mmc5_fixture_build(g_image, sizeof g_image, 0u, 5u);
        return *size != 0u;
    }
    if (rom != NULL) {
        FILE *f = fopen(rom, "rb");
        if (f == NULL)
            return 0;
        *size = fread(g_image, 1u, sizeof g_image, f);
        fclose(f);
        return *size != 0u;
    }
    return 0;
}

/* Splits a line into at most max tab fields; returns the count. */
static size_t split_tabs(char *line, char **fields, size_t max)
{
    size_t count = 0u;
    char *p = line;
    while (count < max) {
        char *tab;
        fields[count++] = p;
        tab = strchr(p, '\t');
        if (tab == NULL)
            break;
        *tab = '\0';
        p = tab + 1;
    }
    return count;
}

static int is_hex64(const char *text)
{
    size_t i;
    if (strlen(text) != DIGEST_LEN)
        return 0;
    for (i = 0u; i < DIGEST_LEN; i++)
        if (!((text[i] >= '0' && text[i] <= '9') || (text[i] >= 'a' && text[i] <= 'f')))
            return 0;
    return 1;
}

static int contains_token(const char *line, const char *token)
{
    return strstr(line, token) != NULL;
}

static int parse_u32(const char *text, uint32_t *out)
{
    char *end = NULL;
    unsigned long v = strtoul(text, &end, 10);
    if (end == text || *end != '\0' || v > 0xfffffffful)
        return 0;
    *out = (uint32_t)v;
    return 1;
}

/* The shape checker: parses a sanitized trace and validates its relations.
   Returns 1 when it is well formed. */
static int check_shape(const char *path, int release)
{
    static char buf[TEXT_CAP];
    static struct trace_row rows[SHAPE_ROWS];
    static struct run_header headers[SHAPE_ROWS];
    size_t count = 0u;
    size_t header_count = 0u;
    char *cursor;
    unsigned line_number = 0u;
    size_t i;

    if (!read_file(path, buf, sizeof buf)) {
        fprintf(stderr, "boot_trace: cannot read the trace\n");
        return 0;
    }
    /* A path separator or the word ticks anywhere is a leak. */
    if (contains_token(buf, "/") || contains_token(buf, "\\")) {
        fprintf(stderr, "boot_trace: shape error: path separator\n");
        return 0;
    }
    if (contains_token(buf, "ticks")) {
        fprintf(stderr, "boot_trace: shape error: ticks token\n");
        return 0;
    }

    /* The token scans above saw the whole file, so it may now be split in place. */
    cursor = buf;
    while (*cursor != '\0') {
        char *line = cursor;
        char *newline = strchr(cursor, '\n');
        if (newline != NULL) {
            *newline = '\0';
            cursor = newline + 1;
        } else {
            cursor += strlen(cursor);
        }
        {
            size_t line_len = strlen(line);
            if (line_len > 0u && line[line_len - 1u] == '\r')
                line[line_len - 1u] = '\0';
        }
        ++line_number;
        if (line[0] == '\0' || line[0] == '#') {
            if (strncmp(line, "# run ", 6) == 0) {
                char label[16];
                char region[16];
                char extra;
                size_t h;
                if (sscanf(line + 6, "%15s region=%15s %c", label, region, &extra) != 2 ||
                    (strcmp(region, "ntsc") != 0 && strcmp(region, "pal") != 0)) {
                    fprintf(stderr, "boot_trace: shape error at line %u: run header\n",
                            line_number);
                    return 0;
                }
                if (header_count == SHAPE_ROWS) {
                    fprintf(stderr, "boot_trace: shape error at line %u: too many run headers\n",
                            line_number);
                    return 0;
                }
                for (h = 0u; h < header_count; h++)
                    if (strcmp(headers[h].label, label) == 0) {
                        fprintf(stderr,
                                "boot_trace: shape error at line %u: duplicate run header\n",
                                line_number);
                        return 0;
                    }
                if (strlen(label) >= sizeof headers[header_count].label ||
                    strlen(region) >= sizeof headers[header_count].region) {
                    fprintf(stderr, "boot_trace: shape error at line %u: run header length\n",
                            line_number);
                    return 0;
                }
                memcpy(headers[header_count].label, label, strlen(label) + 1u);
                memcpy(headers[header_count].region, region, strlen(region) + 1u);
                ++header_count;
            }
            continue;
        }
        {
            char *fields[11];
            size_t fields_count = split_tabs(line, fields, 11u);
            struct trace_row *r;
            uint32_t p2p;
            if (fields_count != 11u || count == SHAPE_ROWS) {
                fprintf(stderr, "boot_trace: shape error at line %u: column count\n", line_number);
                return 0;
            }
            r = &rows[count];
            memset(r, 0, sizeof *r);
            if (strlen(fields[0]) >= sizeof r->run || strlen(fields[1]) >= sizeof r->milestone) {
                fprintf(stderr, "boot_trace: shape error at line %u: label too long\n",
                        line_number);
                return 0;
            }
            (void)snprintf(r->run, sizeof r->run, "%s", fields[0]);
            (void)snprintf(r->milestone, sizeof r->milestone, "%s", fields[1]);
            if (!parse_u32(fields[2], &r->frame) || !parse_u32(fields[3], &r->input) ||
                !parse_u32(fields[9], &p2p) || !parse_u32(fields[10], &r->changed)) {
                fprintf(stderr, "boot_trace: shape error at line %u: number\n", line_number);
                return 0;
            }
            r->p2p = (int32_t)p2p;
            for (i = 4u; i <= 8u; i++) {
                if (!is_hex64(fields[i])) {
                    fprintf(stderr, "boot_trace: shape error at line %u: digest\n", line_number);
                    return 0;
                }
            }
            (void)snprintf(r->frame_sha, sizeof r->frame_sha, "%s", fields[4]);
            (void)snprintf(r->top_sha, sizeof r->top_sha, "%s", fields[5]);
            (void)snprintf(r->bottom_sha, sizeof r->bottom_sha, "%s", fields[6]);
            (void)snprintf(r->pcm_sha, sizeof r->pcm_sha, "%s", fields[7]);
            (void)snprintf(r->transitions_sha, sizeof r->transitions_sha, "%s", fields[8]);
            ++count;
        }
    }

    /* A trace with no scripted/idle pair cannot support the release claim: an
       empty or comments-only file must fail, not print "shape ok, 0 rows". */
    if (count < 2u * MILESTONES) {
        fprintf(stderr,
                "boot_trace: shape error: too few rows (%lu); a scripted/idle pair needs %u\n",
                (unsigned long)count, (unsigned)(2u * MILESTONES));
        return 0;
    }

    /* Every distinct run named in a row has exactly one # run header, and
       every header names a run that has rows. */
    for (i = 0u; i < count; i++) {
        size_t j;
        int seen = 0;
        size_t headers_for = 0u;
        for (j = 0u; j < i; j++)
            if (strcmp(rows[j].run, rows[i].run) == 0) {
                seen = 1;
                break;
            }
        if (seen)
            continue;
        for (j = 0u; j < header_count; j++)
            if (strcmp(headers[j].label, rows[i].run) == 0)
                ++headers_for;
        if (headers_for != 1u) {
            fprintf(stderr,
                    "boot_trace: shape error: run header missing or duplicated for run %s\n",
                    rows[i].run);
            return 0;
        }
    }
    for (i = 0u; i < header_count; i++) {
        size_t j;
        int found = 0;
        for (j = 0u; j < count; j++)
            if (strcmp(rows[j].run, headers[i].label) == 0) {
                found = 1;
                break;
            }
        if (!found) {
            fprintf(stderr, "boot_trace: shape error: run header names a run with no rows: %s\n",
                    headers[i].label);
            return 0;
        }
    }

    /* Every distinct run has the six milestones exactly once, in order. */
    for (i = 0u; i < count; i++) {
        size_t j;
        int seen = 0;
        for (j = 0u; j < i; j++)
            if (strcmp(rows[j].run, rows[i].run) == 0)
                seen = 1;
        if (seen)
            continue;
        {
            uint32_t previous = 0u;
            size_t matches = 0u;
            size_t k;
            for (k = 0u; k < count; k++)
                if (strcmp(rows[k].run, rows[i].run) == 0)
                    ++matches;
            if (matches != MILESTONES) {
                fprintf(stderr, "boot_trace: shape error: milestone missing or duplicated\n");
                return 0;
            }
            for (size_t m = 0u; m < MILESTONES; m++) {
                const struct trace_row *found = NULL;
                size_t hits = 0u;
                for (k = 0u; k < count; k++)
                    if (strcmp(rows[k].run, rows[i].run) == 0 &&
                        strcmp(rows[k].milestone, g_defaults[m].name) == 0) {
                        found = &rows[k];
                        ++hits;
                    }
                if (found == NULL || hits != 1u || (m > 0u && found->frame <= previous)) {
                    fprintf(stderr, "boot_trace: shape error: milestone missing or out of order\n");
                    return 0;
                }
                previous = found->frame;
            }
        }
    }

    /* Relations for every scripted run against its idle pair. A scripted run
       without a complete idle partner is an error: the cross-run relations
       are the evidence, so skipping them would accept a fabricated trace. */
    {
        size_t scripted_runs = 0u;
        for (i = 0u; i < count; i++) {
            char idle[4];
            const struct trace_row *title_s, *title_i, *start_s, *start_i, *stage_s, *stage_i;
            const struct trace_row *input_s, *input_i;
            const struct trace_row *split_s;
            size_t len = strlen(rows[i].run);
            if (len == 0u || len >= sizeof idle || rows[i].run[len - 1u] != 's')
                continue;
            ++scripted_runs;
            memcpy(idle, rows[i].run, len);
            idle[len] = '\0';
            idle[len - 1u] = 'i';
            title_s = find_shape(rows, count, rows[i].run, "title");
            title_i = find_shape(rows, count, idle, "title");
            start_s = find_shape(rows, count, rows[i].run, "start");
            start_i = find_shape(rows, count, idle, "start");
            stage_s = find_shape(rows, count, rows[i].run, "stage");
            stage_i = find_shape(rows, count, idle, "stage");
            input_s = find_shape(rows, count, rows[i].run, "input");
            input_i = find_shape(rows, count, idle, "input");
            split_s = find_shape(rows, count, rows[i].run, "split");
            if (title_s == NULL || title_i == NULL || start_s == NULL || start_i == NULL ||
                stage_s == NULL || stage_i == NULL || input_s == NULL || input_i == NULL ||
                split_s == NULL) {
                fprintf(stderr,
                        "boot_trace: shape error: scripted run %s has no complete idle partner\n",
                        rows[i].run);
                return 0;
            }
            if (title_s->input != 0u) {
                fprintf(stderr, "boot_trace: shape error: title input is not zero\n");
                return 0;
            }
            if (strcmp(start_s->frame_sha, title_s->frame_sha) == 0) {
                fprintf(stderr, "boot_trace: shape error: start hash equals title hash\n");
                return 0;
            }
            /* The owned fixture's static title makes the idle title and idle
               start identical. A real release's title screen animates, so its
               idle checkpoints differ and only the fixture asserts this. */
            if (!release && strcmp(start_i->frame_sha, title_i->frame_sha) != 0) {
                fprintf(stderr,
                        "boot_trace: shape error: idle start hash differs from idle title hash\n");
                return 0;
            }
            if (strcmp(stage_s->frame_sha, start_s->frame_sha) == 0) {
                fprintf(stderr, "boot_trace: shape error: stage hash equals start hash\n");
                return 0;
            }
            if (strcmp(stage_i->frame_sha, stage_s->frame_sha) == 0) {
                fprintf(stderr,
                        "boot_trace: shape error: idle stage hash equals scripted stage hash\n");
                return 0;
            }
            if (strcmp(input_s->frame_sha, input_i->frame_sha) == 0) {
                fprintf(stderr, "boot_trace: shape error: input hash equals idle input hash\n");
                return 0;
            }
            if (strcmp(split_s->top_sha, split_s->bottom_sha) == 0) {
                fprintf(stderr, "boot_trace: shape error: split bands are equal\n");
                return 0;
            }
            /* The changed floor is the fixture's scrolling-stage liveness
               check. A real release's playable stage is static until the
               player moves, so a release trace proves the relations and
               sanitization only. */
            if (!release && (stage_s->changed < 2048u || input_s->changed < 2048u)) {
                fprintf(stderr, "boot_trace: shape error: changed below floor\n");
                return 0;
            }
        }
        if (scripted_runs == 0u) {
            fprintf(stderr, "boot_trace: shape error: no scripted run\n");
            return 0;
        }
    }
    for (i = 0u; i < count; i++) {
        if (rows[i].p2p < P2P_FLOOR) {
            fprintf(stderr, "boot_trace: shape error: p2p below floor\n");
            return 0;
        }
    }
    fprintf(stderr, "boot_trace: shape ok, %lu rows\n", (unsigned long)count);
    return 1;
}

/* Replaces the six milestone frames from "title:120,start:360,...". The names
   must be the fixed six in order and the frames must increase. */
static int parse_checkpoints(const char *text)
{
    const char *p = text;
    size_t index;

    for (index = 0u; index < MILESTONES; ++index) {
        const char *colon = strchr(p, ':');
        char *end = NULL;
        size_t name_len;
        unsigned long frame;
        if (colon == NULL)
            return 0;
        name_len = (size_t)(colon - p);
        if (strlen(g_defaults[index].name) != name_len ||
            strncmp(p, g_defaults[index].name, name_len) != 0)
            return 0;
        frame = strtoul(colon + 1, &end, 10);
        if (end == colon + 1 || frame == 0ul || frame > 0xfffffffful)
            return 0;
        if (index > 0u && frame <= g_checkpoints[index - 1u].frame)
            return 0;
        g_checkpoints[index].frame = (uint32_t)frame;
        if (index + 1u < MILESTONES) {
            if (*end != ',')
                return 0;
            p = end + 1;
        } else if (*end != '\0') {
            return 0;
        }
    }
    return 1;
}

static void usage(void)
{
    fputs("usage: boot_trace --fixture boot --frames N [--press BUTTON@FRAME]... "
          "[--movie FILE] [--out FILE | --check EXPECTED]\n"
          "       boot_trace --rom FILE --region auto|ntsc|pal --frames N "
          "[--press ...] [--movie FILE] [--out FILE | --check EXPECTED]\n"
          "       boot_trace [--checkpoints NAME:FRAME,...]\n"
          "       boot_trace --negative KIND\n"
          "       boot_trace --check-shape [--release] FILE\n",
          stderr);
}

static int run_trace(const char *fixture, const char *rom, const char *out_path,
                     const char *check_path, enum nesturbator_region_preference preference,
                     const nesturbator_press *presses, uint32_t press_count,
                     const nesturbator_movie *movie, uint32_t frames)
{
    static struct trace t;
    static char text[TEXT_CAP];
    size_t size = 0u;
    size_t length;

    memset(&t, 0, sizeof t);
    if (!load_image(fixture, rom, &size)) {
        fprintf(stderr, "boot_trace: cannot build or read the image\n");
        return 1;
    }
    if (!collect_run(g_image, size, preference, presses, press_count, movie, "1s", frames, &t)) {
        fprintf(stderr, "boot_trace: the scripted run did not reach every milestone\n");
        return 1;
    }
    if (!collect_run(g_image, size, preference, NULL, 0u, NULL, "1i", frames, &t)) {
        fprintf(stderr, "boot_trace: the idle run did not reach every milestone\n");
        return 1;
    }
    /* The owned fixture must pass every predicate. The release runs are
       shape-checked, not judged, so this guard is fixture-only. */
    if (fixture != NULL) {
        unsigned mask = judge(&t);
        if (mask != 0u) {
            fprintf(stderr, "boot_trace: the fixture judge failed with mask 0x%x\n", mask);
            return 1;
        }
    }

    length = emit_trace(&t, presses, press_count, movie != NULL, text, sizeof text);
    if (length >= sizeof text) {
        fprintf(stderr, "boot_trace: trace is too large\n");
        return 1;
    }
    if (check_path != NULL)
        return check_expected(check_path, text) ? 0 : 1;
    if (out_path != NULL) {
        FILE *out = fopen(out_path, "wb");
        if (out == NULL) {
            fprintf(stderr, "boot_trace: cannot write the output\n");
            return 1;
        }
        if (fwrite(text, 1u, length, out) != length) {
            fclose(out);
            fprintf(stderr, "boot_trace: short write\n");
            return 1;
        }
        fclose(out);
    } else {
        fputs(text, stdout);
    }
    return 0;
}

static void set_default_presses(nesturbator_press *presses, uint32_t *count)
{
    presses[0].frame = 300u;
    presses[0].mask = NESTURBATOR_BUTTON_START;
    presses[1].frame = 840u;
    presses[1].mask = NESTURBATOR_BUTTON_RIGHT;
    *count = 2u;
}

static int run_negative(const char *kind, uint32_t frames)
{
    static struct trace t;
    static nesturbator_press presses[2];
    uint32_t press_count = 0u;
    unsigned expected;
    unsigned observed;
    int no_input = strcmp(kind, "no_input") == 0;
    size_t size;

    if (!no_input)
        set_default_presses(presses, &press_count);
    memset(&t, 0, sizeof t);
    size = mmc5_fixture_build(g_image, sizeof g_image, 0u, 5u);
    if (size == 0u) {
        fprintf(stderr, "boot_trace: cannot build the owned fixture\n");
        return 1;
    }
    if (!collect_run(g_image, size, NESTURBATOR_REGION_PREFERENCE_AUTO, presses, press_count, NULL,
                     "1s", frames, &t) ||
        !collect_run(g_image, size, NESTURBATOR_REGION_PREFERENCE_AUTO, NULL, 0u, NULL, "1i",
                     frames, &t)) {
        fprintf(stderr, "boot_trace: the fixture did not reach every milestone\n");
        return 1;
    }

    if (strcmp(kind, "no_input") == 0) {
        expected = 0x78u;
    } else if (strcmp(kind, "wrong_mapper") == 0) {
        expected = 0x01u;
        t.mapper = 0u;
    } else if (strcmp(kind, "truncated") == 0) {
        struct trace_row *audio = find_row(&t, "1s", "audio");
        size_t index;
        expected = 0x02u;
        index = (size_t)(audio - t.row);
        memmove(&t.row[index], &t.row[index + 1u], (t.rows - index - 1u) * sizeof t.row[0]);
        --t.rows;
    } else if (strcmp(kind, "frame_hash") == 0) {
        struct trace_row *start = find_row(&t, "1s", "start");
        struct trace_row *title = find_row(&t, "1s", "title");
        expected = 0x08u;
        memcpy(start->frame_sha, title->frame_sha, sizeof start->frame_sha);
    } else if (strcmp(kind, "silent_audio") == 0) {
        struct trace_row *audio = find_row(&t, "1s", "audio");
        expected = 0x80u;
        audio->p2p = 0;
        memset(audio->pcm_sha, '0', DIGEST_LEN);
        audio->pcm_sha[DIGEST_LEN] = '\0';
    } else {
        usage();
        return 2;
    }

    observed = judge(&t);
    if (observed != expected) {
        fprintf(stderr, "boot_trace: negative %s: observed mask 0x%x, expected 0x%x\n", kind,
                observed, expected);
        return 1;
    }
    fprintf(stderr, "boot_trace: negative %s: mask 0x%x\n", kind, observed);
    return 0;
}

int main(int argc, char **argv)
{
    const char *fixture = NULL;
    const char *rom = NULL;
    const char *out_path = NULL;
    const char *check_path = NULL;
    const char *check_shape_path = NULL;
    int release_shape = 0;
    const char *negative = NULL;
    const char *movie_path = NULL;
    const char *checkpoints_text = NULL;
    nesturbator_press presses[MAX_PRESSES];
    uint32_t press_count = 0u;
    enum nesturbator_region_preference preference = NESTURBATOR_REGION_PREFERENCE_AUTO;
    uint32_t frames = 0u;
    nesturbator_movie movie;
    int have_movie = 0;
    int i;

    memset(&movie, 0, sizeof movie);
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--fixture") == 0 && i + 1 < argc)
            fixture = argv[++i];
        else if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc)
            rom = argv[++i];
        else if (strcmp(argv[i], "--region") == 0 && i + 1 < argc) {
            if (!parse_region(argv[++i], &preference)) {
                usage();
                return 2;
            }
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc)
            frames = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--press") == 0 && i + 1 < argc) {
            if (press_count == MAX_PRESSES ||
                !nesturbator_press_parse(argv[++i], &presses[press_count])) {
                fprintf(stderr, "boot_trace: bad press\n");
                return 2;
            }
            ++press_count;
        } else if (strcmp(argv[i], "--movie") == 0 && i + 1 < argc)
            movie_path = argv[++i];
        else if (strcmp(argv[i], "--checkpoints") == 0 && i + 1 < argc)
            checkpoints_text = argv[++i];
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc)
            out_path = argv[++i];
        else if (strcmp(argv[i], "--check") == 0 && i + 1 < argc)
            check_path = argv[++i];
        else if (strcmp(argv[i], "--check-shape") == 0 && i + 1 < argc)
            check_shape_path = argv[++i];
        else if (strcmp(argv[i], "--release") == 0)
            release_shape = 1;
        else if (strcmp(argv[i], "--negative") == 0 && i + 1 < argc)
            negative = argv[++i];
        else {
            usage();
            return 2;
        }
    }

    if (check_shape_path != NULL)
        return check_shape(check_shape_path, release_shape) ? 0 : 1;

    if (checkpoints_text != NULL && !parse_checkpoints(checkpoints_text)) {
        usage();
        return 2;
    }

    if (negative != NULL)
        return run_negative(negative, frames != 0u ? frames : 1260u);

    if (fixture == NULL && rom == NULL) {
        usage();
        return 2;
    }
    if (frames == 0u)
        frames = 1260u;
    if (movie_path != NULL) {
        if (!nesturbator_movie_read(movie_path, &movie)) {
            fprintf(stderr, "boot_trace: cannot read the movie\n");
            return 1;
        }
        have_movie = 1;
    }
    {
        int status = run_trace(fixture, rom, out_path, check_path, preference, presses, press_count,
                               have_movie ? &movie : NULL, frames);
        if (have_movie)
            nesturbator_movie_free(&movie);
        return status;
    }
}
