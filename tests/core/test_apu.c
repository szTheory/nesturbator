/* SND-01: a CPU-programmed pulse reaches the public caller-owned PCM buffer. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/internal.h"
#include "nesturbator.h"
#include "../check.h"
#include "../state_test.h"

#define FRAME_SAMPLES 798u
#define FCGMK_APU_IMAGE_SIZE (16u + 262144u + 131072u)
static uint16_t pixels[256u * 240u];
static int16_t samples[FRAME_SAMPLES];
static int16_t pal_samples[1024u];
static int16_t fcgmk_pcm[16u];
static int16_t fcgmk_frame_pcm[1024u];
static uint8_t fcgmk_apu_image[FCGMK_APU_IMAGE_SIZE];

struct apu_transition_trace {
    uint64_t cycle[8];
    int32_t level[8];
    uint32_t count;
};

static void observe_apu_transition(void *context, uint64_t cycle, int32_t level)
{
    struct apu_transition_trace *trace = context;
    if (trace->count < sizeof trace->cycle / sizeof trace->cycle[0]) {
        trace->cycle[trace->count] = cycle;
        trace->level[trace->count] = level;
        trace->count++;
    }
}

static void make_image(uint8_t *image, size_t size)
{
    memset(image, 0, size);
    memcpy(image, "NES\032", 4u);
    image[4] = 1u;
    image[5] = 1u;
    /* LDA #1; STA $4015; LDA #$BF; STA $4000; timer=$008; enable pulse. */
    static const uint8_t program[] = {0xa9u, 0x01u, 0x8du, 0x15u, 0x40u, 0xa9u, 0xbfu, 0x8du,
                                      0x00u, 0x40u, 0xa9u, 0x08u, 0x8du, 0x02u, 0x40u, 0xa9u,
                                      0x00u, 0x8du, 0x03u, 0x40u, 0x4cu, 0x14u, 0x80u};
    memcpy(image + 16u, program, sizeof program);
    image[16u + 0x3ffcu] = 0u;
    image[16u + 0x3ffdu] = 0x80u;
}

static nesturbator *make(void)
{
    nesturbator_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    nesturbator *inst = NULL;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    return inst;
}

static struct nesturbator *make_fcgmk_apu(uint8_t run_program)
{
    nesturbator_config cfg;
    nesturbator *inst = NULL;
    memset(fcgmk_apu_image, 0, sizeof fcgmk_apu_image);
    memcpy(fcgmk_apu_image, "NES\032", 4u);
    fcgmk_apu_image[4] = 0x10u;
    fcgmk_apu_image[5] = 0x10u;
    fcgmk_apu_image[6] = 0x50u;
    fcgmk_apu_image[7] = 0x40u;

    size_t fixed_bank = 16u + 31u * 8192u;
    if (run_program != 0u) {
        static const uint8_t program[] = {
            0xa9u, 0x08u, 0x8du, 0x00u, 0xc0u, 0xa9u, 0x0cu, 0x8du, 0x00u, 0xe0u, 0xa9u,
            0x07u, 0x8du, 0x00u, 0xc0u, 0xa9u, 0x38u, 0x8du, 0x00u, 0xe0u, 0xa9u, 0x00u,
            0x8du, 0x00u, 0xc0u, 0xa9u, 0xffu, 0x8du, 0x00u, 0xe0u, 0xa9u, 0x01u, 0x8du,
            0x00u, 0xc0u, 0xa9u, 0x03u, 0x8du, 0x00u, 0xe0u, 0x4cu, 0x28u, 0xe0u,
        };
        memset(fcgmk_apu_image + fixed_bank, 0xeau, 8192u);
        memcpy(fcgmk_apu_image + fixed_bank, program, sizeof program);
        fcgmk_apu_image[fixed_bank + 0x1ffau] = 0x28u;
        fcgmk_apu_image[fixed_bank + 0x1ffbu] = 0xe0u;
        fcgmk_apu_image[fixed_bank + 0x1ffeu] = 0x28u;
        fcgmk_apu_image[fixed_bank + 0x1fffu] = 0xe0u;
    }
    fcgmk_apu_image[fixed_bank + 0x1ffcu] = 0x00u;
    fcgmk_apu_image[fixed_bank + 0x1ffdu] = 0xe0u;

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &inst), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge_board(inst, fcgmk_apu_image, sizeof fcgmk_apu_image,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_OK);
    return (struct nesturbator *)inst;
}

/* A native pulse edge, PSG divider rollover, PSG volume write and due PCM
   sample all meet at CPU cycle 15. Their combined one-third level is captured
   after both oscillators and the register write have taken effect. */
