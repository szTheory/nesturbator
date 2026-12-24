/* Mapper 33 (Taito TC0190) board and admission tests. Every image is authored
   here through tests/ines.h; no third-party bytes are embedded. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "../check.h"
#include "../ines.h"
#include "../latch_fixture.h"

#define JAPANESE_CAP (16u + 8u * INES_PRG_BANK + 16u * INES_CHR_BANK)
#define ADMISSION_CAP (16u + 32u * INES_PRG_BANK + 64u * INES_CHR_BANK)

static struct nesturbator *create(void)
{
    const nesturbator_config config = {.size = (uint32_t)sizeof config,
                                       .abi = NESTURBATOR_ABI_VERSION};
    nesturbator *nes = NULL;
    CHECK_EQ_U64(nesturbator_create(&config, &nes), NESTURBATOR_OK);
    return nes;
}

/* One frame with the buffers the frame API requires. */
static void run_frame(struct nesturbator *nes)
{
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    static int16_t audio[2048];
    nesturbator_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = video;
    io.video_pitch = NESTURBATOR_WIDTH;
    io.audio = audio;
    io.audio_capacity = 2048u;
    CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
}

/* One CPU cycle with no side effect outside the board's clock hook. */
static void run_cycles(struct nesturbator *nes, unsigned count)
{
    for (unsigned i = 0u; i < count; ++i)
        (void)nesturbator__bus_read(nes, 0x0000u);
}

/* One frame hashed over its native pixels and frame metadata (FNV-1a), so a
   resumed instance can be compared with the one it was saved from. */
static uint64_t run_frame_hash(struct nesturbator *nes)
{
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    static int16_t audio[2048];
    const unsigned char *p = (const unsigned char *)video;
    nesturbator_frame io;
    uint64_t h = 14695981039346656037ull;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = video;
    io.video_pitch = NESTURBATOR_WIDTH;
    io.audio = audio;
    io.audio_capacity = 2048u;
    CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
    for (size_t i = 0u; i < sizeof video; ++i)
        h = (h ^ p[i]) * 1099511628211ull;
    h = (h ^ io.frame_number) * 1099511628211ull;
    h = (h ^ io.ticks) * 1099511628211ull;
    h = (h ^ io.audio_count) * 1099511628211ull;
    return h;
}

/* 128 KiB of PRG and 128 KiB of CHR, with a marker in every 1 KiB page. */
static size_t m33_image(uint8_t *image, size_t cap)
{
    const struct ines_spec spec = {
        .mapper = 33u,
        .prg_16k = 8u,
        .chr_8k = 16u,
        .mirroring_vertical = 1u,
        .reset_vector = 0x8000u,
    };
    const size_t size = ines_build(image, cap, &spec);
    if (size == 0u)
        return 0u;
    {
        uint8_t *prg = image + 16u;
        const size_t prg_size = 8u * INES_PRG_BANK;
        for (size_t page = 0u; page < prg_size / 1024u; ++page)
            prg[page * 1024u + 0x100u] = (uint8_t)page;
        for (size_t page = 0u; page < 16u * 8u; ++page) {
            uint8_t *chr = prg + prg_size + page * 1024u;
            memset(chr, 0x80, 1024u);
            chr[0] = (uint8_t)(0x40u + (page & 0x3fu));
            chr[1] = (uint8_t)(page >> 6u);
        }
    }
    return size;
}

/* 128 KiB of PRG and 128 KiB of CHR, with a marker in every 1 KiB page. The
   header is legacy iNES 1 (submapper 0), the path every library row uses. */
static size_t m23_image(uint8_t *image, size_t cap)
{
    const struct ines_spec spec = {
        .mapper = 23u,
        .prg_16k = 8u,
        .chr_8k = 16u,
        .mirroring_vertical = 1u,
        .reset_vector = 0x8000u,
    };
    const size_t size = ines_build(image, cap, &spec);
    if (size == 0u)
        return 0u;
    {
        uint8_t *prg = image + 16u;
        const size_t prg_size = 8u * INES_PRG_BANK;
        for (size_t page = 0u; page < prg_size / 1024u; ++page)
            prg[page * 1024u + 0x100u] = (uint8_t)page;
        for (size_t page = 0u; page < 16u * 8u; ++page) {
            uint8_t *chr = prg + prg_size + page * 1024u;
            memset(chr, 0x80, 1024u);
            chr[0] = (uint8_t)(0x40u + (page & 0x3fu));
            chr[1] = (uint8_t)(page >> 6u);
        }
    }
    return size;
}

/* A NES 2.0 mapper-23 image with a chosen submapper, used for the variant and
   admission cases. PRG RAM is declared only when prg_ram_shift is nonzero. */
static size_t m23_nes2_image(uint8_t *image, size_t cap, uint8_t submapper, uint8_t prg_16k,
                             uint8_t chr_8k, uint8_t prg_ram_shift)
{
    const struct ines_spec spec = {
        .mapper = 23u,
        .nes2 = 1u,
        .submapper = submapper,
        .prg_16k = prg_16k,
        .chr_8k = chr_8k,
        .prg_ram_shift = prg_ram_shift,
        .mirroring_vertical = 1u,
        .reset_vector = 0x8000u,
    };
    const size_t size = ines_build(image, cap, &spec);
    if (size == 0u)
        return 0u;
    {
        uint8_t *prg = image + 16u;
        const size_t prg_size = (size_t)prg_16k * INES_PRG_BANK;
        for (size_t page = 0u; page < prg_size / 1024u; ++page)
            prg[page * 1024u + 0x100u] = (uint8_t)page;
        for (size_t page = 0u; page < (size_t)chr_8k * 8u; ++page) {
            uint8_t *chr = prg + prg_size + page * 1024u;
            memset(chr, 0x80, 1024u);
            chr[0] = (uint8_t)(0x40u + (page & 0x3fu));
            chr[1] = (uint8_t)(page >> 6u);
        }
    }
    return size;
}

