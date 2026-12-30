/* FRAME-04: loads the built libretro module at run time and calls it in the
 * order a frontend such as RetroArch does (01-RESEARCH Pattern 3), then
 * compares the frame it receives with the runner's P6 image.
 *
 *   libretro.host <module> <testframe.ppm> <content.ppm> <runner> <generated.nes>
 *
 * The four hard-coded pixels (D-05) do not go through the shared palette
 * path, so an indexing bug there cannot cancel out in the comparison. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../check.h"
#include "../fc_gmk_fixture.h"
#include "../ines.h"
#include "../mmc2_fixture.h"
#include "../nmi_fixture.h"
#include "../runahead_model.h"
#include "../state_test.h"
#include "../../src/internal.h"
#include "libretro.h"
#include "nesturbator.h"
#include "movie_fixture.h"
#include "../test_process.h"
#include "../../runner/movie.h"
#include "../../runner/audio_hash.h"

#define W 256u
#define H 240u
#define AUDIO_CAPTURE_CAPACITY 1024u

/* ---- module loading ---- */

#ifdef _WIN32
static HMODULE module;
static int module_open(const char *path)
{
    module = LoadLibraryA(path);
    return module != NULL;
}
static void *module_sym(const char *name)
{
    FARPROC f = GetProcAddress(module, name);
    void *p = NULL;
    memcpy(&p, &f, sizeof p);
    return p;
}
static void module_close(void)
{
    FreeLibrary(module);
}
#else
static void *module;
static int module_open(const char *path)
{
    module = dlopen(path, RTLD_NOW);
    if (module == NULL) {
        fprintf(stderr, "dlopen: %s\n", dlerror());
    }
    return module != NULL;
}
static void *module_sym(const char *name)
{
    return dlsym(module, name);
}
static void module_close(void)
{
    (void)dlclose(module);
}
#endif

/* The 25 entry points, typed as libretro.h declares them (L7511-7840). */
static void(RETRO_CALLCONV *p_set_environment)(retro_environment_t);
static void(RETRO_CALLCONV *p_set_video_refresh)(retro_video_refresh_t);
static void(RETRO_CALLCONV *p_set_audio_sample)(retro_audio_sample_t);
static void(RETRO_CALLCONV *p_set_audio_sample_batch)(retro_audio_sample_batch_t);
static void(RETRO_CALLCONV *p_set_input_poll)(retro_input_poll_t);
static void(RETRO_CALLCONV *p_set_input_state)(retro_input_state_t);
static void(RETRO_CALLCONV *p_init)(void);
static void(RETRO_CALLCONV *p_deinit)(void);
static unsigned(RETRO_CALLCONV *p_api_version)(void);
static void(RETRO_CALLCONV *p_get_system_info)(struct retro_system_info *);
static void(RETRO_CALLCONV *p_get_system_av_info)(struct retro_system_av_info *);
static void(RETRO_CALLCONV *p_set_controller_port_device)(unsigned, unsigned);
static void(RETRO_CALLCONV *p_reset)(void);
static void(RETRO_CALLCONV *p_run)(void);
static size_t(RETRO_CALLCONV *p_serialize_size)(void);
static bool(RETRO_CALLCONV *p_serialize)(void *, size_t);
static bool(RETRO_CALLCONV *p_unserialize)(const void *, size_t);
static void(RETRO_CALLCONV *p_cheat_reset)(void);
static void(RETRO_CALLCONV *p_cheat_set)(unsigned, bool, const char *);
static bool(RETRO_CALLCONV *p_load_game)(const struct retro_game_info *);
static bool(RETRO_CALLCONV *p_load_game_special)(unsigned, const struct retro_game_info *, size_t);
static void(RETRO_CALLCONV *p_unload_game)(void);
static unsigned(RETRO_CALLCONV *p_get_region)(void);
static void *(RETRO_CALLCONV *p_get_memory_data)(unsigned);
static size_t(RETRO_CALLCONV *p_get_memory_size)(unsigned);

static int missing = 0;

/* ISO C has no conversion from void * to a function pointer, so the
   address is copied byte for byte (01-RESEARCH Pitfall 8). */
#define RESOLVE(var, name)                                                                         \
    do {                                                                                           \
        void *p_ = module_sym(name);                                                               \
        if (p_ == NULL) {                                                                          \
            fprintf(stderr, "missing symbol %s\n", name);                                          \
            missing++;                                                                             \
        } else {                                                                                   \
            memcpy(&(var), &p_, sizeof(var));                                                      \
        }                                                                                          \
    } while (0)

static void resolve_all(void)
{
    RESOLVE(p_set_environment, "retro_set_environment");
    RESOLVE(p_set_video_refresh, "retro_set_video_refresh");
    RESOLVE(p_set_audio_sample, "retro_set_audio_sample");
    RESOLVE(p_set_audio_sample_batch, "retro_set_audio_sample_batch");
    RESOLVE(p_set_input_poll, "retro_set_input_poll");
    RESOLVE(p_set_input_state, "retro_set_input_state");
    RESOLVE(p_init, "retro_init");
    RESOLVE(p_deinit, "retro_deinit");
    RESOLVE(p_api_version, "retro_api_version");
    RESOLVE(p_get_system_info, "retro_get_system_info");
    RESOLVE(p_get_system_av_info, "retro_get_system_av_info");
    RESOLVE(p_set_controller_port_device, "retro_set_controller_port_device");
    RESOLVE(p_reset, "retro_reset");
    RESOLVE(p_run, "retro_run");
    RESOLVE(p_serialize_size, "retro_serialize_size");
    RESOLVE(p_serialize, "retro_serialize");
    RESOLVE(p_unserialize, "retro_unserialize");
    RESOLVE(p_cheat_reset, "retro_cheat_reset");
    RESOLVE(p_cheat_set, "retro_cheat_set");
    RESOLVE(p_load_game, "retro_load_game");
    RESOLVE(p_load_game_special, "retro_load_game_special");
    RESOLVE(p_unload_game, "retro_unload_game");
    RESOLVE(p_get_region, "retro_get_region");
    RESOLVE(p_get_memory_data, "retro_get_memory_data");
    RESOLVE(p_get_memory_size, "retro_get_memory_size");
}

/* ---- frontend callbacks: record what the core does ---- */

static int no_game_calls, no_game_value;
static int pixel_format_calls;
static enum retro_pixel_format pixel_format = RETRO_PIXEL_FORMAT_0RGB1555;
static int video_calls;
static unsigned video_width, video_height;
static size_t video_pitch;
static bool video_data_nonnull;
static const void *video_source;
static uint32_t frame[W * H];
static int poll_calls;
static int input_calls;
static uint8_t host_buttons[2];
static int sample_calls;
static int16_t sample_samples[AUDIO_CAPTURE_CAPACITY * 2u];
static int batch_calls;
static size_t batch_frames;
static int batch_nonzero;
static int16_t batch_samples[AUDIO_CAPTURE_CAPACITY * 2u];

static int env_calls;
static int savestate_context_queries, av_enable_queries;
static int host_savestate_context = RETRO_SAVESTATE_CONTEXT_NORMAL;
static int host_av_enable = 3; /* bit 0 video, bit 1 audio (L1767) */

/* The adapter's log interface. Every refused cheat must produce exactly one
   RETRO_LOG_WARN line naming the frontend index (L4030-4089). */
static int log_calls;
static int log_level = -1;
static char log_message[256];

static void RETRO_CALLCONV log_printf(enum retro_log_level level, const char *fmt, ...)
{
    va_list args;

    log_calls++;
    log_level = (int)level;
    va_start(args, fmt);
    (void)vsnprintf(log_message, sizeof log_message, fmt, args);
    va_end(args);
}

static const char *host_region;
static const char *host_board;
static unsigned host_options_version;
static unsigned region_options_v2_calls, region_variables_calls, region_queries;
static unsigned board_queries;
static bool refuse_pixel_format;

/* The fake frontend's extended game info (GET_GAME_INFO_EXT). Off by default, so existing loads
   take the game->path or no-name path; a test enables it and sets the fields it needs. */
static bool host_game_info_ext_available;
static unsigned game_info_ext_queries;
static struct retro_game_info_ext host_game_info_ext;

/* The frontend's message calls: what it offers and what the core sent. */
static unsigned host_message_version; /* 0: the version query is unsupported */
static bool refuse_messages;
static bool refuse_log_interface;
static unsigned message_ext_calls, message_calls, message_frames;
static struct retro_message_ext message_ext;
static char message_text[256];

/* The NES button each joypad id drives, indexed by RETRO_DEVICE_ID_JOYPAD_*. */
static const uint8_t button_bits[9] = {NESTURBATOR_BUTTON_B,      0u,
                                       NESTURBATOR_BUTTON_SELECT, NESTURBATOR_BUTTON_START,
                                       NESTURBATOR_BUTTON_UP,     NESTURBATOR_BUTTON_DOWN,
                                       NESTURBATOR_BUTTON_LEFT,   NESTURBATOR_BUTTON_RIGHT,
                                       NESTURBATOR_BUTTON_A};

/* The remap menu names the core last sent, up to and including the terminator. */
static unsigned descriptor_calls, descriptor_count;
static struct retro_input_descriptor descriptors[32];

static bool RETRO_CALLCONV env(unsigned cmd, void *data)
{
    env_calls++;
    if (cmd == RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION) {
        *(unsigned *)data = host_options_version;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2) {
        const struct retro_core_options_v2 *options = data;
        CHECK(strcmp(options->definitions[0].key, "nesturbator_region") == 0);
        CHECK(strcmp(options->definitions[0].default_value, "Auto") == 0);
        CHECK(strcmp(options->definitions[1].key, "nesturbator_board") == 0);
        CHECK(strcmp(options->definitions[1].default_value, "default") == 0);
        CHECK(strcmp(options->definitions[1].values[0].label, "Default") == 0);
        CHECK(strcmp(options->definitions[1].values[0].value, "default") == 0);
        CHECK(strcmp(options->definitions[1].values[1].label, "FC-GMK") == 0);
        CHECK(strcmp(options->definitions[1].values[1].value, "fc-gmk") == 0);
        CHECK(strstr(options->definitions[1].info, "mapper 69") != NULL);
        region_options_v2_calls++;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_VARIABLES) {
        const struct retro_variable *variables = data;
        CHECK(strcmp(variables[0].key, "nesturbator_region") == 0);
        CHECK(strstr(variables[0].value, "Auto|NTSC|PAL") != NULL);
        CHECK(strcmp(variables[1].key, "nesturbator_board") == 0);
        CHECK(strstr(variables[1].value, "default|fc-gmk") != NULL);
        region_variables_calls++;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_VARIABLE) {
        struct retro_variable *variable = data;
        if (strcmp(variable->key, "nesturbator_region") == 0) {
            region_queries++;
            variable->value = host_region;
            return host_region != NULL;
        }
        if (strcmp(variable->key, "nesturbator_board") == 0) {
            board_queries++;
            variable->value = host_board;
            return host_board != NULL;
        }
        return false;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS) {
        const struct retro_input_descriptor *sent = data;
        descriptor_calls++;
        descriptor_count = 0u;
        while (descriptor_count < 31u && sent[descriptor_count].description != NULL) {
            descriptors[descriptor_count] = sent[descriptor_count];
            descriptor_count++;
        }
        descriptors[descriptor_count] = sent[descriptor_count];
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION) {
        if (refuse_messages || host_message_version == 0u)
            return false;
        *(unsigned *)data = host_message_version;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_MESSAGE_EXT) {
        message_ext_calls++;
        message_ext = *(const struct retro_message_ext *)data;
        (void)snprintf(message_text, sizeof message_text, "%s", message_ext.msg);
        return !refuse_messages;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_MESSAGE) {
        const struct retro_message *message = data;
        message_calls++;
        message_frames = message->frames;
        (void)snprintf(message_text, sizeof message_text, "%s", message->msg);
        return !refuse_messages;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_GAME_INFO_EXT) {
        game_info_ext_queries++;
        if (!host_game_info_ext_available)
            return false;
        *(struct retro_game_info_ext **)data = &host_game_info_ext;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_LOG_INTERFACE) {
        if (refuse_log_interface)
            return false;
        if (data != NULL) {
            ((struct retro_log_callback *)data)->log = log_printf;
        }
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT) {
        savestate_context_queries++;
        if (data != NULL) {
            *(int *)data = host_savestate_context;
        }
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE) {
        av_enable_queries++;
        if (data != NULL) {
            *(int *)data = host_av_enable;
        }
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME) {
        no_game_calls++;
        no_game_value = *(const bool *)data ? 1 : 0;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_PIXEL_FORMAT) {
        pixel_format_calls++;
        pixel_format = *(const enum retro_pixel_format *)data;
        return !refuse_pixel_format;
    }
    return false;
}

static void RETRO_CALLCONV video(const void *data, unsigned width, unsigned height, size_t pitch)
{
    unsigned y;
    video_calls++;
    video_width = width;
    video_height = height;
    video_pitch = pitch;
    video_data_nonnull = data != NULL;
    video_source = data;
    if (data == NULL || width != W || height != H || pitch < W * 4u) {
        return;
    }
    for (y = 0; y < H; y++) {
        memcpy(&frame[y * W], (const unsigned char *)data + y * pitch, W * 4u);
    }
}

static void RETRO_CALLCONV sample(int16_t left, int16_t right)
{
    if ((size_t)sample_calls < AUDIO_CAPTURE_CAPACITY) {
        sample_samples[2u * (size_t)sample_calls] = left;
        sample_samples[2u * (size_t)sample_calls + 1u] = right;
    }
    sample_calls++;
}

static size_t RETRO_CALLCONV batch(const int16_t *data, size_t frames)
{
    size_t i;
    batch_calls++;
    batch_frames = frames;
    CHECK(frames <= AUDIO_CAPTURE_CAPACITY);
    if (frames <= AUDIO_CAPTURE_CAPACITY)
        memcpy(batch_samples, data, frames * 2u * sizeof batch_samples[0]);
    for (i = 0; i < frames * 2u; i++) {
        if (data[i] != 0) {
            batch_nonzero++;
        }
    }
    return frames;
}

static void RETRO_CALLCONV on_poll(void)
{
    poll_calls++;
}

static int16_t RETRO_CALLCONV input(unsigned port, unsigned device, unsigned index, unsigned id)
{
    input_calls++;
    if (port > 1u || device != RETRO_DEVICE_JOYPAD || index != 0u || id >= 9u) {
        CHECK(0);
        return 0;
    }
    return (host_buttons[port] & button_bits[id]) != 0u ? 1 : 0;
}

static void compare_with_ppm(const char *path);

/* One load sent one list: eight buttons on each of two ports, each named for the NES button its id
   drives, then the terminator. */
static void check_descriptors(unsigned calls_before)
{
    static const struct {
        uint8_t bit;
        const char *name;
    } names[8] = {{NESTURBATOR_BUTTON_UP, "Up"},         {NESTURBATOR_BUTTON_DOWN, "Down"},
                  {NESTURBATOR_BUTTON_LEFT, "Left"},     {NESTURBATOR_BUTTON_RIGHT, "Right"},
                  {NESTURBATOR_BUTTON_SELECT, "Select"}, {NESTURBATOR_BUTTON_START, "Start"},
                  {NESTURBATOR_BUTTON_B, "B"},           {NESTURBATOR_BUTTON_A, "A"}};
    unsigned seen[2] = {0u, 0u};

    CHECK_EQ_U64(descriptor_calls, calls_before + 1u);
    CHECK_EQ_U64(descriptor_count, 16u);
    CHECK(descriptors[descriptor_count].description == NULL);
    for (unsigned n = 0u; n < descriptor_count; ++n) {
        const struct retro_input_descriptor *d = &descriptors[n];
        CHECK(d->port < 2u && d->id < 9u);
        CHECK_EQ_U64(d->device, RETRO_DEVICE_JOYPAD);
        CHECK_EQ_U64(d->index, 0u);
        if (d->port >= 2u || d->id >= 9u)
            continue;
        for (unsigned button = 0u; button < 8u; ++button) {
            if (names[button].bit == button_bits[d->id]) {
                CHECK(strcmp(d->description, names[button].name) == 0);
                seen[d->port] |= 1u << button;
            }
        }
    }
    CHECK_EQ_HEX(seen[0], 0xffu);
    CHECK_EQ_HEX(seen[1], 0xffu);
}

/* The console's picture shape: the pixel ratio for the region times 256/240. */
static void check_aspect(float aspect, unsigned region)
{
    const double expected = region == RETRO_REGION_PAL ? 9440000.0 / 6384411.0 : 128.0 / 105.0;
    const double diff = (double)aspect - expected;

    CHECK(diff < 0.000001 && diff > -0.000001);
}

static void check_input_frame_parity(unsigned char *image, size_t image_size, const char *runner,
                                     const char *rom_path, const char *ppm_path)
{
    static const uint8_t program[] = {
        0xa9, 0x3f, 0x8d, 0x06, 0x20, 0xa9, 0x00, 0x8d, 0x06, 0x20, 0xa9, 0x01, 0x8d, 0x16, 0x40,
        0xa9, 0x00, 0x8d, 0x16, 0x40, 0xad, 0x16, 0x40, 0x29, 0x01, 0xd0, 0x05, 0xa9, 0x27, 0x4c,
        0x22, 0x80, 0xa9, 0x16, 0x8d, 0x07, 0x20, 0xa9, 0x0a, 0x8d, 0x01, 0x20, 0x4c, 0x00, 0x80};
    nesturbator_config cfg;
    nesturbator_input scripted;
    nesturbator *nes = NULL;
    nesturbator_frame io;
    struct retro_game_info game;
    uint16_t native[W * H];
    int16_t audio[1024];
    uint32_t palette[512];
    uint32_t mismatches = 0u;

    p_unload_game();
    memset(image, 0, image_size);
    image[0] = 'N';
    image[1] = 'E';
    image[2] = 'S';
    image[3] = 0x1a;
    image[4] = 1;
    image[5] = 1;
    memcpy(image + 16u, program, sizeof program);
    image[16u + 0x3ffau] = 0x00;
    image[16u + 0x3ffbu] = 0x80;
    image[16u + 0x3ffcu] = 0x00;
    image[16u + 0x3ffdu] = 0x80;
    image[16u + 0x3ffeu] = 0x00;
    image[16u + 0x3fffu] = 0x80;
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = image_size;
    CHECK(p_load_game(&game));

    host_buttons[0] = MOVIE_FIXTURE_PORT0;
    host_buttons[1] = MOVIE_FIXTURE_PORT1;
    input_calls = 0;
    video_calls = 0;
    p_run();
    CHECK_EQ_U64(video_calls, 1u);
    CHECK_EQ_U64(input_calls, 16u);

    /* Replay the same owned fixture through the runner and compare host pixels. */
    {
        unsigned char movie_bytes[20] = {'N',
                                         'M',
                                         'O',
                                         'V',
                                         'I',
                                         'E',
                                         '1',
                                         0,
                                         1,
                                         0,
                                         0,
                                         0,
                                         1,
                                         0,
                                         0,
                                         0,
                                         MOVIE_FIXTURE_PORT0,
                                         0,
                                         MOVIE_FIXTURE_PORT1,
                                         0};
        char movie_path[4096];
        char frame_argument[4096];
        const char *const command[] = {runner,     "--rom",        rom_path,       "--movie",
                                       movie_path, "--dump-frame", frame_argument, NULL};
        FILE *rom = fopen(rom_path, "wb");
        FILE *movie = NULL;
        CHECK(rom != NULL);
        if (rom != NULL) {
            CHECK(fwrite(image, 1, image_size, rom) == image_size);
            CHECK(fclose(rom) == 0);
        }
        CHECK(snprintf(movie_path, sizeof movie_path, "%s.movie", rom_path) > 0);
        CHECK(snprintf(frame_argument, sizeof frame_argument, "1:%s", ppm_path) > 0);
        movie = fopen(movie_path, "wb");
        CHECK(movie != NULL);
        if (movie != NULL) {
            CHECK(fwrite(movie_bytes, 1, sizeof movie_bytes, movie) == sizeof movie_bytes);
            CHECK(fclose(movie) == 0);
        }
        CHECK_EQ_U64(test_process_run(command, NULL), 0u);
        compare_with_ppm(ppm_path);
        remove(movie_path);
    }

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    if (nes != NULL) {
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, image_size), NESTURBATOR_OK);
        memset(&scripted, 0, sizeof scripted);
        scripted.size = (uint32_t)sizeof scripted;
        scripted.buttons[0] = host_buttons[0];
        scripted.buttons[1] = host_buttons[1];
        CHECK_EQ_U64(nesturbator_set_input(nes, &scripted), NESTURBATOR_OK);
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = native;
        io.video_pitch = W;
        io.audio = audio;
        io.audio_capacity = 1024u;
        CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
        nesturbator_get_palette(nes, palette, 512u);
        for (uint32_t pixel = 0; pixel < W * H; pixel++) {
            if (frame[pixel] != palette[native[pixel] & 0x1ffu]) {
                mismatches++;
            }
        }
        CHECK_EQ_U64(mismatches, 0u);
        CHECK_EQ_HEX(frame[0], 0xBA3100u);
        nesturbator_destroy(nes);
    }
    p_unload_game();
    memset(host_buttons, 0, sizeof host_buttons);
}

static void check_ines_builder(void)
{
    static uint8_t buf[16u + INES_TRAINER_SIZE + 2u * INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec;
    size_t size;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 2u;
    spec.chr_8k = 1u;
    spec.mapper = 0x102u;
    spec.submapper = 1u;
    spec.nes2 = 1u;
    spec.mirroring_vertical = 1u;
    size = ines_build(buf, sizeof buf, &spec);
    CHECK_EQ_U64(size, 16u + 32768u + 8192u);
    CHECK_EQ_U64(size, ines_size(&spec));
    CHECK_EQ_HEX(buf[6], 0x21u);
    CHECK_EQ_HEX(buf[7], 0x08u);
    CHECK_EQ_HEX(buf[8], 0x11u);
    CHECK_EQ_U64(ines_build(buf, size - 1u, &spec), 0u);
    spec.prg_16k = 0u;
    CHECK_EQ_U64(ines_build(buf, sizeof buf, &spec), 0u);
}

static void check_trainer_frame_parity(const char *runner, const char *rom_path,
                                       const char *ppm_path)
{
    /* The trainer is copied to $7000 by the loader; only its code sets the backdrop to $16 and
       turns the background on. PRG just jumps there. */
    static const uint8_t trainer_code[23] = {0xa9, 0x3f, 0x8d, 0x06, 0x20, 0xa9, 0x00, 0x8d,
                                             0x06, 0x20, 0xa9, 0x16, 0x8d, 0x07, 0x20, 0xa9,
                                             0x0a, 0x8d, 0x01, 0x20, 0x4c, 0x14, 0x70};
    static const uint8_t prg_code[3] = {0x4c, 0x00, 0x70};
    static uint8_t trainer[INES_TRAINER_SIZE];
    static uint8_t image[16u + INES_TRAINER_SIZE + INES_PRG_BANK + INES_CHR_BANK];
    struct ines_spec spec;
    struct retro_game_info game;
    size_t image_size;
    FILE *rom;
    char frame_argument[4096];
    const char *const command[] = {runner, "--rom",        rom_path,       "--frames",
                                   "1",    "--dump-frame", frame_argument, NULL};

    memcpy(trainer, trainer_code, sizeof trainer_code);
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.trainer = trainer;
    spec.prg_code = prg_code;
    spec.prg_code_len = sizeof prg_code;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    image_size = ines_build(image, sizeof image, &spec);
    CHECK(image_size != 0u);
    if (image_size == 0u) {
        return;
    }

    p_unload_game();
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = image_size;
    CHECK(p_load_game(&game));
    p_run();
    CHECK_EQ_HEX(frame[0], 0xBA3100u);

    rom = fopen(rom_path, "wb");
    CHECK(rom != NULL);
    if (rom != NULL) {
        CHECK(fwrite(image, 1, image_size, rom) == image_size);
        CHECK(fclose(rom) == 0);
    }
    CHECK(snprintf(frame_argument, sizeof frame_argument, "1:%s", ppm_path) > 0);
    CHECK_EQ_U64(test_process_run(command, NULL), 0u);
    compare_with_ppm(ppm_path);

    /* Negative control: without the trainer the same PRG jumps into empty RAM, so the colour
       came from the trainer and not from the PRG. */
    p_unload_game();
    spec.trainer = NULL;
    image_size = ines_build(image, sizeof image, &spec);
    CHECK(image_size != 0u);
    game.data = image;
    game.size = image_size;
    CHECK(p_load_game(&game));
    p_run();
    CHECK(frame[0] != 0xBA3100u);
    p_unload_game();
}

/* Reset parity (TUNE-06, D-18): the module's frames after retro_reset equal a direct-API
   instance given the same frames, reset and frames. The reset handler counts resets in RAM $10
   (RAM survives a soft reset) and uses the count to pick the backdrop colour, so the post-reset
   frames differ from the pre-reset ones only if the reset ran the program again. The handler
   follows the NESdev Wiki "PPU power up state" init: an unconditional BIT $2002 clears a vblank
   flag kept from before the reset, then two vblank waits; the second vblank falls about 57,165
   CPU cycles in, after the write-ignore window (29,667 cycles). Three frames after the reset
   (about 89,000 cycles) are enough for the palette write and the $2001 write to land. */
#define RESET_FRAMES 3u
static uint32_t reset_before[W * H];
static uint32_t reset_after[RESET_FRAMES][W * H];

static void check_reset_frame_parity(void)
{
    static const uint8_t handler[] = {
        0x78,             /* 8000 SEI */
        0xe6, 0x10,       /* 8001 INC $10: count resets */
        0x2c, 0x02, 0x20, /* 8003 BIT $2002: clear a kept vblank flag */
        0x2c, 0x02, 0x20, /* 8006 wait1: BIT $2002 */
        0x10, 0xfb,       /* 8009 BPL wait1 */
        0x2c, 0x02, 0x20, /* 800B wait2: BIT $2002 */
        0x10, 0xfb,       /* 800E BPL wait2 */
        0xa9, 0x3f,       /* 8010 LDA #$3F */
        0x8d, 0x06, 0x20, /* 8012 STA $2006 */
        0xa9, 0x00,       /* 8015 LDA #$00 */
        0x8d, 0x06, 0x20, /* 8017 STA $2006 */
        0xa5, 0x10,       /* 801A LDA $10 */
        0x29, 0x03,       /* 801C AND #3 */
        0x18,             /* 801E CLC */
        0x69, 0x11,       /* 801F ADC #$11: backdrop = count + $11 */
        0x8d, 0x07, 0x20, /* 8021 STA $2007 */
        0xa9, 0x0a,       /* 8024 LDA #$0A */
        0x8d, 0x01, 0x20, /* 8026 STA $2001: background on */
        0x4c, 0x29, 0x80  /* 8029 JMP $8029 */
    };
    static uint8_t trainer[INES_TRAINER_SIZE];
    static uint8_t image[16u + INES_TRAINER_SIZE + INES_PRG_BANK + INES_CHR_BANK];
    static uint16_t native[W * H];
    static int16_t audio[1024];
    static uint32_t palette[512];
    struct ines_spec spec;
    struct retro_game_info game;
    nesturbator_config cfg;
    nesturbator_frame io;
    nesturbator *nes = NULL;
    size_t image_size;
    uint8_t counter_before = 0u;
    uint8_t counter_after = 0u;
    uint32_t mismatches = 0u;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.trainer = trainer;
    spec.prg_code = handler;
    spec.prg_code_len = sizeof handler;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    image_size = ines_build(image, sizeof image, &spec);
    CHECK(image_size != 0u);
    if (image_size == 0u) {
        return;
    }

    p_unload_game();
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = image_size;
    CHECK(p_load_game(&game));
    for (unsigned i = 0; i < 3u; i++) {
        p_run();
    }
    memcpy(reset_before, frame, sizeof frame);
    p_reset();
    for (unsigned i = 0; i < RESET_FRAMES; i++) {
        p_run();
        memcpy(reset_after[i], frame, sizeof frame);
    }
    p_unload_game();

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    if (nes == NULL) {
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, image_size), NESTURBATOR_OK);
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = native;
    io.video_pitch = W;
    io.audio = audio;
    io.audio_capacity = 1024u;
    nesturbator_get_palette(nes, palette, 512u);
    for (unsigned i = 0; i < 3u; i++) {
        CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
    }
    CHECK_EQ_U64(nesturbator_peek_cpu_ram(nes, 0x0010u, &counter_before), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_reset(nes), NESTURBATOR_OK);
    for (unsigned i = 0; i < RESET_FRAMES; i++) {
        CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
        for (uint32_t pixel = 0; pixel < W * H; pixel++) {
            if (reset_after[i][pixel] != palette[native[pixel] & 0x1ffu]) {
                mismatches++;
            }
        }
    }
    CHECK_EQ_U64(mismatches, 0u);
    CHECK_EQ_U64(nesturbator_peek_cpu_ram(nes, 0x0010u, &counter_after), NESTURBATOR_OK);
    CHECK_EQ_U64(counter_after, (uint64_t)counter_before + 1u);
    CHECK(reset_after[RESET_FRAMES - 1u][0] != reset_before[0]);
    nesturbator_destroy(nes);
}

/* SAVE-05 (D-21): RETRO_MEMORY_SAVE_RAM is the battery span. The adapter owns its instance and
   the module exports only retro_*, so the span is compared by its bytes with a direct instance
   run for the same frames (equal only if the adapter returns the instance's real span), and by
   its size, a stable address and NULL/0 in every other case. LDA #$A5; STA $6000; LDA #$5A;
   STA $7FFF; JMP * (at $800A). */
static size_t build_save_image(uint8_t *out, size_t cap, uint8_t battery, uint8_t ram_shift,
                               uint8_t nvram_shift)
{
    static const uint8_t code[] = {0xa9u, 0xa5u, 0x8du, 0x00u, 0x60u, 0xa9u, 0x5au,
                                   0x8du, 0xffu, 0x7fu, 0x4cu, 0x0au, 0x80u};
    struct ines_segment seg;
    struct ines_spec spec;
    seg.prg_offset = 0u;
    seg.bytes = code;
    seg.len = sizeof code;
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 2u;
    spec.nes2 = 1u;
    spec.mapper = 1u;
    spec.battery = battery;
    spec.prg_ram_shift = ram_shift;
    spec.prg_nvram_shift = nvram_shift;
    spec.segments = &seg;
    spec.segment_count = 1u;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    return ines_build(out, cap, &spec);
}