static void test_fcgmk_coalesces_native_psg_and_due_sample(void)
{
    struct nesturbator *nes = make_fcgmk_apu(0u);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    CHECK_EQ_U64(nes->cpu_cycle, 0u);
    for (uint32_t cycle = 0u; cycle < 15u; ++cycle)
        (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_U64(nes->cpu_cycle, 15u);

    struct nesturbator__psg_5b *psg = &nes->mapper.reg.fc_gmk.psg;
    psg->regs[0] = 0xffu;
    psg->regs[1] = 0x03u;
    psg->regs[2] = 0xffu;
    psg->regs[3] = 0x03u;
    psg->regs[4] = 0xffu;
    psg->regs[5] = 0x03u;
    psg->regs[7] = 0x38u;
    psg->regs[8] = 0u;
    psg->regs[9] = 0u;
    psg->regs[10] = 0u;
    psg->tone_count[0] = 1022u;
    psg->tone_outputs = 0u;
    psg->select = 8u;

    nes->apu.enabled = 1u;
    nes->apu.pulse_clock_phase = 1u;
    nes->apu.pulse[0].reg[0] = 0x1fu;
    nes->apu.pulse[0].phase = 6u;
    nes->apu.pulse[0].timer = 0x700u;
    nes->apu.pulse[0].counter = 0u;
    nes->apu.pulse[0].length = 1u;
    nes->apu.sample_phase =
        NESTURBATOR_AUDIO_TICKS_PER_PERIOD - 24u * NESTURBATOR_AUDIO_SAMPLES_PER_PERIOD;
    nes->apu.sample_output = fcgmk_pcm;
    nes->apu.sample_limit = sizeof fcgmk_pcm / sizeof fcgmk_pcm[0];
    nes->apu.sample_count = 0u;
    memset(fcgmk_pcm, 0, sizeof fcgmk_pcm);
    memset(&nes->synth, 0, sizeof nes->synth);
    struct apu_transition_trace trace = {{0u}, {0}, 0u};
    nesturbator__apu_set_transition_sink(nes, observe_apu_transition, &trace);

    nesturbator__bus_write(nes, 0xe000u, 12u);
    CHECK_EQ_U64(nes->cpu_cycle, 16u);
    CHECK_EQ_U64(nes->apu.pulse[0].phase, 7u);
    CHECK_EQ_U64(psg->tone_count[0], 0u);
    CHECK_EQ_U64(psg->tone_outputs & 1u, 1u);
    CHECK_EQ_U64(psg->regs[8], 12u);
    CHECK_EQ_U64(nesturbator__apu_mixed_level(nes), 4895u);
    CHECK_EQ_U64(nesturbator__mapper_fc_gmk_audio_level(nes), 4216u);
    CHECK_EQ_U64(nes->synth.mixed_level, 3037u);
    CHECK_EQ_U64(nes->apu.sample_count, 1u);
    CHECK_EQ_U64(nes->apu.sample_phase, 0u);
    CHECK_EQ_U64(trace.count, 1u);
    CHECK_EQ_U64(trace.cycle[0], 15u);
    CHECK_EQ_U64(trace.level[0], 3037u);

    for (uint32_t guard = 0u; nes->apu.sample_count < 9u && guard < 400u; ++guard)
        (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_U64(nes->apu.sample_count, 9u);
    CHECK_EQ_U64(trace.count, 1u);
    nesturbator__apu_end_frame(nes);
    static const int16_t expected[9] = {0, 1, -2, 5, -9, 19, -42, 193, 2282};
    for (uint32_t sample = 0u; sample < 9u; ++sample)
        CHECK_EQ_U64((uint16_t)fcgmk_pcm[sample], (uint16_t)expected[sample]);
    nesturbator_destroy((nesturbator *)nes);
}

/* Three maximum PSG channels plus a saturated native mix are still scaled
   below full scale before the shared synth filters see the transition. */
static void test_fcgmk_combined_level_preserves_filter_headroom(void)
{
    struct nesturbator *nes = make_fcgmk_apu(0u);
    CHECK(nes != NULL);
    if (nes == NULL)
        return;

    nes->apu.enabled = 0x0fu;
    nes->apu.pulse_clock_phase = 1u;
    for (unsigned channel = 0u; channel < 2u; ++channel) {
        nes->apu.pulse[channel].reg[0] = 0xdfu;
        nes->apu.pulse[channel].phase = 0u;
        nes->apu.pulse[channel].timer = 0x700u;
        nes->apu.pulse[channel].counter = 1000u;
        nes->apu.pulse[channel].length = 1u;
    }
    nes->apu.triangle.timer = 2u;
    nes->apu.triangle.counter = 1000u;
    nes->apu.triangle.length = 1u;
    nes->apu.triangle.linear = 1u;
    nes->apu.noise.reg[0] = 0x1fu;
    nes->apu.noise.counter = 1000u;
    nes->apu.noise.lfsr = 0u;
    nes->apu.noise.length = 1u;
    nes->apu.dmc.output = 127u;
    CHECK_EQ_U64(nesturbator__apu_mixed_level(nes), 32767u);

    struct nesturbator__psg_5b *psg = &nes->mapper.reg.fc_gmk.psg;
    psg->regs[7] = 0u;
    psg->regs[8] = 0x0fu;
    psg->regs[9] = 0x0fu;
    psg->regs[10] = 0x0fu;
    psg->tone_outputs = 7u;
    psg->noise_lfsr = 1u;
    psg->select = 8u;
    CHECK_EQ_U64(nesturbator__mapper_fc_gmk_audio_level(nes), 35647u);

    nes->apu.sample_phase =
        NESTURBATOR_AUDIO_TICKS_PER_PERIOD - 24u * NESTURBATOR_AUDIO_SAMPLES_PER_PERIOD;
    nes->apu.sample_output = fcgmk_pcm;
    nes->apu.sample_limit = sizeof fcgmk_pcm / sizeof fcgmk_pcm[0];
    nes->apu.sample_count = 0u;
    memset(fcgmk_pcm, 0, sizeof fcgmk_pcm);
    memset(&nes->synth, 0, sizeof nes->synth);
    struct apu_transition_trace trace = {{0u}, {0}, 0u};
    nesturbator__apu_set_transition_sink(nes, observe_apu_transition, &trace);
    nesturbator__bus_write(nes, 0xe000u, 0x0fu);
    CHECK_EQ_U64(nes->synth.mixed_level, 22805u);
    CHECK_EQ_U64(trace.count, 1u);
    CHECK_EQ_U64(trace.level[0], 22805u);
    for (uint32_t guard = 0u; nes->apu.sample_count < 16u && guard < 700u; ++guard)
        (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_U64(nes->apu.sample_count, 16u);
    nesturbator__apu_end_frame(nes);
    unsigned nonzero = 0u;
    for (uint32_t sample = 0u; sample < 16u; ++sample) {
        CHECK(fcgmk_pcm[sample] != INT16_MAX);
        CHECK(fcgmk_pcm[sample] != INT16_MIN);
        nonzero += fcgmk_pcm[sample] != 0;
    }
    CHECK(nonzero != 0u);
    nesturbator_destroy((nesturbator *)nes);
}

static void test_fcgmk_public_frame_emits_pcm(void)
{
    nesturbator *inst = (nesturbator *)make_fcgmk_apu(1u);
    CHECK(inst != NULL);
    if (inst == NULL)
        return;

    nesturbator_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = pixels;
    io.video_pitch = 256u;
    io.audio = fcgmk_frame_pcm;
    io.audio_capacity = sizeof fcgmk_frame_pcm / sizeof fcgmk_frame_pcm[0];
    CHECK_EQ_U64(nesturbator_run_frame(inst, &io), NESTURBATOR_OK);
    CHECK(io.audio_count != 0u);
    unsigned nonzero = 0u;
    for (uint32_t sample = 0u; sample < io.audio_count; ++sample)
        nonzero += fcgmk_frame_pcm[sample] != 0;
    CHECK(nonzero != 0u);
    nesturbator_destroy(inst);
}

static void test_public_pulse_pcm(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    nesturbator *inst = make();
    CHECK(image != NULL);
    if (image == NULL || inst == NULL) {
        free(image);
        nesturbator_destroy(inst);
        return;
    }
    make_image(image, image_size);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
    nesturbator_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = pixels;
    io.video_pitch = 256u;
    io.audio = samples;
    io.audio_capacity = FRAME_SAMPLES;
    CHECK_EQ_U64(nesturbator_run_frame(inst, &io), NESTURBATOR_OK);
    CHECK_EQ_U64(io.audio_count, FRAME_SAMPLES);
    unsigned nonzero = 0u;
    for (uint32_t i = 0u; i < io.audio_count; i++)
        nonzero += samples[i] != 0;
    static const int16_t expected[] = {0, 0, 0, 3, -10, 25, -52, 106};
    for (uint32_t i = 0u; i < sizeof expected / sizeof expected[0]; i++)
        CHECK_EQ_U64((uint16_t)samples[i], (uint16_t)expected[i]);
    CHECK(nonzero > 0u);
    nesturbator_destroy(inst);
    free(image);
}

static void reject_invalid_pal_fields(nesturbator *pal, const uint8_t *state, uint8_t *copy,
                                      size_t size)
{
    struct nesturbator__state_bound bounds[512];
    size_t bound_count = nesturbator__state_bounds(pal, bounds, 512u);
    unsigned cases = 0u;
    CHECK(bound_count <= 512u);
    for (size_t i = 0u; i < bound_count && i < 512u; ++i) {
        const struct nesturbator__state_bound *bound = &bounds[i];
        if (bound->width != 2u || (bound->hi != 1024 && bound->hi != 311))
            continue;
        memcpy(copy, state, size);
        copy[bound->offset] = 0xffu;
        copy[bound->offset + 1u] = 0xffu;
        st_recrc(copy, size);
        st_refused(pal, copy, size, NESTURBATOR_ERR_STATE_INVALID);
        if (bound->hi == 1024) {
            memcpy(copy, state, size);
            copy[bound->offset + 2u * 1024u] = 1u;
            st_recrc(copy, size);
            st_refused(pal, copy, size, NESTURBATOR_ERR_STATE_INVALID);
        }
        cases++;
    }
    CHECK_EQ_U64(cases, 2u);
}

static void test_pal_state_continuation(void)
{
    static uint8_t image[16u + 32768u + 8192u];
    static uint16_t restored_pixels[256u * 240u];
    static int16_t restored_samples[1024u];
    nesturbator *pal = make();
    nesturbator *restored = make();
    nesturbator *ntsc = make();
    make_image(image, sizeof image);
    image[4] = 2u;
    image[6] = 0x42u; /* MMC3 with battery-backed PRG RAM. */
    image[7] = 0x08u;
    image[10] = 0x70u;
    image[12] = 2u;
    image[16u + 0x7ffdu] = 0x80u;
    CHECK_EQ_U64(nesturbator_load_cartridge_region(pal, image, sizeof image,
                                                   NESTURBATOR_REGION_PREFERENCE_PAL),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(restored, image, sizeof image,
                                                   NESTURBATOR_REGION_PREFERENCE_PAL),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(ntsc, image, sizeof image,
                                                   NESTURBATOR_REGION_PREFERENCE_NTSC),
                 NESTURBATOR_OK);
    /* Enable write access to MMC3 PRG RAM on each instance. */
    nesturbator__bus_write(pal, 0xa001u, 0x80u);
    nesturbator__bus_write(ntsc, 0xa001u, 0x80u);
    nesturbator__bus_write(pal, 0x6000u, 0x56u);
    nesturbator__bus_write(ntsc, 0x6000u, 0xa9u);
    CHECK_EQ_U64(nesturbator_save_generation(pal), 1u);
    CHECK_EQ_U64(nesturbator_save_generation(ntsc), 1u);

    nesturbator_frame live = {0};
    live.size = (uint32_t)sizeof live;
    live.video = pixels;
    live.video_pitch = 256u;
    live.audio = pal_samples;
    live.audio_capacity = 1024u;
    nesturbator_frame replay = live;
    replay.video = restored_pixels;
    replay.audio = restored_samples;
    for (unsigned frame = 0u; frame < 8u; ++frame)
        CHECK_EQ_U64(nesturbator_run_frame(pal, &live), NESTURBATOR_OK);

    /* Arm a real DMC sample and pass only ordinary reads until the request is pending. */
    nesturbator__bus_write(pal, 0x4010u, 0x0fu);
    nesturbator__bus_write(pal, 0x4012u, 0x00u);
    nesturbator__bus_write(pal, 0x4013u, 0x00u);
    nesturbator__bus_write(pal, 0x4015u, 0x11u);
    /* Stage clocks without draining a host frame, as PAL soft reset does. */
    int16_t sink = 0;
    nesturbator__apu_begin_frame(pal, &sink, 0u);
    for (unsigned cycle = 0u; cycle < 100u; ++cycle)
        (void)nesturbator__bus_read(pal, 0u);
    nesturbator__apu_end_frame(pal);
    CHECK_EQ_U64(pal->apu.dmc.dma_pending, 1u);
    CHECK(pal->synth.pcm_count > 0u);
    unsigned nonzero = 0u;
    for (uint16_t i = 0u; i < pal->synth.pcm_count; ++i)
        nonzero += pal->synth.pcm[(pal->synth.pcm_read + i) & 1023u] != 0;
    CHECK(nonzero > 0u);

    size_t pal_size = nesturbator_state_size(pal);
    size_t ntsc_size = nesturbator_state_size(ntsc);
    CHECK_EQ_U64(pal_size, ntsc_size + 2050u);
    uint8_t *state = malloc(pal_size);
    uint8_t *copy = malloc(pal_size);
    uint8_t *ntsc_state = malloc(ntsc_size);
    CHECK(state != NULL && copy != NULL && ntsc_state != NULL);
    if (state != NULL && copy != NULL && ntsc_state != NULL && pal_size > 64u && ntsc_size > 64u) {
        CHECK_EQ_U64(nesturbator_save_state(pal, state, pal_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(ntsc, ntsc_state, ntsc_size), NESTURBATOR_OK);
        CHECK_EQ_U64(le32(state + 24u), le32(ntsc_state + 24u));
        st_refused(pal, ntsc_state, ntsc_size, NESTURBATOR_ERR_STATE_CARTRIDGE);
        st_refused(ntsc, state, pal_size, NESTURBATOR_ERR_STATE_CARTRIDGE);
        reject_invalid_pal_fields(pal, state, copy, pal_size);
        memcpy(copy, state, pal_size);
        memset(copy + 32u, 0xff, 8u);
        st_recrc(copy, pal_size);
        st_refused(pal, copy, pal_size, NESTURBATOR_ERR_STATE_INVALID);
        memcpy(copy, state, pal_size);
        copy[8] = 11u;
        st_recrc(copy, pal_size);
        st_refused(pal, copy, pal_size, NESTURBATOR_ERR_STATE_FORMAT);

        CHECK_EQ_U64(nesturbator_load_state(restored, state, pal_size), NESTURBATOR_OK);
        CHECK_EQ_U64(restored->synth.pcm_count, pal->synth.pcm_count);
        CHECK_EQ_U64(restored->apu.dmc.dma_pending, 1u);
        for (unsigned frame = 0u; frame < 4u; ++frame) {
            CHECK_EQ_U64(nesturbator_run_frame(pal, &live), NESTURBATOR_OK);
            CHECK_EQ_U64(nesturbator_run_frame(restored, &replay), NESTURBATOR_OK);
            CHECK_EQ_U64(live.audio_count, replay.audio_count);
            CHECK_EQ_U64(live.frame_number, replay.frame_number);
            CHECK_EQ_U64(live.ticks, replay.ticks);
            CHECK(memcmp(pixels, restored_pixels, sizeof pixels) == 0);
            CHECK(memcmp(pal_samples, restored_samples, live.audio_count * sizeof pal_samples[0]) ==
                  0);
        }
        CHECK_EQ_U64(nesturbator_save_state(pal, state, pal_size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(restored, copy, pal_size), NESTURBATOR_OK);
        CHECK(memcmp(state, copy, pal_size) == 0);
    }
    free(state);
    free(copy);
    free(ntsc_state);
    nesturbator_destroy(pal);
    nesturbator_destroy(restored);
    nesturbator_destroy(ntsc);
}

static void test_pal_public_pcm_cycle_continuity(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    nesturbator *inst = make();
    CHECK(image != NULL);
    CHECK(inst != NULL);
    if (image == NULL || inst == NULL) {
        free(image);
        nesturbator_destroy(inst);
        return;
    }
    make_image(image, image_size);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, image_size,
                                                   NESTURBATOR_REGION_PREFERENCE_PAL),
                 NESTURBATOR_OK);
    struct nesturbator *nes = (struct nesturbator *)inst;
    uint64_t emitted = 0u;
    unsigned silent_frames = 0u;
    for (uint64_t frame = 0u; frame < 8u; ++frame) {
        nesturbator_frame io;
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = pixels;
        io.video_pitch = 256u;
        io.audio = pal_samples;
        io.audio_capacity = 1024u;
        CHECK_EQ_U64(nesturbator_run_frame(inst, &io), NESTURBATOR_OK);
        uint64_t cumulative = (frame + 1u) * UINT64_C(1063920) * UINT64_C(640) / UINT64_C(709379);
        uint64_t previous = frame * UINT64_C(1063920) * UINT64_C(640) / UINT64_C(709379);
        CHECK_EQ_U64(io.audio_count, cumulative - previous);
        emitted += io.audio_count;

        unsigned nonzero = 0u;
        for (uint32_t sample = 0u; sample < io.audio_count; ++sample)
            nonzero += pal_samples[sample] != 0;
        silent_frames += nonzero == 0u;

        /* Every PAL sample edge follows the CPU-cycle clock, including cycles
           beyond the nominal frame endpoint. The ring remainder is the exact
           generated-minus-published difference. */
        uint64_t generated_numerator = nes->cpu_cycle * UINT64_C(32) * UINT64_C(640);
        CHECK_EQ_U64(nes->apu.sample_phase, generated_numerator % UINT64_C(709379));
        uint64_t generated_samples = generated_numerator / UINT64_C(709379);
        CHECK(generated_samples >= emitted);
        if (generated_samples >= emitted)
            CHECK_EQ_U64(nes->synth.pcm_count, generated_samples - emitted);
        CHECK_EQ_U64(nes->audio_rem,
                     ((frame + 1u) * UINT64_C(1063920) * UINT64_C(640)) % UINT64_C(709379));
        CHECK_EQ_U64(nes->synth.overflow, 0u);
    }
    CHECK_EQ_U64(emitted, 7678u);
    CHECK_EQ_U64(silent_frames, 0u);

    CHECK_EQ_U64(nesturbator_reset(inst), NESTURBATOR_OK);
    uint64_t generated_numerator = nes->cpu_cycle * UINT64_C(32) * UINT64_C(640);
    uint64_t generated_samples = generated_numerator / UINT64_C(709379);
    CHECK_EQ_U64(nes->apu.sample_phase, generated_numerator % UINT64_C(709379));
    CHECK(generated_samples >= emitted);
    if (generated_samples >= emitted)
        CHECK_EQ_U64(nes->synth.pcm_count, generated_samples - emitted);
    CHECK_EQ_U64(nes->synth.overflow, 0u);

    nesturbator_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = pixels;
    io.video_pitch = 256u;
    io.audio = pal_samples;
    io.audio_capacity = 1024u;
    CHECK_EQ_U64(nesturbator_run_frame(inst, &io), NESTURBATOR_OK);
    uint64_t cumulative = UINT64_C(9) * UINT64_C(1063920) * UINT64_C(640) / UINT64_C(709379);
    CHECK_EQ_U64(io.audio_count, cumulative - UINT64_C(7678));
    emitted += io.audio_count;
    generated_numerator = nes->cpu_cycle * UINT64_C(32) * UINT64_C(640);
    generated_samples = generated_numerator / UINT64_C(709379);
    CHECK_EQ_U64(nes->apu.sample_phase, generated_numerator % UINT64_C(709379));
    CHECK(generated_samples >= emitted);
    if (generated_samples >= emitted)
        CHECK_EQ_U64(nes->synth.pcm_count, generated_samples - emitted);
    CHECK_EQ_U64(nes->synth.overflow, 0u);

    nesturbator_destroy(inst);
    free(image);
}

static void test_documented_channel_sequences(void)
{
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;
    CHECK_EQ_U64(nes->apu.noise.lfsr, 0u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 0u), 0u);
    CHECK_EQ_U64(nesturbator__apu_mixed_level(nes), 0u);
    nes->apu.enabled = 4u;
    nes->apu.triangle.length = 1u;
    nes->apu.triangle.linear = 1u;
    nes->apu.triangle.timer = 2u;
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 2u), 15u);
    CHECK_EQ_U64(nesturbator__apu_mixed_level(nes), 8074u);
    nes->apu.dmc.output = 127u;
    CHECK_EQ_U64(nesturbator__apu_mixed_level(nes), 22325u);
    memset(&nes->apu, 0, sizeof nes->apu);
    nesturbator__synth_reset(nes);

    /* Independent pulse units: their own duty phase, timer and enable bit. */
    nesturbator__apu_write(nes, 0x4015u, 0x03u);
    nesturbator__apu_write(nes, 0x4000u, 0x9fu);
    nesturbator__apu_write(nes, 0x4002u, 8u);
    nesturbator__apu_write(nes, 0x4003u, 0x08u);
    nesturbator__apu_write(nes, 0x4004u, 0x5bu);
    nesturbator__apu_write(nes, 0x4006u, 8u);
    nesturbator__apu_write(nes, 0x4007u, 0x08u);
    nes->apu.pulse[0].phase = 4u;
    nes->apu.pulse[1].phase = 7u;
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 0u), 15u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 1u), 11u);
    /* The APU timer edge clocks at M2 fall before the register decode in the
       same bus cycle; the high-register write then restarts phase at zero. */
    nes->apu.pulse[0].phase = 2u;
    nes->apu.pulse[0].counter = 0u;
    nesturbator__bus_write(nes, 0x4003u, 0x08u);
    CHECK_EQ_U64(nes->apu.pulse[0].phase, 0u);
    nes->apu.pulse[0].timer = 7u;
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 0u), 0u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 1u), 11u);

    /* Envelope restart, sweep target and half-frame length countdown. */
    nesturbator__apu_write(nes, 0x4015u, 0x01u);
    nesturbator__apu_write(nes, 0x4000u, 0x0fu);
    nesturbator__apu_write(nes, 0x4002u, 8u);
    nesturbator__apu_write(nes, 0x4003u, 0x08u);
    nesturbator__apu_write(nes, 0x4001u, 0x89u); /* enable, negate, shift by one */
    nes->apu.frame_cycle = 14912u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.pulse[0].env_decay, 15u);
    CHECK_EQ_U64(nes->apu.pulse[0].timer, 3u); /* channel one negate subtracts one extra */
    CHECK_EQ_U64(nes->apu.pulse[0].length, 253u);

    /* Triangle's 32-step DAC sequence and timer gate. */
    nesturbator__apu_write(nes, 0x4015u, 0x07u);
    nesturbator__apu_write(nes, 0x4008u, 0x83u);
    nesturbator__apu_write(nes, 0x400au, 2u);
    nesturbator__apu_write(nes, 0x400bu, 0x08u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 2u), 15u);
    nes->apu.triangle.counter = 0u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 2u), 14u);
    nes->apu.triangle.timer = 1u;
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 2u), 0u);
    nes->apu.triangle.timer = 2u;
    nesturbator__apu_write(nes, 0x4008u, 3u);
    nesturbator__apu_write(nes, 0x400bu, 0x08u);
    nes->apu.frame_cycle = 7456u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.triangle.linear, 3u);
    nes->apu.frame_cycle = 7456u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.triangle.linear, 2u);

    /* RP2A03G's measured LFSR starts at zero; its first clock shifts in 1. */
    nesturbator__apu_write(nes, 0x4015u, 0x0fu);
    nesturbator__apu_write(nes, 0x400cu, 0x1fu);
    nesturbator__apu_write(nes, 0x400fu, 0x08u);
    nes->apu.noise.lfsr = 0u;
    nes->apu.noise.counter = 0u;
    CHECK_EQ_U64(nes->apu.noise.lfsr, 0u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 3u), 15u);
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.noise.lfsr, 1u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 3u), 0u);

    /* DMC DAC writes and its one-bit output transition are deterministic. */
    nesturbator__apu_write(nes, 0x4011u, 64u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 4u), 64u);
    nes->apu.dmc.counter = 0u;
    nes->apu.dmc.bits = 1u;
    nes->apu.dmc.shift = 1u;
    nes->apu.pulse_clock_phase = 1u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 4u), 66u);
    nesturbator__apu_write(nes, 0x4015u, 0u);
    CHECK_EQ_U64(nesturbator__apu_channel_level(nes, 0u), 0u);
    nesturbator_destroy(inst);
}

