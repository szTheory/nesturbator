/* Fuzz and replay the public cartridge load/unload lifecycle.
 *
 * Input beginning "GMK" (at least four bytes) is a descriptor for explicit FC-GMK selection, since
 * the image is larger than a fuzzer input: byte 3 bits 0-1 pick the length (exact, one byte short,
 * one byte long; 3 is exact), bits 2-3 modulo 3 the region preference (AUTO, NTSC, PAL), then
 * pairs of (header offset, XOR value) patch the 16-byte header of the fc_gmk_fixture.h image.
 * Every other input is the cartridge image itself. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(__APPLE__) || defined(__linux__)
#include <sys/resource.h>
#endif
#include "../fc_gmk_fixture.h"
#include "failure_control.h"
#include "nesturbator.h"

#define NESTURBATOR_REPLAY_NAME "fuzz.rom_loader"
#define NESTURBATOR_FUZZ_ACCEPTANCE 1

static int nt_last_accepted;
int nt_replay_last_accepted(void);

int nt_replay_last_accepted(void)
{
    return nt_last_accepted;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

#ifdef NESTURBATOR_FUZZ_METRICS
static uint64_t nt_metric_inputs;
static uint64_t nt_metric_accepted;
static uint64_t nt_metric_api_operations;

static uint64_t nt_metric_peak_rss_bytes(void)
{
#if defined(__APPLE__) || defined(__linux__)
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) != 0 || usage.ru_maxrss < 0)
        return 0u;
#if defined(__APPLE__)
    return (uint64_t)usage.ru_maxrss;
#else
    return (uint64_t)usage.ru_maxrss * 1024u;
#endif
#else
    return 0u;
#endif
}

void nt_replay_report_metrics(void);
void nt_replay_report_metrics(void)
{
    printf("METRICS target=rom-loader inputs=%llu accepted=%llu refused=%llu api_operations=%llu "
           "frame_calls=0 frame_ok=0 frame_jam=0 guest_ticks=0 peak_rss_bytes=%llu\n",
           (unsigned long long)nt_metric_inputs, (unsigned long long)nt_metric_accepted,
           (unsigned long long)(nt_metric_inputs - nt_metric_accepted),
           (unsigned long long)nt_metric_api_operations,
           (unsigned long long)nt_metric_peak_rss_bytes());
}
#endif

/* Builds the descriptor's image in a buffer of exactly its length, so ASan sees any over-read. */
static nesturbator_status nt_load_fc_gmk(nesturbator *inst, const uint8_t *data, size_t size)
{
    static const enum nesturbator_region_preference regions[3] = {
        NESTURBATOR_REGION_PREFERENCE_AUTO, NESTURBATOR_REGION_PREFERENCE_NTSC,
        NESTURBATOR_REGION_PREFERENCE_PAL};
    const unsigned mode = data[3];
    const size_t length =
        FC_GMK_FIXTURE_IMAGE_SIZE - ((mode & 3u) == 1u ? 1u : 0u) + ((mode & 3u) == 2u ? 1u : 0u);
    uint8_t *full = (uint8_t *)malloc(FC_GMK_FIXTURE_IMAGE_SIZE);
    uint8_t *image = (uint8_t *)calloc(length, 1u);
    nesturbator_status status;
    if (full == NULL || image == NULL)
        abort(); /* returning would look like a refusal */
    fc_gmk_fixture_make(full);
    for (size_t i = 4u; i + 1u < size; i += 2u)
        full[data[i] & 15u] ^= data[i + 1u];
    memcpy(image, full, length < FC_GMK_FIXTURE_IMAGE_SIZE ? length : FC_GMK_FIXTURE_IMAGE_SIZE);
    free(full);
    status = nesturbator_load_cartridge_board(inst, image, length, NESTURBATOR_BOARD_FC_GMK,
                                              regions[((mode >> 2) & 3u) % 3u]);
    free(image);
    return status;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    const int fc_gmk = size >= 4u && memcmp(data, "GMK", 3u) == 0;
    nesturbator *inst = NULL;
    nesturbator_config config = {0};
    nesturbator_status load_status;
    nt_last_accepted = 0;
    config.size = (uint32_t)sizeof config;
    config.abi = NESTURBATOR_ABI_VERSION;
#ifdef NESTURBATOR_FUZZ_METRICS
    nt_metric_inputs++;
    nt_metric_api_operations++;
#endif
    nt_fuzz_trace_operation("nesturbator_create");
    if (nesturbator_create(&config, &inst) != NESTURBATOR_OK)
        return 0;
#ifdef NESTURBATOR_FUZZ_METRICS
    nt_metric_api_operations++;
#endif
    nt_fuzz_trace_operation(fc_gmk ? "nesturbator_load_cartridge_board"
                                   : "nesturbator_load_cartridge");
    load_status =
        fc_gmk ? nt_load_fc_gmk(inst, data, size) : nesturbator_load_cartridge(inst, data, size);
#ifdef NESTURBATOR_FUZZ_METRICS
    if (load_status == NESTURBATOR_OK)
        nt_metric_accepted++;
#endif
    nt_last_accepted = load_status == NESTURBATOR_OK;
    if (nt_last_accepted && nt_fuzz_control_matches("rom-loader", data, size, 16u, 0x4cu))
        nt_fuzz_control_crash("rom-loader");
#ifdef NESTURBATOR_FUZZ_METRICS
    nt_metric_api_operations++;
#endif
    nt_fuzz_trace_operation("nesturbator_unload_cartridge");
    nesturbator_unload_cartridge(inst);
#ifdef NESTURBATOR_FUZZ_METRICS
    nt_metric_api_operations++;
#endif
    nt_fuzz_trace_operation("nesturbator_destroy");
    nesturbator_destroy(inst);
    return 0;
}

#include "replay_main.h"
