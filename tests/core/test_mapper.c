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

/* Phase 50 FC-GMK bus fixtures use generated marker bytes described by the
   Phase 49 fixture specification. */
#define FCGMK_TEST_IMAGE_SIZE (16u + 262144u + 131072u)
static uint8_t fcgmk_test_image[FCGMK_TEST_IMAGE_SIZE];

static struct nesturbator *make_fcgmk(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(fcgmk_test_image, 0, sizeof fcgmk_test_image);
    memcpy(fcgmk_test_image, "NES\032", 4u);
    fcgmk_test_image[4] = 0x10u;
    fcgmk_test_image[5] = 0x10u;
    fcgmk_test_image[6] = 0x50u;
    fcgmk_test_image[7] = 0x40u;
    for (uint32_t bank = 0u; bank < 32u; ++bank) {
        for (uint32_t offset = 0u; offset < 8192u; ++offset) {
            fcgmk_test_image[16u + bank * 8192u + offset] = (uint8_t)((bank << 3) | (offset & 7u));
        }
    }
    for (uint32_t bank = 0u; bank < 128u; ++bank) {
        for (uint32_t offset = 0u; offset < 1024u; ++offset) {
            fcgmk_test_image[16u + 262144u + bank * 1024u + offset] =
                (uint8_t)((bank << 1) | (offset & 1u));
        }
    }
    /* The fixed last bank supplies a valid deterministic reset vector. */
    fcgmk_test_image[16u + 31u * 8192u + 0x1ffcu] = 0x00u;
    fcgmk_test_image[16u + 31u * 8192u + 0x1ffdu] = 0x80u;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge_board(inst, fcgmk_test_image, sizeof fcgmk_test_image,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_OK);
    return (struct nesturbator *)inst;
}

static void fcgmk_psg_write(struct nesturbator *nes, uint16_t select_addr, uint8_t select,
                            uint16_t data_addr, uint8_t value)
{
    nesturbator__bus_write(nes, select_addr, select);
    nesturbator__bus_write(nes, data_addr, value);
}

static void check_fcgmk_psg_ports_and_masks(void)
{
    struct nesturbator *nes = make_fcgmk();
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    static const uint8_t prg_before[] = {0x00u, 0x07u, 0x00u, 0x07u, 0xf8u, 0xffu};
    static const uint16_t prg_addr[] = {0x8000u, 0x9fffu, 0xa000u, 0xbfffu, 0xe000u, 0xffffu};
    for (unsigned i = 0u; i < sizeof prg_addr / sizeof prg_addr[0]; ++i)
        CHECK_EQ_HEX(nesturbator__bus_read(nes, prg_addr[i]), prg_before[i]);

    /* Select and data ports mirror across their full 8 KiB ranges. */
    fcgmk_psg_write(nes, 0xdfffu, 0x00u, 0xffffu, 0x34u);
    CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[0], 0x34u);
    for (uint8_t channel = 0u; channel < 3u; ++channel) {
        uint8_t low_reg = (uint8_t)(channel * 2u);
        fcgmk_psg_write(nes, 0xc123u, (uint8_t)(low_reg + 1u), 0xe456u, 0xf2u);
        fcgmk_psg_write(nes, 0xcabcu, low_reg, 0xfedcu, 0x34u);
        CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[low_reg], 0x34u);
        CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[low_reg + 1u], 0x02u);
    }
    fcgmk_psg_write(nes, 0xc000u, 0x06u, 0xe000u, 0xffu);
    fcgmk_psg_write(nes, 0xc000u, 0x07u, 0xe000u, 0xffu);
    for (uint8_t reg = 0x08u; reg <= 0x0au; ++reg)
        fcgmk_psg_write(nes, 0xc000u, reg, 0xe000u, 0xffu);
    fcgmk_psg_write(nes, 0xc000u, 0x0du, 0xe000u, 0xffu);
    CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[0x06u], 0x1fu);
    CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[0x07u], 0x3fu);
    CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[0x08u], 0x1fu);
    CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[0x09u], 0x1fu);
    CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[0x0au], 0x1fu);
    CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[0x0du], 0x0fu);

    uint8_t before_inhibit = nes->mapper.reg.fc_gmk.psg.regs[1];
    fcgmk_psg_write(nes, 0xc765u, 0x31u, 0xeabcu, 0x55u);
    CHECK_EQ_HEX(nes->mapper.reg.fc_gmk.psg.regs[1], before_inhibit);
    uint8_t before_reserved[14];
    memcpy(before_reserved, nes->mapper.reg.fc_gmk.psg.regs, sizeof before_reserved);
    fcgmk_psg_write(nes, 0xd000u, 0x0eu, 0xffffu, 0x5au);
    fcgmk_psg_write(nes, 0xd000u, 0x0fu, 0xffffu, 0xa5u);
    CHECK(memcmp(before_reserved, nes->mapper.reg.fc_gmk.psg.regs, sizeof before_reserved) == 0);

    for (unsigned i = 0u; i < sizeof prg_addr / sizeof prg_addr[0]; ++i)
        CHECK_EQ_HEX(nesturbator__bus_read(nes, prg_addr[i]), prg_before[i]);
    nesturbator_destroy((nesturbator *)nes);
}

