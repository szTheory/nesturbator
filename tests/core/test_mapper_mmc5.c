/* Owned mapper-5 (MMC5) tracer tests: the loader, the board, the bus read and
   notify seams, the PPU fetch seam and the state round trip. The fixture is
   generated in memory; the expected marker tables below are literal and
   independent of its builder arithmetic. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "nesturbator.h"
#include "../check.h"
#include "../mmc5_fixture.h"

/* PRG page p (1 KiB) holds 0x10 + p. */
static const uint8_t prg_markers[128] = {
    0x10u, 0x11u, 0x12u, 0x13u, 0x14u, 0x15u, 0x16u, 0x17u, 0x18u, 0x19u, 0x1au, 0x1bu, 0x1cu,
    0x1du, 0x1eu, 0x1fu, 0x20u, 0x21u, 0x22u, 0x23u, 0x24u, 0x25u, 0x26u, 0x27u, 0x28u, 0x29u,
    0x2au, 0x2bu, 0x2cu, 0x2du, 0x2eu, 0x2fu, 0x30u, 0x31u, 0x32u, 0x33u, 0x34u, 0x35u, 0x36u,
    0x37u, 0x38u, 0x39u, 0x3au, 0x3bu, 0x3cu, 0x3du, 0x3eu, 0x3fu, 0x40u, 0x41u, 0x42u, 0x43u,
    0x44u, 0x45u, 0x46u, 0x47u, 0x48u, 0x49u, 0x4au, 0x4bu, 0x4cu, 0x4du, 0x4eu, 0x4fu, 0x50u,
    0x51u, 0x52u, 0x53u, 0x54u, 0x55u, 0x56u, 0x57u, 0x58u, 0x59u, 0x5au, 0x5bu, 0x5cu, 0x5du,
    0x5eu, 0x5fu, 0x60u, 0x61u, 0x62u, 0x63u, 0x64u, 0x65u, 0x66u, 0x67u, 0x68u, 0x69u, 0x6au,
    0x6bu, 0x6cu, 0x6du, 0x6eu, 0x6fu, 0x70u, 0x71u, 0x72u, 0x73u, 0x74u, 0x75u, 0x76u, 0x77u,
    0x78u, 0x79u, 0x7au, 0x7bu, 0x7cu, 0x7du, 0x7eu, 0x7fu, 0x80u, 0x81u, 0x82u, 0x83u, 0x84u,
    0x85u, 0x86u, 0x87u, 0x88u, 0x89u, 0x8au, 0x8bu, 0x8cu, 0x8du, 0x8eu, 0x8fu,
};

/* CHR page b byte 0 holds 0x40 + (b & 0x3F). */
static const uint8_t chr_low_markers[128] = {
    0x40u, 0x41u, 0x42u, 0x43u, 0x44u, 0x45u, 0x46u, 0x47u, 0x48u, 0x49u, 0x4au, 0x4bu, 0x4cu,
    0x4du, 0x4eu, 0x4fu, 0x50u, 0x51u, 0x52u, 0x53u, 0x54u, 0x55u, 0x56u, 0x57u, 0x58u, 0x59u,
    0x5au, 0x5bu, 0x5cu, 0x5du, 0x5eu, 0x5fu, 0x60u, 0x61u, 0x62u, 0x63u, 0x64u, 0x65u, 0x66u,
    0x67u, 0x68u, 0x69u, 0x6au, 0x6bu, 0x6cu, 0x6du, 0x6eu, 0x6fu, 0x70u, 0x71u, 0x72u, 0x73u,
    0x74u, 0x75u, 0x76u, 0x77u, 0x78u, 0x79u, 0x7au, 0x7bu, 0x7cu, 0x7du, 0x7eu, 0x7fu, 0x40u,
    0x41u, 0x42u, 0x43u, 0x44u, 0x45u, 0x46u, 0x47u, 0x48u, 0x49u, 0x4au, 0x4bu, 0x4cu, 0x4du,
    0x4eu, 0x4fu, 0x50u, 0x51u, 0x52u, 0x53u, 0x54u, 0x55u, 0x56u, 0x57u, 0x58u, 0x59u, 0x5au,
    0x5bu, 0x5cu, 0x5du, 0x5eu, 0x5fu, 0x60u, 0x61u, 0x62u, 0x63u, 0x64u, 0x65u, 0x66u, 0x67u,
    0x68u, 0x69u, 0x6au, 0x6bu, 0x6cu, 0x6du, 0x6eu, 0x6fu, 0x70u, 0x71u, 0x72u, 0x73u, 0x74u,
    0x75u, 0x76u, 0x77u, 0x78u, 0x79u, 0x7au, 0x7bu, 0x7cu, 0x7du, 0x7eu, 0x7fu,
};

/* CHR page b byte 1 holds b >> 6. */
static const uint8_t chr_high_markers[128] = {
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 1u,
    1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u,
    1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u,
    1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u,
};

static nesturbator *make_instance(void)
{
    const nesturbator_config cfg = NESTURBATOR_CONFIG_INIT;
    nesturbator *inst = NULL;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    return inst;
}

static void run_frame_to(nesturbator *inst, uint16_t *video)
{
    static int16_t audio[2048];
    nesturbator_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = video;
    io.video_pitch = NESTURBATOR_WIDTH;
    io.audio = audio;
    io.audio_capacity = 2048u;
    CHECK_EQ_U64(nesturbator_run_frame(inst, &io), NESTURBATOR_OK);
}

/* Loads a fixture image and returns the internal instance, or NULL. */
static struct nesturbator *load_image(const uint8_t *image, size_t size)
{
    nesturbator *inst = make_instance();
    if (inst == NULL)
        return NULL;
    if (nesturbator_load_cartridge(inst, image, size) != NESTURBATOR_OK) {
        nesturbator_destroy(inst);
        return NULL;
    }
    return (struct nesturbator *)inst;
}

static void board_write(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    nes->map.ops.cpu_write(nes, addr, value, 0u);
}

static uint8_t board_read(struct nesturbator *nes, uint16_t addr)
{
    return nes->map.ops.cpu_read(nes, addr, 0xffu);
}

static uint8_t pattern_bg(struct nesturbator *nes, uint16_t addr)
{
    return nesturbator__ppu_fetch(nes, addr, NESTURBATOR__PPU_BG_PATTERN);
}

static uint8_t pattern_spr(struct nesturbator *nes, uint16_t addr)
{
    return nesturbator__ppu_fetch(nes, addr, NESTURBATOR__PPU_SPR_PATTERN);
}

static uint8_t pattern_data(struct nesturbator *nes, uint16_t addr)
{
    return nesturbator__ppu_fetch(nes, addr, NESTURBATOR__PPU_PPUDATA);
}

static uint8_t nt_fetch(struct nesturbator *nes, uint16_t addr)
{
    return nesturbator__ppu_fetch(nes, addr, NESTURBATOR__PPU_NT);
}

static uint8_t at_fetch(struct nesturbator *nes, uint16_t addr)
{
    return nesturbator__ppu_fetch(nes, addr, NESTURBATOR__PPU_AT);
}

static uint8_t board_read_value(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    return nes->map.ops.cpu_read(nes, addr, value);
}

/* Load the fixture without running the boot program, so the scanline detector
   can be driven directly through the real fetch seam. */
static struct nesturbator *load_quiet(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    if (size != MMC5_FIXTURE_CAP)
        return NULL;
    return load_image(image, size);
}

/* Reset the detector transient state between scripted scenarios. */
static void detector_reset(struct nesturbator *nes)
{
    struct nesturbator__mapper *m = &nes->mapper;
    m->reg.mmc5_board.in_frame = 0u;
    m->reg.mmc5_board.scanline = 0u;
    m->reg.mmc5_board.match = 0u;
    m->reg.mmc5_board.last_addr = 0xffffu;
    m->reg.mmc5_board.idle = 0u;
    m->reg.mmc5_board.ppu_read_seen = 0u;
    m->reg.mmc5_board.irq_compare = 0u;
    m->reg.mmc5_board.irq_pending = 0u;
    m->reg.mmc5_board.irq_enable = 0u;
    m->irq = 0u;
    nesturbator__irq_update(nes);
}

/* Three same-address $2xxx reads, then the detection read. */
static void detector_detect(struct nesturbator *nes, uint16_t nt, uint16_t other)
{
    nt_fetch(nes, nt);
    nt_fetch(nes, nt);
    nt_fetch(nes, nt);
    at_fetch(nes, other);
}

/* Fetch the first byte of each of the four 1 KiB tables after a $5105 write and
   compare with the literal expected source bytes. */
static void check_tables(struct nesturbator *nes, uint8_t map, const uint8_t expected[4])
{
    static const uint16_t base[4] = {0x2000u, 0x2400u, 0x2800u, 0x2c00u};
    board_write(nes, 0x5105u, map);
    for (unsigned i = 0u; i < 4u; ++i)
        CHECK_EQ_HEX(nt_fetch(nes, base[i]), expected[i]);
}

