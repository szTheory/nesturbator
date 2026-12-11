/* RENDER-01: an MMC3 CPU IRQ through a real 6502 handler to a mid-frame $2005
   scroll, rendered by the real PPU. Self-checking, no golden hash.

   The fixture is an NES 2.0 mapper 4 image with 32 KiB of PRG and 8 KiB of CHR
   RAM. The reset code sits in the fixed last 8 KiB bank at CPU $E000 (PRG offset
   $6000) and the IRQ handler at $E100 (PRG offset $6100). Both vectors point at
   those addresses. PPU memory is filled from C before the CPU runs, with
   rendering off, because an 8 KiB 6502 fill does not finish inside the lines a
   split needs. OAM is cleared to $FF from C so no sprite is in range.

   Hardware rules used below:
   - MMC3 scanline counter (NESdev Wiki "MMC3", "IRQ Specifics"): with the
     background pattern table at $0000 (PPUCTRL bit 4 clear) and the sprite
     pattern table at $1000 (bit 3 set), A12 rises once per rendered line on the
     first sprite-pattern fetch after the dot-257 horizontal copy. The rise is
     filtered to a low of at least three M2 falls. The counter reloads the latch
     on the first clock after $C001, then decrements once per line, and fires
     when it reaches zero with the IRQ enabled. The fixture starts on the
     pre-render line, whose dot-261 sprite fetch is the first clock: a $C000
     latch of L reloads there, so the IRQ fires on line L-1 dot 261.
   - PPU scrolling (NESdev Wiki "PPU scrolling"): a $2005 first write sets t's
     coarse X and the live fine X, a second write sets t's coarse Y and fine Y.
     Dot 257 of each line copies t's horizontal bits to v; v's vertical bits
     change only through inc_y and the pre-render 280-304 copy. Mid-frame a
     $2005 pair changes X for the next line only.
   - IRQ entry and the handler's cycle count: the line rises at dot 261 of line
     L-1. The CPU accepts at the next instruction boundary (at most three
     cycles), the seven-cycle entry sequence runs, then PHA (3), LDA #imm (2)
     and the first STA $2005 (4) put the first write on the bus no earlier than
     dot 309 and no later than dot 318 of line L-1. That is after that line's
     dot-257 copy, so lines L-1 and L keep the old X and line L+1 is the first
     rendered row with the new coarse X. The derivation is the latch plus the
     handler timing, not current output.

   The wrong-timing control raises the latch by one: the IRQ moves to line L,
   the write stays after that line's dot-257 copy, and the split moves to
   L+2. A second control omits $E001 so the IRQ never fires and no split exists;
   a core that ignores the board's IRQ cannot pass either case. */
#include <stdio.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "../ines.h"

#define PLANE_W 512u
#define PLANE_H 480u
#define CONTENT_H 240u
#define CHR_BYTES 2048u
#define NEW_X 64u        /* coarse X 8, fine X 0: a pure horizontal change */
#define SPLIT_LATCH 100u /* IRQ fires on line 100; first new row is 102 */

#define IRQ_IMAGE_CAP 40000u

static uint8_t chr_data[CHR_BYTES];
static uint8_t nt_tiles[2][960];
static uint8_t nt_attr[2][64];
static uint8_t bg_palette[16];
static uint16_t frame[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];

static uint32_t lcg_state;

static uint8_t lcg_next(void)
{
    lcg_state = lcg_state * 1103515245u + 12345u;
    return (uint8_t)(lcg_state >> 16);
}

/* Fixed-seed content: 2 KiB of CHR (tiles 0-127 keep the default MMC3 CHR
   mapping linear through banks 0 and 1), nametable tiles (cx*37 + cy*11 +
   nt*101) & $7f, attributes from the LCG, and 12 distinct background colours. */
static void build_content(void)
{
    lcg_state = 0x20241210u;
    for (unsigned i = 0u; i < sizeof chr_data; i++)
        chr_data[i] = lcg_next();
    for (unsigned nt = 0u; nt < 2u; nt++) {
        for (unsigned cy = 0u; cy < 30u; cy++)
            for (unsigned cx = 0u; cx < 32u; cx++)
                nt_tiles[nt][cy * 32u + cx] = (uint8_t)((cx * 37u + cy * 11u + nt * 101u) & 0x7fu);
        for (unsigned i = 0u; i < 64u; i++)
            nt_attr[nt][i] = lcg_next();
    }
    bg_palette[0] = 0x0fu;
    for (unsigned s = 0u; s < 4u; s++)
        for (unsigned c = 1u; c < 4u; c++)
            bg_palette[s * 4u + c] = (uint8_t)(1u + s * 3u + (c - 1u));
}

