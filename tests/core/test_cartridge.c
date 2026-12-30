/* Per-board image validation through the public API (D-01, D-09, D-10, D-13). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "nesturbator.h"
#include "../check.h"
#include "../ines.h"

typedef struct counts {
    unsigned allocs, frees;
    int fail_alloc;
} counts;
static void *count_alloc(void *user, size_t size)
{
    counts *c = (counts *)user;
    c->allocs++;
    if (c->fail_alloc) {
        c->fail_alloc = 0;
        return NULL;
    }
    return malloc(size);
}
static void count_free(void *user, void *ptr, size_t size)
{
    (void)size;
    ((counts *)user)->frees++;
    free(ptr);
}
static void make_image(uint8_t *p, size_t size, int nes2, int chr_ram)
{
    memset(p, 0, size);
    memcpy(p, "NES\032", 4);
    p[4] = 1u;
    p[5] = (uint8_t)(chr_ram ? 0u : 1u);
    if (nes2) {
        p[7] = 8u;
        if (chr_ram)
            p[11] = 7u;
    }
    p[16u + 0x3ffcu] = 0u;
    p[16u + 0x3ffdu] = 0x80u;
}
static void make_trainer_image(uint8_t *p, size_t prg_size, int nes2)
{
    const size_t prg_offset = 16u + 512u;
    const size_t size = prg_offset + prg_size + 8192u;
    memset(p, 0, size);
    memcpy(p, "NES\032", 4u);
    p[4] = (uint8_t)(prg_size / 16384u);
    p[5] = 1u;
    p[6] = 4u;
    if (nes2)
        p[7] = 8u;
    for (size_t i = 0u; i < 512u; ++i)
        p[16u + i] = (uint8_t)(i * 73u + 0x2du);
    p[prg_offset + 0x1234u] = 0x5au;
    p[prg_offset + 0x3ffcu] = 0x34u;
    p[prg_offset + 0x3ffdu] = 0x81u;
    if (prg_size == 32768u) {
        p[prg_offset + 0x0123u] = 0x39u;
        p[prg_offset + 0x4123u] = 0x6cu;
        p[prg_offset + 0x7ffcu] = 0x78u;
        p[prg_offset + 0x7ffdu] = 0x82u;
    }
}
static void test_formats_and_lifetime(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    counts c = {0, 0, 0};
    uint8_t *rom = malloc(16u + 16384u + 8192u);
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    cfg.allocator.alloc = count_alloc;
    cfg.allocator.free = count_free;
    cfg.allocator.user = &c;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    unsigned base = c.allocs;
    make_image(rom, 16u + 16384u + 8192u, 0, 0);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, 16u + 16384u + 8192u), NESTURBATOR_OK);
    CHECK_EQ_U64(c.allocs, base + 1u);
    uint8_t bad[16] = {0};
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, bad, sizeof bad), NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, base + 1u);
    make_image(rom, 16u + 16384u + 8192u, 1, 0);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, 16u + 16384u + 8192u), NESTURBATOR_OK);
    make_image(rom, 16u + 16384u, 1, 1);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, 16u + 16384u), NESTURBATOR_OK);
    uint8_t *large = malloc(16u + 32768u + 8192u + 512u);
    make_image(large, 16u + 32768u + 8192u + 512u, 1, 0);
    large[4] = 2u;
    large[6] = 4u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, large, 16u + 32768u + 8192u + 512u),
                 NESTURBATOR_OK);
    nesturbator_unload_cartridge(inst);
    CHECK_EQ_U64(c.allocs, c.frees + 1u);
    nesturbator_destroy(inst);
    CHECK_EQ_U64(c.allocs, c.frees);
    free(rom);
    free(large);
}
static void test_reject_before_allocation(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    counts c = {0, 0, 0};
    uint8_t *rom = malloc(16u + 512u + 16384u + 8192u + 1u);
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    cfg.allocator.alloc = count_alloc;
    cfg.allocator.free = count_free;
    cfg.allocator.user = &c;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    const size_t trainer_size = 16u + 512u + 16384u + 8192u;
    make_trainer_image(rom, 16384u, 0);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, trainer_size), NESTURBATOR_OK);
    unsigned base = c.allocs;
    size_t full = 16u + 16384u + 8192u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, 0u), NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, base);
    CHECK_EQ_HEX(nesturbator__bus_read((struct nesturbator *)inst, 0x7000u), 0x2du);
    make_trainer_image(rom, 16384u, 0);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, trainer_size - 1u),
                 NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, base);
    CHECK_EQ_HEX(nesturbator__bus_read((struct nesturbator *)inst, 0x7000u), 0x2du);
    make_image(rom, full + 1u, 1, 0);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, full + 1u), NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, base);
    CHECK_EQ_HEX(nesturbator__bus_read((struct nesturbator *)inst, 0x7000u), 0x2du);
    make_image(rom, full, 1, 0);
    rom[9] = 0x0fu;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, full), NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, base);
    CHECK_EQ_HEX(nesturbator__bus_read((struct nesturbator *)inst, 0x7000u), 0x2du);
    make_image(rom, full, 1, 0);
    rom[7] |= 0x10u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, full), NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, base);
    CHECK_EQ_HEX(nesturbator__bus_read((struct nesturbator *)inst, 0x7000u), 0x2du);
    make_trainer_image(rom, 16384u, 0);
    c.fail_alloc = 1;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, trainer_size), NESTURBATOR_ERR_NO_MEMORY);
    CHECK_EQ_U64(c.allocs, base + 1u);
    CHECK_EQ_HEX(nesturbator__bus_read((struct nesturbator *)inst, 0x7000u), 0x2du);
    nesturbator_destroy(inst);
    free(rom);
}
static void test_trainerless_ram_stays_unmapped(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    uint8_t rom[16u + 16384u + 8192u];
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    make_image(rom, sizeof rom, 0, 0);
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, sizeof rom), NESTURBATOR_OK);
    if (inst != NULL) {
        struct nesturbator *nes = (struct nesturbator *)inst;
        nes->bus.open_bus = 0xa6u;
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0xa6u);
        nesturbator__bus_write(nes, 0x6000u, 0x5cu);
        CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x6000u), 0x5cu);
        nesturbator_destroy(inst);
    }
}
static void test_32k_reset_vector_comes_from_upper_prg_bank(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    uint8_t *rom = calloc(1u, 16u + 32768u + 8192u);
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK(rom != NULL);
    if (rom == NULL)
        return;
    memcpy(rom, "NES\032", 4u);
    rom[4] = 2u;
    rom[5] = 1u;
    rom[16u + 32768u - 4u] = 0x23u;
    rom[16u + 32768u - 3u] = 0x81u;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, rom, 16u + 32768u + 8192u), NESTURBATOR_OK);
    if (inst != NULL) {
        CHECK_EQ_HEX(((struct nesturbator *)inst)->cpu.pc, 0x8123u);
        nesturbator_destroy(inst);
    }
    free(rom);
}
static void test_trainer_is_visible_through_cpu_bus(void)
{
    for (int nes2 = 0; nes2 <= 1; ++nes2) {
        const size_t prg_size = nes2 ? 32768u : 16384u;
        const size_t size = 16u + 512u + prg_size + 8192u;
        uint8_t *rom = malloc(size);
        nesturbator_config cfg;
        nesturbator *first = NULL, *second = NULL;
        CHECK(rom != NULL);
        if (rom == NULL)
            continue;
        make_trainer_image(rom, prg_size, nes2);
        memset(&cfg, 0, sizeof cfg);
        cfg.size = (uint32_t)sizeof cfg;
        cfg.abi = NESTURBATOR_ABI_VERSION;
        CHECK_EQ_U64(nesturbator_create(&cfg, &first), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_create(&cfg, &second), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_cartridge(first, rom, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_cartridge(second, rom, size), NESTURBATOR_OK);
        if (first != NULL && second != NULL) {
            struct nesturbator *a = (struct nesturbator *)first;
            struct nesturbator *b = (struct nesturbator *)second;
            for (size_t i = 0u; i < 512u; ++i)
                CHECK_EQ_HEX(nesturbator__bus_read(a, (uint16_t)(0x7000u + i)), rom[16u + i]);
            CHECK_EQ_HEX(a->cpu.pc, nes2 ? 0x8278u : 0x8134u);
            CHECK_EQ_HEX(nesturbator__bus_read(a, 0x9234u), 0x5au);
            if (nes2)
                CHECK_EQ_HEX(nesturbator__bus_read(a, 0x8123u), 0x39u);
            if (!nes2)
                CHECK_EQ_HEX(nesturbator__bus_read(a, 0xd234u), 0x5au);
            else
                CHECK_EQ_HEX(nesturbator__bus_read(a, 0xc123u), 0x6cu);
            const uint16_t boundaries[] = {0x6000u, 0x6fffu, 0x7200u, 0x7fffu};
            for (size_t i = 0u; i < sizeof boundaries / sizeof boundaries[0]; ++i)
                CHECK_EQ_HEX(nesturbator__bus_read(a, boundaries[i]), 0u);
            nesturbator__bus_write(a, 0x6000u, 0x11u);
            nesturbator__bus_write(a, 0x6fffu, 0x22u);
            nesturbator__bus_write(a, 0x7200u, 0x33u);
            nesturbator__bus_write(a, 0x7fffu, 0x44u);
            for (size_t i = 0u; i < sizeof boundaries / sizeof boundaries[0]; ++i)
                CHECK_EQ_HEX(nesturbator__bus_read(a, boundaries[i]), (i + 1u) * 0x11u);
            nesturbator__bus_write(b, 0x6000u, 0x99u);
            CHECK_EQ_HEX(nesturbator__bus_read(b, 0x6000u), 0x99u);
            CHECK_EQ_HEX(nesturbator__bus_read(a, 0x6000u), 0x11u);
            CHECK_EQ_U64(nesturbator_load_cartridge(first, rom, size), NESTURBATOR_OK);
            CHECK_EQ_HEX(nesturbator__bus_read(a, 0x6000u), 0u);
            CHECK_EQ_HEX(nesturbator__bus_read(a, 0x7000u), rom[16u]);
            nesturbator_unload_cartridge(first);
            CHECK_EQ_U64(nesturbator_load_cartridge(first, rom, size), NESTURBATOR_OK);
            CHECK_EQ_HEX(nesturbator__bus_read(a, 0x71ffu), rom[16u + 511u]);
        }
        if (first != NULL)
            nesturbator_destroy(first);
        if (second != NULL)
            nesturbator_destroy(second);
        free(rom);
    }
}
/* D-10: an image whose mapper has no board is refused before any allocation
   and leaves the loaded cartridge, the CPU and the allocator count alone. */
static void test_unboarded_id_leaves_instance(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    counts c = {0, 0, 0};
    uint8_t good[16u + 16384u + 8192u];
    uint8_t other[16u + 16384u + 8192u];
    struct ines_spec spec;
    struct nesturbator *nes;
    const uint8_t *bytes;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    cfg.allocator.alloc = count_alloc;
    cfg.allocator.free = count_free;
    cfg.allocator.user = &c;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    nes = (struct nesturbator *)inst;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.reset_vector = 0x8123u;
    CHECK_EQ_U64(ines_build(good, sizeof good, &spec), sizeof good);
    spec.mapper = 1u;
    CHECK_EQ_U64(ines_build(other, sizeof other, &spec), sizeof other);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, good, sizeof good), NESTURBATOR_OK);
    bytes = nes->cart.bytes;
    {
        unsigned allocs = c.allocs;
        uint16_t pc = nes->cpu.pc;
        CHECK_EQ_HEX(pc, 0x8123u);
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, other, sizeof other),
                     NESTURBATOR_ERR_CARTRIDGE);
        CHECK(nes->cart.bytes == bytes);
        CHECK_EQ_HEX(nes->cpu.pc, pc);
        CHECK_EQ_U64(c.allocs, allocs);
    }
    nesturbator_destroy(inst);
}
/* A NES 2.0 mapper 0 image with 8 KiB declared CHR-RAM loads. */
static void test_nes2_chr_ram_nrom_loads(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    uint8_t img[16u + 16384u];
    struct ines_spec spec;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.nes2 = 1u;
    CHECK_EQ_U64(ines_build(img, sizeof img, &spec), sizeof img);
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, img, sizeof img), NESTURBATOR_OK);
    CHECK_EQ_U64(((struct nesturbator *)inst)->cart.chr_size, 8192u);
    nesturbator_destroy(inst);
}

/* D-13: one row per accepted or refused image shape. Each row loads on a fresh instance and a
   mismatch prints the row's label. */