static void test_loads_both_header_forms(void)
{
    static uint8_t ines1[MMC5_FIXTURE_CAP];
    static uint8_t nes2[MMC5_FIXTURE_CAP];
    const size_t ines1_size = mmc5_fixture_build(ines1, sizeof ines1, 0u, 0u);
    const size_t nes2_size = mmc5_fixture_build(nes2, sizeof nes2, 1u, 0u);
    nesturbator *legacy = make_instance();
    nesturbator *modern = make_instance();

    CHECK_EQ_U64(ines1_size, MMC5_FIXTURE_CAP);
    CHECK_EQ_U64(nes2_size, MMC5_FIXTURE_CAP);
    CHECK(legacy != NULL && modern != NULL);
    if (legacy == NULL || modern == NULL || ines1_size != MMC5_FIXTURE_CAP ||
        nes2_size != MMC5_FIXTURE_CAP)
        goto done;
    CHECK_EQ_U64(nesturbator_load_cartridge(legacy, ines1, ines1_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(modern, nes2, nes2_size), NESTURBATOR_OK);
    {
        struct nesturbator *a = (struct nesturbator *)legacy;
        struct nesturbator *b = (struct nesturbator *)modern;
        CHECK_EQ_U64(a->mapper.id, 5u);
        CHECK_EQ_U64(a->mapper.submapper, 0u);
        CHECK_EQ_U64(a->cart.prg_size, 131072u);
        CHECK_EQ_U64(a->cart.chr_size, 131072u);
        /* An iNES 1 header cannot declare PRG RAM, so the loader seeds 8 KiB. */
        CHECK_EQ_U64(a->cart.prg_ram_size, 8192u);
        CHECK_EQ_U64(a->cart.save_size, 0u);
        CHECK_EQ_U64(b->mapper.id, 5u);
        CHECK_EQ_U64(b->cart.prg_size, 131072u);
        CHECK_EQ_U64(b->cart.chr_size, 131072u);
        CHECK_EQ_U64(b->cart.prg_ram_size, 0u);
        /* The reset vector comes from the last 8 KiB bank, which power-on
           mode 3 with $5117 = $FF maps at $E000. */
        CHECK_EQ_U64(a->cpu.pc, 0xfe00u);
        CHECK_EQ_HEX(nesturbator__map_cpu_read(a, 0xfffcu), 0x00u);
        CHECK_EQ_HEX(nesturbator__map_cpu_read(a, 0xfffdu), 0xfeu);
        CHECK(a->map.cpu_r[40] == a->cart.prg + 15u * 8192u);
        CHECK((a->map.watch & NESTURBATOR_WATCH_PPU_FETCH) != 0u);
        CHECK((a->map.watch & NESTURBATOR_WATCH_PPU_NT_WRITE) != 0u);
        CHECK_EQ_U64(a->mapper.reg.mmc5_board.prg_mode, 3u);
        CHECK_EQ_U64(a->mapper.reg.mmc5_board.protect1, 1u);
        CHECK_EQ_U64(a->mapper.reg.mmc5_board.protect2, 2u);
        CHECK_EQ_U64(a->mapper.reg.mmc5_board.exram_mode, 3u);
        CHECK_EQ_HEX(a->mapper.reg.mmc5_board.prg[4], 0xffu);
        /* ExRAM is zero-filled at power-on and an ExRAM-mapped table reads it
           before any write. */
        for (unsigned i = 0u; i < 1024u; ++i)
            CHECK_EQ_HEX(a->mapper.reg.mmc5_board.exram[i], 0x00u);
        board_write(a, 0x5104u, 0x00u);
        board_write(a, 0x5105u, 0xaau);
        CHECK_EQ_HEX(nt_fetch(a, 0x2000u), 0x00u);
    }

done:
    nesturbator_destroy(legacy);
    nesturbator_destroy(modern);
}

static void test_prg_windows_and_chr_banks(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    nesturbator *inst = make_instance();
    struct nesturbator *nes;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(inst != NULL);
    if (inst == NULL || size != MMC5_FIXTURE_CAP) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    run_frame_to(inst, video);
    nes = (struct nesturbator *)inst;
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.prg_mode, 2u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr_mode, 3u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.prg[1], 0x81u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.prg[2], 0x84u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.prg[3], 0x86u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.prg[4], 0x8fu);
    /* Mode 2: $8000 is the 16 KiB window $5115 = 16 KiB bank 2 (1 KiB pages
       32-47); $C000 is $5116 = 8 KiB bank 6 (pages 48-55); $E000 is $5117 =
       8 KiB bank 15 (pages 120-127). */
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), prg_markers[32]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa000u), prg_markers[40]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc000u), prg_markers[48]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe000u), prg_markers[120]);
    /* $6000-$7FFF is the seeded PRG RAM, zeroed by the loader. */
    CHECK(nes->map.cpu_r[8] != NULL);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6000u), 0x00u);
    /* CHR 1 KiB mode: pages 0-7 use $5120-$5127 = banks 3-10. The board's
       8x8 fetch (PPUCTRL bit 5 clear) uses the sprite set for both sources. */
    CHECK_EQ_HEX(nesturbator__ppu_fetch(nes, 0x0000u, NESTURBATOR__PPU_BG_PATTERN),
                 chr_low_markers[3]);
    CHECK_EQ_HEX(nesturbator__ppu_fetch(nes, 0x0001u, NESTURBATOR__PPU_BG_PATTERN),
                 chr_high_markers[3]);
    CHECK_EQ_HEX(nesturbator__ppu_fetch(nes, 0x0400u, NESTURBATOR__PPU_BG_PATTERN),
                 chr_low_markers[4]);
    CHECK_EQ_HEX(nesturbator__ppu_fetch(nes, 0x1000u, NESTURBATOR__PPU_BG_PATTERN),
                 chr_low_markers[7]);
    CHECK_EQ_HEX(nesturbator__ppu_fetch(nes, 0x1c00u, NESTURBATOR__PPU_BG_PATTERN),
                 chr_low_markers[10]);
    nesturbator_destroy(inst);
}