static void check_save_memory(void)
{
    static uint8_t image[16u + 2u * INES_PRG_BANK];
    static uint16_t native[W * H];
    static int16_t audio[1024];
    struct retro_game_info game;
    nesturbator_config cfg;
    nesturbator_frame io;
    nesturbator *nes = NULL;
    uint8_t *direct = NULL;
    size_t direct_size = 0u;
    uint8_t *data;
    size_t size;

    p_unload_game();
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);

    size = build_save_image(image, sizeof image, 1u, 0u, 7u);
    CHECK(size != 0u);
    if (size == 0u) {
        return;
    }
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = size;
    CHECK(p_load_game(&game));
    data = (uint8_t *)p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    CHECK(data != NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 8192u);
    CHECK(p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SYSTEM_RAM), 0u);
    for (unsigned i = 0; i < 3u; i++) {
        p_run();
    }
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == data);

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    if (nes != NULL) {
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = native;
        io.video_pitch = W;
        io.audio = audio;
        io.audio_capacity = 1024u;
        for (unsigned i = 0; i < 3u; i++) {
            CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
        }
        CHECK_EQ_U64(
            nesturbator_get_memory(nes, NESTURBATOR_MEMORY_SAVE_RAM, &direct, &direct_size),
            NESTURBATOR_OK);
        CHECK_EQ_U64(direct_size, p_get_memory_size(RETRO_MEMORY_SAVE_RAM));
        CHECK(direct != NULL && direct_size == 8192u);
        if (direct != NULL && direct_size == 8192u) {
            CHECK_EQ_HEX(data[0], 0xa5u);
            CHECK(memcmp(direct, data, direct_size) == 0);
        }
        nesturbator_destroy(nes);
    }
    p_reset();
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == data);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 8192u);
    p_unload_game();
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);

    /* Work RAM without a battery is not a save. */
    size = build_save_image(image, sizeof image, 0u, 7u, 0u);
    CHECK(size != 0u);
    game.size = size;
    CHECK(p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    p_unload_game();
}

/* D-07, D-09: the adapter keeps one instance, so load, unload and reload run on the same
   instance without retro_deinit. Each pass collects a hash of every video frame and of its
   batch audio, and the audio is also compared with a direct-API instance. */
#define LIFE_FRAMES 8u

static uint64_t fnv_add(uint64_t h, const void *data, size_t len)
{
    const unsigned char *p = (const unsigned char *)data;
    for (size_t i = 0; i < len; i++) {
        h = (h ^ p[i]) * 1099511628211ull;
    }
    return h;
}

static void life_pass(const struct retro_game_info *game, uint64_t *video_hash,
                      uint64_t *audio_hash)
{
    CHECK(p_load_game(game));
    for (unsigned i = 0; i < LIFE_FRAMES; i++) {
        p_run();
        video_hash[i] = fnv_add(14695981039346656037ull, frame, sizeof frame);
        audio_hash[i] = fnv_add(14695981039346656037ull, batch_samples,
                                batch_frames * 2u * sizeof batch_samples[0]);
    }
}

static void check_lifecycle_reuse(void)
{
    static uint8_t image[16u + 2u * INES_PRG_BANK];
    static uint16_t native[W * H];
    static int16_t audio[1024];
    uint64_t v1[LIFE_FRAMES], a1[LIFE_FRAMES], v2[LIFE_FRAMES], a2[LIFE_FRAMES];
    struct retro_game_info game;
    nesturbator_config cfg;
    nesturbator_frame io;
    nesturbator *nes = NULL;
    size_t size = build_save_image(image, sizeof image, 1u, 0u, 7u);

    CHECK(size != 0u);
    if (size == 0u) {
        return;
    }
    p_unload_game();
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = size;
    life_pass(&game, v1, a1);
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) != NULL);
    p_unload_game();
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    life_pass(&game, v2, a2);
    CHECK(memcmp(v1, v2, sizeof v1) == 0);
    CHECK(memcmp(a1, a2, sizeof a1) == 0);
    p_unload_game();

    /* A direct-API instance gives the same audio on every frame of the second pass. */
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    if (nes != NULL) {
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = native;
        io.video_pitch = W;
        io.audio = audio;
        io.audio_capacity = 1024u;
        for (unsigned i = 0; i < LIFE_FRAMES; i++) {
            uint64_t h = 14695981039346656037ull;
            CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
            for (size_t k = 0; k < io.audio_count && k < 1024u; k++) {
                h = fnv_add(h, &audio[k], sizeof audio[k]);
                h = fnv_add(h, &audio[k], sizeof audio[k]);
            }
            CHECK(h == a2[i]);
        }
        nesturbator_destroy(nes);
    }
}

/* D-09: load, unload, then no content gives the test card of a fresh start. */
static int frame_equals_ppm(const char *path);
static void check_unload_then_no_content(const char *testframe_path)
{
    static uint8_t image[16u + 2u * INES_PRG_BANK];
    struct retro_game_info game;
    size_t size = build_save_image(image, sizeof image, 1u, 0u, 7u);

    CHECK(size != 0u);
    if (size == 0u) {
        return;
    }
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = size;
    CHECK(p_load_game(&game));
    p_run();
    p_unload_game();
    CHECK(p_load_game(NULL));
    batch_frames = 0u;
    p_run();
    CHECK_EQ_U64(batch_frames, 798u);
    CHECK(frame_equals_ppm(testframe_path));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    p_unload_game();
}

/* D-09: double unload, a rejected image after an unload, and a battery image after a plain one. */
static void check_unload_edges(void)
{
    static uint8_t image[16u + 2u * INES_PRG_BANK];
    static const uint8_t bad[1] = {0x4eu};
    struct retro_game_info game;
    size_t size;

    p_unload_game();
    p_unload_game();
    memset(&game, 0, sizeof game);
    game.data = bad;
    game.size = sizeof bad;
    CHECK(!p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);

    size = build_save_image(image, sizeof image, 0u, 7u, 0u);
    game.data = image;
    game.size = size;
    CHECK(p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    video_calls = 0;
    p_run();
    CHECK_EQ_U64(video_calls, 1);

    /* A rejected image retains the preceding cartridge. This one has no save span. */
    game.data = bad;
    game.size = sizeof bad;
    CHECK(!p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);

    size = build_save_image(image, sizeof image, 1u, 0u, 7u);
    game.data = image;
    game.size = size;
    CHECK(p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) != NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 8192u);
    p_run();
    p_unload_game();
}

/* With no game loaded, retro_reset leaves the next frame equal to the one before it. */
static void check_test_card_reset(void)
{
    static uint32_t before[W * H];

    p_unload_game();
    CHECK(p_load_game(NULL));
    p_run();
    memcpy(before, frame, sizeof frame);
    p_reset();
    p_run();
    CHECK(memcmp(before, frame, sizeof frame) == 0);
    p_unload_game();
}

static void check_sound_frame_parity(unsigned char *image, size_t image_size)
{
    static const uint8_t program[] = {0xa9u, 0x01u, 0x8du, 0x15u, 0x40u, 0xa9u, 0x1fu, 0x8du,
                                      0x00u, 0x40u, 0xa9u, 0x64u, 0x8du, 0x02u, 0x40u, 0xa9u,
                                      0x00u, 0x8du, 0x03u, 0x40u, 0x4cu, 0x14u, 0x80u};
    static uint16_t native[W * H];
    int16_t mono[AUDIO_CAPTURE_CAPACITY];
    nesturbator_config cfg;
    nesturbator_frame io;
    nesturbator *nes = NULL;
    struct retro_game_info game;
    int audible = 0;
    bool loaded;

    p_unload_game();
    memset(image, 0, image_size);
    image[0] = 'N';
    image[1] = 'E';
    image[2] = 'S';
    image[3] = 0x1a;
    image[4] = 1u;
    image[5] = 1u;
    memcpy(image + 16u, program, sizeof program);
    image[16u + 0x3ffau] = 0x00u;
    image[16u + 0x3ffbu] = 0x80u;
    image[16u + 0x3ffcu] = 0x00u;
    image[16u + 0x3ffdu] = 0x80u;
    image[16u + 0x3ffeu] = 0x00u;
    image[16u + 0x3fffu] = 0x80u;
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = image_size;
    loaded = p_load_game(&game);
    CHECK(loaded);
    if (!loaded)
        return;

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    if (nes == NULL) {
        p_unload_game();
        return;
    }
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, image_size), NESTURBATOR_OK);
    memset(host_buttons, 0, sizeof host_buttons);
    for (unsigned frame_index = 0u; frame_index < 2u; frame_index++) {
        batch_calls = 0;
        batch_frames = 0u;
        batch_nonzero = 0;
        sample_calls = 0;
        p_set_audio_sample(sample);
        p_set_audio_sample_batch(NULL);
        p_run();
        CHECK_EQ_U64(batch_calls, 0u);

        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = native;
        io.video_pitch = W;
        io.audio = mono;
        io.audio_capacity = AUDIO_CAPTURE_CAPACITY;
        CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
        CHECK_EQ_U64(sample_calls, io.audio_count);
        if (sample_calls == (int)io.audio_count && io.audio_count <= AUDIO_CAPTURE_CAPACITY) {
            for (size_t i = 0u; i < io.audio_count; i++) {
                CHECK_EQ_U64((uint16_t)sample_samples[2u * i], (uint16_t)mono[i]);
                CHECK_EQ_U64((uint16_t)sample_samples[2u * i + 1u], (uint16_t)mono[i]);
                audible |= mono[i] != 0;
            }
        }
    }
    CHECK(audible != 0);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    for (unsigned frame_index = 0u; frame_index < 2u; frame_index++) {
        batch_calls = 0;
        batch_frames = 0u;
        batch_nonzero = 0;
        sample_calls = 0;
        p_run();
        CHECK_EQ_U64(batch_calls, 1u);
        CHECK_EQ_U64(sample_calls, 0u);

        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = native;
        io.video_pitch = W;
        io.audio = mono;
        io.audio_capacity = AUDIO_CAPTURE_CAPACITY;
        CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
        CHECK_EQ_U64(batch_frames, io.audio_count);
        if (batch_frames == io.audio_count && io.audio_count <= AUDIO_CAPTURE_CAPACITY) {
            for (size_t i = 0u; i < io.audio_count; i++) {
                CHECK_EQ_U64((uint16_t)batch_samples[2u * i], (uint16_t)mono[i]);
                CHECK_EQ_U64((uint16_t)batch_samples[2u * i + 1u], (uint16_t)mono[i]);
            }
        }
        CHECK(batch_nonzero > 0);
    }

    /* Failed frames must not deliver stale or partial audio to either callback. */
    p_unload_game();
    image[16u] = 0x02u; /* JAM */
    CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, image_size), NESTURBATOR_OK);
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = native;
    io.video_pitch = W;
    io.audio = mono;
    io.audio_capacity = AUDIO_CAPTURE_CAPACITY;
    CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_STOP_JAM);

    game.data = image;
    game.size = image_size;
    loaded = p_load_game(&game);
    CHECK(loaded);
    if (loaded) {
        for (unsigned callback_mode = 0u; callback_mode < 2u; callback_mode++) {
            sample_calls = 0;
            batch_calls = 0;
            batch_frames = 0u;
            if (callback_mode == 0u) {
                p_set_audio_sample_batch(NULL);
            } else {
                p_set_audio_sample_batch(batch);
            }
            p_run();
            CHECK_EQ_U64(sample_calls, 0u);
            CHECK_EQ_U64(batch_calls, 0u);
            CHECK_EQ_U64(batch_frames, 0u);
        }
    }

    p_set_audio_sample(NULL);
    p_set_audio_sample_batch(batch);
    nesturbator_destroy(nes);
    p_unload_game();
}

static void check_jam_callback(const uint32_t *expected, bool use_batch)
{
    int old_video = video_calls;
    int old_poll = poll_calls;
    int old_input = input_calls;

    p_set_audio_sample(sample);
    p_set_audio_sample_batch(use_batch ? batch : NULL);
    sample_calls = 0;
    batch_calls = 0;
    batch_frames = 0u;
    p_run();
    CHECK_EQ_U64(video_calls, (uint64_t)old_video + 1u);
    CHECK_EQ_U64(poll_calls, (uint64_t)old_poll + 1u);
    CHECK_EQ_U64(input_calls, (uint64_t)old_input + 16u);
    CHECK(video_data_nonnull);
    CHECK_EQ_U64(video_width, W);
    CHECK_EQ_U64(video_height, H);
    CHECK_EQ_U64(video_pitch, W * sizeof frame[0]);
    CHECK(memcmp(frame, expected, sizeof frame) == 0);
    CHECK_EQ_U64(sample_calls, 0u);
    CHECK_EQ_U64(batch_calls, 0u);
    CHECK_EQ_U64(batch_frames, 0u);
}

static bool run_delayed_jam(uint32_t *last_complete)
{
    bool have_complete = false;

    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    for (unsigned attempt = 0u; attempt < 20u; attempt++) {
        int old_video = video_calls;
        int old_poll = poll_calls;
        int old_input = input_calls;

        sample_calls = 0;
        batch_calls = 0;
        batch_frames = 0u;
        p_run();
        CHECK_EQ_U64(video_calls, (uint64_t)old_video + 1u);
        CHECK_EQ_U64(poll_calls, (uint64_t)old_poll + 1u);
        CHECK_EQ_U64(input_calls, (uint64_t)old_input + 16u);
        CHECK(video_data_nonnull);
        CHECK_EQ_U64(video_width, W);
        CHECK_EQ_U64(video_height, H);
        CHECK_EQ_U64(video_pitch, W * sizeof frame[0]);
        CHECK_EQ_U64(sample_calls, 0u);
        if (batch_calls == 0) {
            CHECK(have_complete);
            if (have_complete) {
                CHECK(memcmp(frame, last_complete, sizeof frame) == 0);
            }
            return have_complete;
        }
        CHECK_EQ_U64(batch_calls, 1u);
        CHECK(batch_frames == 798u || batch_frames == 799u);
        memcpy(last_complete, frame, sizeof frame);
        have_complete = true;
    }
    CHECK(0); /* The generated bounded delay must reach its JAM opcode. */
    return false;
}

static void check_jam_timeline(void);

/* D-10: the adapter repeats only a complete converted frame, and its cache
   lifetime is separate from the native save-state and machine state. */
static void check_jam_presentation(const unsigned char *base_image, size_t image_size)
{
    static const uint8_t delay_then_jam[] = {0xa2u, 0xffu, 0xa0u, 0xffu, 0x88u, 0xd0u,
                                             0xfdu, 0xcau, 0xd0u, 0xf8u, 0xa9u, 0x01u,
                                             0x8du, 0x00u, 0x00u, 0x02u};
    static const uint8_t clear_ram_loop[] = {0xa9u, 0x00u, 0x8du, 0x00u,
                                             0x00u, 0x4cu, 0x05u, 0x80u};
    static const uint8_t reset_gate[] = {0xadu, 0x00u, 0x00u, 0xd0u, 0x07u, 0xa9u, 0x01u,
                                         0x85u, 0x00u, 0x4cu, 0x00u, 0x80u, 0x02u};
    static const uint32_t black[W * H] = {0u};
    uint8_t direct_image[16u + 16384u + 8192u];
    uint8_t delayed_image[16u + 16384u + 8192u];
    uint8_t setup_image[16u + 16384u + 8192u];
    uint32_t last_complete[W * H];
    struct retro_game_info game;
    uint8_t *origin = NULL;
    uint8_t *jammed = NULL;
    uint8_t *roundtrip = NULL;
    size_t state_size;

    CHECK_EQ_U64(image_size, sizeof direct_image);
    if (image_size != sizeof direct_image) {
        return;
    }
    memcpy(direct_image, base_image, image_size);
    direct_image[16u] = 0x02u; /* Immediate JAM at the reset vector. */
    memset(&game, 0, sizeof game);
    game.data = direct_image;
    game.size = image_size;
    CHECK(p_load_game(&game));
    for (unsigned attempt = 0u; attempt < 4u; attempt++) {
        check_jam_callback(black, attempt % 2u == 0u);
    }

    /* Cartridge loading may preserve CPU RAM; explicitly make the reset gate
       marker zero before the initial delayed-JAM run. */
    memcpy(setup_image, base_image, image_size);
    memcpy(setup_image + 16u, clear_ram_loop, sizeof clear_ram_loop);
    game.data = setup_image;
    CHECK(p_load_game(&game));
    p_reset();
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    batch_calls = 0;
    p_run();
    CHECK_EQ_U64(batch_calls, 1u);

    /* The first frame completes visibly; a generated nested delay reaches JAM
       later, while the reset gate makes soft reset re-enter JAM immediately. */
    memcpy(delayed_image, base_image, image_size);
    memcpy(delayed_image + 16u + 0x32u, delay_then_jam, sizeof delay_then_jam);
    memcpy(delayed_image + 16u + 0x100u, reset_gate, sizeof reset_gate);
    delayed_image[16u + 0x3ffau] = 0x00u;
    delayed_image[16u + 0x3ffbu] = 0x81u;
    delayed_image[16u + 0x3ffcu] = 0x00u;
    delayed_image[16u + 0x3ffdu] = 0x81u;
    delayed_image[16u + 0x3ffeu] = 0x00u;
    delayed_image[16u + 0x3fffu] = 0x81u;
    game.data = delayed_image;
    CHECK(p_load_game(&game));

    state_size = p_serialize_size();
    CHECK(state_size > 0u);
    if (state_size == 0u) {
        p_unload_game();
        return;
    }
    origin = (uint8_t *)malloc(state_size);
    jammed = (uint8_t *)malloc(state_size);
    roundtrip = (uint8_t *)malloc(state_size);
    CHECK(origin != NULL && jammed != NULL && roundtrip != NULL);
    if (origin == NULL || jammed == NULL || roundtrip == NULL) {
        free(origin);
        free(jammed);
        free(roundtrip);
        p_unload_game();
        return;
    }
    CHECK(p_serialize(origin, state_size));
    CHECK(run_delayed_jam(last_complete));
    CHECK(memcmp(last_complete, black, sizeof black) != 0);

    sample_calls = 0;
    batch_calls = 0;
    batch_frames = 0u;
    CHECK(p_serialize(jammed, state_size));
    CHECK_EQ_U64(sample_calls, 0u);
    CHECK_EQ_U64(batch_calls, 0u);
    check_jam_callback(last_complete, false);

    /* A refused load preserves the complete presentation. A successful load of the state saved
       at the cached frame keeps it (D-16), without putting pixels into the native state. */
    CHECK(!p_unserialize(jammed, state_size - 1u));
    check_jam_callback(last_complete, true);
    CHECK(p_unserialize(jammed, state_size));
    CHECK(video_source != NULL);
    if (video_source != NULL) {
        CHECK(memcmp(video_source, last_complete, sizeof last_complete) == 0);
    }
    CHECK(p_serialize(roundtrip, state_size));
    CHECK(memcmp(roundtrip, jammed, state_size) == 0);
    check_jam_callback(last_complete, false);

    /* A valid pre-JAM origin clears the latch and deliberately executes again. */
    CHECK(p_unserialize(origin, state_size));
    CHECK(run_delayed_jam(last_complete));
    CHECK(memcmp(last_complete, black, sizeof black) != 0);

    /* CPU RAM survives reset. The generated reset gate sees its marker and
       executes JAM at once, so a valid prior frame would be visibly stale. */
    p_reset();
    check_jam_callback(black, true);

    /* Rebuild a valid cached frame, unload, then reload direct JAM content.
       The no-content frame between sessions also remains a normal completion. */
    CHECK(p_unserialize(origin, state_size));
    sample_calls = 0;
    batch_calls = 0;
    batch_frames = 0u;
    p_run();
    CHECK_EQ_U64(batch_calls, 1u);
    CHECK(video_data_nonnull);
    memcpy(last_complete, frame, sizeof frame);
    p_unload_game();
    CHECK(p_load_game(NULL));
    p_run();
    CHECK(video_data_nonnull);
    game.data = direct_image;
    CHECK(p_load_game(&game));
    check_jam_callback(black, false);
    p_unload_game();

    free(origin);
    free(jammed);
    free(roundtrip);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    check_jam_timeline();
}

/* D-16 amendment: a state from a diverged timeline (same frame number, different input) never
   borrows the cached picture of the other timeline. NMI handler: read controller 1, put a
   backdrop that depends on A in $3F00 (rendering stays off), execute JAM when Start is held. */
static void check_jam_timeline(void)
{
    static const uint8_t reset_code[] = {0x78u, 0xa9u, 0x80u, 0x8du, 0x00u,
                                         0x20u, 0x4cu, 0x06u, 0x80u};
    static const uint8_t nmi_code[] = {
        0xa9u, 0x01u, 0x8du, 0x16u, 0x40u, 0xa9u, 0x00u, 0x8du, 0x16u, 0x40u, /* strobe */
        0xadu, 0x16u, 0x40u, 0x29u, 0x01u, 0xaau,                             /* A -> X */
        0xadu, 0x16u, 0x40u, 0xadu, 0x16u, 0x40u, 0xadu, 0x16u, 0x40u,        /* B, Select, Start */
        0x29u, 0x01u, 0xf0u, 0x01u, 0x02u,                                    /* Start: JAM */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u, 0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa9u,
        0x2au, 0xe0u, 0x00u, 0xf0u, 0x02u, 0xa9u, 0x16u, 0x8du, 0x07u, 0x20u, 0xa9u,
        0x3fu, 0x8du, 0x06u, 0x20u, 0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, /* v back to $3F00 */
        0x40u};
    static const struct ines_segment segments[] = {{0x10u, nmi_code, sizeof nmi_code}};
    static const uint32_t black[W * H] = {0u};
    static uint8_t image[16u + INES_PRG_BANK + INES_CHR_BANK];
    static uint32_t pic_a[W * H];
    static uint32_t pic_b[W * H];
    enum { K = 4 };
    struct ines_spec spec;
    struct retro_game_info game;
    uint8_t *base = NULL, *s_a = NULL, *s_a_prev = NULL, *s_b = NULL;
    size_t state_size;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.prg_code = reset_code;
    spec.prg_code_len = sizeof reset_code;
    spec.segments = segments;
    spec.segment_count = 1u;
    spec.nmi_vector = 0x8010u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    memset(&game, 0, sizeof game);
    game.size = ines_build(image, sizeof image, &spec);
    game.data = image;
    CHECK(game.size != 0u);
    if (game.size == 0u || !p_load_game(&game)) {
        CHECK(0);
        return;
    }
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    state_size = p_serialize_size();
    base = (uint8_t *)malloc(state_size);
    s_a = (uint8_t *)malloc(state_size);
    s_a_prev = (uint8_t *)malloc(state_size);
    s_b = (uint8_t *)malloc(state_size);
    CHECK(base != NULL && s_a != NULL && s_a_prev != NULL && s_b != NULL);
    if (base == NULL || s_a == NULL || s_a_prev == NULL || s_b == NULL) {
        goto done;
    }
    memset(host_buttons, 0, sizeof host_buttons);
    for (unsigned i = 0u; i < 4u; i++) {
        p_run();
    }
    CHECK(p_serialize(base, state_size));
    /* Timeline B: A held for K frames. */
    host_buttons[0] = NESTURBATOR_BUTTON_A;
    for (unsigned i = 0u; i < (unsigned)K; i++) {
        p_run();
    }
    memcpy(pic_b, frame, sizeof pic_b);
    CHECK(p_serialize(s_b, state_size));
    /* Timeline A: the same base, no buttons for K frames. */
    CHECK(p_unserialize(base, state_size));
    host_buttons[0] = 0u;
    for (unsigned i = 0u; i < (unsigned)K; i++) {
        if (i == (unsigned)K - 1u) {
            CHECK(p_serialize(s_a_prev, state_size));
        }
        p_run();
    }
    memcpy(pic_a, frame, sizeof pic_a);
    CHECK(p_serialize(s_a, state_size));
    CHECK(memcmp(pic_a, pic_b, sizeof pic_a) != 0);
    CHECK(memcmp(pic_a, black, sizeof pic_a) != 0);

    /* The same frame number on the other timeline: black, never picture A. */
    CHECK(p_unserialize(s_b, state_size));
    host_buttons[0] = NESTURBATOR_BUTTON_START;
    check_jam_callback(black, true);
    /* The state the cached frame produced: its picture. */
    CHECK(p_unserialize(s_a, state_size));
    check_jam_callback(pic_a, true);
    /* A different frame number: black. */
    CHECK(p_unserialize(s_a_prev, state_size));
    check_jam_callback(black, true);
    /* Back on the cache's timeline again: the picture. */
    CHECK(p_unserialize(s_a, state_size));
    check_jam_callback(pic_a, true);
done:
    memset(host_buttons, 0, sizeof host_buttons);
    free(base);
    free(s_a);
    free(s_a_prev);
    free(s_b);
    p_unload_game();
}

/* ---- the runner's image ---- */

/* Compares the captured frame with the runner's P6 file, pixel by pixel. */
static void compare_with_ppm(const char *path)
{
    static const char header[] = "P6\n256 240\n255\n";
    static unsigned char rgb[W * H * 3u];
    unsigned char head[sizeof header - 1u];
    uint32_t i, mismatches = 0;
    FILE *f = fopen(path, "rb");

    CHECK(f != NULL);
    if (f == NULL) {
        return;
    }
    CHECK(fread(head, 1, sizeof head, f) == sizeof head);
    CHECK(memcmp(head, header, sizeof head) == 0);
    CHECK(fread(rgb, 1, sizeof rgb, f) == sizeof rgb);
    fclose(f);
    for (i = 0; i < W * H; i++) {
        uint32_t want = ((uint32_t)rgb[3u * i] << 16) | ((uint32_t)rgb[3u * i + 1u] << 8) |
                        (uint32_t)rgb[3u * i + 2u];
        if ((frame[i] & 0xFFFFFFu) != want) {
            if (mismatches == 0) {
                fprintf(stderr, "first mismatch at (%u,%u): 0x%06x != 0x%06x\n", (unsigned)(i % W),
                        (unsigned)(i / W), (unsigned)(frame[i] & 0xFFFFFFu), (unsigned)want);
            }
            mismatches++;
        }
    }
    CHECK_EQ_U64(mismatches, 0);
}

static void check_core_timing_and_jam(unsigned char *image, size_t image_size)
{
    uint16_t first[W * H], second[W * H];
    int16_t audio[1024];
    nesturbator_config cfg;
    nesturbator *a = NULL, *b = NULL, *jam = NULL;
    nesturbator_frame fa, fb;
    uint64_t previous_ticks = 0u;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK(nesturbator_create(&cfg, &a) == NESTURBATOR_OK);
    CHECK(nesturbator_create(&cfg, &b) == NESTURBATOR_OK);
    if (a == NULL || b == NULL)
        goto done;
    CHECK(nesturbator_load_cartridge(a, image, image_size) == NESTURBATOR_OK);
    CHECK(nesturbator_load_cartridge(b, image, image_size) == NESTURBATOR_OK);
    for (uint64_t frame_number = 1; frame_number <= 6u; frame_number++) {
        memset(&fa, 0, sizeof fa);
        memset(&fb, 0, sizeof fb);
        fa.size = (uint32_t)sizeof fa;
        fa.video = first;
        fa.video_pitch = W;
        fa.audio = audio;
        fa.audio_capacity = 1024u;
        fb = fa;
        fb.video = second;
        CHECK(nesturbator_run_frame(a, &fa) == NESTURBATOR_OK);
        CHECK(nesturbator_run_frame(b, &fb) == NESTURBATOR_OK);
        CHECK(fa.ticks >= previous_ticks + 714732u);
        CHECK(fa.ticks <= previous_ticks + 714900u);
        CHECK_EQ_U64(fa.ticks % 24u, 0u);
        previous_ticks = fa.ticks;
        CHECK(memcmp(first, second, sizeof first) == 0);
    }
    image[16] = 0x02u; /* JAM */
    CHECK(nesturbator_create(&cfg, &jam) == NESTURBATOR_OK);
    if (jam != NULL) {
        CHECK(nesturbator_load_cartridge(jam, image, image_size) == NESTURBATOR_OK);
        memset(&fa, 0, sizeof fa);
        fa.size = (uint32_t)sizeof fa;
        fa.video = first;
        fa.video_pitch = W;
        fa.audio = audio;
        fa.audio_capacity = 1024u;
        fa.frame_number = 99u;
        fa.ticks = 99u;
        CHECK(nesturbator_run_frame(jam, &fa) == NESTURBATOR_STOP_JAM);
        CHECK_EQ_U64(fa.frame_number, 99u);
        CHECK_EQ_U64(fa.ticks, 99u);
        fa.frame_number = 99u;
        fa.ticks = 99u;
        CHECK(nesturbator_run_frame(jam, &fa) == NESTURBATOR_STOP_JAM);
        CHECK_EQ_U64(fa.frame_number, 99u);
        CHECK_EQ_U64(fa.ticks, 99u);
        fa.frame_number = 100u;
        fa.ticks = 100u;
        CHECK(nesturbator_run_frame(jam, &fa) == NESTURBATOR_STOP_JAM);
        CHECK_EQ_U64(fa.frame_number, 100u);
        CHECK_EQ_U64(fa.ticks, 100u);
    }
done:
    nesturbator_destroy(jam);
    nesturbator_destroy(b);
    nesturbator_destroy(a);
    image[16] = 0xa9u;
}