static void fcgmk_align_clock(struct nesturbator *nes, uint64_t modulus)
{
    while (nes->cpu_cycle % modulus != 0u)
        (void)nesturbator__bus_read(nes, 0x0000u);
}

static void fcgmk_irq_write(struct nesturbator *nes, uint8_t command, uint8_t value);
static void fcgmk_irq_load_counter(struct nesturbator *nes, uint16_t value);

static void check_fcgmk_psg_tones_and_period_shortening(void)
{
    for (uint8_t channel = 0u; channel < 3u; ++channel) {
        for (uint8_t period = 0u; period <= 2u; ++period) {
            struct nesturbator *nes = make_fcgmk();
            CHECK(nes != NULL);
            if (nes == NULL)
                continue;
            uint8_t low_reg = (uint8_t)(channel * 2u);
            fcgmk_psg_write(nes, 0xc000u, low_reg, 0xe000u, period);
            fcgmk_psg_write(nes, 0xc000u, (uint8_t)(low_reg + 1u), 0xe000u, 0u);
            fcgmk_psg_write(nes, 0xc000u, 0x07u, 0xe000u, 0x38u);
            fcgmk_psg_write(nes, 0xc000u, (uint8_t)(0x08u + channel), 0xe000u, 0u);
            fcgmk_align_clock(nes, 16u);
            nes->mapper.reg.fc_gmk.psg.tone_count[channel] = 0u;
            nes->mapper.reg.fc_gmk.psg.tone_outputs &= (uint8_t) ~(1u << channel);
            uint32_t half_wave = 16u * (period < 2u ? 1u : period);
            for (uint32_t clock = 1u; clock <= 2u * half_wave; ++clock) {
                (void)nesturbator__bus_read(nes, 0x0000u);
                const uint8_t output =
                    (uint8_t)((nes->mapper.reg.fc_gmk.psg.tone_outputs >> channel) & 1u);
                if (clock < half_wave)
                    CHECK_EQ_U64(output, 0u);
                else if (clock < 2u * half_wave)
                    CHECK_EQ_U64(output, 1u);
                else
                    CHECK_EQ_U64(output, 0u);
            }
            nesturbator_destroy((nesturbator *)nes);
        }
    }

    struct nesturbator *shortened = make_fcgmk();
    CHECK(shortened != NULL);
    if (shortened != NULL) {
        fcgmk_psg_write(shortened, 0xc000u, 0u, 0xe000u, 4u);
        fcgmk_psg_write(shortened, 0xc000u, 1u, 0xe000u, 0u);
        fcgmk_align_clock(shortened, 16u);
        shortened->mapper.reg.fc_gmk.psg.tone_count[0] = 0u;
        shortened->mapper.reg.fc_gmk.psg.tone_outputs &= 0xfeu;
        for (unsigned clock = 0u; clock < 48u; ++clock)
            (void)nesturbator__bus_read(shortened, 0u);
        CHECK_EQ_U64(shortened->mapper.reg.fc_gmk.psg.tone_count[0], 3u);
        CHECK_EQ_U64(shortened->mapper.reg.fc_gmk.psg.tone_outputs & 1u, 0u);
        fcgmk_psg_write(shortened, 0xc000u, 0u, 0xe000u, 2u);
        CHECK_EQ_U64(shortened->mapper.reg.fc_gmk.psg.tone_count[0], 3u);
        for (unsigned clock = 0u; clock < 13u; ++clock)
            (void)nesturbator__bus_read(shortened, 0u);
        CHECK_EQ_U64(shortened->mapper.reg.fc_gmk.psg.tone_count[0], 3u);
        CHECK_EQ_U64(shortened->mapper.reg.fc_gmk.psg.tone_outputs & 1u, 0u);
        (void)nesturbator__bus_read(shortened, 0u);
        CHECK_EQ_U64(shortened->mapper.reg.fc_gmk.psg.tone_count[0], 0u);
        CHECK_EQ_U64(shortened->mapper.reg.fc_gmk.psg.tone_outputs & 1u, 1u);
        nesturbator_destroy((nesturbator *)shortened);
    }
}