static void test_frame_and_state_round_trip(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t source_video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    static uint16_t restored_video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    nesturbator *source = make_instance();
    nesturbator *restored = make_instance();
    uint8_t *state = NULL;
    uint8_t *source_after = NULL;
    uint8_t *restored_after = NULL;
    size_t state_size;
    unsigned filled = 0u;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(source != NULL && restored != NULL);
    if (source == NULL || restored == NULL || size != MMC5_FIXTURE_CAP)
        goto done;
    CHECK_EQ_U64(nesturbator_load_cartridge(source, image, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(restored, image, size), NESTURBATOR_OK);
    run_frame_to(source, source_video);
    run_frame_to(source, source_video);
    run_frame_to(source, source_video);
    /* Tile 0 (pattern page 3, low row 0 = $43, high row 0 = $80) draws colour
       2 = palette[2] = $16 at x = 0; tile 1 (both planes $80) draws colour 3 =
       palette[3] = $2A at x = 8. The rest of the nametable is tile 1. */
    CHECK_EQ_HEX(source_video[0], 0x16u);
    CHECK_EQ_HEX(source_video[8], 0x2au);
    for (size_t i = 0u; i < NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT; ++i)
        if (source_video[i] == 0x2au)
            filled++;
    CHECK(filled > 1000u); /* the frame is not blank */

    state_size = nesturbator_state_size(source);
    CHECK(state_size > 64u);
    state = (uint8_t *)malloc(state_size);
    source_after = (uint8_t *)malloc(state_size);
    restored_after = (uint8_t *)malloc(state_size);
    CHECK(state != NULL && source_after != NULL && restored_after != NULL);
    if (state_size <= 64u || state == NULL || source_after == NULL || restored_after == NULL)
        goto done;
    CHECK_EQ_U64(nesturbator_save_state(source, state, state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(restored, state, state_size), NESTURBATOR_OK);
    CHECK(memcmp(&((struct nesturbator *)source)->mapper.reg.mmc5_board,
                 &((struct nesturbator *)restored)->mapper.reg.mmc5_board,
                 sizeof((struct nesturbator *)source)->mapper.reg.mmc5_board) == 0);
    /* Save, load and save again is byte-identical. */
    CHECK_EQ_U64(nesturbator_save_state(restored, restored_after, state_size), NESTURBATOR_OK);
    CHECK(memcmp(state, restored_after, state_size) == 0);
    /* The restored machine renders the same frame and continues identically. */
    run_frame_to(source, source_video);
    run_frame_to(restored, restored_video);
    CHECK(memcmp(source_video, restored_video, sizeof source_video) == 0);
    CHECK_EQ_U64(nesturbator_save_state(source, source_after, state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(restored, restored_after, state_size), NESTURBATOR_OK);
    CHECK(memcmp(source_after, restored_after, state_size) == 0);

done:
    free(state);
    free(source_after);
    free(restored_after);
    nesturbator_destroy(source);
    nesturbator_destroy(restored);
}

static void test_nametable_fetch_seam(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    nesturbator *inst = make_instance();
    struct nesturbator *nes;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(inst != NULL);
    if (inst == NULL || size != MMC5_FIXTURE_CAP) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    run_frame_to(inst, video);
    nes = (struct nesturbator *)inst;
    nesturbator__ppu_write(nes, 0x2000u, 0xabu);
    CHECK_EQ_HEX(nesturbator__ppu_fetch(nes, 0x2000u, NESTURBATOR__PPU_NT), 0xabu);
    CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x2000u), 0xabu);
    nesturbator_destroy(inst);
}

/* Every $5105 value selects the documented source for each 1 KiB table. */
static void test_nametable_map_sources(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    /* $00 all CIRAM 0; $44 horizontal; $50 vertical; $55 all CIRAM 1;
       $AA all ExRAM; $FF all fill. */
    static const uint8_t all_ciram0[4] = {0x11u, 0x11u, 0x11u, 0x11u};
    static const uint8_t all_ciram1[4] = {0x22u, 0x22u, 0x22u, 0x22u};
    /* $44: tables 0/2 read CIRAM 0, tables 1/3 read CIRAM 1. */
    static const uint8_t horizontal[4] = {0x11u, 0x22u, 0x11u, 0x22u};
    /* $50: tables 0/1 read CIRAM 0, tables 2/3 read CIRAM 1. */
    static const uint8_t vertical[4] = {0x11u, 0x11u, 0x22u, 0x22u};
    static const uint8_t all_exram[4] = {0x33u, 0x33u, 0x33u, 0x33u};
    static const uint8_t all_fill[4] = {0x5au, 0x5au, 0x5au, 0x5au};
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    /* Distinct bytes in the two CIRAM pages and in ExRAM. */
    board_write(nes, 0x5105u, 0x00u); /* all CIRAM 0 */
    nesturbator__ppu_write(nes, 0x2000u, 0x11u);
    board_write(nes, 0x5105u, 0x55u); /* all CIRAM 1 */
    nesturbator__ppu_write(nes, 0x2000u, 0x22u);
    board_write(nes, 0x5104u, 0x02u); /* ExRAM CPU mode */
    board_write(nes, 0x5c00u, 0x33u);
    board_write(nes, 0x5104u, 0x00u); /* ExRAM back to the PPU */
    board_write(nes, 0x5106u, 0x5au);
    board_write(nes, 0x5107u, 0x01u);

    check_tables(nes, 0x00u, all_ciram0);
    check_tables(nes, 0x44u, horizontal);
    check_tables(nes, 0x50u, vertical);
    check_tables(nes, 0x55u, all_ciram1);
    check_tables(nes, 0xaau, all_exram);
    check_tables(nes, 0xffu, all_fill);

    nesturbator_destroy(nes);
}

/* Fill mode returns $5106 for every nametable fetch and $5107 replicated into
   all four 2-bit attribute entries; fill has no writable storage. */
static void test_fill_mode(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    board_write(nes, 0x5105u, 0xffu); /* every table = fill */
    board_write(nes, 0x5106u, 0x5au);
    board_write(nes, 0x5107u, 0x02u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2000u), 0x5au);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2fbfu), 0x5au); /* last tile byte of table 3 */
    /* $5107 = 2 replicates to 0xAA in every 2-bit entry. */
    CHECK_EQ_HEX(at_fetch(nes, 0x23c0u), 0xaau);
    CHECK_EQ_HEX(at_fetch(nes, 0x2fc0u), 0xaau);
    /* A $2007 read is a PPUDATA fetch, and the board discriminates on the PPU
       address: an attribute address returns the replicated palette while the
       tile region still returns the fill tile. */
    CHECK_EQ_HEX(pattern_data(nes, 0x23c0u), 0xaau);
    CHECK_EQ_HEX(pattern_data(nes, 0x2fbfu), 0x5au);
    /* Fill has no writable storage. */
    nesturbator__ppu_write(nes, 0x2000u, 0x12u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2000u), 0x5au);
    board_write(nes, 0x5107u, 0x03u);
    CHECK_EQ_HEX(at_fetch(nes, 0x23c0u), 0xffu);

    nesturbator_destroy(nes);
}

/* In $5104 modes 0 and 1 an ExRAM-mapped nametable reads and writes the array;
   every table shares the one 1 KiB array by the low 10 bits of the offset. */
static void test_exram_nametable_modes(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    board_write(nes, 0x5104u, 0x00u);
    board_write(nes, 0x5105u, 0xaau);
    nesturbator__ppu_write(nes, 0x2000u, 0x77u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x77u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2000u), 0x77u);
    /* Table 3's offset $C00 masks to exram[0], the same byte table 0 shows. */
    CHECK_EQ_HEX(nt_fetch(nes, 0x2c00u), 0x77u);
    nesturbator__ppu_write(nes, 0x2c00u, 0x88u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x88u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2000u), 0x88u);
    /* The last byte stays inside the array when the nametable offset wraps. */
    nesturbator__ppu_write(nes, 0x2fffu, 0x99u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0x3ffu], 0x99u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x23ffu), 0x99u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2bffu), 0x99u);

    /* Mode 1 keeps the same nametable access. */
    board_write(nes, 0x5104u, 0x01u);
    nesturbator__ppu_write(nes, 0x2001u, 0x66u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[1], 0x66u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2001u), 0x66u);

    /* Modes 2 and 3 take ExRAM from the PPU: reads are $00, writes drop. */
    board_write(nes, 0x5104u, 0x02u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2000u), 0x00u);
    CHECK_EQ_HEX(at_fetch(nes, 0x23c0u), 0x00u);
    nesturbator__ppu_write(nes, 0x2000u, 0x55u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x88u);
    board_write(nes, 0x5104u, 0x03u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2000u), 0x00u);
    nesturbator__ppu_write(nes, 0x2000u, 0x55u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x88u);

    nesturbator_destroy(nes);
}

/* The $5C00-$5FFF CPU window follows the $5104 mode table for blanking and
   rendering, using the board's stored $2001 belief. */
static void test_exram_cpu_window_modes(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;
    run_frame_to((nesturbator *)nes, video); /* run the boot program */

    /* The boot program left $2001 = $0A: rendering is on. */
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.ppu_mask, 0x0au);

    /* Mode 0, rendering: writes store, reads are open bus. */
    board_write(nes, 0x5104u, 0x00u);
    board_write(nes, 0x5c00u, 0x11u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x11u);
    nesturbator__bus_write(nes, 0x6000u, 0x5au); /* drive the open bus */
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x5c00u), 0x5au);

    /* Mode 0, blanking: the window is closed. */
    nes->map.ops.cpu_notify(nes, 0x2001u, 0x00u);
    board_write(nes, 0x5c00u, 0x22u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x11u);
    nesturbator__bus_write(nes, 0x6000u, 0x5au);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x5c00u), 0x5au);

    /* Mode 1 behaves as mode 0. */
    board_write(nes, 0x5104u, 0x01u);
    board_write(nes, 0x5c00u, 0x22u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x11u);
    nesturbator__bus_write(nes, 0x6000u, 0x5au);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x5c00u), 0x5au);
    nes->map.ops.cpu_notify(nes, 0x2001u, 0x0au);
    board_write(nes, 0x5c00u, 0x22u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x22u);

    /* Mode 2: read/write in both phases. */
    board_write(nes, 0x5104u, 0x02u);
    nes->map.ops.cpu_notify(nes, 0x2001u, 0x00u);
    board_write(nes, 0x5c01u, 0x33u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x5c01u), 0x33u);
    nes->map.ops.cpu_notify(nes, 0x2001u, 0x0au);
    board_write(nes, 0x5c01u, 0x44u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x5c01u), 0x44u);

    /* Mode 3: read-only in both phases. */
    board_write(nes, 0x5104u, 0x03u);
    nes->map.ops.cpu_notify(nes, 0x2001u, 0x00u);
    board_write(nes, 0x5c01u, 0x55u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x5c01u), 0x44u);
    nes->map.ops.cpu_notify(nes, 0x2001u, 0x0au);
    board_write(nes, 0x5c01u, 0x55u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x5c01u), 0x44u);

    /* The window is exactly 1 KiB: $5FFF is the last ExRAM byte. */
    board_write(nes, 0x5104u, 0x02u);
    board_write(nes, 0x5fffu, 0x66u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0x3ffu], 0x66u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x5fffu), 0x66u);

    nesturbator_destroy(nes);
}

/* $2007 reaches the same board paths: a PPUDATA nametable read follows the
   ExRAM mode and a write is stored or dropped by it. */
static void test_exram_ppudata_access(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;
    run_frame_to((nesturbator *)nes, video); /* run the boot program */

    board_write(nes, 0x5105u, 0xaau); /* every table = ExRAM */
    board_write(nes, 0x5104u, 0x00u);
    /* A $2007 write points v at the table and stores through ppu_nt_write. */
    nesturbator__ppu_register_write(nes, 0x2006u, 0x20u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u);
    nesturbator__ppu_register_write(nes, 0x2007u, 0x3cu);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x3cu);
    /* A PPUDATA fetch (the path a $2007 read uses) returns the same byte. */
    CHECK_EQ_HEX(pattern_data(nes, 0x2000u), 0x3cu);

    /* Mode 2: PPUDATA reads $00 and drops the write. */
    board_write(nes, 0x5104u, 0x02u);
    CHECK_EQ_HEX(pattern_data(nes, 0x2000u), 0x00u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x20u);
    nesturbator__ppu_register_write(nes, 0x2006u, 0x00u);
    nesturbator__ppu_register_write(nes, 0x2007u, 0x4du);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.exram[0], 0x3cu);

    nesturbator_destroy(nes);
}