struct board_row {
    const char *label;
    uint16_t mapper;
    uint8_t nes2, submapper;
    uint16_t prg_banks;     /* 16 KiB units; above 255 the NES 2.0 MSB nibble is used */
    uint8_t chr_8k;         /* 0 is CHR-RAM */
    uint8_t or_idx, or_val; /* header byte patch, OR-ed in; or_idx 0 means none */
    int size_delta;         /* +1 trailing byte, -1 missing byte */
    int diskdude;
    nesturbator_status want;
};
#define OK_ NESTURBATOR_OK
#define BAD_ NESTURBATOR_ERR_CARTRIDGE
static const struct board_row board_rows[] = {
    /* accept */
    {"uxrom-8-sub0", 2, 1, 0, 8, 0, 0, 0, 0, 0, OK_},
    {"uxrom-8-sub1", 2, 1, 1, 8, 0, 0, 0, 0, 0, OK_},
    {"uxrom-8-sub2", 2, 1, 2, 8, 0, 0, 0, 0, 0, OK_},
    {"uxrom-16-sub0", 2, 1, 0, 16, 0, 0, 0, 0, 0, OK_},
    {"uxrom-16-sub1", 2, 1, 1, 16, 0, 0, 0, 0, 0, OK_},
    {"uxrom-16-sub2", 2, 1, 2, 16, 0, 0, 0, 0, 0, OK_},
    {"uxrom-8-ines1", 2, 0, 0, 8, 0, 0, 0, 0, 0, OK_},
    {"uxrom-16-ines1", 2, 0, 0, 16, 0, 0, 0, 0, 0, OK_},
    {"uxrom-4mib", 2, 1, 0, 256, 0, 0, 0, 0, 0, OK_},
    {"cnrom-chr-1", 3, 0, 0, 1, 1, 0, 0, 0, 0, OK_},
    {"cnrom-chr-2", 3, 0, 0, 1, 2, 0, 0, 0, 0, OK_},
    {"cnrom-chr-4", 3, 0, 0, 2, 4, 0, 0, 0, 0, OK_},
    {"cnrom-sub2", 3, 1, 2, 1, 1, 0, 0, 0, 0, OK_},
    {"axrom-1", 7, 0, 0, 2, 0, 0, 0, 0, 0, OK_},
    {"axrom-2", 7, 0, 0, 4, 0, 0, 0, 0, 0, OK_},
    {"axrom-4", 7, 0, 0, 8, 0, 0, 0, 0, 0, OK_},
    {"axrom-8", 7, 0, 0, 16, 0, 0, 0, 0, 0, OK_},
    {"axrom-vertical", 7, 0, 0, 4, 0, 6, 1, 0, 0, OK_},
    {"axrom-sub2", 7, 1, 2, 2, 0, 0, 0, 0, 0, OK_},
    {"mapper-4-ines1-16k", 4, 0, 0, 1, 1, 0, 0, 0, 0, OK_},
    {"mmc2-nes2-128k", 9, 1, 0, 8, 16, 0, 0, 0, 0, OK_},
    {"mmc2-ines1-128k", 9, 0, 0, 8, 16, 0, 0, 0, 0, OK_},
    {"mmc5-16k-8kchr", 5, 0, 0, 1, 1, 0, 0, 0, 0, OK_},
    {"mmc5-nes2-256k", 5, 1, 0, 16, 16, 0, 0, 0, 0, OK_},
    {"colordreams-32k-8k", 11, 0, 0, 2, 1, 0, 0, 0, 0, OK_},
    {"colordreams-64k-64k", 11, 1, 1, 4, 8, 0, 0, 0, 0, OK_},
    {"colordreams-128k-128k", 11, 1, 2, 8, 16, 0, 0, 0, 0, OK_},
    {"colordreams-sub3", 11, 1, 3, 4, 8, 0, 0, 0, 0, BAD_},
    {"nina-32k-8k", 79, 0, 0, 2, 1, 0, 0, 0, 0, OK_},
    {"nina-64k-64k", 79, 1, 0, 4, 8, 0, 0, 0, 0, OK_},
    {"nina-64k-128k", 79, 1, 0, 4, 16, 0, 0, 0, 0, BAD_},
    {"j87-16k-16k", 87, 0, 0, 1, 2, 0, 0, 0, 0, OK_},
    {"j87-32k-16k", 87, 1, 0, 2, 2, 0, 0, 0, 0, OK_},
    {"j87-32k-32k", 87, 1, 0, 2, 4, 0, 0, 0, 0, OK_},
    {"j87-32k-32k-trainer", 87, 1, 0, 2, 4, 6, 4, 0, 0, BAD_},
    {"gxrom-32k-8k", 66, 0, 0, 2, 1, 0, 0, 0, 0, OK_},
    {"gxrom-64k-16k", 66, 1, 0, 4, 2, 0, 0, 0, 0, OK_},
    {"gxrom-128k-32k", 66, 1, 0, 8, 4, 0, 0, 0, 0, OK_},
    {"gxrom-16k-prg", 66, 1, 0, 1, 1, 0, 0, 0, 0, BAD_},
    {"gxrom-96k-prg", 66, 1, 0, 6, 1, 0, 0, 0, 0, BAD_},
    {"gxrom-64k-chr", 66, 1, 0, 4, 8, 0, 0, 0, 0, BAD_},
    {"gxrom-chr-ram", 66, 1, 0, 4, 0, 0, 0, 0, 0, BAD_},
    {"gxrom-sub1", 66, 1, 1, 4, 2, 0, 0, 0, 0, BAD_},
    {"gxrom-battery", 66, 1, 0, 4, 2, 6, 2, 0, 0, BAD_},
    {"gxrom-prg-ram", 66, 1, 0, 4, 2, 10, 7, 0, 0, BAD_},
    /* refuse: mappers without a board */
    {"mapper-6", 6, 0, 0, 1, 1, 0, 0, 0, 0, BAD_},
    {"mapper-8", 8, 0, 0, 1, 1, 0, 0, 0, 0, BAD_},
    {"nes2-mapper-256", 256, 1, 0, 1, 0, 0, 0, 0, 0, BAD_},
    {"nes2-mapper-4095", 4095, 1, 0, 1, 0, 0, 0, 0, 0, BAD_},
    /* refuse: submappers */
    {"uxrom-sub3", 2, 1, 3, 2, 0, 0, 0, 0, 0, BAD_},
    {"mmc5-sub1", 5, 1, 1, 1, 1, 0, 0, 0, 0, BAD_},
    {"mmc5-chr-ram", 5, 0, 0, 1, 0, 0, 0, 0, 0, BAD_},
    {"cnrom-sub3", 3, 1, 3, 1, 1, 0, 0, 0, 0, BAD_},
    {"axrom-sub3", 7, 1, 3, 2, 0, 0, 0, 0, 0, BAD_},
    {"nrom-sub1", 0, 1, 1, 1, 1, 0, 0, 0, 0, BAD_},
    /* refuse: sizes and CHR kinds */
    {"cnrom-chr-ram", 3, 0, 0, 1, 0, 0, 0, 0, 0, BAD_},
    {"cnrom-chr-64k", 3, 0, 0, 1, 8, 0, 0, 0, 0, BAD_},
    {"cnrom-prg-64k", 3, 0, 0, 4, 1, 0, 0, 0, 0, BAD_},
    {"uxrom-chr-rom-16k", 2, 0, 0, 2, 2, 0, 0, 0, 0, BAD_},
    {"uxrom-4mib-plus-16k", 2, 1, 0, 257, 0, 0, 0, 0, 0, BAD_},
    {"axrom-chr-rom", 7, 0, 0, 2, 1, 0, 0, 0, 0, BAD_},
    {"axrom-prg-48k", 7, 0, 0, 3, 0, 0, 0, 0, 0, BAD_},
    {"axrom-prg-16k", 7, 0, 0, 1, 0, 0, 0, 0, 0, BAD_},
    {"axrom-512k", 7, 0, 0, 32, 0, 0, 0, 0, 0, BAD_},
    {"prg-ram", 2, 1, 0, 2, 0, 10, 0x07, 0, 0, BAD_},
    /* refuse: four-screen, battery, trailing and missing bytes, DiskDude */
    {"uxrom-four-screen", 2, 0, 0, 2, 0, 6, 0x08, 0, 0, BAD_},
    {"cnrom-four-screen", 3, 0, 0, 1, 1, 6, 0x08, 0, 0, BAD_},
    {"axrom-four-screen", 7, 0, 0, 2, 0, 6, 0x08, 0, 0, BAD_},
    {"uxrom-battery", 2, 0, 0, 2, 0, 6, 0x02, 0, 0, BAD_},
    {"cnrom-battery", 3, 0, 0, 1, 1, 6, 0x02, 0, 0, BAD_},
    {"axrom-battery", 7, 0, 0, 2, 0, 6, 0x02, 0, 0, BAD_},
    {"uxrom-trailing", 2, 0, 0, 2, 0, 0, 0, 1, 0, BAD_},
    {"cnrom-trailing", 3, 0, 0, 1, 1, 0, 0, 1, 0, BAD_},
    {"axrom-trailing", 7, 0, 0, 2, 0, 0, 0, 1, 0, BAD_},
    {"uxrom-truncated", 2, 0, 0, 2, 0, 0, 0, -1, 0, BAD_},
    {"cnrom-truncated", 3, 0, 0, 1, 1, 0, 0, -1, 0, BAD_},
    {"axrom-truncated", 7, 0, 0, 2, 0, 0, 0, -1, 0, BAD_},
    {"diskdude", 2, 0, 0, 2, 0, 0, 0, 0, 1, BAD_},
};
/* D-07, D-08: mapper 1 rows. Sizes are in KiB; a RAM shift is the NES 2.0 nibble (7 is 8 KiB,
   8 is 16 KiB, 9 is 32 KiB) and 0 is none. A refuse row's label is its D-09 fuzz seed name. */
