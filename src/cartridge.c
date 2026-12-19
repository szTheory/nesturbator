/* Cartridge ownership, validation and board choice. */
#include <string.h>
#include <stdint.h>

#include "internal.h"

#define NESTURBATOR_CART_MAX_SIZE (64u * 1024u * 1024u)

/* MMC1 profile limits (D-08): NESdev Wiki "MMC1" and "SxROM". */
#define MMC1_PRG_MIN 32768u
#define MMC1_PRG_MAX 524288u
#define MMC1_PRG_FOR_32K_RAM 262144u /* PRG above this is SUROM-sized: 32 KiB of RAM */
#define MMC1_CHR_MIN 8192u
#define MMC1_CHR_MAX 131072u
#define MMC1_RAM_UNIT 8192u
#define MMC1_RAM_MAX 32768u
#define TRAINER_RAM_SIZE 8192u

struct cartridge_layout {
    size_t prg_size;
    size_t chr_size;
    size_t trainer_size;
    size_t ram_work; /* volatile PRG RAM, V */
    size_t ram_nv;   /* battery PRG RAM, N */
    size_t chr_nv;
    int battery;
    int chr_is_ram;
    enum nesturbator_region region;
};

/* The PAL allowlist. Punch-Out!! (MMC2, mapper 9) is admitted with submapper 0
   only; its 128 KiB PRG and 128 KiB CHR geometry is enforced by board_profile_ok,
   not by this list (NESdev Wiki "MMC2", HWP.15). MMC5 (mapper 5) is admitted
   the same way: board_profile_ok enforces its PRG/CHR and PRG RAM profile
   before this gate, so PAL admission is profile-bound, not blanket. */
static int pal_board_allowed(uint16_t mapper, uint8_t submapper)
{
    switch (mapper) {
    case 0u:
    case 1u:
    case 4u:
    case 5u:
    case 7u:
    case 9u:
        return submapper == 0u;
    case 2u:
    case 3u:
        return submapper <= 1u;
    default:
        return 0;
    }
}

static int is_pow2(size_t n)
{
    return n != 0u && (n & (n - 1u)) == 0u;
}

static int checked_add(size_t a, size_t b, size_t *out)
{
    if (b > SIZE_MAX - a)
        return 0;
    *out = a + b;
    return 1;
}

static int checked_mul(size_t a, size_t b, size_t *out)
{
    if (a != 0u && b > SIZE_MAX / a)
        return 0;
    *out = a * b;
    return 1;
}

static int nes2_rom_size(uint8_t low, uint8_t high, size_t unit, size_t *out)
{
    if (high != 0x0fu) {
        size_t count = (size_t)low | ((size_t)high << 8);
        return checked_mul(count, unit, out);
    }
    unsigned exponent = low >> 2;
    unsigned multiplier = low & 3u;
    if (exponent >= sizeof(size_t) * 8u)
        return 0;
    size_t base = (size_t)1u << exponent;
    return checked_mul(base, (size_t)(multiplier * 2u + 1u), out);
}

static int nes2_ram_size(uint8_t shift, size_t *out)
{
    if (shift == 0u) {
        *out = 0u;
        return 1;
    }
    if (shift > 15u)
        return 0;
    *out = (size_t)64u << shift;
    return 1;
}

/* The accepted shapes of each board (BOARD-01): submapper range, PRG size and
   CHR kind. Every other id has no row and is refused. */