/* A nametable filled through the CPU $5C00-$5FFF window in $5104 mode 2 and
   then mapped to ExRAM renders the literal tile pattern, and the frame and
   the 1 KiB ExRAM survive a state round trip. */
static void test_exram_frame_and_state_round_trip(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t source_video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    static uint16_t restored_video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    nesturbator *source = make_instance();
    nesturbator *restored = make_instance();
    struct nesturbator *a;
    struct nesturbator *b;
    uint8_t *state = NULL;
    size_t state_size;
    const size_t W = NESTURBATOR_WIDTH;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(source != NULL && restored != NULL);
    if (source == NULL || restored == NULL || size != MMC5_FIXTURE_CAP)
        goto done;
    CHECK_EQ_U64(nesturbator_load_cartridge(source, image, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(restored, image, size), NESTURBATOR_OK);
    a = (struct nesturbator *)source;
    b = (struct nesturbator *)restored;
    run_frame_to(source, source_video); /* run the boot program */
    run_frame_to(source, source_video);

    /* Fill the whole 1 KiB ExRAM through the CPU window in mode 2: tile 0 in
       every nametable byte, palette 0 in every attribute byte except the first,
       which selects palette 1 for the top-left 4x4 tiles. */
    board_write(a, 0x5104u, 0x02u);
    for (unsigned i = 0u; i < 1024u; ++i)
        nesturbator__bus_write(a, (uint16_t)(0x5c00u + i), 0x00u);
    nesturbator__bus_write(a, 0x5fc0u, 0x55u);
    board_write(a, 0x5104u, 0x00u); /* ExRAM back to the PPU */
    board_write(a, 0x5105u, 0xaau); /* every table = ExRAM */
    run_frame_to(source, source_video);
    run_frame_to(source, source_video);

    /* Tile 0 row 0 = [$16,$00,$00,$00,$00,$00,$00,$00]; rows 2-7 = $2A. The
       fixture's 28-zero palette loop mirrors into $3F00, so palette 0 entry 0
       is $00, and palette 1 has no nonzero entry: the top-left 32x32 region is
       $00. */
    CHECK_EQ_HEX(source_video[0], 0x00u);
    CHECK_EQ_HEX(source_video[31], 0x00u);
    CHECK_EQ_HEX(source_video[32], 0x16u);
    CHECK_EQ_HEX(source_video[33], 0x00u);
    CHECK_EQ_HEX(source_video[38], 0x00u);
    CHECK_EQ_HEX(source_video[39], 0x00u);
    CHECK_EQ_HEX(source_video[W], 0x00u);
    CHECK_EQ_HEX(source_video[W + 31], 0x00u);
    CHECK_EQ_HEX(source_video[W + 32], 0x16u);
    CHECK_EQ_HEX(source_video[W + 33], 0x00u);
    CHECK_EQ_HEX(source_video[2u * W], 0x00u);
    CHECK_EQ_HEX(source_video[2u * W + 32u], 0x2au);
    CHECK_EQ_HEX(source_video[239u * W + 32u], 0x2au);
    /* The boot's CIRAM frame has tile 1 at x = 40 ($2A); the ExRAM frame has
       tile 0 there ($16), so the rendered bytes come from ExRAM. */
    CHECK_EQ_HEX(source_video[8], 0x00u);
    CHECK_EQ_HEX(source_video[40], 0x16u);
    CHECK_EQ_HEX(a->mapper.reg.mmc5_board.exram[0], 0x00u);
    CHECK_EQ_HEX(a->mapper.reg.mmc5_board.exram[0x3c0u], 0x55u);

    /* Save, load into a second instance and check the ExRAM bytes and the next
       frame match. */
    state_size = nesturbator_state_size(source);
    CHECK(state_size > 64u);
    state = (uint8_t *)malloc(state_size);
    CHECK(state != NULL);
    if (state == NULL || state_size <= 64u)
        goto done;
    CHECK_EQ_U64(nesturbator_save_state(source, state, state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_state(restored, state, state_size), NESTURBATOR_OK);
    CHECK(memcmp(a->mapper.reg.mmc5_board.exram, b->mapper.reg.mmc5_board.exram,
                 sizeof a->mapper.reg.mmc5_board.exram) == 0);
    CHECK_EQ_U64(b->mapper.reg.mmc5_board.nt_map, 0xaau);
    CHECK_EQ_U64(b->mapper.reg.mmc5_board.exram_mode, 0u);
    CHECK_EQ_U64(b->map.nt[0], NESTURBATOR__NT_EXRAM);
    run_frame_to(source, source_video);
    run_frame_to(restored, restored_video);
    CHECK(memcmp(source_video, restored_video, sizeof source_video) == 0);
    CHECK_EQ_HEX(restored_video[32], 0x16u);
    CHECK_EQ_HEX(restored_video[239u * W + 32u], 0x2au);

done:
    free(state);
    nesturbator_destroy(source);
    nesturbator_destroy(restored);
}

/* With $5105 = $FF every table is fill: the frame is the fill tile drawn with
   the replicated fill palette. */
static void test_fill_frame(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    nesturbator *inst = make_instance();
    struct nesturbator *nes;
    const size_t W = NESTURBATOR_WIDTH;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(inst != NULL);
    if (inst == NULL || size != MMC5_FIXTURE_CAP) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    run_frame_to(inst, video); /* run the boot program */
    nes = (struct nesturbator *)inst;

    /* Palette 1 entry 3 is zero after the boot; give it a distinct value so the
       replicated fill palette is visible. */
    nesturbator__ppu_write(nes, 0x3f07u, 0x12u);
    board_write(nes, 0x5105u, 0xffu); /* every table = fill */
    board_write(nes, 0x5106u, 0x01u); /* fill tile 1: colour 3 everywhere */
    board_write(nes, 0x5107u, 0x01u); /* fill palette 1 */
    run_frame_to(inst, video);
    run_frame_to(inst, video);

    CHECK_EQ_HEX(at_fetch(nes, 0x23c0u), 0x55u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2000u), 0x01u);
    /* Every pixel is colour 3 of palette 1. */
    CHECK_EQ_HEX(video[0], 0x12u);
    CHECK_EQ_HEX(video[8], 0x12u);
    CHECK_EQ_HEX(video[W + 0], 0x12u);
    CHECK_EQ_HEX(video[239u * W + 240u], 0x12u);
    /* A fill table has no writable storage. */
    nesturbator__ppu_write(nes, 0x2000u, 0x77u);
    CHECK_EQ_HEX(nt_fetch(nes, 0x2000u), 0x01u);

    nesturbator_destroy(inst);
}

/* All four PRG modes select the documented windows, and $5117 is ROM only. */
static void test_prg_modes_and_windows(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    /* Mode 3: four 8 KiB windows. */
    board_write(nes, 0x5100u, 3u);
    board_write(nes, 0x5114u, 0x81u);
    board_write(nes, 0x5115u, 0x82u);
    board_write(nes, 0x5116u, 0x83u);
    board_write(nes, 0x5117u, 0x84u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), prg_markers[8]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa000u), prg_markers[16]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc000u), prg_markers[24]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe000u), prg_markers[32]);

    /* $5117 is ROM only: bit 7 clear still selects ROM bank 4. */
    board_write(nes, 0x5117u, 0x04u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe000u), prg_markers[32]);

    /* Mode 2: $8000 is the 16 KiB $5115 window with bit 0 ignored. */
    board_write(nes, 0x5100u, 2u);
    board_write(nes, 0x5115u, 0x85u); /* (0x85 & 0x7F) >> 1 = 2: pages 32-47 */
    board_write(nes, 0x5116u, 0x86u); /* 8 KiB bank 6: pages 48-55 */
    board_write(nes, 0x5117u, 0x8fu); /* 8 KiB bank 15: pages 120-127 */
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), prg_markers[32]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa000u), prg_markers[40]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc000u), prg_markers[48]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe000u), prg_markers[120]);

    /* Mode 1: a 16 KiB $5115 window at $8000 and a 16 KiB ROM $5117 window at
       $C000. */
    board_write(nes, 0x5100u, 1u);
    board_write(nes, 0x5115u, 0x84u); /* 16 KiB bank 2: pages 32-47 */
    board_write(nes, 0x5117u, 0x86u); /* 16 KiB bank 3: pages 48-63 */
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), prg_markers[32]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa000u), prg_markers[40]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc000u), prg_markers[48]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe000u), prg_markers[56]);

    /* Mode 0: one 32 KiB $5117 window with bits 1-0 ignored. */
    board_write(nes, 0x5100u, 0u);
    board_write(nes, 0x5117u, 0x8fu); /* (0x8F & 0x7F) >> 2 = 3: pages 96-127 */
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), prg_markers[96]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa000u), prg_markers[104]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc000u), prg_markers[112]);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe000u), prg_markers[120]);

    nesturbator_destroy(nes);
}

/* PRG RAM is always readable, written only under $5102 == 2 and $5103 == 1,
   and $5113 mirrors the one 8 KiB bank. */