static void test_dmc_fetch_from_mapper0(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    nesturbator *inst = make();
    CHECK(image != NULL);
    if (image == NULL || inst == NULL) {
        free(image);
        nesturbator_destroy(inst);
        return;
    }
    make_image(image, image_size);
    image[16u + 0x40u] = 0x5au;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
    struct nesturbator *nes = (struct nesturbator *)inst;
    nesturbator__apu_write(nes, 0x4010u, 0u);
    nesturbator__apu_write(nes, 0x4012u, 1u); /* $C040 in the DMC address map */
    nesturbator__apu_write(nes, 0x4013u, 0u); /* one byte */
    nesturbator__apu_write(nes, 0x4015u, 0x10u);
    nesturbator__apu_clock(nes, 1u);
    nesturbator__apu_clock(nes, 1u);
    nesturbator__apu_clock(nes, 1u);
    (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_U64(nes->apu.dmc.sample_buffer, 0x5au);
    CHECK_EQ_U64(nes->apu.dmc.address, 0xc041u);
    CHECK_EQ_U64(nes->apu.dmc.remaining, 0u);
    nesturbator_destroy(inst);
    free(image);
}

static void test_dmc_enable_waits_full_write_delay(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    nesturbator *inst = make();
    CHECK(image != NULL);
    if (image == NULL || inst == NULL) {
        free(image);
        nesturbator_destroy(inst);
        return;
    }
    make_image(image, image_size);
    image[16u + 0x40u] = 0x5au;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
    struct nesturbator *nes = (struct nesturbator *)inst;
    nes->bus.apu_get_put_phase = 1u;
    nesturbator__apu_write(nes, 0x4012u, 1u);
    nesturbator__apu_write(nes, 0x4013u, 0u);
    nesturbator__apu_write(nes, 0x4015u, 0x10u);
    CHECK_EQ_U64(nes->apu.dmc.enable_delay, 4u);
    CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
    /* Keep the request pending while its start delay expires, without
       introducing a second request from the output unit. */
    nes->apu.dmc.buffer_empty = 0u;
    nes->apu.dmc.bits = 8u;
    nes->apu.dmc.counter = 100u;
    for (unsigned i = 0u; i < 3u; i++) {
        (void)nesturbator__bus_read(nes, 0x8000u);
        CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
        CHECK_EQ_U64(nes->apu.dmc.remaining, 1u);
        CHECK_EQ_U64(nes->apu.dmc.address, 0xc040u);
    }
    (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_U64(nes->apu.dmc.dma_pending, 0u);
    CHECK_EQ_U64(nes->apu.dmc.remaining, 0u);
    CHECK_EQ_U64(nes->apu.dmc.sample_buffer, 0x5au);
    nesturbator_destroy(inst);
    free(image);
}

/* ---- Mechanism controls, not qualification oracles ----
   The DMC landing tests below inject counter, bits, buffer_empty and halt
   phase to isolate the request, halt and retry mechanics. The AccuracyCoin
   "DMA Landing on Write" qualification oracle is the real-scheduler Test 9
   guest in tests/cpu/dma_landing_sweep.h, which drives only
   nesturbator__cpu_step and the ordinary bus entry points. [R-01, R-03] */

static void test_dmc_load_halts_on_get_cycle(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    nesturbator *inst = make();
    CHECK(image != NULL);
    if (image == NULL || inst == NULL) {
        free(image);
        nesturbator_destroy(inst);
        return;
    }
    make_image(image, image_size);
    image[16u + 0x40u] = 0x5au;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
    struct nesturbator *nes = (struct nesturbator *)inst;
    nes->bus.apu_get_put_phase = 1u;
    nesturbator__apu_write(nes, 0x4012u, 1u);
    nesturbator__apu_write(nes, 0x4013u, 0u);
    nesturbator__apu_write(nes, 0x4015u, 0x10u);
    nes->apu.dmc.enable_delay = 0u;
    nes->apu.dmc.buffer_empty = 0u;
    nes->apu.dmc.bits = 8u;
    nes->apu.dmc.counter = 100u;

    /* A load request waits through a PUT read and halts on the next GET. */
    (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_U64(nes->bus.apu_get_put_phase, 0u);
    CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
    CHECK_EQ_U64(nes->apu.dmc.address, 0xc040u);
    uint64_t load_start = nes->ticks;
    (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_U64(nes->ticks - load_start, 4u * 24u);
    CHECK_EQ_U64(nes->bus.apu_get_put_phase, 0u);
    CHECK_EQ_U64(nes->apu.dmc.dma_pending, 0u);
    CHECK_EQ_U64(nes->apu.dmc.sample_buffer, 0x5au);

    /* With no write delaying RDY, a reload first halts on PUT. This read
       reaches GET and misses; the following PUT read qualifies. */
    nes->bus.apu_get_put_phase = 0u;
    nes->apu.pulse_clock_phase = 1u;
    nes->apu.dmc.address = 0xc040u;
    nes->apu.dmc.remaining = 1u;
    nes->apu.dmc.dma_pending = 1u;
    nes->apu.dmc.dma_halt_phase = 0u;
    nes->apu.dmc.enable_delay = 0u;
    nes->apu.dmc.buffer_empty = 1u;
    nes->apu.dmc.bits = 1u;
    nes->apu.dmc.counter = 100u;
    uint64_t reload_start = nes->ticks;
    uint8_t missed_read = nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_HEX(missed_read, 0xa9u);
    CHECK_EQ_U64(nes->ticks - reload_start, 24u);
    CHECK_EQ_U64(nes->bus.apu_get_put_phase, 1u);
    CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
    CHECK_EQ_U64(nes->apu.dmc.remaining, 1u);

    /* The eligible PUT start includes alignment and the resumed CPU read.
       [HWC.01, HWC.25] */
    nes->bus.apu_get_put_phase = 1u;
    uint64_t retry_start = nes->ticks;
    (void)nesturbator__bus_read(nes, 0x8000u);
    CHECK_EQ_U64(nes->ticks - retry_start, 5u * 24u);
    CHECK_EQ_U64(nes->bus.apu_get_put_phase, 0u);
    CHECK_EQ_U64(nes->apu.dmc.dma_pending, 0u);
    CHECK_EQ_U64(nes->apu.dmc.sample_buffer, 0x5au);
    nesturbator_destroy(inst);
    free(image);
}

static void test_dmc_halt_retries_after_cpu_writes(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    CHECK(image != NULL);
    if (image == NULL)
        return;
    make_image(image, image_size);
    image[16u + 0x40u] = 0x5au;
    for (uint8_t initial_halt = 0u; initial_halt < 2u; initial_halt++) {
        for (uint8_t writes = 1u; writes <= 3u; writes++) {
            nesturbator *inst = make();
            CHECK(inst != NULL);
            if (inst == NULL)
                continue;
            CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
            struct nesturbator *nes = (struct nesturbator *)inst;
            nes->bus.apu_get_put_phase = (uint8_t)(initial_halt ^ 1u);
            nes->apu.pulse_clock_phase = nes->bus.apu_get_put_phase;
            nes->apu.dmc.address = 0xc040u;
            nes->apu.dmc.remaining = 1u;
            nes->apu.dmc.dma_pending = 1u;
            nes->apu.dmc.dma_halt_phase = initial_halt;
            nes->apu.dmc.buffer_empty = 1u;
            nes->apu.dmc.bits = 8u;
            nes->apu.dmc.counter = 100u;
            /* RDY cannot halt a write. Once its first attempt is delayed,
               it retries each CPU cycle, including the opposite GET/PUT
               phase. NESdev DMA, Cadence and DMC DMA. */
            for (uint8_t n = 0u; n < writes; n++) {
                nesturbator__bus_write(nes, 0x0010u, n);
                CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
                CHECK_EQ_U64(nes->apu.dmc.remaining, 1u);
            }
            uint8_t read_phase = (uint8_t)(nes->bus.apu_get_put_phase ^ 1u);
            uint64_t before = nes->ticks;
            CHECK_EQ_HEX(nesturbator__bus_read(nes, 0x8000u), 0xa9u);
            CHECK_EQ_U64(nes->ticks - before, (read_phase != 0u ? 4u : 5u) * 24u);
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x5au);
            CHECK_EQ_U64(nes->apu.dmc.remaining, 0u);
            CHECK_EQ_U64(nes->apu.dmc.dma_pending, 0u);
            CHECK_EQ_U64(nes->bus.apu_get_put_phase, 0u);
            nesturbator_destroy(inst);
        }
    }
    free(image);
}

/* DMA Landing on Write through the real request paths. The load request from a
   $4015 write sets the GET halt phase and the reload request from the output
   unit sets the PUT halt phase; either request then retries on the next cycle
   when a CPU write blocks its halt. Cycle counts are stated from NESdev's DMA
   model (section 2.2 / HWC.01): three DMA cycles plus the resumed CPU read for
   a GET halt, four plus the resumed read for a PUT halt. */
/* Mechanism control: the load/reload request paths and their cycle counts are
   checked with injected request state. Qualification uses the real-scheduler
   oracle in tests/cpu/dma_landing_sweep.h. [R-01, R-03] */
static void test_dmc_landing_on_write_real_request_paths(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    CHECK(image != NULL);
    if (image == NULL)
        return;
    make_image(image, image_size);
    image[16u + 0x40u] = 0x5au;

    /* Real load request: a $4015 bus write enables DMC and asks for the first
       sample. The halt phase is GET and the start delay is three or four CPU
       cycles by the phase the write left on the bus. */
    {
        nesturbator *inst = make();
        CHECK(inst != NULL);
        if (inst != NULL) {
            CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
            struct nesturbator *nes = (struct nesturbator *)inst;
            nes->bus.apu_get_put_phase = 1u;
            nesturbator__apu_write(nes, 0x4010u, 0u);
            nesturbator__apu_write(nes, 0x4012u, 1u); /* $C040 */
            nesturbator__apu_write(nes, 0x4013u, 0u); /* one byte */
            nesturbator__bus_write(nes, 0x4015u, 0x10u);
            CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
            CHECK_EQ_U64(nes->apu.dmc.dma_halt_phase, 1u); /* load halts on GET */
            CHECK_EQ_U64(nes->apu.dmc.enable_delay, 3u);
            nes->apu.dmc.buffer_empty = 0u; /* stop the output unit re-requesting */
            nes->apu.dmc.bits = 8u;
            nes->apu.dmc.counter = 100u;
            /* Writes span the start delay; the halt that lands on the final
               write retries on the following read. */
            for (uint8_t n = 0u; n < 3u; n++)
                nesturbator__bus_write(nes, 0x0010u, n);
            CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
            uint64_t before = nes->ticks;
            (void)nesturbator__bus_read(nes, 0x8000u);
            CHECK_EQ_U64(nes->ticks - before, 5u * 24u);
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x5au);
            CHECK_EQ_U64(nes->apu.dmc.address, 0xc041u);
            CHECK_EQ_U64(nes->apu.dmc.remaining, 0u);
            CHECK_EQ_U64(nes->apu.dmc.dma_pending, 0u);
            nesturbator_destroy(inst);
        }
    }

    /* Real reload request: the output unit, with an empty sample buffer and
       bytes remaining, arms a PUT-phase halt. */
    {
        nesturbator *inst = make();
        CHECK(inst != NULL);
        if (inst != NULL) {
            CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
            struct nesturbator *nes = (struct nesturbator *)inst;
            nes->bus.apu_get_put_phase = 0u;
            nes->apu.dmc.address = 0xc040u;
            nes->apu.dmc.remaining = 1u;
            nes->apu.dmc.buffer_empty = 1u;
            nes->apu.dmc.counter = 0u;
            nes->apu.dmc.bits = 0u;
            nes->apu.pulse_clock_phase = 1u; /* next edge clocks the output unit */
            /* The first write's clock edge arms the reload request. */
            nesturbator__bus_write(nes, 0x0010u, 0u);
            CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
            CHECK_EQ_U64(nes->apu.dmc.dma_halt_phase, 0u); /* reload halts on PUT */
            uint64_t before = nes->ticks;
            (void)nesturbator__bus_read(nes, 0x8000u);
            CHECK_EQ_U64(nes->ticks - before, 5u * 24u);
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x5au);
            CHECK_EQ_U64(nes->apu.dmc.address, 0xc041u);
            CHECK_EQ_U64(nes->apu.dmc.remaining, 0u);
            CHECK_EQ_U64(nes->apu.dmc.dma_pending, 0u);
            nesturbator_destroy(inst);
        }
    }
    free(image);
}

static void test_dmc_restart_preserves_full_sample_buffer(void)
{
    nesturbator *inst = make();
    CHECK(inst != NULL);
    if (inst == NULL)
        return;

    struct nesturbator *nes = (struct nesturbator *)inst;
    nes->apu.dmc.reg[0] = 0x4fu;
    nes->apu.dmc.reg[2] = 1u;
    nes->apu.dmc.reg[3] = 0u;
    nes->apu.dmc.address = 0xc041u;
    nes->apu.dmc.remaining = 0u;
    nes->apu.dmc.sample_buffer = 0xa5u;
    nes->apu.dmc.buffer_empty = 0u;
    nes->apu.dmc.shift = 0x5au;
    nes->apu.dmc.bits = 8u;

    nesturbator__apu_write(nes, 0x4015u, 0x10u);

    CHECK_EQ_U64(nes->apu.dmc.remaining, 1u);
    CHECK_EQ_U64(nes->apu.dmc.address, 0xc040u);
    CHECK_EQ_U64(nes->apu.dmc.sample_buffer, 0xa5u);
    CHECK_EQ_U64(nes->apu.dmc.buffer_empty, 0u);
    CHECK_EQ_U64(nes->apu.dmc.dma_pending, 0u);
    CHECK_EQ_U64(nes->apu.dmc.dma_load_waiting, 1u);
    CHECK_EQ_U64(nesturbator__apu_status_read(nes) & 0x10u, 0x10u);

    nesturbator_destroy(inst);
}

static void test_frame_counter_modes_and_irq_sources(void)
{
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;

    /* 4-step mode raises frame IRQ at the last half-frame edge. */
    nes->apu.frame_cycle = 29826u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_irq, 0u);
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_irq, 1u);
    CHECK((nesturbator__apu_status_read(nes) & 0x40u) != 0u);
    nes->bus.apu_get_put_phase = 1u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 29829u);
    CHECK_EQ_U64(nes->apu.frame_irq, 1u);
    CHECK_EQ_U64(nes->cpu.irq_line, 1u);

    /* Inhibit clears only the frame source; DMC remains asserted. */
    nes->apu.dmc.irq = 1u;
    nesturbator__apu_write(nes, 0x4017u, 0x40u);
    CHECK_EQ_U64(nes->apu.frame_irq, 0u);
    CHECK_EQ_U64(nes->apu.dmc.irq, 1u);
    CHECK_EQ_U64(nes->cpu.irq_line, 1u);

    /* Five-step mode clocks the delayed immediate quarter/half edge and
       never generates a frame IRQ. */
    nesturbator__apu_write(nes, 0x4017u, 0x80u);
    nes->apu.frame_reset_delay = 0u;
    nes->apu.frame_cycle = 14912u;
    uint8_t length = nes->apu.pulse[0].length;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_irq, 0u);
    CHECK_EQ_U64(nes->apu.pulse[0].length, length);
    nesturbator_destroy(inst);
}

