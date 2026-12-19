#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "reject.h"

#define MAPPER_LIST "supported mappers are 0, 1, 2, 3, 4, 5, 7 and 9"
/* The loader's size limit (nesturbator.h, nesturbator_load_cartridge). */
#define IMAGE_MAX_SIZE (64u * 1024u * 1024u)

static void generic(char *out, size_t cap)
{
    snprintf(out, cap, "malformed or unsupported cartridge (status %d); " MAPPER_LIST,
             (int)NESTURBATOR_ERR_CARTRIDGE);
}

/* The explicit FC-GMK profile has a narrower admission contract than the regional loader. */
static void fc_gmk(uint32_t mapper, enum nesturbator_host_front front, char *out, size_t cap)
{
    if (front == NESTURBATOR_HOST_RUNNER)
        snprintf(out, cap,
                 "FC-GMK profile refused (status %d); expected NTSC mapper 69/submapper 0, "
                 "256 KiB PRG, 128 KiB CHR, and no trainer, battery, four-screen or "
                 "cartridge RAM",
                 (int)NESTURBATOR_ERR_CARTRIDGE);
    else if (mapper == 69u)
        snprintf(out, cap,
                 "this mapper 69 load does not fit the FC-GMK profile (256 KiB PRG ROM, "
                 "128 KiB CHR ROM, no RAM, NTSC); check the cartridge and the Region "
                 "preference");
    else
        snprintf(out, cap,
                 "the Cartridge board option FC-GMK accepts only the NTSC FC-GMK profile "
                 "(mapper 69); set it to Default for other games");
}

/* Whether the same image loads with the given preference. The loader keeps the list of boards
 * it runs at PAL timing; asking it avoids a second copy of that list and of the board profiles.
 * The NTSC probe rewrites a declared PAL timing to NTSC in a private copy; the PAL probe asks
 * the loader directly, so a declared PAL image is tried as PAL. The instance is thrown away.
 * False when it cannot be tried. */
static int loads_with(const uint8_t *data, size_t size,
                      enum nesturbator_region_preference preference)
{
    const nesturbator_config config = NESTURBATOR_CONFIG_INIT;
    nesturbator *probe = NULL;
    uint8_t *copy = (uint8_t *)malloc(size);
    int loads = 0;

    if (copy != NULL && nesturbator_create(&config, &probe) == NESTURBATOR_OK) {
        memcpy(copy, data, size);
        if (preference == NESTURBATOR_REGION_PREFERENCE_NTSC && (copy[7] & 0x0cu) == 0x08u &&
            (copy[12] & 3u) == 1u)
            copy[12] = (uint8_t)(copy[12] & 0xfcu);
        loads = nesturbator_load_cartridge_board(probe, copy, size, NESTURBATOR_BOARD_DEFAULT,
                                                 preference) == NESTURBATOR_OK;
    }
    nesturbator_destroy(probe);
    free(copy);
    return loads;
}

static int loads_as_ntsc(const uint8_t *data, size_t size)
{
    return loads_with(data, size, NESTURBATOR_REGION_PREFERENCE_NTSC);
}

static int loads_as_pal(const uint8_t *data, size_t size)
{
    return loads_with(data, size, NESTURBATOR_REGION_PREFERENCE_PAL);
}

/* Whether the header's PRG, CHR and trainer sizes disagree with the file length. */
static int length_differs(const uint8_t *b, size_t size)
{
    uint64_t prg = b[4];
    uint64_t chr = b[5];

    if ((b[7] & 0x0cu) == 0x08u) {
        /* NES 2.0 exponent-form sizes (a high nibble of $F) are not recomputed here, so such a
           file falls to the generic line. */
        if ((b[9] & 0x0fu) == 0x0fu || (b[9] >> 4) == 0x0fu)
            return 0;
        prg |= (uint64_t)(b[9] & 0x0fu) << 8;
        chr |= (uint64_t)(b[9] >> 4) << 8;
    }
    return 16u + ((b[6] & 0x04u) != 0u ? 512u : 0u) + prg * 16384u + chr * 8192u != size;
}

/* scripts/sweep.cmake recognises refusals by these sentences. The checks follow the loader's
 * order, and a specific sentence is used only for a condition that the header and file size (or,
 * for PAL timing, a trial load) establish; anything else gets the generic line.
 * Header fields are read with the loader's NES 2.0 rule ((b[7] & 0x0c) == 0x08).
 * Source: https://www.nesdev.org/wiki/NES_2.0 and https://www.nesdev.org/wiki/INES */
void nesturbator_host_reject_reason(const uint8_t *data, size_t size, enum nesturbator_board board,
                                    enum nesturbator_region_preference preference,
                                    enum nesturbator_host_front front, char *out, size_t cap)
{
    const uint8_t *b = data;
    const int want_pal = preference == NESTURBATOR_REGION_PREFERENCE_PAL;
    uint32_t mapper;
    uint32_t sub = 0u;
    int nes2;
    int pal = want_pal;