static void test_prg_ram_protect_and_windows(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    /* Power-on protect is $5102 = 1, $5103 = 2: writes are dropped. */
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.protect1, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.protect2, 2u);
    nesturbator__bus_write(nes, 0x6000u, 0x55u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6000u), 0x00u);

    /* Enable writes: the same store lands. */
    board_write(nes, 0x5102u, 2u);
    board_write(nes, 0x5103u, 1u);
    nesturbator__bus_write(nes, 0x6000u, 0x55u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6000u), 0x55u);

    /* $5113 ignores bits 7-4 and mirrors the one 8 KiB RAM bank. */
    board_write(nes, 0x5113u, 0xf5u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6000u), 0x55u);

    /* Mode 3, $5114 bit 7 clear maps PRG RAM at $8000; the write reaches the
       same 8 KiB page as $6000. */
    board_write(nes, 0x5100u, 3u);
    board_write(nes, 0x5114u, 0x00u);
    nesturbator__bus_write(nes, 0x8000u, 0x6bu);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x6000u), 0x6bu);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), 0x6bu);

    /* The protect gate covers RAM in the $8000 window too; reads stay mapped. */
    board_write(nes, 0x5102u, 0u);
    board_write(nes, 0x5103u, 0u);
    nesturbator__bus_write(nes, 0x8000u, 0x77u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), 0x6bu);
    CHECK(nes->map.cpu_r[16] != NULL);
    CHECK(nes->map.cpu_w[16] == NULL);

    nesturbator_destroy(nes);
}

/* Every CHR mode stores the write-time 10-bit value and selects the documented
   1 KiB bank. */
static void test_chr_modes_and_assembly(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    /* Mode 3 (1 KiB): page p reads register $5120+p. */
    board_write(nes, 0x5101u, 3u);
    for (uint8_t p = 0u; p < 8u; ++p)
        board_write(nes, (uint16_t)(0x5120u + p), (uint8_t)(0x10u + p));
    for (uint8_t p = 0u; p < 8u; ++p) {
        const uint8_t bank = (uint8_t)(0x10u + p);
        CHECK_EQ_HEX(pattern_bg(nes, (uint16_t)(p * 0x400u)), chr_low_markers[bank]);
        CHECK_EQ_HEX(pattern_bg(nes, (uint16_t)(p * 0x400u + 1u)), chr_high_markers[bank]);
    }

    /* $5130 is applied at write time only; a later write does not change a
       stored bank. */
    board_write(nes, 0x5130u, 0u);
    board_write(nes, 0x5120u, 0x05u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[0], 5u);
    board_write(nes, 0x5130u, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[0], 5u);
    board_write(nes, 0x5120u, 0x05u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[0], 261u); /* (1 << 8) | 5 */

    /* Mode 2 (2 KiB): $5121/$5123/$5125/$5127 hold a page pair. */
    board_write(nes, 0x5101u, 2u);
    board_write(nes, 0x5130u, 0u);
    board_write(nes, 0x5121u, 0x08u); /* stored 17: pages 0,1 -> 16,17 */
    board_write(nes, 0x5123u, 0x10u); /* stored 33: pages 2,3 -> 32,33 */
    board_write(nes, 0x5125u, 0x18u); /* stored 49: pages 4,5 -> 48,49 */
    board_write(nes, 0x5127u, 0x20u); /* stored 65: pages 6,7 -> 64,65 */
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[16]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0400u), chr_low_markers[17]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0800u), chr_low_markers[32]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0c00u), chr_low_markers[33]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1000u), chr_low_markers[48]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1400u), chr_low_markers[49]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1800u), chr_low_markers[64]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1801u), chr_high_markers[64]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1c00u), chr_low_markers[65]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1c01u), chr_high_markers[65]);

    /* Mode 1 (4 KiB): $5123 and $5127 hold a 4 KiB window; bit 1 is kept. */
    board_write(nes, 0x5101u, 1u);
    board_write(nes, 0x5123u, 0x08u); /* stored 32: pages 0-3 -> 32..35 */
    board_write(nes, 0x5127u, 0x10u); /* stored 64: pages 4-7 -> 64..67 */
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[32]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0400u), chr_low_markers[33]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0800u), chr_low_markers[34]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0c00u), chr_low_markers[35]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1000u), chr_low_markers[64]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1001u), chr_high_markers[64]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1400u), chr_low_markers[65]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1800u), chr_low_markers[66]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1c00u), chr_low_markers[67]);
    /* The stored bit 1 survives a reassembly. */
    nes->mapper.reg.mmc5_board.chr[3] = 0x0002u;
    board_write(nes, 0x5123u, 0x00u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[3], 0x0002u);

    /* Mode 0 (8 KiB): $5127 holds the window; D7 is dropped and bits 2-1 are
       kept. */
    board_write(nes, 0x5101u, 0u);
    board_write(nes, 0x5127u, 0x03u); /* stored 25: pages 0-7 -> 24..31 */
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[24]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0400u), chr_low_markers[25]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0800u), chr_low_markers[26]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0c00u), chr_low_markers[27]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1000u), chr_low_markers[28]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1400u), chr_low_markers[29]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1800u), chr_low_markers[30]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1c00u), chr_low_markers[31]);
    board_write(nes, 0x5127u, 0x83u); /* D7 dropped: same stored value */
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[7], 25u);
    nes->mapper.reg.mmc5_board.chr[7] = 0x0006u;
    board_write(nes, 0x5127u, 0x00u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[7], 0x0006u);

    nesturbator_destroy(nes);
}

/* The 8x16 split picks the documented register index per mode for sprite and
   background fetches, $2007 uses the set written last, and a $2008 mirror does
   not change the board's belief. */
static void test_chr_8x16_split(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    /* 1 KiB mode. */
    board_write(nes, 0x5101u, 3u);
    board_write(nes, 0x5130u, 0u);
    for (uint8_t p = 0u; p < 8u; ++p)
        board_write(nes, (uint16_t)(0x5120u + p), (uint8_t)(1u + p)); /* sprite 1..8 */
    for (uint8_t p = 0u; p < 4u; ++p)
        board_write(nes, (uint16_t)(0x5128u + p), (uint8_t)(21u + p)); /* bg 21..24 */
    /* 8x8: a background fetch uses the sprite set. */
    nes->map.ops.cpu_notify(nes, 0x2000u, 0x00u);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[1]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1000u), chr_low_markers[5]);
    /* 8x16: sprite pages use $5120-$5127, background pages $5128-$512B. */
    nes->map.ops.cpu_notify(nes, 0x2000u, 0x20u);
    CHECK_EQ_HEX(pattern_spr(nes, 0x0000u), chr_low_markers[1]);
    CHECK_EQ_HEX(pattern_spr(nes, 0x1c00u), chr_low_markers[8]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[21]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0400u), chr_low_markers[22]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1000u), chr_low_markers[21]); /* page 4: 4 & 3 = 0 */
    CHECK_EQ_HEX(pattern_bg(nes, 0x1c00u), chr_low_markers[24]); /* page 7: 7 & 3 = 3 */
    /* $2007 uses the set written last. */
    board_write(nes, 0x5120u, 0x09u);
    CHECK_EQ_HEX(pattern_data(nes, 0x0000u), chr_low_markers[9]);
    board_write(nes, 0x5128u, 0x1du);
    CHECK_EQ_HEX(pattern_data(nes, 0x0000u), chr_low_markers[29]);
    /* A $2008 mirror write is not reported; the 8x16 belief is unchanged. */
    nesturbator__bus_write(nes, 0x2008u, 0x00u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.ppu_ctrl, 0x20u);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[29]);

    /* 2 KiB mode: sprite 1 + 2*(p>>1), background 9 + 2*((p&3)>>1). */
    board_write(nes, 0x5101u, 2u);
    board_write(nes, 0x5121u, 0x08u); /* stored 17: sprite pages 0,1 -> 16,17 */
    board_write(nes, 0x5123u, 0x10u); /* stored 33: sprite pages 2,3 -> 32,33 */
    board_write(nes, 0x5125u, 0x18u); /* stored 49: sprite pages 4,5 -> 48,49 */
    board_write(nes, 0x5127u, 0x20u); /* stored 65: sprite pages 6,7 -> 64,65 */
    board_write(nes, 0x5129u, 0x0au); /* stored 21: bg pages 0,1,4,5 -> 20,21 */
    board_write(nes, 0x512bu, 0x0cu); /* stored 25: bg pages 2,3,6,7 -> 24,25 */
    CHECK_EQ_HEX(pattern_spr(nes, 0x0000u), chr_low_markers[16]);
    CHECK_EQ_HEX(pattern_spr(nes, 0x0800u), chr_low_markers[32]);
    CHECK_EQ_HEX(pattern_spr(nes, 0x1000u), chr_low_markers[48]);
    CHECK_EQ_HEX(pattern_spr(nes, 0x1800u), chr_low_markers[64]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[20]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0400u), chr_low_markers[21]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1000u), chr_low_markers[20]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0800u), chr_low_markers[24]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0c00u), chr_low_markers[25]);

    /* 4 KiB mode: sprite 3 or 7, background 11. */
    board_write(nes, 0x5101u, 1u);
    board_write(nes, 0x5123u, 0x08u); /* stored 32: sprite pages 0-3 -> 32..35 */
    board_write(nes, 0x5127u, 0x10u); /* stored 64: sprite pages 4-7 -> 64..67 */
    board_write(nes, 0x512bu, 0x0cu); /* stored 48: bg pages -> 48..51 */
    CHECK_EQ_HEX(pattern_spr(nes, 0x0000u), chr_low_markers[32]);
    CHECK_EQ_HEX(pattern_spr(nes, 0x1000u), chr_low_markers[64]);
    CHECK_EQ_HEX(pattern_spr(nes, 0x1001u), chr_high_markers[64]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[48]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0001u), chr_high_markers[48]);

    /* 8 KiB mode: sprite 7, background 11. */
    board_write(nes, 0x5101u, 0u);
    board_write(nes, 0x5127u, 0x03u); /* stored 25: sprite pages -> 24..31 */
    board_write(nes, 0x512bu, 0x02u); /* stored 16: bg pages -> 16..23 */
    CHECK_EQ_HEX(pattern_spr(nes, 0x0000u), chr_low_markers[24]);
    CHECK_EQ_HEX(pattern_spr(nes, 0x1c00u), chr_low_markers[31]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[16]);
    CHECK_EQ_HEX(pattern_bg(nes, 0x1000u), chr_low_markers[20]);

    nesturbator_destroy(nes);
}