static void test_get_put_delays(void)
{
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;

    /* The observed ROM trace labels phase 1 GET and phase 0 PUT. Both
       documented post-write delay lengths remain explicit at decode. */
    nes->bus.apu_get_put_phase = 1u;
    nesturbator__apu_write(nes, 0x4017u, 0x80u);
    CHECK_EQ_U64(nes->apu.frame_reset_delay, 4u);
    nes->apu.frame_reset_delay = 0u;
    nes->bus.apu_get_put_phase = 0u;
    nesturbator__apu_write(nes, 0x4017u, 0x80u);
    CHECK_EQ_U64(nes->apu.frame_reset_delay, 3u);

    nesturbator__apu_write(nes, 0x4010u, 0u);
    nesturbator__apu_write(nes, 0x4012u, 1u);
    nesturbator__apu_write(nes, 0x4013u, 0u);
    nes->bus.apu_get_put_phase = 1u;
    nesturbator__apu_write(nes, 0x4015u, 0x10u);
    CHECK_EQ_U64(nes->apu.dmc.enable_delay, 4u);
    nes->apu.dmc.remaining = 0u;
    nes->apu.dmc.dma_pending = 0u;
    nes->bus.apu_get_put_phase = 0u;
    nesturbator__apu_write(nes, 0x4015u, 0x10u);
    CHECK_EQ_U64(nes->apu.dmc.enable_delay, 3u);
    nesturbator_destroy(inst);
}