static void check_ppu_frame_edges(unsigned char *image, size_t image_size)
{
    nesturbator_config cfg;
    nesturbator *probe = NULL;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK(nesturbator_create(&cfg, &probe) == NESTURBATOR_OK);
    if (probe == NULL)
        return;
    image[16u + 0x3ffau] = 0x50u;
    image[16u + 0x3ffbu] = 0x80u;
    CHECK(nesturbator_load_cartridge(probe, image, image_size) == NESTURBATOR_OK);

    probe->ppu.scanline = 241u;
    probe->ppu.dot = 0u;
    probe->ppu.control = 0x80u;
    nesturbator__ppu_run_until(probe, 8u);
    CHECK((probe->ppu.status & 0x80u) != 0u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(probe), 1u);
    CHECK_EQ_U64(probe->cpu.nmi_pending, 0u);
    (void)nesturbator__bus_read(probe, 0x0000u);
    CHECK_EQ_U64(probe->cpu.nmi_pending, 1u);
    CHECK_EQ_U64(probe->cpu.nmi_polled, 0u);
    (void)nesturbator__bus_read(probe, 0x2002u);
    CHECK((probe->ppu.status & 0x80u) == 0u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(probe), 0u);
    CHECK_EQ_U64(probe->cpu.nmi_pending, 1u);
    CHECK_EQ_U64(probe->cpu.nmi_polled, 1u);
    nesturbator__cpu_step(probe);
    CHECK_EQ_U64(probe->cpu.pc, 0x8050u);
    CHECK_EQ_U64(probe->cpu.nmi_pending, 0u);

    nesturbator__ppu_set_ticks(&probe->ppu, 0u);
    probe->ppu.scanline = 241u;
    probe->ppu.dot = 0u;
    probe->ppu.status = 0u;
    probe->cpu.nmi_prev = 0u;
    probe->cpu.nmi_pending = 0u;
    probe->cpu.pc = 0x8000u;
    nesturbator__ppu_run_until(probe, 8u);
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(probe), 1u);
    CHECK_EQ_U64(probe->cpu.nmi_pending, 0u);
    (void)nesturbator__bus_read(probe, 0x0000u);
    CHECK_EQ_U64(probe->cpu.nmi_pending, 1u);
    CHECK_EQ_U64(probe->cpu.nmi_polled, 0u);
    nesturbator__cpu_step(probe);
    CHECK_EQ_U64(probe->cpu.pc, 0x8002u);
    CHECK_EQ_U64(probe->cpu.nmi_pending, 1u);
    CHECK_EQ_U64(probe->cpu.nmi_polled, 1u);
    nesturbator__cpu_step(probe);
    CHECK_EQ_U64(probe->cpu.pc, 0x8050u);
    CHECK_EQ_U64(probe->cpu.nmi_pending, 0u);

    nesturbator__ppu_set_ticks(&probe->ppu, 0u);
    probe->ppu.scanline = 261u;
    probe->ppu.dot = 339u;
    probe->ppu.mask = 0x08u;
    probe->ppu.odd_frame = 1u;
    nesturbator__ppu_run_until(probe, 8u);
    CHECK_EQ_U64(probe->ppu.scanline, 0u);
    CHECK_EQ_U64(probe->ppu.dot, 0u);
    CHECK_EQ_U64(probe->ppu.odd_frame, 0u);

    nesturbator__ppu_set_ticks(&probe->ppu, 0u);
    probe->ppu.scanline = 261u;
    probe->ppu.dot = 339u;
    probe->ppu.odd_frame = 0u;
    nesturbator__ppu_run_until(probe, 8u);
    CHECK_EQ_U64(probe->ppu.scanline, 261u);
    CHECK_EQ_U64(probe->ppu.dot, 340u);
    nesturbator_destroy(probe);
}

/* ---- --rom-parity: a whole ROM through the module, compared with the runner (D-18) ---- */

#define PARITY_SENTINEL 0xA5A5A5A5u

static int read_file(const char *path, unsigned char **data, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long end;
    *data = NULL;
    *size = 0u;
    if (f == NULL) {
        return 0;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (end = ftell(f)) <= 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }
    *data = (unsigned char *)malloc((size_t)end);
    if (*data == NULL || fread(*data, 1, (size_t)end, f) != (size_t)end) {
        free(*data);
        *data = NULL;
        fclose(f);
        return 0;
    }
    fclose(f);
    *size = (size_t)end;
    return 1;
}

/* True when every pixel of the captured frame equals the P6 image. */
static int frame_equals_ppm(const char *path)
{
    static unsigned char rgb[W * H * 3u];
    static const char header[] = "P6\n256 240\n255\n";
    unsigned char head[sizeof header - 1u];
    uint32_t i;
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    if (fread(head, 1, sizeof head, f) != sizeof head || memcmp(head, header, sizeof head) != 0 ||
        fread(rgb, 1, sizeof rgb, f) != sizeof rgb) {
        fclose(f);
        return 0;
    }
    fclose(f);
    for (i = 0; i < W * H; i++) {
        uint32_t want = ((uint32_t)rgb[3u * i] << 16) | ((uint32_t)rgb[3u * i + 1u] << 8) |
                        (uint32_t)rgb[3u * i + 2u];
        if ((frame[i] & 0xFFFFFFu) != want) {
            return 0;
        }
    }
    return 1;
}

/* After the last frame, the battery span must be the file's size and bytes (D-18). */
static void check_sav_expect(const char *path)
{
    unsigned char *want = NULL;
    size_t want_size = 0u, span_size, i;
    const unsigned char *span;

    CHECK(read_file(path, &want, &want_size));
    span = (const unsigned char *)p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    span_size = p_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    CHECK(span != NULL);
    CHECK_EQ_U64(span_size, want_size);
    if (want != NULL && span != NULL && span_size == want_size) {
        for (i = 0u; i < want_size; i++) {
            if (span[i] != want[i]) {
                fprintf(stderr, "libretro.host: save span differs from %s at offset %lu\n", path,
                        (unsigned long)i);
                CHECK(span[i] == want[i]);
                break;
            }
        }
    }
    free(want);
}

/* libretro.host --rom-parity <module> <rom> <frames> <ppm> [--movie FILE] [--testcard PPM]
 *                            [--region auto|ntsc|pal] [--sav-in FILE] [--sav-expect FILE]
 * --region sets the frontend's nesturbator_region option before load; auto leaves
 * it unset so the loader chooses. --sav-in copies FILE into the battery span
 * before the first frame (its size must equal the span); --sav-expect compares
 * the span with FILE after the last frame.
 * Runs the ROM for <frames> frames through the module, feeding the movie's
 * masks as joypad state, and requires the last frame to equal the runner's
 * image <ppm>. The sentinel fill before each retro_run proves the module wrote
 * the frame; --testcard fails a frame that is just the test card. */
static int rom_parity(int argc, char **argv)
{
    const char *movie_path = NULL, *testcard_path = NULL;
    const char *sav_in_path = NULL, *sav_expect_path = NULL;
    const char *region = NULL;
    nesturbator_movie movie;
    struct retro_game_info game;
    unsigned char *rom = NULL;
    size_t rom_size = 0u;
    unsigned long frames;
    unsigned long f;
    uint32_t i, unwritten = 0u;
    char *end = NULL;
    int a;

    memset(&movie, 0, sizeof movie);
    frames = strtoul(argv[4], &end, 10);
    if (end == argv[4] || *end != '\0' || frames == 0ul) {
        fprintf(stderr, "libretro.host: bad frame count %s\n", argv[4]);
        return 2;
    }
    for (a = 6; a < argc; a++) {
        if (strcmp(argv[a], "--movie") == 0 && a + 1 < argc) {
            movie_path = argv[++a];
        } else if (strcmp(argv[a], "--testcard") == 0 && a + 1 < argc) {
            testcard_path = argv[++a];
        } else if (strcmp(argv[a], "--region") == 0 && a + 1 < argc) {
            const char *value = argv[++a];
            if (strcmp(value, "auto") == 0)
                region = NULL;
            else if (strcmp(value, "ntsc") == 0)
                region = "NTSC";
            else if (strcmp(value, "pal") == 0)
                region = "PAL";
            else {
                fprintf(stderr, "libretro.host: bad --region %s\n", value);
                return 2;
            }
        } else if (strcmp(argv[a], "--sav-in") == 0 && a + 1 < argc) {
            sav_in_path = argv[++a];
        } else if (strcmp(argv[a], "--sav-expect") == 0 && a + 1 < argc) {
            sav_expect_path = argv[++a];
        } else {
            fprintf(stderr, "libretro.host: unknown --rom-parity option %s\n", argv[a]);
            return 2;
        }
    }
    if (!module_open(argv[2])) {
        fprintf(stderr, "cannot load %s\n", argv[2]);
        return 1;
    }
    resolve_all();
    CHECK_EQ_U64(missing, 0);
    if (missing != 0) {
        module_close();
        CHECK_DONE();
    }
    if (movie_path != NULL) {
        CHECK(nesturbator_movie_read(movie_path, &movie));
        CHECK(movie.frame_count >= frames);
        if (movie.masks == NULL || movie.frame_count < frames) {
            module_close();
            CHECK_DONE();
        }
    }
    CHECK(read_file(argv[3], &rom, &rom_size));
    if (rom == NULL) {
        nesturbator_movie_free(&movie);
        module_close();
        CHECK_DONE();
    }

    p_set_environment(env);
    host_region = region;
    p_init();
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);

    memset(&game, 0, sizeof game);
    game.data = rom;
    game.size = rom_size;
    CHECK(p_load_game(&game));
    if (sav_in_path != NULL) {
        unsigned char *sav = NULL;
        size_t sav_size = 0u;
        void *span = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
        CHECK(read_file(sav_in_path, &sav, &sav_size));
        CHECK(span != NULL);
        CHECK_EQ_U64(sav_size, p_get_memory_size(RETRO_MEMORY_SAVE_RAM));
        if (sav != NULL && span != NULL && sav_size == p_get_memory_size(RETRO_MEMORY_SAVE_RAM)) {
            memcpy(span, sav, sav_size);
        }
        free(sav);
    }
    video_calls = 0;
    for (f = 0; f < frames; f++) {
        for (i = 0; i < W * H; i++) {
            frame[i] = PARITY_SENTINEL;
        }
        if (movie_path != NULL) {
            host_buttons[0] = movie.masks[f * 2u];
            host_buttons[1] = movie.masks[f * 2u + 1u];
        } else {
            host_buttons[0] = 0u;
            host_buttons[1] = 0u;
        }
        p_run();
    }
    CHECK_EQ_U64(video_calls, frames);
    for (i = 0; i < W * H; i++) {
        unwritten += (frame[i] == PARITY_SENTINEL) ? 1u : 0u;
    }
    CHECK(unwritten < W * H);
    compare_with_ppm(argv[5]);
    if (testcard_path != NULL) {
        CHECK(!frame_equals_ppm(testcard_path));
    }
    if (sav_expect_path != NULL) {
        check_sav_expect(sav_expect_path);
    }
    p_unload_game();
    p_deinit();
    module_close();
    free(rom);
    nesturbator_movie_free(&movie);
    CHECK_DONE();
}

/* ---- --serialize: the save-state entry points through the module (LR-01) ---- */

#define SER_FNV_BASIS 14695981039346656037ull
#define SER_PRE 20u /* frames run before the reference state is taken */
#define SER_ROUND_TRIP 30u
#define SER_PAD 16u /* sentinel bytes past a buffer */
#define SER_SENTINEL 0xCCu
#define SER_MIN_ROMS 5u /* D-20: a pass over fewer ROMs than this cannot succeed */
#define SER_MIN_REFUSALS 12u
#define SER_MIN_FRAMES 120u

static unsigned ser_frames_compared;

/* The input for frame t: a fixed integer pattern on both ports, so every pass of a ROM sees
   the same buttons at the same frame. */
static void ser_set_input(uint32_t t)
{
    uint32_t x = t * 2654435761u + 12345u;
    host_buttons[0] = (uint8_t)(x >> 13);
    host_buttons[1] = (uint8_t)(x >> 5);
}

/* FNV-1a over 32-bit words: the frame is a whole number of pixels, so one multiply per pixel
   instead of per byte gives the same discrimination at a quarter of the cost. */
static uint64_t ser_hash_words(const uint32_t *words, size_t count)
{
    uint64_t h = SER_FNV_BASIS;
    size_t i;
    for (i = 0u; i < count; i++) {
        h = (h ^ words[i]) * 1099511628211ull;
    }
    return h;
}

/* Runs frame t and returns the video and audio hashes the frontend saw. */
static void ser_frame(uint32_t t, uint64_t *video_hash, uint64_t *audio_hash)
{
    ser_set_input(t);
    batch_frames = 0u;
    p_run();
    *video_hash = ser_hash_words(frame, W * H);
    *audio_hash =
        fnv_add(SER_FNV_BASIS, batch_samples, batch_frames * 2u * sizeof batch_samples[0]);
}

/* Frames with the input of frame t and no hashing, for the stretches nothing compares. */
static void ser_run(uint32_t from, uint32_t to)
{
    uint32_t t;
    for (t = from; t < to; t++) {
        ser_set_input(t);
        p_run();
    }
}

static bool ser_load(const unsigned char *rom, size_t size)
{
    struct retro_game_info game;
    memset(&game, 0, sizeof game);
    game.data = rom;
    game.size = size;
    return p_load_game(&game);
}

/* The callbacks the core made, so a refused call can be shown to have made none. */
struct ser_calls {
    int video, batch, sample, env, poll, input;
};

static struct ser_calls ser_calls_now(void)
{
    struct ser_calls c;
    c.video = video_calls;
    c.batch = batch_calls;
    c.sample = sample_calls;
    c.env = env_calls;
    c.poll = poll_calls;
    c.input = input_calls;
    return c;
}

static int ser_calls_equal(struct ser_calls a, struct ser_calls b)
{
    return a.video == b.video && a.batch == b.batch && a.sample == b.sample && a.env == b.env &&
           a.poll == b.poll && a.input == b.input;
}

/* The state size of the same bytes loaded straight into the library. */
static size_t ser_direct_size(const unsigned char *rom, size_t rom_size)
{
    nesturbator_config cfg;
    nesturbator *nes = NULL;
    size_t size = 0u;

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    if (nes != NULL) {
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, rom, rom_size), NESTURBATOR_OK);
        size = nesturbator_state_size(nes);
        nesturbator_destroy(nes);
    }
    return size;
}

/* One ROM argument, with the module's state after SER_PRE frames. */
struct ser_rom {
    const char *path;
    unsigned char *data;
    size_t size;
    size_t state_size;
    unsigned char *state;
    int nmi_sensitive;
};

static int ser_prepare(struct ser_rom *r)
{
    CHECK(read_file(r->path, &r->data, &r->size));
    if (r->data == NULL) {
        return 0;
    }
    CHECK(ser_load(r->data, r->size));
    ser_run(0u, SER_PRE);
    r->state_size = p_serialize_size();
    CHECK(r->state_size != 0u);
    CHECK_EQ_U64(r->state_size, ser_direct_size(r->data, r->size));
    r->state = (unsigned char *)malloc(r->state_size != 0u ? r->state_size : 1u);
    if (r->state == NULL || r->state_size < 64u + 2u) {
        return 0;
    }
    CHECK(p_serialize(r->state, r->state_size));
    p_unload_game();
    return 1;
}

/* D-01, D-04: the size is the library's for the loaded board, constant while the game runs,
   and 0 with no content. */
static void check_serialize_size(const struct ser_rom *r, const struct ser_rom *other)
{
    size_t size;
    uint32_t t;

    CHECK(ser_load(r->data, r->size));
    size = p_serialize_size();
    CHECK_EQ_U64(size, r->state_size);
    for (t = 0u; t < 120u; t++) {
        ser_run(t, t + 1u);
        CHECK_EQ_U64(p_serialize_size(), size);
    }
    ser_frames_compared += 120u;
    p_reset();
    CHECK_EQ_U64(p_serialize_size(), size);
    p_set_controller_port_device(0u, RETRO_DEVICE_JOYPAD);
    CHECK_EQ_U64(p_serialize_size(), size);
    p_set_controller_port_device(1u, RETRO_DEVICE_NONE);
    CHECK_EQ_U64(p_serialize_size(), size);
    p_unload_game();
    CHECK_EQ_U64(p_serialize_size(), 0u);
    CHECK(ser_load(other->data, other->size));
    CHECK_EQ_U64(p_serialize_size(), other->state_size);
    p_unload_game();
    CHECK_EQ_U64(p_serialize_size(), 0u);
}

/* D-02: serialize writes exactly size bytes, or nothing. */
static void check_serialize_writes(const struct ser_rom *r)
{
    size_t n = r->state_size, i;
    unsigned char *a = (unsigned char *)malloc(n + SER_PAD);
    unsigned char *b = (unsigned char *)malloc(n);
    uint64_t v1, a1, v2, a2;

    CHECK(a != NULL && b != NULL);
    if (a == NULL || b == NULL) {
        free(a);
        free(b);
        return;
    }
    CHECK(ser_load(r->data, r->size));
    ser_run(0u, SER_PRE);

    memset(a, SER_SENTINEL, n + SER_PAD);
    CHECK(!p_serialize(a, n - 1u));
    CHECK(!p_serialize(a, 0u));
    CHECK(!p_serialize(NULL, n));
    for (i = 0u; i < n + SER_PAD; i++) {
        if (a[i] != SER_SENTINEL) {
            CHECK_EQ_HEX(a[i], SER_SENTINEL);
            break;
        }
    }
    CHECK(p_serialize(a, n + SER_PAD));
    for (i = n; i < n + SER_PAD; i++) {
        if (a[i] != SER_SENTINEL) {
            CHECK_EQ_HEX(a[i], SER_SENTINEL);
            break;
        }
    }
    CHECK(memcmp(a, r->state, n) == 0);
    CHECK(p_serialize(b, n));
    CHECK(memcmp(a, b, n) == 0);

    /* Loading the same state twice gives the same next frame. */
    CHECK(p_unserialize(a, n));
    ser_frame(SER_PRE, &v1, &a1);
    CHECK(p_unserialize(a, n));
    ser_frame(SER_PRE, &v2, &a2);
    CHECK_EQ_HEX(v1, v2);
    CHECK_EQ_HEX(a1, a2);
    ser_frames_compared += 1u;

    /* The tracer: 30 frames after the state, then the state again and the same 30 frames. */
    {
        uint64_t rv[SER_ROUND_TRIP], ra[SER_ROUND_TRIP];
        uint32_t t;
        CHECK(p_unserialize(a, n));
        for (t = 0u; t < SER_ROUND_TRIP; t++) {
            ser_frame(SER_PRE + t, &rv[t], &ra[t]);
        }
        CHECK(p_unserialize(a, n));
        for (t = 0u; t < SER_ROUND_TRIP; t++) {
            ser_frame(SER_PRE + t, &v1, &a1);
            CHECK_EQ_HEX(v1, rv[t]);
            CHECK_EQ_HEX(a1, ra[t]);
        }
        ser_frames_compared += SER_ROUND_TRIP;
    }
    p_unload_game();
    free(a);
    free(b);
}

/* D-03: every refusal returns false, makes no callback and changes nothing: the next frame
   and the next state equal a control that never made the call. Returns the cases run. */
static unsigned check_unserialize_rejects(const struct ser_rom *r, const struct ser_rom *other)
{
    size_t n = r->state_size;
    unsigned char *buf = (unsigned char *)malloc(2u * n + 1u);
    unsigned char *control = (unsigned char *)malloc(n);
    unsigned char *post = (unsigned char *)malloc(n);
    uint64_t cv, ca, tv, ta;
    unsigned cases = 0u, c;

    CHECK(buf != NULL && control != NULL && post != NULL);
    if (buf == NULL || control == NULL || post == NULL) {
        free(buf);
        free(control);
        free(post);
        return 0u;
    }
    CHECK(ser_load(r->data, r->size));
    ser_run(0u, SER_PRE);
    ser_frame(SER_PRE, &cv, &ca);
    CHECK(p_serialize(control, n));
    p_unload_game();

    for (c = 0u; c < 13u; c++) {
        const void *arg = buf;
        size_t len = n;
        struct ser_calls before, after;
        bool ok;

        memcpy(buf, r->state, n);
        buf[n] = 0u;
        switch (c) {
        case 0:
            arg = NULL;
            break;
        case 1:
            len = 0u;
            break;
        case 2:
            len = 63u;
            break;
        case 3:
            len = n - 1u;
            break;
        case 4:
            len = n + 1u;
            break;
        case 5:
            memcpy(buf + n, r->state, n);
            len = 2u * n;
            break;
        case 6:
            buf[0] ^= 0x01u;
            break;
        case 7:
            buf[8] ^= 0x01u;
            break;
        case 8:
            buf[10] ^= 0x01u;
            break;
        case 9:
            buf[20] ^= 0x01u;
            break;
        case 10:
            buf[28] ^= 0x01u;
            break;
        case 11:
            buf[64u + (n - 64u) / 2u] ^= 0x01u;
            break;
        default:
            if (other == r) {
                continue;
            }
            arg = other->state;
            len = other->state_size;
            break;
        }
        if (c == 0u) {
            CHECK(ser_load(r->data, r->size));
        }
        /* The reference state puts the module at frame SER_PRE; the call under test follows. */
        CHECK(p_unserialize(r->state, n));
        before = ser_calls_now();
        ok = p_unserialize(arg, len);
        after = ser_calls_now();
        CHECK(!ok);
        CHECK(ser_calls_equal(before, after));
        ser_frame(SER_PRE, &tv, &ta);
        CHECK_EQ_HEX(tv, cv);
        CHECK_EQ_HEX(ta, ca);
        CHECK(p_serialize(post, n));
        CHECK(memcmp(post, control, n) == 0);
        ser_frames_compared += 1u;
        cases++;
    }
    p_unload_game();
    free(buf);
    free(control);
    free(post);
    return cases;
}

/* D-05: a state loaded straight after load, and straight after reset, continues as saved. */
static void check_unserialize_before_run(const struct ser_rom *r)
{
    enum { N = 12 };
    size_t n = r->state_size;
    unsigned char *s_load = (unsigned char *)malloc(n);
    unsigned char *s_mid = (unsigned char *)malloc(n);
    uint64_t v1[N], a1[N], v3[N], a3[N], v, a;
    uint32_t t;

    CHECK(s_load != NULL && s_mid != NULL);
    if (s_load == NULL || s_mid == NULL) {
        free(s_load);
        free(s_mid);
        return;
    }
    CHECK(ser_load(r->data, r->size));
    CHECK(p_serialize(s_load, n));
    for (t = 0u; t < N; t++) {
        ser_frame(t, &v1[t], &a1[t]);
    }
    CHECK(p_serialize(s_mid, n));
    CHECK(memcmp(s_load, s_mid, n) != 0);
    for (t = N; t < 2u * N; t++) {
        ser_frame(t, &v3[t - N], &a3[t - N]);
    }

    CHECK(ser_load(r->data, r->size));
    CHECK(p_unserialize(s_load, n));
    for (t = 0u; t < N; t++) {
        ser_frame(t, &v, &a);
        CHECK_EQ_HEX(v, v1[t]);
        CHECK_EQ_HEX(a, a1[t]);
    }

    CHECK(ser_load(r->data, r->size));
    ser_run(0u, N);
    ser_run(N, N + 10u);
    p_reset();
    CHECK(p_unserialize(s_mid, n));
    for (t = N; t < 2u * N; t++) {
        ser_frame(t, &v, &a);
        CHECK_EQ_HEX(v, v3[t - N]);
        CHECK_EQ_HEX(a, a3[t - N]);
    }
    ser_frames_compared += 2u * N;
    p_unload_game();
    free(s_load);
    free(s_mid);
}

/* D-07, D-08: the bytes are the same whichever savestate context and audio/video flags the
   host reports. The core queries neither, so the host's query counters stay zero. */
static void check_serialize_contexts(const struct ser_rom *r)
{
    static const int contexts[6] = {RETRO_SAVESTATE_CONTEXT_NORMAL,
                                    RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE,
                                    RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_BINARY,
                                    RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY,
                                    RETRO_SAVESTATE_CONTEXT_NORMAL,
                                    RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY};
    static const int av_flags[6] = {3, 3, 3, 3, 0, 0};
    size_t n = r->state_size;
    unsigned char *ref = (unsigned char *)malloc(3u * n);
    unsigned char *got = (unsigned char *)malloc(n);
    unsigned pass;

    CHECK(ref != NULL && got != NULL);
    if (ref == NULL || got == NULL) {
        free(ref);
        free(got);
        return;
    }
    for (pass = 0u; pass < 6u; pass++) {
        unsigned k;
        host_savestate_context = contexts[pass];
        host_av_enable = av_flags[pass];
        CHECK(ser_load(r->data, r->size));
        for (k = 0u; k < 3u; k++) {
            ser_run(k * 3u, (k + 1u) * 3u);
            if (pass == 0u) {
                CHECK(p_serialize(ref + k * n, n));
            } else {
                CHECK(p_serialize(got, n));
                CHECK(memcmp(got, ref + k * n, n) == 0);
            }
        }
        p_unload_game();
    }
    host_savestate_context = RETRO_SAVESTATE_CONTEXT_NORMAL;
    host_av_enable = 3;
    ser_frames_compared += 9u;
    free(ref);
    free(got);
}

/* D-09: a load every frame leaves the battery span where it was, and loading the same state
   again never moves the save generation. */
static void check_unserialize_battery(const struct ser_rom *r)
{
    static uint16_t native[W * H];
    static int16_t audio[1024];
    nesturbator_config cfg;
    nesturbator_frame io;
    nesturbator *nes = NULL;
    size_t n = r->state_size;
    unsigned char *buf = (unsigned char *)malloc(n);
    void *span;
    unsigned i, loads = 0u;

    CHECK(buf != NULL);
    if (buf == NULL) {
        return;
    }
    CHECK(ser_load(r->data, r->size));
    span = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    CHECK(span != NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 8192u);
    ser_run(0u, 5u);
    CHECK(p_serialize(buf, n));
    for (i = 0u; i < 60u; i++) {
        ser_run(5u + i, 6u + i);
        CHECK(p_unserialize(buf, n));
        loads++;
        CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == span);
        CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 8192u);
    }
    CHECK_EQ_U64(loads, 60u);
    p_unload_game();

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    if (nes != NULL) {
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, r->data, r->size), NESTURBATOR_OK);
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = native;
        io.video_pitch = W;
        io.audio = audio;
        io.audio_capacity = 1024u;
        for (i = 0u; i < 5u; i++) {
            CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
        }
        CHECK_EQ_U64(nesturbator_save_state(nes, buf, n), NESTURBATOR_OK);
        loads = 0u;
        for (i = 0u; i < 60u; i++) {
            uint64_t before, after;
            CHECK_EQ_U64(nesturbator_run_frame(nes, &io), NESTURBATOR_OK);
            before = nesturbator_save_generation(nes);
            CHECK_EQ_U64(nesturbator_load_state(nes, buf, n), NESTURBATOR_OK);
            after = nesturbator_save_generation(nes);
            /* nesturbator.h: a load counts once when it changes the battery bytes and not at
               all when it leaves them alone, so the frames since the save may cost one. */
            CHECK(after == before || after == before + 1u);
            /* The same state again, as rewind does, never moves it. */
            CHECK_EQ_U64(nesturbator_load_state(nes, buf, n), NESTURBATOR_OK);
            CHECK_EQ_U64(nesturbator_save_generation(nes), after);
            loads++;
        }
        CHECK_EQ_U64(loads, 60u);
        nesturbator_destroy(nes);
    }
    free(buf);
}

/* D-01, D-02, D-03 with nothing to save: no content, the test card, a refused load, unload. */
static void check_serialize_no_content(const struct ser_rom *r)
{
    static unsigned char bad[1] = {0x4eu};
    unsigned char *buf = (unsigned char *)malloc(r->state_size + SER_PAD);
    unsigned char *prior = (unsigned char *)malloc(r->state_size);
    uint64_t cv[4], ca[4], tv, ta;
    uint32_t t;
    unsigned pass;
    size_t i;

    CHECK(buf != NULL && prior != NULL);
    if (buf == NULL || prior == NULL) {
        free(prior);
        free(buf);
        return;
    }
    /* A bad replacement keeps the current game's canonical snapshot. */
    CHECK(ser_load(r->data, r->size));
    CHECK_EQ_U64(p_serialize_size(), r->state_size);
    CHECK(p_serialize(prior, r->state_size));
    CHECK(!ser_load(bad, sizeof bad));
    CHECK_EQ_U64(p_serialize_size(), r->state_size);
    CHECK(p_serialize(buf, r->state_size));
    CHECK(memcmp(prior, buf, r->state_size) == 0);
    free(prior);

    for (pass = 0u; pass < 4u; pass++) {
        bool ok;
        p_unload_game();
        switch (pass) {
        case 0:
            break;
        case 1:
            CHECK(p_load_game(NULL));
            break;
        case 2:
            CHECK(!ser_load(bad, sizeof bad));
            break;
        default:
            CHECK(ser_load(r->data, r->size));
            p_unload_game();
            break;
        }
        CHECK_EQ_U64(p_serialize_size(), 0u);
        memset(buf, SER_SENTINEL, r->state_size + SER_PAD);
        ok = p_serialize(buf, r->state_size + SER_PAD);
        CHECK(!ok);
        for (i = 0u; i < r->state_size + SER_PAD; i++) {
            if (buf[i] != SER_SENTINEL) {
                CHECK_EQ_HEX(buf[i], SER_SENTINEL);
                break;
            }
        }
        CHECK(!p_unserialize(r->state, r->state_size));
        CHECK(!p_unserialize(NULL, r->state_size));
    }

    /* The test card's frames are unchanged by the refused calls. */
    p_unload_game();
    CHECK(p_load_game(NULL));
    for (t = 0u; t < 4u; t++) {
        ser_frame(t, &cv[t], &ca[t]);
    }
    CHECK(p_load_game(NULL));
    ser_run(0u, 2u);
    {
        struct ser_calls before = ser_calls_now(), after;
        CHECK(!p_serialize(buf, r->state_size));
        CHECK(!p_unserialize(r->state, r->state_size));
        after = ser_calls_now();
        CHECK(ser_calls_equal(before, after));
    }
    for (t = 2u; t < 4u; t++) {
        ser_frame(t, &tv, &ta);
        CHECK_EQ_HEX(tv, cv[t]);
        CHECK_EQ_HEX(ta, ca[t]);
    }
    ser_frames_compared += 2u;
    p_unload_game();
    free(buf);
}

/* D-04: a jammed CPU does not change the size. */
static void check_serialize_jam(void)
{
    static unsigned char image[16u + 16384u + 8192u];
    size_t size;

    memset(image, 0, sizeof image);
    memcpy(image, "NES\x1a", 4u);
    image[4] = 1u;
    image[5] = 1u;
    image[16] = 0x02u; /* JAM */
    image[16u + 0x3ffau] = 0x00u;
    image[16u + 0x3ffbu] = 0x80u;
    image[16u + 0x3ffcu] = 0x00u;
    image[16u + 0x3ffdu] = 0x80u;
    image[16u + 0x3ffeu] = 0x00u;
    image[16u + 0x3fffu] = 0x80u;
    CHECK(ser_load(image, sizeof image));
    size = p_serialize_size();
    CHECK_EQ_U64(size, ser_direct_size(image, sizeof image));
    CHECK(size != 0u);
    p_run();
    p_run();
    CHECK_EQ_U64(p_serialize_size(), size);
    p_unload_game();
}

enum fixture_role { FIXTURE_ROLE_GENERIC, FIXTURE_ROLE_NESTEROIDS, FIXTURE_ROLE_MMC1_BATTERY };

/* Fixture roles use only the exact final filename; path bytes stay untouched. */
static const char *fixture_final_component(const char *path)
{
    const char *component;

    if (path == NULL) {
        return NULL;
    }
    component = path;
    for (const char *cursor = path; *cursor != '\0'; cursor++) {
        if (*cursor == '/') {
            component = cursor + 1;
        }
#if defined(_WIN32)
        else if (*cursor == '\\') {
            component = cursor + 1;
        }
#endif
    }
    if (*component == '\0') {
        return NULL;
    }
    return component;
}