struct mmc1_row {
    const char *label;
    uint16_t mapper;
    uint8_t submapper;
    uint16_t prg_kib;
    uint16_t chr_kib; /* 0 is CHR-RAM */
    uint8_t v_shift;  /* volatile PRG RAM, byte 10 low nibble */
    uint8_t n_shift;  /* battery PRG RAM, byte 10 high nibble */
    uint8_t battery;
    uint8_t chr_ram_shift; /* byte 11 low nibble; 0 means the usual 7 for CHR-RAM */
    uint8_t chr_nv_shift;  /* byte 11 high nibble */
    nesturbator_status want;
};
static const struct mmc1_row mmc1_rows[] = {
    /* accept: PRG sizes on CHR-RAM */
    {"mmc1-prg-32k", 1, 0, 32, 0, 0, 0, 0, 0, 0, OK_},
    {"mmc1-prg-128k", 1, 0, 128, 0, 0, 0, 0, 0, 0, OK_},
    {"mmc1-prg-256k", 1, 0, 256, 0, 0, 0, 0, 0, 0, OK_},
    {"mmc1-prg-512k", 1, 0, 512, 0, 0, 0, 0, 0, 0, OK_},
    /* accept: CHR ROM sizes */
    {"mmc1-chr-8k", 1, 0, 128, 8, 0, 0, 0, 0, 0, OK_},
    {"mmc1-chr-32k", 1, 0, 128, 32, 0, 0, 0, 0, 0, OK_},
    {"mmc1-chr-128k", 1, 0, 128, 128, 0, 0, 0, 0, 0, OK_},
    /* accept: (V, N) RAM pairs */
    {"mmc1-ram-0-0", 1, 0, 128, 0, 0, 0, 0, 0, 0, OK_},
    {"mmc1-ram-8-0", 1, 0, 128, 0, 7, 0, 0, 0, 0, OK_},
    {"mmc1-ram-0-8", 1, 0, 128, 0, 0, 7, 1, 0, 0, OK_},
    {"mmc1-ram-8-8", 1, 0, 128, 0, 7, 7, 1, 0, 0, OK_},
    {"mmc1-ram-0-32", 1, 0, 128, 0, 0, 9, 1, 0, 0, OK_},
    {"mmc1-ram-32-0", 1, 0, 128, 0, 9, 0, 0, 0, 0, OK_},
    {"mmc1-ram-16-16", 1, 0, 128, 0, 8, 8, 1, 0, 0, OK_},
    {"mmc1-ram-8-8-chr-rom-8k", 1, 0, 128, 8, 7, 7, 1, 0, 0, OK_},
    {"mmc1-submapper-5", 1, 5, 32, 0, 0, 0, 0, 0, 0, OK_},
    /* refuse: PRG */
    {"mmc1-prg-48k", 1, 0, 48, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-prg-16k", 1, 0, 16, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-prg-1m", 1, 0, 1024, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-512k-chr-rom", 1, 0, 512, 32, 0, 0, 0, 0, 0, BAD_},
    /* refuse: CHR */
    {"mmc1-chr-256k", 1, 0, 128, 256, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-chr-ram-16k", 1, 0, 128, 0, 0, 0, 0, 8, 0, BAD_},
    {"mmc1-chr-nvram", 1, 0, 128, 0, 0, 0, 0, 0, 7, BAD_},
    /* refuse: submappers (D-08 allows 0, and 5 with 32 KiB PRG) */
    {"mmc1-submapper-1", 1, 1, 128, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-submapper-2", 1, 2, 128, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-submapper-3", 1, 3, 128, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-submapper-4", 1, 4, 128, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-submapper-6", 1, 6, 128, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-submapper-7", 1, 7, 128, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-submapper-8", 1, 8, 128, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-submapper-15", 1, 15, 128, 0, 0, 0, 0, 0, 0, BAD_},
    {"mmc1-sub5-128k", 1, 5, 128, 0, 0, 0, 0, 0, 0, BAD_},
    /* refuse: RAM */
    {"mmc1-ram-64k", 1, 0, 128, 0, 9, 9, 1, 0, 0, BAD_},
    {"mmc1-ram-24k", 1, 0, 128, 0, 7, 8, 1, 0, 0, BAD_},
    {"mmc1-ram-128b", 1, 0, 128, 0, 1, 0, 0, 0, 0, BAD_},
    {"mmc1-szrom", 1, 0, 128, 32, 8, 0, 0, 0, 0, BAD_},
    {"mmc1-battery-no-nvram", 1, 0, 128, 0, 7, 0, 1, 0, 0, BAD_},
    {"mmc1-nvram-no-battery", 1, 0, 128, 0, 0, 7, 0, 0, 0, BAD_},
    /* refuse: mapper 155 is mapper 1's upper-nibble neighbour, not MMC1 */
    {"mapper-155", 155, 0, 128, 0, 0, 7, 1, 0, 0, BAD_},
};
static size_t ram_bytes(uint8_t shift)
{
    return shift == 0u ? 0u : (size_t)64u << shift;
}
static void test_mmc1_rows(void)
{
    const size_t cap = 16u + 1024u * 1024u + 256u * 1024u;
    uint8_t *img = malloc(cap);
    CHECK(img != NULL);
    if (img == NULL)
        return;
    for (size_t i = 0u; i < sizeof mmc1_rows / sizeof mmc1_rows[0]; ++i) {
        const struct mmc1_row *r = &mmc1_rows[i];
        const size_t prg = (size_t)r->prg_kib * 1024u;
        const size_t chr = (size_t)r->chr_kib * 1024u;
        const size_t size = 16u + prg + chr;
        nesturbator_config cfg;
        nesturbator *inst = NULL;
        nesturbator_status got;
        memset(img, 0, size);
        memcpy(img, "NES\032", 4u);
        img[4] = (uint8_t)(prg / 16384u);
        img[5] = (uint8_t)(chr / 8192u);
        img[6] = (uint8_t)(((r->mapper & 0x0fu) << 4) | (r->battery != 0u ? 0x02u : 0u));
        img[7] = (uint8_t)(0x08u | (r->mapper & 0xf0u));
        img[8] = (uint8_t)(((unsigned)r->submapper << 4) | ((r->mapper >> 8) & 0x0fu));
        img[10] = (uint8_t)(((unsigned)r->n_shift << 4) | r->v_shift);
        img[11] =
            (uint8_t)(((unsigned)r->chr_nv_shift << 4) |
                      (chr != 0u ? 0u
                                 : (r->chr_ram_shift != 0u ? (unsigned)r->chr_ram_shift : 7u)));
        img[16u + prg - 4u] = 0x00u;
        img[16u + prg - 3u] = 0x80u;
        memset(&cfg, 0, sizeof cfg);
        cfg.size = (uint32_t)sizeof cfg;
        cfg.abi = NESTURBATOR_ABI_VERSION;
        CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
        got = nesturbator_load_cartridge(inst, img, size);
        if (got != r->want)
            fprintf(stderr, "mmc1 row %s: got %d want %d\n", r->label, (int)got, (int)r->want);
        CHECK_EQ_U64(got, r->want);
        if (got == NESTURBATOR_OK) {
            /* The assumption-delta invariant: the span is [V work][N NVRAM]'s second part. */
            const struct nesturbator *nes = (const struct nesturbator *)inst;
            const size_t v = ram_bytes(r->v_shift), n = ram_bytes(r->n_shift);
            CHECK_EQ_U64(nes->cart.prg_ram_size, v + n);
            CHECK_EQ_U64(nes->cart.save_size, n);
            if (n != 0u)
                CHECK(nes->cart.save == nes->cart.prg_ram + v);
            else
                CHECK(nes->cart.save == NULL);
        }
        nesturbator_destroy(inst);
    }
    free(img);
}
/* D-07: iNES 1 mapper 1 sizes. 128 KiB PRG without battery has 8 KiB of work RAM and no span;
   with battery an 8 KiB span; above 256 KiB the RAM is 32 KiB. */
static void test_mmc1_ines1_sizes(void)
{
    static const struct {
        const char *label;
        uint8_t prg_16k;
        uint8_t battery;
        size_t ram, save;
    } rows[] = {
        {"ines1-128k", 8, 0, 8192u, 0u},
        {"ines1-128k-battery", 8, 1, 8192u, 8192u},
        {"ines1-256k-battery", 16, 1, 8192u, 8192u},
        {"ines1-512k-battery", 32, 1, 32768u, 32768u},
        {"ines1-512k", 32, 0, 32768u, 0u},
    };
    const size_t cap = 16u + 512u * 1024u + INES_CHR_BANK;
    uint8_t *img = malloc(cap);
    CHECK(img != NULL);
    if (img == NULL)
        return;
    for (size_t i = 0u; i <= sizeof rows / sizeof rows[0]; ++i) {
        const size_t k = i < sizeof rows / sizeof rows[0] ? i : 0u;
        struct ines_spec spec;
        nesturbator_config cfg;
        nesturbator *inst = NULL;
        size_t size;
        memset(&spec, 0, sizeof spec);
        spec.prg_16k = rows[k].prg_16k;
        spec.chr_8k = 1u;
        spec.mapper = 1u;
        spec.battery = rows[k].battery;
        spec.reset_vector = 0x8000u;
        size = ines_build(img, cap, &spec);
        CHECK(size != 0u);
        memset(&cfg, 0, sizeof cfg);
        cfg.size = (uint32_t)sizeof cfg;
        cfg.abi = NESTURBATOR_ABI_VERSION;
        CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
        if (i == sizeof rows / sizeof rows[0]) {
            /* A non-zero byte 8 is still refused for iNES 1. */
            img[8] = 1u;
            CHECK_EQ_U64(nesturbator_load_cartridge(inst, img, size), NESTURBATOR_ERR_CARTRIDGE);
        } else {
            const struct nesturbator *nes = (const struct nesturbator *)inst;
            CHECK_EQ_U64(nesturbator_load_cartridge(inst, img, size), NESTURBATOR_OK);
            if (nes->cart.prg_ram_size != rows[k].ram || nes->cart.save_size != rows[k].save)
                fprintf(stderr, "mmc1 row %s\n", rows[k].label);
            CHECK_EQ_U64(nes->cart.prg_ram_size, rows[k].ram);
            CHECK_EQ_U64(nes->cart.save_size, rows[k].save);
            if (rows[k].save != 0u)
                CHECK(nes->cart.save == nes->cart.prg_ram);
            else
                CHECK(nes->cart.save == NULL);
        }
        nesturbator_destroy(inst);
    }
    free(img);
}
/* D-12, D-16: mapper 4 rows. Sizes are in KiB. h4 and h9 override the PRG size field and byte 9
   (the NES 2.0 exponent form: byte 4 is exponent << 2 | multiplier, byte 9 low nibble 0xF); an h4
   of 0 means "derive from prg_kib". chr_ram: 0 is the usual 8 KiB for CHR-RAM, 0xff is none, any
   other value is the byte 11 low nibble. A refuse row's label is its D-16 fuzz seed name; an
   accept row's label is either a D-16 valid seed or a limit of the accepted range. nes2 0 is an
   iNES 1 image (RAM fields ignored). */
struct mmc3_row {
    const char *label;
    uint16_t mapper;
    uint8_t submapper;
    uint8_t nes2;
    uint16_t prg_kib;
    uint16_t chr_kib; /* 0 is CHR-RAM unless chr_ram is 0xff */
    uint8_t h4, h5;   /* raw byte 4 / byte 5 override, 0 for none */
    uint8_t h9;
    uint8_t flags6; /* bit 1 battery, bit 3 four-screen */
    uint8_t v_shift, n_shift, chr_ram, chr_nv_shift;
    nesturbator_status want;
};
#define M3_BAT 0x02u
#define M3_FOUR 0x08u
/* clang-format off */
static const struct mmc3_row mmc3_rows[] = {
    /* accept: the five D-16 valid seeds */
    {"valid-mmc3",         4, 0, 1, 128, 128, 0, 0, 0, M3_BAT, 0, 7, 0, 0, OK_},
    {"valid-mmc3-ines1",   4, 0, 0,  64,  64, 0, 0, 0, M3_BAT, 0, 0, 0, 0, OK_},
    {"valid-mmc3-tgrom",   4, 0, 1, 512,   0, 0, 0, 0, 0,      0, 0, 0, 0, OK_},
    {"valid-mmc3-sub4",    4, 4, 1, 128, 128, 0, 0, 0, M3_BAT, 0, 7, 0, 0, OK_},
    {"valid-mmc3-prg16k",  4, 0, 0,  16,   8, 0, 0, 0, 0,      0, 0, 0, 0, OK_},
    /* accept: the limits of PRG and CHR, and the (V, N) pairs */
    {"mmc3-prg-16k-nes2",  4, 0, 1,  16,   8, 0, 0, 0, 0,      0, 0, 0, 0, OK_},
    {"mmc3-prg-512k",      4, 0, 1, 512, 256, 0, 0, 0, 0,      0, 0, 0, 0, OK_},
    {"mmc3-prg-32k-exp",   4, 0, 1,  32,   8, 60, 0, 0x0f, 0,  0, 0, 0, 0, OK_},
    {"mmc3-chr-8k",        4, 0, 1, 128,   8, 0, 0, 0, 0,      0, 0, 0, 0, OK_},
    {"mmc3-chr-256k",      4, 0, 1, 128, 256, 0, 0, 0, 0,      0, 0, 0, 0, OK_},
    {"mmc3-chr-ram-8k",    4, 0, 1, 128,   0, 0, 0, 0, 0,      0, 0, 0, 0, OK_},
    {"mmc3-ram-0-0",       4, 0, 1, 128, 128, 0, 0, 0, 0,      0, 0, 0, 0, OK_},
    {"mmc3-ram-8-0",       4, 0, 1, 128, 128, 0, 0, 0, 0,      7, 0, 0, 0, OK_},
    {"mmc3-ram-0-8",       4, 0, 1, 128, 128, 0, 0, 0, M3_BAT, 0, 7, 0, 0, OK_},
    {"mmc3-sub4-ram-0-8",  4, 4, 1, 128,   0, 0, 0, 0, M3_BAT, 0, 7, 0, 0, OK_},
    /* refuse: submappers (D-12 allows 0 and 4) */
    {"mmc3-submapper-1",   4, 1,  1, 128, 128, 0, 0, 0, M3_BAT, 0, 7, 0, 0, BAD_},
    {"mmc3-submapper-2",   4, 2,  1, 128, 128, 0, 0, 0, M3_BAT, 0, 7, 0, 0, BAD_},
    {"mmc3-submapper-3",   4, 3,  1, 128, 128, 0, 0, 0, M3_BAT, 0, 7, 0, 0, BAD_},
    {"mmc3-submapper-5",   4, 5,  1, 128, 128, 0, 0, 0, M3_BAT, 0, 7, 0, 0, BAD_},
    {"mmc3-submapper-15",  4, 15, 1, 128, 128, 0, 0, 0, M3_BAT, 0, 7, 0, 0, BAD_},
    /* refuse: four-screen boards */
    {"mmc3-four-screen",      4, 0, 0, 128, 128, 0, 0, 0, M3_FOUR, 0, 0, 0, 0, BAD_},
    {"mmc3-four-screen-nes2", 4, 0, 1, 128, 128, 0, 0, 0, M3_FOUR, 0, 0, 0, 0, BAD_},
    /* refuse: the MMC3 neighbours, which stay out, and a mapper 119 image with more
       CHR ROM than TQROM takes (test_m119_admission names the cause) */
    {"mapper-119",         119, 0, 1, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, BAD_},
    {"mapper-206",         206, 0, 1, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, BAD_},
    {"mapper-249",         249, 0, 1, 128, 128, 0, 0, 0, 0, 0, 0, 0, 0, BAD_},
    /* refuse: PRG sizes (8 KiB and 24 KiB in the exponent form, 1 MiB, and one that overflows) */
    {"mmc3-prg-8k",        4, 0, 1,   8, 128, 52, 0, 0x0f, 0, 0, 0, 0, 0, BAD_},
    {"mmc3-prg-24k",       4, 0, 1,  24, 128, 53, 0, 0x0f, 0, 0, 0, 0, 0, BAD_},
    {"mmc3-prg-1m",        4, 0, 1, 1024, 128, 0, 0, 0, 0,    0, 0, 0, 0, BAD_},
    {"mmc3-prg-exp-huge",  4, 0, 1,   0,   0, 248, 0, 0x0f, 0, 0, 0, 0, 0, BAD_},
    /* refuse: CHR shapes */
    {"mmc3-chr-512k",      4, 0, 1, 128, 512, 0, 0, 0, 0,    0, 0, 0, 0, BAD_},
    {"mmc3-chr-24k",       4, 0, 1, 128,  24, 0, 53, 0xf0, 0, 0, 0, 0, 0, BAD_},
    {"mmc3-chr-ram-16k",   4, 0, 1, 128,   0, 0, 0, 0, 0,    0, 0, 8, 0, BAD_},
    {"mmc3-chr-none",      4, 0, 1, 128,   0, 0, 0, 0, 0,    0, 0, 0xff, 0, BAD_},
    {"mmc3-chr-nvram",     4, 0, 1, 128,   0, 0, 0, 0, 0,    0, 0, 0, 7, BAD_},
    /* refuse: PRG RAM shapes */
    {"mmc3-ram-1k",        4, 0, 1, 128, 128, 0, 0, 0, 0,    4, 0, 0, 0, BAD_},
    {"mmc3-ram-2k",        4, 0, 1, 128, 128, 0, 0, 0, 0,    5, 0, 0, 0, BAD_},
    {"mmc3-ram-16k",       4, 0, 1, 128, 128, 0, 0, 0, 0,    8, 0, 0, 0, BAD_},
    {"mmc3-battery-no-nvram", 4, 0, 1, 128, 128, 0, 0, 0, M3_BAT, 7, 0, 0, 0, BAD_},
    {"mmc3-nvram-no-battery", 4, 0, 1, 128, 128, 0, 0, 0, 0,      0, 7, 0, 0, BAD_},
    {"mmc3-work-and-nv",   4, 0, 1, 128, 128, 0, 0, 0, M3_BAT, 7, 7, 0, 0, BAD_},
};
/* clang-format on */
/* Builds the header and a zeroed body for a row; returns the image size. */
static size_t mmc3_build(uint8_t *img, const struct mmc3_row *r)
{
    const size_t prg = (size_t)r->prg_kib * 1024u;
    const size_t chr = (size_t)r->chr_kib * 1024u;
    const size_t size = 16u + prg + chr;
    memset(img, 0, size);
    memcpy(img, "NES\032", 4u);
    img[4] = r->h4 != 0u ? r->h4 : (uint8_t)(prg / 16384u);
    img[5] = r->h5 != 0u ? r->h5 : (uint8_t)(chr / 8192u);
    img[6] = (uint8_t)(((r->mapper & 0x0fu) << 4) | r->flags6);
    img[7] = (uint8_t)((r->nes2 ? 0x08u : 0u) | (r->mapper & 0xf0u));
    if (r->nes2) {
        img[8] = (uint8_t)(((unsigned)r->submapper << 4) | ((r->mapper >> 8) & 0x0fu));
        img[9] = r->h9;
        img[10] = (uint8_t)(((unsigned)r->n_shift << 4) | r->v_shift);
        img[11] = (uint8_t)(((unsigned)r->chr_nv_shift << 4) |
                            (chr != 0u || r->chr_ram == 0xffu
                                 ? 0u
                                 : (r->chr_ram != 0u ? (unsigned)r->chr_ram : 7u)));
    }
    if (prg >= 4u) {
        img[16u + prg - 4u] = 0x00u;
        img[16u + prg - 3u] = 0x80u;
    }
    return size;
}
/* D-12, D-14, D-16: the loader accepts exactly the mapper 4 shapes, and a refused image
   leaves a previously loaded cartridge untouched. */
static void test_mmc3_rows(void)
{
    const size_t cap = 16u + 1024u * 1024u + 512u * 1024u;
    uint8_t *img = malloc(cap);
    uint8_t *good = malloc(cap);
    CHECK(img != NULL && good != NULL);
    if (img == NULL || good == NULL) {
        free(img);
        free(good);
        return;
    }
    const size_t good_size = mmc3_build(good, &mmc3_rows[0]);
    for (size_t i = 0u; i < sizeof mmc3_rows / sizeof mmc3_rows[0]; ++i) {
        const struct mmc3_row *r = &mmc3_rows[i];
        const size_t size = mmc3_build(img, r);
        nesturbator_config cfg;
        nesturbator *inst = NULL;
        nesturbator_status got;
        memset(&cfg, 0, sizeof cfg);
        cfg.size = (uint32_t)sizeof cfg;
        cfg.abi = NESTURBATOR_ABI_VERSION;
        CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, good, good_size), NESTURBATOR_OK);
        {
            const struct nesturbator *nes = (const struct nesturbator *)inst;
            const uint8_t *bytes = nes->cart.bytes;
            const size_t held = nes->cart.size;
            const size_t ram = nes->cart.prg_ram_size;
            const uint16_t id = nes->mapper.id;
            got = nesturbator_load_cartridge(inst, img, size);
            if (got != r->want)
                fprintf(stderr, "mmc3 row %s: got %d want %d\n", r->label, (int)got, (int)r->want);
            CHECK_EQ_U64(got, r->want);
            if (r->want != NESTURBATOR_OK) {
                CHECK(nes->cart.bytes == bytes);
                CHECK_EQ_U64(nes->cart.size, held);
                CHECK_EQ_U64(nes->cart.prg_ram_size, ram);
                CHECK_EQ_U64(nes->mapper.id, id);
                CHECK_EQ_HEX(nesturbator__bus_read((struct nesturbator *)inst, 0xfffcu), 0x00u);
                CHECK_EQ_HEX(nesturbator__bus_read((struct nesturbator *)inst, 0xfffdu), 0x80u);
            } else {
                CHECK_EQ_U64(nes->mapper.id, r->mapper);
            }
        }
        nesturbator_destroy(inst);
    }
    free(img);
    free(good);
}
static void test_board_profiles(void)
{
    const size_t cap = 16u + (size_t)257u * INES_PRG_BANK + 8u * INES_CHR_BANK + 8u;
    uint8_t *img = malloc(cap);
    CHECK(img != NULL);
    if (img == NULL)
        return;
    for (size_t i = 0u; i < sizeof board_rows / sizeof board_rows[0]; ++i) {
        const struct board_row *r = &board_rows[i];
        nesturbator_config cfg;
        nesturbator *inst = NULL;
        size_t size;
        nesturbator_status got;
        if (r->prg_banks > 255u) {
            size = 16u + (size_t)r->prg_banks * INES_PRG_BANK;
            memset(img, 0, size);
            memcpy(img, "NES\032", 4u);
            img[4] = (uint8_t)(r->prg_banks & 0xffu);
            img[7] = 0x08u | (uint8_t)(r->mapper & 0xf0u);
            img[6] = (uint8_t)((r->mapper & 0x0fu) << 4);
            img[8] = (uint8_t)(((unsigned)r->submapper << 4) | ((r->mapper >> 8) & 0x0fu));
            img[9] = (uint8_t)(r->prg_banks >> 8);
            img[11] = 0x07u;
        } else {
            struct ines_spec spec;
            memset(&spec, 0, sizeof spec);
            spec.prg_16k = (uint8_t)r->prg_banks;
            spec.chr_8k = r->chr_8k;
            spec.nes2 = r->nes2;
            spec.mapper = r->mapper;
            if (r->mapper == 87u && r->or_idx == 6u && (r->or_val & 4u) != 0u) {
                static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
                spec.trainer = trainer;
            }
            spec.submapper = r->submapper;
            spec.reset_vector = 0x8000u;
            size = ines_build(img, cap, &spec);
            CHECK(size != 0u);
        }
        if (r->or_idx != 0u)
            img[r->or_idx] |= r->or_val;
        if (r->diskdude)
            memcpy(img + 7, "DiskDude!", 9u);
        if (r->size_delta > 0)
            img[size++] = 0u;
        else if (r->size_delta < 0)
            size--;
        memset(&cfg, 0, sizeof cfg);
        cfg.size = (uint32_t)sizeof cfg;
        cfg.abi = NESTURBATOR_ABI_VERSION;
        CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
        got = nesturbator_load_cartridge(inst, img, size);
        if (got != r->want)
            fprintf(stderr, "board row %s: got %d want %d\n", r->label, (int)got, (int)r->want);
        CHECK_EQ_U64(got, r->want);
        nesturbator_destroy(inst);
    }
    free(img);
}
/* D-10: the board switch and the profiles agree on exactly the ids with a board. */
static void test_board_switch_matches_profiles(void)
{
    unsigned boarded = 0u;
    for (unsigned id = 0u; id <= 4095u; ++id) {
        struct nesturbator__mapper_ops ops;
        int has = nesturbator__mapper_ops_for((uint16_t)id, NESTURBATOR_BOARD_DEFAULT, &ops);
        int want = id == 0u || id == 1u || id == 2u || id == 3u || id == 4u || id == 5u ||
                   id == 7u || id == 9u || id == 11u || id == 23u || id == 33u || id == 66u ||
                   id == 37u || id == 47u || id == 69u || id == 71u || id == 79u || id == 87u ||
                   id == 118u || id == 119u;
        CHECK_EQ_U64(has, want);
        if (has) {
            boarded++;
            CHECK(ops.init != NULL);
            CHECK(ops.rebuild != NULL);
            /* mapper_io calls state unconditionally, so a missing hook would
               fault on the first save rather than refuse. */
            CHECK(ops.state != NULL);
        }
    }
    CHECK_EQ_U64(boarded, 20u);
    struct nesturbator__mapper_ops ops, plain;
    memset(&ops, 0, sizeof ops);
    memset(&plain, 0, sizeof plain);
    CHECK(nesturbator__mapper_ops_for(69u, NESTURBATOR_BOARD_FC_GMK, &ops) == 1);
    CHECK(ops.init != NULL && ops.rebuild != NULL && ops.state != NULL);
    CHECK(nesturbator__mapper_ops_for(0u, NESTURBATOR_BOARD_FC_GMK, &ops) == 0);
    /* Mapper 69 has its own code on each board. */
    CHECK(nesturbator__mapper_ops_for(69u, NESTURBATOR_BOARD_DEFAULT, &plain) == 1);
    CHECK(plain.cpu_write != ops.cpu_write && plain.state != ops.state);
}
/* D-08, D-09, C3: unload returns the instance to the state create gave it. */
#define UF_W 256u
#define UF_H 240u
static uint16_t uf_video[UF_W * UF_H];
static int16_t uf_audio[1024];

static void uf_frame(nesturbator *nes, uint16_t *video_out, int16_t *audio_out, size_t *count)
{
    nesturbator_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = uf_video;
    io.video_pitch = UF_W;
    io.audio = uf_audio;
    io.audio_capacity = 1024u;
    CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
    memcpy(video_out, uf_video, sizeof uf_video);
    memcpy(audio_out, uf_audio, sizeof uf_audio);
    *count = io.audio_count;
}

static void uf_same_state(const nesturbator *a, const nesturbator *b)
{
    CHECK(memcmp(&a->bus, &b->bus, sizeof a->bus) == 0);
    CHECK(memcmp(&a->apu, &b->apu, sizeof a->apu) == 0);
    CHECK(memcmp(&a->synth, &b->synth, sizeof a->synth) == 0);
    CHECK(memcmp(&a->ppu, &b->ppu, sizeof a->ppu) == 0);
    CHECK(memcmp(&a->cpu, &b->cpu, sizeof a->cpu) == 0);
    CHECK(memcmp(&a->mapper, &b->mapper, sizeof a->mapper) == 0);
    CHECK(memcmp(&a->map, &b->map, sizeof a->map) == 0);
    CHECK(memcmp(&a->cart, &b->cart, sizeof a->cart) == 0);
    CHECK_EQ_U64(a->cpu_cycle, b->cpu_cycle);
    CHECK_EQ_U64(a->ticks, b->ticks);
    CHECK_EQ_U64(a->frame_number, b->frame_number);
    CHECK_EQ_U64(a->audio_rem, b->audio_rem);
}

static void uf_same_frames(nesturbator *a, nesturbator *b, unsigned n)
{
    static uint16_t va[UF_W * UF_H], vb[UF_W * UF_H];
    static int16_t aa[1024], ab[1024];
    for (unsigned i = 0; i < n; i++) {
        size_t ca, cb;
        uf_frame(a, va, aa, &ca);
        uf_frame(b, vb, ab, &cb);
        CHECK(memcmp(va, vb, sizeof va) == 0);
        CHECK_EQ_U64(ca, cb);
        CHECK(ca <= 1024u && memcmp(aa, ab, ca * sizeof aa[0]) == 0);
        CHECK_EQ_U64(a->ticks, b->ticks);
        CHECK_EQ_U64(a->frame_number, b->frame_number);
    }
}

static void region_make_loop_image(uint8_t *image, size_t size, uint8_t timing)
{
    make_image(image, size, 1, 0);
    image[12] = timing;
    image[16u] = 0x4cu; /* JMP $8000 */
    image[17u] = 0x00u;
    image[18u] = 0x80u;
}

static nesturbator *region_new_instance(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    return inst;
}

static void region_check_same_machine(const nesturbator *left, const nesturbator *right)
{
    const struct nesturbator *a = (const struct nesturbator *)left;
    const struct nesturbator *b = (const struct nesturbator *)right;
    CHECK(memcmp(&a->bus, &b->bus, sizeof a->bus) == 0);
    CHECK(memcmp(&a->apu, &b->apu, sizeof a->apu) == 0);
    CHECK(memcmp(&a->synth, &b->synth, sizeof a->synth) == 0);
    CHECK(memcmp(&a->ppu, &b->ppu, sizeof a->ppu) == 0);
    CHECK(memcmp(&a->cpu, &b->cpu, sizeof a->cpu) == 0);
    CHECK(memcmp(&a->mapper, &b->mapper, sizeof a->mapper) == 0);
    CHECK(a->cart.size == b->cart.size);
    CHECK(a->cart.prg_size == b->cart.prg_size);
    CHECK(a->cart.chr_size == b->cart.chr_size);
    CHECK(a->cart.prg_ram_size == b->cart.prg_ram_size);
    CHECK(a->cart.save_size == b->cart.save_size);
    CHECK(a->cart.rom_crc32 == b->cart.rom_crc32);
    CHECK(a->cart.region == b->cart.region);
    CHECK(a->cart.bytes != NULL && b->cart.bytes != NULL);
    CHECK(memcmp(a->cart.bytes, b->cart.bytes, a->cart.size) == 0);
    CHECK(a->cheat_count == b->cheat_count);
    CHECK(memcmp(a->cheats, b->cheats, sizeof a->cheats) == 0);
    CHECK_EQ_U64(a->save_generation, b->save_generation);
    CHECK_EQ_U64(a->cpu_cycle, b->cpu_cycle);
    CHECK_EQ_U64(a->ticks, b->ticks);
    CHECK_EQ_U64(a->frame_number, b->frame_number);
    CHECK_EQ_U64(a->audio_rem, b->audio_rem);
}

static void test_region_api_tracer_and_refusal(void)
{
    const size_t size = 16u + 16384u + 8192u;
    uint8_t image[16u + 16384u + 8192u];
    uint8_t pal_image[16u + 16384u + 8192u];
    nesturbator *inst = region_new_instance();
    nesturbator *peer = region_new_instance();
    nesturbator *pal = region_new_instance();
    nesturbator *legacy = region_new_instance();
    struct nesturbator *machine;

    CHECK_EQ_U64(nesturbator_get_region(NULL), NESTURBATOR_REGION_NTSC);
    region_make_loop_image(image, size, 0u);
    region_make_loop_image(pal_image, size, 1u);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(peer, image, size), NESTURBATOR_OK);
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(pal, pal_image, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_region(pal), NESTURBATOR_REGION_PAL);
    CHECK_EQ_U64(nesturbator_load_cartridge(legacy, pal_image, size), NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(nesturbator_get_region(legacy), NESTURBATOR_REGION_NTSC);

    machine = (struct nesturbator *)inst;
    machine->cheat_count = 1u;
    machine->cheats[0].address = 0x8000u;
    machine->cheats[0].value = 0x4cu;
    machine->cheats[0].has_compare = 1u;
    machine->cheats[0].compare = 0x4cu;
    ((struct nesturbator *)peer)->cheat_count = 1u;
    ((struct nesturbator *)peer)->cheats[0] = machine->cheats[0];
    uf_same_frames(inst, peer, 1u);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, pal_image, size), NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, pal_image, size,
                                                   NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_ERR_CARTRIDGE);
    region_check_same_machine(inst, peer);
    uf_same_frames(inst, peer, 2u);
    region_check_same_machine(inst, peer);

    CHECK_EQ_U64(nesturbator_reset(pal), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_region(pal), NESTURBATOR_REGION_PAL);
    nesturbator_unload_cartridge(pal);
    CHECK_EQ_U64(nesturbator_get_region(pal), NESTURBATOR_REGION_NTSC);
    CHECK_EQ_U64(nesturbator_get_region(legacy), NESTURBATOR_REGION_NTSC);
    nesturbator_destroy(legacy);
    nesturbator_destroy(pal);
    nesturbator_destroy(peer);
    nesturbator_destroy(inst);
}