static void test_dmc_timer_uses_half_rate_phase(void)
{
    nesturbator *inst = make();
    struct nesturbator *nes = (struct nesturbator *)inst;
    nes->apu.dmc.reg[0] = 0x0fu;
    nes->apu.dmc.timer = 27u; /* 54 CPU cycles at the fastest NTSC rate. */
    nes->apu.dmc.counter = 1u;
    nes->apu.dmc.bits = 2u;
    nes->apu.dmc.shift = 3u;
    nes->apu.dmc.output = 64u;
    nes->apu.pulse_clock_phase = 1u;

    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.dmc.counter, 27u);
    CHECK_EQ_U64(nes->apu.dmc.output, 66u);

    /* After 27 more APU edges (54 CPU cycles), the next bit clocks. */
    for (unsigned i = 0u; i < 53u; i++)
        nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.dmc.output, 66u);
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.dmc.output, 68u);
    nesturbator_destroy(inst);
}

static void test_frame_irq_cpu_entry(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    nesturbator *inst = make();
    CHECK(image != NULL);
    if (image == NULL || inst == NULL) {
        free(image);
        nesturbator_destroy(inst);
        return;
    }
    make_image(image, image_size);
    image[16u + 0x3ffeu] = 0x00u;
    image[16u + 0x3fffu] = 0x90u;
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
    struct nesturbator *nes = (struct nesturbator *)inst;
    nes->cpu.pc = 0x8123u;
    nes->cpu.s = 0xfdu;
    nes->cpu.p = 0x20u;
    nes->cpu.irq_line = 1u;
    nes->cpu.poll_latch = 1u;
    nesturbator__cpu_step(nes);
    CHECK_EQ_U64(nes->cpu.pc, 0x9000u);
    CHECK_EQ_U64(nes->cpu.s, 0xfau);
    CHECK((nes->cpu.p & 0x04u) != 0u);
    CHECK_EQ_U64(nes->cpu.poll_latch, 0u);
    nesturbator_destroy(inst);
    free(image);
}

/* The stateless channel-level reader is independent of the event-selection
   optimization. Check every cycle, including both frame-counter modes. */
static void test_mixer_tracks_all_clock_events(void)
{
    nesturbator *inst = make();
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    struct nesturbator *nes = (struct nesturbator *)inst;
    static const uint8_t initial[20] = {0x3fu, 0x89u, 8u,    8u, 0xbfu, 0x8au, 16u, 8u,  0x9fu, 0u,
                                        3u,    8u,    0x3fu, 0u, 0u,    8u,    15u, 64u, 0u,    0u};
    nesturbator__apu_write(nes, 0x4015u, 0x1fu);
    for (uint16_t reg = 0u; reg < 20u; reg++)
        nesturbator__apu_write(nes, (uint16_t)(0x4000u + reg), initial[reg]);
    unsigned nonzero[5] = {0u};
    for (uint32_t cycle = 0u; cycle < 160000u; cycle++) {
        if (cycle == 120000u || cycle == 130000u)
            nesturbator__apu_write(nes, 0x4015u, cycle == 120000u ? 0u : 0x1fu);
        if (cycle == 40000u || cycle == 100000u)
            nesturbator__apu_write(nes, 0x4017u, cycle == 40000u ? 0x80u : 0u);
        if ((cycle & 8191u) == 0u) {
            nesturbator__apu_write(nes, 0x4003u, 8u);
            nesturbator__apu_write(nes, 0x4007u, 8u);
            nesturbator__apu_write(nes, 0x400bu, 8u);
            nesturbator__apu_write(nes, 0x400fu, 8u);
            nes->apu.dmc.sample_buffer = (uint8_t)(cycle >> 8);
            nes->apu.dmc.buffer_empty = 0u;
        }
        nes->ticks += 24u;
        nes->bus.apu_get_put_phase ^= 1u;
        nesturbator__apu_clock(nes, 1u);
        CHECK_EQ_U64(nes->synth.mixed_level, nesturbator__apu_mixed_level(nes));
        for (unsigned channel = 0u; channel < 5u; channel++)
            nonzero[channel] += nesturbator__apu_channel_level(nes, channel) != 0u;
    }
    for (unsigned channel = 0u; channel < 5u; channel++)
        CHECK(nonzero[channel] != 0u);
    nesturbator_destroy(inst);
}

