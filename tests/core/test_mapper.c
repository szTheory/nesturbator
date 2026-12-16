/* MAP-01 (D-03 to D-08): the mapper seam on a synthetic NROM image with a test board
   installed. One function per behaviour. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "nesturbator.h"
#include "../check.h"
#include "../ines.h"
#include "../mapper_test.h"

#define IMAGE_CAP 40000u
#define PAL_MATRIX_IMAGE_CAP 300000u
#define PAL_MATRIX_FRAMES 8u
#define PAL_MATRIX_TONE_TIMER 100u
#define PAL_MATRIX_PCM_CAP (PAL_MATRIX_FRAMES * 960u)
#define PAL_MATRIX_FRAME_TICKS UINT64_C(1063920)
#define PAL_MATRIX_TRACE_CAP 32u

static uint8_t pal_matrix_image[PAL_MATRIX_IMAGE_CAP];
static uint8_t pal_matrix_chr[2u * INES_CHR_BANK];
static uint16_t pal_matrix_video[256u * 240u];
static int16_t pal_matrix_audio[1024u];
static int16_t pal_matrix_pcm[PAL_MATRIX_PCM_CAP];

struct pal_matrix_trace {
    int32_t previous;
    uint64_t rising_cycle[PAL_MATRIX_TRACE_CAP];
    uint32_t rising_count;
};

/* Builds an NROM image (16 KiB PRG, CHR ROM) and loads it. code is placed at $8000 and the
   reset vector points there. */
static struct nesturbator *make_instance(const uint8_t *code, size_t code_len, int trainer,
                                         int vertical)
{
    static uint8_t image[IMAGE_CAP];
    static const uint8_t trainer_bytes[INES_TRAINER_SIZE] = {0x6du};
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    struct ines_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.mirroring_vertical = (uint8_t)(vertical != 0);
    spec.trainer = trainer != 0 ? trainer_bytes : NULL;
    spec.prg_code = code;
    spec.prg_code_len = code_len;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    size = ines_build(image, IMAGE_CAP, &spec);
    CHECK(size != 0u);
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    return (struct nesturbator *)inst;
}

static struct nesturbator *make_plain(void)
{
    static const uint8_t jmp_self[3] = {0x4cu, 0x00u, 0x80u};
    return make_instance(jmp_self, sizeof jmp_self, 0, 0);
}

/* Writes to $8000, $8001 and $FFFF land on NULL write pages (ROM) and still reach the hook, in
   order, each stamped one cycle after the last (D-14: the stamp is the write's own cycle index). */
static void check_write_stamps(void)
{
    struct nesturbator *nes = make_plain();
    CHECK(nes->map.cpu_w[16] == NULL);
    CHECK(nes->map.cpu_w[47] == NULL);
    mapper_test_install(nes, NESTURBATOR_WATCH_CPU_WRITE);
    nesturbator__bus_write(nes, 0x8000u, 0x11u);
    uint64_t c0 = nes->cpu_cycle - 1u; /* the write's own zero-based cycle index */
    nesturbator__bus_write(nes, 0x8001u, 0x22u);
    uint64_t c1 = nes->cpu_cycle - 1u; /* the write's own zero-based cycle index */
    nesturbator__bus_write(nes, 0xffffu, 0x33u);
    uint64_t c2 = nes->cpu_cycle - 1u; /* the write's own zero-based cycle index */
    CHECK_EQ_U64(mapper_test_write_count, 3u);
    CHECK_EQ_HEX(mapper_test_writes[0].addr, 0x8000u);
    CHECK_EQ_HEX(mapper_test_writes[1].addr, 0x8001u);
    CHECK_EQ_HEX(mapper_test_writes[2].addr, 0xffffu);
    CHECK_EQ_HEX(mapper_test_writes[0].value, 0x11u);
    CHECK_EQ_HEX(mapper_test_writes[1].value, 0x22u);
    CHECK_EQ_HEX(mapper_test_writes[2].value, 0x33u);
    CHECK_EQ_U64(mapper_test_writes[0].cpu_cycle, c0);
    CHECK_EQ_U64(mapper_test_writes[1].cpu_cycle, c1);
    CHECK_EQ_U64(mapper_test_writes[2].cpu_cycle, c2);
    CHECK_EQ_U64(c1, c0 + 1u);
    CHECK_EQ_U64(c2, c1 + 1u);
    nesturbator_destroy((nesturbator *)nes);
}

/* D-14: after a load cpu_cycle is 0 and the first write reaches the hook with stamp 0; the next
   carries 1. */