static void test_m23_banking(void)
{
    static uint8_t image[JAPANESE_CAP];
    const uint8_t vertical[] = {0u, 1u, 0u, 1u};
    const uint8_t horizontal[] = {0u, 0u, 1u, 1u};
    const uint8_t one_screen_a[] = {0u, 0u, 0u, 0u};
    const uint8_t one_screen_b[] = {1u, 1u, 1u, 1u};
    const size_t size = m23_image(image, sizeof image);
    struct nesturbator *nes;
    CHECK(size != 0u);
    nes = create();

    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nes->cpu.pc, 0x8000u);
    /* Power-on: prg[0] = 0 at $8000, prg[1] = 0 at $A000, $C000 the second-last
       8 KiB bank (14) and $E000 the last (15). */
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 0u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa100u), 0u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc100u), 14u * 8u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe100u), 15u * 8u);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x40u);
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);

    /* The two switchable PRG windows and the fixed upper banks. */
    nesturbator__bus_write(nes, 0x8000u, 1u);
    nesturbator__bus_write(nes, 0xa000u, 2u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 8u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa100u), 16u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc100u), 14u * 8u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe100u), 15u * 8u);
    /* A 5-bit register wraps by true modulo against the 16 8 KiB banks. */
    nesturbator__bus_write(nes, 0x8000u, 0xffu);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.prg[0], 0x1fu);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 15u * 8u);

    /* Eight 1 KiB CHR pages from the low/high register pairs. */
    nesturbator__bus_write(nes, 0x8000u, 0u);
    nesturbator__bus_write(nes, 0xb000u, 6u);
    nesturbator__bus_write(nes, 0xb001u, 0u);
    nesturbator__bus_write(nes, 0xb002u, 7u);
    nesturbator__bus_write(nes, 0xb003u, 0u);
    nesturbator__bus_write(nes, 0xc000u, 8u);
    nesturbator__bus_write(nes, 0xc001u, 0u);
    nesturbator__bus_write(nes, 0xc002u, 9u);
    nesturbator__bus_write(nes, 0xc003u, 0u);
    nesturbator__bus_write(nes, 0xd000u, 10u);
    nesturbator__bus_write(nes, 0xd001u, 0u);
    nesturbator__bus_write(nes, 0xd002u, 11u);
    nesturbator__bus_write(nes, 0xd003u, 0u);
    nesturbator__bus_write(nes, 0xe000u, 12u);
    nesturbator__bus_write(nes, 0xe001u, 0u);
    nesturbator__bus_write(nes, 0xe002u, 13u);
    nesturbator__bus_write(nes, 0xe003u, 0u);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x46u);
    CHECK_EQ_HEX(nes->map.chr_r[1][0], 0x47u);
    CHECK_EQ_HEX(nes->map.chr_r[2][0], 0x48u);
    CHECK_EQ_HEX(nes->map.chr_r[3][0], 0x49u);
    CHECK_EQ_HEX(nes->map.chr_r[4][0], 0x4au);
    CHECK_EQ_HEX(nes->map.chr_r[5][0], 0x4bu);
    CHECK_EQ_HEX(nes->map.chr_r[6][0], 0x4cu);
    CHECK_EQ_HEX(nes->map.chr_r[7][0], 0x4du);

    /* The four mirroring arrangements through $9000. */
    nesturbator__bus_write(nes, 0x9000u, 1u);
    CHECK(memcmp(nes->map.nt, horizontal, sizeof horizontal) == 0);
    nesturbator__bus_write(nes, 0x9000u, 2u);
    CHECK(memcmp(nes->map.nt, one_screen_a, sizeof one_screen_a) == 0);
    nesturbator__bus_write(nes, 0x9000u, 3u);
    CHECK(memcmp(nes->map.nt, one_screen_b, sizeof one_screen_b) == 0);
    nesturbator__bus_write(nes, 0x9000u, 0u);
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);

    /* The latch substitutes into D0 while the presumed RAM is disabled. */
    nesturbator__bus_write(nes, 0x6000u, 1u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u) & 1u, 1u);
    nesturbator__bus_write(nes, 0x6000u, 0u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u) & 1u, 0u);
    /* $7000-$7FFF is always NULL pages and a write there does not latch. */
    CHECK(nes->map.cpu_r[12] == NULL);
    CHECK(nes->map.cpu_w[12] == NULL);
    nesturbator__bus_write(nes, 0x7000u, 1u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.vrc2_latch, 0u);

    /* Enabling the presumed RAM maps 2 KiB mirrored once and stops the latch. */
    nesturbator__bus_write(nes, 0x9002u, 1u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 1u);
    nesturbator__bus_write(nes, 0x6000u, 0xabu);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0xabu);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6800u), 0xabu);
    nesturbator__bus_write(nes, 0x6400u, 0xcdu);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6c00u), 0xcdu);
    CHECK(nesturbator__bus_read(nes, 0x6000u) != 0xcdu);

    /* A state round trip carries every register and rebuilds the pages. */
    {
        const size_t state_size = nesturbator_state_size(nes);
        uint8_t *state = malloc(state_size);
        CHECK(state != NULL);
        if (state != NULL) {
            CHECK_EQ_U64(nesturbator_save_state(nes, state, state_size), NESTURBATOR_OK);
            nesturbator__bus_write(nes, 0x8000u, 5u);
            nesturbator__bus_write(nes, 0x9002u, 0u);
            CHECK_EQ_U64(nesturbator_load_state(nes, state, state_size), NESTURBATOR_OK);
            CHECK_EQ_HEX(nes->mapper.reg.vrc.prg[0], 0u);
            CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 1u);
            CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0xabu);
            free(state);
        }
    }
    nesturbator_destroy(nes);
}