static void check_fcgmk_psg_noise_envelope_and_reset(void)
{
    struct nesturbator *fresh = make_fcgmk();
    CHECK(fresh != NULL);
    if (fresh != NULL) {
        const struct nesturbator__psg_5b *psg = &fresh->mapper.reg.fc_gmk.psg;
        CHECK_EQ_U64(psg->noise_lfsr, 1u);
        CHECK_EQ_U64(psg->tone_outputs, 0u);
        CHECK_EQ_U64(psg->tone_count[0], 0u);
        CHECK_EQ_U64(psg->tone_count[1], 0u);
        CHECK_EQ_U64(psg->tone_count[2], 0u);
        CHECK_EQ_U64(psg->envelope_level, 0u);
        CHECK_EQ_U64(psg->envelope_hold, 1u);
        for (unsigned reg = 0u; reg < sizeof psg->regs; ++reg)
            CHECK_EQ_U64(psg->regs[reg], 0u);
        nesturbator_destroy((nesturbator *)fresh);
    }

    static const uint32_t lfsr_steps[] = {1u, 2u, 4u, 8u, 16u, 32u, 64u, 128u, 256u};
    static const struct {
        uint32_t step;
        uint32_t lfsr;
    } feedback_steps[] = {{13u, 0x02000u}, {14u, 0x04001u}, {16u, 0x10004u}, {17u, 0x00009u}};
    struct nesturbator *noise = make_fcgmk();
    CHECK(noise != NULL);
    if (noise != NULL) {
        fcgmk_psg_write(noise, 0xc000u, 0x06u, 0xe000u, 0u);
        fcgmk_psg_write(noise, 0xc000u, 0x07u, 0xe000u, 0x3fu);
        fcgmk_align_clock(noise, 32u);
        noise->mapper.reg.fc_gmk.psg.noise_count = 0u;
        noise->mapper.reg.fc_gmk.psg.noise_lfsr = 1u;
        CHECK_EQ_U64(noise->mapper.reg.fc_gmk.psg.noise_lfsr, lfsr_steps[0]);
        for (uint32_t step = 1u; step <= 17u; ++step) {
            for (unsigned clock = 0u; clock < 32u; ++clock)
                (void)nesturbator__bus_read(noise, 0u);
            if (step <= 8u)
                CHECK_EQ_U64(noise->mapper.reg.fc_gmk.psg.noise_lfsr, lfsr_steps[step]);
            for (unsigned i = 0u; i < sizeof feedback_steps / sizeof feedback_steps[0]; ++i) {
                if (feedback_steps[i].step == step)
                    CHECK_EQ_U64(noise->mapper.reg.fc_gmk.psg.noise_lfsr, feedback_steps[i].lfsr);
            }
        }
        nesturbator_destroy((nesturbator *)noise);
    }

    for (uint8_t period_value = 0u; period_value < 3u; ++period_value) {
        struct nesturbator *nes = make_fcgmk();
        CHECK(nes != NULL);
        if (nes == NULL)
            continue;
        fcgmk_psg_write(nes, 0xc000u, 0x06u, 0xe000u, period_value);
        fcgmk_psg_write(nes, 0xc000u, 0x07u, 0xe000u, 0x3fu);
        fcgmk_align_clock(nes, 32u);
        nes->mapper.reg.fc_gmk.psg.noise_count = 0u;
        nes->mapper.reg.fc_gmk.psg.noise_lfsr = 1u;
        uint32_t first_shift = 32u * (period_value < 2u ? 1u : period_value);
        for (uint32_t clock = 1u; clock <= first_shift; ++clock) {
            (void)nesturbator__bus_read(nes, 0u);
            if (clock < first_shift)
                CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.noise_lfsr, 1u);
        }
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.noise_lfsr, 2u);
        nesturbator_destroy((nesturbator *)nes);
    }

    /* The explicit event hook can visit successive divider edges without
       spending four million bus cycles on the recurrence period. */
    struct nesturbator *period = make_fcgmk();
    CHECK(period != NULL);
    if (period != NULL) {
        for (uint32_t step = 0u; step < 131071u; ++step)
            period->map.ops.cpu_clock(period, 31u + (uint64_t)step * 32u);
        CHECK_EQ_U64(period->mapper.reg.fc_gmk.psg.noise_lfsr, 1u);
        nesturbator_destroy((nesturbator *)period);
    }

    static const uint8_t final_level[16] = {0u,  0u, 0u, 0u,  0u, 0u,  0u,  0u,
                                            31u, 0u, 0u, 31u, 0u, 31u, 31u, 0u};
    static const uint8_t final_up[16] = {0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u,
                                         0u, 0u, 1u, 0u, 1u, 1u, 0u, 1u};
    static const uint8_t final_hold[16] = {1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u,
                                           0u, 1u, 0u, 1u, 0u, 1u, 0u, 1u};
    for (uint8_t shape = 0u; shape < 16u; ++shape) {
        struct nesturbator *nes = make_fcgmk();
        CHECK(nes != NULL);
        if (nes == NULL)
            continue;
        fcgmk_psg_write(nes, 0xc000u, 0x0bu, 0xe000u, 1u);
        fcgmk_psg_write(nes, 0xc000u, 0x0cu, 0xe000u, 0u);
        fcgmk_psg_write(nes, 0xc000u, 0x0du, 0xe000u, shape);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_level, (shape & 4u) != 0u ? 0u : 31u);
        for (unsigned clock = 0u; clock < 32u * 16u; ++clock)
            (void)nesturbator__bus_read(nes, 0u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_level, final_level[shape]);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_up, final_up[shape]);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_hold, final_hold[shape]);
        fcgmk_psg_write(nes, 0xc000u, 0x0du, 0xe000u, shape);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_subcycle, 0u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_count, 0u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_level, (shape & 4u) != 0u ? 0u : 31u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_up, (shape >> 2) & 1u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_hold, 0u);
        nesturbator_destroy((nesturbator *)nes);
    }

    for (uint8_t period_value = 0u; period_value < 3u; ++period_value) {
        struct nesturbator *nes = make_fcgmk();
        CHECK(nes != NULL);
        if (nes == NULL)
            continue;
        fcgmk_psg_write(nes, 0xc000u, 0x0bu, 0xe000u, period_value);
        fcgmk_psg_write(nes, 0xc000u, 0x0cu, 0xe000u, 0u);
        fcgmk_psg_write(nes, 0xc000u, 0x0du, 0xe000u, 4u);
        for (unsigned clock = 0u; clock < 16u; ++clock)
            (void)nesturbator__bus_read(nes, 0u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_level, period_value < 2u ? 1u : 0u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_count, period_value < 2u ? 0u : 1u);
        for (unsigned clock = 0u; clock < 16u; ++clock)
            (void)nesturbator__bus_read(nes, 0u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_level, period_value < 2u ? 2u : 1u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.psg.envelope_count, 0u);
        nesturbator_destroy((nesturbator *)nes);
    }

    /* Seven warm-reset bus clocks cross one selected tone, noise and envelope
       edge. The mapper bank, registers and IRQ countdown survive reset. */
    struct nesturbator *reset = make_fcgmk();
    CHECK(reset != NULL);
    if (reset != NULL) {
        fcgmk_irq_write(reset, 0x09u, 5u);
        fcgmk_irq_load_counter(reset, 100u);
        fcgmk_irq_write(reset, 0x0du, 0x80u);
        struct nesturbator__psg_5b *psg = &reset->mapper.reg.fc_gmk.psg;
        psg->regs[0] = 2u;
        psg->regs[6] = 1u;
        psg->regs[11] = 1u;
        psg->regs[13] = 4u;
        psg->tone_count[0] = 1u;
        psg->tone_outputs = 0u;
        psg->noise_count = 1u;
        psg->noise_lfsr = 1u;
        psg->envelope_subcycle = 9u;
        psg->envelope_count = 0u;
        psg->envelope_level = 0u;
        psg->envelope_up = 1u;
        psg->envelope_hold = 0u;
        reset->cpu_cycle = 25u;
        uint64_t before = reset->cpu_cycle;
        CHECK_EQ_U64(nesturbator_reset((nesturbator *)reset), NESTURBATOR_OK);
        CHECK_EQ_U64(reset->cpu_cycle - before, 7u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.prg[0], 5u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.irq_control, 0x80u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.irq_counter, 93u);
        CHECK_EQ_U64(psg->tone_outputs & 1u, 1u);
        CHECK_EQ_U64(psg->tone_count[0], 0u);
        CHECK_EQ_U64(psg->noise_count, 0u);
        CHECK_EQ_U64(psg->noise_lfsr, 2u);
        CHECK_EQ_U64(psg->envelope_subcycle, 0u);
        CHECK_EQ_U64(psg->envelope_level, 1u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.psg.regs[0], 2u);
        nesturbator_destroy((nesturbator *)reset);
    }
}