static void check_stamp_is_cycle_index(void)
{
    struct nesturbator *nes = make_plain();
    CHECK_EQ_U64(nes->cpu_cycle, 0u);
    mapper_test_install(nes, NESTURBATOR_WATCH_CPU_WRITE);
    nesturbator__bus_write(nes, 0x8000u, 0x11u);
    nesturbator__bus_write(nes, 0x8001u, 0x22u);
    CHECK_EQ_U64(mapper_test_write_count, 2u);
    CHECK_EQ_U64(mapper_test_writes[0].cpu_cycle, 0u);
    CHECK_EQ_U64(mapper_test_writes[1].cpu_cycle, 1u);
    CHECK_EQ_U64(nes->cpu_cycle, 2u);
    nesturbator_destroy((nesturbator *)nes);
}

/* WR-03: below $4020 there is no cartridge page; a read through the table is the open-bus latch. */
static void check_map_cpu_read_below_4020(void)
{
    struct nesturbator *nes = make_plain();
    nes->bus.open_bus = 0x9du;
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x4018u), 0x9du);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x401fu), 0x9du);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x0000u), 0x9du);
    nesturbator_destroy((nesturbator *)nes);
}

/* A trainer image has PRG RAM at $6000: the write both stores and reaches the hook. */
static void check_hook_on_writable_page(void)
{
    static const uint8_t jmp_self[3] = {0x4cu, 0x00u, 0x80u};
    struct nesturbator *nes = make_instance(jmp_self, sizeof jmp_self, 1, 0);
    mapper_test_install(nes, NESTURBATOR_WATCH_CPU_WRITE);
    nesturbator__bus_write(nes, 0x6000u, 0xa5u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0xa5u);
    CHECK_EQ_U64(mapper_test_write_count, 1u);
    CHECK_EQ_HEX(mapper_test_writes[0].addr, 0x6000u);
    nesturbator_destroy((nesturbator *)nes);
}

/* The oracle cpu_cycle * 24 == ticks holds for NTSC only (24 ticks per CPU cycle). D-04 keeps
   cpu_cycle because that ratio is not true on other regions. */
static void check_cpu_stamps(void)
{
    /* STA $8000; STA $8001; JMP $8006 */
    static const uint8_t code[] = {0x8du, 0x00u, 0x80u, 0x8du, 0x01u, 0x80u, 0x4cu, 0x06u, 0x80u};
    struct nesturbator *nes = make_instance(code, sizeof code, 0, 0);
    mapper_test_install(nes, NESTURBATOR_WATCH_CPU_WRITE);
    nesturbator__cpu_step(nes);
    CHECK_EQ_U64(nes->cpu_cycle * 24u, nes->ticks);
    nesturbator__cpu_step(nes);
    CHECK_EQ_U64(nes->cpu_cycle * 24u, nes->ticks);
    CHECK_EQ_U64(mapper_test_write_count, 2u);
    CHECK_EQ_U64(mapper_test_writes[1].cpu_cycle - mapper_test_writes[0].cpu_cycle, 4u);
    nesturbator_destroy((nesturbator *)nes);
}

/* An OAM DMA between two writes advances the stamp by the DMA's cycles: one write to $4014, 513
   or 514 DMA cycles, one read and the second write. The ticks ratio is an NTSC-only oracle. */
static void check_dma_stamps(void)
{
    struct nesturbator *nes = make_plain();
    mapper_test_install(nes, NESTURBATOR_WATCH_CPU_WRITE);
    nesturbator__bus_write(nes, 0x8000u, 0x01u);
    uint64_t ticks_before = nes->ticks;
    CHECK_EQ_U64(nes->cpu_cycle * 24u, nes->ticks);
    nesturbator__bus_write(nes, 0x4014u, 2u);
    (void)nesturbator__bus_read(nes, 0x0000u);
    nesturbator__bus_write(nes, 0x8001u, 0x02u);
    CHECK_EQ_U64(nes->cpu_cycle * 24u, nes->ticks);
    CHECK_EQ_U64(mapper_test_write_count, 2u);
    uint64_t delta = mapper_test_writes[1].cpu_cycle - mapper_test_writes[0].cpu_cycle;
    CHECK_EQ_U64(delta, (nes->ticks - ticks_before) / 24u);
    CHECK(delta == 516u || delta == 517u);
    nesturbator_destroy((nesturbator *)nes);
}

/* D-06: iNES flags 6 bit 0 clear is horizontal mirroring, set is vertical. */
static void check_nametable_map(void)
{
    static const uint8_t jmp_self[3] = {0x4cu, 0x00u, 0x80u};
    struct nesturbator *nes = make_instance(jmp_self, sizeof jmp_self, 0, 0);
    CHECK_EQ_U64(nes->map.nt[0], 0u);
    CHECK_EQ_U64(nes->map.nt[1], 0u);
    CHECK_EQ_U64(nes->map.nt[2], 1u);
    CHECK_EQ_U64(nes->map.nt[3], 1u);
    nesturbator_destroy((nesturbator *)nes);
    nes = make_instance(jmp_self, sizeof jmp_self, 0, 1);
    CHECK_EQ_U64(nes->map.nt[0], 0u);
    CHECK_EQ_U64(nes->map.nt[1], 1u);
    CHECK_EQ_U64(nes->map.nt[2], 0u);
    CHECK_EQ_U64(nes->map.nt[3], 1u);
    nesturbator_destroy((nesturbator *)nes);
}