/* The native pixel at plane position (px, py), from the bytes above only. */
static uint16_t sample(unsigned px, unsigned py)
{
    px %= PLANE_W;
    py %= PLANE_H;
    unsigned bank = px / 256u;
    unsigned cx = (px % 256u) / 8u;
    unsigned fx = px % 8u;
    unsigned row = py % CONTENT_H;
    unsigned cy = row / 8u;
    unsigned fy = row % 8u;
    unsigned tile = nt_tiles[bank][cy * 32u + cx];
    unsigned lo = chr_data[tile * 16u + fy];
    unsigned hi = chr_data[tile * 16u + 8u + fy];
    unsigned colour = ((lo >> (7u - fx)) & 1u) | (((hi >> (7u - fx)) & 1u) << 1);
    unsigned attr = nt_attr[bank][(cy / 4u) * 8u + cx / 4u];
    unsigned quadrant = ((cy & 2u) << 1) | (cx & 2u);
    unsigned sub = (attr >> quadrant) & 3u;
    return colour == 0u ? bg_palette[0] : bg_palette[sub * 4u + colour];
}

/* Reset code at CPU $E000. SEI, background pattern table $0000 and sprite
   pattern table $1000, initial scroll 0,0, rendering on, then the MMC3 latch,
   reload and enable. With `enable` false the STA $E001 is replaced by three
   NOPs so the spin address and the rest of the timing are unchanged. */
static size_t build_image(uint8_t *out, size_t cap, uint8_t latch, int enable)
{
    uint8_t reset[0x27] = {
        0x78u,               /* SEI */
        0xa9u, 0x40u,        /* LDA #$40 */
        0x8du, 0x17u, 0x40u, /* STA $4017: inhibit the APU frame IRQ */
        0xa9u, 0x08u,        /* LDA #$08 */
        0x8du, 0x00u, 0x20u, /* STA $2000 */
        0xa9u, 0x00u,        /* LDA #$00 */
        0x8du, 0x05u, 0x20u, /* STA $2005 */
        0x8du, 0x05u, 0x20u, /* STA $2005 */
        0xa9u, 0x18u,        /* LDA #$18 */
        0x8du, 0x01u, 0x20u, /* STA $2001 */
        0xa9u, latch,        /* LDA #latch */
        0x8du, 0x00u, 0xc0u, /* STA $C000 */
        0x8du, 0x01u, 0xc0u, /* STA $C001 */
        0x8du, 0x01u, 0xe0u, /* STA $E001 */
        0x58u,               /* CLI */
        0x4cu, 0x24u, 0xe0u, /* JMP $E024 */
    };
    /* IRQ handler at CPU $E100: push A, set the new coarse X, set the Y byte to
       zero, acknowledge, mark CPU RAM $10, pull A, return. */
    uint8_t irq[0x12] = {
        0x48u,               /* PHA */
        0xa9u, NEW_X,        /* LDA #newX */
        0x8du, 0x05u, 0x20u, /* STA $2005 */
        0xa9u, 0x00u,        /* LDA #$00 */
        0x8du, 0x05u, 0x20u, /* STA $2005 */
        0x8du, 0x00u, 0xe0u, /* STA $E000 (acknowledge) */
        0xe6u, 0x10u,        /* INC $10 */
        0x68u,               /* PLA */
        0x40u,               /* RTI */
    };
    struct ines_segment segs[2];
    struct ines_spec spec;

    if (!enable) {
        reset[32] = 0xeau;
        reset[33] = 0xeau;
        reset[34] = 0xeau;
    }
    segs[0].prg_offset = 0x6000u; /* the fixed last 8 KiB bank: CPU $E000 */
    segs[0].bytes = reset;
    segs[0].len = sizeof reset;
    segs[1].prg_offset = 0x6100u; /* CPU $E100 */
    segs[1].bytes = irq;
    segs[1].len = sizeof irq;

    memset(&spec, 0, sizeof spec);
    spec.nes2 = 1u;
    spec.mapper = 4u;
    spec.submapper = 0u;
    spec.prg_16k = 2u;
    spec.chr_8k = 0u;
    spec.mirroring_vertical = 1u;
    spec.segments = segs;
    spec.segment_count = 2u;
    spec.nmi_vector = 0xe000u;
    spec.reset_vector = 0xe000u;
    spec.irq_vector = 0xe100u;
    return ines_build(out, cap, &spec);
}

static struct nesturbator *load_fixture(uint8_t latch, int enable)
{
    static uint8_t image[IRQ_IMAGE_CAP];
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    size_t size = build_image(image, sizeof image, latch, enable);
    CHECK(size != 0u);
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    return (struct nesturbator *)inst;
}

static void write_stream(struct nesturbator *nes, uint16_t addr, const uint8_t *bytes, unsigned n)
{
    nesturbator__ppu_register_write(nes, 0x2006u, (uint8_t)(addr >> 8));
    nesturbator__ppu_register_write(nes, 0x2006u, (uint8_t)(addr & 0xffu));
    for (unsigned i = 0u; i < n; i++)
        nesturbator__ppu_register_write(nes, 0x2007u, bytes[i]);
}

static void run_frame(struct nesturbator *nes)
{
    static int16_t audio[2048];
    nesturbator_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = frame;
    io.video_pitch = NESTURBATOR_WIDTH;
    io.audio = audio;
    io.audio_capacity = 2048u;
    CHECK_EQ_U64(nesturbator_run_frame((nesturbator *)nes, &io), NESTURBATOR_OK);
}

