/* CHEAT-01, CHEAT-02: read-time ROM substitution through the public API.

   The fixture is a synthetic NROM image whose reset code loops: it re-reads
   $91D9 and writes the byte to palette $3F00. Rendering stays disabled, so
   the picture follows v: the address step is 32, which leaves v at $3F20, a
   mirror of $3F00. Every pixel is that palette value and a substituted read
   shows up as the frame's backdrop colour. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/internal.h"
#include "nesturbator.h"
#include "../check.h"
#include "../ines.h"

/* Large enough for the 128 KiB AxROM fixture; the NROM fixtures use less. */
#define IMAGE_CAP (16u + 8u * INES_PRG_BANK + INES_CHR_BANK)
#define FRAME_SAMPLES 800u

static uint16_t pixels[256u * 240u];
static int16_t samples[FRAME_SAMPLES];

static nesturbator *make(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    return inst;
}

/* Builds an NROM image whose program keeps writing the byte at $91D9 to the
   universal backdrop. prg_byte is the original ROM byte at that address. */
static size_t build_read_image(uint8_t *image, size_t cap, uint8_t prg_byte)
{
    static const uint8_t program[] = {
        0xa9u, 0x04u,        /* LDA #$04: $2007 steps v by 32 */
        0x8du, 0x00u, 0x20u, /* STA $2000 */
        0xa9u, 0x3fu,        /* LDA #$3F */
        0x8du, 0x06u, 0x20u, /* STA $2006 */
        0xa9u, 0x00u,        /* LDA #$00 */
        0x8du, 0x06u, 0x20u, /* STA $2006 */
        0xadu, 0xd9u, 0x91u, /* LDA $91D9 */
        0x8du, 0x07u, 0x20u, /* STA $2007 */
        0x4cu, 0x00u, 0x80u  /* JMP $8000 */
    };
    struct ines_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.mapper = 0u;
    spec.prg_code = program;
    spec.prg_code_len = sizeof program;
    spec.reset_vector = 0x8000u;
    size = ines_build(image, cap, &spec);
    if (size == 0u)
        return 0u;
    image[16u + 0x11d9u] = prg_byte;
    return size;
}

static void run_frames(nesturbator *inst, unsigned count)
{
    for (unsigned i = 0u; i < count; ++i) {
        nesturbator_frame io;
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = pixels;
        io.video_pitch = 256u;
        io.audio = samples;
        io.audio_capacity = FRAME_SAMPLES;
        CHECK_EQ_U64(nesturbator_run_frame(inst, &io), NESTURBATOR_OK);
    }
}

static nesturbator_cheat make_cheat(uint16_t address, uint8_t value, uint8_t has_compare,
                                    uint8_t compare)
{
    nesturbator_cheat cheat;
    memset(&cheat, 0, sizeof cheat);
    cheat.size = (uint32_t)sizeof cheat;
    cheat.address = address;
    cheat.value = value;
    cheat.has_compare = has_compare;
    cheat.compare = compare;
    return cheat;
}

static void test_tracer_substitution(void)
{
    static uint8_t image[IMAGE_CAP];
    nesturbator *inst = make();
    size_t size = build_read_image(image, sizeof image, 0x16u);
    CHECK(size != 0u);
    if (inst == NULL || size == 0u) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    /* The default empty table changes no output: the backdrop is the ROM's
       $16, and it fills the frame. */
    run_frames(inst, 2u);
    CHECK_EQ_HEX(pixels[0], 0x16u);
    CHECK_EQ_HEX(pixels[256u * 239u + 255u], 0x16u);

    nesturbator_cheat cheat = make_cheat(0x91d9u, 0xadu, 0u, 0u);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &cheat, 1u), NESTURBATOR_OK);
    run_frames(inst, 2u);
    CHECK_EQ_HEX(pixels[0], 0x2du);

    /* Clearing the table restores the original byte. */
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, NULL, 0u), NESTURBATOR_OK);
    run_frames(inst, 2u);
    CHECK_EQ_HEX(pixels[0], 0x16u);
    nesturbator_destroy(inst);
}