static void test_region_metadata_and_preferences(void)
{
    static const enum nesturbator_region_preference preferences[] = {
        NESTURBATOR_REGION_PREFERENCE_AUTO,
        NESTURBATOR_REGION_PREFERENCE_NTSC,
        NESTURBATOR_REGION_PREFERENCE_PAL,
    };
    const size_t size = 16u + 16384u + 8192u;
    uint8_t image[16u + 16384u + 8192u];
    nesturbator *inst = region_new_instance();
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);

    for (uint8_t timing = 0u; timing < 4u; ++timing) {
        for (size_t p = 0u; p < sizeof preferences / sizeof preferences[0]; ++p) {
            const enum nesturbator_region before = nesturbator_get_region(inst);
            const int mismatch =
                (timing == 0u && preferences[p] == NESTURBATOR_REGION_PREFERENCE_PAL) ||
                (timing == 1u && preferences[p] == NESTURBATOR_REGION_PREFERENCE_NTSC);
            region_make_loop_image(image, size, timing);
            const nesturbator_status got =
                nesturbator_load_cartridge_region(inst, image, size, preferences[p]);
            if (timing == 3u || mismatch) {
                CHECK_EQ_U64(got, NESTURBATOR_ERR_CARTRIDGE);
                CHECK_EQ_U64(nesturbator_get_region(inst), before);
            } else {
                const enum nesturbator_region want =
                    timing == 1u ||
                            (timing == 2u && preferences[p] == NESTURBATOR_REGION_PREFERENCE_PAL)
                        ? NESTURBATOR_REGION_PAL
                        : NESTURBATOR_REGION_NTSC;
                CHECK_EQ_U64(got, NESTURBATOR_OK);
                CHECK_EQ_U64(nesturbator_get_region(inst), want);
            }
        }
    }

    for (size_t p = 0u; p < sizeof preferences / sizeof preferences[0]; ++p) {
        make_image(image, size, 0, 0);
        image[16u] = 0x4cu;
        image[17u] = 0x00u;
        image[18u] = 0x80u;
        CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size, preferences[p]),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_get_region(inst),
                     preferences[p] == NESTURBATOR_REGION_PREFERENCE_PAL ? NESTURBATOR_REGION_PAL
                                                                         : NESTURBATOR_REGION_NTSC);
    }

    make_image(image, size, 1, 0);
    image[12] = 1u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_ERR_CARTRIDGE);
    make_image(image, size, 1, 0);
    image[12] = 2u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_ERR_CARTRIDGE);
    make_image(image, size, 1, 0);
    image[12] = 3u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_ERR_CARTRIDGE);
    for (size_t reserved = 0u; reserved < 2u; ++reserved) {
        region_make_loop_image(image, size, 0u);
        image[12] = reserved == 0u ? 0x04u : 0x80u;
        CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO),
                     NESTURBATOR_ERR_CARTRIDGE);
    }
    make_image(image, size, 0, 0);
    image[12] = 1u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, size), NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(inst, image, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_ERR_CARTRIDGE);
    region_make_loop_image(image, size, 1u);
    image[9] = 1u; /* declares a larger PRG payload than the image contains */
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(inst, image, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size,
                                                   (enum nesturbator_region_preference) - 1),
                 NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(inst, image, size, (enum nesturbator_region_preference)3),
        NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(NULL, image, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(
        nesturbator_load_cartridge_region(inst, NULL, size, NESTURBATOR_REGION_PREFERENCE_AUTO),
        NESTURBATOR_ERR_ARGUMENT);
    CHECK_EQ_U64(nesturbator_get_region(NULL), NESTURBATOR_REGION_NTSC);
    nesturbator_unload_cartridge(inst);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);
    nesturbator_destroy(inst);
}

