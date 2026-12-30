#include <stdio.h>
#include <string.h>

#include "reject.h"

#define MAPPER_LIST                                                                                \
    "supported mappers are 0, 1, 2, 3, 4, 5, 7, 9, 11, 23, 33, 37, 47, 66, 69, 71, 79, 87, 118 "   \
    "and 119"

/* The defensive default. No reachable refusal reaches it: every loader check has a named value
 * and its own sentence below, and the only caller that gets this line is a diagnostic that
 * reported OK or a value this build does not know. */
static void generic(char *out, size_t cap)
{
    snprintf(out, cap, "malformed or unsupported cartridge (status %d); " MAPPER_LIST,
             (int)NESTURBATOR_ERR_CARTRIDGE);
}

/* The explicit FC-GMK profile has a narrower admission contract than the regional loader. Every
 * refusal cause on that board keeps one board-wide sentence, unchanged by which check refused
 * the image, except the one declares_ram_on_fc_gmk_shape names. A mapper 69 image that does not
 * fit is sent to the Default board, which loads the other mapper 69 shapes. */
static void fc_gmk(uint32_t mapper, enum nesturbator_host_front front, char *out, size_t cap)
{
    if (front == NESTURBATOR_HOST_RUNNER && mapper == 69u)
        snprintf(out, cap,
                 "FC-GMK profile refused (status %d); it needs NTSC 256 KiB PRG, 128 KiB CHR "
                 "and no RAM or trainer; use the Default board (omit --board) for other mapper "
                 "69 games",
                 (int)NESTURBATOR_ERR_CARTRIDGE);
    else if (front == NESTURBATOR_HOST_RUNNER)
        snprintf(out, cap,
                 "FC-GMK profile refused (status %d); expected NTSC mapper 69/submapper 0, "
                 "256 KiB PRG, 128 KiB CHR, and no trainer, battery, four-screen or "
                 "cartridge RAM",
                 (int)NESTURBATOR_ERR_CARTRIDGE);
    else if (mapper == 69u)
        snprintf(out, cap,
                 "this mapper 69 load does not fit the FC-GMK profile (256 KiB PRG ROM, "
                 "128 KiB CHR ROM, no RAM, NTSC); check the Region preference, or set "
                 "Cartridge board to Default for other mapper 69 games");
    else
        snprintf(out, cap,
                 "the Cartridge board option FC-GMK accepts only the NTSC FC-GMK profile "
                 "(mapper 69); set it to Default for other games");
}

/* A NES 2.0 header that declares work RAM on the FC-GMK shape (256 KiB PRG, 128 KiB CHR, no
 * battery) is refused by both boards at NTSC: the default board keeps that shape for FC-GMK, and
 * FC-GMK has no cartridge RAM. Each board's usual sentence points to the other, so this refusal
 * names the declared RAM instead. An iNES 1 header cannot declare RAM: the 8 KiB the default
 * board gives it is the loader's own. */
static int declares_ram_on_fc_gmk_shape(const nesturbator_cartridge_check_info *info,
                                        enum nesturbator_board board)
{
    if (info->mapper != 69u || info->nes2 == 0u || info->ram_work == 0u ||
        info->prg_size != 262144u || info->chr_size != 131072u || info->battery != 0u)
        return 0;
    return info->check == NESTURBATOR_CART_CHECK_MAPPER_RANGE ||
           (board == NESTURBATOR_BOARD_FC_GMK && info->check == NESTURBATOR_CART_CHECK_PROFILE_RAM);
}

/* The stable lowercase key for one loader check. scripts/sweep.cmake and any other consumer read
 * the runner's cause field by this value, so the strings are fixed; a value this build does not
 * know is "unknown". */
const char *nesturbator_host_cause_token(uint32_t check)
{
    switch (check) {
    case NESTURBATOR_CART_CHECK_OK:
        return "ok";
    case NESTURBATOR_CART_CHECK_HEADER:
        return "header";
    case NESTURBATOR_CART_CHECK_FLAGS7:
        return "flags7";
    case NESTURBATOR_CART_CHECK_FOUR_SCREEN:
        return "four-screen";
    case NESTURBATOR_CART_CHECK_MAPPER_RANGE:
        return "mapper-range";
    case NESTURBATOR_CART_CHECK_NES2_RESERVED:
        return "nes2-reserved";
    case NESTURBATOR_CART_CHECK_NES2_TIMING_STRICT:
        return "nes2-timing-strict";
    case NESTURBATOR_CART_CHECK_DENDY:
        return "dendy";
    case NESTURBATOR_CART_CHECK_REGION_CONFLICT:
        return "region-conflict";
    case NESTURBATOR_CART_CHECK_SIZE_FIELD:
        return "size-field";
    case NESTURBATOR_CART_CHECK_CHR_RAM_SHAPE:
        return "chr-ram-shape";
    case NESTURBATOR_CART_CHECK_INES1_DIRTY:
        return "ines1-dirty";
    case NESTURBATOR_CART_CHECK_FC_GMK_HEADER:
        return "fc-gmk-header";
    case NESTURBATOR_CART_CHECK_FC_GMK_MAPPER:
        return "fc-gmk-mapper";
    case NESTURBATOR_CART_CHECK_TRAINER:
        return "trainer";
    case NESTURBATOR_CART_CHECK_PROFILE_MAPPER:
        return "profile-mapper";
    case NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER:
        return "profile-submapper";
    case NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM:
        return "profile-chr-ram";
    case NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE:
        return "profile-chr-size";
    case NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE:
        return "profile-prg-size";
    case NESTURBATOR_CART_CHECK_PROFILE_RAM:
        return "profile-ram";
    case NESTURBATOR_CART_CHECK_PROFILE_BATTERY:
        return "profile-battery";
    case NESTURBATOR_CART_CHECK_PAL_BOARD:
        return "pal-board";
    case NESTURBATOR_CART_CHECK_FILE_LENGTH:
        return "file-length";
    case NESTURBATOR_CART_CHECK_MAPPER_UNSUPPORTED:
        return "mapper-unsupported";
    default:
        return "unknown";
    }
}