static void test_validation_and_refusal(void)
{
    static uint8_t image[IMAGE_CAP];
    nesturbator_cheat many[NESTURBATOR_CHEAT_MAX + 1u];
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;
    size_t size = build_read_image(image, sizeof image, 0x16u);
    CHECK(size != 0u);
    if (inst == NULL || size == 0u) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    nesturbator_cheat good = make_cheat(0x91d9u, 0xadu, 0u, 0u);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &good, 1u), NESTURBATOR_OK);
    run_frames(inst, 2u);
    CHECK_EQ_HEX(pixels[0], 0x2du);

    /* NULL instance. */
    CHECK_EQ_U64(nesturbator_set_rom_cheats(NULL, &good, 1u), NESTURBATOR_ERR_ARGUMENT);
    /* NULL table with a nonzero count. */
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, NULL, 1u), NESTURBATOR_ERR_ARGUMENT);
    /* One entry over the cap. */
    memset(many, 0, sizeof many);
    for (unsigned i = 0u; i < NESTURBATOR_CHEAT_MAX + 1u; ++i)
        many[i] = make_cheat(0x8000u, 0x00u, 0u, 0u);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, many, NESTURBATOR_CHEAT_MAX + 1u),
                 NESTURBATOR_ERR_ARGUMENT);
    /* Address outside $8000-$FFFF. */
    nesturbator_cheat bad = make_cheat(0x7fffu, 0xadu, 0u, 0u);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &bad, 1u), NESTURBATOR_ERR_ARGUMENT);
    /* has_compare above 1. */
    bad = make_cheat(0x91d9u, 0xadu, 2u, 0x16u);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &bad, 1u), NESTURBATOR_ERR_ARGUMENT);
    /* Zero size tag. */
    bad = make_cheat(0x91d9u, 0xadu, 0u, 0u);
    bad.size = 0u;
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &bad, 1u), NESTURBATOR_ERR_STRUCT_SIZE);
    /* A size past this build's struct with a nonzero tail is refused. The
       caller must pass an object that really is that large, so the tail byte
       is inside an oversized buffer rather than past a struct-sized object. */
    {
        union {
            nesturbator_cheat cheat;
            uint8_t bytes[sizeof(nesturbator_cheat) + 4u];
        } oversized;
        memset(&oversized, 0, sizeof oversized);
        oversized.cheat = make_cheat(0x91d9u, 0xadu, 0u, 0u);
        oversized.cheat.size = (uint32_t)sizeof oversized.bytes;
        oversized.bytes[sizeof(nesturbator_cheat)] = 1u;
        CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &oversized.cheat, 1u),
                     NESTURBATOR_ERR_STRUCT_SIZE);
    }

    /* Every refusal left the previously accepted table in place. */
    CHECK_EQ_U64(nes->cheat_count, 1u);
    run_frames(inst, 2u);
    CHECK_EQ_HEX(pixels[0], 0x2du);
    nesturbator_destroy(inst);
}

static void test_lifecycle(void)
{
    static uint8_t image[IMAGE_CAP];
    static uint8_t second[IMAGE_CAP];
    static const uint8_t malformed[16] = {'N', 'E', 'S', 0x1au};
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;
    size_t size = build_read_image(image, sizeof image, 0x16u);
    size_t size2 = build_read_image(second, sizeof second, 0x42u);
    CHECK(size != 0u);
    CHECK(size2 != 0u);
    if (inst == NULL || size == 0u || size2 == 0u) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    size_t state_size = nesturbator_state_size(inst);
    CHECK(state_size != 0u);
    uint8_t *before = malloc(state_size);
    uint8_t *after = malloc(state_size);
    CHECK(before != NULL);
    CHECK(after != NULL);
    if (before == NULL || after == NULL || state_size == 0u) {
        free(before);
        free(after);
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_save_state(inst, before, state_size), NESTURBATOR_OK);
    nesturbator_cheat cheat = make_cheat(0x91d9u, 0xadu, 0u, 0u);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &cheat, 1u), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(inst, after, state_size), NESTURBATOR_OK);
    /* The table is not save-state content: setting it moves no saved byte. */
    CHECK(memcmp(before, after, state_size) == 0);

    /* A state load keeps the table. */
    CHECK_EQ_U64(nesturbator_load_state(inst, before, state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nes->cheat_count, 1u);
    run_frames(inst, 3u);
    CHECK_EQ_HEX(pixels[0], 0x2du);

    /* A soft reset keeps the table. */
    CHECK_EQ_U64(nesturbator_reset(inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nes->cheat_count, 1u);
    run_frames(inst, 3u);
    CHECK_EQ_HEX(pixels[0], 0x2du);

    /* A refused load leaves both the cartridge and the table unchanged. */
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, malformed, sizeof malformed),
                 NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(nes->cheat_count, 1u);
    run_frames(inst, 2u);
    CHECK_EQ_HEX(pixels[0], 0x2du);

    /* A successful load of another image clears the table. */
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, second, size2), NESTURBATOR_OK);
    CHECK_EQ_U64(nes->cheat_count, 0u);

    /* Unload clears the table. */
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &cheat, 1u), NESTURBATOR_OK);
    CHECK_EQ_U64(nes->cheat_count, 1u);
    nesturbator_unload_cartridge(inst);
    CHECK_EQ_U64(nes->cheat_count, 0u);

    free(before);
    free(after);
    nesturbator_destroy(inst);
}

/* Loads the read fixture, sets a cheat at the DMC's $C040 fetch address, arms
   one DMC sample and returns the byte the fetch stored. */
