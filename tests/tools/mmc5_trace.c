/* mmc5_trace -- the owned MMC5 register tracer (60-06). Test-only: the shipped
   runner and the public API know nothing of it.

   The tool loads an image, copies the board's ops, replaces the four hooks it
   needs with shims that record the call and then call the saved op, and runs
   frames. It emits one sanitized TSV row per known register: the register, the
   access kind, the sorted distinct hex bytes seen, and the status. A register
   the image never touches is recorded unexercised, and a write to a known
   register outside the claimed scope is recorded as other, so a surprise is
   visible instead of silent.

   Values for $FFFA, $FFFB and $5C00-$5FFF are withheld: those bytes are
   commercial ROM or frame content, so the tool records access and status only
   and never emits a value. The $5C00-$5FFF row records reads of the CPU window
   only; a write to the window is not recorded. The committed trace therefore
   proves which registers the game touched, not what it wrote to those three.

   Usage:
     mmc5_trace --rom FILE [--region auto|ntsc|pal] --frames N [--out FILE]
     mmc5_trace --fixture negative --frames N [--out FILE]
     mmc5_trace --rom FILE [--region auto|ntsc|pal] --frames N --check EXPECTED
     mmc5_trace --fixture negative --frames N --check EXPECTED
     mmc5_trace --surface

   --region passes the preference to the regional loader; auto is the default.
   A run at --region pal loads the image at PAL timing, so the trace records the
   run the evidence names rather than a second NTSC-timed run.

   --check compares the observed touched and unexercised set with the expected
   file, requires every observed value to be in the expected value set, prints
   each contradiction to stderr and exits non-zero. It never writes stdout.
   --surface prints the fixed known surface, one "register<TAB>access" line, so
   a shape check can compare the committed list with the tool. No path, title,
   frame byte or cycle count is printed. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "mmc5_fixture.h"
#include "nesturbator.h"

#define IMAGE_CAP (4u << 20)
#define SURFACE_MAX 128u
#define EXPECTED_MAX 128u
#define VALUES_MAX 1024u
#define LABEL_MAX 24u

enum {
    ACCESS_WRITE = 0,
    ACCESS_READ = 1,
    ACCESS_NOTIFY = 2,
    ACCESS_FETCH_BG = 3,
    ACCESS_FETCH_SPR = 4
};

struct surface_entry {
    uint16_t lo, hi;
    uint8_t access;
    uint8_t in_scope;
    uint8_t withheld;
    const char *label;
};

struct expected_row {
    char label[LABEL_MAX];
    char access[16];
    char values[VALUES_MAX];
    char status[16];
};

static struct surface_entry g_surface[SURFACE_MAX];
static size_t g_surface_count;
static char g_labels[SURFACE_MAX][LABEL_MAX];
static uint8_t g_seen[SURFACE_MAX][32];
static uint8_t g_touched[SURFACE_MAX];
static uint32_t g_fetch[SURFACE_MAX];
static struct expected_row g_expected[EXPECTED_MAX];
static size_t g_expected_count;
static struct nesturbator__mapper_ops g_real;

static const char *access_name(uint8_t access)
{
    switch (access) {
    case ACCESS_WRITE:
        return "write";
    case ACCESS_READ:
        return "read";
    case ACCESS_NOTIFY:
        return "notify";
    case ACCESS_FETCH_BG:
        return "fetch-bg";
    default:
        return "fetch-spr";
    }
}

static void surface_add(uint16_t lo, uint16_t hi, uint8_t access, int in_scope, int withheld)
{
    struct surface_entry *e;
    if (g_surface_count == SURFACE_MAX)
        return;
    e = &g_surface[g_surface_count];
    e->lo = lo;
    e->hi = hi;
    e->access = access;
    e->in_scope = (uint8_t)(in_scope != 0);
    e->withheld = (uint8_t)(withheld != 0);
    if (lo == hi)
        (void)snprintf(g_labels[g_surface_count], LABEL_MAX, "$%04X", (unsigned)lo);
    else
        (void)snprintf(g_labels[g_surface_count], LABEL_MAX, "$%04X-$%04X", (unsigned)lo,
                       (unsigned)hi);
    e->label = g_labels[g_surface_count];
    ++g_surface_count;
}

/* The fixed known surface, in register-address order. The in-scope registers are
   the ones the bounded profile claims; $5000-$5015, $5200-$5202 and $5207-$520A
   are implemented deterministically but out of scope, so a touch shows as
   other. [NESdev Wiki "MMC5"; 60-CONTEXT board surface] */