static int board_profile_ok(uint16_t mapper, uint8_t submapper, size_t prg_size, size_t chr_size,
                            int chr_is_ram, size_t ram_work, size_t ram_nv, size_t chr_nv,
                            int battery)
{
    const int chr_8k_ok = chr_is_ram || chr_size == 8192u;
    const int no_ram = !battery && ram_work == 0u && ram_nv == 0u && chr_nv == 0u;
    /* Boards without RAM rows keep refusing the battery bit and every RAM size. */
    if (mapper != 1u && mapper != 4u && mapper != 5u && !no_ram)
        return 0;
    switch (mapper) {
    case 0u:
        return chr_8k_ok && submapper == 0u && (prg_size == 16384u || prg_size == 32768u);
    case 2u:
        /* UxROM: up to 4 MiB of PRG in 16 KiB banks. */
        return chr_8k_ok && submapper <= 2u && prg_size != 0u && prg_size % 16384u == 0u &&
               prg_size <= 4194304u;
    case 3u:
        /* CNROM: 16 or 32 KiB PRG and 8, 16 or 32 KiB of CHR ROM, never CHR RAM. */
        return !chr_is_ram && submapper <= 2u && (prg_size == 16384u || prg_size == 32768u) &&
               (chr_size == 8192u || chr_size == 16384u || chr_size == 32768u);
    case 7u:
        /* AxROM: 32 to 256 KiB of PRG in 32 KiB banks and 8 KiB of CHR RAM. */
        return chr_is_ram && submapper <= 2u && prg_size >= 32768u && prg_size <= 262144u &&
               prg_size % 32768u == 0u;
    case 9u:
        /* This port admits iNES 1 or NES 2-format mapper 9/submapper 0, with 128 KiB
           each of PRG and CHR ROM; all RAM forms are refused above. */
        return submapper == 0u && !chr_is_ram && prg_size == 131072u && chr_size == 131072u;
    case 69u:
        return submapper == 0u && !chr_is_ram && prg_size == 262144u && chr_size == 131072u;
    case 1u: {
        /* MMC1: 32 to 512 KiB of PRG (512 KiB only with 8 KiB of CHR), 8 to
           128 KiB of CHR ROM or 8 KiB of CHR RAM, and 0, 8, 16 or 32 KiB of
           PRG RAM in total, work first (D-08; research C5 refuses 24 KiB). */
        const size_t ram_total = ram_work + ram_nv;
        if (submapper != 0u && !(submapper == 5u && prg_size == MMC1_PRG_MIN))
            return 0;
        if (!is_pow2(prg_size) || prg_size < MMC1_PRG_MIN || prg_size > MMC1_PRG_MAX)
            return 0;
        if (prg_size == MMC1_PRG_MAX && !chr_8k_ok)
            return 0;
        if (!chr_is_ram &&
            (!is_pow2(chr_size) || chr_size < MMC1_CHR_MIN || chr_size > MMC1_CHR_MAX))
            return 0;
        if (chr_nv != 0u)
            return 0;
        if (ram_work % MMC1_RAM_UNIT != 0u || ram_nv % MMC1_RAM_UNIT != 0u ||
            ram_work > MMC1_RAM_MAX || ram_nv > MMC1_RAM_MAX)
            return 0;
        if (ram_total != 0u && !is_pow2(ram_total))
            return 0;
        if (ram_total > MMC1_RAM_MAX || (ram_total > MMC1_RAM_UNIT && !chr_8k_ok))
            return 0;
        return battery == (ram_nv != 0u);
    }
    case 4u: {
        /* MMC3: Sharp (submapper 0) or NEC (submapper 4); 16 to 512 KiB of PRG,
           8 to 256 KiB of CHR ROM or 8 KiB of CHR RAM, and no PRG RAM or exactly
           8 KiB of it, work or battery-backed (D-12). NESdev Wiki "MMC3" and
           "NES 2 submappers". */
        if (submapper != 0u && submapper != 4u)
            return 0;
        if (!is_pow2(prg_size) || prg_size < 16384u || prg_size > 524288u)
            return 0;
        if (!chr_is_ram && (!is_pow2(chr_size) || chr_size < 8192u || chr_size > 262144u))
            return 0;
        if (chr_nv != 0u)
            return 0;
        if (!((ram_work == 0u && ram_nv == 0u) || (ram_work == 8192u && ram_nv == 0u) ||
              (ram_work == 0u && ram_nv == 8192u)))
            return 0;
        return battery == (ram_nv != 0u);
    }
    case 5u: {
        /* MMC5: iNES 1 or NES 2 format submapper 0; CHR ROM only; PRG a nonzero
           multiple of 8 KiB up to 2 MiB; CHR a nonzero multiple of 1 KiB up to
           1 MiB; PRG RAM none or exactly 8 KiB, work or battery-backed. The
           loader seeds 8 KiB for an iNES 1 image, which cannot declare it.
           NESdev Wiki "MMC5". */
        if (submapper != 0u || chr_is_ram || chr_nv != 0u)
            return 0;
        if (prg_size == 0u || prg_size % 8192u != 0u || prg_size > 2097152u)
            return 0;
        if (chr_size == 0u || chr_size % 1024u != 0u || chr_size > 1048576u)
            return 0;
        if (!((ram_work == 0u && ram_nv == 0u) || (ram_work == 8192u && ram_nv == 0u) ||
              (ram_work == 0u && ram_nv == 8192u)))
            return 0;
        return battery == (ram_nv != 0u);
    }
    default:
        return 0;
    }
}