/* NESdev "Bus conflict": the ROM drives the bus too, so the board sees the AND. */
static void check_bus_conflict(void)
{
    struct nesturbator *nes = make_plain();
    nes->cart.prg[0x10] = 0x5au;
    mapper_test_install(nes, NESTURBATOR_WATCH_CPU_WRITE | NESTURBATOR_WATCH_BUS_CONFLICT);
    nesturbator__bus_write(nes, 0x8010u, 0x0fu);
    CHECK_EQ_U64(mapper_test_write_count, 1u);
    CHECK_EQ_HEX(mapper_test_writes[0].value, 0x0au);
    mapper_test_install(nes, NESTURBATOR_WATCH_CPU_WRITE);
    nesturbator__bus_write(nes, 0x8010u, 0x0fu);
    CHECK_EQ_U64(mapper_test_write_count, 1u);
    CHECK_EQ_HEX(mapper_test_writes[0].value, 0x0fu);
    nesturbator_destroy((nesturbator *)nes);
}

static void check_watch_zero(void)
{
    struct nesturbator *nes = make_plain();
    mapper_test_install(nes, 0u);
    nesturbator__bus_write(nes, 0x8000u, 0x01u);
    CHECK_EQ_U64(mapper_test_write_count, 0u);
    nesturbator_destroy((nesturbator *)nes);
}

/* A zeroed instance has no cartridge: NULL pages, watch 0 (D-03, D-06). */
static void check_empty_instance(void)
{
    static struct nesturbator nes;
    memset(&nes, 0, sizeof nes);
    nes.bus.open_bus = 0xc3u;
    CHECK_EQ_HEX(nesturbator__bus_read(&nes, 0x5000u), 0xc3u);
    CHECK_EQ_HEX(nesturbator__bus_read(&nes, 0x9000u), 0xc3u);
    nesturbator__bus_write(&nes, 0x8000u, 0x12u); /* dropped; the NULL ops are never called */
    CHECK_EQ_U64(nes.map.watch, 0u);
    CHECK_EQ_U64(nesturbator__ppu_read(&nes, 0x0123u), 0u);
    nesturbator__ppu_write(&nes, 0x0123u, 0x55u); /* NULL CHR write page: dropped */
    CHECK_EQ_U64(nesturbator__ppu_read(&nes, 0x0123u), 0u);
}

/* D-03: a bank number is reduced with a true modulo against the validated size. */
static void check_bank_modulo(void)
{
    struct nesturbator *nes = make_plain();
    CHECK_EQ_U64(nes->cart.prg_size, 16384u);
    CHECK(nesturbator__map_prg(nes, 16u) == nesturbator__map_prg(nes, 0u));
    CHECK(nesturbator__map_prg(nes, 47u) == nes->cart.prg + 15u * 1024u);
    CHECK(nesturbator__map_chr(nes, 8u) == nesturbator__map_chr(nes, 0u));
    nesturbator_destroy((nesturbator *)nes);
}

/* D-05: the CPU IRQ line is frame (not inhibited) OR DMC OR mapper. */
static void check_irq_or(void)
{
    struct nesturbator *nes = make_plain();
    for (unsigned c = 0u; c < 8u; ++c) {
        nes->apu.frame_irq_inhibit = 0u;
        nes->apu.frame_irq = (uint8_t)(c & 1u);
        nes->apu.dmc.irq = (uint8_t)((c >> 1) & 1u);
        nes->mapper.irq = (uint8_t)((c >> 2) & 1u);
        nesturbator__irq_update(nes);
        CHECK_EQ_U64(nes->cpu.irq_line, c != 0u ? 1u : 0u);
    }
    nes->apu.frame_irq = 1u;
    nes->apu.frame_irq_inhibit = 1u;
    nes->apu.dmc.irq = 0u;
    nes->mapper.irq = 0u;
    nesturbator__irq_update(nes);
    CHECK_EQ_U64(nes->cpu.irq_line, 0u);

    nes->apu.frame_irq = 0u;
    nes->apu.frame_irq_inhibit = 0u;
    nes->mapper.irq = 1u;
    nes->apu.dmc.irq = 1u;
    nesturbator__irq_update(nes);
    CHECK_EQ_U64(nes->cpu.irq_line, 1u);
    nes->mapper.irq = 0u;
    nesturbator__irq_update(nes);
    CHECK_EQ_U64(nes->cpu.irq_line, 1u);
    nes->apu.dmc.irq = 0u;
    nesturbator__irq_update(nes);
    CHECK_EQ_U64(nes->cpu.irq_line, 0u);
    nesturbator_destroy((nesturbator *)nes);
}