static void build_surface(void)
{
    uint32_t a;
    if (g_surface_count != 0u)
        return;
    surface_add(0x0000u, 0x1fffu, ACCESS_FETCH_BG, 1, 0);
    surface_add(0x0000u, 0x1fffu, ACCESS_FETCH_SPR, 1, 0);
    surface_add(0x2000u, 0x2000u, ACCESS_NOTIFY, 1, 0);
    surface_add(0x2001u, 0x2001u, ACCESS_NOTIFY, 1, 0);
    surface_add(0x2002u, 0x2002u, ACCESS_READ, 1, 0);
    surface_add(0x4014u, 0x4014u, ACCESS_NOTIFY, 1, 0);
    for (a = 0x5000u; a <= 0x5015u; ++a)
        surface_add((uint16_t)a, (uint16_t)a, ACCESS_WRITE, 0, 0);
    for (a = 0x5100u; a <= 0x5107u; ++a)
        surface_add((uint16_t)a, (uint16_t)a, ACCESS_WRITE, 1, 0);
    for (a = 0x5113u; a <= 0x5117u; ++a)
        surface_add((uint16_t)a, (uint16_t)a, ACCESS_WRITE, 1, 0);
    for (a = 0x5120u; a <= 0x512bu; ++a)
        surface_add((uint16_t)a, (uint16_t)a, ACCESS_WRITE, 1, 0);
    surface_add(0x5130u, 0x5130u, ACCESS_WRITE, 1, 0);
    surface_add(0x5200u, 0x5200u, ACCESS_WRITE, 0, 0);
    surface_add(0x5201u, 0x5201u, ACCESS_WRITE, 0, 0);
    surface_add(0x5202u, 0x5202u, ACCESS_WRITE, 0, 0);
    surface_add(0x5203u, 0x5203u, ACCESS_WRITE, 1, 0);
    surface_add(0x5204u, 0x5204u, ACCESS_WRITE, 1, 0);
    surface_add(0x5204u, 0x5204u, ACCESS_READ, 1, 0);
    surface_add(0x5205u, 0x5205u, ACCESS_WRITE, 1, 0);
    surface_add(0x5205u, 0x5205u, ACCESS_READ, 1, 0);
    surface_add(0x5206u, 0x5206u, ACCESS_WRITE, 1, 0);
    surface_add(0x5206u, 0x5206u, ACCESS_READ, 1, 0);
    for (a = 0x5207u; a <= 0x520au; ++a)
        surface_add((uint16_t)a, (uint16_t)a, ACCESS_WRITE, 0, 0);
    surface_add(0x5c00u, 0x5fffu, ACCESS_READ, 1, 1);
    surface_add(0xfffau, 0xfffau, ACCESS_READ, 1, 1);
    surface_add(0xfffbu, 0xfffbu, ACCESS_READ, 1, 1);
}

static void record(uint16_t addr, uint8_t access, uint8_t value)
{
    size_t i;
    for (i = 0u; i < g_surface_count; ++i) {
        struct surface_entry *e = &g_surface[i];
        if (e->access != access || addr < e->lo || addr > e->hi)
            continue;
        g_touched[i] = 1u;
        if (e->withheld == 0u && access != ACCESS_FETCH_BG && access != ACCESS_FETCH_SPR)
            g_seen[i][value >> 3] |= (uint8_t)(1u << (value & 7u));
        return;
    }
}

static void record_fetch(uint8_t access)
{
    size_t i;
    for (i = 0u; i < g_surface_count; ++i) {
        if (g_surface[i].access == access) {
            g_touched[i] = 1u;
            ++g_fetch[i];
            return;
        }
    }
}

