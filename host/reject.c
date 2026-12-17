#include <stdio.h>

#include "reject.h"

#define MAPPER_LIST "supported mappers are 0, 1, 2, 3, 4, 7 and 9"

/* Header fields are read with the loader's NES 2.0 rule ((b[7] & 0x0c) == 0x08).
 * Source: https://www.nesdev.org/wiki/NES_2.0 and https://www.nesdev.org/wiki/INES */
void nesturbator_host_reject_reason(const uint8_t *data, size_t size, enum nesturbator_board board,
                                    enum nesturbator_region_preference preference,
                                    enum nesturbator_host_front front, char *out, size_t cap)
{
    const uint8_t *b = data;
    const int header = size >= 16u && b[0] == 'N' && b[1] == 'E' && b[2] == 'S' && b[3] == 0x1au;
    uint32_t mapper = 0u;
    uint32_t sub = 0u;

    (void)preference;
    if (header) {
        mapper = (uint32_t)(b[6] >> 4) | (uint32_t)(b[7] & 0xf0u);
        if ((b[7] & 0x0cu) == 0x08u) {
            mapper |= (uint32_t)(b[8] & 0x0fu) << 8;
            sub = (uint32_t)(b[8] >> 4);
        }
    }
    /* The explicit FC-GMK profile has a narrower admission contract than the regional loader. */
    if (board == NESTURBATOR_BOARD_FC_GMK) {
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
        return;
    }
    if (header) {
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
            mapper != 7u && mapper != 9u) {
            snprintf(out, cap, "mapper %u is not supported; " MAPPER_LIST, (unsigned)mapper);
            return;
        }
    }
    snprintf(out, cap, "malformed or unsupported cartridge (status %d); " MAPPER_LIST,
             (int)NESTURBATOR_ERR_CARTRIDGE);
}