/* Runs up to eight frames until the IRQ handler sets CPU RAM $10, then checks
   every visible row against the independent sampler. `split_row` is the first
   row that must show NEW_X; rows before it must show X 0. `expect_marker`
   distinguishes the negative control, where no IRQ may fire. */
static void run_and_check(uint8_t latch, int enable, unsigned split_row, int expect_marker)
{
    struct nesturbator *nes = load_fixture(latch, enable);
    unsigned marker_frame = 8u;

    memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
    memset(frame, 0xff, sizeof frame);
    write_stream(nes, 0x0000u, chr_data, sizeof chr_data);
    for (unsigned nt = 0u; nt < 2u; nt++) {
        write_stream(nes, (uint16_t)(0x2000u + nt * 0x400u), nt_tiles[nt], 960u);
        write_stream(nes, (uint16_t)(0x23c0u + nt * 0x400u), nt_attr[nt], 64u);
    }
    write_stream(nes, 0x3f00u, bg_palette, sizeof bg_palette);
    /* Reset v and t to the origin so the pre-render vertical and horizontal
       copies set line 0's origin before the CPU's $2005 writes run. */
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u);
    /* Start on the pre-render line so its prefetch fills the shifters before
       visible line 0, exactly as a running PPU would; the reset code arms the
       counter before this line's dot-261 clock. */
    nes->ppu.scanline = 261u;
    nes->ppu.dot = 0u;

    for (unsigned f = 0u; f < 8u; f++) {
        run_frame(nes);
        if (nes->bus.ram[0x10u] != 0u) {
            marker_frame = f;
            break;
        }
    }
    if (expect_marker)
        CHECK(marker_frame < 8u);
    else
        CHECK(marker_frame == 8u);

    unsigned bad_rows = 0u;
    for (unsigned row = 0u; row < NESTURBATOR_HEIGHT; row++) {
        unsigned origin_x = row >= split_row ? NEW_X : 0u;
        uint16_t want[NESTURBATOR_WIDTH];
        const uint16_t *got = &frame[row * NESTURBATOR_WIDTH];
        for (unsigned i = 0u; i < NESTURBATOR_WIDTH; i++)
            /* PPUMASK $18 leaves bit 1 clear, so the left eight background pixels
               show the backdrop; the sampler models the same mask. */
            want[i] = i < 8u ? bg_palette[0] : sample(origin_x + i, row);
        if (memcmp(want, got, sizeof want) == 0)
            continue;
        if (bad_rows++ == 0u) {
            fprintf(stderr, "latch %u: row %u expected X %u, first differing pixel from sampler\n",
                    latch, row, origin_x);
            for (unsigned i = 0u; i < NESTURBATOR_WIDTH; i++)
                if (got[i] != want[i]) {
                    fprintf(stderr, "  first diff px %u core %04x want %04x\n", i, got[i], want[i]);
                    break;
                }
        }
    }
    if (bad_rows != 0u) {
        fprintf(stderr, "latch %u: %u rows differ (expected split at row %u)\n", latch, bad_rows,
                split_row);
        check_failures++;
    }
    nesturbator_destroy((nesturbator *)nes);
}

/* The tracer: latch 100 reloads on the pre-render line and fires on line 99;
   the handler's write lands after line 99's dot-257 copy, so rows 0-100 keep
   X 0 and rows 101-239 show X 64. */
static void test_irq_split(void)
{
    run_and_check(SPLIT_LATCH, 1, SPLIT_LATCH + 1u, 1);
}

/* Wrong-timing control: the latch moves by one, so the split must move by one.
   A core that ignores the counter cannot produce both rows. */
static void test_wrong_timing_control(void)
{
    run_and_check(SPLIT_LATCH + 1u, 1, SPLIT_LATCH + 2u, 1);
}

/* Negative control: with $E001 omitted the IRQ never fires and no split exists,
   so the board's IRQ enable is what the guard depends on. */
static void test_no_irq_no_split(void)
{
    run_and_check(SPLIT_LATCH, 0, NESTURBATOR_HEIGHT, 0);
}

/* The two origins the split switches between must give different rows, or the
   row checks above could pass without any split. */
static void test_origins_differ(void)
{
    for (unsigned row = 0u; row < NESTURBATOR_HEIGHT; row += 17u) {
        uint16_t a[NESTURBATOR_WIDTH];
        uint16_t b[NESTURBATOR_WIDTH];
        for (unsigned i = 0u; i < NESTURBATOR_WIDTH; i++) {
            a[i] = sample(i, row);
            b[i] = sample(NEW_X + i, row);
        }
        CHECK(memcmp(a, b, sizeof a) != 0);
    }
}

int main(void)
{
    build_content();
    test_origins_differ();
    test_irq_split();
    test_wrong_timing_control();
    test_no_irq_no_split();
    CHECK_DONE();
}