static enum fixture_role fixture_role_for_path(const char *path)
{
    const char *component = fixture_final_component(path);

    if (component != NULL && strcmp(component, "nesteroids.nes") == 0) {
        return FIXTURE_ROLE_NESTEROIDS;
    }
    if (component != NULL && strcmp(component, "M1_P128K_C128K_S8K.nes") == 0) {
        return FIXTURE_ROLE_MMC1_BATTERY;
    }
    return FIXTURE_ROLE_GENERIC;
}

static int fixture_role_selftest(void)
{
    unsigned cases = 0u;

    CHECK_EQ_U64(fixture_role_for_path("games/nesteroids.nes"), FIXTURE_ROLE_NESTEROIDS);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("roms/M1_P128K_C128K_S8K.nes"), FIXTURE_ROLE_MMC1_BATTERY);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("nesteroids/generic.nes"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("M1_P128K_C128K_S8K/generic.nes"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/not-nesteroids.nes"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/nesteroids.nes.bak"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/xM1_P128K_C128K_S8K.nes"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/M1_P128K_C128K_S8K.nes.old"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/Nesteroids.nes"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/m1_P128K_C128K_S8K.nes"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path(""), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path(NULL), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/nesteroids.nes/"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/M1_P128K_C128K_S8K.nes/"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games with spaces/nesteroids.nes"),
                 FIXTURE_ROLE_NESTEROIDS);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games with spaces/M1_P128K_C128K_S8K.nes"),
                 FIXTURE_ROLE_MMC1_BATTERY);
    cases++;
#if defined(_WIN32)
    CHECK_EQ_U64(fixture_role_for_path("games\\nesteroids.nes"), FIXTURE_ROLE_NESTEROIDS);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games\\M1_P128K_C128K_S8K.nes"), FIXTURE_ROLE_MMC1_BATTERY);
    cases++;