static void check_fcgmk_prg_chr_and_nametable_maps(void)
{
    struct nesturbator *nes = make_fcgmk();
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    CHECK_EQ_U64(nes->mapper.reg.fc_gmk.command, 0u);
    CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, 0u);
    CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_control, 0u);
    CHECK_EQ_U64(nes->mapper.irq, 0u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0x8000u), 0x00u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xa000u), 0x00u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xc000u), 0x00u);
    CHECK_EQ_HEX(nesturbator__map_cpu_read(nes, 0xe000u), 0xf8u);
    static const uint8_t vertical[4] = {0u, 1u, 0u, 1u};
    CHECK(memcmp(nes->map.nt, vertical, sizeof vertical) == 0);

    /* F-TRACE-01 and F-PRG-01: seed command 9/A/B with 5/6/7. */
    nesturbator__bus_write(nes, 0x8abcu, 0xf9u);
    nesturbator__bus_write(nes, 0xa765u, 0xe5u);
    nesturbator__bus_write(nes, 0x9fffu, 0xfau);
    nesturbator__bus_write(nes, 0xbfffu, 0xe6u);
    nesturbator__bus_write(nes, 0x8000u, 0xfbu);
    nesturbator__bus_write(nes, 0xa000u, 0xe7u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x8000u), 0x28u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x9fffu), 0x2fu);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0xa000u), 0x30u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0xbfffu), 0x37u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0xc000u), 0x38u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0xdfffu), 0x3fu);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0xe000u), 0xf8u);
    CHECK_EQ_HEX(nesturbator__bus_read(nes, 0xffffu), 0xffu);

    /* F-CHR-01: every 1 KiB selector has a distinct marker and ROM writes are
       discarded. High selector bits are masked to the 128 physical banks. */
    for (uint8_t bank = 0u; bank < 8u; ++bank) {
        nesturbator__bus_write(nes, (bank & 1u) != 0u ? 0x8000u : 0x9fffu, bank);
        nesturbator__bus_write(nes, (bank & 1u) != 0u ? 0xa000u : 0xbfffu, (uint8_t)(0x85u + bank));
    }
    for (uint16_t bank = 0u; bank < 8u; ++bank) {
        CHECK_EQ_HEX(nesturbator__ppu_read(nes, (uint16_t)(bank * 1024u)),
                     (uint8_t)(((5u + bank) << 1) & 0xffu));
        CHECK_EQ_HEX(nesturbator__ppu_read(nes, (uint16_t)(bank * 1024u + 1023u)),
                     (uint8_t)((((5u + bank) << 1) | 1u) & 0xffu));
    }
    nesturbator__ppu_write(nes, 0x0000u, 0xccu);
    nesturbator__ppu_write(nes, 0x1fffu, 0xddu);
    CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x0000u), 0x0au);
    CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x1fffu), 0x19u);

    /* F-RAM-01: bit 7 does not affect ROM or supply absent RAM. */
    nesturbator__bus_write(nes, 0x8000u, 0x08u);
    static const uint8_t ram_enable[] = {0u, 0x80u};
    for (unsigned i = 0u; i < sizeof ram_enable; ++i) {
        nesturbator__bus_write(nes, 0xa000u, (uint8_t)(0x05u | ram_enable[i]));
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0x28u);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x7fffu), 0x2fu);
        nesturbator__bus_write(nes, 0x6000u, 0x77u);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0x28u);

        nesturbator__bus_write(nes, 0xa000u, (uint8_t)(0x45u | ram_enable[i]));
        nes->bus.open_bus = 0xa5u;
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0xa5u);
        nes->bus.open_bus = 0x5au;
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x7fffu), 0x5au);
        nesturbator__bus_write(nes, 0x6000u, 0x77u);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0xe000u), 0xf8u);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0xf8u);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x7fffu), 0xf8u);
    }

    /* F-NT-01. Reset each physical CIRAM page before each alias pattern. */
    static const uint8_t controls[4] = {0xfcu, 0xfdu, 0xfeu, 0xffu};
    static const uint8_t pages[4][4] = {
        {0u, 1u, 0u, 1u}, {0u, 0u, 1u, 1u}, {0u, 0u, 0u, 0u}, {1u, 1u, 1u, 1u}};
    static const uint8_t expected[4][4] = {{0x11u, 0x22u, 0x11u, 0x22u},
                                           {0x22u, 0x22u, 0x5au, 0x5au},
                                           {0x22u, 0x22u, 0x22u, 0x22u},
                                           {0x22u, 0x22u, 0x22u, 0x22u}};
    for (unsigned mode = 0u; mode < 4u; ++mode) {
        nes->ppu.nametable[0] = 0xa5u;
        nes->ppu.nametable[0x400u] = 0x5au;
        nesturbator__bus_write(nes, 0x8000u, 0x0cu);
        nesturbator__bus_write(nes, 0xa000u, controls[mode]);
        for (unsigned table = 0u; table < 4u; ++table) {
            CHECK_EQ_HEX(nesturbator__ppu_read(nes, (uint16_t)(0x2000u + table * 0x400u)),
                         pages[mode][table] == 0u ? 0xa5u : 0x5au);
        }
        nesturbator__ppu_write(nes, 0x2000u, 0x11u);
        nesturbator__ppu_write(nes, 0x2400u, 0x22u);
        CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x2000u), expected[mode][0]);
        CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x2400u), expected[mode][1]);
        CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x2800u), expected[mode][2]);
        CHECK_EQ_HEX(nesturbator__ppu_read(nes, 0x2c00u), expected[mode][3]);
    }
    nesturbator_destroy((nesturbator *)nes);
}

