/* MAP-02, D-13: the fetch pipeline dot by dot. Every case loads a synthetic NROM fixture, sets
   the PPU position and registers directly, and single-steps with
   nesturbator__ppu_run_until(nes, ppu_ticks + 8). "After dot N" means the step that leaves
   ppu.dot == N. Expected values come from the NESdev Wiki "PPU scrolling" and "PPU rendering"
   formulas, written out in each comment; they are not copied from the implementation. The
   test board logs PPU address bus bit-12 edges as (level, tick). The dots here are 1-based; the
   MMC3 page's 260 and 324 are 0-based. */
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "../mapper_test.h"
#include "ppu_fixture.h"

/* A fixture with OAM full of $FF (no sprite falls on any line under test), the given PPUCTRL
   and PPUMASK, and the PPU standing after (line, dot). */
static struct nesturbator *start(uint8_t vertical, uint8_t control, uint8_t mask, uint16_t line,
                                 uint16_t dot)
{
    struct nesturbator *nes = ppu_fixture_load(vertical, 0u);
    memset(nes->ppu.oam, 0xff, sizeof nes->ppu.oam);
    nes->ppu.control = control;
    nes->ppu.mask = mask;
    nes->ppu.scanline = line;
    nes->ppu.dot = dot;
    return nes;
}

static void watch_a12(struct nesturbator *nes)
{
    mapper_test_install(nes, NESTURBATOR_WATCH_PPU_A12);
}

/* The log grew by exactly one edge since `before`, of the given level, stamped with the tick of
   the dot just processed. */
static void check_new_edge(const struct nesturbator *nes, unsigned before, uint8_t level)
{
    CHECK_EQ_U64(mapper_test_edge_count, before + 1u);
    if (mapper_test_edge_count == before + 1u) {
        CHECK_EQ_U64(mapper_test_edges[before].level, level);
        CHECK_EQ_U64(mapper_test_edges[before].tick, nes->ppu.ppu_ticks);
    }
}

/* PPU scrolling "Coarse X increment": the horizontal position of v is incremented at dots 8, 16,
   ..., 256, and a carry out of coarse X 31 toggles bit 10. */
static void test_coarse_x_increments(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 0u);
    nes->ppu.v = 0x0000u;
    ppu_fixture_step_to(nes, NULL, 0u, 7u);
    CHECK_EQ_HEX(nes->ppu.v, 0x0000u);
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.v, 0x0001u);
    ppu_fixture_step_to(nes, NULL, 0u, 16u);
    CHECK_EQ_HEX(nes->ppu.v, 0x0002u);
    ppu_fixture_free(nes);

    nes = start(0u, 0u, 0x18u, 0u, 0u);
    ppu_fixture_step_to(nes, NULL, 0u, 7u);
    nes->ppu.v = 0x001fu;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.v, 0x0400u); /* coarse X 31 wraps to 0 and toggles bit 10 */
    ppu_fixture_free(nes);
}

/* PPU scrolling "Y increment" at dot 256, after the coarse X increment of the same dot:
   fine Y below 7 adds 1; at 7 it clears and coarse Y 29 wraps with a bit 11 toggle, 31 wraps
   without one, otherwise coarse Y adds 1. */
static void check_y_increment(uint16_t before, uint16_t expected)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 0u);
    ppu_fixture_step_to(nes, NULL, 0u, 255u);
    nes->ppu.v = before;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.v, expected);
    ppu_fixture_free(nes);
}

static void test_y_increment_at_256(void)
{
    /* fine Y 7, coarse Y 29, coarse X 5: X becomes 6, fine Y 0, coarse Y 0, bit 11 toggles. */
    check_y_increment(0x73a5u, 0x0806u);
    /* coarse Y 31 wraps to 0 with no toggle. */
    check_y_increment(0x73e5u, 0x0006u);
    /* fine Y 2 simply becomes 3. */
    check_y_increment(0x2005u, 0x3006u);
}

/* PPU scrolling: at dot 257, v bits 0-4 and 10 are copied from t. */
static void test_horizontal_copy_at_257(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 0u);
    nes->ppu.t = 0x041fu;
    ppu_fixture_step_to(nes, NULL, 0u, 256u);
    nes->ppu.v = 0x0000u;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.v, 0x041fu);
    ppu_fixture_free(nes);

    /* No vertical copy on a visible line: v is untouched through dot 305. */
    nes = start(0u, 0u, 0x18u, 0u, 0u);
    nes->ppu.t = 0x6ba0u;
    ppu_fixture_step_to(nes, NULL, 0u, 279u);
    nes->ppu.v = 0x7be0u;
    ppu_fixture_step_to(nes, NULL, 0u, 305u);
    CHECK_EQ_HEX(nes->ppu.v, 0x7be0u);
    ppu_fixture_free(nes);
}