static void test_regional_failure_keeps_battery_span(void)
{
    const size_t size = 16u + 2u * INES_PRG_BANK + INES_CHR_BANK;
    uint8_t active_image[16u + 2u * INES_PRG_BANK + INES_CHR_BANK];
    uint8_t rejected_image[16u + 2u * INES_PRG_BANK + INES_CHR_BANK];
    uint8_t pal_image[16u + 2u * INES_PRG_BANK + INES_CHR_BANK];
    static const uint8_t loop[] = {0x4cu, 0x00u, 0x80u};
    struct ines_spec spec;
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    counts c = {0, 0, 0};
    uint8_t *save = NULL;
    size_t save_size = 0u;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 2u;
    spec.chr_8k = 1u;
    spec.nes2 = 1u;
    spec.mapper = 1u;
    spec.battery = 1u;
    spec.prg_nvram_shift = 7u;
    spec.prg_code = loop;
    spec.prg_code_len = sizeof loop;
    spec.reset_vector = 0x8000u;
    spec.nmi_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    CHECK_EQ_U64(ines_build(active_image, sizeof active_image, &spec), size);
    CHECK_EQ_U64(ines_build(pal_image, sizeof pal_image, &spec), size);
    pal_image[12] = 1u;
    spec.submapper = 5u;
    CHECK_EQ_U64(ines_build(rejected_image, sizeof rejected_image, &spec), size);
    rejected_image[12] = 2u;

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    cfg.allocator.alloc = count_alloc;
    cfg.allocator.free = count_free;
    cfg.allocator.user = &c;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, active_image, size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_memory(inst, NESTURBATOR_MEMORY_SAVE_RAM, &save, &save_size),
                 NESTURBATOR_OK);
    CHECK(save != NULL && save_size == 8192u);
    save[0] = 0xa5u;
    struct nesturbator *machine = (struct nesturbator *)inst;
    const uint8_t *old_bytes = machine->cart.bytes;
    struct nesturbator before;
    memcpy(&before, machine, sizeof before);
    unsigned allocations = c.allocs;
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, rejected_image, size,
                                                   NESTURBATOR_REGION_PREFERENCE_PAL),
                 NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, allocations);
    CHECK(memcmp(&before, machine, sizeof before) == 0);
    CHECK(machine->cart.bytes == old_bytes && save[0] == 0xa5u);

    c.fail_alloc = 1;
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, pal_image, size,
                                                   NESTURBATOR_REGION_PREFERENCE_AUTO),
                 NESTURBATOR_ERR_NO_MEMORY);
    CHECK_EQ_U64(c.allocs, allocations + 1u);
    CHECK(memcmp(&before, machine, sizeof before) == 0);
    CHECK(machine->cart.bytes == old_bytes && machine->cart.save == save);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);
    nesturbator_unload_cartridge(inst);
    save = NULL;
    save_size = 1u;
    CHECK_EQ_U64(nesturbator_get_memory(inst, NESTURBATOR_MEMORY_SAVE_RAM, &save, &save_size),
                 NESTURBATOR_OK);
    CHECK(save == NULL && save_size == 0u);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);
    nesturbator_destroy(inst);
}

static void test_unload_equals_fresh(void)
{
    static uint16_t v[UF_W * UF_H];
    static int16_t au[1024];
    nesturbator_config cfg;
    nesturbator *a = NULL, *b = NULL, *c = NULL;
    uint8_t *rom = malloc(16u + 16384u + 8192u);
    size_t n;

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &a), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_create(&cfg, &b), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_create(&cfg, &c), NESTURBATOR_OK);
    make_image(rom, 16u + 16384u + 8192u, 0, 0);
    CHECK_EQ_U64(nesturbator_load_cartridge(b, rom, 16u + 16384u + 8192u), NESTURBATOR_OK);
    for (unsigned i = 0; i < 10u; i++)
        uf_frame(b, v, au, &n);
    nesturbator_unload_cartridge(b);
    uf_same_state(a, b);
    uf_same_frames(a, b, 4u);

    /* Only the test card ran, then unload with no cartridge. */
    for (unsigned i = 0; i < 5u; i++)
        uf_frame(c, v, au, &n);
    nesturbator_unload_cartridge(c);
    nesturbator_destroy(a);
    CHECK_EQ_U64(nesturbator_create(&cfg, &a), NESTURBATOR_OK);
    uf_same_state(a, c);

    /* A second unload changes nothing; NULL is a no-op. */
    nesturbator_unload_cartridge(c);
    uf_same_state(a, c);
    nesturbator_unload_cartridge(NULL);

    nesturbator_destroy(a);
    nesturbator_destroy(b);
    nesturbator_destroy(c);
    free(rom);
}

/* Phase 50: canonical generated FC-GMK headers and extent only. No game image
   bytes are used by this admission fixture. */
#define FCGMK_IMAGE_SIZE (16u + 262144u + 131072u)
static uint8_t fcgmk_image[FCGMK_IMAGE_SIZE + 1u];

static void make_fcgmk_image(int nes2)
{
    memset(fcgmk_image, 0, sizeof fcgmk_image);
    memcpy(fcgmk_image, "NES\032", 4u);
    fcgmk_image[4] = 0x10u; /* 256 KiB PRG */
    fcgmk_image[5] = 0x10u; /* 128 KiB CHR */
    fcgmk_image[6] = 0x50u; /* mapper 69, no trainer/RAM/battery/four-screen */
    fcgmk_image[7] = (uint8_t)(0x40u | (nes2 ? 0x08u : 0u));
}