static void fcgmk_irq_write(struct nesturbator *nes, uint8_t command, uint8_t value)
{
    nesturbator__bus_write(nes, 0x8000u, command);
    nesturbator__bus_write(nes, 0xa000u, value);
}

static void fcgmk_irq_load_counter(struct nesturbator *nes, uint16_t value)
{
    fcgmk_irq_write(nes, 0x0eu, (uint8_t)value);
    fcgmk_irq_write(nes, 0x0fu, (uint8_t)(value >> 8));
}

static void check_fcgmk_irq_n_plus_one_and_enable_bits(void)
{
    static const uint16_t starts[] = {0x0000u, 0x0001u, 0x0002u, 0x0100u};
    for (unsigned sample = 0u; sample < sizeof starts / sizeof starts[0]; ++sample) {
        struct nesturbator *nes = make_fcgmk();
        CHECK(nes != NULL);
        if (nes == NULL)
            continue;
        const uint16_t start = starts[sample];
        fcgmk_irq_load_counter(nes, start);
        fcgmk_irq_write(nes, 0x0du, 0x81u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, start);
        CHECK_EQ_U64(nes->mapper.irq, 0u);
        for (uint32_t tick = 1u; tick <= (uint32_t)start + 1u; ++tick) {
            (void)nesturbator__bus_read(nes, 0x0000u);
            if (tick <= start) {
                CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, start - tick);
                CHECK_EQ_U64(nes->mapper.irq, 0u);
                CHECK_EQ_U64(nes->cpu.irq_captured, 0u);
            } else {
                CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, UINT16_MAX);
                CHECK_EQ_U64(nes->mapper.irq, 1u);
                CHECK_EQ_U64(nes->cpu.irq_line, 1u);
                CHECK_EQ_U64(nes->cpu.irq_captured, 1u);
            }
        }
        nesturbator_destroy((nesturbator *)nes);
    }

    static const struct {
        uint8_t control;
        uint16_t counter;
        uint8_t irq;
    } modes[] = {{0x00u, 0x0000u, 0u},
                 {0x01u, 0x0000u, 0u},
                 {0x80u, UINT16_MAX, 0u},
                 {0x81u, UINT16_MAX, 1u}};
    for (unsigned mode = 0u; mode < sizeof modes / sizeof modes[0]; ++mode) {
        struct nesturbator *nes = make_fcgmk();
        CHECK(nes != NULL);
        if (nes == NULL)
            continue;
        fcgmk_irq_load_counter(nes, 0u);
        fcgmk_irq_write(nes, 0x0du, modes[mode].control);
        (void)nesturbator__bus_read(nes, 0x0000u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, modes[mode].counter);
        CHECK_EQ_U64(nes->mapper.irq, modes[mode].irq);
        CHECK_EQ_U64(nes->cpu.irq_line, modes[mode].irq);
        nesturbator_destroy((nesturbator *)nes);
    }
}