/* PPU scrolling: on the pre-render line, dots 280 through 304 copy v bits 5-9 and 11-14 from t
   on every dot. */
static void test_vertical_copy_on_prerender_only(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 261u, 270u);
    nes->ppu.t = 0x6ba0u;
    ppu_fixture_step_to(nes, NULL, 261u, 278u);
    nes->ppu.v = 0x0000u;
    ppu_fixture_step(nes, NULL); /* dot 279 */
    CHECK_EQ_HEX(nes->ppu.v & 0x7be0u, 0x0000u);
    ppu_fixture_step(nes, NULL); /* dot 280 */
    CHECK_EQ_HEX(nes->ppu.v & 0x7be0u, 0x6ba0u);
    ppu_fixture_step_to(nes, NULL, 261u, 290u);
    nes->ppu.v = 0x0000u;
    ppu_fixture_step(nes, NULL); /* dot 291 copies again */
    CHECK_EQ_HEX(nes->ppu.v & 0x7be0u, 0x6ba0u);
    ppu_fixture_step_to(nes, NULL, 261u, 304u);
    nes->ppu.v = 0x0000u;
    ppu_fixture_step(nes, NULL); /* dot 305 does not */
    CHECK_EQ_HEX(nes->ppu.v, 0x0000u);
    ppu_fixture_free(nes);
}

/* PPU scrolling "Tile and attribute fetching": the nametable address is 0x2000 | (v & 0x0FFF),
   the attribute address 0x23C0 | (v & 0x0C00) | ((v >> 4) & 0x38) | ((v >> 2) & 0x07), and the
   pattern address is the PPUCTRL bit 4 table + tile * 16 + fine Y (+ 8 for the high plane). */
static void check_addresses(uint8_t control, uint16_t lo, uint16_t hi)
{
    struct nesturbator *nes = start(0u, control, 0x18u, 0u, 0u);
    nes->ppu.v = 0x10a2u; /* fine Y 1, coarse Y 5, coarse X 2 */
    nesturbator__ppu_write(nes, 0x20a2u, 0x35u);
    ppu_fixture_step_to(nes, NULL, 0u, 1u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x20a2u);
    ppu_fixture_step_to(nes, NULL, 0u, 2u);
    CHECK_EQ_HEX(nes->ppu.bg_nt, 0x35u);
    ppu_fixture_step_to(nes, NULL, 0u, 3u);
    /* 0x23C0 | 0 | ((0x10A2 >> 4) & 0x38 = 0x08) | ((0x10A2 >> 2) & 7 = 0) */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x23c8u);
    ppu_fixture_step_to(nes, NULL, 0u, 5u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, lo);
    ppu_fixture_step_to(nes, NULL, 0u, 7u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, hi);
    ppu_fixture_free(nes);
}

static void test_fetch_addresses(void)
{
    check_addresses(0x00u, 0x0351u, 0x0359u); /* 0x35 * 16 + fine Y 1 */
    check_addresses(0x10u, 0x1351u, 0x1359u);
}

/* PPU rendering: the low pattern plane shifts in 0 and the high plane shifts in 1; the shifters
   are frozen outside dots 2-257 and 322-337. */
static void test_shifter_polarity_and_hold(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 0u);
    ppu_fixture_step_to(nes, NULL, 0u, 1u);
    nes->ppu.bg_shift_lo = 0u;
    nes->ppu.bg_shift_hi = 0u;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_U64(nes->ppu.bg_shift_lo & 1u, 0u);
    CHECK_EQ_U64(nes->ppu.bg_shift_hi & 1u, 1u);
    ppu_fixture_step_to(nes, NULL, 0u, 257u);
    nes->ppu.bg_shift_lo = 0xa5a5u;
    nes->ppu.bg_shift_hi = 0x5a5au;
    nes->ppu.at_shift_lo = 0x3cu;
    nes->ppu.at_shift_hi = 0xc3u;
    ppu_fixture_step_to(nes, NULL, 0u, 321u);
    CHECK_EQ_HEX(nes->ppu.bg_shift_lo, 0xa5a5u);
    CHECK_EQ_HEX(nes->ppu.bg_shift_hi, 0x5a5au);
    CHECK_EQ_HEX(nes->ppu.at_shift_lo, 0x3cu);
    CHECK_EQ_HEX(nes->ppu.at_shift_hi, 0xc3u);
    ppu_fixture_free(nes);
}