static void check_irq_through_hook(void)
{
    struct nesturbator *nes = make_plain();
    mapper_test_install(nes, NESTURBATOR_WATCH_CPU_WRITE);
    nesturbator__bus_write(nes, 0xe000u, 1u);
    CHECK_EQ_U64(nes->cpu.irq_line, 1u);
    nesturbator__bus_write(nes, 0xe000u, 0u);
    CHECK_EQ_U64(nes->cpu.irq_line, 0u);
    nes->apu.dmc.irq = 1u;
    nesturbator__bus_write(nes, 0xe000u, 1u);
    nesturbator__bus_write(nes, 0xe000u, 0u);
    CHECK_EQ_U64(nes->cpu.irq_line, 1u);
    nesturbator_destroy((nesturbator *)nes);
}

/* Mapper registers live in nes->mapper, which a soft reset keeps; the reset runs 7 CPU cycles. */
static void check_reset_keeps_board(void)
{
    struct nesturbator *nes = make_plain();
    struct nesturbator__mapper before;
    nes->mapper.irq = 1u;
    memcpy(&before, &nes->mapper, sizeof before);
    uint64_t cycles = nes->cpu_cycle;
    CHECK_EQ_U64(nesturbator_reset((nesturbator *)nes), NESTURBATOR_OK);
    CHECK_EQ_U64(memcmp(&before, &nes->mapper, sizeof before), 0);
    CHECK_EQ_U64(nes->cpu_cycle, cycles + 7u);
    nesturbator_destroy((nesturbator *)nes);
}

#define REGION_BOARD_CAP 300000u

static size_t region_board_image(uint8_t *image, size_t capacity, uint16_t mapper,
                                 uint8_t submapper, int nes2, uint8_t timing)
{
    static const uint8_t loop[] = {0x4cu, 0x00u, 0x80u};
    struct ines_spec spec;
    memset(&spec, 0, sizeof spec);
    spec.nes2 = (uint8_t)(nes2 != 0);
    spec.mapper = mapper;
    spec.submapper = submapper;
    spec.prg_code = loop;
    spec.prg_code_len = sizeof loop;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    switch (mapper) {
    case 0u:
    case 3u:
    case 4u:
        spec.prg_16k = 1u;
        spec.chr_8k = 1u;
        break;
    case 1u:
    case 2u:
    case 7u:
        spec.prg_16k = 2u;
        spec.chr_8k = mapper == 1u ? 1u : 0u;
        break;
    case 9u:
        spec.prg_16k = 8u;
        spec.chr_8k = 16u;
        break;
    default:
        spec.prg_16k = 1u;
        spec.chr_8k = 1u;
        break;
    }
    size_t size = ines_build(image, capacity, &spec);
    if (size != 0u && nes2)
        image[12] = timing;
    return size;
}

static nesturbator *region_board_new_instance(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    return inst;
}

static void check_pal_admission_row(uint16_t mapper, uint8_t submapper, int nes2, uint8_t timing,
                                    enum nesturbator_region_preference preference,
                                    nesturbator_status want)
{
    uint8_t *image = (uint8_t *)malloc(REGION_BOARD_CAP);
    nesturbator *inst = region_board_new_instance();
    size_t size = region_board_image(image, REGION_BOARD_CAP, mapper, submapper, nes2, timing);
    CHECK(size != 0u);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size, preference), want);
    if (want == NESTURBATOR_OK) {
        CHECK_EQ_U64(nesturbator_get_region(inst),
                     preference == NESTURBATOR_REGION_PREFERENCE_PAL || timing == 1u
                         ? NESTURBATOR_REGION_PAL
                         : NESTURBATOR_REGION_NTSC);
    } else {
        CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);
    }
    nesturbator_destroy(inst);
    free(image);
}

