/* PIC-01, D-11: the backdrop override. With background and sprites both off and v in
   $3F00-$3FFF, the picture shows the palette entry at v instead of entry 0.
   [NESdev Wiki, PPU palettes, Backdrop override]

   Every expected pixel is derived by hand. The palette goes in through $2006/$2007 as $11 + i for
   entry i, so entry 0 holds $11, entry 5 $16, entry $15 $26 and entry $1F $30; a write to one of
   the four sprite aliases carries the value of the entry it mirrors. A native pixel is that byte,
   masked with $30 under greyscale ($2001 bit 0), with $2001 bits 5-7 in bits 6-8.

   No case depends on the dot at which a $2006 or $2007 change shows: writes during a frame land
   in horizontal blank and only later lines are compared.

   --negative expects the entry at v while v is outside palette memory and exits 0 only when the
   frame was drawn and that expectation fails. */
#include <stdio.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "ppu_fixture.h"

#define PIXELS (NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT)
#define UNDRAWN 0xffffu

static uint16_t frame[PIXELS];

static void set_address(struct nesturbator *nes, uint16_t addr)
{
    nesturbator__ppu_register_write(nes, 0x2006u, (uint8_t)(addr >> 8));
    nesturbator__ppu_register_write(nes, 0x2006u, (uint8_t)(addr & 0xffu));
}

/* A loaded PPU at the start of the pre-render line with the palette in place, both layers off
   and no sprite on any line. */
static struct nesturbator *load(void)
{
    struct nesturbator *nes = ppu_fixture_load(1u, 1u);
    memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
    set_address(nes, 0x3f00u);
    for (unsigned i = 0u; i < 32u; i++) {
        unsigned entry = (i & 0x13u) == 0x10u ? (i & 0x0fu) : i;
        nesturbator__ppu_register_write(nes, 0x2007u, (uint8_t)(0x11u + entry));
    }
    /* The chip never stores the alias slots; a read that skipped the mirroring would show these. */
    for (unsigned i = 0x10u; i < 0x20u; i += 4u)
        nes->ppu.palette[i] = 0x3fu;
    set_address(nes, 0x0000u);
    for (unsigned i = 0u; i < PIXELS; i++)
        frame[i] = UNDRAWN;
    nes->ppu.video_output = frame;
    nes->ppu.video_pitch = NESTURBATOR_WIDTH;
    nes->ppu.scanline = 261u;
    nes->ppu.dot = 0u;
    return nes;
}

/* Lines first..last against one pixel value; reports the first mismatch. */
static void expect_lines(const char *name, unsigned first, unsigned last, uint16_t want)
{
    unsigned bad = 0u;
    for (unsigned i = first * NESTURBATOR_WIDTH; i < (last + 1u) * NESTURBATOR_WIDTH; i++) {
        if (frame[i] == want)
            continue;
        if (bad++ == 0u)
            fprintf(stderr, "%s: x %u y %u is $%03X, expected $%03X\n", name, i % NESTURBATOR_WIDTH,
                    i / NESTURBATOR_WIDTH, (unsigned)frame[i], (unsigned)want);
    }
    CHECK_EQ_U64(bad, 0u);
}

/* One frame with both layers off, `mask` in $2001 and `v` in the address register. v is set
   directly so bit 14, which $2006 cannot set, can be tested too. */
static void draw_off(uint8_t mask, uint16_t v)
{
    struct nesturbator *nes = load();
    nesturbator__ppu_register_write(nes, 0x2001u, mask);
    nes->ppu.v = v;
    ppu_fixture_step_to(nes, NULL, 239u, 256u);
    ppu_fixture_free(nes);
}

struct address_case {
    const char *name;
    uint16_t v;
    uint16_t want;
};

static const struct address_case addresses[] = {
    {"v $3F00", 0x3f00u, 0x11u},
    {"v $3F05", 0x3f05u, 0x16u},
    {"v $3F10 shows the entry stored at $3F00", 0x3f10u, 0x11u},
    {"v $3F14 shows the entry stored at $3F04", 0x3f14u, 0x15u},
    {"v $3F1F", 0x3f1fu, 0x30u},
    {"v $3F25 mirrors $3F05", 0x3f25u, 0x16u},
    {"v $3FFF", 0x3fffu, 0x30u},
    {"v $7F05, bit 14 is not on the bus", 0x7f05u, 0x16u},
    {"v $3EFF is outside palette memory", 0x3effu, 0x11u},
    {"v $2000 is outside palette memory", 0x2000u, 0x11u},
    {"v $2F05 is outside palette memory", 0x2f05u, 0x11u},
    {"v $0005 is outside palette memory", 0x0005u, 0x11u},
};