static void trace_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value,
                            uint64_t cpu_cycle)
{
    record(addr, ACCESS_WRITE, value);
    g_real.cpu_write(nes, addr, value, cpu_cycle);
}

static uint8_t trace_cpu_read(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    const uint8_t out = g_real.cpu_read(nes, addr, value);
    record(addr, ACCESS_READ, out);
    return out;
}

static void trace_cpu_notify(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    record(addr, ACCESS_NOTIFY, value);
    g_real.cpu_notify(nes, addr, value);
}

static uint8_t trace_ppu_fetch(struct nesturbator *nes, uint16_t addr, uint8_t source,
                               uint8_t value)
{
    if (source == NESTURBATOR__PPU_BG_PATTERN)
        record_fetch(ACCESS_FETCH_BG);
    else if (source == NESTURBATOR__PPU_SPR_PATTERN)
        record_fetch(ACCESS_FETCH_SPR);
    return g_real.ppu_fetch(nes, addr, source, value);
}

static const char *status_of(size_t i)
{
    if (g_touched[i] == 0u)
        return "unexercised";
    return g_surface[i].in_scope != 0u ? "touched" : "other";
}

static void emit_values(FILE *out, size_t i)
{
    unsigned v;
    int first = 1;
    if (g_surface[i].withheld != 0u) {
        fputs("withheld", out);
        return;
    }
    if (g_surface[i].access == ACCESS_FETCH_BG || g_surface[i].access == ACCESS_FETCH_SPR) {
        fprintf(out, "%lu", (unsigned long)g_fetch[i]);
        return;
    }
    if (g_touched[i] == 0u)
        return;
    for (v = 0u; v < 256u; ++v) {
        if ((g_seen[i][v >> 3] & (uint8_t)(1u << (v & 7u))) == 0u)
            continue;
        fprintf(out, "%s$%02X", first != 0 ? "" : ",", v);
        first = 0;
    }
}

static void emit(FILE *out)
{
    size_t i;
    fputs("# mmc5 register trace: register, access, values, status\n", out);
    fputs("# values are the sorted distinct hex bytes seen. $FFFA, $FFFB and\n", out);
    fputs("# $5C00-$5FFF are withheld: those bytes are commercial ROM or frame\n", out);
    fputs("# content, so those rows record access and status only.\n", out);
    for (i = 0u; i < g_surface_count; ++i) {
        fprintf(out, "%s\t%s\t", g_surface[i].label, access_name(g_surface[i].access));
        emit_values(out, i);
        fprintf(out, "\t%s\n", status_of(i));
    }
}

/* Splits a tab-separated line into at most max fields; returns the count. */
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