static void fcgmk_expect_refusal(nesturbator *inst, const uint8_t *image, size_t size,
                                 counts *allocator_counts, enum nesturbator_board board,
                                 enum nesturbator_region_preference preference,
                                 nesturbator_status expected)
{
    struct nesturbator before;
    const unsigned allocations = allocator_counts->allocs;
    memcpy(&before, inst, sizeof before);
    CHECK_EQ_U64(nesturbator_load_cartridge_board(inst, image, size, board, preference), expected);
    /* An invalid board/region is a bad argument, while an unsupported image is
       rejected by validation. Neither path may allocate or replace the cart. */
    CHECK(inst->cart.bytes == before.cart.bytes);
    CHECK(inst->cart.prg == before.cart.prg);
    CHECK(inst->cpu.pc == before.cpu.pc);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);
    CHECK(memcmp(&before, inst, sizeof before) == 0);
    CHECK_EQ_U64(allocator_counts->allocs, allocations);
}

static void test_fcgmk_explicit_admission(void)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    struct nesturbator *machine;
    counts c = {0u, 0u, 0};
    uint8_t baseline[16u + 16384u + 8192u];

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    cfg.allocator.alloc = count_alloc;
    cfg.allocator.free = count_free;
    cfg.allocator.user = &c;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    machine = (struct nesturbator *)inst;
    make_image(baseline, sizeof baseline, 0, 0);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, baseline, sizeof baseline), NESTURBATOR_OK);

    make_fcgmk_image(0);
    unsigned allocations = c.allocs;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, fcgmk_image, FCGMK_IMAGE_SIZE),
                 NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, fcgmk_image, FCGMK_IMAGE_SIZE,
                                                   NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, allocations);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_NTSC);

    fcgmk_expect_refusal(inst, fcgmk_image, FCGMK_IMAGE_SIZE, &c, NESTURBATOR_BOARD_DEFAULT,
                         NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_CARTRIDGE);
    fcgmk_expect_refusal(inst, fcgmk_image, FCGMK_IMAGE_SIZE, &c, (enum nesturbator_board)2,
                         NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_ARGUMENT);
    fcgmk_expect_refusal(inst, fcgmk_image, FCGMK_IMAGE_SIZE, &c, NESTURBATOR_BOARD_FC_GMK,
                         (enum nesturbator_region_preference)3, NESTURBATOR_ERR_ARGUMENT);

    /* iNES legacy and NES 2.0 NTSC are both accepted only by explicit board
       selection. The dual-region NES 2.0 form requires explicit NTSC. */
    CHECK_EQ_U64(nesturbator_load_cartridge_board(inst, fcgmk_image, FCGMK_IMAGE_SIZE,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_AUTO),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(machine->mapper.id, 69u);
    CHECK_EQ_U64(machine->cart.chr_size, 131072u);
    CHECK_EQ_U64(machine->cart.prg_ram_size, 0u);
    CHECK_EQ_U64(machine->cart.region, NESTURBATOR_REGION_NTSC);
    make_fcgmk_image(1);
    fcgmk_image[12] = 0u;
    CHECK_EQ_U64(nesturbator_load_cartridge_board(inst, fcgmk_image, FCGMK_IMAGE_SIZE,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_AUTO),
                 NESTURBATOR_OK);
    fcgmk_image[12] = 2u;
    fcgmk_expect_refusal(inst, fcgmk_image, FCGMK_IMAGE_SIZE, &c, NESTURBATOR_BOARD_FC_GMK,
                         NESTURBATOR_REGION_PREFERENCE_AUTO, NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(nesturbator_load_cartridge_board(inst, fcgmk_image, FCGMK_IMAGE_SIZE,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_OK);
    fcgmk_expect_refusal(inst, fcgmk_image, FCGMK_IMAGE_SIZE, &c, NESTURBATOR_BOARD_FC_GMK,
                         NESTURBATOR_REGION_PREFERENCE_PAL, NESTURBATOR_ERR_CARTRIDGE);

    /* Every failure below leaves the currently loaded, selected profile
       byte-for-byte unchanged and does not consume an allocator call. */
    const size_t accepted_size = FCGMK_IMAGE_SIZE;
    make_fcgmk_image(1);
    const struct {
        size_t offset;
        uint8_t value;
    } bad_fields[] = {
        {7u, 0x49u},  /* alternate console */
        {8u, 0x10u},  /* submapper 1 */
        {8u, 0x01u},  /* mapper high bits */
        {9u, 0x0fu},  /* exponent sizing */
        {10u, 0x07u}, /* PRG RAM */
        {10u, 0x70u}, /* PRG NVRAM */
        {11u, 0x07u}, /* CHR RAM */
        {12u, 1u},    /* PAL */
        {12u, 3u},    /* Dendy */
        {12u, 0x80u}, /* reserved timing bits */
        {13u, 1u},    /* console-specific data */
        {14u, 1u},    /* misc ROMs */
        {15u, 1u}     /* expansion device */
    };
    for (size_t i = 0u; i < sizeof bad_fields / sizeof bad_fields[0]; ++i) {
        make_fcgmk_image(1);
        fcgmk_image[bad_fields[i].offset] = bad_fields[i].value;
        allocations = c.allocs;
        fcgmk_expect_refusal(inst, fcgmk_image, accepted_size, &c, NESTURBATOR_BOARD_FC_GMK,
                             NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_CARTRIDGE);
        CHECK_EQ_U64(c.allocs, allocations);
    }
    make_fcgmk_image(0);
    fcgmk_image[6] |= 0x04u; /* trainer */
    allocations = c.allocs;
    fcgmk_expect_refusal(inst, fcgmk_image, accepted_size, &c, NESTURBATOR_BOARD_FC_GMK,
                         NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_CARTRIDGE);
    CHECK_EQ_U64(c.allocs, allocations);
    make_fcgmk_image(0);
    fcgmk_image[6] |= 0x02u; /* battery/NVRAM */
    fcgmk_expect_refusal(inst, fcgmk_image, accepted_size, &c, NESTURBATOR_BOARD_FC_GMK,
                         NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_CARTRIDGE);
    make_fcgmk_image(0);
    fcgmk_image[6] |= 0x08u; /* four-screen */
    fcgmk_expect_refusal(inst, fcgmk_image, accepted_size, &c, NESTURBATOR_BOARD_FC_GMK,
                         NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_CARTRIDGE);
    make_fcgmk_image(0);
    fcgmk_image[4] = 0x0fu; /* wrong PRG geometry */
    fcgmk_expect_refusal(inst, fcgmk_image, accepted_size, &c, NESTURBATOR_BOARD_FC_GMK,
                         NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_CARTRIDGE);
    make_fcgmk_image(0);
    fcgmk_expect_refusal(inst, fcgmk_image, accepted_size - 1u, &c, NESTURBATOR_BOARD_FC_GMK,
                         NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_CARTRIDGE);
    make_fcgmk_image(0);
    fcgmk_expect_refusal(inst, fcgmk_image, accepted_size + 1u, &c, NESTURBATOR_BOARD_FC_GMK,
                         NESTURBATOR_REGION_PREFERENCE_NTSC, NESTURBATOR_ERR_CARTRIDGE);

    c.fail_alloc = 1;
    allocations = c.allocs;
    make_fcgmk_image(0);
    struct nesturbator before;
    memcpy(&before, machine, sizeof before);
    CHECK_EQ_U64(nesturbator_load_cartridge_board(inst, fcgmk_image, FCGMK_IMAGE_SIZE,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_ERR_NO_MEMORY);
    CHECK_EQ_U64(c.allocs, allocations + 1u);
    CHECK(memcmp(&before, machine, sizeof before) == 0);

    /* The same bytes load on the default board at PAL (D-01). */
    make_fcgmk_image(0);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, fcgmk_image, FCGMK_IMAGE_SIZE,
                                                   NESTURBATOR_REGION_PREFERENCE_PAL),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(machine->mapper.board, NESTURBATOR_BOARD_DEFAULT);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_PAL);

    nesturbator_destroy(inst);
}

/* Mapper 69 on both boards: the default board's sizes, RAM and the NTSC
   refusal of the FC-GMK shape (D-01, D-06), and the FC-GMK profile unchanged. */
static void test_m69_admission(void)
{
    static uint8_t image[16u + INES_TRAINER_SIZE + 64u * INES_PRG_BANK + 64u * INES_CHR_BANK];
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
#define M69_OK NESTURBATOR_CART_CHECK_OK
#define M69_RANGE NESTURBATOR_CART_CHECK_MAPPER_RANGE
#define M69_RAM NESTURBATOR_CART_CHECK_PROFILE_RAM
#define M69_BATTERY NESTURBATOR_CART_CHECK_PROFILE_BATTERY
#define M69_PRG NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE
#define M69_CHR NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE
    static const struct {
        const char *label;
        uint8_t nes2, submapper, prg_16k, chr_8k, battery, work_ram, nv_ram, has_trainer;
        enum nesturbator_cartridge_check ntsc, pal;
        uint32_t ram, save;
    } rows[] = {
        /* iNES 1 gets 8 KiB, battery-backed with flag 6 bit 1. */
        {"ines1", 0, 0, 8, 16, 0, 0, 0, 0, M69_OK, M69_OK, 8192u, 0u},
        {"ines1-battery", 0, 0, 8, 16, 1, 0, 0, 0, M69_OK, M69_OK, 8192u, 8192u},
        {"nes2-no-ram", 1, 0, 8, 16, 0, 0, 0, 0, M69_OK, M69_OK, 0u, 0u},
        {"nes2-work", 1, 0, 8, 16, 0, 7, 0, 0, M69_OK, M69_OK, 8192u, 0u},
        {"nes2-battery", 1, 0, 8, 16, 1, 0, 7, 0, M69_OK, M69_OK, 8192u, 8192u},
        {"work-4k", 1, 0, 8, 16, 0, 6, 0, 0, M69_RAM, M69_RAM, 0u, 0u},
        {"work-16k", 1, 0, 8, 16, 0, 8, 0, 0, M69_RAM, M69_RAM, 0u, 0u},
        {"nvram-32k", 1, 0, 8, 16, 1, 0, 9, 0, M69_RAM, M69_RAM, 0u, 0u},
        {"work-and-nvram", 1, 0, 8, 16, 1, 7, 7, 0, M69_RAM, M69_RAM, 0u, 0u},
        {"battery-no-nvram", 1, 0, 8, 16, 1, 0, 0, 0, M69_BATTERY, M69_BATTERY, 0u, 0u},
        {"nvram-no-battery", 1, 0, 8, 16, 0, 0, 7, 0, M69_BATTERY, M69_BATTERY, 0u, 0u},
        /* 256 KiB PRG, 128 KiB CHR and no battery is the FC-GMK shape. */
        {"ines1-gmk-shape", 0, 0, 16, 16, 0, 0, 0, 0, M69_RANGE, M69_OK, 8192u, 0u},
        {"nes2-gmk-shape", 1, 0, 16, 16, 0, 0, 0, 0, M69_RANGE, M69_OK, 0u, 0u},
        {"nes2-gmk-shape-work", 1, 0, 16, 16, 0, 7, 0, 0, M69_RANGE, M69_OK, 8192u, 0u},
        {"ines1-gmk-sizes-battery", 0, 0, 16, 16, 1, 0, 0, 0, M69_OK, M69_OK, 8192u, 8192u},
        {"prg-32k-chr-8k", 0, 0, 2, 1, 0, 0, 0, 0, M69_OK, M69_OK, 8192u, 0u},
        {"prg-128k-chr-256k", 0, 0, 8, 32, 0, 0, 0, 0, M69_OK, M69_OK, 8192u, 0u},
        {"prg-256k-chr-256k", 0, 0, 16, 32, 0, 0, 0, 0, M69_OK, M69_OK, 8192u, 0u},
        {"prg-512k-chr-256k", 0, 0, 32, 32, 0, 0, 0, 0, M69_OK, M69_OK, 8192u, 0u},
        {"prg-16k", 0, 0, 1, 16, 0, 0, 0, 0, M69_PRG, M69_PRG, 0u, 0u},
        {"prg-96k", 0, 0, 6, 16, 0, 0, 0, 0, M69_PRG, M69_PRG, 0u, 0u},
        {"prg-1m", 0, 0, 64, 16, 0, 0, 0, 0, M69_PRG, M69_PRG, 0u, 0u},
        {"chr-24k", 0, 0, 8, 3, 0, 0, 0, 0, M69_CHR, M69_CHR, 0u, 0u},
        {"chr-512k", 0, 0, 8, 64, 0, 0, 0, 0, M69_CHR, M69_CHR, 0u, 0u},
        {"no-chr-rom", 0, 0, 8, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM,
         NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM, 0u, 0u},
        {"sub1", 1, 1, 8, 16, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER,
         NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER, 0u, 0u},
        {"trainer", 0, 0, 8, 16, 0, 0, 0, 1, NESTURBATOR_CART_CHECK_TRAINER,
         NESTURBATOR_CART_CHECK_TRAINER, 0u, 0u},
    };
    /* The FC-GMK board keeps its one shape. */
    static const struct {
        const char *label;
        uint8_t nes2, prg_16k, chr_8k, battery, work_ram, nv_ram;
        enum nesturbator_cartridge_check want;
    } gmk_rows[] = {
        {"gmk-ines1", 0, 16, 16, 0, 0, 0, M69_OK},
        {"gmk-nes2", 1, 16, 16, 0, 0, 0, M69_OK},
        {"gmk-prg-128k", 0, 8, 16, 0, 0, 0, M69_PRG},
        {"gmk-chr-256k", 0, 16, 32, 0, 0, 0, M69_CHR},
        {"gmk-battery", 0, 16, 16, 1, 0, 0, M69_BATTERY},
        {"gmk-work-ram", 1, 16, 16, 0, 7, 0, M69_RAM},
        {"gmk-nvram", 1, 16, 16, 1, 0, 7, M69_BATTERY},
    };
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    if (inst == NULL)
        return;
    for (size_t i = 0u; i < sizeof rows / sizeof rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = 69u,
            .nes2 = rows[i].nes2,
            .submapper = rows[i].submapper,
            .prg_16k = rows[i].prg_16k,
            .chr_8k = rows[i].chr_8k,
            .battery = rows[i].battery,
            .prg_ram_shift = rows[i].work_ram,
            .prg_nvram_shift = rows[i].nv_ram,
            .trainer = rows[i].has_trainer != 0u ? trainer : NULL,
            .reset_vector = 0x8000u,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        CHECK(size != 0u);
        for (int pal = 0; pal < 2; ++pal) {
            /* A NES 2.0 header declares its timing, so a PAL row declares PAL. */
            if (rows[i].nes2 != 0u)
                image[12] = (uint8_t)pal;
            const enum nesturbator_region_preference preference =
                pal != 0 ? NESTURBATOR_REGION_PREFERENCE_PAL : NESTURBATOR_REGION_PREFERENCE_AUTO;
            const enum nesturbator_cartridge_check want = pal != 0 ? rows[i].pal : rows[i].ntsc;
            nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
            CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                           preference,
                                                           NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                         NESTURBATOR_OK);
            if (info.check != (uint32_t)want)
                fprintf(stderr, "mapper 69 row %s pal=%d: check %u\n", rows[i].label, pal,
                        (unsigned)info.check);
            CHECK_EQ_U64(info.check, want);
            CHECK_EQ_U64(info.mapper, 69u);
            CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size, preference),
                         want == M69_OK ? NESTURBATOR_OK : NESTURBATOR_ERR_CARTRIDGE);
            if (want == M69_OK) {
                CHECK_EQ_U64(nesturbator_get_region(inst),
                             pal != 0 ? NESTURBATOR_REGION_PAL : NESTURBATOR_REGION_NTSC);
                CHECK_EQ_U64(inst->mapper.board, NESTURBATOR_BOARD_DEFAULT);
                CHECK_EQ_U64(inst->cart.prg_ram_size, rows[i].ram);
                CHECK_EQ_U64(inst->cart.save_size, rows[i].save);
            }
        }
    }
    /* A dual-region header follows the preference, on either side of the rule. */
    {
        const struct ines_spec spec = {
            .mapper = 69u, .nes2 = 1u, .prg_16k = 16u, .chr_8k = 16u, .reset_vector = 0x8000u};
        const size_t size = ines_build(image, sizeof image, &spec);
        image[12] = 2u;
        CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size,
                                                       NESTURBATOR_REGION_PREFERENCE_NTSC),
                     NESTURBATOR_ERR_CARTRIDGE);
        CHECK_EQ_U64(
            nesturbator_load_cartridge_region(inst, image, size, NESTURBATOR_REGION_PREFERENCE_PAL),
            NESTURBATOR_OK);
    }
    for (size_t i = 0u; i < sizeof gmk_rows / sizeof gmk_rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = 69u,
            .nes2 = gmk_rows[i].nes2,
            .prg_16k = gmk_rows[i].prg_16k,
            .chr_8k = gmk_rows[i].chr_8k,
            .battery = gmk_rows[i].battery,
            .prg_ram_shift = gmk_rows[i].work_ram,
            .prg_nvram_shift = gmk_rows[i].nv_ram,
            .reset_vector = 0x8000u,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        CHECK(size != 0u);
        nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
        CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_FC_GMK,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO,
                                                       NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                     NESTURBATOR_OK);
        if (info.check != (uint32_t)gmk_rows[i].want)
            fprintf(stderr, "mapper 69 row %s: check %u\n", gmk_rows[i].label,
                    (unsigned)info.check);
        CHECK_EQ_U64(info.check, gmk_rows[i].want);
    }
    nesturbator_destroy(inst);