static void check_regional_board_admission(void)
{
    static const struct {
        uint16_t mapper;
        uint8_t submapper;
    } pal_nes2[] = {{0u, 0u}, {1u, 0u}, {2u, 0u}, {2u, 1u}, {3u, 0u}, {3u, 1u}, {4u, 0u}, {7u, 0u}},
      pal_legacy[] = {{0u, 0u}, {1u, 0u}, {2u, 0u}, {3u, 0u}, {4u, 0u}, {7u, 0u}},
      ntsc_only[] = {{1u, 5u}, {2u, 2u}, {3u, 2u}, {4u, 4u}, {7u, 2u}, {9u, 0u}};

    for (size_t i = 0u; i < sizeof pal_nes2 / sizeof pal_nes2[0]; ++i)
        check_pal_admission_row(pal_nes2[i].mapper, pal_nes2[i].submapper, 1, 1u,
                                NESTURBATOR_REGION_PREFERENCE_AUTO, NESTURBATOR_OK);
    for (size_t i = 0u; i < sizeof pal_legacy / sizeof pal_legacy[0]; ++i)
        check_pal_admission_row(pal_legacy[i].mapper, 0u, 0, 0u, NESTURBATOR_REGION_PREFERENCE_PAL,
                                NESTURBATOR_OK);

    for (size_t i = 0u; i < sizeof ntsc_only / sizeof ntsc_only[0]; ++i) {
        uint8_t *image = (uint8_t *)malloc(REGION_BOARD_CAP);
        nesturbator *inst = region_board_new_instance();
        size_t size = region_board_image(image, REGION_BOARD_CAP, ntsc_only[i].mapper,
                                         ntsc_only[i].submapper, 1, 2u);
        CHECK(size != 0u);
        CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size,
                                                       NESTURBATOR_REGION_PREFERENCE_NTSC),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);
        if (ntsc_only[i].mapper == 9u) {
            static uint16_t video[256u * 240u];
            static int16_t audio[1024];
            nesturbator_frame io;
            memset(&io, 0, sizeof io);
            io.size = (uint32_t)sizeof io;
            io.video = video;
            io.video_pitch = 256u;
            io.audio = audio;
            io.audio_capacity = 1024u;
            CHECK_EQ_U64(nesturbator_run_frame(inst, &io), NESTURBATOR_OK);
            CHECK_EQ_U64(io.frame_number, 1u);
        }
        CHECK_EQ_U64(
            nesturbator_load_cartridge_region(inst, image, size, NESTURBATOR_REGION_PREFERENCE_PAL),
            NESTURBATOR_ERR_CARTRIDGE);
        CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);
        nesturbator_destroy(inst);
        free(image);
    }

    check_pal_admission_row(0u, 1u, 1, 1u, NESTURBATOR_REGION_PREFERENCE_AUTO,
                            NESTURBATOR_ERR_CARTRIDGE);
    check_pal_admission_row(2u, 3u, 1, 1u, NESTURBATOR_REGION_PREFERENCE_AUTO,
                            NESTURBATOR_ERR_CARTRIDGE);
    check_pal_admission_row(8u, 0u, 1, 1u, NESTURBATOR_REGION_PREFERENCE_AUTO,
                            NESTURBATOR_ERR_CARTRIDGE);

    uint8_t *image = (uint8_t *)malloc(REGION_BOARD_CAP);
    nesturbator *inst = region_board_new_instance();
    size_t size = region_board_image(image, REGION_BOARD_CAP, 0u, 0u, 1, 1u);
    image[9] = 1u; /* Size extension no longer matches the supplied ROM payload. */
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(inst, image, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_ERR_CARTRIDGE);
    size = region_board_image(image, REGION_BOARD_CAP, 0u, 0u, 1, 1u);
    image[10] = 7u; /* NROM refuses every PRG RAM declaration. */
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(inst, image, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_ERR_CARTRIDGE);
    nesturbator_destroy(inst);
    free(image);
}

static void pal_matrix_emit_store(uint8_t *code, size_t capacity, size_t *length, uint16_t addr,
                                  uint8_t value)
{
    if (*length > capacity - 5u) {
        CHECK(0);
        return;
    }
    code[(*length)++] = 0xa9u;
    code[(*length)++] = value;
    code[(*length)++] = 0x8du;
    code[(*length)++] = (uint8_t)addr;
    code[(*length)++] = (uint8_t)(addr >> 8u);
}

static void pal_matrix_emit_read_store(uint8_t *code, size_t capacity, size_t *length,
                                       uint16_t addr)
{
    if (*length > capacity - 6u) {
        CHECK(0);
        return;
    }
    code[(*length)++] = 0xadu;
    code[(*length)++] = (uint8_t)addr;
    code[(*length)++] = (uint8_t)(addr >> 8u);
    code[(*length)++] = 0x8du;
    code[(*length)++] = 0x00u;
    code[(*length)++] = 0x00u;
}