/* PPU rendering with BG at $1000 and sprites at $0000 and none on the line: A12 rises on the
   pattern-low address dots 5, 13, ..., 253, falls on the nametable dots 9, 17, ..., 257, rises
   at 325 and 333 (the 0-based 324 and 332 of the MMC3 page) and falls at 329 and 337; the next
   line's dot 0 drives the first tile's low pattern address and rises. -1 is no edge. */
static int expected_edge_bg_at_1000(unsigned n)
{
    if ((n >= 5u && n <= 253u && (n - 5u) % 8u == 0u) || n == 325u || n == 333u || n == 341u)
        return 1;
    if ((n >= 9u && n <= 257u && (n - 9u) % 8u == 0u) || n == 329u || n == 337u)
        return 0;
    return -1;
}

static void test_a12_with_background_at_1000(void)
{
    struct nesturbator *nes = start(0u, 0x10u, 0x18u, 5u, 0u);
    watch_a12(nes);
    ppu_fixture_step_to(nes, NULL, 5u, 1u);
    mapper_test_edge_count = 0u;
    for (unsigned n = 2u; n <= 341u; n++) {
        unsigned before = mapper_test_edge_count;
        ppu_fixture_step(nes, NULL);
        int expect = expected_edge_bg_at_1000(n);
        if (expect < 0) {
            CHECK_EQ_U64(mapper_test_edge_count, before);
        } else {
            check_new_edge(nes, before, (uint8_t)expect);
        }
    }
    CHECK_EQ_U64(nes->ppu.scanline, 6u);
    CHECK_EQ_U64(nes->ppu.dot, 0u);
    ppu_fixture_free(nes);
}

/* Rendering off: the bus shows v on every dot, dot 0 included. [D-09] */
static void test_rendering_off_bus_shows_v(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x00u, 0u, 0u);
    nes->ppu.v = 0x5aaau;
    for (unsigned n = 0u; n < 700u; n++) {
        ppu_fixture_step(nes, NULL);
        CHECK_EQ_HEX(nes->ppu.bus_addr, 0x1aaau); /* 0x5AAA & 0x3FFF */
    }
    ppu_fixture_free(nes);

    nes = start(0u, 0u, 0x00u, 0u, 0u);
    watch_a12(nes);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x10u);
    CHECK_EQ_U64(mapper_test_edge_count, 0u); /* the first write does not change v */
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u);
    check_new_edge(nes, 0u, 1u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u);
    check_new_edge(nes, 1u, 0u);
    (void)nesturbator__ppu_register_read(nes, 0x2007u); /* PPUCTRL bit 2 clear: v 0 -> 1 */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x0001u);
    ppu_fixture_free(nes);
}

/* D-09: lines 240-260 show v even with rendering on. A rise caused by a v change at dot 240 is
   reported on that dot and not deferred. */
static void test_post_render_line_shows_v(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 240u, 230u);
    watch_a12(nes);
    ppu_fixture_step_to(nes, NULL, 240u, 239u);
    nes->ppu.v = 0x1234u;
    ppu_fixture_step(nes, NULL); /* dot 240 */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x1234u);
    check_new_edge(nes, 0u, 1u);
    for (uint16_t dot = 241u; dot <= 258u; dot++) {
        ppu_fixture_step(nes, NULL);
        CHECK_EQ_HEX(nes->ppu.bus_addr, 0x1234u);
        CHECK_EQ_U64(mapper_test_edge_count, 1u);
    }
    ppu_fixture_free(nes);
}

/* D-09: the step from line 239 into line 240 shows v at dot 0, not a pattern address. */
static void test_wrap_into_post_render_shows_v(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 239u, 330u);
    nes->ppu.v = 0x1234u;
    ppu_fixture_step_to(nes, NULL, 240u, 0u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, nes->ppu.v & 0x3fffu);
    ppu_fixture_free(nes);
}

/* Rendering switched off in mid-line: the first dot after the write shows v (D-09). */
static void test_rendering_switched_off_mid_line(void)
{
    struct nesturbator *nes = start(0u, 0x10u, 0x18u, 10u, 0u);
    watch_a12(nes);
    ppu_fixture_step_to(nes, NULL, 10u, 102u); /* a pattern-low read dot with A12 high */
    CHECK_EQ_U64(nes->ppu.bus_addr & 0x1000u, 0x1000u);
    nes->ppu.v = 0x0085u;
    nes->ppu.mask = 0u;
    unsigned before = mapper_test_edge_count;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x0085u);
    check_new_edge(nes, before, 0u);
    ppu_fixture_free(nes);
}

/* D-10: a read dot takes bits 8-13 from live state (PPUCTRL bit 4 and the fetched tile) and
   bits 0-7 from the ALE latch. With nothing changed A12 holds across the pair; a PPUCTRL write
   between them moves it on the read dot. */