    if (size < 16u || size > IMAGE_MAX_SIZE || b[0] != 'N' || b[1] != 'E' || b[2] != 'S' ||
        b[3] != 0x1au) {
        generic(out, cap);
        return;
    }
    nes2 = (b[7] & 0x0cu) == 0x08u;
    if (!nes2 && (b[7] & 0x0cu) != 0u) {
        if (board == NESTURBATOR_BOARD_FC_GMK)
            generic(out, cap);
        else
            snprintf(out, cap, "unrecognised header format in flags 7");
        return;
    }
    mapper = (uint32_t)(b[6] >> 4) | (uint32_t)(b[7] & 0xf0u);
    if (nes2) {
        mapper |= (uint32_t)(b[8] & 0x0fu) << 8;
        sub = (uint32_t)(b[8] >> 4);
    }
    if (board == NESTURBATOR_BOARD_FC_GMK) {
        fc_gmk(mapper, front, out, cap);
        return;
    }
    if ((b[6] & 0x08u) != 0u) {
        snprintf(out, cap, "four-screen cartridges are not supported");
        return;
    }
    if (mapper == 4u && sub == 1u) {
        snprintf(out, cap, "MMC6 (mapper 4, submapper 1) is not supported");
        return;
    }
    if (mapper == 69u) {
        snprintf(out, cap, "%s",
                 front == NESTURBATOR_HOST_RUNNER
                     ? "mapper 69 is not supported by default; for the NTSC FC-GMK profile "
                       "use --board fc-gmk"
                     : "this is mapper 69; it may load with the core option Cartridge board "
                       "set to FC-GMK; change it and reload");
        return;
    }
    if (mapper != 0u && mapper != 1u && mapper != 2u && mapper != 3u && mapper != 4u &&
        mapper != 5u && mapper != 7u && mapper != 9u) {
        snprintf(out, cap, "mapper %u is not supported; " MAPPER_LIST, (unsigned)mapper);
        return;
    }
    if (nes2) {
        /* NES 2.0 byte 12: 0 NTSC, 1 PAL, 2 either, 3 Dendy. */
        const unsigned timing = b[12] & 3u;
        if (timing == 3u) {
            snprintf(out, cap, "Dendy timing is not supported");
            return;
        }
        if (timing < 2u) {
            pal = timing == 1u;
            if (preference != NESTURBATOR_REGION_PREFERENCE_AUTO && want_pal != pal) {
                snprintf(out, cap,
                         "region conflict: the header declares %s, the region preference is %s",
                         pal ? "PAL" : "NTSC", want_pal ? "PAL" : "NTSC");
                return;
            }
        }
    } else {
        unsigned used = b[7] & 0x03u;
        for (size_t i = 8u; i < 16u; ++i)
            used |= b[i];
        if (used != 0u) {
            snprintf(out, cap, "iNES 1 header sets console type or reserved bytes");
            return;
        }
    }
    if (mapper == 5u) {
        /* The bounded MMC5 profile. Every condition the header alone can
           establish gets a named sentence; NES 2.0 exponent-form sizes and an
           unsupported PRG RAM shape fall to the generic line. */
        const int mmc5_chr_ram = nes2 ? (b[11] & 0x0fu) != 0u : b[5] == 0u;
        if (sub != 0u) {
            snprintf(out, cap, "mapper 5 submapper %u is not supported", (unsigned)sub);
            return;
        }
        if (mmc5_chr_ram) {
            snprintf(out, cap, "mapper 5 CHR RAM is not supported");
            return;
        }
        if ((b[6] & 0x04u) != 0u) {
            snprintf(out, cap, "mapper 5 trainer is not supported");
            return;
        }
        if (!nes2 || (b[9] & 0x0fu) != 0x0fu) {
            uint64_t prg =
                nes2 ? ((uint64_t)b[4] | ((uint64_t)(b[9] & 0x0fu) << 8)) : (uint64_t)b[4];
            prg *= 16384u;
            if (prg == 0u || prg % 8192u != 0u || prg > 2097152u) {
                snprintf(out, cap, "mapper 5 PRG size %llu is not supported",
                         (unsigned long long)prg);
                return;
            }
        }
        if (!nes2 || (b[9] >> 4) != 0x0fu) {
            uint64_t chr = nes2 ? ((uint64_t)b[5] | ((uint64_t)(b[9] >> 4) << 8)) : (uint64_t)b[5];
            chr *= 8192u;
            if (chr == 0u || chr % 1024u != 0u || chr > 1048576u) {
                snprintf(out, cap, "mapper 5 CHR size %llu is not supported",
                         (unsigned long long)chr);
                return;
            }
        }
    }
    /* A mapper 5/submapper 0 image that passes the bounded profile loads as PAL, so it
     * falls through to the generic line; only an image outside the profile names the
     * PAL-timing sentence. */
    if (pal && loads_as_ntsc(data, size) && !loads_as_pal(data, size)) {
        /* A mapper the loader runs at PAL with submapper 0 can still refuse another one. */
        if (sub != 0u)
            snprintf(out, cap, "mapper %u submapper %u is not supported with PAL timing",
                     (unsigned)mapper, (unsigned)sub);
        else
            snprintf(out, cap, "mapper %u is not supported with PAL timing", (unsigned)mapper);
    } else if (length_differs(b, size))
        snprintf(out, cap, "file length does not match the header sizes");
    else
        generic(out, cap);
}