/* A 512 KiB CHR reaches bank 511 and a register wraps by true modulo. */
static void test_chr512_bank511_and_modulo(void)
{
    static uint8_t image[MMC5_FIXTURE512_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 1u);
    struct nesturbator *nes = load_image(image, size);

    CHECK_EQ_U64(size, MMC5_FIXTURE512_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;
    CHECK_EQ_U64(nes->cart.chr_size, 524288u);

    /* Mode 3, $5130 = 1, D = $FF: stored 511, the last bank. */
    board_write(nes, 0x5101u, 3u);
    board_write(nes, 0x5130u, 1u);
    board_write(nes, 0x5120u, 0xffu);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[0], 511u);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), 0x7fu); /* 0x40 + (511 & 0x3F) */
    CHECK_EQ_HEX(pattern_bg(nes, 0x0001u), 7u);    /* 511 >> 6 */

    /* $5130 = 3, D = $FF: stored 1023 wraps to bank 511. */
    board_write(nes, 0x5130u, 3u);
    board_write(nes, 0x5120u, 0xffu);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[0], 1023u);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), 0x7fu);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0001u), 7u);

    /* A later $5130 write does not re-assemble the stored bank. */
    board_write(nes, 0x5130u, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.chr[0], 1023u);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), 0x7fu);

    nesturbator_destroy(nes);
}

/* The multiplier returns the exact product for all 65,536 input pairs. */
static void test_multiplier_all_pairs(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);
    unsigned mismatches = 0u;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    for (unsigned a = 0u; a < 256u; ++a) {
        for (unsigned b = 0u; b < 256u; ++b) {
            const unsigned product = a * b;
            board_write(nes, 0x5205u, (uint8_t)a);
            board_write(nes, 0x5206u, (uint8_t)b);
            if (board_read(nes, 0x5205u) != (uint8_t)(product & 0xffu) ||
                board_read(nes, 0x5206u) != (uint8_t)(product >> 8u))
                mismatches++;
        }
    }
    CHECK_EQ_U64(mismatches, 0u);

    /* Write order does not matter and the product is immediate. */
    board_write(nes, 0x5206u, 0x03u);
    board_write(nes, 0x5205u, 0x05u);
    CHECK_EQ_HEX(board_read(nes, 0x5205u), 0x0fu);
    CHECK_EQ_HEX(board_read(nes, 0x5206u), 0x00u);

    nesturbator_destroy(nes);
}

/* Out-of-scope surfaces store or drop their writes and change no output. */
static void test_out_of_scope_store_only(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 0u);
    struct nesturbator *nes = load_image(image, size);
    struct nesturbator__mapper before;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    /* $5200-$5202 are stored and never act; $5104 = 1 stores the mode. */
    board_write(nes, 0x5200u, 0x80u);
    board_write(nes, 0x5201u, 0x1fu);
    board_write(nes, 0x5202u, 0x07u);
    board_write(nes, 0x5104u, 0x01u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.split_control, 0x80u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.split_scroll, 0x1fu);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.split_bank, 0x07u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.exram_mode, 1u);

    /* $5104 = 1 is deterministic: fill attributes and normal CHR still work. */
    board_write(nes, 0x5105u, 0xffu); /* every table = fill */
    board_write(nes, 0x5106u, 0x5au);
    board_write(nes, 0x5107u, 0x02u);
    CHECK_EQ_HEX(nesturbator__ppu_fetch(nes, 0x2000u, NESTURBATOR__PPU_NT), 0x5au);
    CHECK_EQ_HEX(nesturbator__ppu_fetch(nes, 0x23c0u, NESTURBATOR__PPU_AT), 0xaau);
    board_write(nes, 0x5101u, 3u);
    board_write(nes, 0x5130u, 0u);
    board_write(nes, 0x5120u, 0x03u);
    CHECK_EQ_HEX(pattern_bg(nes, 0x0000u), chr_low_markers[3]);

    /* Expansion audio writes are dropped and change nothing. */
    before = nes->mapper;
    board_write(nes, 0x5000u, 0x7fu);
    board_write(nes, 0x5015u, 0x01u);
    CHECK(memcmp(&before, &nes->mapper, sizeof before) == 0);

    /* $5207-$520A and $5800-$5BFF are not decoded. */
    before = nes->mapper;
    board_write(nes, 0x5207u, 0x11u);
    board_write(nes, 0x520au, 0x22u);
    board_write(nes, 0x5800u, 0x33u);
    board_write(nes, 0x5bffu, 0x44u);
    CHECK(memcmp(&before, &nes->mapper, sizeof before) == 0);

    nesturbator_destroy(nes);
}

/* The scanline detector: three same-address $2xxx reads arm it, the next read
   detects, the first detection starts the frame and later ones increment and
   compare with $5203 (where $00 never matches). */
static void test_scanline_detector_sequence(void)
{
    struct nesturbator *nes = load_quiet();

    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    detector_reset(nes);
    nt_fetch(nes, 0x2000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
    nt_fetch(nes, 0x2000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 1u);
    nt_fetch(nes, 0x2000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 2u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 0u);
    /* The read after the third is the detection: it starts the frame. */
    at_fetch(nes, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);

    /* A different read between the same-address reads resets the count. */
    detector_reset(nes);
    nt_fetch(nes, 0x2000u);
    nt_fetch(nes, 0x2000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 1u);
    pattern_bg(nes, 0x0000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
    nt_fetch(nes, 0x2000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
    nt_fetch(nes, 0x2000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 0u);

    /* Later detections increment the counter and compare with $5203. */
    detector_reset(nes);
    board_write(nes, 0x5203u, 1u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);

    /* $5203 = $00 never matches. */
    detector_reset(nes);
    board_write(nes, 0x5203u, 0u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    for (unsigned i = 0u; i < 4u; ++i)
        detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 4u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);

    nesturbator_destroy((nesturbator *)nes);
}

/* Every documented clear condition is asserted separately. */
static void test_scanline_clear_conditions(void)
{
    struct nesturbator *nes = load_quiet();

    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    /* Three CPU cycles without a PPU read clear in-frame and the last address,
       leaving the counter and pending alone. The first cycle consumes the read
       flag the last fetch set. */
    detector_reset(nes);
    board_write(nes, 0x5203u, 1u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);
    nes->map.ops.cpu_clock(nes, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.idle, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 1u);
    nes->map.ops.cpu_clock(nes, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.idle, 1u);
    nes->map.ops.cpu_clock(nes, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.idle, 2u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 1u);
    nes->map.ops.cpu_clock(nes, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.idle, 3u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.last_addr, 0xffffu);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);

    /* The idle clear also forgets the match count, so a stale two cannot start
       a frame on the next read of any address after a gap. */
    detector_reset(nes);
    nt_fetch(nes, 0x2000u);
    nt_fetch(nes, 0x2000u);
    nt_fetch(nes, 0x2000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 2u);
    for (unsigned i = 0u; i < 4u; ++i)
        nes->map.ops.cpu_clock(nes, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.idle, 3u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
    nt_fetch(nes, 0x2400u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 0u);

    /* $FFFA and $FFFB are full clears. */
    for (unsigned i = 0u; i < 2u; ++i) {
        const uint16_t vector = i == 0u ? 0xfffau : 0xfffbu;
        detector_reset(nes);
        detector_detect(nes, 0x2000u, 0x23c0u);
        board_write(nes, 0x5203u, 1u);
        detector_detect(nes, 0x2000u, 0x23c0u);
        CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);
        CHECK_EQ_HEX(board_read_value(nes, vector, 0x00u), 0x00u);
        CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 0u);
        CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);
        CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 0u);
        CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
        CHECK_EQ_U64(nes->mapper.reg.mmc5_board.last_addr, 0xffffu);
        CHECK_EQ_U64(nes->mapper.irq, 0u);
    }

    /* A $4014 write is a full clear. */
    detector_reset(nes);
    detector_detect(nes, 0x2000u, 0x23c0u);
    board_write(nes, 0x5203u, 1u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);
    nes->map.ops.cpu_notify(nes, 0x4014u, 0x02u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.last_addr, 0xffffu);

    /* $2001 turning rendering on from both bits clear is a full clear; an
       unchanged $18 write is not. */
    detector_reset(nes);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.ppu_mask, 0x00u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    board_write(nes, 0x5203u, 1u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    nes->map.ops.cpu_notify(nes, 0x2001u, 0x18u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 0u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.ppu_mask, 0x18u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 1u);
    nes->map.ops.cpu_notify(nes, 0x2001u, 0x18u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 0u);

    /* A $2002 read with bit 7 set resets the counter only. */
    detector_reset(nes);
    detector_detect(nes, 0x2000u, 0x23c0u);
    board_write(nes, 0x5203u, 1u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);
    nt_fetch(nes, 0x2000u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.last_addr, 0x2000u);
    CHECK_EQ_HEX(board_read_value(nes, 0x2002u, 0x80u), 0x80u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.last_addr, 0x2000u);
    /* Bit 7 clear leaves the counter alone. */
    detector_reset(nes);
    detector_detect(nes, 0x2000u, 0x23c0u);
    board_write(nes, 0x5203u, 1u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_HEX(board_read_value(nes, 0x2002u, 0x00u), 0x00u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 1u);

    nesturbator_destroy((nesturbator *)nes);
}

/* The 241st-scanline branch is a defensive full clear; rendering off in vblank
   makes it unreachable on the owned fixture, so the counter is driven there
   directly. */
static void test_scanline_241st_clear(void)
{
    struct nesturbator *nes = load_quiet();

    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    detector_reset(nes);
    detector_detect(nes, 0x2000u, 0x23c0u); /* start, scanline 0 */
    board_write(nes, 0x5203u, 241u);
    nes->mapper.reg.mmc5_board.scanline = 240u;
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.match, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.last_addr, 0xffffu);
    CHECK_EQ_U64(nes->mapper.irq, 0u);

    nesturbator_destroy((nesturbator *)nes);
}