static void test_read_dot_high_bits(void)
{
    struct nesturbator *nes = start(0u, 0x10u, 0x18u, 0u, 0u);
    watch_a12(nes);
    nes->ppu.v = 0x5000u; /* fine Y 5 */
    nesturbator__ppu_write(nes, 0x2000u, 0x35u);
    ppu_fixture_step_to(nes, NULL, 0u, 5u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x1355u); /* 0x1000 | 0x35 * 16 | 5 */
    unsigned before = mapper_test_edge_count;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x1355u);
    CHECK_EQ_U64(mapper_test_edge_count, before);
    ppu_fixture_free(nes);

    nes = start(0u, 0x10u, 0x18u, 0u, 0u);
    watch_a12(nes);
    nes->ppu.v = 0x5000u;
    nesturbator__ppu_write(nes, 0x2000u, 0x35u);
    ppu_fixture_step_to(nes, NULL, 0u, 5u);
    nesturbator__ppu_register_write(nes, 0x2000u, 0x00u);
    before = mapper_test_edge_count;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x0355u);
    check_new_edge(nes, before, 0u);
    ppu_fixture_free(nes);
}

/* A $2006 second write applies at once. A write after dot 255 meets the dot-256 coarse X and Y
   increments; a write after dot 257 is not undone by the horizontal copy. [D-11] */
static void test_2006_adjacency(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 0u);
    ppu_fixture_step_to(nes, NULL, 0u, 255u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x05u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x43u);
    CHECK_EQ_HEX(nes->ppu.v, 0x0543u);
    ppu_fixture_step(nes, NULL); /* dot 256: coarse X 3 -> 4 and fine Y 0 -> 1 */
    CHECK_EQ_HEX(nes->ppu.v, 0x1544u);
    ppu_fixture_free(nes);

    nes = start(0u, 0u, 0x18u, 0u, 0u);
    ppu_fixture_step_to(nes, NULL, 0u, 258u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x05u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x43u);
    ppu_fixture_step_to(nes, NULL, 0u, 320u);
    CHECK_EQ_HEX(nes->ppu.v, 0x0543u);
    ppu_fixture_free(nes);
}

/* PPU scrolling "$2007 reads and writes": while rendering, a read increments coarse X and Y
   together at its delayed buffer load and ignores PPUCTRL bit 2. The four-dot delay comes from
   AccuracyCoin TEST_2007_Stress's state-machine table and COMMON MISTAKES text, not NESdev. */
static void test_2007_while_rendering(void)
{
    struct nesturbator *nes = start(0u, 0x04u, 0x18u, 10u, 0u);
    ppu_fixture_step_to(nes, NULL, 10u, 98u);
    nes->ppu.v = 0x2085u;
    (void)nesturbator__ppu_register_read(nes, 0x2007u);
    CHECK_EQ_HEX(nes->ppu.v, 0x2085u); /* the register access no longer increments v at once */
    ppu_fixture_step_to(nes, NULL, 10u, 102u);
    CHECK_EQ_HEX(nes->ppu.v, 0x2085u); /* the fetch on D+4 has completed; load is next */
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_HEX(nes->ppu.v, 0x3086u); /* load increments coarse X 5 -> 6 and fine Y 2 -> 3 */
    ppu_fixture_free(nes);
}

/* Dot 0 of a rendering line drives the low pattern address of the pending tile. On an odd
   frame the skip leaves the dot-339 nametable address on the bus and drops the dot-340 read, so
   with PPUCTRL bit 4 set no rise is logged at dot 0 and the first rise of line 0 is at dot 5,
   where an even frame logged one at dot 0. Recorded as a Phase 9 input. */