static void check_fcgmk_irq_acknowledgement_order(void)
{
    static const uint8_t controls[] = {0x00u, 0x01u, 0x80u, 0x81u};
    for (unsigned i = 0u; i < sizeof controls / sizeof controls[0]; ++i) {
        struct nesturbator *nes = make_fcgmk();
        CHECK(nes != NULL);
        if (nes == NULL)
            continue;
        fcgmk_irq_load_counter(nes, 0u);
        fcgmk_irq_write(nes, 0x0du, 0x81u);
        (void)nesturbator__bus_read(nes, 0x0000u);
        CHECK_EQ_U64(nes->mapper.irq, 1u);
        fcgmk_irq_write(nes, 0x0eu, 0x34u);
        fcgmk_irq_write(nes, 0x0fu, 0x12u);
        fcgmk_irq_write(nes, 0x0cu, 0x02u);
        CHECK_EQ_U64(nes->mapper.irq, 1u);
        CHECK_EQ_U64(nes->cpu.irq_line, 1u);
        fcgmk_irq_write(nes, 0x0du, controls[i]);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_control, controls[i]);
        CHECK_EQ_U64(nes->mapper.irq, 0u);
        CHECK_EQ_U64(nes->cpu.irq_line, 0u);
        CHECK_EQ_U64(nes->cpu.irq_captured, 0u);
        nesturbator_destroy((nesturbator *)nes);
    }

    /* The counter wraps during the data write's own close. Its following D
       write effect acknowledges before the close-edge sample. */
    struct nesturbator *same_close = make_fcgmk();
    CHECK(same_close != NULL);
    if (same_close != NULL) {
        fcgmk_irq_load_counter(same_close, 1u);
        fcgmk_irq_write(same_close, 0x0du, 0x81u);
        nesturbator__bus_write(same_close, 0x8000u, 0x0du);
        CHECK_EQ_U64(same_close->mapper.reg.fc_gmk.irq_counter, 0u);
        nesturbator__bus_write(same_close, 0xa000u, 0x81u);
        CHECK_EQ_U64(same_close->mapper.reg.fc_gmk.irq_counter, UINT16_MAX);
        CHECK_EQ_U64(same_close->mapper.irq, 0u);
        CHECK_EQ_U64(same_close->cpu.irq_line, 0u);
        CHECK_EQ_U64(same_close->cpu.irq_captured, 0u);
        nesturbator_destroy((nesturbator *)same_close);
    }

    /* Mapper acknowledge cannot clear a separately asserted APU source. */
    struct nesturbator *apu = make_fcgmk();
    CHECK(apu != NULL);
    if (apu != NULL) {
        fcgmk_irq_load_counter(apu, 0u);
        fcgmk_irq_write(apu, 0x0du, 0x81u);
        (void)nesturbator__bus_read(apu, 0x0000u);
        apu->apu.frame_irq = 1u;
        nesturbator__irq_update(apu);
        CHECK_EQ_U64(apu->cpu.irq_line, 1u);
        fcgmk_irq_write(apu, 0x0du, 0x00u);
        CHECK_EQ_U64(apu->mapper.irq, 0u);
        CHECK_EQ_U64(apu->apu.frame_irq, 1u);
        CHECK_EQ_U64(apu->cpu.irq_line, 1u);
        CHECK_EQ_U64(apu->cpu.irq_captured, 1u);
        nesturbator_destroy((nesturbator *)apu);
    }
}

static void fcgmk_irq_install_cpu_program(struct nesturbator *nes, uint8_t cli)
{
    for (unsigned offset = 0u; offset < 16u; ++offset)
        nes->cart.prg[offset] = 0xeau;
    if (cli != 0u)
        nes->cart.prg[1] = 0x58u;
    nes->cart.prg[31u * 8192u + 0x1ffeu] = 0x34u;
    nes->cart.prg[31u * 8192u + 0x1fffu] = 0x12u;
    nes->cpu.pc = 0x8000u;
}