/* $5203/$5204 semantics: no latch, the write takes bit 7 only, the read
   returns pending|in-frame and acknowledges pending only, and pending is
   independent of enable. */
static void test_scanline_irq_registers(void)
{
    struct nesturbator *nes = load_quiet();

    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    detector_reset(nes);
    board_write(nes, 0x5203u, 0x64u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.irq_compare, 0x64u);
    /* No latch: a later write is what the next detection compares with. */
    board_write(nes, 0x5203u, 0x10u);
    CHECK_EQ_HEX(nes->mapper.reg.mmc5_board.irq_compare, 0x10u);
    board_write(nes, 0x5204u, 0xffu);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_enable, 1u);
    board_write(nes, 0x5204u, 0x7fu);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_enable, 0u);

    /* Pending fires at the compare; the line is pending AND enable. */
    detector_reset(nes);
    board_write(nes, 0x5203u, 2u);
    board_write(nes, 0x5204u, 0x80u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 2u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);
    CHECK_EQ_U64(nes->mapper.irq, 1u);
    CHECK_EQ_U64(nes->cpu.irq_line, 1u);
    /* The read returns $C0 and clears pending only. */
    CHECK_EQ_HEX(board_read_value(nes, 0x5204u, 0x00u), 0xc0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.in_frame, 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.scanline, 2u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_U64(nes->cpu.irq_line, 0u);
    /* In-frame alone reads $40. */
    CHECK_EQ_HEX(board_read_value(nes, 0x5204u, 0x00u), 0x40u);

    /* Pending is set with enable clear and the line stays low. */
    detector_reset(nes);
    board_write(nes, 0x5203u, 1u);
    board_write(nes, 0x5204u, 0x00u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    board_write(nes, 0x5204u, 0x80u);
    CHECK_EQ_U64(nes->mapper.irq, 1u);
    board_write(nes, 0x5204u, 0x00u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_pending, 1u);

    /* An empty register reads $00. */
    detector_reset(nes);
    CHECK_EQ_HEX(board_read_value(nes, 0x5204u, 0xffu), 0x00u);

    nesturbator_destroy((nesturbator *)nes);
}

/* The owned split fixture programs $5203 = 100 and enables $5204 bit 7. Its
   handler shifts the background by four pixels with $2005, so line 99 keeps
   the boot's alignment and line 101 shows the shifted one. The handler count
   comes from CPU RAM, not from the picture. */
static void test_scanline_irq_split_frame(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 2u);
    nesturbator *inst = make_instance();
    struct nesturbator *nes;
    const size_t W = NESTURBATOR_WIDTH;
    const unsigned split = 100u;
    unsigned frames;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(inst != NULL);
    if (inst == NULL || size != MMC5_FIXTURE_CAP) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    nes = (struct nesturbator *)inst;
    for (frames = 0u; frames < 8u; ++frames) {
        run_frame_to(inst, video);
        if (nes->bus.ram[0x10u] != 0u)
            break;
    }
    CHECK(frames < 8u);
    CHECK_EQ_U64(nes->bus.ram[0x10u], 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_compare, 100u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_enable, 1u);
    /* Line 99 keeps fine X 0: tile colour 3 sits at x = 8, 16, ... */
    CHECK_EQ_HEX(video[(split - 1u) * W + 4u], 0x00u);
    CHECK_EQ_HEX(video[(split - 1u) * W + 8u], 0x2au);
    /* Line 101 has fine X 4: the same colour sits at x = 4, 12, ... */
    CHECK_EQ_HEX(video[(split + 1u) * W + 4u], 0x2au);
    CHECK_EQ_HEX(video[(split + 1u) * W + 8u], 0x00u);
    /* The split line itself shifts late, after the handler's write. */
    CHECK_EQ_HEX(video[split * W + 248u], 0x00u);
    CHECK_EQ_HEX(video[split * W + 252u], 0x2au);

    nesturbator_destroy(inst);
}

/* The scanline detector is driven by PPU reads, so its split is independent of
   the region's line count. This case runs the committed hash fixture (variant 4)
   at PAL timing and proves the split fires there too. The board model has no
   pin-92 strap and NESdev states only that driving pin 92 low suppresses
   scanline IRQs, not which level is PAL or NTSC, so this proves the detector's
   timing independence on the owned fixture, not a PAL cartridge's hardware
   behavior (D-09). */
static void test_scanline_irq_split_frame_pal(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    static uint16_t video[NESTURBATOR_WIDTH * NESTURBATOR_HEIGHT];
    const size_t size = mmc5_fixture_build(image, sizeof image, 0u, 4u);
    nesturbator *inst = make_instance();
    struct nesturbator *nes;
    const size_t W = NESTURBATOR_WIDTH;
    const unsigned split = 100u;
    unsigned frames;
    int bands_differ = 0;

    CHECK_EQ_U64(size, MMC5_FIXTURE_CAP);
    CHECK(inst != NULL);
    if (inst == NULL || size != MMC5_FIXTURE_CAP) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(inst, image, size, NESTURBATOR_REGION_PREFERENCE_PAL),
        NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_PAL);
    nes = (struct nesturbator *)inst;
    for (frames = 0u; frames < 12u; ++frames) {
        run_frame_to(inst, video);
        if (nes->bus.ram[0x10u] != 0u)
            break;
    }
    CHECK(frames < 12u);
    CHECK(nes->bus.ram[0x10u] >= 1u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_compare, 100u);
    CHECK_EQ_U64(nes->mapper.reg.mmc5_board.irq_enable, 1u);
    /* The handler's $2005 fine-X shift moves the background after the split,
       so the bands above and below the split row differ. */
    for (size_t x = 0u; x < W; ++x) {
        if (video[(split - 1u) * W + x] != video[(split + 1u) * W + x])
            bands_differ = 1;
    }
    CHECK(bands_differ != 0);

    nesturbator_destroy(inst);
}

/* 60-06: the negative controls. Each group builds a deliberately wrong
   expectation against real board behavior and passes only when the comparison
   helper rejects it, so the claim ladder's negative column cannot name a
   vacuous test. Exit status 0 means every wrong expectation was rejected. */
static int mismatch_u64(unsigned long long got, unsigned long long want)
{
    return got != want;
}

static int negative_prg(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    struct nesturbator *nes;
    unsigned long long got;
    if (mmc5_fixture_build(image, sizeof image, 0u, 0u) != MMC5_FIXTURE_CAP)
        return 0;
    nes = load_image(image, MMC5_FIXTURE_CAP);
    if (nes == NULL)
        return 0;
    board_write(nes, 0x5100u, 0x02u);
    board_write(nes, 0x5115u, 0x84u);
    got = nesturbator__map_cpu_read(nes, 0x8000u);
    nesturbator_destroy((nesturbator *)nes);
    /* The literal table puts 1 KiB page 32 ($30) at $8000; $31 is one page off. */
    return mismatch_u64(got, 0x31u);
}