#else
    CHECK_EQ_U64(fixture_role_for_path("games\\nesteroids.nes"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games\\M1_P128K_C128K_S8K.nes"), FIXTURE_ROLE_GENERIC);
    cases++;
#endif
#if defined(_WIN32)
    CHECK_EQ_U64(fixture_role_for_path("games\\nesteroids.nes\\"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games\\M1_P128K_C128K_S8K.nes\\"), FIXTURE_ROLE_GENERIC);
    cases++;
#else
    CHECK_EQ_U64(fixture_role_for_path("games/nesteroids.nes\\"), FIXTURE_ROLE_GENERIC);
    cases++;
    CHECK_EQ_U64(fixture_role_for_path("games/M1_P128K_C128K_S8K.nes\\"), FIXTURE_ROLE_GENERIC);
    cases++;
#endif
    printf("libretro.fixture_roles: cases=%u\n", cases);
    CHECK_EQ_U64(cases, 20u);
    CHECK_DONE();
}

/* libretro.host --serialize <module> <rom>... */
static int serialize_mode(int argc, char **argv)
{
    struct ser_rom *roms;
    unsigned count, i, min_refusals = 1000u, battery_roms = 0u;

    if (argc < 4) {
        fprintf(stderr, "usage: libretro.host --serialize <module> <rom>...\n");
        return 2;
    }
    if (!module_open(argv[2])) {
        fprintf(stderr, "cannot load %s\n", argv[2]);
        return 1;
    }
    resolve_all();
    CHECK_EQ_U64(missing, 0);
    if (missing != 0) {
        module_close();
        CHECK_DONE();
    }
    count = (unsigned)(argc - 3);
    roms = (struct ser_rom *)calloc(count, sizeof roms[0]);
    CHECK(roms != NULL);
    if (roms == NULL) {
        module_close();
        CHECK_DONE();
    }
    p_set_environment(env);
    p_init();
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);

    for (i = 0u; i < count; i++) {
        roms[i].path = argv[3u + i];
        if (!ser_prepare(&roms[i])) {
            CHECK(0);
            goto done;
        }
    }
    check_serialize_no_content(&roms[0]);
    check_serialize_jam();
    for (i = 0u; i < count; i++) {
        unsigned refusals;
        check_serialize_size(&roms[i], &roms[(i + 1u) % count]);
        check_serialize_writes(&roms[i]);
        refusals = check_unserialize_rejects(&roms[i], &roms[(i + 1u) % count]);
        if (refusals < min_refusals) {
            min_refusals = refusals;
        }
        check_unserialize_before_run(&roms[i]);
        check_serialize_contexts(&roms[i]);
        if (fixture_role_for_path(roms[i].path) == FIXTURE_ROLE_MMC1_BATTERY) {
            check_unserialize_battery(&roms[i]);
            battery_roms++;
        }
    }
    /* D-20: counts that rule out a pass that did nothing. */
    CHECK(count >= SER_MIN_ROMS);
    CHECK(min_refusals >= SER_MIN_REFUSALS);
    CHECK(ser_frames_compared >= SER_MIN_FRAMES * count);
    CHECK_EQ_U64(battery_roms, 1u);
    CHECK_EQ_U64(savestate_context_queries, 0u);
    CHECK_EQ_U64(av_enable_queries, 0u);
    printf("libretro.serialize: roms=%u min_refusals=%u frames_compared=%u battery_roms=%u "
           "context_queries=%d av_queries=%d\n",
           count, min_refusals, ser_frames_compared, battery_roms, savestate_context_queries,
           av_enable_queries);
done:
    for (i = 0u; i < count; i++) {
        free(roms[i].data);
        free(roms[i].state);
    }
    free(roms);
    p_deinit();
    module_close();
    CHECK_DONE();
}

/* ---- --runahead: a run-ahead host through the module's entry points (LR-02) ---- */

/* RetroArch's single-instance run-ahead order, from docs.libretro.com/guides/runahead: run the
   real frame, save the state, run N frames ahead, show the last of them, load the state. The
   guide does not say whose audio is kept, so both streams are asserted: the real frames' audio
   equals the uninterrupted run, and the last speculative frame's audio equals the uninterrupted
   run shifted by N frames. */
#define RA_SPECULATIVE_ORDER "run, save, run ahead, show last, load"

enum rah_control {
    RAH_NORMAL,
    RAH_SKIP_LOAD,  /* never load the saved state */
    RAH_STALE_LOAD, /* load the state saved one tick earlier */
    RAH_LATE_INPUT, /* apply every input one frame late */
    RAH_AUDIO_LEAK  /* keep the speculative frame's audio in the real stream */
};

#define RAH_MIN_ROMS 7u /* D-20: a pass over fewer ROMs than this cannot succeed */
#define RAH_NMI_TICKS 12u
#define RAH_ENTRY_TICKS 4u
#define RAH_ENTRY_CUTPOINT_CLASSES 20u
#define RAH_ENTRY_DEPTH_CASES (RAH_ENTRY_CUTPOINT_CLASSES * RA_MAX_DEPTH)
#define RAH_ENTRY_SCRIPT_CASES (RAH_ENTRY_DEPTH_CASES * 2u)
#define RAH_ENTRY_CONTROLS 4u
#define RAH_ENTRY_INHIBITED_HISTORIES 4u
#define RAH_ENTRY_INHIBITED_SCRIPT_CASES (RAH_ENTRY_INHIBITED_HISTORIES * RA_MAX_DEPTH * 2u)

struct rah_result {
    unsigned ticks;             /* ticks run */
    unsigned states;            /* states compared with the oracle */
    unsigned mismatches;        /* comparisons that differed */
    unsigned marker_mismatches; /* NMI guest markers that differed */
    int report;                 /* print the first mismatch */
    /* JAM oracle only (D-17) */
    unsigned silent_real; /* real ticks that delivered zero audio frames */
    unsigned load_skips;  /* ticks whose load-has-work check was skipped */
    unsigned cls[4];      /* window classes: no JAM in sight, JAM in the speculative frames,
                             the boundary t = J-1, a jammed state loaded */
};

static void rah_mismatch(struct rah_result *r, const char *what, uint32_t t)
{
    if (r->mismatches == 0u && r->report) {
        fprintf(stderr, "libretro.runahead: %s differs at tick %u\n", what, (unsigned)t);
    }
    r->mismatches++;
}

static void rah_marker_mismatch(struct rah_result *r, uint32_t t)
{
    r->marker_mismatches++;
    rah_mismatch(r, "guest NMI marker", t);
}

static void rah_set_buttons(uint16_t b)
{
    host_buttons[0] = (uint8_t)(b & 0xffu);
    host_buttons[1] = (uint8_t)(b >> 8);
}

/* The input the host applies at frame k of the script; the late-input control shifts it. */
static uint16_t rah_input(const uint16_t *in, enum rah_control ctl, uint32_t k)
{
    if (ctl == RAH_LATE_INPUT) {
        return k == 0u ? 0u : in[k - 1u];
    }
    return in[k];
}

/* The video the host showed, hashed the way the oracle hashes a frame. */
static uint64_t rah_frame_hash(void)
{
    return ra_hash_words(frame, W * H);
}

static uint64_t rah_audio_hash(void)
{
    return ra_audio_hash_stereo(batch_samples, batch_frames);
}

/* Runs T displayed ticks of the module at depth N over the script in (T + RA_MAX_DEPTH
   entries) and compares every tick with the oracle o (T + RA_MAX_DEPTH frames). two is NULL in
   real-input mode, where the speculative frames get the script's real future inputs and the
   visible frame must equal the oracle's frame t+N; otherwise it is the two-instance model's
   visible hash per tick, and the speculative frames repeat in[t] as RetroArch does. */
static void rah_run(const struct ser_rom *rom, unsigned N, const uint16_t *in, uint32_t T,
                    const struct ra_oracle *o, const uint64_t *two, enum rah_control ctl,
                    struct rah_result *res)
{
    size_t ss;
    unsigned char *r_now = NULL, *r_prev = NULL, *pre = NULL;
    const uint32_t J = o->jam_frame;
    const int jam = J != RA_NO_JAM;

    if (!ser_load(rom->data, rom->size)) {
        CHECK(0);
        return;
    }
    ss = p_serialize_size();
    CHECK_EQ_U64(ss, o->state_size);
    r_now = (unsigned char *)malloc(ss);
    r_prev = (unsigned char *)malloc(ss);
    pre = (unsigned char *)malloc(ss);
    if (r_now == NULL || r_prev == NULL || pre == NULL || ss != o->state_size) {
        CHECK(0);
        goto out;
    }
    CHECK(p_serialize(r_prev, ss));
    for (uint32_t t = 0u; t < T; t++) {
        uint64_t real_video, real_audio, spec_audio = 0u, visible;

        /* The real frame: its video is dropped, its audio kept. */
        rah_set_buttons(rah_input(in, ctl, t));
        batch_frames = 0u;
        p_run();
        real_video = rah_frame_hash();
        real_audio = rah_audio_hash();
        if (jam && batch_frames == 0u) {
            res->silent_real++;
        }
        if (real_video != o->video[t]) {
            rah_mismatch(res, "real video", t);
        }
        CHECK(p_serialize(r_now, ss));
        res->states++;
        const uint8_t *real_state = o->state + (size_t)t * ss;
        if (ra_state_frame_number(r_now) != ra_state_frame_number(real_state)) {
            rah_mismatch(res, "frame number", t);
        }
        if (ra_state_ticks(r_now) != ra_state_ticks(real_state)) {
            rah_mismatch(res, "ticks", t);
        }
        if (rom->nmi_sensitive &&
            !ra_state_has_nmi_marker(rom->data, rom->size, r_now, ss, (uint8_t)(t + 1u))) {
            rah_marker_mismatch(res, t);
        }
        if (memcmp(r_now, real_state, ss) != 0) {
            rah_mismatch(res, "saved state", t);
        }

        /* N speculative frames: their audio is dropped; the last one's video is shown. */
        visible = real_video;
        for (unsigned j = 1u; j <= N; j++) {
            rah_set_buttons(rah_input(in, ctl, two != NULL ? t : t + j));
            batch_frames = 0u;
            p_run();
        }
        if (N > 0u) {
            visible = rah_frame_hash();
            spec_audio = rah_audio_hash();
        }
        if (rom->nmi_sensitive && N > 0u) {
            uint32_t future = t + N;
            const uint8_t *future_state = o->state + (size_t)future * ss;
            if (!p_serialize(pre, ss)) {
                CHECK(0);
            } else {
                if (!ra_state_has_nmi_marker(rom->data, rom->size, pre, ss,
                                             (uint8_t)(future + 1u))) {
                    rah_marker_mismatch(res, t);
                }
                if (ra_state_frame_number(pre) != ra_state_frame_number(future_state)) {
                    rah_mismatch(res, "speculative frame number", t);
                }
                if (ra_state_ticks(pre) != ra_state_ticks(future_state)) {
                    rah_mismatch(res, "speculative ticks", t);
                }
            }
        }
        if (ctl == RAH_AUDIO_LEAK) {
            real_audio = ra_fnv_bytes(real_audio, &spec_audio, sizeof spec_audio);
        }
        if (real_audio != o->audio[t]) {
            rah_mismatch(res, "real audio", t);
        }
        if (visible != (two != NULL ? two[t] : o->video[t + N])) {
            rah_mismatch(res, "visible video", t);
        }
        if (N > 0u && two == NULL && spec_audio != o->audio[t + N]) {
            rah_mismatch(res, "speculative audio", t);
        }
        /* D-17: from the tick whose window reaches the JAM on, the picture is the last converted
           frame, never black. */
        if (jam && ctl == RAH_NORMAL && t + N >= J && visible != o->rec[J - 1u].hash) {
            rah_mismatch(res, "frozen picture", t);
        }
        if (jam && ctl == RAH_NORMAL) {
            res->cls[0] += t + N < J ? 1u : 0u;
            res->cls[1] += t < J && J <= t + N ? 1u : 0u;
            res->cls[2] += t + 1u == J ? 1u : 0u;
            res->cls[3] += t >= J ? 1u : 0u;
        }

        /* The load has work to do: the state after the speculative frames is not R(t+1). Once the
           real frame has JAMmed, the latched state is all there is, and the check is skipped. */
        if (N > 0u && ctl == RAH_NORMAL) {
            CHECK(p_serialize(pre, ss));
            if (jam && !o->rec[t].valid) {
                res->load_skips++;
            } else {
                CHECK(memcmp(pre, r_now, ss) != 0);
            }
        }
        if (ctl == RAH_STALE_LOAD) {
            CHECK(p_unserialize(r_prev, ss));
        } else if (ctl != RAH_SKIP_LOAD) {
            CHECK(p_unserialize(r_now, ss));
        }
        memcpy(r_prev, r_now, ss);
        res->ticks++;
    }
    /* The final state is the uninterrupted run's. */
    CHECK(p_serialize(r_now, ss));
    res->states++;
    if (memcmp(r_now, o->state + (size_t)(T - 1u) * ss, ss) != 0) {
        rah_mismatch(res, "final state", T);
    }
out:
    free(r_now);
    free(r_prev);
    free(pre);
    p_unload_game();
}

/* Tallies over the whole run. expected_ticks is what the calls asked for, so a pass that
   returned early cannot reach the counts. */
struct rah_totals {
    unsigned roms, ticks, states, repeat_ticks, expected_ticks, expected_repeat;
    unsigned controls_tripped;
    unsigned jam_controls_tripped;
    unsigned nmi_controls_tripped;
    unsigned nmi_ticks;
    unsigned entry_cutpoint_classes;
    unsigned entry_depth_cases;
    unsigned entry_script_cases;
    unsigned entry_controls_tripped;
    unsigned entry_inhibited_histories;
    unsigned entry_inhibited_script_cases;
    unsigned jam_cls[RA_MAX_DEPTH + 1u][4]; /* window classes per depth, JAM image only */
    uint32_t jam_frame;                     /* J, read from the oracle */
};

enum rah_entry_difference {
    RAH_ENTRY_DIFF_VIDEO = 1u << 0,
    RAH_ENTRY_DIFF_PCM = 1u << 1,
    RAH_ENTRY_DIFF_STATE = 1u << 2,
    RAH_ENTRY_DIFF_METADATA = 1u << 3,
    RAH_ENTRY_DIFF_MARKER = 1u << 4
};

/* Run one native frame and retain the complete host-facing result. */
static int rah_entry_native_frame(nesturbator *nes, uint16_t buttons, uint32_t *xrgb,
                                  int16_t *stereo, size_t *audio_frames, uint8_t *irq_marker,
                                  uint8_t *nmi_marker, uint8_t *state, size_t state_size)
{
    uint64_t frame_number = 0u;
    int status =
        ra_lib_frame_outputs(nes, buttons, NULL, NULL, &frame_number, xrgb, stereo, audio_frames);
    nesturbator_status save_status;

    CHECK_EQ_U64(status, RA_FRAME_OK);
    if (status != RA_FRAME_OK)
        return 0;
    CHECK(*audio_frames >= 798u && *audio_frames <= 799u);
    {
        int nonzero = 0;
        for (size_t i = 0u; i < *audio_frames * 2u; i++)
            nonzero |= stereo[i] != 0;
        CHECK(nonzero);
    }
    save_status = nesturbator_save_state(nes, state, state_size);
    CHECK_EQ_U64(save_status, NESTURBATOR_OK);
    if (save_status != NESTURBATOR_OK)
        return 0;
    CHECK_EQ_U64(nesturbator_peek_cpu_ram(nes, INTERRUPT_FIXTURE_IRQ_COUNT, irq_marker),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_peek_cpu_ram(nes, INTERRUPT_FIXTURE_NMI_COUNT, nmi_marker),
                 NESTURBATOR_OK);
    CHECK_EQ_U64(ra_state_cpu_ram_byte(state, INTERRUPT_FIXTURE_IRQ_COUNT), *irq_marker);
    CHECK_EQ_U64(ra_state_cpu_ram_byte(state, INTERRUPT_FIXTURE_NMI_COUNT), *nmi_marker);
    CHECK_EQ_U64(ra_state_frame_number(state), frame_number);
    return 1;
}

/* Compare a real retro_run callback bundle and retro_serialize result with the
   corresponding production native frame, including both guest RAM markers. */
static unsigned rah_entry_module_frame(uint16_t buttons, const uint32_t *expected_xrgb,
                                       const int16_t *expected_stereo, size_t expected_audio_frames,
                                       const uint8_t *expected_state, size_t state_size,
                                       uint8_t expected_irq_marker, uint8_t expected_nmi_marker,
                                       uint8_t *actual_state)
{
    int video_before = video_calls;
    int batch_before = batch_calls;
    unsigned differences = 0u;

    rah_set_buttons(buttons);
    batch_frames = 0u;
    p_run();
    if (video_calls != video_before + 1 || !video_data_nonnull || video_width != W ||
        video_height != H || video_pitch < W * 4u ||
        memcmp(frame, expected_xrgb, W * H * sizeof frame[0]) != 0)
        differences |= RAH_ENTRY_DIFF_VIDEO;
    if (batch_calls != batch_before + 1 || batch_frames != expected_audio_frames ||
        memcmp(batch_samples, expected_stereo,
               expected_audio_frames * 2u * sizeof batch_samples[0]) != 0)
        differences |= RAH_ENTRY_DIFF_PCM;
    if (!p_serialize(actual_state, state_size)) {
        differences |= RAH_ENTRY_DIFF_STATE;
        return differences;
    }
    if (memcmp(actual_state, expected_state, state_size) != 0)
        differences |= RAH_ENTRY_DIFF_STATE;
    if (ra_state_frame_number(actual_state) != ra_state_frame_number(expected_state) ||
        ra_state_ticks(actual_state) != ra_state_ticks(expected_state))
        differences |= RAH_ENTRY_DIFF_METADATA;
    if (ra_state_cpu_ram_byte(actual_state, INTERRUPT_FIXTURE_IRQ_COUNT) != expected_irq_marker ||
        ra_state_cpu_ram_byte(actual_state, INTERRUPT_FIXTURE_NMI_COUNT) != expected_nmi_marker)
        differences |= RAH_ENTRY_DIFF_MARKER;
    return differences;
}

static int rah_entry_replay(const uint8_t *image, size_t image_size, const uint8_t *cutpoint,
                            size_t state_size, const uint16_t *inputs, unsigned depth,
                            int first_nmi_marker)
{
    nesturbator *real = ra_instance(image, image_size);
    nesturbator *speculative = ra_instance(image, image_size);
    uint32_t *expected_xrgb = (uint32_t *)malloc(RA_PIXELS * sizeof *expected_xrgb);
    int16_t expected_stereo[2048];
    uint8_t *committed = (uint8_t *)malloc(state_size);
    uint8_t *expected_state = (uint8_t *)malloc(state_size);
    uint8_t *actual_state = (uint8_t *)malloc(state_size);
    int ok = 0;

    CHECK(real != NULL && speculative != NULL && expected_xrgb != NULL && committed != NULL &&
          expected_state != NULL && actual_state != NULL);
    if (real == NULL || speculative == NULL || expected_xrgb == NULL || committed == NULL ||
        expected_state == NULL || actual_state == NULL)
        goto done;
    CHECK_EQ_U64(nesturbator_state_size(real), state_size);
    CHECK_EQ_U64(nesturbator_load_state(real, cutpoint, state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(nesturbator_save_state(real, expected_state, state_size), NESTURBATOR_OK);
    CHECK(memcmp(expected_state, cutpoint, state_size) == 0);
    CHECK(ser_load(image, image_size));
    CHECK_EQ_U64(p_serialize_size(), state_size);
    CHECK(p_unserialize(cutpoint, state_size));
    CHECK(p_serialize(actual_state, state_size));
    CHECK(memcmp(actual_state, cutpoint, state_size) == 0);

    for (uint32_t t = 0u; t < RAH_ENTRY_TICKS; t++) {
        size_t audio_frames = 0u;
        uint8_t irq_marker = 0u, nmi_marker = 0u;
        unsigned differences;

        CHECK(rah_entry_native_frame(real, inputs[t], expected_xrgb, expected_stereo, &audio_frames,
                                     &irq_marker, &nmi_marker, committed, state_size));
        if (t == 0u && first_nmi_marker >= 0) {
            CHECK_EQ_U64(irq_marker, 1u);
            CHECK_EQ_U64(nmi_marker, (uint8_t)first_nmi_marker);
        }
        differences =
            rah_entry_module_frame(inputs[t], expected_xrgb, expected_stereo, audio_frames,
                                   committed, state_size, irq_marker, nmi_marker, actual_state);
        if (differences != 0u) {
            fprintf(stderr,
                    "libretro.runahead: entry real origin-state tick %u differs (mask=0x%02X)\n",
                    (unsigned)t, differences);
        }
        CHECK_EQ_U64(differences, 0u);

        CHECK_EQ_U64(nesturbator_load_state(speculative, committed, state_size), NESTURBATOR_OK);
        for (unsigned j = 0u; j < depth; j++) {
            audio_frames = 0u;
            CHECK(rah_entry_native_frame(speculative, inputs[t], expected_xrgb, expected_stereo,
                                         &audio_frames, &irq_marker, &nmi_marker, expected_state,
                                         state_size));
            differences = rah_entry_module_frame(inputs[t], expected_xrgb, expected_stereo,
                                                 audio_frames, expected_state, state_size,
                                                 irq_marker, nmi_marker, actual_state);
            if (differences != 0u) {
                fprintf(stderr,
                        "libretro.runahead: entry speculative depth %u frame %u differs "
                        "(mask=0x%02X)\n",
                        depth, j + 1u, differences);
            }
            CHECK_EQ_U64(differences, 0u);
        }
        CHECK(p_unserialize(committed, state_size));
        CHECK(p_serialize(actual_state, state_size));
        CHECK(memcmp(actual_state, committed, state_size) == 0);
    }
    ok = 1;
done:
    p_unload_game();
    nesturbator_destroy(speculative);
    nesturbator_destroy(real);
    free(expected_xrgb);
    free(committed);
    free(expected_state);
    free(actual_state);
    return ok;
}

static void rah_entry_matrix(struct rah_totals *tot)
{
    static const enum nesturbator_entry_origin origins[] = {
        NESTURBATOR_ENTRY_BRK, NESTURBATOR_ENTRY_IRQ, NESTURBATOR_ENTRY_NMI};
    static uint8_t image[RA_ENTRY_ROM_SIZE];
    size_t image_size = ra_entry_rom_build(image, sizeof image);
    size_t state_size = ser_direct_size(image, image_size);

    CHECK_EQ_U64(image_size, RA_ENTRY_ROM_SIZE);
    CHECK(state_size != 0u);
    if (image_size == 0u || state_size == 0u)
        return;
    for (size_t origin_index = 0u; origin_index < sizeof origins / sizeof origins[0];
         origin_index++) {
        enum nesturbator_entry_origin origin = origins[origin_index];
        uint8_t first = ra_entry_first_action(origin);
        for (uint8_t action = first; action <= 7u; action++) {
            uint8_t *cutpoint = (uint8_t *)malloc(state_size);
            CHECK(cutpoint != NULL);
            if (cutpoint == NULL)
                continue;
            CHECK(ra_entry_cutpoint_state(image, image_size, origin, action, cutpoint, state_size));
            for (unsigned script = 1u; script <= 2u; script++) {
                uint32_t seed = script == 1u ? RA_SEED_1 : RA_SEED_2;
                uint16_t *inputs = ra_script_make(script, seed, RAH_ENTRY_TICKS + RA_MAX_DEPTH);
                CHECK(inputs != NULL);
                if (inputs != NULL) {
                    for (unsigned depth = 1u; depth <= RA_MAX_DEPTH; depth++) {
                        CHECK(rah_entry_replay(image, image_size, cutpoint, state_size, inputs,
                                               depth, -1));
                        if (script == 1u)
                            tot->entry_depth_cases++;
                        tot->entry_script_cases++;
                    }
                }
                free(inputs);
            }
            tot->entry_cutpoint_classes++;
            free(cutpoint);
        }
    }
}

static int rah_entry_inhibited_state(const uint8_t *image, size_t image_size, uint8_t idle,
                                     uint8_t held, uint8_t *state, size_t state_size)
{
    nesturbator *public_instance = ra_instance(image, image_size);
    struct nesturbator *instance = (struct nesturbator *)public_instance;
    int ok = 0;

    if (instance == NULL || state == NULL)
        goto done;
    /* Reuse the compatible ROM, production stage driver and public visitor.
       C5 leaves an active C6 cut; C7 leaves the idle pre-handler handoff. */
    if (!ra_entry_cutpoint_state(image, image_size, NESTURBATOR_ENTRY_IRQ, idle != 0u ? 7u : 5u,
                                 state, state_size))
        goto done;
    CHECK_EQ_U64(nesturbator_load_state(public_instance, state, state_size), NESTURBATOR_OK);
    CHECK_EQ_U64(instance->cpu.nmi_prev, 0u);
    instance->ppu.status |= 0x80u;
    instance->ppu.control |= 0x80u;
    CHECK_EQ_U64(nesturbator__cpu_entry_action(instance), 1u);
    CHECK_EQ_U64(instance->cpu.nmi_pending, NESTURBATOR_NMI_INHIBITED);
    CHECK_EQ_U64(instance->cpu.nmi_prev, 1u);
    CHECK_EQ_U64(instance->cpu.entry_origin,
                 idle != 0u ? NESTURBATOR_ENTRY_NONE : NESTURBATOR_ENTRY_IRQ);
    CHECK_EQ_U64(instance->cpu.entry_next_action, idle != 0u ? 0u : 6u);
    if (held == 0u)
        instance->ppu.control &= 0x7fu;
    CHECK_EQ_U64(nesturbator__ppu_nmi_line(instance), held);
    CHECK_EQ_U64(instance->cpu.nmi_polled, 0u);
    CHECK_EQ_U64(instance->cpu.irq_accepted, 0u);
    CHECK_EQ_U64(nesturbator_state_size(public_instance), state_size);
    ok = nesturbator_save_state(public_instance, state, state_size) == NESTURBATOR_OK;
    CHECK(ok);
done:
    nesturbator_destroy(public_instance);
    return ok;
}

static void rah_entry_inhibited_matrix(struct rah_totals *tot)
{
    static uint8_t image[RA_ENTRY_ROM_SIZE];
    size_t image_size = ra_entry_rom_build(image, sizeof image);
    size_t state_size = ser_direct_size(image, image_size);
    uint8_t *cutpoint = (uint8_t *)malloc(state_size);

    CHECK(image_size == RA_ENTRY_ROM_SIZE && state_size != 0u && cutpoint != NULL);
    if (image_size == 0u || state_size == 0u || cutpoint == NULL)
        goto done;
    for (uint8_t idle = 0u; idle < 2u; idle++) {
        for (uint8_t held = 0u; held < 2u; held++) {
            CHECK(rah_entry_inhibited_state(image, image_size, idle, held, cutpoint, state_size));
            for (unsigned script = 1u; script <= 2u; script++) {
                uint16_t *inputs = ra_script_make(script, script == 1u ? RA_SEED_1 : RA_SEED_2,
                                                  RAH_ENTRY_TICKS + RA_MAX_DEPTH);
                CHECK(inputs != NULL);
                if (inputs == NULL)
                    continue;
                for (unsigned depth = 1u; depth <= RA_MAX_DEPTH; depth++) {
                    /* rah_entry_replay calls the actual retro_unserialize,
                       echoes every byte (including candidate2) and compares
                       all committed/speculative output, timing and markers. */
                    CHECK(rah_entry_replay(image, image_size, cutpoint, state_size, inputs, depth,
                                           held));
                    tot->entry_inhibited_script_cases++;
                }
                free(inputs);
            }
            tot->entry_inhibited_histories++;
            printf("libretro.runahead: inhibited candidate2 location=%s input=%s "
                   "first-IRQ=1 first-NMI=%u scripts=2 depths=1..3\n",
                   idle != 0u ? "idle-after-C7" : "active-C6", held != 0u ? "held" : "released",
                   held);
        }
    }
done:
    free(cutpoint);
}

static int rah_entry_irq_hijack_nmi_state(const uint8_t *image, size_t image_size, uint8_t *state,
                                          size_t state_size)
{
    nesturbator *public_instance = ra_instance(image, image_size);
    struct nesturbator *instance = (struct nesturbator *)public_instance;
    nesturbator_status status = NESTURBATOR_ERR_ARGUMENT;
    int ok = 0;

    if (instance == NULL || state == NULL)
        goto done;
    interrupt_fixture_entry_warm(instance, 600u);
    instance->cpu.p = 0x20u;
    CHECK(interrupt_fixture_entry_construct(instance, NESTURBATOR_ENTRY_IRQ));
    CHECK(interrupt_fixture_entry_reach(instance, 4u));
    /* This accepted edge is consumed at vector selection, yielding a legal
       IRQ-origin/NMI-vector continuation with a distinguishable stack stage. */
    instance->cpu.nmi_pending = 1u;
    CHECK(interrupt_fixture_entry_reach(instance, 6u));
    CHECK_EQ_U64(instance->cpu.entry_origin, NESTURBATOR_ENTRY_IRQ);
    CHECK_EQ_U64(instance->cpu.entry_next_action, 6u);
    CHECK_EQ_U64(instance->cpu.entry_vector, NESTURBATOR_ENTRY_VECTOR_NMI);
    CHECK_EQ_U64(instance->cpu.nmi_pending, 0u);
    status = nesturbator_save_state(public_instance, state, state_size);
    CHECK_EQ_U64(status, NESTURBATOR_OK);
    ok = status == NESTURBATOR_OK;
done:
    nesturbator_destroy(public_instance);
    return ok;
}

static int rah_entry_omitted_history_state(const uint8_t *image, size_t image_size,
                                           const uint8_t *source_state, size_t state_size,
                                           uint8_t *state)
{
    nesturbator *public_instance = ra_instance(image, image_size);
    struct nesturbator *instance = (struct nesturbator *)public_instance;
    nesturbator_status load_status = NESTURBATOR_ERR_ARGUMENT;
    nesturbator_status save_status = NESTURBATOR_ERR_ARGUMENT;
    int ok = 0;

    if (instance == NULL || source_state == NULL || state == NULL)
        goto done;
    load_status = nesturbator_load_state(public_instance, source_state, state_size);
    CHECK_EQ_U64(load_status, NESTURBATOR_OK);
    if (load_status != NESTURBATOR_OK)
        goto done;
    CHECK_EQ_U64(instance->cpu.entry_origin, NESTURBATOR_ENTRY_IRQ);
    CHECK_EQ_U64(instance->cpu.entry_next_action, 6u);
    instance->cpu.entry_origin = NESTURBATOR_ENTRY_NONE;
    instance->cpu.entry_next_action = 0u;
    instance->cpu.entry_vector = NESTURBATOR_ENTRY_VECTOR_NONE;
    instance->cpu.entry_vector_low = 0u;
    save_status = nesturbator_save_state(public_instance, state, state_size);
    CHECK_EQ_U64(save_status, NESTURBATOR_OK);
    ok = save_status == NESTURBATOR_OK;
done:
    nesturbator_destroy(public_instance);
    return ok;
}

/* A control passes setup only after the native state is valid for the fixture,
   the real module accepts and echoes compatible wrong bytes (except the
   intentionally skipped call), and the mismatch reaches a named host output. */
static int rah_entry_control(const uint8_t *image, size_t image_size,
                             const uint8_t *expected_cutpoint, const uint8_t *load_state,
                             size_t state_size, const char *name, unsigned required_difference,
                             int skip_load)
{
    nesturbator *reference = ra_instance(image, image_size);
    uint32_t *expected_xrgb = (uint32_t *)malloc(RA_PIXELS * sizeof *expected_xrgb);
    int16_t expected_stereo[2048];
    size_t audio_frames = 0u;
    uint8_t irq_marker = 0u, nmi_marker = 0u;
    uint8_t *expected_state = (uint8_t *)malloc(state_size);
    uint8_t *actual_state = (uint8_t *)malloc(state_size);
    uint16_t buttons = ra_script_buttons(1u, RA_SEED_1, 0u);
    int setup_ok = 0;
    unsigned differences;

    CHECK(reference != NULL && expected_xrgb != NULL && expected_state != NULL &&
          actual_state != NULL);
    if (reference == NULL || expected_xrgb == NULL || expected_state == NULL ||
        actual_state == NULL)
        goto done;
    CHECK_EQ_U64(nesturbator_state_size(reference), state_size);
    CHECK_EQ_U64(nesturbator_load_state(reference, expected_cutpoint, state_size), NESTURBATOR_OK);
    CHECK(rah_entry_native_frame(reference, buttons, expected_xrgb, expected_stereo, &audio_frames,
                                 &irq_marker, &nmi_marker, expected_state, state_size));
    CHECK(ser_load(image, image_size));
    CHECK_EQ_U64(p_serialize_size(), state_size);
    if (skip_load) {
        CHECK(p_serialize(actual_state, state_size));
        CHECK(memcmp(actual_state, expected_cutpoint, state_size) != 0);
        setup_ok = 1;
    } else if (load_state != NULL && p_unserialize(load_state, state_size)) {
        CHECK(p_serialize(actual_state, state_size));
        CHECK(memcmp(actual_state, load_state, state_size) == 0);
        setup_ok = 1;
    }
    CHECK(setup_ok);
    if (!setup_ok)
        goto done;

    differences =
        rah_entry_module_frame(buttons, expected_xrgb, expected_stereo, audio_frames,
                               expected_state, state_size, irq_marker, nmi_marker, actual_state);
    if ((differences & required_difference) != required_difference) {
        fprintf(stderr,
                "libretro.runahead: entry control %s missed intended difference "
                "(required=0x%02X actual=0x%02X)\n",
                name, required_difference, differences);
    } else {
        printf("libretro.runahead: entry control %s reached adapter verdict mask=0x%02X\n", name,
               differences);
    }
    CHECK((differences & required_difference) == required_difference);
    p_unload_game();
    free(expected_xrgb);
    free(expected_state);
    free(actual_state);
    nesturbator_destroy(reference);
    return (differences & required_difference) == required_difference;
done:
    p_unload_game();
    free(expected_xrgb);
    free(expected_state);
    free(actual_state);
    nesturbator_destroy(reference);
    return 0;
}

static void rah_entry_controls(struct rah_totals *tot)
{
    static uint8_t image[RA_ENTRY_ROM_SIZE];
    size_t image_size = ra_entry_rom_build(image, sizeof image);
    size_t state_size = ser_direct_size(image, image_size);
    uint8_t *irq_target = (uint8_t *)malloc(state_size);
    uint8_t *nmi_target = (uint8_t *)malloc(state_size);
    uint8_t *stale = (uint8_t *)malloc(state_size);
    uint8_t *omitted = (uint8_t *)malloc(state_size);
    uint8_t *wrong_origin = (uint8_t *)malloc(state_size);

    CHECK(irq_target != NULL && nmi_target != NULL && stale != NULL && omitted != NULL &&
          wrong_origin != NULL);
    if (irq_target == NULL || nmi_target == NULL || stale == NULL || omitted == NULL ||
        wrong_origin == NULL)
        goto done;
    CHECK(ra_entry_cutpoint_state(image, image_size, NESTURBATOR_ENTRY_IRQ, 6u, irq_target,
                                  state_size));
    /* Same compatible origin/stage with a prior native synthesis and tick history. */
    CHECK(ra_entry_cutpoint_state_warm(image, image_size, NESTURBATOR_ENTRY_IRQ, 6u, 601u, stale,
                                       state_size));
    CHECK(rah_entry_omitted_history_state(image, image_size, irq_target, state_size, omitted));
    CHECK(ra_entry_cutpoint_state(image, image_size, NESTURBATOR_ENTRY_NMI, 5u, nmi_target,
                                  state_size));
    CHECK(rah_entry_irq_hijack_nmi_state(image, image_size, wrong_origin, state_size));

    /* Equal selected NMI vector, but the wrong source has IRQ origin, a later
       next action, a completed P push, and consumed the hijacking NMI edge. */
    {
        nesturbator *nmi_instance = ra_instance(image, image_size);
        nesturbator *irq_hijack = ra_instance(image, image_size);
        struct nesturbator *nmi_internal = (struct nesturbator *)nmi_instance;
        struct nesturbator *hijack_internal = (struct nesturbator *)irq_hijack;
        CHECK(nmi_instance != NULL && irq_hijack != NULL);
        if (nmi_instance != NULL && irq_hijack != NULL) {
            CHECK_EQ_U64(nesturbator_load_state(nmi_instance, nmi_target, state_size),
                         NESTURBATOR_OK);
            CHECK_EQ_U64(nesturbator_load_state(irq_hijack, wrong_origin, state_size),
                         NESTURBATOR_OK);
            CHECK_EQ_U64(nmi_internal->cpu.entry_vector, hijack_internal->cpu.entry_vector);
            CHECK(nmi_internal->cpu.entry_origin != hijack_internal->cpu.entry_origin);
            CHECK(nmi_internal->cpu.entry_next_action != hijack_internal->cpu.entry_next_action);
            CHECK(nmi_internal->cpu.s != hijack_internal->cpu.s);
            CHECK_EQ_U64(hijack_internal->cpu.nmi_pending, 0u);
        }
        nesturbator_destroy(irq_hijack);
        nesturbator_destroy(nmi_instance);
    }

    if (rah_entry_control(image, image_size, irq_target, stale, state_size, "stale",
                          RAH_ENTRY_DIFF_STATE, 0))
        tot->entry_controls_tripped++;
    if (rah_entry_control(image, image_size, irq_target, NULL, state_size, "skipped-unserialize",
                          RAH_ENTRY_DIFF_STATE | RAH_ENTRY_DIFF_MARKER, 1))
        tot->entry_controls_tripped++;
    if (rah_entry_control(image, image_size, irq_target, omitted, state_size, "omitted-history",
                          RAH_ENTRY_DIFF_STATE | RAH_ENTRY_DIFF_MARKER, 0))
        tot->entry_controls_tripped++;
    if (rah_entry_control(image, image_size, nmi_target, wrong_origin, state_size, "wrong-origin",
                          RAH_ENTRY_DIFF_STATE, 0))
        tot->entry_controls_tripped++;
done:
    free(irq_target);
    free(nmi_target);
    free(stale);
    free(omitted);
    free(wrong_origin);
}

static void rah_add(struct rah_totals *tot, const struct rah_result *res, int repeat)
{
    if (repeat) {
        tot->repeat_ticks += res->ticks;
    } else {
        tot->ticks += res->ticks;
    }
    tot->states += res->states;
}

/* D-17: exactly T-J real ticks are silent, and the load-has-work check is skipped exactly T-J
   times (at depths above 0). */
static void rah_check_jam_counts(const struct rah_result *res, uint32_t J, uint32_t T, unsigned N)
{
    CHECK_EQ_U64(res->silent_real, T - J);
    if (N > 0u) {
        CHECK_EQ_U64(res->load_skips, T - J);
    }
}

/* One script over one ROM, at the depths in depth_mask (bit N is depth N; depth 0 is the
   uninterrupted run itself and must match trivially). Each depth runs the module in real-input
   mode against the oracle; with repeat set, depths above 0 also run in repeat mode against the
   library's two-instance model. */
static void rah_matrix(const struct ser_rom *rom, uint32_t T, unsigned script, unsigned depth_mask,
                       int repeat, int jam, struct rah_totals *tot)
{
    uint16_t *in = ra_script_make(script, script == 1u ? RA_SEED_1 : RA_SEED_2, T + RA_MAX_DEPTH);
    uint64_t *visible = (uint64_t *)malloc((size_t)T * sizeof *visible);
    struct ra_oracle oracle;

    CHECK(in != NULL && visible != NULL);
    if (in == NULL || visible == NULL ||
        !ra_run_uninterrupted_ex(rom->data, rom->size, in, T + RA_MAX_DEPTH, &oracle, jam)) {
        CHECK(0);
        free(in);
        free(visible);
        return;
    }
    if (rom->nmi_sensitive) {
        CHECK(oracle.frames >= T + RA_MAX_DEPTH);
        CHECK(oracle.video[0] != oracle.video[1]);
        for (uint32_t i = 0u; i < oracle.frames; i++) {
            uint8_t expected = (uint8_t)(i + 1u);
            const uint8_t *state = oracle.state + (size_t)i * oracle.state_size;
            CHECK_EQ_U64(oracle.guest_marker[i], expected);
            CHECK(
                ra_state_has_nmi_marker(rom->data, rom->size, state, oracle.state_size, expected));
            CHECK(ra_audio_hash_is_nonzero_pcm(oracle.audio[i]));
        }
        for (uint32_t t = 0u; t < T; t++) {
            for (uint32_t j = 1u; j <= RA_MAX_DEPTH; j++)
                CHECK(in[t] != in[t + j]);
        }
    }
    if (jam) {
        /* D-17: J is whatever the oracle's first STOP_JAM is, within bounds that keep every
           window class inside the run. */
        tot->jam_frame = oracle.jam_frame;
        CHECK(oracle.jam_frame != RA_NO_JAM);
        CHECK(oracle.jam_frame >= RA_MAX_DEPTH + 2u && oracle.jam_frame <= T - RA_MAX_DEPTH - 2u);
        if (oracle.jam_frame == RA_NO_JAM || oracle.jam_frame < RA_MAX_DEPTH + 2u ||
            oracle.jam_frame > T - RA_MAX_DEPTH - 2u) {
            ra_oracle_free(&oracle);
            free(in);
            free(visible);
            return;
        }
    }
    for (unsigned N = 0u; N <= RA_MAX_DEPTH; N++) {
        struct rah_result res;
        struct ra_oracle model;

        if ((depth_mask & (1u << N)) == 0u) {
            continue;
        }
        memset(&res, 0, sizeof res);
        res.report = 1;
        rah_run(rom, N, in, T, &oracle, NULL, RAH_NORMAL, &res);
        if (res.mismatches != 0u) {
            fprintf(stderr, "libretro.runahead: %s script %u depth %u: %u mismatches\n", rom->path,
                    script, N, res.mismatches);
        }
        CHECK_EQ_U64(res.mismatches, 0u);
        if (jam) {
            rah_check_jam_counts(&res, oracle.jam_frame, T, N);
        }
        if (N == 0u) {
            continue;
        }
        if (jam) {
            for (unsigned c = 0u; c < 4u; c++) {
                tot->jam_cls[N][c] += res.cls[c];
            }
        }
        rah_add(tot, &res, 0);
        tot->expected_ticks += T;
        if (!repeat) {
            continue;
        }
        memset(&res, 0, sizeof res);
        res.report = 1;
        if (ra_run_two_instance_ex(rom->data, rom->size, in, T, N, &model, visible, jam)) {
            rah_run(rom, N, in, T, &oracle, visible, RAH_NORMAL, &res);
            ra_oracle_free(&model);
        } else {
            CHECK(0);
        }
        if (res.mismatches != 0u) {
            fprintf(stderr, "libretro.runahead: %s script %u depth %u repeat: %u mismatches\n",
                    rom->path, script, N, res.mismatches);
        }
        CHECK_EQ_U64(res.mismatches, 0u);
        if (jam) {
            rah_check_jam_counts(&res, oracle.jam_frame, T, N);
            for (unsigned c = 0u; c < 4u; c++) {
                tot->jam_cls[N][c] += res.cls[c];
            }
        }
        rah_add(tot, &res, 1);
        tot->expected_repeat += T;
    }
    ra_oracle_free(&oracle);
    free(visible);
    free(in);
}

/* D-16: four broken hosts run through the same comparator and each must differ from the
   uninterrupted run. A control that matches would mean the comparator proves nothing. */
static unsigned rah_controls(const struct ser_rom *rom, uint32_t T, int jam)
{
    static const struct {
        enum rah_control ctl;
        const char *name;
    } controls[] = {{RAH_SKIP_LOAD, "skip-load"},
                    {RAH_STALE_LOAD, "stale-load"},
                    {RAH_LATE_INPUT, "late-input"},
                    {RAH_AUDIO_LEAK, "audio-leak"}};
    unsigned tripped = 0u;
    uint16_t *in = ra_script_make(1u, RA_SEED_1, T + RA_MAX_DEPTH);
    struct ra_oracle oracle;

    CHECK(in != NULL);
    if (in == NULL ||
        !ra_run_uninterrupted_ex(rom->data, rom->size, in, T + RA_MAX_DEPTH, &oracle, jam)) {
        CHECK(0);
        free(in);
        return 0u;
    }
    if (jam) {
        /* D-17 black-oracle control: an oracle that expects black from the JAM on. The host
           shows the frozen picture, so the comparison must differ. */
        static const uint32_t black[W * H] = {0};
        struct rah_result res;
        const uint64_t black_hash = ra_hash_words(black, W * H);

        CHECK(oracle.jam_frame != RA_NO_JAM &&
              black_hash != oracle.rec[oracle.jam_frame - 1u].hash);
        for (uint32_t i = oracle.jam_frame; i < oracle.frames && oracle.jam_frame != RA_NO_JAM;
             i++) {
            oracle.video[i] = black_hash;
        }
        memset(&res, 0, sizeof res);
        rah_run(rom, 2u, in, T, &oracle, NULL, RAH_NORMAL, &res);
        if (res.mismatches == 0u) {
            fprintf(stderr,
                    "libretro.runahead: control black-oracle matched the uninterrupted run\n");
            CHECK(res.mismatches != 0u);
        } else {
            tripped++;
            printf("libretro.runahead: control black-oracle tripped (%u mismatches)\n",
                   res.mismatches);
        }
        /* Restore the true oracle for the four controls below. */
        ra_oracle_free(&oracle);
        if (!ra_run_uninterrupted_ex(rom->data, rom->size, in, T + RA_MAX_DEPTH, &oracle, jam)) {
            CHECK(0);
            free(in);
            return tripped;
        }
    }
    for (unsigned i = 0u; i < sizeof controls / sizeof controls[0]; i++) {
        struct rah_result res;
        memset(&res, 0, sizeof res);
        rah_run(rom, 2u, in, T, &oracle, NULL, controls[i].ctl, &res);
        if (res.mismatches == 0u) {
            fprintf(stderr, "libretro.runahead: control %s matched the uninterrupted run\n",
                    controls[i].name);
            CHECK(res.mismatches != 0u);
        } else {
            tripped++;
            printf("libretro.runahead: control %s tripped (%u mismatches)\n", controls[i].name,
                   res.mismatches);
        }
    }
    ra_oracle_free(&oracle);
    free(in);
    return tripped;
}

/* NMI input-ignoring fixture controls must be caught by the guest marker itself. */
static unsigned rah_nmi_controls(const struct ser_rom *rom, uint32_t T)
{
    static const struct {
        enum rah_control ctl;
        const char *name;
    } controls[] = {{RAH_SKIP_LOAD, "omitted-load"}, {RAH_STALE_LOAD, "stale-load"}};
    unsigned tripped = 0u;
    uint16_t *in = ra_script_make(1u, RA_SEED_1, T + RA_MAX_DEPTH);
    struct ra_oracle oracle;

    CHECK(in != NULL);
    if (in == NULL ||
        !ra_run_uninterrupted_ex(rom->data, rom->size, in, T + RA_MAX_DEPTH, &oracle, 0)) {
        CHECK(0);
        free(in);
        return 0u;
    }
    for (unsigned i = 0u; i < sizeof controls / sizeof controls[0]; i++) {
        struct rah_result res;
        memset(&res, 0, sizeof res);
        rah_run(rom, 2u, in, T, &oracle, NULL, controls[i].ctl, &res);
        if (res.mismatches == 0u || res.marker_mismatches == 0u) {
            fprintf(stderr, "libretro.runahead: NMI control %s did not trip its guest marker\n",
                    controls[i].name);
            CHECK(res.mismatches != 0u && res.marker_mismatches != 0u);
        } else {
            tripped++;
            printf("libretro.runahead: NMI control %s tripped guest marker (%u mismatches)\n",
                   controls[i].name, res.marker_mismatches);
        }
    }
    ra_oracle_free(&oracle);
    free(in);
    return tripped;
}

/* D-17: the synthetic JAM image. NROM, input ignored, rendering off, pulse 1 playing. Each NMI
   counts up and writes counter + $10 to $3F00, so every frame before the JAM has its own
   backdrop; the thirteenth NMI executes the JAM opcode $02. The VRAM address is put back to
   $3F00 after the write so the displayed backdrop is that entry. Returns the image size. */
static size_t rah_jam_image(uint8_t *out, size_t cap)
{
    static const uint8_t reset_code[] = {
        0x78u,                                                     /* SEI */
        0xa9u, 0x00u, 0x85u, 0x00u,                                /* LDA #0, STA $00 */
        0xa9u, 0x01u, 0x8du, 0x15u, 0x40u,                         /* $4015: pulse 1 on */
        0xa9u, 0xbfu, 0x8du, 0x00u, 0x40u,                         /* $4000: duty 2, volume F */
        0xa9u, 0xfdu, 0x8du, 0x02u, 0x40u,                         /* $4002: timer low */
        0xa9u, 0x08u, 0x8du, 0x03u, 0x40u,                         /* $4003: timer high */
        0xa9u, 0x80u, 0x8du, 0x00u, 0x20u,                         /* $2000: NMI on */
        0x4cu, 0x1eu, 0x80u};                                      /* JMP self */
    static const uint8_t nmi_code[] = {0xe6u, 0x00u,               /* INC $00 */
                                       0xa5u, 0x00u,               /* LDA $00 */
                                       0xc9u, 0x0du,               /* CMP #13 */
                                       0xd0u, 0x01u,               /* BNE +1 */
                                       0x02u,                      /* JAM */
                                       0x18u, 0x69u, 0x10u, 0xaau, /* CLC, ADC #$10, TAX */
                                       0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u, 0xa9u, 0x00u,
                                       0x8du, 0x06u, 0x20u, 0x8eu, 0x07u, 0x20u, /* STX $2007 */
                                       0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u, 0xa9u, 0x00u,
                                       0x8du, 0x06u, 0x20u, 0x40u}; /* RTI */
    static const struct ines_segment segments[] = {{0x30u, nmi_code, sizeof nmi_code}};
    struct ines_spec spec;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.prg_code = reset_code;
    spec.prg_code_len = sizeof reset_code;
    spec.segments = segments;
    spec.segment_count = 1u;
    spec.nmi_vector = 0x8030u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    return ines_build(out, cap, &spec);
}

/* libretro.host --runahead <module> [--short] <rom>... */
static int runahead_mode(int argc, char **argv)
{
    struct rah_totals tot;
    uint32_t T = 180u;
    int first = 3, a;
    unsigned depth, covered_depths = 0u, control_roms = 0u, nmi_images = 0u;
    struct ser_rom *roms;
    unsigned count = 0u, stress_images = 0u, jam_images = 0u;
    int stress = 0;
    uint16_t *s1, *s2;

    if (argc > first && strcmp(argv[first], "--short") == 0) {
        T = 30u;
        first++;
    }
    if (argc > first && strcmp(argv[first], "--stress") == 0) {
        stress = 1;
        first++;
    }
    if (argc <= first) {
        fprintf(stderr, "usage: libretro.host --runahead <module> [--short] [--stress] <rom>...\n");
        return 2;
    }
    if (!module_open(argv[2])) {
        fprintf(stderr, "cannot load %s\n", argv[2]);
        return 1;
    }
    resolve_all();
    CHECK_EQ_U64(missing, 0);
    if (missing != 0) {
        module_close();
        CHECK_DONE();
    }
    p_set_environment(env);
    p_init();
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);

    /* D-13: the two scripts together put a change at every alignment of every depth. */
    s1 = ra_script_make(1u, RA_SEED_1, T + RA_MAX_DEPTH);
    s2 = ra_script_make(2u, RA_SEED_2, T + RA_MAX_DEPTH);
    CHECK(s1 != NULL && s2 != NULL);
    for (depth = 1u; depth <= RA_MAX_DEPTH && s1 != NULL && s2 != NULL; depth++) {
        int covered = ra_alignment_covered(s1, s2, T, depth);
        CHECK(covered);
        covered_depths += covered ? 1u : 0u;
    }
    free(s1);
    free(s2);

    memset(&tot, 0, sizeof tot);
    roms = (struct ser_rom *)calloc((size_t)(argc - first), sizeof roms[0]);
    CHECK(roms != NULL);
    for (a = first; a < argc && roms != NULL; a++) {
        struct ser_rom *r = &roms[count];
        r->path = argv[a];
        CHECK(read_file(r->path, &r->data, &r->size));
        if (r->data == NULL) {
            continue;
        }
        count++;
        if (fixture_role_for_path(r->path) == FIXTURE_ROLE_NESTEROIDS) {
            /* The full matrix: both scripts, depths 0 to 3, repeat mode on script 1, and the
               four controls. */
            rah_matrix(r, T, 1u, 0xfu, 1, 0, &tot);
            rah_matrix(r, T, 2u, 0xeu, 0, 0, &tot);
            tot.controls_tripped += rah_controls(r, T, 0);
            control_roms++;
        } else {
            /* One script per board (alternating) at the claimed bounds, depths 1 and 3. */
            rah_matrix(r, T, 1u + (count & 1u), 0xau, 0, 0, &tot);
        }
        tot.roms++;
    }
    /* D-17: the in-memory JAM image, all depths in both modes, plus its controls. It is not a
       file ROM, so RAH_MIN_ROMS does not count it. */
    {
        static uint8_t jam_image[16u + INES_PRG_BANK + INES_CHR_BANK];
        struct ser_rom jr;

        memset(&jr, 0, sizeof jr);
        jr.path = "jam-image";
        jr.data = jam_image;
        jr.size = rah_jam_image(jam_image, sizeof jam_image);
        CHECK(jr.size != 0u);
        if (jr.size != 0u) {
            rah_matrix(&jr, T, 1u, 0xfu, 1, 1, &tot);
            tot.jam_controls_tripped += rah_controls(&jr, T, 1);
            jam_images++;
        }
    }
    /* Public frame-boundary NMI fixture: one expected guest event per frame, with all run-ahead
       depths, repeat-input mode and a rewind load after every displayed boundary. */
    {
        static uint8_t nmi_image[NMI_FIXTURE_HOST_IMAGE_SIZE];
        struct ser_rom nr;

        memset(&nr, 0, sizeof nr);
        nr.path = "nmi-frame-boundary";
        nr.data = nmi_image;
        nr.size = nmi_fixture_host_image(nmi_image, sizeof nmi_image);
        nr.nmi_sensitive = 1;
        CHECK(nr.size == sizeof nmi_image);
        if (nr.size != 0u) {
            rah_matrix(&nr, RAH_NMI_TICKS, 1u, 0xfu, 1, 0, &tot);
            tot.nmi_controls_tripped = rah_nmi_controls(&nr, RAH_NMI_TICKS);
            tot.nmi_ticks = 2u * RA_MAX_DEPTH * RAH_NMI_TICKS;
            nmi_images++;
        }
    }
    /* D-18: exact BRK/IRQ/NMI next-action cuts are native states loaded into
       the real module before every committed and speculative continuation. */
    rah_entry_matrix(&tot);
    rah_entry_inhibited_matrix(&tot);
    rah_entry_controls(&tot);
    /* The Phase 12 stress images keep DMA and interrupts in flight across frame boundaries. */
    for (unsigned m = 0u; stress && m < 2u; m++) {
        static const uint16_t mappers[2] = {0u, 4u};
        static const char *const names[2] = {"stress-nrom", "stress-mmc3"};
        static uint8_t image[16u + 2u * INES_PRG_BANK + INES_CHR_BANK];
        struct ser_rom sr;

        memset(&sr, 0, sizeof sr);
        sr.path = names[m];
        sr.size = st_stress_image(image, sizeof image, mappers[m]);
        CHECK(sr.size != 0u);
        sr.data = (unsigned char *)malloc(sr.size != 0u ? sr.size : 1u);
        if (sr.data != NULL && sr.size != 0u) {
            memcpy(sr.data, image, sr.size);
            rah_matrix(&sr, T, 1u + m, 0xau, 0, 0, &tot);
            stress_images++;
        }
        free(sr.data);
    }
    /* D-20: counts that rule out a pass that did nothing. */
    CHECK(count >= RAH_MIN_ROMS);
    CHECK_EQ_U64(stress_images, stress ? 2u : 0u);
    CHECK_EQ_U64(control_roms, 1u);
    CHECK_EQ_U64(tot.controls_tripped, 4u);
    CHECK_EQ_U64(nmi_images, 1u);
    CHECK_EQ_U64(tot.nmi_controls_tripped, 2u);
    CHECK_EQ_U64(tot.entry_cutpoint_classes, RAH_ENTRY_CUTPOINT_CLASSES);
    CHECK_EQ_U64(tot.entry_depth_cases, RAH_ENTRY_DEPTH_CASES);
    CHECK_EQ_U64(tot.entry_script_cases, RAH_ENTRY_SCRIPT_CASES);
    CHECK_EQ_U64(tot.entry_controls_tripped, RAH_ENTRY_CONTROLS);
    CHECK_EQ_U64(tot.entry_inhibited_histories, RAH_ENTRY_INHIBITED_HISTORIES);
    CHECK_EQ_U64(tot.entry_inhibited_script_cases, RAH_ENTRY_INHIBITED_SCRIPT_CASES);
    CHECK_EQ_U64(jam_images, 1u);
    CHECK_EQ_U64(tot.jam_controls_tripped, 5u); /* four controls and the black oracle */
    for (depth = 1u; depth <= RA_MAX_DEPTH; depth++) {
        for (unsigned c = 0u; c < 4u; c++) {
            CHECK(tot.jam_cls[depth][c] != 0u);
        }
    }
    CHECK_EQ_U64(covered_depths, RA_MAX_DEPTH);
    CHECK_EQ_U64(tot.ticks, tot.expected_ticks);
    CHECK_EQ_U64(tot.repeat_ticks, tot.expected_repeat);
    CHECK(tot.ticks >= (RA_MAX_DEPTH * 2u + 2u * (count - 1u + stress_images)) * T);
    CHECK(tot.repeat_ticks >= RA_MAX_DEPTH * T);
    CHECK(tot.states >= tot.ticks + tot.repeat_ticks);
    printf("libretro.runahead: order=\"%s\" roms=%u stress=%u ticks=%u repeat_ticks=%u states=%u "
           "controls_tripped=%u nmi_images=%u nmi_verified_ticks=%u nmi_controls_tripped=%u "
           "entry_cutpoints=%u entry_depth_cases=%u entry_script_cases=%u "
           "entry_inhibited_histories=%u entry_inhibited_script_cases=%u "
           "jam_images=%u jam_frame=%u jam_controls_tripped=%u\n",
           RA_SPECULATIVE_ORDER, count, stress_images, tot.ticks, tot.repeat_ticks, tot.states,
           tot.controls_tripped, nmi_images, tot.nmi_ticks, tot.nmi_controls_tripped,
           tot.entry_cutpoint_classes, tot.entry_depth_cases, tot.entry_script_cases,
           tot.entry_inhibited_histories, tot.entry_inhibited_script_cases, jam_images,
           (unsigned)tot.jam_frame, tot.jam_controls_tripped);
    for (depth = 1u; depth <= RA_MAX_DEPTH; depth++) {
        printf("libretro.runahead: jam depth %u windows: no_jam=%u in_speculative=%u boundary=%u "
               "jammed_loaded=%u\n",
               depth, tot.jam_cls[depth][0], tot.jam_cls[depth][1], tot.jam_cls[depth][2],
               tot.jam_cls[depth][3]);
    }
    for (a = 0; a < (int)count; a++) {
        free(roms[a].data);
    }
    free(roms);
    p_deinit();
    module_close();
    CHECK_DONE();
}

/* Test-only host mode: record the exact argv the CMake fixture wrapper delivers. */
static int fixture_argv_capture(int argc, char **argv, const char *path)
{
    FILE *output = fopen(path, "wb");
    int index;
    if (output == NULL) {
        fprintf(stderr, "cannot create fixture argv capture\n");
        return 1;
    }
    if (fprintf(output, "%d\n", argc - 1) < 0) {
        fclose(output);
        return 1;
    }
    for (index = 1; index < argc; index++) {
        size_t length = strlen(argv[index]);
        if (fprintf(output, "%lu:", (unsigned long)length) < 0 ||
            fwrite(argv[index], 1, length, output) != length || fputc('\n', output) == EOF) {
            fclose(output);
            return 1;
        }
    }
    if (fclose(output) != 0) {
        fprintf(stderr, "cannot finish fixture argv capture\n");
        return 1;
    }
    return 0;
}

struct runner_presentation_hashes {
    uint64_t ticks;
    char frame[65];
    char transitions[65];
    char pcm[65];
};

static bool runner_record_ending_is_exact(const char *line, int consumed)
{
    size_t length;
    size_t prefix;
    if (line == NULL || consumed <= 0)
        return false;
    length = strlen(line);
    prefix = (size_t)consumed;
    if (prefix >= length)
        return false;
    if (length == prefix + 1u && line[prefix] == '\n')
        return true;
    return length == prefix + 2u && line[prefix] == '\r' && line[prefix + 1u] == '\n';
}

static void hash_native_presentation_frame(const uint16_t *pixels, char hex[65])
{
    nesturbator_run_sha256 hash;
    uint8_t row[W * 2u];
    uint8_t digest[32];
    nesturbator_run_sha256_init(&hash);
    for (uint32_t y = 0u; y < H; ++y) {
        for (uint32_t x = 0u; x < W; ++x) {
            const uint16_t pixel = pixels[y * W + x];
            row[2u * x] = (uint8_t)pixel;
            row[2u * x + 1u] = (uint8_t)(pixel >> 8u);
        }
        nesturbator_run_sha256_update(&hash, row, sizeof row);
    }
    nesturbator_run_sha256_final(&hash, digest);
    nesturbator_run_sha256_hex(digest, hex);
}

static bool read_runner_presentation_hashes(const char *path, unsigned expected_frame,
                                            struct runner_presentation_hashes *hashes)
{
    FILE *file = fopen(path, "rb");
    char line[512];
    unsigned frame_records = 0u;
    unsigned transition_records = 0u;
    unsigned pcm_records = 0u;
    bool valid = file != NULL && hashes != NULL;

    if (!valid) {
        if (file != NULL)
            fclose(file);
        return false;
    }
    memset(hashes, 0, sizeof *hashes);
    while (fgets(line, sizeof line, file) != NULL) {
        unsigned frame_number;
        unsigned long long ticks;
        char value[65];
        int consumed = 0;
        if (sscanf(line, "frame %u ticks %llu sha256 %64s%n", &frame_number, &ticks, value,
                   &consumed) == 3) {
            if (frame_number != expected_frame || strlen(value) != 64u ||
                !runner_record_ending_is_exact(line, consumed)) {
                valid = false;
                continue;
            }
            hashes->ticks = (uint64_t)ticks;
            memcpy(hashes->frame, value, sizeof value);
            frame_records++;
        } else if (sscanf(line, "audio transitions sha256 %64s%n", value, &consumed) == 1) {
            if (strlen(value) != 64u || !runner_record_ending_is_exact(line, consumed)) {
                valid = false;
                continue;
            }
            memcpy(hashes->transitions, value, sizeof value);
            transition_records++;
        } else if (sscanf(line, "audio pcm sha256 %64s%n", value, &consumed) == 1) {
            if (strlen(value) != 64u || !runner_record_ending_is_exact(line, consumed)) {
                valid = false;
                continue;
            }
            memcpy(hashes->pcm, value, sizeof value);
            pcm_records++;
        }
    }
    if (ferror(file))
        valid = false;
    fclose(file);
    return valid && frame_records == 1u && transition_records == 1u && pcm_records == 1u;
}

struct runner_state_hash {
    uint64_t ticks;
    unsigned long long size;
    char digest[65];
};

static bool read_runner_state_hash(const char *path, unsigned expected_frame,
                                   struct runner_state_hash *hash)
{
    FILE *file = fopen(path, "rb");
    char line[512];
    unsigned records = 0u;
    bool valid = file != NULL && hash != NULL;
    if (!valid) {
        if (file != NULL)
            fclose(file);
        return false;
    }
    memset(hash, 0, sizeof *hash);
    while (fgets(line, sizeof line, file) != NULL) {
        unsigned frame_number;
        unsigned long long ticks;
        unsigned long long size;
        char digest[65];
        int consumed = 0;
        if (sscanf(line, "state %u ticks %llu size %llu sha256 %64s%n", &frame_number, &ticks,
                   &size, digest, &consumed) == 4) {
            if (frame_number != expected_frame || strlen(digest) != 64u ||
                !runner_record_ending_is_exact(line, consumed)) {
                valid = false;
                continue;
            }
            hash->ticks = (uint64_t)ticks;
            hash->size = size;
            memcpy(hash->digest, digest, sizeof digest);
            records++;
        }
    }
    if (ferror(file))
        valid = false;
    fclose(file);
    return valid && records == 1u;
}

static bool mmc2_write_file(const char *path, const uint8_t *bytes, size_t size)
{
    FILE *file = fopen(path, "wb");
    bool ok;
    if (file == NULL)
        return false;
    ok = fwrite(bytes, 1u, size, file) == size;
    if (fclose(file) != 0)
        ok = false;
    return ok;
}

static void mmc2_hash_state(const uint8_t *state, size_t state_size, char hex[65])
{
    nesturbator_run_sha256 hash;
    uint8_t digest[32];
    nesturbator_run_sha256_init(&hash);
    nesturbator_run_sha256_update(&hash, state, state_size);
    nesturbator_run_sha256_final(&hash, digest);
    nesturbator_run_sha256_hex(digest, hex);
}

static int mmc2_parity(const char *module_path, const char *runner_path, const char *work_dir)
{
    enum { MMC2_FRAMES = 8u, MMC2_CUT = 3u, MMC2_SUFFIX = MMC2_FRAMES - MMC2_CUT };
    static uint8_t image[MMC2_FIXTURE_CAP];
    static uint16_t direct_native[MMC2_FRAMES][W * H];
    static uint32_t direct_xrgb[MMC2_FRAMES][W * H];
    static int16_t direct_pcm[MMC2_FRAMES][AUDIO_CAPTURE_CAPACITY];
    static size_t direct_pcm_count[MMC2_FRAMES];
    static uint16_t replay_native[W * H];
    static int16_t replay_pcm[AUDIO_CAPTURE_CAPACITY];
    static uint32_t palette[512];
    static const uint8_t nt_horizontal[] = {0u, 0u, 1u, 1u};
    const size_t image_size = mmc2_fixture_build(image, sizeof image, 1u);
    nesturbator *direct = NULL;
    nesturbator_config config;
    nesturbator_input input_state;
    nesturbator_frame io;
    struct retro_game_info game;
    nesturbator_run_audio_hash cold_audio_hash;
    nesturbator_run_audio_hash suffix_audio_hash;
    nesturbator_run_audio_hash repeat_audio_hash;
    struct runner_presentation_hashes cold_hashes;
    struct runner_presentation_hashes resume_hashes;
    struct runner_state_hash cold_state_hash;
    struct runner_state_hash resume_state_hash;
    uint8_t *state3 = NULL;
    uint8_t *state8 = NULL;
    uint8_t *module_state = NULL;
    size_t state_size = 0u;
    size_t direct_total_pcm = 0u;
    size_t direct_suffix_pcm = 0u;
    size_t module_total_pcm = 0u;
    size_t module_suffix_pcm = 0u;
    size_t direct_nonzero = 0u;
    size_t direct_suffix_nonzero = 0u;
    size_t module_nonzero = 0u;
    size_t module_suffix_nonzero = 0u;
    char image_path[4096], cold_output[4096], resume_output[4096];
    char cold_dump[4096], resume_dump[4096], state_path[4096];
    char cold_dump_arg[4096], resume_dump_arg[4096], state_arg[4096];
    char direct_pcm_digest[65], suffix_pcm_digest[65], direct_state_digest[65];
    char direct_frame_digest[65];
    int opened = 0;
    int initialized = 0;
    int loaded = 0;
    int result = 1;

    CHECK(image_size == MMC2_FIXTURE_CAP);
    if (image_size != MMC2_FIXTURE_CAP)
        goto done;
    CHECK(snprintf(image_path, sizeof image_path, "%s/mmc2-fixture.nes", work_dir) > 0);
    CHECK(snprintf(cold_output, sizeof cold_output, "%s/runner-cold.txt", work_dir) > 0);
    CHECK(snprintf(resume_output, sizeof resume_output, "%s/runner-resume.txt", work_dir) > 0);
    CHECK(snprintf(cold_dump, sizeof cold_dump, "%s/runner-cold.ppm", work_dir) > 0);
    CHECK(snprintf(resume_dump, sizeof resume_dump, "%s/runner-resume.ppm", work_dir) > 0);
    CHECK(snprintf(state_path, sizeof state_path, "%s/frame-3.state", work_dir) > 0);
    CHECK(snprintf(cold_dump_arg, sizeof cold_dump_arg, "8:%s", cold_dump) > 0);
    CHECK(snprintf(resume_dump_arg, sizeof resume_dump_arg, "8:%s", resume_dump) > 0);
    CHECK(snprintf(state_arg, sizeof state_arg, "3:%s", state_path) > 0);
    if (!mmc2_write_file(image_path, image, image_size))
        goto done;

    memset(&config, 0, sizeof config);
    config.size = (uint32_t)sizeof config;
    config.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&config, &direct), NESTURBATOR_OK);
    if (direct == NULL)
        goto done;
    CHECK_EQ_U64(nesturbator_load_cartridge(direct, image, image_size), NESTURBATOR_OK);
    state_size = nesturbator_state_size(direct);
    CHECK(state_size > 64u);
    state3 = (uint8_t *)malloc(state_size);
    state8 = (uint8_t *)malloc(state_size);
    module_state = (uint8_t *)malloc(state_size);
    CHECK(state_size > 64u && state3 != NULL && state8 != NULL && module_state != NULL);
    if (state_size <= 64u || state3 == NULL || state8 == NULL || module_state == NULL)
        goto done;
    nesturbator_get_palette(direct, palette, 512u);
    memset(&input_state, 0, sizeof input_state);
    input_state.size = (uint32_t)sizeof input_state;
    nesturbator_run_audio_hash_init(&cold_audio_hash);
    nesturbator_run_audio_hash_init(&suffix_audio_hash);
    nesturbator_run_audio_hash_init(&repeat_audio_hash);

    for (unsigned frame_index = 0u; frame_index < MMC2_FRAMES; ++frame_index) {
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = direct_native[frame_index];
        io.video_pitch = W;
        io.audio = direct_pcm[frame_index];
        io.audio_capacity = AUDIO_CAPTURE_CAPACITY;
        CHECK_EQ_U64(nesturbator_set_input(direct, &input_state), NESTURBATOR_OK);
        CHECK_EQ_U64(nesturbator_run_frame(direct, &io), NESTURBATOR_OK);
        CHECK_EQ_U64(io.frame_number, frame_index + 1u);
        CHECK(io.audio_count > 0u && io.audio_count <= AUDIO_CAPTURE_CAPACITY);
        if (io.audio_count > AUDIO_CAPTURE_CAPACITY)
            goto done;
        direct_pcm_count[frame_index] = io.audio_count;
        direct_total_pcm += io.audio_count;
        for (size_t sample_index = 0u; sample_index < io.audio_count; ++sample_index) {
            direct_nonzero += direct_pcm[frame_index][sample_index] != 0;
            if (frame_index >= MMC2_CUT)
                direct_suffix_nonzero += direct_pcm[frame_index][sample_index] != 0;
        }
        if (frame_index >= MMC2_CUT)
            direct_suffix_pcm += io.audio_count;
        nesturbator_run_audio_hash_pcm(&cold_audio_hash, direct_pcm[frame_index], io.audio_count);
        if (frame_index >= MMC2_CUT)
            nesturbator_run_audio_hash_pcm(&suffix_audio_hash, direct_pcm[frame_index],
                                           io.audio_count);
        for (size_t pixel = 0u; pixel < W * H; ++pixel) {
            const uint16_t native = direct_native[frame_index][pixel];
            direct_xrgb[frame_index][pixel] = palette[native & 0x01ffu];
        }
        if (frame_index == 0u) {
            /* PPUCTRL selects table $0000: in the visible FE tile, x=6 combines FD bank
               5's A5 low-plane bit with FE bank 3's A3 high-plane bit after the trigger.
               The resulting palette entry 6 is the literal $27. */
            CHECK_EQ_HEX(direct_native[frame_index][6], 0x27u);
        }
        if (frame_index == MMC2_CUT - 1u) {
            const struct nesturbator *nes = (const struct nesturbator *)direct;
            size_t different_from_testcard = 0u;
            CHECK_EQ_U64(nes->mapper.reg.mmc2.prg, 12u);
            CHECK_EQ_U64(nes->mapper.reg.mmc2.chr[0], 5u);
            CHECK_EQ_U64(nes->mapper.reg.mmc2.chr[1], 3u);
            CHECK_EQ_U64(nes->mapper.reg.mmc2.chr[2], 9u);
            CHECK_EQ_U64(nes->mapper.reg.mmc2.chr[3], 7u);
            CHECK_EQ_U64(nes->mapper.reg.mmc2.mirror, 1u);
            CHECK_EQ_U64(nes->mapper.reg.mmc2.latch[0], 0u);
            CHECK_EQ_U64(nes->mapper.reg.mmc2.latch[1], 1u);
            CHECK(memcmp(nes->map.nt, nt_horizontal, sizeof nt_horizontal) == 0);
            CHECK_EQ_HEX(nes->map.chr_r[0][0], 0xa5u);
            CHECK_EQ_HEX(nes->map.chr_r[4][0], 0xa7u);
            for (size_t pixel = 0u; pixel < W * H; ++pixel) {
                const uint32_t x = (uint32_t)(pixel % W);
                const uint32_t y = (uint32_t)(pixel / W);
                different_from_testcard +=
                    direct_native[frame_index][pixel] != nesturbator__test_pixel(x, y);
            }
            CHECK(different_from_testcard > 0u);
            CHECK_EQ_U64(nesturbator_save_state(direct, state3, state_size), NESTURBATOR_OK);
        }
        if (frame_index == MMC2_FRAMES - 1u)
            CHECK_EQ_U64(nesturbator_save_state(direct, state8, state_size), NESTURBATOR_OK);
    }
    CHECK(direct_total_pcm > 0u && direct_nonzero > 0u);
    CHECK(direct_suffix_pcm > 0u && direct_suffix_nonzero > 0u);
    mmc2_hash_state(state8, state_size, direct_state_digest);
    hash_native_presentation_frame(direct_native[MMC2_FRAMES - 1u], direct_frame_digest);
    {
        char transitions[65];
        nesturbator_run_audio_hash_final(&cold_audio_hash, transitions, direct_pcm_digest);
        nesturbator_run_audio_hash_final(&suffix_audio_hash, transitions, suffix_pcm_digest);
    }

    CHECK(module_open(module_path));
    if (module == NULL)
        goto done;
    opened = 1;
    resolve_all();
    CHECK_EQ_U64(missing, 0u);
    if (missing != 0)
        goto done;
    p_set_environment(env);
    p_init();
    initialized = 1;
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = image_size;
    if (!p_load_game(&game)) {
        CHECK(0);
        goto done;
    }
    loaded = 1;
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(p_serialize_size(), state_size);

    for (unsigned frame_index = 0u; frame_index < MMC2_FRAMES; ++frame_index) {
        video_calls = 0;
        batch_calls = 0;
        batch_frames = 0u;
        batch_nonzero = 0;
        memset(frame, 0xa5, sizeof frame);
        host_buttons[0] = 0u;
        host_buttons[1] = 0u;
        p_run();
        CHECK_EQ_U64(video_calls, 1u);
        CHECK(video_data_nonnull && video_width == W && video_height == H && video_pitch >= W * 4u);
        for (size_t pixel = 0u; pixel < W * H; ++pixel) {
            CHECK(frame[pixel] != UINT32_C(0xa5a5a5a5));
            CHECK_EQ_HEX(frame[pixel], direct_xrgb[frame_index][pixel]);
        }
        CHECK_EQ_U64(batch_calls, 1u);
        CHECK_EQ_U64(batch_frames, direct_pcm_count[frame_index]);
        CHECK(batch_frames > 0u && batch_nonzero > 0);
        module_total_pcm += batch_frames;
        module_nonzero += (size_t)batch_nonzero;
        if (frame_index >= MMC2_CUT) {
            module_suffix_pcm += batch_frames;
            module_suffix_nonzero += (size_t)batch_nonzero;
        }
        if (batch_frames == direct_pcm_count[frame_index] &&
            batch_frames <= AUDIO_CAPTURE_CAPACITY) {
            for (size_t sample_index = 0u; sample_index < batch_frames; ++sample_index) {
                CHECK_EQ_U64(batch_samples[2u * sample_index],
                             direct_pcm[frame_index][sample_index]);
                CHECK_EQ_U64(batch_samples[2u * sample_index + 1u],
                             direct_pcm[frame_index][sample_index]);
            }
        }
        if (frame_index == MMC2_CUT - 1u) {
            CHECK(p_serialize(module_state, state_size));
            CHECK(memcmp(module_state, state3, state_size) == 0);
        }
    }
    CHECK(module_total_pcm == direct_total_pcm && module_nonzero > 0u);
    CHECK(module_suffix_pcm == direct_suffix_pcm && module_suffix_nonzero > 0u);
    CHECK(p_serialize(module_state, state_size));
    CHECK(memcmp(module_state, state8, state_size) == 0);

    for (unsigned repeat = 0u; repeat < 2u; ++repeat) {
        size_t replay_module_pcm = 0u;
        size_t replay_module_nonzero = 0u;
        CHECK(p_unserialize(state3, state_size));
        for (unsigned frame_index = MMC2_CUT; frame_index < MMC2_FRAMES; ++frame_index) {
            video_calls = 0;
            batch_calls = 0;
            batch_frames = 0u;
            batch_nonzero = 0;
            memset(frame, 0xa5, sizeof frame);
            host_buttons[0] = 0u;
            host_buttons[1] = 0u;
            p_run();
            CHECK_EQ_U64(video_calls, 1u);
            CHECK(video_data_nonnull && video_width == W && video_height == H &&
                  video_pitch >= W * 4u);
            for (size_t pixel = 0u; pixel < W * H; ++pixel) {
                CHECK(frame[pixel] != UINT32_C(0xa5a5a5a5));
                CHECK_EQ_HEX(frame[pixel], direct_xrgb[frame_index][pixel]);
            }
            CHECK_EQ_U64(batch_calls, 1u);
            CHECK_EQ_U64(batch_frames, direct_pcm_count[frame_index]);
            CHECK(batch_frames > 0u && batch_nonzero > 0);
            replay_module_pcm += batch_frames;
            replay_module_nonzero += (size_t)batch_nonzero;
            if (batch_frames == direct_pcm_count[frame_index] &&
                batch_frames <= AUDIO_CAPTURE_CAPACITY) {
                for (size_t sample_index = 0u; sample_index < batch_frames; ++sample_index) {
                    CHECK_EQ_U64(batch_samples[2u * sample_index],
                                 direct_pcm[frame_index][sample_index]);
                    CHECK_EQ_U64(batch_samples[2u * sample_index + 1u],
                                 direct_pcm[frame_index][sample_index]);
                }
            }
        }
        CHECK(replay_module_pcm == direct_suffix_pcm && replay_module_nonzero > 0u);
        CHECK(p_serialize(module_state, state_size));
        CHECK(memcmp(module_state, state8, state_size) == 0);
    }

    /* Restore a deliberately advanced public-library instance twice, comparing every frame and
       both the final serialized state and the independently hashed mono PCM suffix. */
    for (unsigned repeat = 0u; repeat < 2u; ++repeat) {
        CHECK_EQ_U64(nesturbator_load_state(direct, state3, state_size), NESTURBATOR_OK);
        nesturbator_run_audio_hash_init(&repeat_audio_hash);
        for (unsigned frame_index = MMC2_CUT; frame_index < MMC2_FRAMES; ++frame_index) {
            memset(&io, 0, sizeof io);
            io.size = (uint32_t)sizeof io;
            io.video = replay_native;
            io.video_pitch = W;
            io.audio = replay_pcm;
            io.audio_capacity = AUDIO_CAPTURE_CAPACITY;
            CHECK_EQ_U64(nesturbator_set_input(direct, &input_state), NESTURBATOR_OK);
            CHECK_EQ_U64(nesturbator_run_frame(direct, &io), NESTURBATOR_OK);
            CHECK_EQ_U64(io.audio_count, direct_pcm_count[frame_index]);
            CHECK(io.audio_count <= AUDIO_CAPTURE_CAPACITY);
            if (io.audio_count > AUDIO_CAPTURE_CAPACITY)
                goto done;
            if (io.audio_count <= AUDIO_CAPTURE_CAPACITY) {
                for (size_t sample_index = 0u; sample_index < io.audio_count; ++sample_index)
                    CHECK_EQ_U64(replay_pcm[sample_index], direct_pcm[frame_index][sample_index]);
            }
            for (size_t pixel = 0u; pixel < W * H; ++pixel) {
                CHECK_EQ_U64(replay_native[pixel], direct_native[frame_index][pixel]);
                CHECK_EQ_HEX(palette[replay_native[pixel] & 0x01ffu],
                             direct_xrgb[frame_index][pixel]);
            }
            nesturbator_run_audio_hash_pcm(&repeat_audio_hash, replay_pcm, io.audio_count);
        }
        {
            char transitions[65];
            char replay_pcm_digest[65];
            nesturbator_run_audio_hash_final(&repeat_audio_hash, transitions, replay_pcm_digest);
            CHECK(strcmp(replay_pcm_digest, suffix_pcm_digest) == 0);
        }
        CHECK(nesturbator_save_state(direct, module_state, state_size) == NESTURBATOR_OK);
        CHECK(memcmp(module_state, state8, state_size) == 0);
    }

    /* Run the real headless executable once from cold load and once from frame 3. Each run emits
       one frame/audio and state digest, while the sample assertions above keep the PCM hash from
       becoming a vacuous equality. */
    {
        const char *const cold_command[] = {runner_path,
                                            "--rom",
                                            image_path,
                                            "--frames",
                                            "8",
                                            "--hash-audio",
                                            "--hash-frame",
                                            "8",
                                            "--dump-frame",
                                            cold_dump_arg,
                                            "--state-at-frame",
                                            state_arg,
                                            "--hash-state",
                                            "8",
                                            NULL};
        const char *const resume_command[] = {runner_path,
                                              "--rom",
                                              image_path,
                                              "--load-state",
                                              state_path,
                                              "--frames",
                                              "8",
                                              "--hash-audio",
                                              "--hash-frame",
                                              "8",
                                              "--dump-frame",
                                              resume_dump_arg,
                                              "--hash-state",
                                              "8",
                                              NULL};
        CHECK_EQ_U64(test_process_run(cold_command, cold_output), 0u);
        CHECK_EQ_U64(test_process_run(resume_command, resume_output), 0u);
        CHECK(read_runner_presentation_hashes(cold_output, MMC2_FRAMES, &cold_hashes));
        CHECK(read_runner_presentation_hashes(resume_output, MMC2_FRAMES, &resume_hashes));
        CHECK(read_runner_state_hash(cold_output, MMC2_FRAMES, &cold_state_hash));
        CHECK(read_runner_state_hash(resume_output, MMC2_FRAMES, &resume_state_hash));
        CHECK(strcmp(cold_hashes.frame, direct_frame_digest) == 0);
        CHECK(strcmp(resume_hashes.frame, direct_frame_digest) == 0);
        CHECK(strcmp(cold_hashes.pcm, direct_pcm_digest) == 0);
        CHECK(strcmp(resume_hashes.pcm, suffix_pcm_digest) == 0);
        CHECK(strcmp(cold_state_hash.digest, direct_state_digest) == 0);
        CHECK(strcmp(resume_state_hash.digest, direct_state_digest) == 0);
        CHECK_EQ_U64(cold_state_hash.size, state_size);
        CHECK_EQ_U64(resume_state_hash.size, state_size);
        memcpy(frame, direct_xrgb[MMC2_FRAMES - 1u], sizeof frame);
        CHECK(frame_equals_ppm(cold_dump));
        CHECK(frame_equals_ppm(resume_dump));
    }

    printf("libretro.mmc2.parity: frames=%u cut=%u audio_frames=%lu suffix_audio_frames=%lu "
           "nonzero=%lu suffix_nonzero=%lu state_size=%lu\n",
           MMC2_FRAMES, MMC2_CUT, (unsigned long)direct_total_pcm, (unsigned long)direct_suffix_pcm,
           (unsigned long)direct_nonzero, (unsigned long)direct_suffix_nonzero,
           (unsigned long)state_size);
    result = check_failures == 0 ? 0 : 1;
done:
    if (loaded)
        p_unload_game();
    if (initialized)
        p_deinit();
    if (opened)
        module_close();
    nesturbator_destroy(direct);
    free(state3);
    free(state8);
    free(module_state);
    return result;
}

/* ---- --cheats: Game Genie through the module (CHEAT-01, CHEAT-02) ---- */

/* The fixture is the same looping NROM program as core.cheats: it reads one
   PRG byte and writes it to palette $3F00. Rendering stays disabled and the
   address step is 32, which leaves v at $3F20, a mirror of $3F00, so every
   pixel is that palette entry and a substituted read changes the frame. */
#define CHEAT_IMAGE_CAP (16u + INES_PRG_BANK + INES_CHR_BANK)
#define CHEAT_PROGRAM_LEN 24u
#define CHEAT_READ_ADDRESS 0x91d9u
#define CHEAT_READ_ORIGINAL 0x16u
#define CHEAT_READ_SUBSTITUTED 0x2du
#define CHEAT_SECOND_VALUE 0x28u
#define CHEAT_COMPARE_ADDRESS 0x94a7u
#define CHEAT_COMPARE_ORIGINAL 0x03u
#define CHEAT_COMPARE_VALUE 0x02u
#define CHEAT_COMPARE_MISMATCH 0x04u
#define CHEAT_FRAMES 2u

static size_t build_cheat_image(uint8_t *out, size_t cap, uint16_t address, uint8_t prg_byte)
{
    static const uint8_t program[CHEAT_PROGRAM_LEN] = {
        0xa9u, 0x04u,        /* LDA #$04: $2007 steps v by 32 */
        0x8du, 0x00u, 0x20u, /* STA $2000 */
        0xa9u, 0x3fu,        /* LDA #$3F */
        0x8du, 0x06u, 0x20u, /* STA $2006 */
        0xa9u, 0x00u,        /* LDA #$00 */
        0x8du, 0x06u, 0x20u, /* STA $2006 */
        0xadu, 0x00u, 0x00u, /* LDA $0000: operand patched below */
        0x8du, 0x07u, 0x20u, /* STA $2007 */
        0x4cu, 0x00u, 0x80u  /* JMP $8000 */
    };
    struct ines_spec spec;
    uint8_t code[CHEAT_PROGRAM_LEN];
    size_t size;
    size_t offset;

    memcpy(code, program, sizeof code);
    code[16] = (uint8_t)(address & 0xffu);
    code[17] = (uint8_t)(address >> 8);
    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.mapper = 0u;
    spec.prg_code = code;
    spec.prg_code_len = sizeof code;
    spec.reset_vector = 0x8000u;
    size = ines_build(out, cap, &spec);
    if (size == 0u) {
        return 0u;
    }
    offset = 16u + ((size_t)address - 0x8000u);
    if (offset >= size) {
        return 0u;
    }
    out[offset] = prg_byte;
    return size;
}

/* The same palette the adapter fetches at load, from a direct instance. */
static void cheat_palette(uint32_t palette[512], const uint8_t *image, size_t size)
{
    nesturbator_config cfg;
    nesturbator *nes = NULL;

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&cfg, &nes), NESTURBATOR_OK);
    if (nes != NULL) {
        CHECK_EQ_U64(nesturbator_load_cartridge(nes, image, size), NESTURBATOR_OK);
        nesturbator_get_palette(nes, palette, 512u);
        nesturbator_destroy(nes);
    }
}