#undef M69_OK
#undef M69_RANGE
#undef M69_RAM
#undef M69_BATTERY
#undef M69_PRG
#undef M69_CHR
}

static void test_nes2_byte15_is_ignored(void)
{
    /* NES 2 byte 15 is the default expansion device; the core has no such device, so any value
       is accepted and the machine, its states and its ROM identity match the byte 15 = 0 image. */
    enum { SIZE = 16 + 16384 + 8192 };
    static const uint8_t values[] = {0x01u, 0x24u, 0x80u, 0xffu};
    uint8_t base[SIZE], image[SIZE];
    region_make_loop_image(base, sizeof base, 0u);
    for (size_t v = 0; v < sizeof values; v++) {
        nesturbator *a = region_new_instance();
        nesturbator *b = region_new_instance();
        nesturbator *r = region_new_instance();
        nesturbator *d = region_new_instance();
        size_t na, nb;
        uint8_t *sa, *sb;
        memcpy(image, base, sizeof image);
        image[15] = values[v];
        CHECK_EQ_U64(nesturbator_load_cartridge(a, base, sizeof base), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_cartridge(b, image, sizeof image), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_cartridge_region(r, image, sizeof image,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_cartridge_board(d, image, sizeof image,
                                                      NESTURBATOR_BOARD_DEFAULT,
                                                      NESTURBATOR_REGION_PREFERENCE_NTSC),
                     NESTURBATOR_OK);
        uf_same_frames(a, b, 4u);
        na = nesturbator_state_size(a);
        nb = nesturbator_state_size(b);
        CHECK_EQ_U64(na, nb);
        sa = malloc(na);
        sb = malloc(nb);
        CHECK(sa != NULL && sb != NULL);
        if (sa != NULL && sb != NULL) {
            CHECK_EQ_U64(nesturbator_save_state(a, sa, na), NESTURBATOR_OK);
            CHECK_EQ_U64(nesturbator_save_state(b, sb, nb), NESTURBATOR_OK);
            CHECK(memcmp(sa, sb, na) == 0);
            CHECK_EQ_U64(nesturbator_load_state(b, sa, na), NESTURBATOR_OK);
            CHECK_EQ_U64(nesturbator_load_state(a, sb, nb), NESTURBATOR_OK);
        }
        free(sa);
        free(sb);
        nesturbator_destroy(a);
        nesturbator_destroy(b);
        nesturbator_destroy(r);
        nesturbator_destroy(d);
    }
    {
        /* Bytes 13 and 14 and iNES 1 stay refused. */
        nesturbator *inst = region_new_instance();
        memcpy(image, base, sizeof image);
        image[13] = 1u;
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, sizeof image),
                     NESTURBATOR_ERR_CARTRIDGE);
        image[15] = 1u;
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, sizeof image),
                     NESTURBATOR_ERR_CARTRIDGE);
        memcpy(image, base, sizeof image);
        image[14] = 1u;
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, sizeof image),
                     NESTURBATOR_ERR_CARTRIDGE);
        make_image(image, sizeof image, 0, 0);
        image[15] = 1u;
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, sizeof image),
                     NESTURBATOR_ERR_CARTRIDGE);
        nesturbator_destroy(inst);
    }
}

/* Mapper 71: the accepted shapes, at both timings, and each refusal by its own
   cause. */