/* One sentence per loader check. The cause alone decides the refusal, so the sentence can never
 * disagree with the loader's decision; the info supplies the numbers and the declared timing.
 * Source: https://www.nesdev.org/wiki/NES_2.0 and https://www.nesdev.org/wiki/INES */
void nesturbator_host_reject_reason_info(const nesturbator_cartridge_check_info *info,
                                         enum nesturbator_board board,
                                         enum nesturbator_region_preference preference,
                                         enum nesturbator_host_front front, char *out, size_t cap)
{
    const nesturbator_cartridge_check_info none = {0}; /* check 0 is OK: the generic line */

    if (info == NULL)
        info = &none;
    if (declares_ram_on_fc_gmk_shape(info, board)) {
        snprintf(out, cap, "%s",
                 front == NESTURBATOR_HOST_RUNNER
                     ? "this mapper 69 header declares PRG RAM, which the FC-GMK board lacks, so "
                       "no --board or --region choice loads it at NTSC; correct the header"
                     : "this mapper 69 header declares PRG RAM, which the FC-GMK board lacks, so "
                       "no Cartridge board or Region choice loads it at NTSC; correct the header "
                       "and reload");
        return;
    }
    /* A header the FC-GMK board refuses can also be FC-GMK's own shape, which the default board
       sends back here, so this sentence says what to correct. */
    if (board == NESTURBATOR_BOARD_FC_GMK && info->mapper == 69u &&
        info->check == NESTURBATOR_CART_CHECK_FC_GMK_HEADER) {
        if (front == NESTURBATOR_HOST_RUNNER)
            snprintf(out, cap,
                     "FC-GMK profile refused (status %d); it needs NES 2.0 header bytes 9 and 15 "
                     "zero and NTSC timing (--region ntsc for a dual-region header); correct the "
                     "header, or omit --board for another mapper 69 game",
                     (int)NESTURBATOR_ERR_CARTRIDGE);
        else
            snprintf(out, cap, "%s",
                     "this mapper 69 header does not fit FC-GMK: it needs NES 2.0 header bytes 9 "
                     "and 15 zero and Region preference NTSC for a dual-region header; correct "
                     "it, or set Cartridge board to Default for another game, and reload");
        return;
    }
    /* Every other refusal on the FC-GMK board keeps its board-wide sentence. */
    if (board == NESTURBATOR_BOARD_FC_GMK && info->check != NESTURBATOR_CART_CHECK_OK &&
        info->check <= NESTURBATOR_CART_CHECK_MAPPER_UNSUPPORTED) {
        fc_gmk(info->mapper, front, out, cap);
        return;
    }
    switch (info->check) {
    case NESTURBATOR_CART_CHECK_HEADER:
        snprintf(out, cap,
                 "not an iNES image: the file is shorter than 16 bytes, above 64 MiB, or "
                 "lacks the NES magic");
        return;
    case NESTURBATOR_CART_CHECK_FLAGS7:
        snprintf(out, cap, "unrecognised header format in flags 7");
        return;
    case NESTURBATOR_CART_CHECK_FOUR_SCREEN:
        snprintf(out, cap, "four-screen cartridges are not supported");
        return;
    case NESTURBATOR_CART_CHECK_MAPPER_RANGE:
        /* The default board refuses one mapper 69 shape, FC-GMK's, at NTSC only. */
        if (info->mapper == 69u) {
            snprintf(out, cap, "%s",
                     front == NESTURBATOR_HOST_RUNNER
                         ? "this mapper 69 layout needs FC-GMK for its sound at NTSC (--board "
                           "fc-gmk); a European release plays with Region set to PAL (--region pal)"
                         : "this mapper 69 layout needs the core option Cartridge board set to "
                           "FC-GMK for its NTSC sound (change it and reload); a European release "
                           "plays with Region preference set to PAL");
            return;
        }
        snprintf(out, cap, "mapper %u is not supported; " MAPPER_LIST, (unsigned)info->mapper);
        return;
    case NESTURBATOR_CART_CHECK_NES2_RESERVED:
        snprintf(out, cap, "NES 2.0 header reserved bytes are not zero");
        return;
    case NESTURBATOR_CART_CHECK_NES2_TIMING_STRICT:
        snprintf(out, cap, "the strict loader requires NES 2.0 timing byte 12 to be zero");
        return;
    case NESTURBATOR_CART_CHECK_DENDY:
        snprintf(out, cap, "Dendy timing is not supported");
        return;
    case NESTURBATOR_CART_CHECK_REGION_CONFLICT:
        snprintf(out, cap, "region conflict: the header declares %s, the region preference is %s",
                 info->timing == 1u ? "PAL" : "NTSC",
                 preference == NESTURBATOR_REGION_PREFERENCE_PAL ? "PAL" : "NTSC");
        return;
    case NESTURBATOR_CART_CHECK_SIZE_FIELD:
        snprintf(out, cap, "the NES 2.0 size fields are out of range");
        return;
    case NESTURBATOR_CART_CHECK_CHR_RAM_SHAPE:
        snprintf(out, cap, "the NES 2.0 CHR RAM field is not supported");
        return;
    case NESTURBATOR_CART_CHECK_INES1_DIRTY:
        snprintf(out, cap, "iNES 1 header sets console type or reserved bytes");
        return;
    case NESTURBATOR_CART_CHECK_TRAINER:
        snprintf(out, cap, "mapper %u trainer is not supported", (unsigned)info->mapper);
        return;
    case NESTURBATOR_CART_CHECK_PROFILE_MAPPER:
    case NESTURBATOR_CART_CHECK_MAPPER_UNSUPPORTED:
        snprintf(out, cap, "mapper %u is not supported; " MAPPER_LIST, (unsigned)info->mapper);
        return;
    case NESTURBATOR_CART_CHECK_PROFILE_SUBMAPPER:
        if (info->mapper == 4u && info->submapper == 1u)
            snprintf(out, cap, "MMC6 (mapper 4, submapper 1) is not supported");
        else
            snprintf(out, cap, "mapper %u submapper %u is not supported", (unsigned)info->mapper,
                     (unsigned)info->submapper);
        return;
    case NESTURBATOR_CART_CHECK_PROFILE_CHR_RAM:
        if (info->chr_is_ram != 0u)
            snprintf(out, cap, "mapper %u CHR RAM is not supported", (unsigned)info->mapper);
        else
            snprintf(out, cap, "mapper %u needs CHR RAM", (unsigned)info->mapper);
        return;
    case NESTURBATOR_CART_CHECK_PROFILE_CHR_SIZE:
        snprintf(out, cap, "mapper %u CHR size %u is not supported", (unsigned)info->mapper,
                 (unsigned)info->chr_size);
        return;
    case NESTURBATOR_CART_CHECK_PROFILE_PRG_SIZE:
        snprintf(out, cap, "mapper %u PRG size %u is not supported", (unsigned)info->mapper,
                 (unsigned)info->prg_size);
        return;
    case NESTURBATOR_CART_CHECK_PROFILE_RAM:
        snprintf(out, cap, "mapper %u cartridge RAM shape is not supported",
                 (unsigned)info->mapper);
        return;
    case NESTURBATOR_CART_CHECK_PROFILE_BATTERY:
        snprintf(out, cap, "mapper %u battery-backed RAM is not supported", (unsigned)info->mapper);
        return;
    case NESTURBATOR_CART_CHECK_PAL_BOARD:
        if (info->submapper != 0u)
            snprintf(out, cap, "mapper %u submapper %u is not supported with PAL timing",
                     (unsigned)info->mapper, (unsigned)info->submapper);
        else
            snprintf(out, cap, "mapper %u is not supported with PAL timing",
                     (unsigned)info->mapper);
        return;
    case NESTURBATOR_CART_CHECK_FILE_LENGTH:
        snprintf(out, cap, "file length does not match the header sizes");
        return;
    case NESTURBATOR_CART_CHECK_OK:
    default:
        generic(out, cap);
        return;
    }
}

/* The regional convenience: report the regional loader's check and format it. The runner asks
 * the diagnostic directly with the mode it actually used; this wrapper serves a host that only
 * has the image, as the libretro adapter does. */
void nesturbator_host_reject_reason(const uint8_t *data, size_t size, enum nesturbator_board board,
                                    enum nesturbator_region_preference preference,
                                    enum nesturbator_host_front front, char *out, size_t cap)
{
    nesturbator_cartridge_check_info info;

    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    if (nesturbator_check_cartridge_image(data, size, board, preference,
                                          NESTURBATOR_LOAD_MODE_REGIONAL,
                                          &info) != NESTURBATOR_OK) {
        /* check 0 is OK, so the formatter writes the defensive generic line. */
        info.check = NESTURBATOR_CART_CHECK_OK;
    }
    nesturbator_host_reject_reason_info(&info, board, preference, front, out, cap);
}