/* Runs the loop and returns the top-left converted pixel, which is the
   backdrop entry the program wrote. */
static uint32_t cheat_frame_pixel(void)
{
    for (unsigned i = 0u; i < CHEAT_FRAMES; i++) {
        p_run();
    }
    return frame[0];
}

static int cheats_mode(const char *module_path, const char *work_dir)
{
    static uint8_t image[CHEAT_IMAGE_CAP];
    static uint8_t compare_image[CHEAT_IMAGE_CAP];
    static uint8_t mismatch_image[CHEAT_IMAGE_CAP];
    uint32_t palette[512];
    uint32_t original_pixel = 0u, substituted_pixel = 0u;
    uint32_t compare_original_pixel = 0u, compare_value_pixel = 0u, mismatch_pixel = 0u;
    size_t size, compare_size, mismatch_size;
    struct retro_game_info game;
    char image_path[4096];
    uint8_t *state = NULL;
    size_t state_size = 0u;
    int opened = 0, initialized = 0, loaded = 0, result = 1;

    size = build_cheat_image(image, sizeof image, CHEAT_READ_ADDRESS, CHEAT_READ_ORIGINAL);
    compare_size = build_cheat_image(compare_image, sizeof compare_image, CHEAT_COMPARE_ADDRESS,
                                     CHEAT_COMPARE_ORIGINAL);
    mismatch_size = build_cheat_image(mismatch_image, sizeof mismatch_image, CHEAT_COMPARE_ADDRESS,
                                      CHEAT_COMPARE_MISMATCH);
    CHECK(size != 0u && compare_size != 0u && mismatch_size != 0u);
    if (size == 0u || compare_size == 0u || mismatch_size == 0u) {
        goto done;
    }
    cheat_palette(palette, image, size);
    original_pixel = palette[CHEAT_READ_ORIGINAL];
    substituted_pixel = palette[CHEAT_READ_SUBSTITUTED];
    compare_original_pixel = palette[CHEAT_COMPARE_ORIGINAL];
    compare_value_pixel = palette[CHEAT_COMPARE_VALUE];
    mismatch_pixel = palette[CHEAT_COMPARE_MISMATCH];

    CHECK(snprintf(image_path, sizeof image_path, "%s/cheat-fixture.nes", work_dir) > 0);
    CHECK(mmc2_write_file(image_path, image, size));

    CHECK(module_open(module_path));
    if (module == NULL) {
        goto done;
    }
    opened = 1;
    resolve_all();
    CHECK_EQ_U64(missing, 0u);
    if (missing != 0) {
        goto done;
    }
    p_set_environment(env);
    p_init();
    initialized = 1;
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);
    memset(host_buttons, 0, sizeof host_buttons);

    /* A published 6-letter code changes the painted byte and disabling it
       restores the ROM byte. */
    memset(&game, 0, sizeof game);
    game.data = image;
    game.size = size;
    CHECK(p_load_game(&game));
    loaded = 1;
    CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);

    log_calls = 0;
    p_cheat_set(0u, true, "SXIOPO");
    CHECK_EQ_U64(cheat_frame_pixel(), substituted_pixel);
    CHECK_EQ_U64(log_calls, 0u); /* success is silent */

    p_cheat_set(0u, false, "SXIOPO");
    CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);

    /* The log interface answers a refusal with one WARN naming the index. */
    log_calls = 0;
    log_level = -1;
    log_message[0] = '\0';
    p_cheat_set(NESTURBATOR_CHEAT_MAX, true, "SXIOPO");
    CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);
    CHECK_EQ_U64(log_calls, 1u);
    CHECK_EQ_U64(log_level, (uint64_t)RETRO_LOG_WARN);
    CHECK(strstr(log_message, "cheat 16") != NULL);

    /* An 8-letter code substitutes only on a matching original byte. */
    game.data = compare_image;
    game.size = compare_size;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(cheat_frame_pixel(), compare_original_pixel);
    p_cheat_set(0u, true, "ZEXPYGLA");
    CHECK_EQ_U64(cheat_frame_pixel(), compare_value_pixel);
    p_cheat_set(0u, false, "ZEXPYGLA");
    CHECK_EQ_U64(cheat_frame_pixel(), compare_original_pixel);

    game.data = mismatch_image;
    game.size = mismatch_size;
    CHECK(p_load_game(&game));
    p_cheat_set(0u, true, "ZEXPYGLA");
    CHECK_EQ_U64(cheat_frame_pixel(), mismatch_pixel);
    p_cheat_set(0u, false, "ZEXPYGLA");

    /* Refusals: an out-of-range index, a 5-letter code, a 9-letter code and a
       character outside the alphabet each log once and change nothing. */
    game.data = image;
    game.size = size;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);
    {
        static const struct {
            unsigned index;
            const char *code;
        } refusals[] = {
            {NESTURBATOR_CHEAT_MAX, "SXIOPO"}, {0u, "SXIOP"}, {0u, "SXIOPOSXI"}, {0u, "SXIOP!"}};
        for (unsigned i = 0u; i < sizeof refusals / sizeof refusals[0]; i++) {
            char needle[32];
            log_calls = 0;
            log_level = -1;
            log_message[0] = '\0';
            p_cheat_set(refusals[i].index, true, refusals[i].code);
            CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);
            CHECK_EQ_U64(log_calls, 1u);
            CHECK_EQ_U64(log_level, (uint64_t)RETRO_LOG_WARN);
            CHECK(snprintf(needle, sizeof needle, "cheat %u", refusals[i].index) > 0);
            CHECK(strstr(log_message, needle) != NULL);
        }
    }

    /* Index order decides: index 3 is SXIOPO ($91D9 = $AD) and index 1 is
       AXIOPO, a second 6-letter code for the same address. Derivation of
       AXIOPO, independent of the adapter: the address bits force n3=I->O
       (9), n4=P (1), n5 low bits 1 and n2=I (5), n1 bit 3 set and n3 bit 3
       set; AXIOPO sets n0=A (0) and n5=O (9), giving value
       ((10 & 7) << 4) | (9 & 8) = $28. */
    p_cheat_reset();
    p_cheat_set(3u, true, "SXIOPO");
    p_cheat_set(1u, true, "AXIOPO");
    CHECK_EQ_U64(cheat_frame_pixel(), palette[CHEAT_SECOND_VALUE]);

    /* Sixteen codes are accepted; the seventeenth index is refused. */
    p_cheat_reset();
    p_cheat_set(0u, true, "AXIOPO");
    log_calls = 0;
    for (unsigned i = 1u; i < NESTURBATOR_CHEAT_MAX; i++) {
        p_cheat_set(i, true, "SXIOPO");
    }
    CHECK_EQ_U64(log_calls, 0u);
    CHECK_EQ_U64(cheat_frame_pixel(), palette[CHEAT_SECOND_VALUE]);
    log_calls = 0;
    p_cheat_set(NESTURBATOR_CHEAT_MAX, true, "SXIOPO");
    CHECK_EQ_U64(log_calls, 1u);
    CHECK_EQ_U64(cheat_frame_pixel(), palette[CHEAT_SECOND_VALUE]);

    /* Reset keeps the table. */
    p_cheat_reset();
    CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);
    p_cheat_set(0u, true, "SXIOPO");
    CHECK_EQ_U64(cheat_frame_pixel(), substituted_pixel);
    p_reset();
    CHECK_EQ_U64(cheat_frame_pixel(), substituted_pixel);

    /* The table is not serialized: a cleared table stays cleared across a
       state load. */
    state_size = p_serialize_size();
    CHECK(state_size > 0u);
    if (state_size == 0u) {
        goto done;
    }
    state = (uint8_t *)malloc(state_size);
    CHECK(state != NULL);
    if (state == NULL) {
        goto done;
    }
    CHECK(p_serialize(state, state_size));
    p_cheat_reset();
    CHECK(p_unserialize(state, state_size));
    CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);

    /* A state load keeps the current table. */
    p_cheat_set(0u, true, "SXIOPO");
    CHECK_EQ_U64(cheat_frame_pixel(), substituted_pixel);
    CHECK(p_serialize(state, state_size));
    CHECK(p_unserialize(state, state_size));
    CHECK_EQ_U64(cheat_frame_pixel(), substituted_pixel);

    /* Disabling restores ordinary behavior. */
    p_cheat_set(0u, false, "SXIOPO");
    CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);

    /* A refused replacement preserves active cheats and the running game. */
    p_cheat_set(0u, true, "SXIOPO");
    struct retro_game_info unsupported = game;
    unsupported.size = 1u;
    CHECK(!p_load_game(&unsupported));
    CHECK_EQ_U64(cheat_frame_pixel(), substituted_pixel);

    /* A cartridge load clears the adapter slots and the core table. */
    p_cheat_set(0u, true, "SXIOPO");
    CHECK_EQ_U64(cheat_frame_pixel(), substituted_pixel);
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(cheat_frame_pixel(), original_pixel);

    result = check_failures == 0 ? 0 : 1;