/* Native-valid synthesis history can differ from the channel sum. Loading
   it must force a mixer event on the first otherwise uneventful clock. */
static void test_mixer_rechecks_restored_history(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    nesturbator *inst = make();
    CHECK(image != NULL && inst != NULL);
    if (image == NULL || inst == NULL) {
        free(image);
        nesturbator_destroy(inst);
        return;
    }
    make_image(image, image_size);
    CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
    struct nesturbator *nes = (struct nesturbator *)inst;
    nesturbator__apu_write(nes, 0x4015u, 0u);
    nesturbator__apu_write(nes, 0x4011u, 0u);
    nes->apu.pulse[0].counter = 100u;
    nes->apu.pulse[1].counter = 100u;
    nes->apu.triangle.counter = 100u;
    nes->apu.noise.counter = 100u;
    nes->apu.dmc.counter = 100u;
    nes->apu.frame_cycle = 1u;
    nes->synth.mixed_level = 123;
    nes->synth.integrator_q15 = 123 * INT64_C(32768);
    size_t size = nesturbator_state_size(inst);
    uint8_t *state = malloc(size);
    uint8_t *round_trip = malloc(size);
    CHECK(state != NULL && round_trip != NULL);
    if (state != NULL && round_trip != NULL) {
        CHECK_EQ_U64(nesturbator_save_state(inst, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_load_state(inst, state, size), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_save_state(inst, round_trip, size), NESTURBATOR_OK);
        CHECK_EQ_U64(memcmp(state, round_trip, size), 0u);
        nes->ticks += 24u;
        nes->bus.apu_get_put_phase ^= 1u;
        nesturbator__apu_clock(nes, 1u);
        CHECK_EQ_U64(nes->synth.mixed_level, 0u);
    }
    free(state);
    free(round_trip);
    free(image);
    nesturbator_destroy(inst);
}

/* A stopped looping sample with a full buffer, ready to schedule the one-shot
   aborted halt. counter/phase choose how many CPU clocks remain until the
   output boundary that would arm the reload. */
static void setup_explicit_abort(struct nesturbator *nes, uint16_t counter, uint8_t phase)
{
    nes->apu.dmc.reg[0] = 0x4eu; /* loop, second-fastest rate */
    nes->apu.dmc.reg[2] = 1u;
    nes->apu.dmc.reg[3] = 0u;
    nes->apu.dmc.address = 0xc040u;
    nes->apu.dmc.remaining = 1u;
    nes->apu.dmc.bits = 0u;
    nes->apu.dmc.buffer_empty = 0u;
    nes->apu.dmc.dma_pending = 0u;
    nes->apu.dmc.enable_delay = 0u;
    nes->apu.dmc.abort_delay = 0u;
    nes->apu.dmc.counter = counter;
    nes->apu.dmc.timer = 100u; /* keep the output unit's reload out of the way */
    nes->apu.pulse_clock_phase = phase;
}

/* Explicit DMA abort mechanism control. A $4015 disable two or three CPU
   clocks before the output boundary leaves one halted read with no sample
   fetch; one clock before it pre-arms the ordinary four-cycle PUT reload; an
   earlier stop leaves none. The halt costs exactly one extra cycle, so an
   unconditional cancel, an unconditional fetch and a two-cycle halt all fail.
   This is a mechanism control; the real-scheduler qualification oracle is the
   CPU-executed sweep in tests/cpu/dma_abort_sweep.h. [HWC.01 rev 23450, Bugs;
   HWC.19] */
static void test_dmc_explicit_abort_window(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    CHECK(image != NULL);
    if (image == NULL)
        return;
    make_image(image, image_size);
    image[16u + 0x40u] = 0x5au; /* the sample byte a wrong model would fetch */

    /* (counter, phase, clocks-to-boundary). 2 and 3 are the abort window;
       1 is the one-clock pre-arm; 4 is outside the window. */
    static const struct {
        uint16_t counter;
        uint8_t phase;
        uint8_t clocks;
    } cases[] = {{1u, 0u, 2u}, {2u, 1u, 3u}, {2u, 0u, 4u}, {1u, 1u, 1u}};
    for (size_t c = 0u; c < sizeof cases / sizeof cases[0]; ++c) {
        nesturbator *inst = make();
        CHECK(inst != NULL);
        if (inst == NULL)
            continue;
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
        struct nesturbator *nes = (struct nesturbator *)inst;
        setup_explicit_abort(nes, cases[c].counter, cases[c].phase);
        nesturbator__apu_write(nes, 0x4015u, 0u);
        CHECK_EQ_U64(nes->apu.dmc.remaining, 0u);
        if (cases[c].clocks == 2u || cases[c].clocks == 3u) {
            CHECK_EQ_U64(nes->apu.dmc.abort_delay, cases[c].clocks);
            unsigned halt_read = 0u;
            for (unsigned r = 0u; r < 6u; ++r) {
                uint64_t before = nes->ticks;
                uint8_t value = nesturbator__bus_read(nes, 0x8000u);
                CHECK_EQ_HEX(value, 0xa9u); /* the parked read repeats and resumes */
                if (nes->ticks - before == 2u * 24u)
                    halt_read = r + 1u;
            }
            /* Exactly one halted read, on the clock the stop named. */
            CHECK_EQ_U64(halt_read, cases[c].clocks);
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x00u); /* no fetch */
            CHECK_EQ_U64(nes->apu.dmc.address, 0xc040u);
        } else if (cases[c].clocks == 1u) {
            /* One clock before the boundary: the stop pre-arms the ordinary
               PUT reload instead of arming an abort. */
            CHECK_EQ_U64(nes->apu.dmc.abort_delay, 0u);
            CHECK_EQ_U64(nes->apu.dmc.dma_pending, 1u);
            CHECK_EQ_U64(nes->apu.dmc.dma_halt_phase, 0u);
            unsigned halt_reads = 0u;
            for (unsigned r = 0u; r < 6u; ++r) {
                uint64_t before = nes->ticks;
                (void)nesturbator__bus_read(nes, 0x8000u);
                if (nes->ticks - before == 2u * 24u)
                    halt_reads++;
            }
            CHECK_EQ_U64(halt_reads, 0u); /* not an aborted halt */
            CHECK_EQ_U64(nes->apu.dmc.dma_pending, 0u);
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x5au); /* the reload fetches */
            CHECK_EQ_U64(nes->apu.dmc.address, 0xc041u);
        } else {
            CHECK_EQ_U64(nes->apu.dmc.abort_delay, 0u);
            for (unsigned r = 0u; r < 6u; ++r) {
                uint64_t before = nes->ticks;
                (void)nesturbator__bus_read(nes, 0x8000u);
                CHECK_EQ_U64(nes->ticks - before, 24u);
            }
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x00u);
        }
        nesturbator_destroy(inst);
    }
    free(image);
}

/* Mechanism control: a write whose own cycle is the abort's halt clock
   consumes the countdown through the ordinary APU clock; a write earlier in
   the window only decrements it, so the halt still expires on the later read.
   The superseded 32-02 rule cleared the countdown on any write, which the
   earlier-write case now rejects. [HWC.01 rev 23450, Bugs] */
static void test_dmc_explicit_abort_write_suppression(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    CHECK(image != NULL);
    if (image == NULL)
        return;
    make_image(image, image_size);

    for (unsigned on_halt_clock = 0u; on_halt_clock < 2u; ++on_halt_clock) {
        nesturbator *inst = make();
        CHECK(inst != NULL);
        if (inst == NULL)
            continue;
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
        struct nesturbator *nes = (struct nesturbator *)inst;
        setup_explicit_abort(nes, 1u, 0u); /* boundary two clocks away */
        nesturbator__apu_write(nes, 0x4015u, 0u);
        CHECK_EQ_U64(nes->apu.dmc.abort_delay, 2u);
        if (on_halt_clock != 0u) {
            (void)nesturbator__bus_read(nes, 0x8000u);
            CHECK_EQ_U64(nes->apu.dmc.abort_delay, 1u);
        }
        nesturbator__bus_write(nes, 0x0010u, 0x5au);
        if (on_halt_clock != 0u) {
            /* The write's own clock consumed the countdown: no abort follows. */
            CHECK_EQ_U64(nes->apu.dmc.abort_delay, 0u);
            for (unsigned r = 0u; r < 5u; ++r) {
                uint64_t before = nes->ticks;
                (void)nesturbator__bus_read(nes, 0x8000u);
                CHECK_EQ_U64(nes->ticks - before, 24u);
            }
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x00u);
        } else {
            /* The earlier write only decremented the countdown: the abort
               still expires on the later read. */
            CHECK_EQ_U64(nes->apu.dmc.abort_delay, 1u);
            unsigned halt_read = 0u;
            for (unsigned r = 0u; r < 5u; ++r) {
                uint64_t before = nes->ticks;
                (void)nesturbator__bus_read(nes, 0x8000u);
                if (nes->ticks - before == 2u * 24u)
                    halt_read++;
            }
            CHECK_EQ_U64(halt_read, 1u);
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x00u);
        }
        nesturbator_destroy(inst);
    }
    free(image);
}