static size_t pal_matrix_make_program(uint16_t mapper, uint16_t start, uint8_t *code,
                                      size_t capacity, uint16_t *loop_addr)
{
    size_t length = 0u;
    switch (mapper) {
    case 0u:
        /* A write to ROM is inert; reading the CPU page below observes NROM. */
        pal_matrix_emit_store(code, capacity, &length, 0x8000u, 0x01u);
        break;
    case 1u:
        for (unsigned bit = 0u; bit < 5u; ++bit)
            pal_matrix_emit_store(code, capacity, &length, 0x8000u, (uint8_t)((0x0du >> bit) & 1u));
        break;
    case 2u:
    case 3u:
        pal_matrix_emit_store(code, capacity, &length, 0x8000u, 0x01u);
        break;
    case 4u:
        pal_matrix_emit_store(code, capacity, &length, 0xc000u, 0u);
        pal_matrix_emit_store(code, capacity, &length, 0xc001u, 0u);
        pal_matrix_emit_store(code, capacity, &length, 0xe001u, 1u);
        break;
    case 7u:
        pal_matrix_emit_store(code, capacity, &length, 0x8000u, 0x10u);
        break;
    default:
        CHECK(0);
        return 0u;
    }

    pal_matrix_emit_read_store(code, capacity, &length, 0x8000u);
    pal_matrix_emit_store(code, capacity, &length, 0x4015u, 0x01u);
    pal_matrix_emit_store(code, capacity, &length, 0x4000u, 0xbfu);
    pal_matrix_emit_store(code, capacity, &length, 0x4002u, (uint8_t)PAL_MATRIX_TONE_TIMER);
    pal_matrix_emit_store(code, capacity, &length, 0x4003u, (uint8_t)(PAL_MATRIX_TONE_TIMER >> 8u));
    if (mapper == 4u) {
        pal_matrix_emit_store(code, capacity, &length, 0x2000u, 0x18u);
        pal_matrix_emit_store(code, capacity, &length, 0x2001u, 0x18u);
    }
    if (length > capacity - 3u) {
        CHECK(0);
        return 0u;
    }
    *loop_addr = (uint16_t)(start + length);
    code[length++] = 0x4cu;
    code[length++] = (uint8_t)*loop_addr;
    code[length++] = (uint8_t)(*loop_addr >> 8u);
    return length;
}

static size_t pal_matrix_build_image(uint16_t mapper, uint8_t submapper, uint8_t *image,
                                     size_t capacity, uint16_t *loop_addr)
{
    struct ines_spec spec;
    struct ines_segment segments[2];
    uint8_t code[128];
    uint8_t conflict_byte = 0xffu;
    size_t segment_count = 0u;
    uint32_t code_offset;
    uint16_t code_addr;
    size_t code_len;
    memset(&spec, 0, sizeof spec);
    spec.nes2 = 1u;
    spec.mapper = mapper;
    spec.submapper = submapper;
    switch (mapper) {
    case 0u:
        spec.prg_16k = 1u;
        spec.chr_8k = 1u;
        code_offset = 0u;
        code_addr = 0x8000u;
        break;
    case 1u:
        spec.prg_16k = 2u;
        spec.chr_8k = 1u;
        code_offset = INES_PRG_BANK;
        code_addr = 0xc000u;
        break;
    case 2u:
        spec.prg_16k = 2u;
        spec.chr_8k = 1u;
        code_offset = INES_PRG_BANK;
        code_addr = 0xc000u;
        if (submapper == 0u) {
            segments[segment_count].prg_offset = 0u;
            segments[segment_count].bytes = &conflict_byte;
            segments[segment_count++].len = 1u;
        }
        break;
    case 3u:
        spec.prg_16k = 1u;
        spec.chr_8k = 2u;
        code_offset = 0u;
        code_addr = 0x8000u;
        memset(pal_matrix_chr, 0, sizeof pal_matrix_chr);
        pal_matrix_chr[0] = 0x11u;
        pal_matrix_chr[INES_CHR_BANK] = 0x5au;
        spec.chr_data = pal_matrix_chr;
        spec.chr_data_len = sizeof pal_matrix_chr;
        break;
    case 4u:
        spec.prg_16k = 8u;
        spec.chr_8k = 0u;
        code_offset = 15u * 8192u;
        code_addr = 0xe000u;
        break;
    case 7u:
        spec.prg_16k = 2u;
        spec.chr_8k = 0u;
        code_offset = 0u;
        code_addr = 0x8000u;
        break;
    default:
        CHECK(0);
        return 0u;
    }

    code_len = pal_matrix_make_program(mapper, code_addr, code, sizeof code, loop_addr);
    if (code_len == 0u)
        return 0u;
    if (code_offset == 0u) {
        spec.prg_code = code;
        spec.prg_code_len = code_len;
    } else {
        segments[segment_count].prg_offset = code_offset;
        segments[segment_count].bytes = code;
        segments[segment_count++].len = code_len;
    }
    spec.segments = segments;
    spec.segment_count = segment_count;
    spec.nmi_vector = *loop_addr;
    spec.reset_vector = code_addr;
    spec.irq_vector = *loop_addr;
    size_t size = ines_build(image, capacity, &spec);
    if (size != 0u)
        image[12] = 1u;
    return size;
}