done:
    if (loaded)
        p_unload_game();
    if (initialized)
        p_deinit();
    if (opened)
        module_close();
    free(state);
    return result;
}

static void check_runner_region_preference(const char *runner, const char *rom_path, uint8_t *rom,
                                           size_t size)
{
    const char *const preferences[] = {"ntsc", "auto", "pal"};
    char capture[4096];
    int path_len = snprintf(capture, sizeof capture, "%s.region.log", rom_path);
    CHECK(path_len > 0 && (size_t)path_len < sizeof capture);
    if (path_len <= 0 || (size_t)path_len >= sizeof capture)
        return;
    for (unsigned header = 0u; header < 2u; ++header) {
        unsigned char *output[3] = {NULL, NULL, NULL};
        size_t length[3] = {0u, 0u, 0u};
        if (header == 0u) {
            rom[12] = 2u;
        } else {
            rom[7] = 0u;
            memset(rom + 8u, 0, 8u);
        }
        FILE *file = fopen(rom_path, "wb");
        CHECK(file != NULL);
        if (file == NULL)
            return;
        CHECK(fwrite(rom, 1u, size, file) == size);
        CHECK(fclose(file) == 0);
        for (unsigned mode = 0u; mode < 3u; ++mode) {
            const char *const command[] = {runner,     "--frames",        "2",
                                           "--rom",    rom_path,          "--hash-audio",
                                           "--region", preferences[mode], NULL};
            CHECK_EQ_U64(test_process_status(command, capture), 0u);
            CHECK(read_file(capture, &output[mode], &length[mode]));
            CHECK(length[mode] > 0u);
        }
        if (output[0] != NULL && output[1] != NULL && output[2] != NULL) {
            CHECK(length[0] == length[1] && memcmp(output[0], output[1], length[0]) == 0);
            CHECK(length[0] != length[2] || memcmp(output[0], output[2], length[0]) != 0);
        }
        for (unsigned mode = 0u; mode < 3u; ++mode)
            free(output[mode]);
    }
    CHECK(remove(capture) == 0);
}

static bool fc_gmk_step_pair(nesturbator *direct, const uint32_t palette[512], size_t *audible)
{
    static uint16_t native[W * H];
    static int16_t mono[AUDIO_CAPTURE_CAPACITY];
    nesturbator_input input_state;
    nesturbator_frame io;

    memset(&input_state, 0, sizeof input_state);
    input_state.size = (uint32_t)sizeof input_state;
    CHECK_EQ_U64(nesturbator_set_input(direct, &input_state), NESTURBATOR_OK);
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = native;
    io.video_pitch = W;
    io.audio = mono;
    io.audio_capacity = AUDIO_CAPTURE_CAPACITY;
    CHECK_EQ_U64(nesturbator_run_frame(direct, &io), NESTURBATOR_OK);
    CHECK(io.audio_count > 0u && io.audio_count <= AUDIO_CAPTURE_CAPACITY);
    if (io.audio_count > AUDIO_CAPTURE_CAPACITY)
        return false;

    video_calls = 0;
    batch_calls = 0;
    batch_frames = 0u;
    batch_nonzero = 0;
    memset(frame, 0xa5, sizeof frame);
    host_buttons[0] = 0u;
    host_buttons[1] = 0u;
    p_run();
    CHECK_EQ_U64(video_calls, 1u);
    CHECK(video_data_nonnull && video_width == W && video_height == H && video_pitch >= W * 4u);
    CHECK(frame[0] == palette[FC_GMK_FIXTURE_FRAME_COLOR]);
    for (size_t pixel = 0u; pixel < W * H; ++pixel) {
        CHECK(frame[pixel] != UINT32_C(0xa5a5a5a5));
        CHECK_EQ_HEX(frame[pixel], palette[native[pixel] & 0x01ffu]);
    }
    CHECK_EQ_U64(batch_calls, 1u);
    CHECK_EQ_U64(batch_frames, io.audio_count);
    CHECK(batch_nonzero > 0);
    if (audible != NULL)
        *audible += (size_t)batch_nonzero;
    for (size_t sample_index = 0u; sample_index < io.audio_count; ++sample_index) {
        CHECK_EQ_U64(batch_samples[2u * sample_index], mono[sample_index]);
        CHECK_EQ_U64(batch_samples[2u * sample_index + 1u], mono[sample_index]);
    }
    return true;
}

/* A refused load that depends on the Cartridge board option logs exactly one warning. */
static void check_board_warning(const struct retro_game_info *game, const char *first,
                                const char *second, const char *third)
{
    int before = log_calls;

    log_message[0] = '\0';
    CHECK(!p_load_game(game));
    CHECK_EQ_U64((uint64_t)(log_calls - before), 1u);
    CHECK_EQ_U64((uint64_t)log_level, (uint64_t)RETRO_LOG_WARN);
    CHECK(strstr(log_message, first) != NULL);
    CHECK(strstr(log_message, second) != NULL);
    CHECK(strstr(log_message, third) != NULL);
}

/* One refused load: one WARN line and one message call, both carrying the reason. version 1
   offers SET_MESSAGE_EXT; version 0 leaves only the older SET_MESSAGE. */
static void check_refusal(const struct retro_game_info *game, unsigned version, const char *reason)
{
    int logs = log_calls;
    unsigned extended = message_ext_calls;
    unsigned legacy = message_calls;

    host_message_version = version;
    log_message[0] = '\0';
    message_text[0] = '\0';
    CHECK(!p_load_game(game));
    CHECK_EQ_U64((uint64_t)(log_calls - logs), 1u);
    CHECK_EQ_U64((uint64_t)log_level, (uint64_t)RETRO_LOG_WARN);
    CHECK(strstr(log_message, reason) != NULL);
    CHECK_EQ_U64(message_ext_calls - extended, version >= 1u ? 1u : 0u);
    CHECK_EQ_U64(message_calls - legacy, version >= 1u ? 0u : 1u);
    CHECK(strstr(message_text, reason) != NULL);
    CHECK(strncmp(log_message, message_text, strlen(message_text)) == 0);
    if (version >= 1u) {
        CHECK_EQ_U64(message_ext.target, RETRO_MESSAGE_TARGET_OSD);
        CHECK_EQ_U64(message_ext.type, RETRO_MESSAGE_TYPE_NOTIFICATION);
        CHECK_EQ_U64(message_ext.level, RETRO_LOG_ERROR);
        CHECK_EQ_U64(message_ext.duration, 5000u);
        CHECK_EQ_U64(message_ext.priority, 3u);
        CHECK(message_ext.progress == -1);
    } else {
        CHECK_EQ_U64(message_frames, 300u);
    }
}

static int refusal_mode(const char *module_path)
{
    static uint8_t image[16u + INES_PRG_BANK + INES_CHR_BANK];
    struct retro_game_info game = {0};
    struct ines_spec spec = {0};

    CHECK(module_open(module_path));
    if (module == NULL)
        CHECK_DONE();
    resolve_all();
    CHECK_EQ_U64(missing, 0u);
    if (missing != 0u) {
        module_close();
        CHECK_DONE();
    }
    p_set_environment(env);
    p_init();

    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    game.data = image;
    game.size = ines_build(image, sizeof image, &spec);
    CHECK_EQ_U64(game.size, sizeof image);
    image[6] |= 0x08u; /* four-screen */
    check_refusal(&game, 1u, "four-screen");
    check_refusal(&game, 0u, "four-screen");

    /* Every message command refused: the load still just fails, and is still logged once. */
    refuse_messages = true;
    {
        int logs = log_calls;
        CHECK(!p_load_game(&game));
        CHECK_EQ_U64((uint64_t)(log_calls - logs), 1u);
    }
    refuse_messages = false;

    /* A header that conflicts with the Region preference. */
    spec.nes2 = 1u;
    game.size = ines_build(image, sizeof image, &spec);
    host_region = "PAL";
    check_refusal(&game, 1u, "region conflict");
    host_region = NULL;

    /* An iNES 1 header with a reserved byte in use. */
    spec.nes2 = 0u;
    game.size = ines_build(image, sizeof image, &spec);
    image[12] = 1u;
    check_refusal(&game, 1u, "console type or reserved bytes");

    /* Failures that are not about the cartridge. */
    spec.nes2 = 0u;
    game.size = ines_build(image, sizeof image, &spec);
    refuse_pixel_format = true;
    check_refusal(&game, 1u, "load failed: the frontend does not support the XRGB8888");
    refuse_pixel_format = false;
    game.size = 0u;
    check_refusal(&game, 1u, "load failed: no content data");

    /* No log interface: the load still fails and the message is still sent. */
    p_deinit();
    refuse_log_interface = true;
    p_set_environment(env);
    p_init();
    game.size = ines_build(image, sizeof image, &spec);
    image[6] |= 0x08u;
    {
        int logs = log_calls;
        unsigned sent = message_ext_calls;

        host_message_version = 1u;
        message_text[0] = '\0';
        CHECK(!p_load_game(&game));
        CHECK_EQ_U64((uint64_t)(log_calls - logs), 0u);
        CHECK_EQ_U64(message_ext_calls - sent, 1u);
        CHECK(strstr(message_text, "four-screen") != NULL);
    }
    refuse_log_interface = false;

    /* A load with no instance says so, and does not guess that memory ran out. */
    p_deinit();
    p_set_environment(env);
    check_refusal(&game, 1u, "load failed: the core could not be created");

    p_deinit();
    module_close();
    CHECK_DONE();
}

static void fc_gmk_option_cycle(unsigned options_version)
{
    static uint8_t image[FC_GMK_FIXTURE_IMAGE_SIZE];
    static uint8_t invalid_image[FC_GMK_FIXTURE_IMAGE_SIZE];
    static uint32_t palette[512];
    struct retro_game_info game = {0};
    struct retro_game_info invalid_game = {0};
    nesturbator *direct = NULL;
    nesturbator_config config;
    uint8_t *snapshot = NULL;
    uint8_t *module_state = NULL;
    uint8_t *after_state = NULL;
    size_t state_size = 0u;
    size_t audible = 0u;
    unsigned before_v2 = region_options_v2_calls;
    unsigned before_legacy = region_variables_calls;
    unsigned before_board_queries = board_queries;
    int initialized = 0;
    bool loaded = false;

    host_options_version = options_version;
    host_region = NULL;
    host_board = "default";
    p_set_environment(env);
    if (options_version >= 2u)
        CHECK_EQ_U64(region_options_v2_calls, before_v2 + 1u);
    else
        CHECK_EQ_U64(region_variables_calls, before_legacy + 1u);
    p_init();
    initialized = 1;
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);

    fc_gmk_fixture_make(image);
    memcpy(invalid_image, image, sizeof image);
    invalid_image[6] |= 0x04u; /* FC-GMK refuses trainer-bearing headers. */
    game.data = image;
    game.size = sizeof image;
    /* Default must not infer the selected board; the log says which option to set. */
    check_board_warning(&game, "Cartridge board", "FC-GMK", "reload");
    CHECK_EQ_U64(p_serialize_size(), 0u);

    host_board = "fc-gmk";
    int quiet = log_calls;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64((uint64_t)log_calls, (uint64_t)quiet);
    loaded = true;
    CHECK_EQ_U64(board_queries, before_board_queries + 2u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(region_queries > 0u, 1u);

    memset(&config, 0, sizeof config);
    config.size = (uint32_t)sizeof config;
    config.abi = NESTURBATOR_ABI_VERSION;
    CHECK_EQ_U64(nesturbator_create(&config, &direct), NESTURBATOR_OK);
    if (direct == NULL)
        goto done;
    CHECK_EQ_U64(nesturbator_load_cartridge_board(direct, image, sizeof image,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_AUTO),
                 NESTURBATOR_OK);
    nesturbator_get_palette(direct, palette, 512u);
    state_size = p_serialize_size();
    CHECK(state_size > 64u && state_size == nesturbator_state_size(direct));
    if (state_size <= 64u || state_size != nesturbator_state_size(direct))
        goto done;
    snapshot = (uint8_t *)malloc(state_size);
    module_state = (uint8_t *)malloc(state_size);
    after_state = (uint8_t *)malloc(state_size);
    CHECK(snapshot != NULL && module_state != NULL && after_state != NULL);
    if (snapshot == NULL || module_state == NULL || after_state == NULL)
        goto done;

    /* Save a matching cutpoint, then compare the uninterrupted suffix and restored suffix. */
    for (unsigned frame_index = 0u; frame_index < 2u; ++frame_index)
        (void)fc_gmk_step_pair(direct, palette, &audible);
    CHECK(p_serialize(module_state, state_size));
    CHECK_EQ_U64(nesturbator_save_state(direct, snapshot, state_size), NESTURBATOR_OK);
    CHECK(memcmp(module_state, snapshot, state_size) == 0);
    memcpy(snapshot, module_state, state_size);
    for (unsigned frame_index = 0u; frame_index < 3u; ++frame_index)
        (void)fc_gmk_step_pair(direct, palette, &audible);
    CHECK(p_serialize(after_state, state_size));
    CHECK_EQ_U64(nesturbator_save_state(direct, module_state, state_size), NESTURBATOR_OK);
    CHECK(memcmp(after_state, module_state, state_size) == 0);

    /* A refused region and header replacement keep both the active machine and its bytes. */
    CHECK(p_serialize(module_state, state_size));
    host_region = "PAL";
    check_board_warning(&game, "FC-GMK", "mapper 69", "Region");
    host_region = NULL;
    CHECK(p_serialize(after_state, state_size));
    CHECK(memcmp(module_state, after_state, state_size) == 0);
    invalid_game.data = invalid_image;
    invalid_game.size = sizeof invalid_image;
    check_board_warning(&invalid_game, "FC-GMK", "mapper 69", "Region");
    invalid_image[6] &= 0x0fu; /* Now mapper 0 with the option still set. */
    invalid_image[7] &= 0x0fu;
    check_board_warning(&invalid_game, "Cartridge board", "FC-GMK", "Default");
    CHECK(p_serialize(after_state, state_size));
    CHECK(memcmp(module_state, after_state, state_size) == 0);

    /* Restoring the saved cutpoint reproduces visible output, stereo PCM, and final state. */
    CHECK(p_unserialize(snapshot, state_size));
    CHECK_EQ_U64(nesturbator_load_state(direct, snapshot, state_size), NESTURBATOR_OK);
    /* Both loaders have consumed the cutpoint; reuse its storage for the uninterrupted final
       state so the replay is checked against both its native twin and its earlier continuation. */
    memcpy(snapshot, after_state, state_size);
    for (unsigned frame_index = 0u; frame_index < 3u; ++frame_index)
        (void)fc_gmk_step_pair(direct, palette, &audible);
    CHECK(p_serialize(after_state, state_size));
    CHECK_EQ_U64(nesturbator_save_state(direct, module_state, state_size), NESTURBATOR_OK);
    CHECK(memcmp(after_state, module_state, state_size) == 0);
    CHECK(memcmp(after_state, snapshot, state_size) == 0);

    /* Selection is load-scoped: changing to default does not affect reset, but reload refuses. */
    host_board = "default";
    unsigned query_count = board_queries;
    p_reset();
    CHECK_EQ_U64(board_queries, query_count);
    CHECK_EQ_U64(nesturbator_reset(direct), NESTURBATOR_OK);
    (void)fc_gmk_step_pair(direct, palette, &audible);
    CHECK(p_serialize(module_state, state_size));
    check_board_warning(&game, "Cartridge board", "FC-GMK", "reload");
    CHECK(p_serialize(after_state, state_size));
    CHECK(memcmp(module_state, after_state, state_size) == 0);

    /* Re-selecting FC-GMK takes effect on reload. */
    host_board = "fc-gmk";
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(nesturbator_load_cartridge_board(direct, image, sizeof image,
                                                  NESTURBATOR_BOARD_FC_GMK,
                                                  NESTURBATOR_REGION_PREFERENCE_AUTO),
                 NESTURBATOR_OK);
    (void)fc_gmk_step_pair(direct, palette, &audible);
    CHECK(audible > 0u);

    /* No-content loading remains the existing test-card path and does not sample board options. */
    query_count = board_queries;
    CHECK(p_load_game(NULL));
    CHECK_EQ_U64(board_queries, query_count);
    CHECK_EQ_U64(p_serialize_size(), 0u);
    nesturbator_unload_cartridge(direct);
    p_run();
    CHECK(video_data_nonnull && video_width == W && video_height == H);

    /* Every refusal names its reason: mapper 6 by number, and NES 2.0 mapper 325, whose low byte
       alone reads as 69, with no Cartridge board hint. NROM loads quietly. */
    host_board = "default";
    {
        static uint8_t nrom[16u + 16384u + 8192u] = {'N', 'E', 'S', 0x1a, 1, 1};
        struct retro_game_info other = {0};

        other.data = nrom;
        other.size = sizeof nrom;
        nrom[6] = 0x60u;
        check_board_warning(&other, "cartridge refused", "mapper 6 ", "not supported");
        nrom[6] = 0x50u;
        nrom[7] = 0x48u;
        nrom[8] = 0x01u;
        check_board_warning(&other, "cartridge refused", "mapper 325 ", "not supported");
        CHECK(strstr(log_message, "Cartridge board") == NULL);
        CHECK(strstr(log_message, "FC-GMK") == NULL);
        quiet = log_calls;
        nrom[6] = 0u;
        nrom[7] = 0u;
        nrom[8] = 0u;
        CHECK(p_load_game(&other));
        CHECK_EQ_U64((uint64_t)log_calls, (uint64_t)quiet);
    }

done:
    free(snapshot);
    free(module_state);
    free(after_state);
    nesturbator_destroy(direct);
    if (initialized) {
        if (loaded)
            p_unload_game();
        p_deinit();
    }
}

static void check_region_controls(const char *runner, const char *rom_path)
{
    static uint8_t rom[16u + 2u * INES_PRG_BANK];
    static uint8_t snapshot[8192u * 3u];
    static uint8_t pal_snapshot[8192u * 3u];
    static uint32_t pal_frame[W * H];
    static int16_t pal_pcm[AUDIO_CAPTURE_CAPACITY * 2u];
    struct retro_game_info game = {0};
    struct retro_system_av_info av;
    unsigned before_calls = region_options_v2_calls;
    host_options_version = 2u;
    p_set_environment(env);
    CHECK_EQ_U64(region_options_v2_calls, before_calls + 1u);
    CHECK(region_variables_calls > 0u);

    game.data = rom;
    game.size = build_save_image(rom, sizeof rom, 1u, 0u, 7u);
    if (game.size < 16u) {
        CHECK(game.size >= 16u);
        return;
    }
    rom[12] = 2u;
    host_region = NULL;
    unsigned sent = descriptor_calls;
    CHECK(p_load_game(&game));
    check_descriptors(sent);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    uint8_t *save = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    CHECK(save != NULL);
    if (save == NULL)
        return;
    p_run();
    size_t state_size = p_serialize_size();
    CHECK(state_size > 0u && state_size <= sizeof snapshot);
    if (state_size > 0u && state_size <= sizeof snapshot) {
        CHECK(p_serialize(snapshot, state_size));
        p_run();
        uint32_t expected_pixel = frame[0];
        size_t expected_audio = batch_frames;
        CHECK(p_unserialize(snapshot, state_size));

        rom[12] = 3u;
        CHECK(!p_load_game(&game));
        CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
        CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
        CHECK_EQ_HEX(save[0], 0xa5u);

        rom[12] = 1u;
        host_region = "NTSC";
        CHECK(!p_load_game(&game));
        host_region = NULL;
        refuse_pixel_format = true;
        CHECK(!p_load_game(&game));
        refuse_pixel_format = false;
        CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
        p_run();
        CHECK_EQ_HEX(frame[0], expected_pixel);
        CHECK_EQ_U64(batch_frames, expected_audio);
    }

    rom[12] = 0u;
    host_region = "PAL";
    CHECK(!p_load_game(&game));
    rom[12] = 2u;
    unsigned load_queries = region_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(region_queries, load_queries + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    p_get_system_av_info(&av);
    CHECK(av.timing.fps > 50.0 && av.timing.fps < 50.01);
    p_run();
    size_t pal_size = p_serialize_size();
    CHECK(pal_size > state_size && pal_size <= sizeof pal_snapshot);
    if (pal_size > state_size && pal_size <= sizeof pal_snapshot) {
        CHECK(p_serialize(pal_snapshot, pal_size));
        CHECK(!p_unserialize(snapshot, state_size));
        p_run();
        size_t audio = batch_frames;
        memcpy(pal_frame, frame, sizeof pal_frame);
        memcpy(pal_pcm, batch_samples, audio * 2u * sizeof pal_pcm[0]);
        CHECK(p_unserialize(pal_snapshot, pal_size));
        p_run();
        CHECK(memcmp(pal_frame, frame, sizeof pal_frame) == 0);
        CHECK_EQ_U64(batch_frames, audio);
        CHECK(memcmp(pal_pcm, batch_samples, audio * 2u * sizeof pal_pcm[0]) == 0);
    }
    host_region = "NTSC";
    load_queries = region_queries;
    p_reset();
    p_run();
    CHECK_EQ_U64(region_queries, load_queries);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    CHECK_EQ_U64(batch_frames, 960u);

    rom[12] = 1u;
    host_region = NULL;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);

    FILE *output = fopen(rom_path, "wb");
    CHECK(output != NULL);
    if (output != NULL) {
        const char *const pal[] = {runner,   "--frames", "1",   "--rom",
                                   rom_path, "--region", "pal", NULL};
        const char *const conflict[] = {runner,   "--frames", "1",    "--rom",
                                        rom_path, "--region", "ntsc", NULL};
        const char *const repeated[] = {runner,     "--frames", "1",        "--rom", rom_path,
                                        "--region", "pal",      "--region", "auto",  NULL};
        const char *const invalid[] = {runner,   "--frames", "1",     "--rom",
                                       rom_path, "--region", "dendy", NULL};
        const char *const missing_value[] = {runner,   "--frames", "1", "--rom",
                                             rom_path, "--region", NULL};
        char state_path[4096], at_frame[4096], uninterrupted[4096], resumed[4096];
        snprintf(state_path, sizeof state_path, "%s.state", rom_path);
        snprintf(at_frame, sizeof at_frame, "1:%s.state", rom_path);
        snprintf(uninterrupted, sizeof uninterrupted, "%s.uninterrupted", rom_path);
        snprintf(resumed, sizeof resumed, "%s.resumed", rom_path);
        const char *const state[] = {runner,   "--frames",         "3",      "--rom",
                                     rom_path, "--state-at-frame", at_frame, "--hash-frame",
                                     "3",      "--hash-state",     "3",      NULL};
        const char *const resume[] = {runner,   "--frames",     "3",        "--rom",
                                      rom_path, "--load-state", state_path, "--hash-frame",
                                      "3",      "--hash-state", "3",        NULL};
        CHECK(fwrite(rom, 1u, game.size, output) == game.size);
        CHECK(fclose(output) == 0);
        CHECK_EQ_U64(test_process_status(pal, NULL), 0u);
        CHECK_EQ_U64(test_process_status(conflict, NULL), 1u);
        CHECK_EQ_U64(test_process_status(repeated, NULL), 2u);
        CHECK_EQ_U64(test_process_status(invalid, NULL), 2u);
        CHECK_EQ_U64(test_process_status(missing_value, NULL), 2u);
        CHECK_EQ_U64(test_process_status(state, uninterrupted), 0u);
        CHECK_EQ_U64(test_process_status(resume, resumed), 0u);
        uint8_t *expected = NULL, *actual = NULL;
        size_t expected_size = 0u, actual_size = 0u;
        CHECK(read_file(uninterrupted, &expected, &expected_size));
        CHECK(read_file(resumed, &actual, &actual_size));
        CHECK(expected != NULL && actual != NULL && expected_size > 0u &&
              expected_size == actual_size && memcmp(expected, actual, expected_size) == 0);
        free(expected);
        free(actual);
        CHECK(remove(state_path) == 0);
        CHECK(remove(uninterrupted) == 0);
        CHECK(remove(resumed) == 0);
    }

    check_runner_region_preference(runner, rom_path, rom, game.size);
    CHECK(p_load_game(NULL));
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    p_unload_game();
    host_options_version = 0u;
}