static int validate_image(const uint8_t *image, size_t size, struct cartridge_layout *layout,
                          int regional, enum nesturbator_region_preference preference,
                          enum nesturbator_board board)
{
    size_t total;
    int nes2;
    uint16_t mapper;
    uint8_t submapper = 0u;
    struct nesturbator__mapper_ops probe;
    const int fc_gmk = board == NESTURBATOR_BOARD_FC_GMK;
    const enum nesturbator_region requested = preference == NESTURBATOR_REGION_PREFERENCE_PAL
                                                  ? NESTURBATOR_REGION_PAL
                                                  : NESTURBATOR_REGION_NTSC;
    if (size < 16u || size > NESTURBATOR_CART_MAX_SIZE || image[0] != 'N' || image[1] != 'E' ||
        image[2] != 'S' || image[3] != 0x1au)
        return 0;
    /* iNES v1 and NES v2 header/layout rules are documented by NESdev. [HWP 14] */
    nes2 = (image[7] & 0x0cu) == 0x08u;
    if ((image[7] & 0x0cu) == 0x04u || (image[7] & 0x0cu) == 0x0cu)
        return 0;
    if ((image[6] & 0x08u) != 0u || (!fc_gmk && (image[7] & 0xf0u) != 0u))
        return 0;
    layout->trainer_size = (image[6] & 4u) != 0u ? 512u : 0u;
    layout->chr_is_ram = 0;
    mapper = (uint16_t)((image[6] >> 4) | (image[7] & 0xf0u));
    if (nes2) {
        size_t prg_ram, prg_nvram, chr_ram, chr_nvram;
        mapper = (uint16_t)(mapper | ((image[8] & 0x0fu) << 8));
        submapper = (uint8_t)(image[8] >> 4);
        if ((image[7] & 3u) != 0u || image[13] != 0u || image[14] != 0u ||
            (regional ? (image[12] & 0xfcu) != 0u : image[12] != 0u))
            return 0;
        /* NES 2 byte 15 is the default expansion device (NESdev Wiki, NES 2 page). The core
           models no expansion-port device, so any value is accepted and ignored; the FC-GMK
           profile still needs a clean header. */
        if (fc_gmk && (image[9] != 0u || image[15] != 0u ||
                       (image[12] == 2u && preference != NESTURBATOR_REGION_PREFERENCE_NTSC)))
            return 0;
        if (regional) {
            const uint8_t timing = image[12] & 3u;
            if (timing == 3u)
                return 0;
            if (timing < 2u) {
                const enum nesturbator_region declared =
                    timing == 0u ? NESTURBATOR_REGION_NTSC : NESTURBATOR_REGION_PAL;
                if (preference != NESTURBATOR_REGION_PREFERENCE_AUTO && declared != requested)
                    return 0;
                layout->region = declared;
            } else {
                layout->region = requested;
            }
        } else {
            layout->region = NESTURBATOR_REGION_NTSC;
        }
        if (!nes2_rom_size(image[4], image[9] & 0x0fu, 16384u, &layout->prg_size) ||
            !nes2_rom_size(image[5], image[9] >> 4, 8192u, &layout->chr_size) ||
            !nes2_ram_size(image[10] & 0x0fu, &prg_ram) ||
            !nes2_ram_size(image[10] >> 4, &prg_nvram) ||
            !nes2_ram_size(image[11] & 0x0fu, &chr_ram) ||
            !nes2_ram_size(image[11] >> 4, &chr_nvram))
            return 0;
        layout->ram_work = prg_ram;
        layout->ram_nv = prg_nvram;
        layout->chr_nv = chr_nvram;
        if (layout->chr_size == 0u && chr_ram == 8192u)
            layout->chr_is_ram = 1;
        else if (chr_ram != 0u)
            return 0;
    } else {
        if ((image[7] & 3u) != 0u)
            return 0;
        for (size_t i = 8u; i < 16u; ++i)
            if (image[i] != 0u)
                return 0;
        if (!checked_mul(image[4], 16384u, &layout->prg_size) ||
            !checked_mul(image[5], 8192u, &layout->chr_size))
            return 0;
        if (image[5] == 0u)
            layout->chr_is_ram = 1;
        layout->region = regional ? requested : NESTURBATOR_REGION_NTSC;
        /* D-07: iNES 1 gives MMC1 8 KiB of RAM, or 32 KiB above 256 KiB of PRG,
           all of it battery-backed when the battery bit is set. */
        if (mapper == 1u) {
            size_t ram = layout->prg_size > MMC1_PRG_FOR_32K_RAM ? MMC1_RAM_MAX : MMC1_RAM_UNIT;
            if ((image[6] & 2u) != 0u)
                layout->ram_nv = ram;
            else
                layout->ram_work = ram;
        }
        /* D-12: iNES 1 gives MMC3 8 KiB of RAM, battery-backed with the battery bit. */
        if (mapper == 4u) {
            if ((image[6] & 2u) != 0u)
                layout->ram_nv = 8192u;
            else
                layout->ram_work = 8192u;
        }
        /* An iNES 1 header cannot declare PRG RAM, so mapper 5 gets 8 KiB of
           it, battery-backed with the battery bit, as mappers 1 and 4 do. */
        if (mapper == 5u) {
            if ((image[6] & 2u) != 0u)
                layout->ram_nv = 8192u;
            else
                layout->ram_work = 8192u;
        }
    }
    layout->battery = (image[6] & 2u) != 0u;
    if (fc_gmk && (mapper != 69u || layout->region != NESTURBATOR_REGION_NTSC))
        return 0;
    if ((mapper == 5u || mapper == 9u || mapper == 69u) && layout->trainer_size != 0u)
        return 0;
    if (!board_profile_ok(mapper, submapper, layout->prg_size, layout->chr_size, layout->chr_is_ram,
                          layout->ram_work, layout->ram_nv, layout->chr_nv, layout->battery))
        return 0;
    if (layout->region == NESTURBATOR_REGION_PAL && !pal_board_allowed(mapper, submapper))
        return 0;
    if (!checked_add(16u, layout->trainer_size, &total) ||
        !checked_add(total, layout->prg_size, &total) ||
        !checked_add(total, layout->chr_size, &total) || total != size)
        return 0;
    /* Probe the board switch before anything is allocated, so an image whose
       mapper has no board leaves the instance as it was (D-10). */
    if (!nesturbator__mapper_ops_for(mapper, (uint8_t)board, &probe))
        return 0;
    return 1;
}