static void check_fcgmk_irq_dma_and_reset_clocks(void)
{
    struct nesturbator *dma = make_fcgmk();
    CHECK(dma != NULL);
    if (dma != NULL) {
        fcgmk_irq_install_cpu_program(dma, 0u);
        dma->cpu.p = 0x20u;
        fcgmk_irq_load_counter(dma, 200u);
        fcgmk_irq_write(dma, 0x0du, 0x81u);
        nesturbator__bus_write(dma, 0x4014u, 0x00u);
        uint16_t before_counter = dma->mapper.reg.fc_gmk.irq_counter;
        uint64_t before_cycle = dma->cpu_cycle;
        nesturbator__cpu_step(dma);
        uint64_t dma_and_resumed_cycles = dma->cpu_cycle - before_cycle;
        CHECK(dma_and_resumed_cycles == 515u || dma_and_resumed_cycles == 516u);
        CHECK_EQ_U64(dma->mapper.reg.fc_gmk.irq_counter,
                     (uint16_t)(before_counter - dma_and_resumed_cycles));
        CHECK_EQ_U64(dma->mapper.irq, 1u);
        CHECK_EQ_U64(dma->cpu.irq_line, 1u);
        CHECK_EQ_U64(dma->cpu.irq_captured, 1u);
        CHECK_EQ_U64(dma->cpu.poll_latch, 1u);
        CHECK_EQ_U64(dma->cpu.irq_accepted, 1u);
        CHECK_EQ_HEX(dma->cpu.pc, 0x8001u);
        uint64_t entry_start = dma->cpu_cycle;
        nesturbator__cpu_step(dma);
        CHECK_EQ_U64(dma->cpu_cycle - entry_start, 7u);
        CHECK_EQ_HEX(dma->cpu.pc, 0x1234u);
        nesturbator_destroy((nesturbator *)dma);
    }

    struct nesturbator *reset = make_fcgmk();
    CHECK(reset != NULL);
    if (reset != NULL) {
        /* Run JAM from selected bank 5 to prove mapper state survives reset. */
        reset->cart.prg[5u * 8192u] = 0x02u;
        fcgmk_irq_write(reset, 0x09u, 0x05u);
        CHECK_EQ_HEX(nesturbator__bus_read(reset, 0x8000u), 0x02u);
        fcgmk_irq_load_counter(reset, 200u);
        fcgmk_irq_write(reset, 0x0du, 0x80u);
        reset->cpu.pc = 0x8000u;
        reset->cpu.p = 0x20u;
        uint64_t jam_start = reset->cpu_cycle;
        nesturbator__cpu_step(reset);
        CHECK_EQ_U64(reset->cpu.jammed, 1u);
        CHECK_EQ_U64(reset->cpu_cycle - jam_start, 11u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.irq_counter, 189u);
        uint16_t before_jam_clock = reset->mapper.reg.fc_gmk.irq_counter;
        nesturbator__cpu_step(reset);
        CHECK_EQ_U64(reset->cpu_cycle - jam_start, 12u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.irq_counter, (uint16_t)(before_jam_clock - 1u));

        /* Re-arm at zero while jammed, then run the real seven-cycle reset. */
        fcgmk_irq_write(reset, 0x0du, 0x00u);
        fcgmk_irq_load_counter(reset, 0u);
        fcgmk_irq_write(reset, 0x0du, 0x81u);
        nesturbator__cpu_step(reset);
        CHECK_EQ_U64(reset->cpu.jammed, 1u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.irq_counter, UINT16_MAX);
        CHECK_EQ_U64(reset->mapper.irq, 1u);
        uint64_t reset_start = reset->cpu_cycle;
        CHECK_EQ_U64(nesturbator_reset(reset), NESTURBATOR_OK);
        CHECK_EQ_U64(reset->cpu_cycle - reset_start, 7u);
        CHECK_EQ_HEX(reset->cpu.pc, 0x8000u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.prg[0], 5u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.command, 0x0du);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.irq_control, 0x81u);
        CHECK_EQ_U64(reset->mapper.reg.fc_gmk.irq_counter, 0xfff8u);
        CHECK_EQ_U64(reset->mapper.irq, 1u);
        CHECK_EQ_U64(reset->cpu.irq_line, 1u);
        CHECK_EQ_U64(reset->cpu.poll_latch, 0u);
        CHECK_EQ_HEX(nesturbator__bus_read(reset, 0x8000u), 0x02u);
        nesturbator_destroy((nesturbator *)reset);
    }
}

/* Through the public API a JAM is clocked for its own cycles and no more: later frame calls
   return at once, so the IRQ counter and the PSG stay still until reset. */