static int read_expected(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[2048];
    if (f == NULL) {
        fprintf(stderr, "mmc5_trace: cannot read the expected trace\n");
        return 0;
    }
    g_expected_count = 0u;
    while (fgets(line, (int)sizeof line, f) != NULL) {
        char *fields[4];
        size_t count;
        size_t length = strlen(line);
        while (length != 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r'))
            line[--length] = '\0';
        if (line[0] == '\0' || line[0] == '#')
            continue;
        count = split_tabs(line, fields, 4u);
        if (count != 4u || g_expected_count == EXPECTED_MAX) {
            fclose(f);
            fprintf(stderr, "mmc5_trace: malformed expected trace\n");
            return 0;
        }
        (void)snprintf(g_expected[g_expected_count].label, LABEL_MAX, "%s", fields[0]);
        (void)snprintf(g_expected[g_expected_count].access, 16u, "%s", fields[1]);
        (void)snprintf(g_expected[g_expected_count].values, VALUES_MAX, "%s", fields[2]);
        (void)snprintf(g_expected[g_expected_count].status, 16u, "%s", fields[3]);
        ++g_expected_count;
    }
    fclose(f);
    if (g_expected_count == 0u) {
        fprintf(stderr, "mmc5_trace: the expected trace is empty\n");
        return 0;
    }
    return 1;
}

static const struct expected_row *find_expected(const char *label, const char *access)
{
    size_t i;
    for (i = 0u; i < g_expected_count; ++i)
        if (strcmp(g_expected[i].label, label) == 0 && strcmp(g_expected[i].access, access) == 0)
            return &g_expected[i];
    return NULL;
}

static int value_in(const char *values, const char *token)
{
    const char *p = values;
    while (*p != '\0') {
        const char *comma = strchr(p, ',');
        size_t length = comma != NULL ? (size_t)(comma - p) : strlen(p);
        if (strlen(token) == length && strncmp(p, token, length) == 0)
            return 1;
        if (comma == NULL)
            break;
        p = comma + 1;
    }
    return 0;
}

static int check_expected(void)
{
    int contradictions = 0;
    size_t i;
    for (i = 0u; i < g_surface_count; ++i) {
        const struct surface_entry *e = &g_surface[i];
        const char *access = access_name(e->access);
        const struct expected_row *x = find_expected(e->label, access);
        const int observed = g_touched[i] != 0u;
        int expected;
        if (x == NULL) {
            fprintf(stderr, "contradiction: %s %s: no expected row\n", e->label, access);
            ++contradictions;
            continue;
        }
        expected = strcmp(x->status, "unexercised") != 0;
        if (!expected && observed) {
            fprintf(stderr, "contradiction: %s %s: touched but expected unexercised\n", e->label,
                    access);
            ++contradictions;
            continue;
        }
        if (expected && !observed) {
            fprintf(stderr, "contradiction: %s %s: unexercised but expected %s\n", e->label, access,
                    x->status);
            ++contradictions;
            continue;
        }
        if (!observed || e->withheld != 0u)
            continue;
        if (e->access == ACCESS_FETCH_BG || e->access == ACCESS_FETCH_SPR) {
            char count[16];
            (void)snprintf(count, sizeof count, "%lu", (unsigned long)g_fetch[i]);
            if (!value_in(x->values, count)) {
                fprintf(stderr, "contradiction: %s %s: fetch count %s not expected\n", e->label,
                        access, count);
                ++contradictions;
            }
            continue;
        }
        {
            unsigned v;
            for (v = 0u; v < 256u; ++v) {
                char token[8];
                if ((g_seen[i][v >> 3] & (uint8_t)(1u << (v & 7u))) == 0u)
                    continue;
                (void)snprintf(token, sizeof token, "$%02X", v);
                if (!value_in(x->values, token)) {
                    fprintf(stderr, "contradiction: %s %s: value %s not expected\n", e->label,
                            access, token);
                    ++contradictions;
                }
            }
        }
    }
    if (contradictions == 0) {
        fprintf(stderr, "mmc5_trace: check ok, %lu known registers\n",
                (unsigned long)g_surface_count);
        return 1;
    }
    return 0;
}

static int run_frames(nesturbator *inst, unsigned long frames)
{
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    static int16_t audio[2048];
    unsigned long i;
    for (i = 0u; i < frames; ++i) {
        nesturbator_frame io;
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = video;
        io.video_pitch = NESTURBATOR_WIDTH;
        io.audio = audio;
        io.audio_capacity = 2048u;
        if (nesturbator_run_frame(inst, &io) != NESTURBATOR_OK)
            return 0;
    }
    return 1;
}

static int wrap_ops(nesturbator *inst)
{
    struct nesturbator *nes = (struct nesturbator *)inst;
    g_real = nes->map.ops;
    if (g_real.cpu_write == NULL || g_real.cpu_read == NULL || g_real.cpu_notify == NULL ||
        g_real.ppu_fetch == NULL) {
        fprintf(stderr, "mmc5_trace: the loaded board has no MMC5 hooks\n");
        return 0;
    }
    nes->map.ops.cpu_write = trace_cpu_write;
    nes->map.ops.cpu_read = trace_cpu_read;
    nes->map.ops.cpu_notify = trace_cpu_notify;
    nes->map.ops.ppu_fetch = trace_ppu_fetch;
    return 1;
}

static int read_rom(const char *path, uint8_t *image, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "mmc5_trace: cannot open the ROM\n");
        return 0;
    }
    *size = fread(image, 1u, IMAGE_CAP, f);
    fclose(f);
    if (*size == 0u) {
        fprintf(stderr, "mmc5_trace: the ROM is empty\n");
        return 0;
    }
    return 1;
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