void nesturbator_unload_cartridge(nesturbator *inst)
{
    if (inst == NULL) {
        return;
    }
    if (inst->cart.bytes != NULL) {
        inst->allocator.free(inst->allocator.user, inst->cart.bytes, inst->cart.size);
    }
    memset(&inst->cart, 0, sizeof inst->cart);
    /* The cheat table belongs to the cartridge it was written for. */
    inst->cheat_count = 0u;
    nesturbator__power_on_no_cartridge(inst);
}

/* The only place a board is chosen; each board adds a case. validate_image
   probes it before allocating (D-10). */
int nesturbator__mapper_ops_for(uint16_t id, uint8_t board, struct nesturbator__mapper_ops *out)
{
    if (board == NESTURBATOR_BOARD_FC_GMK && id == 69u) {
        nesturbator__mapper_fc_gmk_ops(out);
        return 1;
    }
    if (board != NESTURBATOR_BOARD_DEFAULT)
        return 0;
    switch (id) {
    case 0u:
        nesturbator__mapper_nrom_ops(out);
        return 1;
    case 1u:
        nesturbator__mapper_mmc1_ops(out);
        return 1;
    case 2u:
        nesturbator__mapper_uxrom_ops(out);
        return 1;
    case 3u:
        nesturbator__mapper_cnrom_ops(out);
        return 1;
    case 4u:
        nesturbator__mapper_mmc3_ops(out);
        return 1;
    case 5u:
        nesturbator__mapper_mmc5_ops(out);
        return 1;
    case 7u:
        nesturbator__mapper_axrom_ops(out);
        return 1;
    case 9u:
        nesturbator__mapper_mmc2_ops(out);
        return 1;
    default:
        return 0;
    }
}