static void test_dot_zero_and_odd_frame(void)
{
    /* Even frame, from a visible line. */
    struct nesturbator *nes = start(0u, 0x10u, 0x18u, 0u, 320u);
    watch_a12(nes);
    nesturbator__ppu_write(nes, 0x2001u, 0x35u); /* the second tile's nametable byte */
    ppu_fixture_step_to(nes, NULL, 0u, 340u);
    unsigned before = mapper_test_edge_count;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_U64(nes->ppu.scanline, 1u);
    CHECK_EQ_U64(nes->ppu.dot, 0u);
    CHECK_EQ_U64(nes->ppu.bg_nt, 0x35u);
    CHECK_EQ_HEX(nes->ppu.bus_addr,
                 0x1000u | ((unsigned)nes->ppu.bg_nt << 4) | ((nes->ppu.v >> 12) & 7u));
    check_new_edge(nes, before, 1u);
    ppu_fixture_free(nes);

    /* Even frame, from the pre-render line. */
    nes = start(0u, 0x10u, 0x18u, 261u, 320u);
    watch_a12(nes);
    nesturbator__ppu_write(nes, 0x2001u, 0x35u);
    ppu_fixture_step_to(nes, NULL, 261u, 340u);
    before = mapper_test_edge_count;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_U64(nes->ppu.scanline, 0u);
    CHECK_EQ_U64(nes->ppu.dot, 0u);
    CHECK_EQ_U64(nes->ppu.bg_nt, 0x35u);
    CHECK_EQ_HEX(nes->ppu.bus_addr,
                 0x1000u | ((unsigned)nes->ppu.bg_nt << 4) | ((nes->ppu.v >> 12) & 7u));
    check_new_edge(nes, before, 1u);
    ppu_fixture_free(nes);

    /* Odd frame. */
    nes = start(0u, 0x10u, 0x18u, 261u, 335u);
    nes->ppu.odd_frame = 1u;
    watch_a12(nes);
    ppu_fixture_step_to(nes, NULL, 261u, 339u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2000u | (nes->ppu.v & 0x0fffu));
    uint16_t nt_bus = nes->ppu.bus_addr;
    before = mapper_test_edge_count;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_U64(nes->ppu.scanline, 0u);
    CHECK_EQ_U64(nes->ppu.dot, 0u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, nt_bus);
    CHECK_EQ_U64(mapper_test_edge_count, before);
    for (unsigned dot = 1u; dot <= 4u; dot++) {
        ppu_fixture_step(nes, NULL);
        CHECK_EQ_U64(mapper_test_edge_count, before);
    }
    ppu_fixture_step(nes, NULL); /* dot 5: the low pattern address of the first tile */
    check_new_edge(nes, before, 1u);
    ppu_fixture_free(nes);
}

/* The pre-render line starts after lines that show v, so its dot 0 shows v too: with PPUCTRL bit
   4 set no rise is logged there and the first rise is dot 5, the first tile's pattern-low
   address. blargg mmc3_test_2 4-scanline_timing tests 8 and 9 hold the first clock for that
   setting at dot 5, neither earlier nor later. */
static void test_pre_render_dot_zero_shows_v(void)
{
    struct nesturbator *nes = start(0u, 0x10u, 0x18u, 260u, 330u);
    watch_a12(nes);
    nes->ppu.v = 0x0123u;
    ppu_fixture_step_to(nes, NULL, 260u, 340u);
    unsigned before = mapper_test_edge_count;
    ppu_fixture_step(nes, NULL);
    CHECK_EQ_U64(nes->ppu.scanline, 261u);
    CHECK_EQ_U64(nes->ppu.dot, 0u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, nes->ppu.v & 0x3fffu);
    CHECK_EQ_U64(mapper_test_edge_count, before);
    for (unsigned dot = 1u; dot <= 4u; dot++) {
        ppu_fixture_step(nes, NULL);
        CHECK_EQ_U64(mapper_test_edge_count, before);
    }
    ppu_fixture_step(nes, NULL); /* dot 5 */
    check_new_edge(nes, before, 1u);
    ppu_fixture_free(nes);
}

/* PPU rendering, sprite fetches: dots 257-320 are eight slots of eight dots, two garbage
   nametable accesses then the pattern low (address dot 261 + 8s) and high bytes. A slot with no
   sprite fetches tile $FF, so with sprites at $1000 (or in 8x16 mode, which uses $1FE0-$1FFF)
   A12 rises on 261, 269, ..., 317 (MMC3 page: 260 0-based) and falls on the next slot's
   nametable address, 265, ..., 321. -1 is no edge. */
static int expected_edge_empty_slots_high(unsigned n)
{
    if (n >= 261u && n <= 317u && (n - 261u) % 8u == 0u)
        return 1;
    if (n >= 265u && n <= 321u && (n - 265u) % 8u == 0u)
        return 0;
    return -1;
}

static void check_empty_slots(uint8_t control, int a12_high, uint16_t lo, uint16_t hi)
{
    struct nesturbator *nes = start(0u, control, 0x18u, 5u, 256u);
    /* Plan 41-03: the fetch takes the tile byte from secondary OAM whatever the slot holds, so an
       all-zero secondary OAM (as a fresh fixture has) reads as tile 0. A cleared one holds $FF. */
    memset(nes->ppu.secondary_oam, 0xff, sizeof nes->ppu.secondary_oam);
    watch_a12(nes);
    for (unsigned n = 257u; n <= 321u; n++) {
        unsigned before = mapper_test_edge_count;
        ppu_fixture_step(nes, NULL);
        int expect = a12_high ? expected_edge_empty_slots_high(n) : -1;
        if (expect < 0) {
            CHECK_EQ_U64(mapper_test_edge_count, before);
        } else {
            check_new_edge(nes, before, (uint8_t)expect);
        }
        if (n == 261u)
            CHECK(nes->ppu.bus_addr >= lo && nes->ppu.bus_addr <= hi);
    }
    ppu_fixture_free(nes);
}