static void pal_matrix_observe_transition(void *context, uint64_t cycle, int32_t level)
{
    struct pal_matrix_trace *trace = context;
    if (level > 0 && trace->previous <= 0 && trace->rising_count < PAL_MATRIX_TRACE_CAP)
        trace->rising_cycle[trace->rising_count++] = cycle;
    trace->previous = level;
}

static uint64_t pal_matrix_samples(uint64_t frames)
{
    return frames * PAL_MATRIX_FRAME_TICKS * UINT64_C(640) / UINT64_C(709379);
}

static uint64_t pal_matrix_pitch_q8(uint8_t pal)
{
    const uint64_t cycles = UINT64_C(16) * (PAL_MATRIX_TONE_TIMER + 1u);
    const uint64_t num = pal != 0u ? UINT64_C(53203425) : UINT64_C(236250000);
    const uint64_t den = pal != 0u ? UINT64_C(32) : UINT64_C(132);
    return (UINT64_C(48000) * cycles * den * 256u + num / 2u) / num;
}

static unsigned pal_matrix_measure_lag(const int16_t *samples, uint32_t count, uint64_t pitch_q8)
{
    if (count < 100u)
        return 0u;
    int64_t sum = 0;
    for (uint32_t i = 0u; i < count; ++i)
        sum += samples[i];
    const int32_t mean = (int32_t)(sum / count);
    const unsigned expected = (unsigned)((pitch_q8 + 128u) / 256u);
    const unsigned first = expected > 3u ? expected - 3u : 1u;
    const unsigned last = expected + 3u;
    int64_t best = INT64_MIN;
    unsigned lag_best = 0u;
    for (unsigned lag = first; lag <= last; ++lag) {
        int64_t correlation = 0;
        for (uint32_t i = 0u; i + lag < count; ++i) {
            int64_t a = (int32_t)samples[i] - mean;
            int64_t b = (int32_t)samples[i + lag] - mean;
            correlation += a * b;
        }
        if (correlation > best) {
            best = correlation;
            lag_best = lag;
        }
    }
    return lag_best;
}

static void pal_matrix_check_board(const struct nesturbator *nes, uint16_t mapper,
                                   uint16_t loop_addr)
{
    CHECK_EQ_U64(nes->mapper.id, mapper);
    CHECK_EQ_U64(nes->cpu.pc, loop_addr);
    switch (mapper) {
    case 0u:
        CHECK(nes->map.cpu_r[16] == nes->cart.prg);
        CHECK_EQ_HEX(nes->bus.ram[0], 0xa9u);
        break;
    case 1u:
        CHECK_EQ_HEX(nes->mapper.reg.mmc1.control_x ^ 0x0cu, 0x0du);
        CHECK_EQ_U64(nes->mapper.reg.mmc1.count, 0u);
        CHECK(nes->map.cpu_r[32] == nes->cart.prg + INES_PRG_BANK);
        CHECK_EQ_U64(nes->map.nt[0], 1u);
        CHECK_EQ_U64(nes->map.nt[1], 1u);
        break;
    case 2u:
        CHECK_EQ_U64(nes->mapper.reg.uxrom.bank, 1u);
        CHECK(nes->map.cpu_r[16] == nes->cart.prg + INES_PRG_BANK);
        CHECK_EQ_HEX(nes->bus.ram[0], 0xa9u);
        break;
    case 3u:
        CHECK_EQ_U64(nes->mapper.reg.cnrom.bank, 1u);
        CHECK(nes->map.chr_r[0] == nes->cart.chr + INES_CHR_BANK);
        CHECK_EQ_HEX(nes->cart.chr[INES_CHR_BANK], 0x5au);
        break;
    case 4u:
        CHECK_EQ_U64(nes->mapper.reg.mmc3.latch, 0u);
        CHECK_EQ_U64(nes->mapper.reg.mmc3.irq_enable, 1u);
        CHECK_EQ_HEX(nes->ppu.mask, 0x18u);
        CHECK(nes->map.cpu_r[40] == nes->cart.prg + 15u * 8192u);
        break;
    case 7u:
        CHECK_EQ_HEX(nes->mapper.reg.axrom.bank, 0x10u);
        CHECK(nes->map.cpu_r[16] == nes->cart.prg);
        CHECK_EQ_U64(nes->map.nt[0], 1u);
        CHECK_EQ_U64(nes->map.nt[1], 1u);
        CHECK_EQ_HEX(nes->bus.ram[0], 0xa9u);
        break;
    default:
        CHECK(0);
        break;
    }
}