/* The RAM/latch priority and the $9002 collision on the combined/legacy path. */
static void test_m23_priority(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = m23_image(image, sizeof image);
    struct nesturbator *nes;
    CHECK(size != 0u);
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);

    /* $9002 = 0: the presumed RAM is disabled and the latch substitutes. */
    nesturbator__bus_write(nes, 0x9002u, 0u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 0u);
    nesturbator__bus_write(nes, 0x6000u, 1u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u) & 1u, 1u);

    /* $9002 = 1: RAM enabled, swap clear. 2 KiB mirrored once, no latch. */
    nesturbator__bus_write(nes, 0x9002u, 1u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 1u);
    nesturbator__bus_write(nes, 0x6000u, 0x11u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6800u), 0x11u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.vrc2_latch, 1u);

    /* $9002 = 2: RAM disabled, swap set. The PRG windows swap and the latch
       substitutes again. */
    nesturbator__bus_write(nes, 0x8000u, 1u);
    nesturbator__bus_write(nes, 0x9002u, 2u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 2u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 14u * 8u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc100u), 8u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u) & 1u, 1u);

    /* $9002 = 3: RAM enabled and swap set. The latch keeps its last bit. */
    nesturbator__bus_write(nes, 0x9002u, 3u);
    nesturbator__bus_write(nes, 0x6000u, 0x22u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6800u), 0x22u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.vrc2_latch, 1u);
    nesturbator__bus_write(nes, 0x9002u, 0u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u) & 1u, 1u);

    /* $B001 is A0/A1 register 1 (CHR0 high) and A2/A3 register 0 (CHR0 low).
       A naive double mask would write both halves; precedence writes one. */
    nesturbator__bus_write(nes, 0xb000u, 5u);
    nesturbator__bus_write(nes, 0xb001u, 0x0fu);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.chr[0], 0x0f5u);

    /* The recorded $9002 collision: a legacy VRC2b vertical-mirroring write of
       $01 also enables the presumed RAM. */
    nesturbator__bus_write(nes, 0x9002u, 1u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 1u);
    nesturbator__bus_write(nes, 0x6000u, 0x33u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6800u), 0x33u);
    nesturbator_destroy(nes);
}

/* The four header-selected variants, including the submapper-4 refusal. */
static void test_m23_variants(void)
{
    static uint8_t image[ADMISSION_CAP];
    struct nesturbator *nes;

    /* Submapper 3 (VRC2b): latch always, no RAM/swap register, 8-bit CHR. */
    {
        const size_t size = m23_nes2_image(image, sizeof image, 3u, 8u, 16u, 0u);
        CHECK(size != 0u);
        nes = create();
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
        CHECK_EQ_HEX(nes->mapper.submapper, 3u);
        /* $9002 is part of the VRC2b mirroring register, not RAM/swap. */
        nesturbator__bus_write(nes, 0x9002u, 1u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 0u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.mirror, 1u);
        nesturbator__bus_write(nes, 0x6000u, 1u);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u) & 1u, 1u);
        /* 8-bit CHR: bit 8 of the high write is ignored. */
        nesturbator__bus_write(nes, 0xb000u, 5u);
        nesturbator__bus_write(nes, 0xb001u, 0x1fu);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.chr[0], 0x0f5u);
        nesturbator_destroy(nes);
    }
    /* Submapper 1 (VRC4f): no latch, RAM/swap at $9002. */
    {
        const size_t size = m23_nes2_image(image, sizeof image, 1u, 8u, 16u, 7u);
        CHECK(size != 0u);
        nes = create();
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
        CHECK_EQ_HEX(nes->mapper.submapper, 1u);
        nesturbator__bus_write(nes, 0x6000u, 1u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.vrc2_latch, 0u);
        nesturbator__bus_write(nes, 0x9002u, 1u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 1u);
        nesturbator__bus_write(nes, 0x6000u, 0x33u);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6800u), 0x33u);
        nesturbator_destroy(nes);
    }
    /* Submapper 2 (VRC4e): no latch, RAM/swap at $9008; $9002 is mirroring. */
    {
        const size_t size = m23_nes2_image(image, sizeof image, 2u, 8u, 16u, 7u);
        CHECK(size != 0u);
        nes = create();
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
        CHECK_EQ_HEX(nes->mapper.submapper, 2u);
        nesturbator__bus_write(nes, 0x9002u, 1u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 0u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.mirror, 1u);
        nesturbator__bus_write(nes, 0x9008u, 1u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.prg_control, 1u);
        nesturbator__bus_write(nes, 0x6000u, 0x44u);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6800u), 0x44u);
        nesturbator_destroy(nes);
    }
    /* Submapper 4 is refused with the named cause. */
    {
        const size_t size = m23_nes2_image(image, sizeof image, 4u, 8u, 16u, 0u);
        nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
        CHECK(size != 0u);
        CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO,
                                                       NESTURBATOR_LOAD_MODE_STRICT, &info),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(info.check, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER);
    }
}

/* The VRC4 IRQ counter in cycle mode: it counts up to $FF, so a higher latch
   reaches the trip in fewer clocks; the trip reloads from the latch, raises the
   line, and an acknowledge clears it. With E clear neither the counter nor the
   prescaler clocks, and $F003 copies A to E without touching either. */