/* Implicit DMA abort mechanism control. A non-looping one-byte sample's final
   fetch empties the remaining count and leaves the same one-shot halt; the
   abort fetches no phantom second byte and keeps the DMC IRQ. A looping sample
   reloads instead. This injects counter/bits/buffer/pending directly, so it is
   a mechanism control only; the real-scheduler qualification oracle is the
   CPU-executed implicit sweep in tests/cpu/dma_abort_sweep.h.
   [HWC.01 rev 23450, Bugs; HWC.19] */
static void test_dmc_implicit_abort_window(void)
{
    const size_t image_size = 16u + 16384u + 8192u;
    uint8_t *image = calloc(1u, image_size);
    CHECK(image != NULL);
    if (image == NULL)
        return;
    make_image(image, image_size);
    image[16u + 0x40u] = 0x5au;

    for (unsigned looping = 0u; looping < 2u; ++looping) {
        nesturbator *inst = make();
        CHECK(inst != NULL);
        if (inst == NULL)
            continue;
        CHECK_EQ_U64(nesturbator_load_cartridge(inst, image, image_size), NESTURBATOR_OK);
        struct nesturbator *nes = (struct nesturbator *)inst;
        nes->apu.dmc.reg[0] = (uint8_t)(0x80u | (looping != 0u ? 0x40u : 0u));
        nes->apu.dmc.reg[2] = 1u;
        nes->apu.dmc.reg[3] = 0u;
        nes->apu.dmc.address = 0xc040u;
        nes->apu.dmc.remaining = 1u;
        nes->apu.dmc.bits = 0u;
        nes->apu.dmc.buffer_empty = 1u;
        nes->apu.dmc.dma_pending = 1u;
        nes->apu.dmc.dma_halt_phase = 1u; /* GET */
        nes->apu.dmc.enable_delay = 0u;
        nes->apu.dmc.abort_delay = 0u;
        nes->apu.dmc.counter = 3u;
        nes->apu.dmc.timer = 100u;
        nes->apu.pulse_clock_phase = 0u;
        nes->bus.apu_get_put_phase = 0u; /* the next cycle is GET */
        uint64_t before = nes->ticks;
        (void)nesturbator__bus_read(nes, 0x8000u);
        CHECK_EQ_U64(nes->ticks - before, 4u * 24u); /* GET halt and resumed read */
        CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x5au);
        if (looping != 0u) {
            /* A real reload: the loop restarts the address and length, no
               aborted halt is armed, and the DMC IRQ is not raised. */
            CHECK_EQ_U64(nes->apu.dmc.remaining, 1u);
            CHECK_EQ_U64(nes->apu.dmc.address, 0xc040u);
            CHECK_EQ_U64(nes->apu.dmc.abort_delay, 0u);
            CHECK_EQ_U64(nes->apu.dmc.irq, 0u);
            unsigned second_fetch = 0u;
            for (unsigned r = 0u; r < 8u; ++r) {
                before = nes->ticks;
                (void)nesturbator__bus_read(nes, 0x8000u);
                if (nes->ticks - before >= 4u * 24u)
                    second_fetch = 1u;
            }
            CHECK_EQ_U64(second_fetch, 1u);
        } else {
            /* The final fetch raises the DMC IRQ and leaves the one-shot halt
               due in the documented two- or three-clock window. One extra
               cycle follows, with no second sample byte. */
            CHECK_EQ_U64(nes->apu.dmc.irq, 1u);
            CHECK_EQ_U64(nes->cpu.irq_line, 1u);
            CHECK(nes->apu.dmc.abort_delay == 2u || nes->apu.dmc.abort_delay == 3u);
            unsigned halted = 0u;
            for (unsigned r = 0u; r < 6u; ++r) {
                before = nes->ticks;
                (void)nesturbator__bus_read(nes, 0x8000u);
                if (nes->ticks - before == 2u * 24u)
                    halted++;
                else
                    CHECK_EQ_U64(nes->ticks - before, 24u);
            }
            CHECK_EQ_U64(halted, 1u);                        /* exactly one aborted halt */
            CHECK_EQ_HEX(nes->apu.dmc.sample_buffer, 0x5au); /* no second fetch */
            CHECK_EQ_U64(nes->apu.dmc.address, 0xc041u);
            CHECK_EQ_U64(nes->apu.dmc.remaining, 0u);
            CHECK_EQ_U64(nes->apu.dmc.irq, 1u);
        }
        nesturbator_destroy(inst);
    }
    free(image);
}

/* NESdev's PAL APU table entries, exercised through the current timer counter
   seam: noise periods are CPU clocks and the DMC timer receives alternate
   clocks, so its reload field is period / 2. */
static void test_pal_noise_and_dmc_periods(void)
{
    static const uint16_t pal_noise[16] = {4u,   8u,   14u,  30u,  60u,  88u,  118u,  148u,
                                           188u, 236u, 354u, 472u, 708u, 944u, 1890u, 3778u};
    static const uint16_t pal_dmc[16] = {398u, 354u, 316u, 298u, 276u, 236u, 210u, 198u,
                                         176u, 148u, 132u, 118u, 98u,  78u,  66u,  50u};
    nesturbator *inst = make();
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    struct nesturbator *nes = (struct nesturbator *)inst;
    nes->cart.region = NESTURBATOR_REGION_PAL;

    for (unsigned rate = 0u; rate < 16u; rate++) {
        nes->apu.noise.reg[2] = (uint8_t)rate;
        nes->apu.noise.counter = 0u;
        nes->apu.noise.lfsr = 0u;
        nesturbator__apu_clock(nes, 1u);
        CHECK_EQ_U64(nes->apu.noise.counter, pal_noise[rate]);

        nesturbator__apu_write(nes, 0x4010u, (uint8_t)rate);
        CHECK_EQ_U64(nes->apu.dmc.timer, pal_dmc[rate] / 2u);
        nes->apu.dmc.timer = 0u; /* Exercise the output-unit default-rate path. */
        nes->apu.dmc.reg[0] = (uint8_t)rate;
        nes->apu.dmc.counter = 1u;
        nes->apu.dmc.bits = 8u;
        nes->apu.dmc.silence = 0u;
        nes->apu.dmc.shift = 0u;
        nes->apu.dmc.output = 64u;
        nes->apu.dmc.remaining = 0u;
        nes->apu.dmc.buffer_empty = 0u;
        nes->apu.pulse_clock_phase = 1u;
        nesturbator__apu_clock(nes, 1u);
        CHECK_EQ_U64(nes->apu.dmc.counter, pal_dmc[rate] / 2u);

        nes->apu.dmc.timer = (uint16_t)(pal_dmc[rate] / 2u);
        nes->apu.dmc.counter = 1u;
        nes->apu.dmc.bits = 8u;
        nes->apu.dmc.silence = 0u;
        nes->apu.dmc.shift = 0u;
        nes->apu.dmc.output = 64u;
        nes->apu.dmc.buffer_empty = 0u;
        nes->apu.pulse_clock_phase = 1u;
        nesturbator__apu_clock(nes, 1u);
        CHECK_EQ_U64(nes->apu.dmc.counter, pal_dmc[rate] / 2u);
    }

    /* The same register selection keeps the established NTSC entry points. */
    nes->cart.region = NESTURBATOR_REGION_NTSC;
    nesturbator__apu_write(nes, 0x4010u, 3u);
    CHECK_EQ_U64(nes->apu.dmc.timer, 160u);
    nes->apu.noise.reg[2] = 3u;
    nes->apu.noise.counter = 0u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.noise.counter, 32u);
    nesturbator_destroy(inst);
}

static void test_pal_frame_events_and_irq_edges(void)
{
    static const uint32_t quarter[4] = {8313u, 16627u, 24939u, 33253u};
    for (unsigned i = 0u; i < 4u; ++i) {
        nesturbator *inst = make();
        CHECK(inst != NULL);
        if (inst == NULL)
            return;
        struct nesturbator *nes = (struct nesturbator *)inst;
        nes->cart.region = NESTURBATOR_REGION_PAL;
        nes->apu.frame_cycle = quarter[i] - 2u;
        nes->apu.noise.reg[0] = 0u;
        nes->apu.noise.env_decay = 8u;
        nes->apu.pulse[0].length = 9u;
        nesturbator__apu_clock(nes, 1u);
        CHECK_EQ_U64(nes->apu.frame_cycle, quarter[i] - 1u);
        CHECK_EQ_U64(nes->apu.noise.env_decay, 8u);
        CHECK_EQ_U64(nes->apu.pulse[0].length, 9u);
        nesturbator__apu_clock(nes, 1u);
        CHECK_EQ_U64(nes->apu.frame_cycle, quarter[i]);
        CHECK_EQ_U64(nes->apu.noise.env_decay, 7u);
        unsigned half = quarter[i] == 16627u || quarter[i] == 33253u;
        CHECK_EQ_U64(nes->apu.pulse[0].length, half != 0u ? 8u : 9u);
        nesturbator_destroy(inst);
    }

    nesturbator *inst = make();
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    struct nesturbator *nes = (struct nesturbator *)inst;
    nes->cart.region = NESTURBATOR_REGION_PAL;
    nes->apu.frame_cycle = 33251u;
    nes->bus.apu_get_put_phase = 1u;
    CHECK((nesturbator__apu_status_read(nes) & 0x40u) == 0u);
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 33252u);
    CHECK_EQ_U64(nes->apu.frame_irq, 1u);
    nes->bus.apu_get_put_phase = 0u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 33253u);
    CHECK_EQ_U64(nes->apu.frame_irq, 1u);
    CHECK((nesturbator__apu_status_read(nes) & 0x40u) != 0u);
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 0u);
    CHECK_EQ_U64(nes->apu.frame_irq, 1u);
    nes->bus.apu_get_put_phase = 1u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 1u);
    CHECK_EQ_U64(nes->apu.frame_irq, 0u);

    nes->bus.apu_get_put_phase = 1u;
    nesturbator__apu_write(nes, 0x4017u, 0x80u);
    CHECK_EQ_U64(nes->apu.frame_reset_delay, 4u);
    nes->bus.apu_get_put_phase = 0u;
    nesturbator__apu_write(nes, 0x4017u, 0x80u);
    CHECK_EQ_U64(nes->apu.frame_reset_delay, 3u);
    nes->apu.dmc.irq = 1u;
    nes->apu.frame_irq = 1u;
    nesturbator__apu_write(nes, 0x4017u, 0x40u);
    CHECK_EQ_U64(nes->apu.frame_irq, 0u);
    CHECK_EQ_U64(nes->apu.dmc.irq, 1u);
    nesturbator__apu_reset(nes);
    CHECK_EQ_U64(nes->apu.frame_reset_delay, 1u);
    nes->bus.apu_get_put_phase = 1u;
    nesturbator__apu_reset(nes);
    CHECK_EQ_U64(nes->apu.frame_reset_delay, 2u);
    nesturbator_destroy(inst);

    inst = make();
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    nes = (struct nesturbator *)inst;
    nes->cart.region = NESTURBATOR_REGION_PAL;
    nes->apu.frame_mode = 1u;
    nes->apu.frame_cycle = 41563u;
    nes->apu.noise.reg[0] = 0u;
    nes->apu.noise.env_decay = 8u;
    nes->apu.pulse[0].length = 9u;
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 41564u);
    CHECK_EQ_U64(nes->apu.noise.env_decay, 8u);
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 41565u);
    CHECK_EQ_U64(nes->apu.noise.env_decay, 7u);
    CHECK_EQ_U64(nes->apu.pulse[0].length, 8u);
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 0u);
    CHECK_EQ_U64(nes->apu.frame_irq, 0u);
    nes->apu.frame_cycle = 33251u;
    nes->apu.noise.env_decay = 8u;
    nes->apu.pulse[0].length = 9u;
    nesturbator__apu_clock(nes, 1u);
    nesturbator__apu_clock(nes, 1u);
    CHECK_EQ_U64(nes->apu.frame_cycle, 33253u);
    CHECK_EQ_U64(nes->apu.noise.env_decay, 8u);
    CHECK_EQ_U64(nes->apu.pulse[0].length, 9u);
    nesturbator_destroy(inst);
}