static void test_empty_slot_fetches(void)
{
    check_empty_slots(0x08u, 1, 0x1ff0u, 0x1fffu); /* 8x8, sprites at $1000 */
    check_empty_slots(0x00u, 0, 0x0ff0u, 0x0fffu); /* 8x8, sprites at $0000 */
    check_empty_slots(0x20u, 1, 0x1fe0u, 0x1fffu); /* 8x16, tile $FF is odd: $1xxx */
}

/* Slots are fetched in secondary OAM order: sprites at Y 3 and 4 on the next line (row 2 and 1)
   with tiles $10 and $20 put their pattern addresses on dots 261 and 269. */
static void test_sprite_slot_order(void)
{
    struct nesturbator *nes = start(0u, 0x08u, 0x18u, 5u, 0u);
    nes->ppu.oam[0] = 3u;
    nes->ppu.oam[1] = 0x10u;
    nes->ppu.oam[2] = 0u;
    nes->ppu.oam[3] = 0u;
    nes->ppu.oam[4] = 4u;
    nes->ppu.oam[5] = 0x20u;
    nes->ppu.oam[6] = 0u;
    nes->ppu.oam[7] = 8u;
    ppu_fixture_step_to(nes, NULL, 5u, 261u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x1000u + 0x10u * 16u + 2u);
    ppu_fixture_step_to(nes, NULL, 5u, 263u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x1000u + 0x10u * 16u + 2u + 8u);
    ppu_fixture_step_to(nes, NULL, 5u, 269u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x1000u + 0x20u * 16u + 1u);
    ppu_fixture_free(nes);
}

/* PPU scrolling: at dot 257 "the lower eight bits reflect both increments of v that happen on
   dot 256 but the upper six bits have already been reloaded". The address dot uses v before the
   horizontal copy; the read on dot 258 keeps the latched low 8 bits and takes the high 6 from the
   copied v. */
static void test_hybrid_garbage_nametable_read(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 5u, 0u);
    ppu_fixture_step_to(nes, NULL, 5u, 256u);
    nes->ppu.v = 0x0005u;
    nes->ppu.t = 0x0413u;
    ppu_fixture_step(nes, NULL); /* dot 257 */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2005u);
    CHECK_EQ_HEX(nes->ppu.v, 0x0413u);
    ppu_fixture_step(nes, NULL); /* dot 258 */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2405u);
    ppu_fixture_step(nes, NULL); /* dot 259: both halves from the copied v */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2413u);
    ppu_fixture_free(nes);
}

/* BUS-03: a second $2006 write that lands between the PPU address dot and its read dot updates
   v before the read. The address dot at dot 1 (tick 8) drives $2419 and ALE latches $19; the
   second write then sets v = t = $2F00; the read dot at dot 2 (tick 16) rebuilds its high six
   bits from the new v and keeps the ALE low byte, so the bus reads $2F19. The trailing dot 3
   (attribute address) overwrites bus_addr with $2FF0. The wrong-model control is the shipped
   pre-change order: the whole cycle's dots run before the side effect, so the read dot still
   sees the old v and reads $2419. [NESdev Wiki, PPU scrolling; AccuracyCoin TEST_HybridAddresses]
 */