static uint8_t dmc_sample(uint8_t has_compare, uint8_t compare)
{
    static uint8_t image[IMAGE_CAP];
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;
    uint8_t sample = 0u;
    size_t size = build_read_image(image, sizeof image, 0x16u);
    image[16u + 0x40u] = 0x5au; /* the byte the DMC fetches at $C040 */
    CHECK(size != 0u);
    if (inst == NULL || size == 0u) {
        nesturbator_destroy(inst);
        return 0u;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    nesturbator_cheat cheat = make_cheat(0xc040u, 0x77u, has_compare, compare);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &cheat, 1u), NESTURBATOR_OK);
    nesturbator__apu_write(nes, 0x4010u, 0u);
    nesturbator__apu_write(nes, 0x4012u, 1u); /* $C040 in the DMC address map */
    nesturbator__apu_write(nes, 0x4013u, 0u); /* one byte */
    nesturbator__apu_write(nes, 0x4015u, 0x10u);
    nesturbator__apu_clock(nes, 1u);
    nesturbator__apu_clock(nes, 1u);
    nesturbator__apu_clock(nes, 1u);
    (void)nesturbator__bus_read(nes, 0x8000u);
    sample = nes->apu.dmc.sample_buffer;
    nesturbator_destroy(inst);
    return sample;
}

static void test_dmc_fetch(void)
{
    /* No compare: the fetch always takes the substitute. */
    CHECK_EQ_HEX(dmc_sample(0u, 0u), 0x77u);
    /* Eight-letter form with the original byte: still substituted. */
    CHECK_EQ_HEX(dmc_sample(1u, 0x5au), 0x77u);
    /* Eight-letter form with a different byte: the original stays. */
    CHECK_EQ_HEX(dmc_sample(1u, 0x00u), 0x5au);
}

/* The DMC memory get that takes an OAM-DMA GET slot applies the same
   substitution. */
static void test_oam_overlap_dmc_fetch(void)
{
    static uint8_t image[IMAGE_CAP];
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;
    size_t size = build_read_image(image, sizeof image, 0x16u);
    image[16u + 0x40u] = 0x5au;
    CHECK(size != 0u);
    if (inst == NULL || size == 0u) {
        nesturbator_destroy(inst);
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    nesturbator_cheat cheat = make_cheat(0xc040u, 0x77u, 1u, 0x5au);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &cheat, 1u), NESTURBATOR_OK);
    /* A DMC request pending as the OAM transfer starts: the halt lands on this
       cycle's GET phase, the dummy rides the next PUT, and the memory get takes
       the following GET slot. */
    nes->bus.apu_get_put_phase = 0u;
    nes->apu.dmc.dma_pending = 1u;
    nes->apu.dmc.enable_delay = 0u;
    nes->apu.dmc.dma_halt_phase = 1u;
    nes->apu.dmc.address = 0xc040u;
    nes->apu.dmc.remaining = 1u;
    nes->bus.oam_dma_pending = 1u;
    nes->bus.oam_dma_page = 2u;
    (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x77u);
    nesturbator_destroy(inst);
}

/* The mapper's write-cycle bus-conflict read and the raw page table stay
   original; only the CPU read cycle is substituted. */
static void test_write_cycle_exclusion(void)
{
    static uint8_t image[IMAGE_CAP];
    struct ines_spec spec;
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 8u; /* 128 KiB, so AxROM bank 3 is real */
    spec.chr_8k = 0u;  /* CHR RAM */
    spec.nes2 = 1u;
    spec.mapper = 7u;
    spec.submapper = 2u; /* bus conflicts AND the write with the ROM byte */
    spec.reset_vector = 0x8000u;
    size = ines_build(image, sizeof image, &spec);
    CHECK(size != 0u);
    if (inst == NULL || size == 0u) {
        nesturbator_destroy(inst);
        return;
    }
    image[16u + 0x0000u] = 0x03u; /* the ROM byte under a $8000 write */
    image[16u + 0x7ffcu] = 0x00u; /* reset vector visible in power-on bank 0 */
    image[16u + 0x7ffdu] = 0x80u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    nesturbator_cheat cheat = make_cheat(0x8000u, 0xffu, 0u, 0u);
    CHECK_EQ_U64(nesturbator_set_rom_cheats(inst, &cheat, 1u), NESTURBATOR_OK);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), 0x03u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x8000u), 0xffu);

    /* $17 AND the original $03 is $03; a substituted $FF would select bank $17. */
    nesturbator__bus_write(nes, 0x8000u, 0x17u);
    CHECK_EQ_HEX(nes->mapper.reg.axrom.bank, 0x03u);
    nesturbator_destroy(inst);
}

int main(void)
{
    test_tracer_substitution();
    test_validation_and_refusal();
    test_lifecycle();
    test_dmc_fetch();
    test_oam_overlap_dmc_fetch();
    test_write_cycle_exclusion();
    CHECK_DONE();
}