/* A state load calls this too, because the pages are derived and never
   serialised (ARCHITECTURE section 6). */
int nesturbator__mapper_load(struct nesturbator *nes)
{
    memset(&nes->map, 0, sizeof nes->map);
    if (!nesturbator__mapper_ops_for(nes->mapper.id, nes->mapper.board, &nes->map.ops))
        return 0;
    nes->map.ops.init(nes);
    nes->map.ops.rebuild(nes);
    return 1;
}

static nesturbator_status load_cartridge(nesturbator *inst, const void *data, size_t size,
                                         enum nesturbator_region_preference preference,
                                         int regional, enum nesturbator_board board)
{
    const uint8_t *image = (const uint8_t *)data;
    struct cartridge_layout layout;
    size_t offset, allocation_size, chr_ram_offset, ram_total;
    uint8_t *copy;
    if (inst == NULL || data == NULL ||
        (board != NESTURBATOR_BOARD_DEFAULT && board != NESTURBATOR_BOARD_FC_GMK) ||
        (preference != NESTURBATOR_REGION_PREFERENCE_AUTO &&
         preference != NESTURBATOR_REGION_PREFERENCE_NTSC &&
         preference != NESTURBATOR_REGION_PREFERENCE_PAL)) {
        return NESTURBATOR_ERR_ARGUMENT;
    }
    memset(&layout, 0, sizeof layout);
    if (!validate_image(image, size, &layout, regional, preference, board))
        return NESTURBATOR_ERR_CARTRIDGE;
    offset = 16u + layout.trainer_size;
    allocation_size = size;
    chr_ram_offset = size;
    /* One PRG-RAM allocation laid out [V work][N NVRAM] (D-06); a trainer
       needs 8 KiB even when no RAM is declared. */
    ram_total = layout.ram_work + layout.ram_nv;
    if (layout.trainer_size != 0u && ram_total < TRAINER_RAM_SIZE)
        ram_total = TRAINER_RAM_SIZE;
    if (!checked_add(allocation_size, ram_total, &allocation_size))
        return NESTURBATOR_ERR_CARTRIDGE;
    chr_ram_offset += ram_total;
    if (layout.chr_is_ram && !checked_add(allocation_size, 8192u, &allocation_size))
        return NESTURBATOR_ERR_CARTRIDGE;
    copy = (uint8_t *)inst->allocator.alloc(inst->allocator.user, allocation_size);
    if (copy == NULL) {
        return NESTURBATOR_ERR_NO_MEMORY;
    }
    memcpy(copy, image, size);
    /* The caller may have passed bytes owned by the current cartridge. Read all later header and
       trainer fields from this staged copy, because replacement frees the old allocation below. */
    image = copy;
    if (inst->cart.bytes != NULL) {
        inst->allocator.free(inst->allocator.user, inst->cart.bytes, inst->cart.size);
    }
    memset(&inst->cart, 0, sizeof inst->cart);
    inst->cart.bytes = copy;
    inst->cart.size = allocation_size;
    inst->cart.prg = copy + offset;
    inst->cart.prg_size = layout.prg_size;
    inst->cart.chr = inst->cart.prg + layout.prg_size;
    if (ram_total != 0u) {
        inst->cart.prg_ram = copy + size;
        inst->cart.prg_ram_size = ram_total;
        memset(inst->cart.prg_ram, 0, ram_total);
        if (layout.trainer_size != 0u) {
            /* HWP.14 places the 512-byte trainer at CPU $7000-$71FF. */
            memcpy(inst->cart.prg_ram + 0x1000u, image + 16u, 512u);
        }
        if (layout.ram_nv != 0u) {
            inst->cart.save = inst->cart.prg_ram + layout.ram_work;
            inst->cart.save_size = layout.ram_nv;
        }
    }
    inst->cart.chr_size = layout.chr_is_ram ? 8192u : layout.chr_size;
    inst->cart.chr_is_ram = (uint8_t)layout.chr_is_ram;
    inst->cart.region = (uint8_t)layout.region;
    inst->cart.m2_delta = layout.region == NESTURBATOR_REGION_PAL ? 4u : 0u;
    if (layout.chr_is_ram)
        inst->cart.chr = copy + chr_ram_offset;
    if (layout.chr_is_ram)
        memset(inst->cart.chr, 0, 8192u);
    memset(&inst->bus, 0, sizeof inst->bus);
    memset(&inst->apu, 0, sizeof inst->apu);
    inst->apu.dmc.buffer_empty = 1u;
    nesturbator__synth_reset(inst);
    memset(&inst->ppu, 0, sizeof inst->ppu);
    nesturbator__ppu_refresh_timing_profile(inst);
    /* Secondary OAM powers on holding $FF, what the clear writes and what a slot with no sprite
       reads as. The pre-render line fetches it without a clear when rendering is first enabled in
       the first vblank, and an all-zero one would draw tile 0 row 5 at X = 0 on line 0. The real
       power-on contents are undocumented. Reset leaves it alone, like the rest of OAM. */
    memset(inst->ppu.secondary_oam, 0xff, sizeof inst->ppu.secondary_oam);
    memset(&inst->cpu, 0, sizeof inst->cpu);
    inst->cpu.s = 0xfdu;
    inst->cpu.p = 0x24u;
    inst->ticks = 0;
    inst->frame_number = 0;
    inst->audio_rem = 0;
    inst->cpu_cycle = 0;
    /* iNES: mapper number from flags 6 and 7; NES2: bits 8-11 in byte 8 and the
       submapper in its high nibble. The per-board profile decides what the validator accepts. */
    memset(&inst->mapper, 0, sizeof inst->mapper);
    inst->mapper.board = (uint8_t)board;
    inst->mapper.id = (uint16_t)((image[6] >> 4) | (image[7] & 0xf0u));
    if ((image[7] & 0x0cu) == 0x08u) {
        inst->mapper.id = (uint16_t)(inst->mapper.id | ((image[8] & 0x0fu) << 8));
        inst->mapper.submapper = (uint8_t)(image[8] >> 4);
    }
    if (inst->mapper.id == 9u) {
        /* Deterministic load policy: selectors zero, FE latches and the
           header-derived mirror bit. The latch choice is not hardware proof. */
        inst->mapper.reg.mmc2.mirror = (uint8_t)((image[6] & 1u) != 0u ? 0u : 1u);
        inst->mapper.reg.mmc2.latch[0] = 1u;
        inst->mapper.reg.mmc2.latch[1] = 1u;
    } else if (inst->mapper.id == 5u) {
        /* The documented power-on values; every other register and the ExRAM
           stay zero from the memset. Seeded here, never in init, so a state
           load cannot reset a restored machine. NESdev Wiki "MMC5". */
        inst->mapper.reg.mmc5_board.prg_mode = 3u;
        inst->mapper.reg.mmc5_board.protect1 = 1u;
        inst->mapper.reg.mmc5_board.protect2 = 2u;
        inst->mapper.reg.mmc5_board.exram_mode = 3u;
        inst->mapper.reg.mmc5_board.prg[4] = 0xFFu; /* $5117: the last ROM bank */
    } else if (board == NESTURBATOR_BOARD_FC_GMK) {
        /* Deterministic 5B startup model. These are fresh-load defaults,
           so mapper rebuild after state load must not apply them. */
        inst->mapper.reg.fc_gmk.psg.noise_lfsr = 1u;
        inst->mapper.reg.fc_gmk.psg.envelope_hold = 1u;
    }
    /* The ROM's identity for save states: the header, PRG ROM and CHR ROM, computed once from
       bytes that never change. The trainer only seeds RAM and CHR RAM starts zeroed, so neither
       is hashed. */
    /* Header byte 15 is counted as zero: it never changes behaviour, so two files that differ
       only there are the same ROM for save states. Images loaded before had it zero already. */
    inst->cart.rom_crc32 = nesturbator__crc32(0u, copy, 15u);
    inst->cart.rom_crc32 = nesturbator__crc32(inst->cart.rom_crc32, (const uint8_t[1]){0u}, 1u);
    inst->cart.rom_crc32 =
        nesturbator__crc32(inst->cart.rom_crc32, inst->cart.prg, layout.prg_size);
    if (!layout.chr_is_ram)
        inst->cart.rom_crc32 =
            nesturbator__crc32(inst->cart.rom_crc32, inst->cart.chr, layout.chr_size);
    /* Last, so the pages see the final cartridge pointers. */
    if (!nesturbator__mapper_load(inst)) {
        /* Unreachable: validate_image probed the same switch. */
        nesturbator_unload_cartridge(inst);
        return NESTURBATOR_ERR_CARTRIDGE;
    }
    /* The reset vector is read through the board's power-on pages, not the
       file's last bytes: AxROM powers on in bank 0 (D-11). No bus cycle, no
       time. */
    inst->cpu.pc = (uint16_t)(nesturbator__map_cpu_read(inst, 0xfffcu) |
                              ((uint16_t)nesturbator__map_cpu_read(inst, 0xfffdu) << 8));
    /* The previous image's read-time substitutions no longer apply. A refused
       load returns above this point, so it keeps both the active cartridge and
       its cheat table. */
    inst->cheat_count = 0u;
    return NESTURBATOR_OK;
}

nesturbator_status nesturbator_load_cartridge(nesturbator *inst, const void *data, size_t size)
{
    return load_cartridge(inst, data, size, NESTURBATOR_REGION_PREFERENCE_AUTO, 0,
                          NESTURBATOR_BOARD_DEFAULT);
}

nesturbator_status nesturbator_load_cartridge_region(nesturbator *inst, const void *data,
                                                     size_t size,
                                                     enum nesturbator_region_preference preference)
{
    return load_cartridge(inst, data, size, preference, 1, NESTURBATOR_BOARD_DEFAULT);
}

nesturbator_status nesturbator_load_cartridge_board(nesturbator *inst, const void *data,
                                                    size_t size, enum nesturbator_board board,
                                                    enum nesturbator_region_preference preference)
{
    return load_cartridge(inst, data, size, preference, 1, board);
}

enum nesturbator_region nesturbator_get_region(const nesturbator *inst)
{
    return inst != NULL && inst->cart.bytes != NULL ? (enum nesturbator_region)inst->cart.region
                                                    : NESTURBATOR_REGION_NTSC;
}