static void test_m23_irq_counter(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = m23_image(image, sizeof image);
    struct nesturbator *nes;
    unsigned clocks;
    CHECK(size != 0u);

    /* Latch $88: the counter starts at $88 and trips on the 120th clock. */
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_latch, 0u);
    nesturbator__bus_write(nes, 0xf000u, 0x08u);
    nesturbator__bus_write(nes, 0xf001u, 0x08u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_latch, 0x88u);
    nesturbator__bus_write(nes, 0xf002u, 0x06u); /* E set, cycle mode */
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x06u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0x88u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 341u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    for (clocks = 0u; clocks < 300u && nes->mapper.irq == 0u; ++clocks)
        run_cycles(nes, 1u);
    CHECK_EQ_U64(clocks, 120u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0x88u); /* reloaded from the latch */
    CHECK_EQ_U64(nes->mapper.irq, 1u);
    CHECK_EQ_U64(nes->cpu.irq_line, 1u);
    /* The acknowledge clears the line and reloads the counter. */
    nesturbator__bus_write(nes, 0xf002u, 0x06u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_U64(nes->cpu.irq_line, 0u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0x88u);
    /* E clear leaves the counter alone and stops the clock. The write's own
       cycle still clocks (E is set when the clock runs), so the frozen value
       is the counter after the write. */
    nesturbator__bus_write(nes, 0xf002u, 0x04u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x04u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 341u);
    {
        const uint8_t frozen = nes->mapper.reg.vrc.irq_counter;
        run_cycles(nes, 10u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, frozen);
        CHECK_EQ_U64(nes->mapper.irq, 0u);
        /* $F003 copies A to E and acknowledges without touching counter or prescaler. */
        nesturbator__bus_write(nes, 0xf003u, 0x01u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x06u);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, frozen);
        CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 341u);
    }
    nesturbator__bus_write(nes, 0xf003u, 0x00u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x04u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    nesturbator_destroy(nes);

    /* Latch $00 trips on the 256th clock, after the $88 latch: the counter
       counts up, so a larger latch reaches $FF first. */
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    nesturbator__bus_write(nes, 0xf000u, 0x00u);
    nesturbator__bus_write(nes, 0xf001u, 0x00u);
    nesturbator__bus_write(nes, 0xf002u, 0x06u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0x00u);
    for (clocks = 0u; clocks < 300u && nes->mapper.irq == 0u; ++clocks)
        run_cycles(nes, 1u);
    CHECK_EQ_U64(clocks, 256u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0x00u);
    CHECK_EQ_U64(nes->mapper.irq, 1u);
    nesturbator_destroy(nes);
}

/* The owned cycle-mode fixture arms $F002 = $06 with latch $00, so the handler
   at $FF00 runs once per 256 CPU cycles and counts itself in CPU RAM $10. */
static void test_m23_irq_cycle_fixture(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = latch_m23_irq_build(image, sizeof image, 1u, 0x00u);
    struct nesturbator *nes;
    unsigned frames;
    CHECK(size != 0u);
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nes->mapper.reg.vrc.irq_control, 0u);
    for (frames = 0u; frames < 8u; ++frames) {
        run_frame(nes);
        if (nes->bus.ram[0x10u] != 0u)
            break;
    }
    CHECK(frames < 8u);
    CHECK(nes->bus.ram[0x10u] != 0u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x06u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_latch, 0x00u);
    nesturbator_destroy(nes);
}

/* The owned scanline-mode fixture arms $F002 = $02 with latch $00: the counter
   clocks through the 114/114/113 prescaler and trips about once per frame. */
static void test_m23_irq_scanline_fixture(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = latch_m23_irq_build(image, sizeof image, 0u, 0x00u);
    struct nesturbator *nes;
    unsigned frames;
    CHECK(size != 0u);
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    for (frames = 0u; frames < 8u; ++frames) {
        run_frame(nes);
        if (nes->bus.ram[0x10u] != 0u)
            break;
    }
    CHECK(frames < 8u);
    CHECK(nes->bus.ram[0x10u] != 0u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x02u);
    nesturbator_destroy(nes);
}

/* The close-edge rule: on a write cycle the bus clocks the board first and
   applies the register write after, before the interrupt sample. A $F002 write
   with E clear on the trip cycle therefore acknowledges after the clock has
   reloaded the counter, so the write wins and the counter shows the reload. */
static void test_m23_irq_same_cycle_write(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = m23_image(image, sizeof image);
    struct nesturbator *nes;
    CHECK(size != 0u);
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    nesturbator__bus_write(nes, 0xf000u, 0x00u);
    nesturbator__bus_write(nes, 0xf001u, 0x00u);
    nesturbator__bus_write(nes, 0xf002u, 0x06u); /* E set, cycle mode, counter 0 */
    run_cycles(nes, 255u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0xffu);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    /* The write's own cycle clocks first: $FF reloads to 0 and trips. The write
       then clears E and acknowledges. A write-then-clock order would suppress
       the clock (E clear) and leave the counter at $FF. */
    nesturbator__bus_write(nes, 0xf002u, 0x04u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0x00u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x04u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_U64(nes->cpu.irq_line, 0u);
    CHECK_EQ_U64(nes->cpu.irq_captured, 0u);
    run_cycles(nes, 10u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0x00u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    nesturbator_destroy(nes);
}

/* Whether an E-clear $F002 write resets the prescaler is settled by the
   $F003 re-enable, which does not touch it: after 60 scanline cycles the
   prescaler is 161, so a reset to 341 gives the first trip at cycle 114 while
   an untouched 161 would trip at 54. */
static void test_m23_irq_e_clear_prescaler(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = m23_image(image, sizeof image);
    struct nesturbator *nes;
    CHECK(size != 0u);
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    nesturbator__bus_write(nes, 0xf000u, 0x0fu);
    nesturbator__bus_write(nes, 0xf001u, 0x0fu);
    nesturbator__bus_write(nes, 0xf002u, 0x02u); /* E set, scanline mode */
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_latch, 0xffu);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0xffu);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 341u);
    run_cycles(nes, 60u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 161u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0xffu);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    /* E clear: acknowledge, reset the prescaler, leave the counter alone. */
    nesturbator__bus_write(nes, 0xf002u, 0x00u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x00u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 341u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0xffu);
    run_cycles(nes, 50u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 341u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0xffu);
    /* $F003 sets E without touching the counter or prescaler. */
    nesturbator__bus_write(nes, 0xf003u, 0x01u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x02u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 341u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0xffu);
    run_cycles(nes, 113u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 2u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0xffu);
    run_cycles(nes, 1u);
    CHECK_EQ_U64(nes->mapper.irq, 1u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_prescaler, 340u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_counter, 0xffu);
    nesturbator_destroy(nes);
}

/* The IRQ fields round-trip, and a state with the line up while E is clear is
   refused by the cross-field rule. */