static int negative_chr(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    struct nesturbator *nes;
    unsigned long long got;
    if (mmc5_fixture_build(image, sizeof image, 0u, 0u) != MMC5_FIXTURE_CAP)
        return 0;
    nes = load_image(image, MMC5_FIXTURE_CAP);
    if (nes == NULL)
        return 0;
    board_write(nes, 0x5101u, 0x03u);
    board_write(nes, 0x5120u, 0x03u);
    got = pattern_bg(nes, 0x0000u);
    nesturbator_destroy((nesturbator *)nes);
    /* CHR page 3 byte 0 is $43; $44 is one page off. */
    return mismatch_u64(got, 0x44u);
}

static int negative_nametable(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    struct nesturbator *nes;
    unsigned long long fill_got;
    unsigned long long ppudata_got;
    unsigned long long zero_got;
    unsigned nonzero = 0u;
    unsigned i;
    if (mmc5_fixture_build(image, sizeof image, 0u, 0u) != MMC5_FIXTURE_CAP)
        return 0;
    nes = load_image(image, MMC5_FIXTURE_CAP);
    if (nes == NULL)
        return 0;
    board_write(nes, 0x5105u, 0xffu);
    board_write(nes, 0x5106u, 0x7eu);
    board_write(nes, 0x5107u, 0x02u);
    fill_got = nt_fetch(nes, 0x2000u);
    /* A PPUDATA read of an attribute address returns the replicated palette,
       not the fill tile. */
    ppudata_got = pattern_data(nes, 0x23c0u);
    /* A fresh board's 1 KiB ExRAM is zero; an ExRAM-mapped table reads it
       before any write. */
    board_write(nes, 0x5104u, 0x00u);
    board_write(nes, 0x5105u, 0xaau);
    zero_got = nt_fetch(nes, 0x2000u);
    for (i = 0u; i < 1024u; ++i)
        nonzero |= nes->mapper.reg.mmc5_board.exram[i];
    nesturbator_destroy((nesturbator *)nes);
    /* The fill tile is $7E, so $7F is the wrong byte; the PPUDATA attribute
       read is $AA, so the fill tile $7E is the wrong byte there; ExRAM powers
       on zero, so any nonzero byte is the wrong state. */
    if (!mismatch_u64(fill_got, 0x7fu))
        return 0;
    if (!mismatch_u64(ppudata_got, 0x7eu))
        return 0;
    if (!mismatch_u64(zero_got, 0x01u))
        return 0;
    return mismatch_u64(nonzero != 0u ? 1u : 0u, 0x01u);
}

static int negative_irq(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    struct nesturbator *nes;
    unsigned long long got;
    if (mmc5_fixture_build(image, sizeof image, 0u, 0u) != MMC5_FIXTURE_CAP)
        return 0;
    nes = load_image(image, MMC5_FIXTURE_CAP);
    if (nes == NULL)
        return 0;
    detector_reset(nes);
    board_write(nes, 0x5203u, 0x01u);
    board_write(nes, 0x5204u, 0x80u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    detector_detect(nes, 0x2000u, 0x23c0u);
    got = nes->mapper.reg.mmc5_board.irq_pending;
    nesturbator_destroy((nesturbator *)nes);
    /* The second detection matches $5203 = 1 and sets pending; clear is wrong. */
    return mismatch_u64(got, 0x00u);
}

static int negative_state(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    struct nesturbator *nes;
    uint8_t *state;
    size_t state_size;
    unsigned long long got;
    if (mmc5_fixture_build(image, sizeof image, 0u, 0u) != MMC5_FIXTURE_CAP)
        return 0;
    nes = load_image(image, MMC5_FIXTURE_CAP);
    if (nes == NULL)
        return 0;
    board_write(nes, 0x5106u, 0x3cu);
    state_size = nesturbator_state_size((nesturbator *)nes);
    state = (uint8_t *)malloc(state_size);
    if (state == NULL) {
        nesturbator_destroy((nesturbator *)nes);
        return 0;
    }
    if (nesturbator_save_state((nesturbator *)nes, state, state_size) != NESTURBATOR_OK ||
        nesturbator_load_state((nesturbator *)nes, state, state_size) != NESTURBATOR_OK) {
        free(state);
        nesturbator_destroy((nesturbator *)nes);
        return 0;
    }
    got = nes->mapper.reg.mmc5_board.fill_tile;
    free(state);
    nesturbator_destroy((nesturbator *)nes);
    /* The round trip restores $3C; $3D is the wrong byte. */
    return mismatch_u64(got, 0x3du);
}

static int negative_admission(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    struct ines_spec spec;
    nesturbator *inst;
    size_t size;
    nesturbator_status rc;
    if (mmc5_fixture_build(image, sizeof image, 0u, 0u) != MMC5_FIXTURE_CAP)
        return 0;
    /* A valid image is admitted; expecting a cartridge error is wrong. */
    inst = make_instance();
    if (inst == NULL)
        return 0;
    rc = nesturbator_load_cartridge(inst, image, MMC5_FIXTURE_CAP);
    nesturbator_destroy(inst);
    if (!mismatch_u64((unsigned long long)rc, NESTURBATOR_ERR_CARTRIDGE))
        return 0;
    /* The same valid image is admitted with an explicit PAL preference;
       expecting a cartridge error is wrong, so a broken PAL admission makes
       this control fail. */
    inst = make_instance();
    if (inst == NULL)
        return 0;
    rc = nesturbator_load_cartridge_region(inst, image, MMC5_FIXTURE_CAP,
                                           NESTURBATOR_REGION_PREFERENCE_PAL);
    nesturbator_destroy(inst);
    if (!mismatch_u64((unsigned long long)rc, NESTURBATOR_ERR_CARTRIDGE))
        return 0;
    /* A non-zero submapper is refused; expecting OK is wrong. */
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 8u;
    spec.chr_8k = 16u;
    spec.nes2 = 1u;
    spec.mapper = 5u;
    spec.submapper = 1u;
    spec.reset_vector = 0xfe00u;
    spec.nmi_vector = 0xfe00u;
    spec.irq_vector = 0xfe00u;
    size = ines_build(image, sizeof image, &spec);
    if (size == 0u)
        return 0;
    inst = make_instance();
    if (inst == NULL)
        return 0;
    rc = nesturbator_load_cartridge(inst, image, size);
    nesturbator_destroy(inst);
    return mismatch_u64((unsigned long long)rc, NESTURBATOR_OK);
}

static int negative_multiplier(void)
{
    static uint8_t image[MMC5_FIXTURE_CAP];
    struct nesturbator *nes;
    unsigned long long got;
    if (mmc5_fixture_build(image, sizeof image, 0u, 0u) != MMC5_FIXTURE_CAP)
        return 0;
    nes = load_image(image, MMC5_FIXTURE_CAP);
    if (nes == NULL)
        return 0;
    board_write(nes, 0x5205u, 0x07u);
    board_write(nes, 0x5206u, 0x09u);
    got = board_read(nes, 0x5205u);
    nesturbator_destroy((nesturbator *)nes);
    /* 7 x 9 = 63 in the literal table; 64 is one off and must be rejected. */
    return mismatch_u64(got, 0x40u);
}

static int run_negative(const char *group)
{
    int rejected = 0;
    if (strcmp(group, "prg") == 0)
        rejected = negative_prg();
    else if (strcmp(group, "chr") == 0)
        rejected = negative_chr();
    else if (strcmp(group, "nametable") == 0)
        rejected = negative_nametable();
    else if (strcmp(group, "irq") == 0)
        rejected = negative_irq();
    else if (strcmp(group, "state") == 0)
        rejected = negative_state();
    else if (strcmp(group, "admission") == 0)
        rejected = negative_admission();
    else if (strcmp(group, "multiplier") == 0)
        rejected = negative_multiplier();
    else {
        fprintf(stderr, "usage: core.mapper_mmc5 --negative "
                        "prg|chr|nametable|irq|state|admission|multiplier\n");
        return 2;
    }
    if (rejected == 0)
        fprintf(stderr, "mmc5 negative control %s accepted the wrong expectation\n", group);
    return rejected != 0 ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "--negative") == 0) {
        if (argc != 3)
            return run_negative("");
        return run_negative(argv[2]);
    }
    test_loads_both_header_forms();
    test_prg_windows_and_chr_banks();
    test_frame_and_state_round_trip();
    test_nametable_fetch_seam();
    test_nametable_map_sources();
    test_fill_mode();
    test_exram_nametable_modes();
    test_exram_cpu_window_modes();
    test_exram_ppudata_access();
    test_exram_frame_and_state_round_trip();
    test_fill_frame();
    test_prg_modes_and_windows();
    test_prg_ram_protect_and_windows();
    test_chr_modes_and_assembly();
    test_chr_8x16_split();
    test_chr512_bank511_and_modulo();
    test_multiplier_all_pairs();
    test_out_of_scope_store_only();
    test_scanline_detector_sequence();
    test_scanline_clear_conditions();
    test_scanline_241st_clear();
    test_scanline_irq_registers();
    test_scanline_irq_split_frame();
    test_scanline_irq_split_frame_pal();
    CHECK_DONE();
}