/* A legacy NROM image declares no region; an NES 2.0 image with timing 0 or 1 does. Byte 12's
   low two bits are 0 NTSC, 1 PAL, 2 either and 3 Dendy.
   Source: https://www.nesdev.org/wiki/NES_2.0 */
static size_t build_region_image(uint8_t *out, size_t cap, uint8_t nes2, uint8_t timing)
{
    struct ines_spec spec;
    size_t size;

    memset(&spec, 0, sizeof spec);
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.nes2 = nes2;
    size = ines_build(out, cap, &spec);
    if (size != 0u && nes2 != 0u)
        out[12] = timing;
    return size;
}

/* A mapper 4/submapper 4 NES 2.0 image with "either" timing (byte 12 = 2). A PAL
   preference resolves the timing to PAL and refuses the submapper; Auto resolves it
   to NTSC and loads, which is the name-picked fallback path. */
static size_t build_mmc3_sub4(uint8_t *out, size_t cap)
{
    static const uint8_t jump[] = {0x4cu, 0x00u, 0x80u}; /* JMP $8000 */
    struct ines_spec spec;
    size_t size;

    memset(&spec, 0, sizeof spec);
    spec.mapper = 4u;
    spec.submapper = 4u;
    spec.prg_16k = 2u;
    spec.chr_8k = 1u;
    spec.nes2 = 1u;
    spec.prg_code = jump;
    spec.prg_code_len = sizeof jump;
    spec.nmi_vector = 0x8000u;
    spec.reset_vector = 0x8000u;
    spec.irq_vector = 0x8000u;
    size = ines_build(out, cap, &spec);
    if (size != 0u)
        out[12] = 2u; /* NES 2.0 timing "either" */
    return size;
}

static void reset_notice_counters(void)
{
    message_ext_calls = 0u;
    message_calls = 0u;
    log_calls = 0;
    log_level = -1;
    log_message[0] = '\0';
    message_text[0] = '\0';
}

/* REG-01 and REG-03: the adapter matches the content name the frontend supplies, never overrides
   an explicit option or a header declaration, and falls back to NTSC with one WARN notice. Every
   load asks GET_GAME_INFO_EXT exactly once. */
static void check_region_name_detection(void)
{
    static uint8_t nrom[16u + INES_PRG_BANK + INES_CHR_BANK];
    static uint8_t mmc2[MMC2_FIXTURE_CAP];
    static uint8_t mmc3_sub4[16u + 2u * INES_PRG_BANK + INES_CHR_BANK];
    static uint8_t fc_gmk[FC_GMK_FIXTURE_IMAGE_SIZE];
    static const char notice[] =
        "the file name selects PAL, but this cartridge loads only at NTSC; running it at NTSC";
    struct retro_game_info game = {0};
    unsigned before;
    size_t nrom_size = build_region_image(nrom, sizeof nrom, 0u, 0u);

    CHECK(nrom_size == sizeof nrom);
    if (nrom_size != sizeof nrom)
        return;
    host_region = NULL;
    host_board = "default";
    host_message_version = 1u;
    game.data = nrom;
    game.size = nrom_size;

    /* A direct file: the extended info names it, and both full_path and name carry the tag. */
    memset(&host_game_info_ext, 0, sizeof host_game_info_ext);
    host_game_info_ext.full_path = "/roms/Game (Europe).nes";
    host_game_info_ext.name = "Game (Europe)";
    host_game_info_ext.file_in_archive = false;
    host_game_info_ext_available = true;
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    /* A successful name-picked PAL load is silent. */
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    /* The name branch: full_path is NULL and name still carries the tag. */
    host_game_info_ext.full_path = NULL;
    host_game_info_ext.name = "Game (Europe)";
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    /* A dot in the title before the region group is not an extension: the extension-less name
       still selects PAL. */
    host_game_info_ext.full_path = NULL;
    host_game_info_ext.name = "Super Mario Bros. (Europe)";
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    /* An archive: archive_file is the content inside it and the archive's own name is not used. */
    host_game_info_ext.full_path = NULL;
    host_game_info_ext.archive_file = "Game (Europe).nes";
    host_game_info_ext.name = "Collection";
    host_game_info_ext.file_in_archive = true;
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    /* The archive's name looks European but the content inside does not: stays NTSC. */
    host_game_info_ext.archive_file = "Game (USA).nes";
    host_game_info_ext.name = "Europe Collection (Europe)";
    host_game_info_ext.file_in_archive = true;
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    /* The reply describes an archive but omits archive_file: the archive's own path is not a
       fallback, so a European archive name cannot select PAL. */
    host_game_info_ext.archive_file = NULL;
    host_game_info_ext.name = "Europe Collection (Europe)";
    host_game_info_ext.file_in_archive = true;
    game.path = "/roms/Europe Collection (Europe).zip";
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);
    game.path = NULL;

    /* No extended info: game->path is the fallback. */
    host_game_info_ext_available = false;
    game.path = "Game (Europe).nes";
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    /* No extended info and no path: no name, NTSC, and no crash. */
    game.path = NULL;
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    /* An NES 2.0 timing 0 declaration wins over a European name; timing 2 does not declare one. */
    host_game_info_ext_available = true;
    host_game_info_ext.file_in_archive = false;
    host_game_info_ext.full_path = "/roms/Game (Europe).nes";
    host_game_info_ext.name = "Game (Europe)";
    game.data = nrom;
    game.size = build_region_image(nrom, sizeof nrom, 1u, 0u);
    CHECK_EQ_U64(game.size, sizeof nrom);
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    game.size = build_region_image(nrom, sizeof nrom, 1u, 2u);
    CHECK_EQ_U64(game.size, sizeof nrom);
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    /* An explicit option is never overridden by the name, and sends no message. */
    host_region = "NTSC";
    host_game_info_ext.full_path = "/roms/Game (Europe).nes";
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);

    host_region = "PAL";
    host_game_info_ext.full_path = "/roms/Game (USA).nes";
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);
    host_region = NULL;

    /* A European mapper 9 name now loads at PAL: 9/0 is in the PAL allowlist. */
    game.data = mmc2;
    game.size = mmc2_fixture_build_format(mmc2, sizeof mmc2, 0u, 0u);
    CHECK(game.size == MMC2_FIXTURE_CAP);
    if (game.size == MMC2_FIXTURE_CAP) {
        host_game_info_ext.full_path = "/roms/Game (Europe) MMC2.nes";
        reset_notice_counters();
        before = game_info_ext_queries;
        CHECK(p_load_game(&game));
        CHECK_EQ_U64(game_info_ext_queries, before + 1u);
        CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
        CHECK_EQ_U64(message_ext_calls, 0u);
        CHECK_EQ_U64(message_calls, 0u);
        CHECK_EQ_U64((uint64_t)log_calls, 0u);
    }

    /* A name-picked PAL that still cannot load runs NTSC after the retry, with one WARN
       notice. This NES 2.0 image declares "either" timing: PAL refuses submapper 4, Auto
       resolves the timing to NTSC and loads. */
    game.data = mmc3_sub4;
    game.size = build_mmc3_sub4(mmc3_sub4, sizeof mmc3_sub4);
    CHECK(game.size != 0u);
    if (game.size != 0u) {
        host_game_info_ext.full_path = "/roms/Game (Europe) MMC3 Sub4.nes";
        reset_notice_counters();
        before = game_info_ext_queries;
        CHECK(p_load_game(&game));
        CHECK_EQ_U64(game_info_ext_queries, before + 1u);
        CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
        CHECK_EQ_U64(message_ext_calls, 1u);
        CHECK_EQ_U64(message_calls, 0u);
        CHECK_EQ_U64(message_ext.level, RETRO_LOG_WARN);
        CHECK_EQ_U64(message_ext.target, RETRO_MESSAGE_TARGET_OSD);
        CHECK(strstr(message_text, notice) != NULL);
        CHECK(strstr(message_text, "cartridge refused") == NULL);
        CHECK_EQ_U64((uint64_t)log_calls, 1u);
        CHECK_EQ_U64((uint64_t)log_level, (uint64_t)RETRO_LOG_WARN);
        CHECK(strstr(log_message, notice) != NULL);
    }

    /* An explicit Region=PAL on the same image still fails with its own sentence and no
       notice. */
    if (game.size != 0u) {
        host_region = "PAL";
        reset_notice_counters();
        before = game_info_ext_queries;
        CHECK(!p_load_game(&game));
        CHECK_EQ_U64(game_info_ext_queries, before + 1u);
        CHECK_EQ_U64(message_ext_calls, 1u);
        CHECK_EQ_U64(message_ext.level, RETRO_LOG_ERROR);
        CHECK(strstr(message_text, "mapper 4 submapper 4 is not supported with PAL timing") !=
              NULL);
        CHECK(strstr(message_text, notice) == NULL);
        CHECK_EQ_U64((uint64_t)log_calls, 1u);
        host_region = NULL;
    }

    /* A name-picked PAL refused under both PAL and AUTO: the retry's refusal is reported and no
       fallback notice is sent. A four-screen image is refused regardless of region, so the
       surfaced reason is the retry's (AUTO) answer. */
    game.data = nrom;
    game.size = build_region_image(nrom, sizeof nrom, 0u, 0u);
    CHECK_EQ_U64(game.size, sizeof nrom);
    if (game.size == sizeof nrom) {
        nrom[6] |= 0x08u; /* four-screen */
        host_game_info_ext.full_path = "/roms/Game (Europe) Four Screen.nes";
        reset_notice_counters();
        before = game_info_ext_queries;
        CHECK(!p_load_game(&game));
        CHECK_EQ_U64(game_info_ext_queries, before + 1u);
        CHECK_EQ_U64(message_ext_calls, 1u);
        CHECK_EQ_U64(message_calls, 0u);
        CHECK_EQ_U64(message_ext.level, RETRO_LOG_ERROR);
        CHECK(strstr(message_text, "four-screen cartridges are not supported") != NULL);
        CHECK(strstr(message_text, notice) == NULL);
        CHECK_EQ_U64((uint64_t)log_calls, 1u);
        CHECK(strstr(log_message, "four-screen cartridges are not supported") != NULL);
        nrom[6] = (uint8_t)(nrom[6] & 0xF7u); /* clear the four-screen flag */
    }

    /* FC-GMK under Auto keeps its NTSC profile; the name is not consulted. */
    fc_gmk_fixture_make(fc_gmk);
    host_board = "fc-gmk";
    game.data = fc_gmk;
    game.size = sizeof fc_gmk;
    host_game_info_ext.full_path = "/roms/Game (Europe) FC-GMK.nes";
    reset_notice_counters();
    before = game_info_ext_queries;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(game_info_ext_queries, before + 1u);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(message_ext_calls, 0u);
    CHECK_EQ_U64(message_calls, 0u);
    CHECK_EQ_U64((uint64_t)log_calls, 0u);
    host_board = "default";

    host_game_info_ext_available = false;
    host_message_version = 0u;
    p_unload_game();
}

static void check_loaded_rates(unsigned region)
{
    struct retro_system_av_info av;
    p_get_system_av_info(&av);
    double expected = region == RETRO_REGION_PAL ? 322445.0 / 6448.0 : 39375000.0 / 655171.0;
    CHECK_EQ_U64(p_get_region(), region);
    CHECK(av.timing.fps > expected - 1e-9 && av.timing.fps < expected + 1e-9);
    CHECK(av.timing.sample_rate == 48000.0);
    check_aspect(av.geometry.aspect_ratio, region);
}

static void check_pal_pcm_delivery(nesturbator *direct, nesturbator_frame *io)
{
    CHECK_EQ_U64(nesturbator_reset(direct), NESTURBATOR_OK);
    p_reset();
    /* Soft reset preserves the accumulated sample fraction at the current frame number. */
    const uint64_t start = io->frame_number;
    uint64_t delivered = 0u;
    unsigned audible_frames = 0u;
    for (uint64_t n = start + 1u; n <= start + 120u; ++n) {
        uint64_t want = n * UINT64_C(48000) * UINT64_C(6448) / UINT64_C(322445);
        uint64_t previous = (n - 1u) * UINT64_C(48000) * UINT64_C(6448) / UINT64_C(322445);
        int before = batch_calls;
        batch_nonzero = 0;
        CHECK_EQ_U64(nesturbator_run_frame(direct, io), NESTURBATOR_OK);
        p_run();
        CHECK_EQ_U64(batch_calls, before + 1);
        CHECK_EQ_U64(batch_frames, want - previous);
        CHECK_EQ_U64(batch_frames, io->audio_count);
        if (batch_frames == io->audio_count && batch_frames <= AUDIO_CAPTURE_CAPACITY) {
            for (size_t i = 0u; i < batch_frames; ++i) {
                CHECK_EQ_HEX((uint16_t)batch_samples[i * 2u], (uint16_t)io->audio[i]);
                CHECK_EQ_HEX((uint16_t)batch_samples[i * 2u + 1u], (uint16_t)io->audio[i]);
            }
        }
        audible_frames += batch_nonzero != 0;
        delivered += batch_frames;
    }
    CHECK_EQ_U64(delivered,
                 (start + 120u) * 48000u * 6448u / 322445u - start * 48000u * 6448u / 322445u);
    CHECK(audible_frames > 100u);
    check_loaded_rates(RETRO_REGION_PAL);
}

static void check_regional_picture(const char *runner, const char *rom_path, const char *ppm_path)
{
    static const uint8_t masks[] = {0u, 0u, 0x20u, 0x40u, 0x80u};
    static const uint16_t native_indices[] = {0x16u, 0x16u, 0x56u, 0x96u, 0x116u};
    static const uint32_t colors[] = {0xba3100u, 0x932824u, 0x8e1914u, 0x6f2304u, 0x75172eu};
    static uint8_t image[16u + INES_PRG_BANK + INES_CHR_BANK];
    static uint16_t native[W * H];
    static int16_t mono[1024];
    /* Wait for two vblanks, set the backdrop to $16 and restore a non-palette VRAM address.
       Start an audible pulse and loop; the host's test changes only the raw PPUMASK operand. */
    uint8_t program[] = {
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu, 0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu, 0xa9u, 0x3fu, 0x8du,
        0x06u, 0x20u, 0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa9u, 0x16u, 0x8du, 0x07u, 0x20u, 0xa9u,
        0x20u, 0x8du, 0x06u, 0x20u, 0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa9u, 0x00u, 0x8du, 0x01u,
        0x20u, 0xa9u, 0x01u, 0x8du, 0x15u, 0x40u, 0xa9u, 0xbfu, 0x8du, 0x00u, 0x40u, 0xa9u, 0x08u,
        0x8du, 0x02u, 0x40u, 0xa9u, 0x00u, 0x8du, 0x03u, 0x40u, 0x4cu, 0x3cu, 0x80u};
    struct ines_spec spec = {0};
    spec.nes2 = 1u;
    spec.prg_16k = 1u;
    spec.chr_8k = 1u;
    spec.reset_vector = 0x8000u;
    spec.prg_code = program;
    spec.prg_code_len = sizeof program;
    nesturbator_config cfg = {0};
    cfg.size = (uint32_t)sizeof cfg;
    cfg.abi = NESTURBATOR_ABI_VERSION;
    nesturbator *direct = NULL;
    CHECK_EQ_U64(nesturbator_create(&cfg, &direct), NESTURBATOR_OK);
    if (direct == NULL)
        return;
    nesturbator_frame io = {0};
    io.size = (uint32_t)sizeof io;
    io.video = native;
    io.video_pitch = W;
    io.audio = mono;
    io.audio_capacity = sizeof mono / sizeof mono[0];
    struct retro_game_info game = {0};
    game.data = image;
    host_region = NULL;
    p_set_audio_sample_batch(batch);
    for (unsigned mode = 0u; mode < sizeof masks / sizeof masks[0]; ++mode) {
        program[36] = masks[mode];
        game.size = ines_build(image, sizeof image, &spec);
        CHECK_EQ_U64(game.size, sizeof image);
        image[12] = (uint8_t)(mode != 0u);
        CHECK(p_load_game(&game));
        check_loaded_rates(mode == 0u ? RETRO_REGION_NTSC : RETRO_REGION_PAL);
        CHECK_EQ_U64(nesturbator_load_cartridge_region(direct, image, sizeof image,
                                                       NESTURBATOR_REGION_PREFERENCE_AUTO),
                     NESTURBATOR_OK);
        for (unsigned n = 0u; n < 5u; ++n) {
            p_run();
            CHECK_EQ_U64(nesturbator_run_frame(direct, &io), NESTURBATOR_OK);
        }
        /* Mode 0 is NTSC and keeps the backdrop everywhere. The PAL modes blank
           row 0 and the two outer pixels of every line to palette entry 0x0F,
           independent of the backdrop; the rest stays the backdrop. */
        unsigned mismatches = 0u;
        for (uint32_t y = 0u; y < H; ++y) {
            for (uint32_t x = 0u; x < W; ++x) {
                const size_t px = (size_t)y * W + x;
                const int border = mode != 0u && (y == 0u || x < 2u || x >= W - 2u);
                const uint16_t want_native = border ? 0x0Fu : native_indices[mode];
                const uint32_t want_color = border ? 0x000000u : colors[mode];
                if (native[px] != want_native || frame[px] != want_color) {
                    if (mismatches < 4u) {
                        CHECK_EQ_HEX(native[px], want_native);
                        CHECK_EQ_HEX(frame[px], want_color);
                    }
                    mismatches++;
                }
            }
        }
        CHECK_EQ_U64(mismatches, 0u);

        FILE *file = fopen(rom_path, "wb");
        CHECK(file != NULL);
        if (file == NULL)
            break;
        CHECK(fwrite(image, 1u, sizeof image, file) == sizeof image);
        CHECK(fclose(file) == 0);
        char dump[4096], report[4096], without_report[4096];
        snprintf(dump, sizeof dump, "5:%s", ppm_path);
        snprintf(report, sizeof report, "%s.info", rom_path);
        snprintf(without_report, sizeof without_report, "%s.plain", rom_path);
        const char *const command[] = {runner,   "--frames",     "5",  "--rom",        rom_path,
                                       "--info", "--dump-frame", dump, "--hash-frame", "5",
                                       NULL};
        const char *const plain[] = {runner,   "--frames",     "5", "--rom",
                                     rom_path, "--hash-frame", "5", NULL};
        CHECK_EQ_U64(test_process_status(command, report), 0u);
        CHECK(frame_equals_ppm(ppm_path));
        CHECK_EQ_U64(test_process_status(plain, without_report), 0u);
        const char *line =
            mode == 0u
                ? "info region=ntsc fps=39375000/655171 sample_rate=48000/1 source=header mapper=0 "
                  "submapper=0"
                : "info region=pal fps=322445/6448 sample_rate=48000/1 source=header mapper=0 "
                  "submapper=0";
        uint8_t *with = NULL, *without = NULL;
        size_t with_size = 0u, without_size = 0u, prefix = strlen(line);
        CHECK(read_file(report, &with, &with_size));
        CHECK(read_file(without_report, &without, &without_size));
        if (with != NULL && without != NULL && with_size > prefix) {
            CHECK(memcmp(with, line, prefix) == 0);
            if (with[prefix] == '\r')
                prefix++;
            CHECK(prefix < with_size && with[prefix] == '\n');
            prefix++;
            CHECK(prefix <= with_size && without_size > 0u && with_size - prefix == without_size &&
                  memcmp(with + prefix, without, without_size) == 0);
        } else {
            CHECK(false);
        }
        free(with);
        free(without);
        CHECK(remove(report) == 0);
        CHECK(remove(without_report) == 0);
    }
    if (nesturbator_get_region(direct) == NESTURBATOR_REGION_PAL)
        check_pal_pcm_delivery(direct, &io);
    nesturbator_destroy(direct);
    p_unload_game();
}

int main(int argc, char **argv)
{
    struct retro_system_info sys;
    struct retro_system_av_info av;
    struct retro_game_info dummy;
    static unsigned char dummy_bytes[16u + 16384u + 8192u];
    static unsigned char jam_base[16u + 16384u + 8192u];
    static uint32_t first_content_frame[W * H];
    double fps_diff;
    const char *fixture_argv_path = getenv("NESTURBATOR_FIXTURE_ARGV_CAPTURE");

    if (fixture_argv_path != NULL) {
        return fixture_argv_capture(argc, argv, fixture_argv_path);
    }
    if (argc == 2 && strcmp(argv[1], "--fixture-role-selftest") == 0) {
        return fixture_role_selftest();
    }
    if (argc == 5 && strcmp(argv[1], "--mmc2-parity") == 0) {
        return mmc2_parity(argv[2], argv[3], argv[4]);
    }
    if (argc == 3 && strcmp(argv[1], "--refusal") == 0) {
        return refusal_mode(argv[2]);
    }
    if (argc == 4 && strcmp(argv[1], "--cheats") == 0) {
        return cheats_mode(argv[2], argv[3]);
    }
    if (argc == 3 && strcmp(argv[1], "--fc-gmk") == 0) {
        /* Keep one module loaded across both init/deinit cycles. Reloading the
           same dylib can register its globals twice under macOS ASan. */
        CHECK(module_open(argv[2]));
        if (module == NULL)
            CHECK_DONE();
        resolve_all();
        CHECK_EQ_U64(missing, 0u);
        if (missing == 0) {
            fc_gmk_option_cycle(2u);
            fc_gmk_option_cycle(1u);
        }
        module_close();
        printf("libretro.fc_gmk_fixture: options=v2+legacy fixture=NTSC-format13 reset=snapshot\n");
        CHECK_DONE();
    }
    if (argc >= 6 && strcmp(argv[1], "--rom-parity") == 0) {
        return rom_parity(argc, argv);
    }
    if (argc >= 2 && strcmp(argv[1], "--serialize") == 0) {
        return serialize_mode(argc, argv);
    }
    if (argc >= 2 && strcmp(argv[1], "--runahead") == 0) {
        return runahead_mode(argc, argv);
    }
    if (argc != 6) {
        fprintf(stderr, "usage: libretro.host --rom-parity <module> <rom> <frames> <ppm> "
                        "[--movie FILE] [--testcard PPM] [--region auto|ntsc|pal] "
                        "[--sav-in FILE] [--sav-expect FILE]\n"
                        "       libretro.host --mmc2-parity <module> <runner> <workdir>\n"
                        "       libretro.host --fc-gmk <module>\n"
                        "       libretro.host --cheats <module> <workdir>\n"
                        "       libretro.host --refusal <module>\n"
                        "       libretro.host --fixture-role-selftest\n"
                        "       libretro.host --serialize <module> <rom>...\n"
                        "       libretro.host --runahead <module> [--short] <rom>...\n"
                        "       libretro.host <module> <testframe.ppm> <content.ppm> <runner> "
                        "<generated.nes>\n");
        return 2;
    }
    if (!module_open(argv[1])) {
        fprintf(stderr, "cannot load %s\n", argv[1]);
        return 1;
    }
    resolve_all();
    CHECK_EQ_U64(missing, 0);
    if (missing != 0) {
        module_close();
        CHECK_DONE();
    }

    CHECK_EQ_U64(p_api_version(), RETRO_API_VERSION);
    CHECK_EQ_U64(RETRO_API_VERSION, 1);

    p_set_environment(env);
    CHECK_EQ_U64(no_game_calls, 1);
    CHECK_EQ_U64(no_game_value, 1);

    p_init();

    memset(&sys, 0, sizeof sys);
    p_get_system_info(&sys);
    CHECK(sys.library_name != NULL && strcmp(sys.library_name, "nesturbator") == 0);
    CHECK(sys.valid_extensions != NULL && strcmp(sys.valid_extensions, "nes") == 0);
    CHECK(!sys.need_fullpath);

    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);

    /* Task 1: an owned synthetic mapper-0 image must load through libretro. */
    memset(dummy_bytes, 0, sizeof dummy_bytes);
    dummy_bytes[0] = 'N';
    dummy_bytes[1] = 'E';
    dummy_bytes[2] = 'S';
    dummy_bytes[3] = 0x1a;
    dummy_bytes[4] = 1;
    dummy_bytes[5] = 1;
    {
        static const unsigned char program[] = {
            0xa9, 0x3f, 0x8d, 0x06, 0x20, 0xa9, 0x00, 0x8d, 0x06, 0x20, 0xa9, 0x0f, 0x8d, 0x07,
            0x20, 0xa9, 0x16, 0x8d, 0x07, 0x20, 0xa9, 0x27, 0x8d, 0x07, 0x20, 0xa9, 0x30, 0x8d,
            0x07, 0x20, 0xa9, 0x20, 0x8d, 0x06, 0x20, 0xa9, 0x00, 0x8d, 0x06, 0x20, 0xa9, 0x01,
            0x8d, 0x07, 0x20, 0xa9, 0x0a, 0x8d, 0x01, 0x20, 0x4c, 0x32, 0x80};
        memcpy(dummy_bytes + 16u, program, sizeof program);
        memset(dummy_bytes + 16u + 16384u + 16u, 0xff, 8u);
    }
    dummy_bytes[16u + 0x3ffau] = 0x00;
    dummy_bytes[16u + 0x3ffbu] = 0x80;
    dummy_bytes[16u + 0x3ffcu] = 0x00;
    dummy_bytes[16u + 0x3ffdu] = 0x80;
    dummy_bytes[16u + 0x3ffeu] = 0x00;
    dummy_bytes[16u + 0x3fffu] = 0x80;
    memcpy(jam_base, dummy_bytes, sizeof jam_base);
    check_core_timing_and_jam(dummy_bytes, sizeof dummy_bytes);
    check_ppu_frame_edges(dummy_bytes, sizeof dummy_bytes);
    memset(&dummy, 0, sizeof dummy);
    dummy.data = dummy_bytes;
    dummy.size = sizeof dummy_bytes;
    CHECK(p_load_game(&dummy));
    {
        FILE *rom = fopen(argv[5], "wb");
        CHECK(rom != NULL);
        if (rom != NULL) {
            CHECK(fwrite(dummy_bytes, 1, sizeof dummy_bytes, rom) == sizeof dummy_bytes);
            fclose(rom);
        }
        {
            char frame_argument[4096];
            const char *const command[] = {argv[4],        "--frames",     "1", "--rom", argv[5],
                                           "--dump-frame", frame_argument, NULL};
            CHECK(snprintf(frame_argument, sizeof frame_argument, "1:%s", argv[3]) > 0);
            CHECK_EQ_U64(test_process_run(command, NULL), 0);
        }
    }
    p_run();
    CHECK_EQ_U64(video_calls, 1);
    compare_with_ppm(argv[3]);
    CHECK(frame[0] != frame[W + 8u]);
    /* The generated cartridge writes its nametable during the first frame;
       compare steady-state frames after that startup write has completed. */
    p_run();
    CHECK_EQ_U64(video_calls, 2);
    memcpy(first_content_frame, frame, sizeof frame);
    p_run();
    CHECK_EQ_U64(video_calls, 3);
    CHECK(memcmp(frame, first_content_frame, sizeof frame) == 0);
    p_unload_game();
    check_input_frame_parity(dummy_bytes, sizeof dummy_bytes, argv[4], argv[5], argv[3]);
    check_ines_builder();
    check_trainer_frame_parity(argv[4], argv[5], argv[3]);
    check_reset_frame_parity();
    check_test_card_reset();
    check_save_memory();
    check_region_controls(argv[4], argv[5]);
    check_region_name_detection();
    check_regional_picture(argv[4], argv[5], argv[3]);
    check_lifecycle_reuse();
    check_unload_then_no_content(argv[2]);
    check_unload_edges();
    check_jam_presentation(jam_base, sizeof jam_base);
    check_sound_frame_parity(dummy_bytes, sizeof dummy_bytes);
    video_calls = 0;
    sample_calls = 0;
    batch_calls = 0;
    batch_frames = 0;
    batch_nonzero = 0;

    /* No content remains supported: the test card, in XRGB8888. */
    pixel_format_calls = 0;
    {
        unsigned sent = descriptor_calls;
        CHECK(p_load_game(NULL));
        check_descriptors(sent);
    }
    CHECK_EQ_U64(pixel_format_calls, 1);
    CHECK_EQ_U64(pixel_format, RETRO_PIXEL_FORMAT_XRGB8888);

    memset(&av, 0, sizeof av);
    p_get_system_av_info(&av);
    CHECK_EQ_U64(av.geometry.base_width, 256);
    CHECK_EQ_U64(av.geometry.base_height, 240);
    CHECK_EQ_U64(av.geometry.max_width, 256);
    CHECK_EQ_U64(av.geometry.max_height, 240);
    check_aspect(av.geometry.aspect_ratio, RETRO_REGION_NTSC);
    fps_diff = av.timing.fps - 39375000.0 / 655171.0;
    CHECK(fps_diff < 1e-9 && fps_diff > -1e-9);
    CHECK(av.timing.sample_rate == 48000.0);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);

    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    p_run();
    CHECK_EQ_U64(video_calls, 1);
    CHECK_EQ_U64(video_width, 256);
    CHECK_EQ_U64(video_height, 240);
    CHECK(video_pitch >= 1024u);
    CHECK(poll_calls >= 1);
    CHECK_EQ_U64(sample_calls, 0);
    CHECK_EQ_U64(batch_calls, 1);
    CHECK_EQ_U64(batch_frames, 798);
    CHECK_EQ_U64(batch_nonzero, 0);

    /* D-05: four pixels from src/palette_ntsc.c, written out here. */
    CHECK_EQ_HEX(frame[0 * W + 0] & 0xFFFFFFu, 0xFFFFFF);    /* native $30 */
    CHECK_EQ_HEX(frame[18 * W + 100] & 0xFFFFFFu, 0xBA3100); /* native $16 */
    CHECK_EQ_HEX(frame[46 * W + 100] & 0xFFFFFFu, 0xBC2700); /* native $56 */
    CHECK_EQ_HEX(frame[10 * W + 213] & 0xFFFFFFu, 0x000000); /* native $0D */

    /* FRAME-04: the same frame the runner writes. */
    compare_with_ppm(argv[2]);

    p_unload_game();
    p_deinit();
    module_close();
    CHECK_DONE();
}