static void test_m23_irq_state(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = m23_image(image, sizeof image);
    struct nesturbator *a;
    struct nesturbator *b;
    size_t state_size;
    uint8_t *state;
    CHECK(size != 0u);
    a = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(a, image, size), NESTURBATOR_OK);
    nesturbator__bus_write(a, 0xf000u, 0x0eu);
    nesturbator__bus_write(a, 0xf001u, 0x0fu); /* latch $FE */
    nesturbator__bus_write(a, 0xf002u, 0x06u);
    run_cycles(a, 2u);
    CHECK_EQ_U64(a->mapper.irq, 1u);
    state_size = nesturbator_state_size(a);
    state = malloc(state_size);
    CHECK(state != NULL);
    if (state != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        b = create();
        CHECK_EQ_U64(nesturbator_load_cartridge(b, image, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(b->mapper.irq, 1u);
        CHECK_EQ_HEX(b->mapper.reg.vrc.irq_control, 0x06u);
        CHECK_EQ_HEX(b->mapper.reg.vrc.irq_counter, a->mapper.reg.vrc.irq_counter);
        CHECK_EQ_HEX(b->mapper.reg.vrc.irq_prescaler, a->mapper.reg.vrc.irq_prescaler);
        /* A line up with E clear cannot come from the board. */
        a->mapper.irq = 1u;
        a->mapper.reg.vrc.irq_control = 0x04u;
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_ERR_STATE_INVALID);
        CHECK_EQ_U64(b->mapper.irq, 1u);
        CHECK_EQ_HEX(b->mapper.reg.vrc.irq_control, 0x06u);
        free(state);
        nesturbator_destroy(b);
    }
    nesturbator_destroy(a);
}

/* VRC4e (submapper 2) puts the IRQ registers at $F000/$F004/$F008. The owned
   fixture arms through those addresses and the handler counts itself, so a
   board that decoded A0/A1 for every variant would never trip. */
static void test_m23_irq_vrc4e_fixture(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = latch_m23_irq_variant_build(image, sizeof image, 1u, 2u, 4u, 1u, 0x00u);
    struct nesturbator *nes;
    unsigned frames;
    CHECK(size != 0u);
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nes->mapper.submapper, 2u);
    CHECK_EQ_U64(nes->mapper.reg.vrc.irq_control, 0u);
    for (frames = 0u; frames < 8u; ++frames) {
        run_frame(nes);
        if (nes->bus.ram[0x10u] != 0u)
            break;
    }
    CHECK(frames < 8u);
    CHECK(nes->bus.ram[0x10u] != 0u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x06u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_latch, 0x00u);
    nesturbator_destroy(nes);
}

/* The legacy path (iNES 1, submapper 0) accepts the VRC4e A2/A3 IRQ map too:
   the same $F004/$F008 fixture arms and trips without a NES 2.0 submapper. */
static void test_m23_irq_legacy_vrc4e_fixture(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = latch_m23_irq_variant_build(image, sizeof image, 0u, 0u, 4u, 1u, 0x00u);
    struct nesturbator *nes;
    unsigned frames;
    CHECK(size != 0u);
    nes = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nes->mapper.submapper, 0u);
    for (frames = 0u; frames < 8u; ++frames) {
        run_frame(nes);
        if (nes->bus.ram[0x10u] != 0u)
            break;
    }
    CHECK(frames < 8u);
    CHECK(nes->bus.ram[0x10u] != 0u);
    CHECK_EQ_HEX(nes->mapper.reg.vrc.irq_control, 0x06u);
    nesturbator_destroy(nes);
}

/* VRC2b has no IRQ and no RAM/swap register, so a crafted state that sets E,
   raises the line or writes prg_control is refused by the cross-field rule. */
static void test_m23_vrc2b_state_reject(void)
{
    static uint8_t image[ADMISSION_CAP];
    const size_t size = m23_nes2_image(image, sizeof image, 3u, 8u, 16u, 0u);
    struct nesturbator *a;
    struct nesturbator *b;
    size_t state_size;
    uint8_t *state;
    CHECK(size != 0u);
    a = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(a, image, size), NESTURBATOR_OK);
    state_size = nesturbator_state_size(a);
    state = malloc(state_size);
    CHECK(state != NULL);
    if (state != NULL) {
        b = create();
        CHECK_EQ_U64(nesturbator_load_cartridge(b, image, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_OK);
        /* E set, though the board never writes $F000-$FFFF. */
        a->mapper.reg.vrc.irq_control = 0x02u;
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_ERR_STATE_INVALID);
        a->mapper.reg.vrc.irq_control = 0u;
        /* A nonzero RAM/swap control, though VRC2b has no such register. */
        a->mapper.reg.vrc.prg_control = 1u;
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_ERR_STATE_INVALID);
        a->mapper.reg.vrc.prg_control = 0u;
        /* The line up, though the board cannot raise it. */
        a->mapper.irq = 1u;
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_ERR_STATE_INVALID);
        free(state);
        nesturbator_destroy(b);
    }
    nesturbator_destroy(a);
}