/* PAL uses +13/+32 M2 edges on the same integer timebase as its 10-tick PPU
   dots. The tied status edge samples after the PPU has reached that dot; an
   unrelated non-tied close leaves the PPU at the last completed dot. */
static void test_pal_bus_edges_and_oam_refresh(void)
{
    uint8_t image[16u + 16384u + 8192u];
    nesturbator *inst = make();
    CHECK(inst != NULL);
    if (inst == NULL)
        return;
    make_image(image, sizeof image);
    CHECK_EQ_U64(nesturbator_load_cartridge_region(inst, image, sizeof image,
                                                   NESTURBATOR_REGION_PREFERENCE_PAL),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_get_region(inst), NESTURBATOR_REGION_PAL);
    struct nesturbator *nes = (struct nesturbator *)inst;
    nes->ticks = 7u;
    nes->ppu.ppu_ticks = 10u;
    nes->ppu.scanline = 241u;
    nes->ppu.dot = 0u;
    nes->ppu.status = 0u;
    uint8_t status = nesturbator__bus_read(nes, 0x2002u);
    CHECK_EQ_HEX(status & 0x80u, 0x80u);
    CHECK_EQ_U64(nes->ticks, 39u);
    CHECK_EQ_U64(nes->cpu_cycle, 1u);

    nes->ppu.scanline = 311u;
    nes->ppu.dot = 0u;
    nes->ppu.ppu_ticks = 0u;
    nes->ppu.status = 0xe0u;
    nesturbator__ppu_run_until(nes, 10u);
    CHECK_EQ_U64(nes->ppu.status & 0xe0u, 0u);

    nes->ticks = 1u;
    nes->ppu.ppu_ticks = 0u;
    nes->ppu.scanline = 0u;
    nes->ppu.dot = 0u;
    (void)nesturbator__bus_read(nes, 0x0000u);
    CHECK_EQ_U64(nes->ticks, 33u);
    CHECK_EQ_U64(nes->ppu.ppu_ticks, 30u);
    CHECK_EQ_U64(nes->ppu.dot, 3u);
    CHECK_EQ_U64(nes->ppu.dot_ticks, 10u);

    /* The deferred second $2006 write waits for the next nametable
       address dot. Three PAL dots fit into this bus cycle, then the
       deferral advances one full ten-tick PAL dot. */
    nes->ticks = 0u;
    nes->ppu.ppu_ticks = 0u;
    nes->ppu.dot = 5u;
    nes->ppu.mask = 0x18u;
    nes->ppu.address_latch = 1u;
    nesturbator__bus_write(nes, 0x2006u, 0x2fu);
    CHECK_EQ_U64(nes->ticks, 32u);
    CHECK_EQ_U64(nes->ppu.ppu_ticks, 40u);
    CHECK_EQ_U64(nes->ppu.dot, 9u);
    nes->ppu.mask = 0u;

    /* The same 160000-dot decay uses ten ticks per PAL dot. Test both the
       forward age and its inverse at the last live dot and at decay. */
    nes->ppu.ppu_ticks = 2000000u;
    nes->ppu.io_bus = 0x96u;
    nesturbator__ppu_io_set_age(&nes->ppu, 159999u);
    CHECK_EQ_U64(nesturbator__ppu_io_age(&nes->ppu), 159999u);
    CHECK_EQ_HEX(nesturbator__ppu_io_bus(&nes->ppu), 0x96u);
    nesturbator__ppu_io_set_age(&nes->ppu, 160000u);
    CHECK_EQ_U64(nesturbator__ppu_io_age(&nes->ppu), 160000u);
    CHECK_EQ_HEX(nesturbator__ppu_io_bus(&nes->ppu), 0u);

    /* The PAL 2C07 refreshes on even dots but excludes dot zero. Its write
       refusal is independent of the rendering predicate. */
    nes->ppu.scanline = 265u;
    nes->ppu.dot = 0u;
    nes->ppu.ppu_ticks = 0u;
    nes->ppu.oam_addr = 0x40u;
    nesturbator__ppu_run_until(nes, 10u);
    CHECK_EQ_U64(nes->ppu.dot, 1u);
    CHECK_EQ_U64(nes->ppu.oam_addr, 0x40u);
    nesturbator__ppu_run_until(nes, 20u);
    CHECK_EQ_U64(nes->ppu.dot, 2u);
    CHECK_EQ_U64(nes->ppu.oam_addr, 0x41u);
    nes->ppu.oam_addr = 0x20u;
    nes->ppu.oam[0x20u] = 0x5au;
    nesturbator__ppu_register_write(nes, 0x2004u, 0xa5u);
    CHECK_EQ_HEX(nes->ppu.oam[0x20u], 0x5au);
    CHECK_EQ_HEX(nes->ppu.oam_addr, 0x20u);

    /* Neighbouring scanlines are outside the refresh window, including the
       PAL pre-render line; ordinary NTSC line 265 remains unaffected. */
    nes->ppu.scanline = 264u;
    nes->ppu.dot = 0u;
    nes->ppu.ppu_ticks = 0u;
    nes->ppu.oam_addr = 0x40u;
    nesturbator__ppu_run_until(nes, 20u);
    CHECK_EQ_HEX(nes->ppu.oam_addr, 0x40u);
    nes->ppu.scanline = 311u;
    nes->ppu.dot = 0u;
    nes->ppu.ppu_ticks = 0u;
    nes->ppu.oam_addr = 0x20u;
    nes->ppu.oam[0x20u] = 0x5au;
    nesturbator__ppu_register_write(nes, 0x2004u, 0xa5u);
    CHECK_EQ_HEX(nes->ppu.oam[0x20u], 0xa5u);
    CHECK_EQ_HEX(nes->ppu.oam_addr, 0x21u);
    nesturbator_destroy(inst);

    /* A separately loaded NTSC cartridge retains ordinary OAM writes on
       line 265, which is outside the PAL-only refresh interval. */
    nesturbator *ntsc_inst = make();
    CHECK(ntsc_inst != NULL);
    if (ntsc_inst != NULL) {
        make_image(image, sizeof image);
        CHECK_EQ_U64(nesturbator_load_cartridge_region(ntsc_inst, image, sizeof image,
                                                       NESTURBATOR_REGION_PREFERENCE_NTSC),
                     NESTURBATOR_OK);
        struct nesturbator *ntsc = (struct nesturbator *)ntsc_inst;
        ntsc->ppu.scanline = 265u;
        ntsc->ppu.oam_addr = 0x30u;
        ntsc->ppu.oam[0x30u] = 0x5au;
        nesturbator__ppu_register_write(ntsc, 0x2004u, 0xa5u);
        CHECK_EQ_HEX(ntsc->ppu.oam[0x30u], 0xa5u);
        CHECK_EQ_HEX(ntsc->ppu.oam_addr, 0x31u);
        nesturbator_destroy(ntsc_inst);
    }
}

int main(void)
{
    test_public_pulse_pcm();
    test_fcgmk_coalesces_native_psg_and_due_sample();
    test_fcgmk_combined_level_preserves_filter_headroom();
    test_fcgmk_public_frame_emits_pcm();
    test_pal_public_pcm_cycle_continuity();
    test_pal_state_continuation();
    test_mixer_tracks_all_clock_events();
    test_mixer_rechecks_restored_history();
    test_documented_channel_sequences();
    test_dmc_fetch_from_mapper0();
    test_dmc_enable_waits_full_write_delay();
    test_dmc_load_halts_on_get_cycle();
    test_dmc_halt_retries_after_cpu_writes();
    test_dmc_landing_on_write_real_request_paths();
    test_dmc_restart_preserves_full_sample_buffer();
    test_dmc_explicit_abort_window();
    test_dmc_explicit_abort_write_suppression();
    test_dmc_implicit_abort_window();
    test_frame_counter_modes_and_irq_sources();
    test_get_put_delays();
    test_frame_irq_cpu_entry();
    test_dmc_timer_uses_half_rate_phase();
    test_pal_noise_and_dmc_periods();
    test_pal_frame_events_and_irq_edges();
    test_pal_bus_edges_and_oam_refresh();
    CHECK_DONE();
}
