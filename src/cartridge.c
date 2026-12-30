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
    size_t chr_ram; /* volatile CHR RAM: a CHR RAM board's, or beside CHR ROM */
    int battery;
    int chr_is_ram;
    int four_screen;
    int nes2;
    uint32_t mapper;
    uint8_t submapper;
    uint8_t timing;       /* NES 2 byte 12 bits 0-1, or 0xff for iNES 1 */
    uint8_t region_known; /* set once a check assigns region */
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
    case 37u: /* Mapper 37 is a European cartridge. */
    /* The latch boards use the same register behavior in both regions. */
    case 66u:
    case 69u: /* The default board; FC-GMK is refused at PAL before this gate. */
    case 79u:
    case 87u:
    case 118u:
    case 119u:
        return submapper == 0u;
    case 11u: /* Color Dreams admits the three specified conflict profiles. */
        return submapper <= 2u;
    case 2u:
    case 3u:
    case 71u:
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
   CHR kind. Every other id has no row and is refused. Each refusal names the
   category it belongs to; no comparison or its order changes. */
static enum nesturbator_cartridge_check board_profile_ok(uint16_t mapper, uint8_t board,
                                                         uint8_t submapper, size_t prg_size,
                                                         size_t chr_size, int chr_is_ram,
                                                         size_t chr_ram, size_t ram_work,
                                                         size_t ram_nv, size_t chr_nv, int battery)
{
    const int chr_8k_ok = chr_is_ram || chr_size == 8192u;
    const int no_ram = !battery && ram_work == 0u && ram_nv == 0u && chr_nv == 0u;
    /* Mapper 69 is two boards with their own shapes; only the default one has RAM. */
    const int fc_gmk = board == NESTURBATOR_BOARD_FC_GMK;
    /* Boards without RAM rows keep refusing the battery bit and every RAM size. */
    if (mapper != 1u && mapper != 4u && mapper != 5u && mapper != 23u && mapper != 118u &&
        (mapper != 69u || fc_gmk) && !no_ram)
        return battery != 0 ? NESTURBATOR_CART_CHECK_PROFILE_BATTERY
                            : NESTURBATOR_CART_CHECK_PROFILE_RAM;
    switch (mapper) {
    case 0u:
        if (!chr_8k_ok)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (prg_size != 16384u && prg_size != 32768u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 2u:
        /* UxROM: up to 4 MiB of PRG in 16 KiB banks. */
        if (!chr_8k_ok)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (submapper > 2u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (prg_size == 0u || prg_size % 16384u != 0u || prg_size > 4194304u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 3u:
        /* CNROM: 16 or 32 KiB PRG and 8, 16 or 32 KiB of CHR ROM, never CHR RAM. */
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (submapper > 2u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (prg_size != 16384u && prg_size != 32768u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size != 8192u && chr_size != 16384u && chr_size != 32768u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 7u:
        /* AxROM: 32 to 256 KiB of PRG in 32 KiB banks and 8 KiB of CHR RAM. */
        if (!chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (submapper > 2u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (prg_size < 32768u || prg_size > 262144u || prg_size % 32768u != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 9u:
        /* This port admits iNES 1 or NES 2-format mapper 9/submapper 0, with 128 KiB
           each of PRG and CHR ROM; all RAM forms are refused above. */
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (prg_size != 131072u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size != 131072u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 69u:
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (fc_gmk) {
            if (prg_size != 262144u)
                return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
            if (chr_size != 131072u)
                return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
            return NESTURBATOR_CART_CHECK_OK;
        }
        /* The default board: PRG up to the 512 KiB its 6-bit bank registers
           reach, CHR ROM up to the 256 KiB of its 8-bit ones, and no PRG RAM or
           8 KiB, work or battery-backed. NESdev Wiki "Sunsoft FME-7". */
        if (!is_pow2(prg_size) || prg_size < 32768u || prg_size > 524288u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (!is_pow2(chr_size) || chr_size < 8192u || chr_size > 262144u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (chr_nv != 0u ||
            !((ram_work == 0u && ram_nv == 0u) || (ram_work == 8192u && ram_nv == 0u) ||
              (ram_work == 0u && ram_nv == 8192u)))
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (battery != (ram_nv != 0u))
            return NESTURBATOR_CART_CHECK_PROFILE_BATTERY;
        return NESTURBATOR_CART_CHECK_OK;
    case 1u: {
        /* MMC1: 32 to 512 KiB of PRG (512 KiB only with 8 KiB of CHR), 8 to
           128 KiB of CHR ROM or 8 KiB of CHR RAM, and 0, 8, 16 or 32 KiB of
           PRG RAM in total, work first (D-08; research C5 refuses 24 KiB). */
        const size_t ram_total = ram_work + ram_nv;
        if (submapper != 0u && !(submapper == 5u && prg_size == MMC1_PRG_MIN))
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (!is_pow2(prg_size) || prg_size < MMC1_PRG_MIN || prg_size > MMC1_PRG_MAX)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (prg_size == MMC1_PRG_MAX && !chr_8k_ok)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (!chr_is_ram &&
            (!is_pow2(chr_size) || chr_size < MMC1_CHR_MIN || chr_size > MMC1_CHR_MAX))
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (chr_nv != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (ram_work % MMC1_RAM_UNIT != 0u || ram_nv % MMC1_RAM_UNIT != 0u ||
            ram_work > MMC1_RAM_MAX || ram_nv > MMC1_RAM_MAX)
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (ram_total != 0u && !is_pow2(ram_total))
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (ram_total > MMC1_RAM_MAX || (ram_total > MMC1_RAM_UNIT && !chr_8k_ok))
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (battery != (ram_nv != 0u))
            return NESTURBATOR_CART_CHECK_PROFILE_BATTERY;
        return NESTURBATOR_CART_CHECK_OK;
    }
    case 118u:
        /* TxSROM is an MMC3 whose CHR bank bit 7 drives CIRAM A10, so CHR is
           ROM of at most 128 KiB; PRG starts at 32 KiB and the RAM and battery
           rules are mapper 4's, which follow. NESdev Wiki "INES Mapper 118". */
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (prg_size < 32768u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size > 131072u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        /* fall through */
    case 4u: {
        /* MMC3: Sharp (submapper 0) or NEC (submapper 4); 16 to 512 KiB of PRG,
           8 to 256 KiB of CHR ROM or 8 KiB of CHR RAM, and no PRG RAM or exactly
           8 KiB of it, work or battery-backed (D-12). NESdev Wiki "MMC3" and
           "NES 2 submappers". */
        if (submapper != 0u && submapper != 4u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (!is_pow2(prg_size) || prg_size < 16384u || prg_size > 524288u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (!chr_is_ram && (!is_pow2(chr_size) || chr_size < 8192u || chr_size > 262144u))
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (chr_nv != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (!((ram_work == 0u && ram_nv == 0u) || (ram_work == 8192u && ram_nv == 0u) ||
              (ram_work == 0u && ram_nv == 8192u)))
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (battery != (ram_nv != 0u))
            return NESTURBATOR_CART_CHECK_PROFILE_BATTERY;
        return NESTURBATOR_CART_CHECK_OK;
    }
    case 5u: {
        /* MMC5: iNES 1 or NES 2 format submapper 0; CHR ROM only; PRG a nonzero
           multiple of 8 KiB up to 2 MiB; CHR a nonzero multiple of 1 KiB up to
           1 MiB; PRG RAM none or exactly 8 KiB, work or battery-backed. The
           loader seeds 8 KiB for an iNES 1 image, which cannot declare it.
           NESdev Wiki "MMC5". */
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (chr_nv != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (prg_size == 0u || prg_size % 8192u != 0u || prg_size > 2097152u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size == 0u || chr_size % 1024u != 0u || chr_size > 1048576u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (!((ram_work == 0u && ram_nv == 0u) || (ram_work == 8192u && ram_nv == 0u) ||
              (ram_work == 0u && ram_nv == 8192u)))
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (battery != (ram_nv != 0u))
            return NESTURBATOR_CART_CHECK_PROFILE_BATTERY;
        return NESTURBATOR_CART_CHECK_OK;
    }
    case 119u:
        /* TQROM is an MMC3 with CHR ROM of at most 64 KiB and 8 KiB of CHR RAM
           beside it; it has no PRG RAM, so every RAM shape is refused above. The
           CHR size is named before a NES 2 header's missing CHR RAM. NESdev
           Wiki "INES Mapper 119". */
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (!is_pow2(prg_size) || prg_size < 32768u || prg_size > 524288u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (!is_pow2(chr_size) || chr_size < 8192u || chr_size > 65536u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (chr_ram != 8192u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        return NESTURBATOR_CART_CHECK_OK;
    case 37u:
    case 47u:
        /* The multicarts: 256 KiB each of PRG and CHR ROM. They have no PRG RAM, so every
           RAM shape is refused above. NESdev Wiki "INES Mapper 037" and "INES Mapper 047". */
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (prg_size != 262144u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size != 262144u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 33u:
        /* Mapper 33 (Taito TC0190): iNES 1 or NES 2 format submapper 0; CHR
           ROM only; PRG a nonzero multiple of 8 KiB up to 512 KiB; CHR a
           nonzero multiple of 8 KiB up to 512 KiB (the two 2 KiB registers are
           8-bit and reach all 512 KiB, but the four 1 KiB registers are 8-bit
           and reach only the first 256 KiB); no PRG RAM, battery or CHR
           NVRAM. NESdev Wiki "iNES Mapper 033". */
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (chr_nv != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (prg_size == 0u || prg_size % 8192u != 0u || prg_size > 524288u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size == 0u || chr_size % 8192u != 0u || chr_size > 524288u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 23u:
        /* Mapper 23 (Konami VRC2/VRC4): submappers 0-3 only; CHR ROM only;
           PRG a nonzero multiple of 8 KiB up to 256 KiB (the two 5-bit
           registers address 32 banks); CHR a nonzero multiple of 1 KiB up to
           512 KiB (eight 9-bit registers); PRG RAM none or exactly 8 KiB,
           work or battery-backed. Submappers 0-3 only: submapper == 4u and
           every higher value are refused. NESdev Wiki "VRC2 and VRC4" and
           "NES 2 submappers". */
        if (submapper >= 4u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (chr_nv != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (prg_size == 0u || prg_size % 8192u != 0u || prg_size > 262144u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size == 0u || chr_size % 1024u != 0u || chr_size > 524288u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        if (!((ram_work == 0u && ram_nv == 0u) || (ram_work == 8192u && ram_nv == 0u) ||
              (ram_work == 0u && ram_nv == 8192u)))
            return NESTURBATOR_CART_CHECK_PROFILE_RAM;
        if (battery != (ram_nv != 0u))
            return NESTURBATOR_CART_CHECK_PROFILE_BATTERY;
        return NESTURBATOR_CART_CHECK_OK;
    case 66u:
        /* GxROM admits the minimal image and the MHROM/GNROM sizes.
           The oversize theoretical latch is outside this profile. */
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (prg_size != 32768u && prg_size != 65536u && prg_size != 131072u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size < 8192u || chr_size > 32768u || chr_size % 8192u != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 11u:
        if (submapper > 2u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (prg_size < 32768u || prg_size > 131072u || prg_size % 32768u != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size < 8192u || chr_size > 131072u || chr_size % 8192u != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 71u:
        /* Camerica: 32 to 256 KiB of PRG in 16 KiB banks and 8 KiB of CHR RAM;
           no PRG RAM or battery (refused above). NESdev Wiki "INES Mapper
           071". */
        if (!chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (submapper > 1u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (!is_pow2(prg_size) || prg_size < 32768u || prg_size > 262144u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 79u:
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (prg_size != 32768u && prg_size != 65536u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size < 8192u || chr_size > 65536u || chr_size % 8192u != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    case 87u:
        if (submapper != 0u)
            return NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER;
        if (chr_is_ram)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM;
        if (prg_size != 16384u && prg_size != 32768u)
            return NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE;
        if (chr_size != 16384u && chr_size != 32768u)
            return NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE;
        return NESTURBATOR_CART_CHECK_OK;
    default:
        return NESTURBATOR_CART_CHECK_PROFILE_MAPPER;
    }
}

static enum nesturbator_cartridge_check check_image(const uint8_t *image, size_t size,
                                                    struct cartridge_layout *layout, int regional,
                                                    enum nesturbator_region_preference preference,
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
        return NESTURBATOR_CART_CHECK_HEADER;
    /* iNES v1 and NES v2 header/layout rules are documented by NESdev. [HWP 14] */
    nes2 = (image[7] & 0x0cu) == 0x08u;
    layout->nes2 = nes2;
    /* The declared mapper is a pure read of bytes 6-8, so it is taken before every refusal
       that follows, including the flags-7 one, and each refusal's info still carries it. */
    mapper = (uint16_t)((image[6] >> 4) | (image[7] & 0xf0u));
    if (nes2) {
        mapper = (uint16_t)(mapper | ((image[8] & 0x0fu) << 8));
        submapper = (uint8_t)(image[8] >> 4);
    }
    layout->mapper = mapper;
    layout->submapper = submapper;
    if ((image[7] & 0x0cu) == 0x04u || (image[7] & 0x0cu) == 0x0cu)
        return NESTURBATOR_CART_CHECK_FLAGS7;
    layout->four_screen = (image[6] & 0x08u) != 0u;
    if (layout->four_screen)
        return NESTURBATOR_CART_CHECK_FOUR_SCREEN;
    if (!fc_gmk && (image[7] & 0xf0u) != 0u && mapper != 23u && mapper != 33u && mapper != 37u &&
        mapper != 47u && mapper != 66u && mapper != 69u && mapper != 71u && mapper != 79u &&
        mapper != 87u && mapper != 118u && mapper != 119u)
        return NESTURBATOR_CART_CHECK_MAPPER_RANGE;
    layout->trainer_size = (image[6] & 4u) != 0u ? 512u : 0u;
    layout->chr_is_ram = 0;
    if (nes2) {
        size_t prg_ram, prg_nvram, chr_ram, chr_nvram;
        layout->timing = (uint8_t)(image[12] & 3u);
        if ((image[7] & 3u) != 0u || image[13] != 0u || image[14] != 0u ||
            (image[12] & 0xfcu) != 0u)
            return NESTURBATOR_CART_CHECK_NES2_RESERVED;
        if (!regional && image[12] != 0u)
            return NESTURBATOR_CART_CHECK_NES2_TIMING_STRICT;
        /* NES 2 byte 15 is the default expansion device (NESdev Wiki, NES 2 page). The core
           models no expansion-port device, so any value is accepted and ignored; the FC-GMK
           profile still needs a clean header. */
        if (fc_gmk && (image[9] != 0u || image[15] != 0u ||
                       (image[12] == 2u && preference != NESTURBATOR_REGION_PREFERENCE_NTSC)))
            return NESTURBATOR_CART_CHECK_FC_GMK_HEADER;
        if (regional) {
            const uint8_t timing = image[12] & 3u;
            if (timing == 3u)
                return NESTURBATOR_CART_CHECK_DENDY;
            if (timing < 2u) {
                const enum nesturbator_region declared =
                    timing == 0u ? NESTURBATOR_REGION_NTSC : NESTURBATOR_REGION_PAL;
                if (preference != NESTURBATOR_REGION_PREFERENCE_AUTO && declared != requested)
                    return NESTURBATOR_CART_CHECK_REGION_CONFLICT;
                layout->region = declared;
            } else {
                layout->region = requested;
            }
        } else {
            layout->region = NESTURBATOR_REGION_NTSC;
        }
        layout->region_known = 1;
        if (!nes2_rom_size(image[4], image[9] & 0x0fu, 16384u, &layout->prg_size) ||
            !nes2_rom_size(image[5], image[9] >> 4, 8192u, &layout->chr_size) ||
            !nes2_ram_size(image[10] & 0x0fu, &prg_ram) ||
            !nes2_ram_size(image[10] >> 4, &prg_nvram) ||
            !nes2_ram_size(image[11] & 0x0fu, &chr_ram) ||
            !nes2_ram_size(image[11] >> 4, &chr_nvram))
            return NESTURBATOR_CART_CHECK_SIZE_FIELD;
        layout->ram_work = prg_ram;
        layout->ram_nv = prg_nvram;
        layout->chr_nv = chr_nvram;
        if (layout->chr_size == 0u && chr_ram == 8192u)
            layout->chr_is_ram = 1;
        else if (chr_ram != 0u && !(mapper == 119u && chr_ram == 8192u))
            return NESTURBATOR_CART_CHECK_CHR_RAM_SHAPE;
        layout->chr_ram = chr_ram;
    } else {
        if ((image[7] & 3u) != 0u)
            return NESTURBATOR_CART_CHECK_INES1_DIRTY;
        for (size_t i = 8u; i < 16u; ++i)
            if (image[i] != 0u)
                return NESTURBATOR_CART_CHECK_INES1_DIRTY;
        if (!checked_mul(image[4], 16384u, &layout->prg_size) ||
            !checked_mul(image[5], 8192u, &layout->chr_size))
            return NESTURBATOR_CART_CHECK_SIZE_FIELD;
        if (image[5] == 0u)
            layout->chr_is_ram = 1;
        /* An iNES 1 header cannot declare CHR RAM beside CHR ROM; TQROM has 8 KiB. */
        layout->chr_ram = layout->chr_is_ram != 0 || mapper == 119u ? 8192u : 0u;
        layout->region = regional ? requested : NESTURBATOR_REGION_NTSC;
        layout->region_known = 1;
        /* D-07: iNES 1 gives MMC1 8 KiB of RAM, or 32 KiB above 256 KiB of PRG,
           all of it battery-backed when the battery bit is set. */
        if (mapper == 1u) {
            size_t ram = layout->prg_size > MMC1_PRG_FOR_32K_RAM ? MMC1_RAM_MAX : MMC1_RAM_UNIT;
            if ((image[6] & 2u) != 0u)
                layout->ram_nv = ram;
            else
                layout->ram_work = ram;
        }
        /* D-12: iNES 1 gives MMC3 8 KiB of RAM, battery-backed with the battery bit, and
           the default mapper 69 board the same. */
        if (mapper == 4u || mapper == 118u || (mapper == 69u && !fc_gmk)) {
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
        /* Mapper 23's presumed VRC4 RAM: an iNES 1 header seeds 8 KiB, work or
           battery-backed with the battery bit, as mappers 1, 4 and 5 do. */
        if (mapper == 23u) {
            if ((image[6] & 2u) != 0u)
                layout->ram_nv = 8192u;
            else
                layout->ram_work = 8192u;
        }
    }
    layout->battery = (image[6] & 2u) != 0u;
    if (fc_gmk && (mapper != 69u || layout->region != NESTURBATOR_REGION_NTSC))
        return NESTURBATOR_CART_CHECK_FC_GMK_MAPPER;
    if ((mapper == 5u || mapper == 9u || mapper == 23u || mapper == 33u || mapper == 37u ||
         mapper == 47u || mapper == 69u || mapper == 71u || mapper == 87u || mapper == 118u ||
         mapper == 119u) &&
        layout->trainer_size != 0u)
        return NESTURBATOR_CART_CHECK_TRAINER;
    {
        const enum nesturbator_cartridge_check profile =
            board_profile_ok(mapper, (uint8_t)board, submapper, layout->prg_size, layout->chr_size,
                             layout->chr_is_ram, layout->chr_ram, layout->ram_work, layout->ram_nv,
                             layout->chr_nv, layout->battery);
        if (profile != NESTURBATOR_CART_CHECK_OK)
            return profile;
    }
    /* 256 KiB of PRG, 128 KiB of CHR and no battery is the FC-GMK cartridge, whose
       music is the 5B's: at NTSC it takes that board. At PAL the same shape is a
       European cartridge and loads here. */
    if (mapper == 69u && !fc_gmk && layout->region == NESTURBATOR_REGION_NTSC &&
        layout->prg_size == 262144u && layout->chr_size == 131072u && !layout->battery)
        return NESTURBATOR_CART_CHECK_MAPPER_RANGE;
    if (layout->region == NESTURBATOR_REGION_PAL && !pal_board_allowed(mapper, submapper))
        return NESTURBATOR_CART_CHECK_PAL_BOARD;
    if (!checked_add(16u, layout->trainer_size, &total) ||
        !checked_add(total, layout->prg_size, &total) ||
        !checked_add(total, layout->chr_size, &total) || total != size)
        return NESTURBATOR_CART_CHECK_FILE_LENGTH;
    /* Probe the board switch before anything is allocated, so an image whose
       mapper has no board leaves the instance as it was (D-10). */
    if (!nesturbator__mapper_ops_for(mapper, (uint8_t)board, &probe))
        return NESTURBATOR_CART_CHECK_MAPPER_UNSUPPORTED;
    return NESTURBATOR_CART_CHECK_OK;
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

/* The only place a board is chosen; each board adds a case. check_image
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
    case 37u:
        nesturbator__mapper_m37_ops(out);
        return 1;
    case 47u:
        nesturbator__mapper_m47_ops(out);
        return 1;
    case 66u:
        nesturbator__mapper_gxrom_ops(out);
        return 1;
    case 69u:
        nesturbator__mapper_fme7_ops(out);
        return 1;
    case 71u:
        nesturbator__mapper_camerica_ops(out);
        return 1;
    case 87u:
        nesturbator__mapper_j87_ops(out);
        return 1;
    case 118u:
        nesturbator__mapper_txsrom_ops(out);
        return 1;
    case 119u:
        nesturbator__mapper_tqrom_ops(out);
        return 1;
    case 79u:
        nesturbator__mapper_nina_ops(out);
        return 1;
    case 11u:
        nesturbator__mapper_colordreams_ops(out);
        return 1;
    case 33u:
        nesturbator__mapper_tc0190_ops(out);
        return 1;
    case 23u:
        nesturbator__mapper_vrc_ops(out);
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
    if (check_image(image, size, &layout, regional, preference, board) != NESTURBATOR_CART_CHECK_OK)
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
    if (!checked_add(allocation_size, layout.chr_ram, &allocation_size))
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
    if (layout.chr_ram != 0u) {
        inst->cart.chr_ram = copy + chr_ram_offset;
        inst->cart.chr_ram_size = layout.chr_ram;
        memset(inst->cart.chr_ram, 0, layout.chr_ram);
    }
    if (layout.chr_is_ram)
        inst->cart.chr = inst->cart.chr_ram;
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
    } else if (inst->mapper.id == 71u && inst->mapper.submapper == 1u) {
        /* Fire Hawk has no header arrangement: it starts on one-screen page 0
           (an owned choice). Seeded here, never in init, like the rest. */
        inst->mapper.reg.camerica.mirror = 1u;
    } else if (inst->mapper.id == 23u) {
        /* Power-on $9002 = 0 (presumed RAM disabled), deliberately the opposite
           of MMC3's RAM-enabled seed, so a VRC2b title that never writes $9002
           still reads its latch. Seeded here, never in init, so a state load
           keeps a restored value. */
        inst->mapper.reg.vrc.prg_control = 0u;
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
        /* Unreachable: check_image probed the same switch. */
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

/* The info's size fields are 32-bit. A NES 2 exponent-form header can declare a size at or
   above 4 GiB, which the loader refuses; the field then reports UINT32_MAX rather than wrapping
   to 0, so the sentence never says "PRG size 0" about a huge image. */
static uint32_t size_field(size_t value)
{
    return value > UINT32_MAX ? UINT32_MAX : (uint32_t)value;
}

nesturbator_status nesturbator_check_cartridge_image(const void *data, size_t size,
                                                     enum nesturbator_board board,
                                                     enum nesturbator_region_preference preference,
                                                     enum nesturbator_load_mode mode,
                                                     nesturbator_cartridge_check_info *out)
{
    struct cartridge_layout layout;
    nesturbator_cartridge_check_info info;
    enum nesturbator_cartridge_check check;
    const int regional = mode == NESTURBATOR_LOAD_MODE_REGIONAL;
    uint32_t caller_size;

    if (out == NULL)
        return NESTURBATOR_ERR_ARGUMENT;
    if (nesturbator__check_size_in(out, NESTURBATOR_CART_CHECK_INFO_SIZE_V1,
                                   (uint32_t)sizeof *out) != NESTURBATOR_OK)
        return NESTURBATOR_ERR_STRUCT_SIZE;
    if ((data == NULL && size != 0u) ||
        (board != NESTURBATOR_BOARD_DEFAULT && board != NESTURBATOR_BOARD_FC_GMK) ||
        (preference != NESTURBATOR_REGION_PREFERENCE_AUTO &&
         preference != NESTURBATOR_REGION_PREFERENCE_NTSC &&
         preference != NESTURBATOR_REGION_PREFERENCE_PAL) ||
        (mode != NESTURBATOR_LOAD_MODE_STRICT && mode != NESTURBATOR_LOAD_MODE_REGIONAL))
        return NESTURBATOR_ERR_ARGUMENT;
    memcpy(&caller_size, out, sizeof caller_size);
    memset(&layout, 0, sizeof layout);
    layout.mapper = UINT32_MAX;
    layout.timing = 0xffu;
    /* The strict loader ignores the board and the preference; use its own. */
    check = check_image((const uint8_t *)data, size, &layout, regional,
                        regional ? preference : NESTURBATOR_REGION_PREFERENCE_AUTO,
                        regional ? board : NESTURBATOR_BOARD_DEFAULT);
    info.size = caller_size;
    info.check = (uint32_t)check;
    info.mapper = layout.mapper;
    info.submapper = layout.submapper;
    info.prg_size = size_field(layout.prg_size);
    info.chr_size = size_field(layout.chr_size);
    info.ram_work = size_field(layout.ram_work);
    info.ram_nv = size_field(layout.ram_nv);
    info.chr_nv = size_field(layout.chr_nv);
    info.trainer_size = size_field(layout.trainer_size);
    info.battery = (uint32_t)layout.battery;
    info.chr_is_ram = (uint32_t)layout.chr_is_ram;
    info.four_screen = (uint32_t)layout.four_screen;
    info.nes2 = (uint32_t)layout.nes2;
    info.timing = layout.timing == 0xffu ? UINT32_MAX : layout.timing;
    info.region = layout.region_known != 0u ? (uint32_t)layout.region : UINT32_MAX;
    nesturbator__write_out(out, &info, (uint32_t)sizeof info);
    return NESTURBATOR_OK;
}

enum nesturbator_region nesturbator_get_region(const nesturbator *inst)
{
    return inst != NULL && inst->cart.bytes != NULL ? (enum nesturbator_region)inst->cart.region
                                                    : NESTURBATOR_REGION_NTSC;
}