static void test_m71_admission(void)
{
    static uint8_t image[16u + 32u * INES_PRG_BANK + INES_CHR_BANK];
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
    static const struct {
        const char *label;
        uint8_t nes2, submapper, prg_16k, chr_8k, battery, work_ram, has_trainer;
        enum nesturbator_cartridge_check want;
    } rows[] = {
        {"ines1-32k", 0u, 0u, 2u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {"ines1-256k", 0u, 0u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {"nes2-sub0", 1u, 0u, 8u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {"nes2-sub1", 1u, 1u, 8u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {"sub2", 1u, 2u, 8u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {"trainer", 0u, 0u, 8u, 0u, 0u, 0u, 1u, NESTURBATOR_CART_CHECK_TRAINER},
        {"battery", 0u, 0u, 8u, 0u, 1u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {"work-ram", 1u, 0u, 8u, 0u, 0u, 7u, 0u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {"chr-rom", 0u, 0u, 8u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {"prg-16k", 0u, 0u, 1u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {"prg-96k", 0u, 0u, 6u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {"prg-512k", 0u, 0u, 32u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
    };
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    if (inst == NULL)
        return;
    for (size_t i = 0u; i < sizeof rows / sizeof rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = 71u,
            .nes2 = rows[i].nes2,
            .submapper = rows[i].submapper,
            .prg_16k = rows[i].prg_16k,
            .chr_8k = rows[i].chr_8k,
            .battery = rows[i].battery,
            .prg_ram_shift = rows[i].work_ram,
            .trainer = rows[i].has_trainer != 0u ? trainer : NULL,
            .reset_vector = 0x8000u,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        CHECK(size != 0u);
        for (int pal = 0; pal < 2; ++pal) {
            /* A NES 2.0 header declares its timing, and a PAL request against an NTSC
               declaration is a region conflict before any board check. */
            if (rows[i].nes2 != 0u)
                image[12] = (uint8_t)pal;
            const enum nesturbator_region_preference preference =
                pal != 0 ? NESTURBATOR_REGION_PREFERENCE_PAL : NESTURBATOR_REGION_PREFERENCE_AUTO;
            const int ok = rows[i].want == NESTURBATOR_CART_CHECK_OK;
            nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
            CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                           preference,
                                                           NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                         NESTURBATOR_OK);
            if (info.check != (uint32_t)rows[i].want)
                fprintf(stderr, "mapper 71 row %s pal=%d: check %u\n", rows[i].label, pal,
                        (unsigned)info.check);
            CHECK_EQ_U64(info.check, rows[i].want);
            CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size, preference),
                         ok ? NESTURBATOR_OK : NESTURBATOR_ERR_CARTRIDGE);
            if (ok)
                CHECK_EQ_U64(nesturbator_get_region(inst),
                             pal != 0 ? NESTURBATOR_REGION_PAL : NESTURBATOR_REGION_NTSC);
        }
    }
    nesturbator_destroy(inst);
}

/* Mapper 118: the MMC3 shapes less CHR above 128 KiB and CHR RAM, submapper 0
   only and no trainer, at both timings. */
static void test_m118_admission(void)
{
    static uint8_t image[16u + INES_TRAINER_SIZE + 64u * INES_PRG_BANK + 32u * INES_CHR_BANK];
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
    static const struct {
        const char *label;
        uint8_t nes2, submapper, prg_16k, chr_8k, battery, work_ram, nv_ram, has_trainer;
        enum nesturbator_cartridge_check want;
        uint16_t ram, save; /* bytes of PRG RAM and of its battery span */
    } rows[] = {
        {"ines1", 0u, 0u, 8u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK, 8192u, 0u},
        {"ines1-battery", 0u, 0u, 8u, 16u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK, 8192u, 8192u},
        {"prg-32k-chr-8k", 0u, 0u, 2u, 1u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK, 8192u, 0u},
        {"prg-512k", 0u, 0u, 32u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK, 8192u, 0u},
        {"nes2-no-ram", 1u, 0u, 8u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK, 0u, 0u},
        {"nes2-work", 1u, 0u, 8u, 16u, 0u, 7u, 0u, 0u, NESTURBATOR_CART_CHECK_OK, 8192u, 0u},
        {"nes2-battery", 1u, 0u, 8u, 16u, 1u, 0u, 7u, 0u, NESTURBATOR_CART_CHECK_OK, 8192u, 8192u},
        {"sub1", 1u, 1u, 8u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER, 0u, 0u},
        {"sub4", 1u, 4u, 8u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER, 0u, 0u},
        {"trainer", 0u, 0u, 8u, 16u, 0u, 0u, 0u, 1u, NESTURBATOR_CART_CHECK_TRAINER, 0u, 0u},
        {"chr-ram", 0u, 0u, 8u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM, 0u, 0u},
        {"chr-256k", 0u, 0u, 8u, 32u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE, 0u,
         0u},
        {"chr-24k", 0u, 0u, 8u, 3u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE, 0u,
         0u},
        {"prg-16k", 0u, 0u, 1u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE, 0u,
         0u},
        {"prg-96k", 0u, 0u, 6u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE, 0u,
         0u},
        {"prg-1m", 0u, 0u, 64u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE, 0u,
         0u},
        {"ram-16k", 1u, 0u, 8u, 16u, 0u, 8u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_RAM, 0u, 0u},
        {"work-and-nv", 1u, 0u, 8u, 16u, 1u, 7u, 7u, 0u, NESTURBATOR_CART_CHECK_PROFILE_RAM, 0u,
         0u},
        {"battery-no-nvram", 1u, 0u, 8u, 16u, 1u, 7u, 0u, 0u,
         NESTURBATOR_CART_CHECK_PROFILE_BATTERY, 0u, 0u},
    };
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    if (inst == NULL)
        return;
    for (size_t i = 0u; i < sizeof rows / sizeof rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = 118u,
            .nes2 = rows[i].nes2,
            .submapper = rows[i].submapper,
            .prg_16k = rows[i].prg_16k,
            .chr_8k = rows[i].chr_8k,
            .battery = rows[i].battery,
            .prg_ram_shift = rows[i].work_ram,
            .prg_nvram_shift = rows[i].nv_ram,
            .trainer = rows[i].has_trainer != 0u ? trainer : NULL,
            .reset_vector = 0x8000u,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        CHECK(size != 0u);
        for (int pal = 0; pal < 2; ++pal) {
            /* A NES 2.0 header declares its timing, so a PAL row declares PAL. */
            if (rows[i].nes2 != 0u)
                image[12] = (uint8_t)pal;
            const enum nesturbator_region_preference preference =
                pal != 0 ? NESTURBATOR_REGION_PREFERENCE_PAL : NESTURBATOR_REGION_PREFERENCE_AUTO;
            const int ok = rows[i].want == NESTURBATOR_CART_CHECK_OK;
            nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
            CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                           preference,
                                                           NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                         NESTURBATOR_OK);
            if (info.check != (uint32_t)rows[i].want)
                fprintf(stderr, "mapper 118 row %s pal=%d: check %u\n", rows[i].label, pal,
                        (unsigned)info.check);
            CHECK_EQ_U64(info.check, rows[i].want);
            CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size, preference),
                         ok ? NESTURBATOR_OK : NESTURBATOR_ERR_CARTRIDGE);
            if (ok) {
                CHECK_EQ_U64(nesturbator_get_region(inst),
                             pal != 0 ? NESTURBATOR_REGION_PAL : NESTURBATOR_REGION_NTSC);
                CHECK_EQ_U64(inst->cart.prg_ram_size, rows[i].ram);
                CHECK_EQ_U64(inst->cart.save_size, rows[i].save);
            }
        }
    }
    nesturbator_destroy(inst);
}

/* The MMC3 multicarts take one shape: submapper 0, 256 KiB of PRG ROM and of
   CHR ROM, no RAM of any kind, no battery and no trainer. Mapper 37 is admitted
   at both timings; mapper 47 has no PAL admission (D-03), so its good rows
   expect the PAL-board cause under PAL. */
static void test_multicart_admission(uint16_t mapper, int pal_admitted)
{
    static uint8_t image[16u + INES_TRAINER_SIZE + 32u * INES_PRG_BANK + 64u * INES_CHR_BANK];
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
    static const struct {
        const char *label;
        uint8_t nes2, submapper, prg_16k, chr_8k, battery, work_ram, nv_ram, has_trainer;
        enum nesturbator_cartridge_check want;
    } rows[] = {
        {"ines1", 0u, 0u, 16u, 32u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {"nes2", 1u, 0u, 16u, 32u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_OK},
        {"sub1", 1u, 1u, 16u, 32u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {"prg-128k", 0u, 0u, 8u, 32u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {"prg-512k", 0u, 0u, 32u, 32u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {"chr-128k", 0u, 0u, 16u, 16u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {"chr-512k", 0u, 0u, 16u, 64u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {"chr-ram", 0u, 0u, 16u, 0u, 0u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {"battery", 0u, 0u, 16u, 32u, 1u, 0u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {"work-ram", 1u, 0u, 16u, 32u, 0u, 7u, 0u, 0u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {"nvram", 1u, 0u, 16u, 32u, 0u, 0u, 7u, 0u, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {"trainer", 0u, 0u, 16u, 32u, 0u, 0u, 0u, 1u, NESTURBATOR_CART_CHECK_TRAINER},
    };
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    if (inst == NULL)
        return;
    for (size_t i = 0u; i < sizeof rows / sizeof rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = mapper,
            .nes2 = rows[i].nes2,
            .submapper = rows[i].submapper,
            .prg_16k = rows[i].prg_16k,
            .chr_8k = rows[i].chr_8k,
            .battery = rows[i].battery,
            .prg_ram_shift = rows[i].work_ram,
            .prg_nvram_shift = rows[i].nv_ram,
            .trainer = rows[i].has_trainer != 0u ? trainer : NULL,
            .reset_vector = 0x8000u,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        CHECK(size != 0u);
        for (int pal = 0; pal < 2; ++pal) {
            /* A NES 2.0 header declares its timing, so a PAL row declares PAL. */
            if (rows[i].nes2 != 0u)
                image[12] = (uint8_t)pal;
            const enum nesturbator_region_preference preference =
                pal != 0 ? NESTURBATOR_REGION_PREFERENCE_PAL : NESTURBATOR_REGION_PREFERENCE_AUTO;
            /* The board's own checks come before the PAL list. */
            const enum nesturbator_cartridge_check want =
                rows[i].want == NESTURBATOR_CART_CHECK_OK && pal != 0 && !pal_admitted
                    ? NESTURBATOR_CART_CHECK_PAL_BOARD
                    : rows[i].want;
            const int ok = want == NESTURBATOR_CART_CHECK_OK;
            nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
            CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                           preference,
                                                           NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                         NESTURBATOR_OK);
            if (info.check != (uint32_t)want)
                fprintf(stderr, "mapper %u row %s pal=%d: check %u\n", (unsigned)mapper,
                        rows[i].label, pal, (unsigned)info.check);
            CHECK_EQ_U64(info.check, want);
            CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size, preference),
                         ok ? NESTURBATOR_OK : NESTURBATOR_ERR_CARTRIDGE);
            if (ok) {
                CHECK_EQ_U64(nesturbator_get_region(inst),
                             pal != 0 ? NESTURBATOR_REGION_PAL : NESTURBATOR_REGION_NTSC);
                CHECK_EQ_U64(inst->cart.prg_ram_size, 0u);
                CHECK_EQ_U64(inst->cart.save_size, 0u);
            }
        }
    }
    nesturbator_destroy(inst);
}

/* Mapper 119, TQROM: CHR ROM of 8 to 64 KiB and 8 KiB of CHR RAM beside it,
   PRG of 32 to 512 KiB, submapper 0, no PRG RAM, battery or trainer, at both
   timings. An iNES 1 header implies the CHR RAM; a NES 2.0 header declares it. */
static void test_m119_admission(void)
{
    static uint8_t image[16u + INES_TRAINER_SIZE + 64u * INES_PRG_BANK + 16u * INES_CHR_BANK];
    static const uint8_t trainer[INES_TRAINER_SIZE] = {0x6du};
    static const struct {
        const char *label;
        uint8_t nes2, submapper, prg_16k, chr_8k, chr_ram, chr_nv, battery, work_ram, nv_ram;
        uint8_t has_trainer;
        enum nesturbator_cartridge_check want;
    } rows[] = {
        {"ines1", 0, 0, 8, 8, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_OK},
        {"nes2", 1, 0, 8, 8, 7, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_OK},
        {"prg-32k-chr-8k", 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_OK},
        {"prg-512k", 1, 0, 32, 8, 7, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_OK},
        {"nes2-no-chr-ram", 1, 0, 8, 8, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM},
        {"chr-ram-4k", 1, 0, 8, 8, 6, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_CHR_RAM_SHAPE},
        {"chr-ram-16k", 1, 0, 8, 8, 8, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_CHR_RAM_SHAPE},
        {"chr-nvram", 1, 0, 8, 8, 7, 7, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {"sub1", 1, 1, 8, 8, 7, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER},
        {"trainer", 0, 0, 8, 8, 0, 0, 0, 0, 0, 1, NESTURBATOR_CART_CHECK_TRAINER},
        {"battery", 0, 0, 8, 8, 0, 0, 1, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_BATTERY},
        {"work-ram", 1, 0, 8, 8, 7, 0, 0, 7, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {"nvram", 1, 0, 8, 8, 7, 0, 0, 0, 7, 0, NESTURBATOR_CART_CHECK_PROFILE_RAM},
        {"prg-16k", 0, 0, 1, 8, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {"prg-96k", 0, 0, 6, 8, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {"prg-1m", 0, 0, 64, 8, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE},
        {"chr-128k", 0, 0, 8, 16, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {"chr-24k", 0, 0, 8, 3, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        {"no-chr-rom", 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
        /* The fuzz corpus image mapper-119: the size is named before the CHR RAM. */
        {"corpus", 1, 0, 8, 16, 0, 0, 0, 0, 0, 0, NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE},
    };
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    if (inst == NULL)
        return;
    for (size_t i = 0u; i < sizeof rows / sizeof rows[0]; ++i) {
        const struct ines_spec spec = {
            .mapper = 119u,
            .nes2 = rows[i].nes2,
            .submapper = rows[i].submapper,
            .prg_16k = rows[i].prg_16k,
            .chr_8k = rows[i].chr_8k,
            .battery = rows[i].battery,
            .prg_ram_shift = rows[i].work_ram,
            .prg_nvram_shift = rows[i].nv_ram,
            .chr_ram_shift = rows[i].chr_ram,
            .chr_nvram_shift = rows[i].chr_nv,
            .trainer = rows[i].has_trainer != 0u ? trainer : NULL,
            .reset_vector = 0x8000u,
        };
        const size_t size = ines_build(image, sizeof image, &spec);
        CHECK(size != 0u);
        for (int pal = 0; pal < 2; ++pal) {
            /* A NES 2.0 header declares its timing, so a PAL row declares PAL. */
            if (rows[i].nes2 != 0u)
                image[12] = (uint8_t)pal;
            const enum nesturbator_region_preference preference =
                pal != 0 ? NESTURBATOR_REGION_PREFERENCE_PAL : NESTURBATOR_REGION_PREFERENCE_AUTO;
            const int ok = rows[i].want == NESTURBATOR_CART_CHECK_OK;
            nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
            CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                           preference,
                                                           NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                         NESTURBATOR_OK);
            if (info.check != (uint32_t)rows[i].want)
                fprintf(stderr, "mapper 119 row %s pal=%d: check %u\n", rows[i].label, pal,
                        (unsigned)info.check);
            CHECK_EQ_U64(info.check, rows[i].want);
            CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, size, preference),
                         ok ? NESTURBATOR_OK : NESTURBATOR_ERR_CARTRIDGE);
            if (ok) {
                CHECK_EQ_U64(nesturbator_get_region(inst),
                             pal != 0 ? NESTURBATOR_REGION_PAL : NESTURBATOR_REGION_NTSC);
                CHECK_EQ_U64(inst->cart.chr_size, (size_t)rows[i].chr_8k * INES_CHR_BANK);
                CHECK_EQ_U64(inst->cart.chr_ram_size, 8192u);
                CHECK_EQ_U64(inst->cart.chr_is_ram, 0u);
                CHECK_EQ_U64(inst->cart.prg_ram_size, 0u);
                CHECK_EQ_U64(inst->cart.save_size, 0u);
            }
        }
    }
    /* CHR RAM beside CHR ROM stays refused on every other board. */
    {
        const struct ines_spec spec = {.mapper = 4u,
                                       .nes2 = 1u,
                                       .prg_16k = 8u,
                                       .chr_8k = 8u,
                                       .chr_ram_shift = 7u,
                                       .reset_vector = 0x8000u};
        const size_t size = ines_build(image, sizeof image, &spec);
        nesturbator_cartridge_check_info info = {.size = (uint32_t)sizeof info};
        CHECK_EQ_U64(nesturbator_check_cartridge_image(image, size, NESTURBATOR_BOARD_DEFAULT,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO,
                                                       NESTURBATOR_LOAD_MODE_REGIONAL, &info),
                     NESTURBATOR_OK);
        CHECK_EQ_U64(info.check, NESTURBATOR_CART_CHECK_CHR_RAM_SHAPE);
    }
    nesturbator_destroy(inst);
}

int main(void)
{
    test_formats_and_lifetime();
    test_reject_before_allocation();
    test_32k_reset_vector_comes_from_upper_prg_bank();
    test_trainer_is_visible_through_cpu_bus();
    test_trainerless_ram_stays_unmapped();
    test_unboarded_id_leaves_instance();
    test_nes2_chr_ram_nrom_loads();
    test_board_profiles();
    test_mmc1_rows();
    test_mmc1_ines1_sizes();
    test_mmc3_rows();
    test_board_switch_matches_profiles();
    test_region_api_tracer_and_refusal();
    test_region_metadata_and_preferences();
    test_regional_failure_keeps_battery_span();
    test_unload_equals_fresh();
    test_fcgmk_explicit_admission();
    test_nes2_byte15_is_ignored();
    test_m71_admission();
    test_m118_admission();
    test_multicart_admission(37u, 1);
    test_multicart_admission(47u, 0);
    test_m119_admission();
    test_m69_admission();
    CHECK_DONE();
}