static void check_fcgmk_jam_public_frame(void)
{
    static uint16_t video[256u * 240u];
    static int16_t audio[1024u];
    nesturbator_frame io;
    uint8_t before[sizeof(((struct nesturbator *)0)->mapper.reg.fc_gmk)];
    struct nesturbator *nes = make_fcgmk();

    CHECK(nes != NULL);
    if (nes == NULL)
        return;
    nes->cart.prg[0] = 0x02u; /* JAM at $8000, where the reset vector points */
    nes->cpu.pc = 0x8000u;
    fcgmk_irq_load_counter(nes, 30000u);
    fcgmk_irq_write(nes, 0x0du, 0x80u);
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = video;
    io.video_pitch = 256u;
    io.audio = audio;
    io.audio_capacity = 1024u;
    CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_STOP_JAM);

    uint64_t cycle = nes->cpu_cycle;
    memcpy(before, &nes->mapper.reg.fc_gmk, sizeof before);
    CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_STOP_JAM);
    CHECK_EQ_U64(nes->cpu_cycle, cycle);
    CHECK(memcmp(before, &nes->mapper.reg.fc_gmk, sizeof before) == 0);

    uint16_t counter = nes->mapper.reg.fc_gmk.irq_counter;
    CHECK_EQ_U64(nesturbator_reset(nes), NESTURBATOR_OK);
    CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, (uint16_t)(counter - 7u));
    CHECK(memcmp(before, &nes->mapper.reg.fc_gmk, sizeof before) != 0);
    nesturbator_destroy((nesturbator *)nes);
}

static void check_fcgmk_irq_capture_poll_and_vector(void)
{
    struct nesturbator *nes = make_fcgmk();
    CHECK(nes != NULL);
    if (nes != NULL) {
        fcgmk_irq_install_cpu_program(nes, 0u);
        nes->cpu.p = 0x20u;
        fcgmk_irq_load_counter(nes, 2u);
        fcgmk_irq_write(nes, 0x0du, 0x81u);
        nesturbator__cpu_step(nes);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, 0u);
        CHECK_EQ_U64(nes->mapper.irq, 0u);
        CHECK_EQ_U64(nes->cpu.irq_accepted, 0u);
        nesturbator__cpu_step(nes);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, 0xfffeu);
        CHECK_EQ_U64(nes->mapper.irq, 1u);
        CHECK_EQ_U64(nes->cpu.irq_line, 1u);
        CHECK_EQ_U64(nes->cpu.irq_captured, 1u);
        CHECK_EQ_U64(nes->cpu.poll_latch, 1u);
        CHECK_EQ_U64(nes->cpu.irq_accepted, 1u);
        CHECK_EQ_HEX(nes->cpu.pc, 0x8002u);
        uint16_t before_entry_counter = nes->mapper.reg.fc_gmk.irq_counter;
        uint64_t before_entry_cycle = nes->cpu_cycle;
        nesturbator__cpu_step(nes);
        CHECK_EQ_U64(nes->cpu_cycle - before_entry_cycle, 7u);
        CHECK_EQ_HEX(nes->cpu.pc, 0x1234u);
        CHECK_EQ_U64(nes->cpu.irq_accepted, 0u);
        CHECK_EQ_U64(nes->mapper.irq, 1u);
        CHECK_EQ_U64(nes->mapper.reg.fc_gmk.irq_counter, (uint16_t)(before_entry_counter - 7u));
        nesturbator_destroy((nesturbator *)nes);
    }

    /* I masks acceptance while the board keeps its level pending. CLI polls
       with the old I value; the following instruction accepts the request. */
    struct nesturbator *masked = make_fcgmk();
    CHECK(masked != NULL);
    if (masked != NULL) {
        fcgmk_irq_install_cpu_program(masked, 1u);
        masked->cpu.p = 0x24u;
        fcgmk_irq_load_counter(masked, 0u);
        fcgmk_irq_write(masked, 0x0du, 0x81u);
        nesturbator__cpu_step(masked);
        CHECK_EQ_U64(masked->mapper.irq, 1u);
        CHECK_EQ_U64(masked->cpu.irq_line, 1u);
        CHECK_EQ_U64(masked->cpu.irq_captured, 1u);
        CHECK_EQ_U64(masked->cpu.irq_accepted, 0u);
        nesturbator__cpu_step(masked); /* CLI */
        CHECK_EQ_U64(masked->cpu.p & 0x04u, 0u);
        CHECK_EQ_U64(masked->cpu.irq_accepted, 0u);
        nesturbator__cpu_step(masked); /* NOP polls with I clear. */
        CHECK_EQ_U64(masked->cpu.irq_accepted, 1u);
        nesturbator__cpu_step(masked);
        CHECK_EQ_HEX(masked->cpu.pc, 0x1234u);
        CHECK_EQ_U64(masked->mapper.irq, 1u);
        nesturbator_destroy((nesturbator *)masked);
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
    check_fcgmk_prg_chr_and_nametable_maps();
    check_fcgmk_psg_ports_and_masks();
    check_fcgmk_psg_tones_and_period_shortening();
    check_fcgmk_psg_noise_envelope_and_reset();
    check_fcgmk_irq_n_plus_one_and_enable_bits();
    check_fcgmk_irq_acknowledgement_order();
    check_fcgmk_irq_dma_and_reset_clocks();
    check_fcgmk_jam_public_frame();
    check_fcgmk_irq_capture_poll_and_vector();
    CHECK_DONE();
}