static void usage(void)
{
    fputs("usage: mmc5_trace --rom FILE [--region auto|ntsc|pal] --frames N [--out FILE]\n"
          "       mmc5_trace --fixture negative --frames N [--out FILE]\n"
          "       mmc5_trace --rom FILE [--region auto|ntsc|pal] --frames N --check EXPECTED\n"
          "       mmc5_trace --fixture negative --frames N --check EXPECTED\n"
          "       mmc5_trace --surface\n",
          stderr);
}

int main(int argc, char **argv)
{
    static uint8_t image[IMAGE_CAP];
    const char *rom = NULL;
    const char *fixture = NULL;
    const char *out_path = NULL;
    const char *check_path = NULL;
    unsigned long frames = 0u;
    int surface_mode = 0;
    size_t size = 0u;
    enum nesturbator_region_preference preference = NESTURBATOR_REGION_PREFERENCE_AUTO;
    nesturbator_config cfg = NESTURBATOR_CONFIG_INIT;
    nesturbator *inst = NULL;
    int i;

    build_surface();
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc)
            rom = argv[++i];
        else if (strcmp(argv[i], "--fixture") == 0 && i + 1 < argc)
            fixture = argv[++i];
        else if (strcmp(argv[i], "--region") == 0 && i + 1 < argc) {
            if (!parse_region(argv[++i], &preference)) {
                usage();
                return 2;
            }
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc)
            frames = strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc)
            out_path = argv[++i];
        else if (strcmp(argv[i], "--check") == 0 && i + 1 < argc)
            check_path = argv[++i];
        else if (strcmp(argv[i], "--surface") == 0)
            surface_mode = 1;
        else {
            usage();
            return 2;
        }
    }

    if (surface_mode) {
        size_t k;
        for (k = 0u; k < g_surface_count; ++k)
            printf("%s\t%s\n", g_surface[k].label, access_name(g_surface[k].access));
        return 0;
    }
    if (rom == NULL && fixture == NULL) {
        usage();
        return 2;
    }
    if (rom != NULL && frames == 0u) {
        usage();
        return 2;
    }
    if (fixture != NULL) {
        uint8_t variant;
        if (strcmp(fixture, "negative") == 0)
            variant = 3u;
        else {
            usage();
            return 2;
        }
        size = mmc5_fixture_build(image, sizeof image, 0u, variant);
        if (size == 0u) {
            fprintf(stderr, "mmc5_trace: cannot build the owned fixture\n");
            return 1;
        }
        if (frames == 0u)
            frames = 2u;
    } else if (!read_rom(rom, image, &size)) {
        return 1;
    }

    if (nesturbator_create(&cfg, &inst) != NESTURBATOR_OK ||
        nesturbator_load_cartridge_region(inst, image, size, preference) != NESTURBATOR_OK) {
        fprintf(stderr, "mmc5_trace: cannot load the image\n");
        nesturbator_destroy(inst);
        return 1;
    }
    if (!wrap_ops(inst) || !run_frames(inst, frames)) {
        nesturbator_destroy(inst);
        return 1;
    }

    if (check_path != NULL) {
        const int ok = read_expected(check_path) && check_expected();
        nesturbator_destroy(inst);
        return ok ? 0 : 1;
    }
    if (out_path != NULL) {
        FILE *out = fopen(out_path, "w");
        if (out == NULL) {
            fprintf(stderr, "mmc5_trace: cannot write the output\n");
            nesturbator_destroy(inst);
            return 1;
        }
        emit(out);
        fclose(out);
    } else {
        emit(stdout);
    }
    nesturbator_destroy(inst);
    return 0;
}