static void test_hybrid_2f19_read(void)
{
    /* The shipped write path: the side effect lands at M2's rise inside cycle(), and the
       trailing catch-up then processes dot 3. Seed the two nametable bytes the old and new
       models would read so the read-dot data still distinguishes them after the full write. */
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 0u);
    nesturbator__ppu_write(nes, 0x2f19u, 0xa5u); /* new v: $2F00 | ALE $19 */
    nesturbator__ppu_write(nes, 0x2419u, 0x5au); /* old v: $2000 | ($2419 & $0FFF) */
    nesturbator__ppu_set_ticks(&nes->ppu, 0u);
    nes->ticks = 0u;
    nes->ppu.dot = 0u;
    nes->ppu.v = 0x2419u;
    nes->ppu.address_latch = 1u;
    nes->ppu.t = 0x2f00u;
    nesturbator__bus_write(nes, 0x2006u, 0x00u);
    CHECK_EQ_HEX(nes->ppu.v, 0x2f00u);
    CHECK_EQ_HEX(nes->ppu.bg_nt, 0xa5u); /* the read dot took its high bits from the new v */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2ff0u);
    ppu_fixture_free(nes);

    /* The read dot observed before dot 3: step the write's own phases by hand. */
    nes = start(0u, 0u, 0x18u, 0u, 0u);
    nesturbator__ppu_set_ticks(&nes->ppu, 0u);
    nes->ticks = 0u;
    nes->ppu.dot = 0u;
    nes->ppu.v = 0x2419u;
    nes->ppu.address_latch = 1u;
    nes->ppu.t = 0x2f00u;
    nes->ticks += 9u;
    nesturbator__ppu_run_until(nes, 9u); /* dot 1, tick 8: the address dot */
    CHECK_EQ_HEX(nes->ppu.ale_latch, 0x19u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2419u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u); /* second write: v = t */
    CHECK_EQ_HEX(nes->ppu.v, 0x2f00u);
    nes->ticks += 15u;
    nesturbator__ppu_run_until(nes, 16u); /* dot 2, tick 16: the read dot */
    printf("CASE hybrid-2f19 read-dot bus=%04x v=%04x ale=%02x\n", (unsigned)nes->ppu.bus_addr,
           (unsigned)nes->ppu.v, (unsigned)nes->ppu.ale_latch);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2f19u);
    nesturbator__ppu_run_until(nes, 24u); /* dot 3 overwrites the read-dot value */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2ff0u);
    ppu_fixture_free(nes);

    /* Wrong-model control: the shipped order applies the side effect after dots 1 and 2, so the
       read dot reports the old v. The case must reject it. */
    nes = start(0u, 0u, 0x18u, 0u, 0u);
    nesturbator__ppu_set_ticks(&nes->ppu, 0u);
    nes->ticks = 0u;
    nes->ppu.dot = 0u;
    nes->ppu.v = 0x2419u;
    nes->ppu.address_latch = 1u;
    nes->ppu.t = 0x2f00u;
    nes->ticks += 9u;
    nesturbator__ppu_run_until(nes, 9u);
    nes->ticks += 15u;
    nesturbator__ppu_run_until(nes, 16u); /* dots 1 and 2 with the old v */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2419u);
    CHECK(nes->ppu.bus_addr != 0x2f19u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u);
    nesturbator__ppu_run_until(nes, 24u);
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2ff0u);
    ppu_fixture_free(nes);
}

/* BUS-03, campaign alignment: the write's own cycle starts on a dot whose
   M2-rise catch-up processes the background nametable read dot first, not the
   address dot. The focused test above starts on the address dot, so the
   pre-fix order (catch up, then apply v = t) still works there; this case
   starts on the address dot's predecessor at dot 201, so the catch-up would
   read the old v ($2C19) before the side effect. With the phase-aware split
   the write applies before the catch-up, so the read dot at dot 202 mixes the
   new v ($2F00) with ALE $19 and reads $2F19 = $A5. Dot 203 then puts the
   attribute address $2FF0 on the bus. */
static void test_hybrid_2f19_read_dot_at_m2_rise(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 201u);
    nesturbator__ppu_write(nes, 0x2f19u, 0xa5u); /* new v: $2F00 | ALE $19 */
    nesturbator__ppu_write(nes, 0x2c19u, 0x5au); /* old v: $2000 | ($2C19 & $0FFF) */
    /* After dot 201 the PPU is at tick 1608; the CPU cycle starts one tick
       before, so its +9 M2-rise catch-up processes dot 202 (the read dot). */
    nesturbator__ppu_set_ticks(&nes->ppu, 201u * 8u);
    nes->ticks = 201u * 8u - 1u;
    nes->ppu.v = 0x2c19u;
    nes->ppu.ale_latch = 0x19u;
    nes->ppu.address_latch = 1u;
    nes->ppu.t = 0x2f00u;
    nesturbator__bus_write(nes, 0x2006u, 0x00u);
    CHECK_EQ_HEX(nes->ppu.v, 0x2f00u);
    CHECK_EQ_HEX(nes->ppu.bg_nt, 0xa5u); /* the read dot took its high bits from the new v */
    CHECK_EQ_HEX(nes->ppu.bus_addr, 0x2ff0u);
    ppu_fixture_free(nes);
}

/* BUS-03, campaign alignment: the AccuracyCoin Hybrid Addresses Test 2 write
   starts at PPU dot 181 during the pattern-low fetch of a tile. Its own cycle
   spans dots 182-184 (the pattern-low read, attribute address and attribute
   read), so the next nametable address dot is 185 and its read dot is 186.
   The console needs v = t after dot 185 (which latches ALE $19 from $2C19,
   the old v plus the dot-184 coarse-X increment) and before dot 186, so the
   read dot rebuilds $2F19 from the new v and the latched low byte. The
   M2-rise order applied v = t after dot 182, three dots too early, so dots
   183-185 used the new v and the read dot saw $2F01. This case starts at dot
   181 with the campaign's v = $4C18 and one following CPU read; it fails when
   the side effect lands before dot 185. [NESdev Wiki, PPU scrolling;
   AccuracyCoin TEST_HybridAddresses] */