static void check_pal_board_pcm_matrix(void)
{
    static const struct {
        uint16_t mapper;
        uint8_t submapper;
    } pal_pairs[] = {{0u, 0u}, {1u, 0u}, {2u, 0u}, {2u, 1u},
                     {3u, 0u}, {3u, 1u}, {4u, 0u}, {7u, 0u}};
    for (size_t pair = 0u; pair < sizeof pal_pairs / sizeof pal_pairs[0]; ++pair) {
        uint16_t loop_addr = 0u;
        const size_t image_size =
            pal_matrix_build_image(pal_pairs[pair].mapper, pal_pairs[pair].submapper,
                                   pal_matrix_image, sizeof pal_matrix_image, &loop_addr);
        CHECK(image_size != 0u);
        nesturbator *inst = region_board_new_instance();
        CHECK(inst != NULL);
        if (image_size == 0u || inst == NULL) {
            nesturbator_destroy(inst);
            continue;
        }
        CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, pal_matrix_image, image_size,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_PAL);
        struct nesturbator *nes = (struct nesturbator *)inst;
        struct pal_matrix_trace trace;
        memset(&trace, 0, sizeof trace);
        nesturbator__apu_set_transition_sink(nes, pal_matrix_observe_transition, &trace);
        uint32_t captured = 0u;
        unsigned nonzero = 0u;
        for (uint64_t frame = 0u; frame < PAL_MATRIX_FRAMES; ++frame) {
            nesturbator_frame io;
            memset(&io, 0, sizeof io);
            io.size = (uint32_t)sizeof io;
            io.video = pal_matrix_video;
            io.video_pitch = 256u;
            io.audio = pal_matrix_audio;
            io.audio_capacity = (uint32_t)(sizeof pal_matrix_audio / sizeof pal_matrix_audio[0]);
            CHECK_EQ_U64(nesturbator_run_frame(inst, &io), NESTURBATOR_OK);
            CHECK_EQ_U64(io.audio_count,
                         pal_matrix_samples(frame + 1u) - pal_matrix_samples(frame));
            CHECK(io.ticks >= (frame + 1u) * PAL_MATRIX_FRAME_TICKS);
            CHECK(io.ticks < (frame + 1u) * PAL_MATRIX_FRAME_TICKS + 320u);
            CHECK_EQ_U64(nes->ticks, nes->cpu_cycle * 32u);
            CHECK_EQ_U64(nes->ppu.ppu_ticks, (nes->ticks / 10u) * 10u);
            uint64_t dots = nes->ppu.ppu_ticks / 10u;
            uint64_t position = dots % (312u * 341u);
            CHECK_EQ_U64(nes->ppu.scanline, position / 341u);
            CHECK_EQ_U64(nes->ppu.dot, position % 341u);
            CHECK_EQ_U64(nes->cpu.pc, loop_addr);
            for (uint32_t sample = 0u; sample < io.audio_count; ++sample)
                nonzero += pal_matrix_audio[sample] != 0;
            if (frame != 0u) {
                uint32_t count = io.audio_count;
                if (count > PAL_MATRIX_PCM_CAP - captured)
                    count = PAL_MATRIX_PCM_CAP - captured;
                memcpy(pal_matrix_pcm + captured, pal_matrix_audio,
                       (size_t)count * sizeof pal_matrix_audio[0]);
                captured += count;
            }
        }
        pal_matrix_check_board(nes, pal_pairs[pair].mapper, loop_addr);
        CHECK(nonzero != 0u);
        CHECK(trace.rising_count >= 3u);
        const uint64_t expected_cycles = UINT64_C(16) * (PAL_MATRIX_TONE_TIMER + 1u);
        for (uint32_t i = 1u; i < trace.rising_count; ++i)
            CHECK_EQ_U64(trace.rising_cycle[i] - trace.rising_cycle[i - 1u], expected_cycles);
        const uint64_t expected_period = pal_matrix_pitch_q8(1u);
        const uint64_t ntsc_period = pal_matrix_pitch_q8(0u);
        const unsigned measured = pal_matrix_measure_lag(pal_matrix_pcm, captured, expected_period);
        CHECK(measured != 0u);
        CHECK((uint64_t)measured * 256u + 256u >= expected_period &&
              (uint64_t)measured * 256u <= expected_period + 256u);
        CHECK((uint64_t)measured * 256u + 256u < ntsc_period ||
              (uint64_t)ntsc_period + 256u < (uint64_t)measured * 256u);
        nesturbator_destroy(inst);
    }
}

int main(void)
{
    check_write_stamps();
    check_stamp_is_cycle_index();
    check_map_cpu_read_below_4020();
    check_hook_on_writable_page();
    check_cpu_stamps();
    check_dma_stamps();
    check_nametable_map();
    check_bus_conflict();
    check_watch_zero();
    check_empty_instance();
    check_bank_modulo();
    check_irq_or();
    check_irq_through_hook();
    check_reset_keeps_board();
    check_regional_board_admission();
    check_pal_board_pcm_matrix();
    CHECK_DONE();
}