static void test_m33_banking(void)
{
    static uint8_t image[JAPANESE_CAP];
    const uint8_t vertical[] = {0u, 1u, 0u, 1u};
    const uint8_t horizontal[] = {0u, 0u, 1u, 1u};
    const size_t size = m33_image(image, sizeof image);
    struct nesturbator *nes;
    CHECK(size != 0u);
    nes = create();

    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
    CHECK_EQ_HEX(nes->cpu.pc, 0x8000u);
    /* Power-on registers are zero: $8000/$A000 select bank 0, $C000 the
       second-last 8 KiB bank and $E000 the last. */
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 0u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa100u), 0u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc100u), 14u * 8u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe100u), 15u * 8u);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x40u);
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);

    nesturbator__bus_write(nes, 0x8000u, 1u);
    nesturbator__bus_write(nes, 0x8001u, 2u);
    nesturbator__bus_write(nes, 0x8002u, 3u);
    nesturbator__bus_write(nes, 0x8003u, 4u);
    nesturbator__bus_write(nes, 0xa000u, 5u);
    nesturbator__bus_write(nes, 0xa001u, 6u);
    nesturbator__bus_write(nes, 0xa002u, 7u);
    nesturbator__bus_write(nes, 0xa003u, 8u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 8u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa100u), 16u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc100u), 14u * 8u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe100u), 15u * 8u);
    /* The two 2 KiB registers hold the bank number unshifted: value 3 maps
       pages 6 and 7, value 4 maps 8 and 9; the four 1 KiB registers map 5-8. */
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x46u);
    CHECK_EQ_HEX(nes->map.chr_r[1][0], 0x47u);
    CHECK_EQ_HEX(nes->map.chr_r[2][0], 0x48u);
    CHECK_EQ_HEX(nes->map.chr_r[3][0], 0x49u);
    CHECK_EQ_HEX(nes->map.chr_r[4][0], 0x45u);
    CHECK_EQ_HEX(nes->map.chr_r[5][0], 0x46u);
    CHECK_EQ_HEX(nes->map.chr_r[6][0], 0x47u);
    CHECK_EQ_HEX(nes->map.chr_r[7][0], 0x48u);
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);

    /* $8004 aliases $8000 (A2 is ignored), so it is a PRG write, not the 1 KiB
       register; $C000-$FFFF is not decoded at all. Neither touches CHR 2-5. */
    nesturbator__bus_write(nes, 0x8004u, 0x2au); /* prg[0] = $2A, vertical */
    CHECK_EQ_HEX(nes->mapper.reg.tc0190.prg[0], 0x2au);
    CHECK_EQ_HEX(nes->mapper.reg.tc0190.chr[2], 5u);
    nesturbator__bus_write(nes, 0xc000u, 0x3fu);
    CHECK_EQ_HEX(nes->mapper.reg.tc0190.prg[0], 0x2au);
    CHECK_EQ_HEX(nes->mapper.reg.tc0190.chr[5], 8u);

    /* $8000 bit 6 selects mirroring: set is horizontal, clear is vertical. */
    nesturbator__bus_write(nes, 0x8000u, (uint8_t)(0x40u | 1u));
    CHECK(memcmp(nes->map.nt, horizontal, sizeof horizontal) == 0);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 8u);
    nesturbator__bus_write(nes, 0x8000u, 1u);
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);

    /* Register values above the ROM's bank count wrap by true modulo. */
    nesturbator__bus_write(nes, 0x8001u, 0xffu);
    CHECK_EQ_HEX(nes->mapper.reg.tc0190.prg[1], 0x3fu);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa100u), 15u * 8u);
    nesturbator__bus_write(nes, 0x8002u, 0xffu);
    CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x7eu);
    CHECK_EQ_HEX(nes->map.chr_r[1][0], 0x7fu);
    nesturbator__bus_write(nes, 0x8000u, 0xffu);
    CHECK_EQ_HEX(nes->mapper.reg.tc0190.prg[0], 0x3fu);
    CHECK_EQ_HEX(nes->mapper.reg.tc0190.mirror, 1u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8100u), 15u * 8u);

    /* A state round trip carries every register and rebuilds the pages. */
    nesturbator__bus_write(nes, 0x8000u, 1u);
    nesturbator__bus_write(nes, 0x8001u, 2u);
    nesturbator__bus_write(nes, 0x8002u, 3u);
    nesturbator__bus_write(nes, 0x8003u, 4u);
    nesturbator__bus_write(nes, 0xa000u, 5u);
    nesturbator__bus_write(nes, 0xa001u, 6u);
    nesturbator__bus_write(nes, 0xa002u, 7u);
    nesturbator__bus_write(nes, 0xa003u, 8u);
    {
        const size_t state_size = nesturbator_state_size(nes);
        uint8_t *state = malloc(state_size);
        CHECK(state != NULL);
        if (state != NULL) {
            CHECK_EQ_U64(nesturbator_save_state(nes, state, state_size), NESTURBATOR_OK);
            nesturbator__bus_write(nes, 0x8001u, 0u);
            CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa100u), 0u);
            CHECK_EQ_U64(nesturbator_load_state(nes, state, state_size), NESTURBATOR_OK);
            CHECK_EQ_HEX(nes->mapper.reg.tc0190.prg[1], 2u);
            CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa100u), 16u);
            CHECK_EQ_HEX(nes->map.chr_r[0][0], 0x46u);
            free(state);
        }
    }
    nesturbator_destroy(nes);
}

/* The mapper-33 state round-trips end to end: the saved registers restore into
   the same instance and into a fresh one, and the next frame hash matches. */