struct mask_case {
    const char *name;
    uint8_t mask;
    uint16_t at_v;     /* v = $3F15, entry $26 */
    uint16_t backdrop; /* v = $2000, entry $11 */
};

static const struct mask_case masks[] = {
    {"plain", 0x00u, 0x026u, 0x011u},
    {"left-column bits set, layers off", 0x06u, 0x026u, 0x011u},
    {"greyscale", 0x01u, 0x020u, 0x010u},
    {"emphasis bit 5", 0x20u, 0x066u, 0x051u},
    {"emphasis bit 6", 0x40u, 0x0a6u, 0x091u},
    {"emphasis bit 7", 0x80u, 0x126u, 0x111u},
    {"greyscale and all emphasis", 0xe1u, 0x1e0u, 0x1d0u},
};

/* One layer on: no override, so the frame is the backdrop although v is in palette memory. v is
   put back before every dot, because the fetch pipeline moves it. The nametable and CHR RAM are
   empty and no sprite is in range, so every pixel is entry 0. */
static void one_layer(const char *name, uint8_t mask)
{
    struct nesturbator *nes = load();
    nesturbator__ppu_register_write(nes, 0x2001u, mask);
    for (unsigned guard = 0u; guard < 200000u; guard++) {
        if (nes->ppu.scanline == 239u && nes->ppu.dot == 256u)
            break;
        nes->ppu.v = 0x3f05u;
        ppu_fixture_step(nes, NULL);
    }
    CHECK_EQ_U64(nes->ppu.scanline, 239u);
    CHECK_EQ_U64(nes->ppu.mask, mask);
    ppu_fixture_free(nes);
    expect_lines(name, 0u, 239u, 0x11u);
}

/* A $2006 write in mid-frame with rendering off changes what the later lines show. */
static void address_change_mid_frame(void)
{
    struct nesturbator *nes = load();
    set_address(nes, 0x3f05u);
    ppu_fixture_step_to(nes, NULL, 100u, 300u);
    set_address(nes, 0x3f02u);
    ppu_fixture_step_to(nes, NULL, 239u, 256u);
    ppu_fixture_free(nes);
    expect_lines("before the second address", 0u, 100u, 0x16u);
    expect_lines("after the second address", 101u, 239u, 0x13u);
}

/* Rendering on, then off in horizontal blank: v holds a scroll position, so the backdrop shows,
   until an address in palette memory is written. */
static void disable_mid_frame(void)
{
    struct nesturbator *nes = load();
    nesturbator__ppu_register_write(nes, 0x2001u, 0x0au);
    ppu_fixture_step_to(nes, NULL, 100u, 300u);
    nesturbator__ppu_register_write(nes, 0x2001u, 0x00u);
    ppu_fixture_step_to(nes, NULL, 120u, 300u);
    CHECK((nes->ppu.v & 0x3f00u) != 0x3f00u);
    set_address(nes, 0x3f07u);
    ppu_fixture_step_to(nes, NULL, 239u, 256u);
    ppu_fixture_free(nes);
    expect_lines("rendering on and then off", 0u, 120u, 0x11u);
    expect_lines("palette address after the disable", 121u, 239u, 0x18u);
}

static int negative_control(void)
{
    draw_off(0x00u, 0x2005u);
    unsigned undrawn = 0u;
    unsigned differ = 0u;
    for (unsigned i = 0u; i < PIXELS; i++) {
        undrawn += frame[i] == UNDRAWN;
        differ += frame[i] != 0x16u;
    }
    if (check_failures != 0 || undrawn != 0u || differ == 0u) {
        fprintf(stderr, "negative control: %u pixels undrawn, %u differ from entry 5\n", undrawn,
                differ);
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--negative") == 0)
        return negative_control();
    CHECK_EQ_U64((uint64_t)argc, 1u);
    for (unsigned i = 0u; i < sizeof addresses / sizeof addresses[0]; i++) {
        draw_off(0x00u, addresses[i].v);
        expect_lines(addresses[i].name, 0u, 239u, addresses[i].want);
    }
    for (unsigned i = 0u; i < sizeof masks / sizeof masks[0]; i++) {
        draw_off(masks[i].mask, 0x3f15u);
        expect_lines(masks[i].name, 0u, 239u, masks[i].at_v);
        draw_off(masks[i].mask, 0x2000u);
        expect_lines(masks[i].name, 0u, 239u, masks[i].backdrop);
    }
    one_layer("background only", 0x0au);
    one_layer("background only, left column hidden", 0x08u);
    one_layer("sprites only", 0x14u);
    one_layer("sprites only, left column hidden", 0x10u);
    address_change_mid_frame();
    disable_mid_frame();
    CHECK_DONE();
}