static void test_hybrid_2f19_campaign_alignment(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 181u);
    nesturbator__ppu_write(nes, 0x2f19u, 0xcau); /* correct read: new v $2F00 | ALE $19 */
    nesturbator__ppu_write(nes, 0x2c19u, 0x24u); /* address dot 185 with old v $4C19 */
    nesturbator__ppu_write(nes, 0x2c18u, 0x24u); /* old-v read before the coarse-X increment */
    /* The real CPU/PPU phase has ppu_ticks == ticks when a bus cycle starts. */
    nesturbator__ppu_set_ticks(&nes->ppu, 181u * 8u);
    nes->ticks = 181u * 8u;
    nes->ppu.v = 0x4c18u;
    nes->ppu.t = 0x2f00u;
    nes->ppu.address_latch = 1u;
    nesturbator__bus_write(nes, 0x2006u, 0x00u);
    /* One CPU read: its before-close catch-up processes dots 185 and 186. */
    (void)nesturbator__bus_read(nes, 0x0000u);
    CHECK_EQ_HEX(nes->ppu.bg_nt, 0xcau); /* the read dot used $2F19 */
    ppu_fixture_free(nes);
}

/* CR-01: the deferred second $2006 write processes the next address dot one
   PPU dot ahead of the CPU, so a frame that ends on that seam leaves
   ppu_ticks = ticks + 8. A host rewind slot taken at that frame must reload.
   Save immediately after the deferred write (the state a frame boundary can
   leave) and load it into a fresh instance: the loader accepts the one-dot
   lead and restores the same PPU position and ticks. */
static void test_deferred_2006_state_roundtrip(void)
{
    struct nesturbator *nes = start(0u, 0u, 0x18u, 0u, 181u);
    nes->ppu.mask_pending = nes->ppu.mask; /* no $2001 transition pending */
    nesturbator__ppu_set_ticks(&nes->ppu, 181u * 8u);
    nes->ticks = 181u * 8u;
    nes->ppu.v = 0x4c18u;
    nes->ppu.t = 0x2f00u;
    nes->ppu.address_latch = 1u;
    nesturbator__bus_write(nes, 0x2006u, 0x00u);
    /* The deferred path left the PPU one dot past the CPU. */
    CHECK_EQ_U64(nes->ppu.ppu_ticks, nes->ticks + 8u);

    size_t size = nesturbator_state_size(nes);
    CHECK(size != 0u);
    uint8_t *state = (uint8_t *)malloc(size);
    CHECK(state != NULL);
    if (state == NULL) {
        ppu_fixture_free(nes);
        return;
    }
    CHECK_EQ_U64(nesturbator_save_state(nes, state, size), NESTURBATOR_OK);

    struct nesturbator *loaded = start(0u, 0u, 0x18u, 0u, 0u);
    CHECK_EQ_U64(nesturbator_load_state(loaded, state, size), NESTURBATOR_OK);
    CHECK_EQ_U64(loaded->ticks, nes->ticks);
    CHECK_EQ_U64(loaded->ppu.ppu_ticks, nes->ppu.ppu_ticks);
    CHECK_EQ_U64(loaded->ppu.dot, nes->ppu.dot);
    CHECK_EQ_U64(loaded->ppu.scanline, nes->ppu.scanline);
    CHECK_EQ_HEX(loaded->ppu.v, nes->ppu.v);

    free(state);
    ppu_fixture_free(loaded);
    ppu_fixture_free(nes);
}

int main(void)
{
    test_coarse_x_increments();
    test_y_increment_at_256();
    test_horizontal_copy_at_257();
    test_vertical_copy_on_prerender_only();
    test_fetch_addresses();
    test_shifter_polarity_and_hold();
    test_a12_with_background_at_1000();
    test_rendering_off_bus_shows_v();
    test_post_render_line_shows_v();
    test_wrap_into_post_render_shows_v();
    test_rendering_switched_off_mid_line();
    test_read_dot_high_bits();
    test_2006_adjacency();
    test_2007_while_rendering();
    test_dot_zero_and_odd_frame();
    test_pre_render_dot_zero_shows_v();
    test_empty_slot_fetches();
    test_sprite_slot_order();
    test_hybrid_garbage_nametable_read();
    test_hybrid_2f19_read();
    test_hybrid_2f19_read_dot_at_m2_rise();
    test_hybrid_2f19_campaign_alignment();
    test_deferred_2006_state_roundtrip();
    CHECK_DONE();
}