static void test_m33_state_roundtrip(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = latch_m33_build(image, sizeof image, 0u);
    struct nesturbator *a;
    struct nesturbator *b;
    size_t state_size;
    uint8_t *state;
    uint64_t hash_a, hash_b;
    CHECK(size != 0u);
    a = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(a, image, size), NESTURBATOR_OK);
    /* Two frames run the fixture's boot program; it then jumps to itself, so
       the register writes below are the state the save carries. */
    (void)run_frame_hash(a);
    (void)run_frame_hash(a);
    nesturbator__bus_write(a, 0x8000u, 0x43u); /* PRG bank 3, horizontal */
    nesturbator__bus_write(a, 0x8001u, 0x04u);
    nesturbator__bus_write(a, 0x8002u, 0x05u);
    nesturbator__bus_write(a, 0x8003u, 0x06u);
    nesturbator__bus_write(a, 0xa000u, 0x07u);
    nesturbator__bus_write(a, 0xa001u, 0x08u);
    nesturbator__bus_write(a, 0xa002u, 0x09u);
    nesturbator__bus_write(a, 0xa003u, 0x0au);
    state_size = nesturbator_state_size(a);
    state = malloc(state_size);
    CHECK(state != NULL);
    if (state != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        /* A different register set, then the load restores the saved one. */
        nesturbator__bus_write(a, 0x8000u, 0x00u);
        CHECK_EQ_HEX(nesturbator__map_cpu_read(a, 0x8100u), 0u);
        CHECK_EQ_U64(nesturbator_load_state(a, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_HEX(a->mapper.reg.tc0190.prg[0], 3u);
        b = create();
        CHECK_EQ_U64(nesturbator_load_cartridge(b, image, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_HEX(b->mapper.reg.tc0190.prg[0], 3u);
        CHECK_EQ_HEX(b->mapper.reg.tc0190.prg[1], 4u);
        CHECK_EQ_HEX(b->mapper.reg.tc0190.mirror, 1u);
        for (unsigned i = 0u; i < 6u; ++i)
            CHECK_EQ_HEX(b->mapper.reg.tc0190.chr[i], 5u + i);
        /* Bank 3 is 1 KiB pages 24-31; the fixture marks page 24 at $8100. */
        CHECK_EQ_HEX(nesturbator__map_cpu_read(b, 0x8100u), 24u);
        hash_a = run_frame_hash(a);
        hash_b = run_frame_hash(b);
        CHECK_EQ_U64(hash_a, hash_b);
        free(state);
        nesturbator_destroy(b);
    }
    nesturbator_destroy(a);
}

/* Mapper 33 has no IRQ, so a state that carries the line up is refused by the
   cross-field rule. */
static void test_m33_irq_state(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = m33_image(image, sizeof image);
    struct nesturbator *a;
    struct nesturbator *b;
    size_t state_size;
    uint8_t *state;
    CHECK(size != 0u);
    a = create();
    CHECK_EQ_U64(nesturbator_load_cartridge(a, image, size), NESTURBATOR_OK);
    state_size = nesturbator_state_size(a);
    state = malloc(state_size);
    CHECK(state != NULL);
    if (state != NULL) {
        b = create();
        CHECK_EQ_U64(nesturbator_load_cartridge(b, image, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_OK);
        a->mapper.irq = 1u;
        CHECK_EQ_U64(nesturbator_save_state(a, state, state_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(b, state, state_size), NESTURBATOR_ERR_STATE_INVALID);
        free(state);
        nesturbator_destroy(b);
    }
    nesturbator_destroy(a);
}

struct admission_row {
    uint8_t prg_16k, chr_8k, submapper, battery, ram_shift, trainer, prg_zero, pal;
    enum nesturbator_cartridge_check want;
};

static void test_m33_admission(void)
{
    static uint8_t image[ADMISSION_CAP];
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
    static const struct admission_row rows[] = {
        {8u, 16u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {32u, 64u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {33u, 16u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {8u, 65u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {8u, 16u, 1u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {8u, 16u, 0u, 0u, 0u, 0u, 1u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {8u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {8u, 16u, 0u, 1u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {8u, 16u, 0u, 0u, 7u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {8u, 16u, 0u, 0u, 0u, 1u, 0u, 0u, NESTURBATOR_CART_CHECK_TRAINER},
        {8u, 16u, 0u, 0u, 0u, 0u, 0u, 1u, NESTURBATOR_CART_CHECK_PAL_BOARD},
    };
    for (size_t i = 0u; i < sizeof rows / sizeof rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = 33u,
            .nes2 = 1u,
            .submapper = rows[i].submapper,
            .prg_16k = rows[i].prg_16k,
            .chr_8k = rows[i].chr_8k,
            .battery = rows[i].battery,
            .prg_ram_shift = rows[i].ram_shift,
            .trainer = rows[i].trainer != 0u ? trainer : NULL,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
        nesturbator_status status;
        CHECK(size != 0u);
        if (rows[i].prg_zero != 0u)
            image[4] = 0u;
        if (rows[i].pal != 0u)
            image[12] = 1u;
        if (rows[i].pal != 0u)
            status = nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                       NESTURBATOR_REGION_PREFERENCE_PAL,
                                                       NESTURBATOR_LOAD_MODE_REGIONAL, &info);
        else
            status = nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO,
                                                       NESTURBATOR_LOAD_MODE_STRICT, &info);
        CHECK_EQ_U64(status, NESTURBATOR_OK);
        CHECK_EQ_U64(info.check, rows[i].want);
    }
}

/* The profile admits an 8 KiB PRG image (one 8 KiB bank), which iNES 1 cannot
   express. A NES 2.0 exponent header declares it: byte 4 = 13 << 2 (2^13 =
   8192) and byte 9's low nibble = $0F selects the exponent form. */
static size_t m33_eight_kib_prg_image(uint8_t *image, size_t cap)
{
    static uint8_t full[ADMISSION_CAP];
    const struct ines_spec spec = {
        .mapper = 33u,
        .nes2 = 1u,
        .prg_16k = 1u,
        .chr_8k = 1u,
        .mirroring_vertical = 1u,
        .reset_vector = 0xe000u,
    };
    const size_t size = ines_build(full, sizeof full, &spec);
    const size_t prg_size = 8192u;
    const size_t chr_size = INES_CHR_BANK;
    const size_t total = 16u + prg_size + chr_size;
    if (size == 0u || cap < total)
        return 0u;
    memcpy(image, full, 16u + prg_size);                           /* header and first 8 KiB PRG */
    memcpy(image + 16u + prg_size, full + 16u + 16384u, chr_size); /* CHR after the 16 KiB PRG */
    image[4] = (uint8_t)(13u << 2u);                               /* 2^13 = 8192, exponent form */
    image[9] = 0x0fu;                                              /* PRG size LSB: exponent form */
    return total;
}

static void test_m33_eight_kib_prg_admission(void)
{
    static uint8_t image[ADMISSION_CAP];
    nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
    const size_t size = m33_eight_kib_prg_image(image, sizeof image);
    CHECK(size != 0u);
    CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                   NESTURBATOR_REGION_PREFERENCE_AUTO,
                                                   NESTURBATOR_LOAD_MODE_STRICT, &info),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(info.check, NESTURBATOR_CART_CHECK_OK);
    CHECK_EQ_U64(info.prg_size, 8192u);
}

static void test_m23_admission(void)
{
    static uint8_t image[ADMISSION_CAP];
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
    static const struct admission_row rows[] = {
        {8u, 16u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {16u, 64u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {32u, 64u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {8u, 16u, 1u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {8u, 16u, 2u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {8u, 16u, 3u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {8u, 16u, 0u, 0u, 7u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {8u, 16u, 4u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {33u, 16u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {8u, 65u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {8u, 16u, 0u, 0u, 0u, 0u, 1u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {8u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {8u, 16u, 0u, 0u, 6u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {8u, 16u, 0u, 1u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {8u, 16u, 0u, 1u, 7u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {8u, 16u, 0u, 0u, 0u, 1u, 0u, 0u, NESTURBATOR_CART_CHECK_TRAINER},
        {8u, 16u, 0u, 0u, 0u, 0u, 0u, 1u, NESTURBATOR_CART_CHECK_PAL_BOARD},
    };
    for (size_t i = 0u; i < sizeof rows / sizeof rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = 23u,
            .nes2 = 1u,
            .submapper = rows[i].submapper,
            .prg_16k = rows[i].prg_16k,
            .chr_8k = rows[i].chr_8k,
            .battery = rows[i].battery,
            .prg_ram_shift = rows[i].ram_shift,
            .trainer = rows[i].trainer != 0u ? trainer : NULL,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
        nesturbator_status status;
        CHECK(size != 0u);
        if (rows[i].prg_zero != 0u)
            image[4] = 0u;
        if (rows[i].pal != 0u)
            image[12] = 1u;
        if (rows[i].pal != 0u)
            status = nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                       NESTURBATOR_REGION_PREFERENCE_PAL,
                                                       NESTURBATOR_LOAD_MODE_REGIONAL, &info);
        else
            status = nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO,
                                                       NESTURBATOR_LOAD_MODE_STRICT, &info);
        CHECK_EQ_U64(status, NESTURBATOR_OK);
        CHECK_EQ_U64(info.check, rows[i].want);
    }
}

static int expect_mismatch(uint64_t actual, uint64_t wrong)
{
    return actual != wrong;
}

static struct nesturbator *load_negative_image(const uint8_t *image, size_t size)
{
    const nesturbator_config config = {.size = (uint32_t)sizeof config,
                                       .abi = NESTURBATOR_ABI_VERSION};
    nesturbator *nes = NULL;
    if (size == 0u || nesturbator_create(&config, &nes) != NESTURBATOR_OK)
        return NULL;
    if (nesturbator_load_cartridge(nes, image, size) != NESTURBATOR_OK) {
        nesturbator_destroy(nes);
        return NULL;
    }
    return nes;
}

/* Oracle sensitivity: if the board silently stopped banking, the observed
   register would stay at the wrong expectation and the control would fail. */
static int negative_m33(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = m33_image(image, sizeof image);
    struct nesturbator *nes = load_negative_image(image, size);
    if (nes == NULL)
        return 0;
    const uint8_t wrong = nes->mapper.reg.tc0190.prg[0];
    nesturbator__bus_write(nes, 0x8000u, 1u);
    const uint8_t actual = nes->mapper.reg.tc0190.prg[0];
    const int mapped = nesturbator__map_cpu_read(nes, 0x8100u) == 8u;
    nesturbator_destroy(nes);
    return mapped && actual == 1u && expect_mismatch(actual, wrong);
}

/* Oracle sensitivity for mapper 23: a board that silently stopped banking,
   stopped substituting the latch or stopped implementing the VRC4 IRQ would
   leave the observed value at the wrong expectation and the control would
   fail. */
static int negative_m23(void)
{
    static uint8_t image[JAPANESE_CAP];
    const size_t size = m23_image(image, sizeof image);
    struct nesturbator *nes = load_negative_image(image, size);
    if (nes == NULL)
        return 0;
    const uint8_t wrong = nes->mapper.reg.vrc.prg[0];
    nesturbator__bus_write(nes, 0x8000u, 1u);
    const uint8_t actual = nes->mapper.reg.vrc.prg[0];
    const int mapped = nesturbator__map_cpu_read(nes, 0x8100u) == 8u;
    nesturbator__bus_write(nes, 0x6000u, 1u);
    const int latched = (nesturbator__bus_read(nes, 0x6000u) & 1u) == 1u;
    nesturbator__bus_write(nes, 0xf000u, 0x0eu);
    nesturbator__bus_write(nes, 0xf001u, 0x0fu); /* latch $FE */
    nesturbator__bus_write(nes, 0xf002u, 0x06u); /* E set, cycle mode */
    (void)nesturbator__bus_read(nes, 0x0000u);
    (void)nesturbator__bus_read(nes, 0x0000u);
    const int irq_tripped = nes->mapper.irq == 1u;
    nesturbator__bus_write(nes, 0xf002u, 0x06u);
    const int irq_cleared = nes->mapper.irq == 0u;
    nesturbator_destroy(nes);
    return mapped && latched && irq_tripped && irq_cleared && actual == 1u &&
           expect_mismatch(actual, wrong);
}

static int run_negative(const char *group)
{
    const struct {
        const char *name;
        int (*test)(void);
    } controls[] = {
        {"m33", negative_m33},
        {"m23", negative_m23},
    };
    for (size_t i = 0u; i < sizeof controls / sizeof controls[0]; ++i) {
        if (strcmp(group, controls[i].name) == 0) {
            if (controls[i].test())
                return 0;
            fprintf(stderr, "mapper 33 negative control %s did not reject the wrong expectation\n",
                    group);
            return 1;
        }
    }
    fprintf(stderr, "usage: core.mapper_japanese --negative m33|m23\n");
    return 2;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "--negative") == 0)
        return run_negative(argc == 3 ? argv[2] : "");
    test_m33_banking();
    test_m33_state_roundtrip();
    test_m33_irq_state();
    test_m33_admission();
    test_m33_eight_kib_prg_admission();
    test_m23_banking();
    test_m23_priority();
    test_m23_variants();
    test_m23_irq_counter();
    test_m23_irq_cycle_fixture();
    test_m23_irq_scanline_fixture();
    test_m23_irq_vrc4e_fixture();
    test_m23_irq_legacy_vrc4e_fixture();
    test_m23_irq_same_cycle_write();
    test_m23_irq_e_clear_prescaler();
    test_m23_irq_state();
    test_m23_vrc2b_state_reject();
    test_m23_admission();
    CHECK_DONE();
}
