/* The libretro adapter: the 25 entry points of libretro.h, written as a thin
 * client of nesturbator.h. "Lnnn" is a line of the vendored libretro.h
 * (RetroArch v1.22.2, see PROVENANCE.md).
 *
 * One instance lives from retro_init to retro_deinit; retro_load_game and
 * retro_unload_game call nesturbator_unload_cartridge.
 *
 * Without content the core shows its built-in test card; cartridge content is
 * copied into the instance before the frontend's buffer expires; nesturbator.h
 * lists the supported boards. */
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "convert.h"
#include "libretro.h"
#include "nesturbator.h"
#include "region.h"
#include "reject.h"

#define NT_WIDTH 256u
#define NT_HEIGHT 240u
#define NT_PIXELS (NT_WIDTH * NT_HEIGHT)
/* A frame yields 798 or 799 samples (nesturbator.h); 1024 leaves room. */
#define NT_AUDIO_CAPACITY 1024u

#define NT_STR_(x) #x
#define NT_STR(x) NT_STR_(x)
#define NT_VERSION                                                                                 \
    NT_STR(NESTURBATOR_VERSION_MAJOR)                                                              \
    "." NT_STR(NESTURBATOR_VERSION_MINOR) "." NT_STR(NESTURBATOR_VERSION_PATCH)

/* All adapter state. A frontend may keep the module loaded between sessions,
   so retro_deinit returns every one of these to its initial value (L7594). */
static retro_environment_t env_cb;
static retro_video_refresh_t video_cb;
static retro_audio_sample_t audio_cb;
static retro_audio_sample_batch_t audio_batch_cb;
static retro_input_poll_t input_poll_cb;
static retro_input_state_t input_state_cb;
static nesturbator *inst;
static uint8_t *save_data;
static size_t save_size;
static uint32_t palette[512];
static uint16_t video[NT_PIXELS];
static uint32_t xrgb[NT_PIXELS];
/* Never written: the black frame sent when the cache does not apply, so that showing black does
   not destroy the cached picture (a later load may return to its timeline). */
static const uint32_t blank[NT_PIXELS] = {0};
static bool completed_frame_valid;
static int16_t mono[NT_AUDIO_CAPACITY];
static int16_t stereo[NT_AUDIO_CAPACITY * 2u];

/* Game Genie slots, one per frontend index. The frontend may set indices in
   any order, so the compact table handed to the core is rebuilt in ascending
   index order: the first matching index wins. A slot is host configuration
   and never enters the native save state. */
static nesturbator_cheat cheat_slot[NESTURBATOR_CHEAT_MAX];
static uint8_t cheat_slot_valid[NESTURBATOR_CHEAT_MAX];
static retro_log_printf_t log_cb;

/* The presentation cache and its identity. JAM leaves the native frame buffers unspecified, so
   only this adapter-owned converted frame may be repeated, and it is shown only when it belongs
   to the running timeline. None of this is written into the native save state.

   D-16 narrows Phase 18 D-10, which dropped the cache on every successful load. Run-ahead loads a
   state on every tick, so that rule showed black instead of a frozen picture once the real
   timeline reached a JAM. The cache now carries a tag: the frame_number of the frame that filled
   it (cached_frame_number) and a timeline generation (cached_timeline). It is shown on STOP_JAM
   only when the tag equals the adapter-tracked frame_number (current_frame_number, from
   io.frame_number after each run and from state bytes 32-39 after each load) and the instance is
   on the cache's generation (timeline).

   The D-16 amendment of 2026-10-25 adds the generation, because a frame number alone cannot tell
   a state from a diverged timeline (rewind, or another save slot, with different input) from the
   one the cache was drawn on. A successful load keeps the generation only when the loaded state's
   CRC (header bytes 28-31) equals the CRC of the state the cached frame produced
   (cached_state_crc) or of the jammed state reached from it (jam_state_crc); any other state
   moves to a new generation. The CRC is recorded when a frame is converted, not only in
   retro_serialize: with RetroArch's second-instance run-ahead the instance that shows the picture
   never serializes. The cost is one nesturbator_save_state into scratch per converted frame.

   Accepted residual (D-16 amendment): when a mispredicted input leads the real timeline into a
   JAM on the first real frame after a load, the frozen real frame was never retained, so the
   cache belongs to another generation and STOP_JAM shows black. Black is the safe direction:
   the adapter never shows another timeline's picture. */
static uint64_t cached_frame_number;
static uint64_t current_frame_number;
static uint32_t timeline;
static uint32_t cached_timeline;
static uint32_t cached_state_crc;
static uint32_t jam_state_crc;
static bool jam_state_crc_valid;
static uint8_t *scratch;
static size_t scratch_size;

#define NT_STATE_CRC_OFFSET 28u
#define NT_STATE_FRAME_OFFSET 32u

static uint32_t read_le32(const uint8_t *b)
{
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

static uint64_t read_le64(const uint8_t *b)
{
    return (uint64_t)read_le32(b) | ((uint64_t)read_le32(b + 4u) << 32);
}

/* Reset, load_game, unload, init and deinit start a new session. */
static void invalidate_presentation(void)
{
    completed_frame_valid = false;
    cached_frame_number = 0u;
    current_frame_number = 0u;
    timeline = 0u;
    cached_timeline = 0u;
    cached_state_crc = 0u;
    jam_state_crc = 0u;
    jam_state_crc_valid = false;
}

static void free_scratch(void)
{
    free(scratch);
    scratch = NULL;
    scratch_size = 0u;
}

static bool cache_is_current(void)
{
    return completed_frame_valid && cached_frame_number == current_frame_number &&
           cached_timeline == timeline;
}

/* Saves the running state into scratch and returns its CRC field. False without scratch (the
   test card has no state) or when the save fails. */
static bool scratch_state_crc(uint32_t *crc)
{
    if (scratch == NULL || nesturbator_save_state(inst, scratch, scratch_size) != NESTURBATOR_OK) {
        return false;
    }
    *crc = read_le32(scratch + NT_STATE_CRC_OFFSET);
    return true;
}

#define NT_REGION_OPTION_KEY "nesturbator_region"
#define NT_BOARD_OPTION_KEY "nesturbator_board"

static struct retro_core_option_v2_definition core_definitions[] = {
    {.key = NT_REGION_OPTION_KEY,
     .desc = "Region preference",
     .info = "Applied when content loads. Conflicting NES 2.0 region metadata is refused.",
     .values = {{.value = "Auto"}, {.value = "NTSC"}, {.value = "PAL"}},
     .default_value = "Auto"},
    {.key = NT_BOARD_OPTION_KEY,
     .desc = "Cartridge board",
     .info = "Applied when content loads. FC-GMK selects the bounded NTSC mapper 69 profile.",
     .values = {{.value = "default", .label = "Default"}, {.value = "fc-gmk", .label = "FC-GMK"}},
     .default_value = "default"},
    {0}};
static struct retro_core_options_v2 core_options = {NULL, core_definitions};
static struct retro_variable core_variables[] = {
    {NT_REGION_OPTION_KEY, "Region preference; Auto|NTSC|PAL"},
    {NT_BOARD_OPTION_KEY, "Cartridge board; default|fc-gmk"},
    {NULL, NULL}};

static void register_core_options(void)
{
    unsigned version = 0u;
    if (env_cb(RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION, &version) && version >= 2u &&
        env_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2, &core_options))
        return;
    (void)env_cb(RETRO_ENVIRONMENT_SET_VARIABLES, core_variables);
}

static enum nesturbator_region_preference load_region_preference(void)
{
    struct retro_variable variable = {NT_REGION_OPTION_KEY, NULL};
    if (env_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &variable) && variable.value != NULL) {
        if (strcmp(variable.value, "NTSC") == 0)
            return NESTURBATOR_REGION_PREFERENCE_NTSC;
        if (strcmp(variable.value, "PAL") == 0)
            return NESTURBATOR_REGION_PREFERENCE_PAL;
    }
    return NESTURBATOR_REGION_PREFERENCE_AUTO;
}

static enum nesturbator_board load_board_preference(void)
{
    struct retro_variable variable = {NT_BOARD_OPTION_KEY, NULL};
    if (env_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &variable) && variable.value != NULL &&
        strcmp(variable.value, "fc-gmk") == 0)
        return NESTURBATOR_BOARD_FC_GMK;
    return NESTURBATOR_BOARD_DEFAULT;
}

/* L7511: called before retro_init. Declaring no-game support (18, L1051)
   makes the frontend call retro_load_game(NULL) (L1040-1051). The log
   interface is queried once here and stored for refused cheat codes; a
   frontend that provides none leaves log_cb NULL and the adapter stays
   silent (L4030-4089). */
void retro_set_environment(retro_environment_t cb)
{
    bool no_game = true;
    struct retro_log_callback log;

    env_cb = cb;
    if (cb != NULL) {
        (void)cb(RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME, &no_game);
        register_core_options();
        memset(&log, 0, sizeof log);
        if (cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log)) {
            log_cb = log.log;
        }
    }
}

void retro_set_video_refresh(retro_video_refresh_t cb)
{
    video_cb = cb;
}
/* L7453: the frontend may provide either audio callback; retro_run prefers
   the batch callback when both are registered. */
void retro_set_audio_sample(retro_audio_sample_t cb)
{
    audio_cb = cb;
}
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb)
{
    audio_batch_cb = cb;
}
void retro_set_input_poll(retro_input_poll_t cb)
{
    input_poll_cb = cb;
}
void retro_set_input_state(retro_input_state_t cb)
{
    input_state_cb = cb;
}

/* L7580: one instance lives from here to retro_deinit. A failed create leaves
   inst NULL and retro_load_game then returns false. */
static nesturbator *create_machine(void)
{
    nesturbator_config cfg = NESTURBATOR_CONFIG_INIT;
    nesturbator *machine = NULL;
    if (nesturbator_create(&cfg, &machine) != NESTURBATOR_OK)
        return NULL;
    return machine;
}

void retro_init(void)
{
    invalidate_presentation();
    free_scratch();
    nesturbator_destroy(inst);
    inst = NULL;
    /* A new instance has an empty table; stale slots from an earlier session
       must not reappear through the next rebuild. */
    memset(cheat_slot, 0, sizeof cheat_slot);
    memset(cheat_slot_valid, 0, sizeof cheat_slot_valid);
    inst = create_machine();
}

/* L7594: reset every global; the module may be used again. */
void retro_deinit(void)
{
    nesturbator_destroy(inst);
    inst = NULL;
    free_scratch();
    save_data = NULL;
    save_size = 0u;
    env_cb = NULL;
    video_cb = NULL;
    audio_cb = NULL;
    audio_batch_cb = NULL;
    input_poll_cb = NULL;
    input_state_cb = NULL;
    log_cb = NULL;
    memset(cheat_slot, 0, sizeof cheat_slot);
    memset(cheat_slot_valid, 0, sizeof cheat_slot_valid);
    memset(palette, 0, sizeof palette);
    memset(video, 0, sizeof video);
    invalidate_presentation();
    memset(mono, 0, sizeof mono);
    memset(stereo, 0, sizeof stereo);
}

unsigned retro_api_version(void)
{
    return RETRO_API_VERSION;
}

/* L7627: static strings. need_fullpath false lets the frontend load, unzip
   and patch the content (L6008). */
void retro_get_system_info(struct retro_system_info *info)
{
    if (info == NULL) {
        return;
    }
    memset(info, 0, sizeof *info);
    info->library_name = "nesturbator";
    info->library_version = NT_VERSION;
    info->valid_extensions = "nes";
    info->need_fullpath = false;
    info->block_extract = false;
}

/* L7642, L6247-6305: geometry and timing. The rates are exact fractions in
   the core; dividing them here and the two aspect ratios are the only floating
   point, and it stays in the adapter. aspect_ratio is the shape of the whole
   256x240 picture on a TV: the pixel aspect, 8:7 for NTSC and 2950000:2128137
   for PAL (https://www.nesdev.org/wiki/Overscan), times 256/240. The region
   changes only at load, so no geometry update is needed later. */
void retro_get_system_av_info(struct retro_system_av_info *info)
{
    nesturbator_info ni;
    if (info == NULL) {
        return;
    }
    memset(info, 0, sizeof *info);
    memset(&ni, 0, sizeof ni);
    ni.size = (uint32_t)sizeof ni;
    nesturbator_get_info(inst, &ni);
    info->geometry.base_width = NT_WIDTH;
    info->geometry.base_height = NT_HEIGHT;
    info->geometry.max_width = NT_WIDTH;
    info->geometry.max_height = NT_HEIGHT;
    info->geometry.aspect_ratio = nesturbator_get_region(inst) == NESTURBATOR_REGION_PAL
                                      ? (float)(9440000.0 / 6384411.0)
                                      : (float)(128.0 / 105.0);
    if (ni.fps_den != 0u) {
        info->timing.fps = (double)ni.fps_num / (double)ni.fps_den;
    }
    if (ni.sample_rate_den != 0u) {
        info->timing.sample_rate = (double)ni.sample_rate_num / (double)ni.sample_rate_den;
    }
}

void retro_set_controller_port_device(unsigned port, unsigned device)
{
    (void)port;
    (void)device;
}

/* libretro.h's retro_reset "Resets the current game": the console's Reset button. The core runs
   its soft reset, which keeps CPU RAM and cartridge RAM, and never unloads or recreates the
   instance. A test-card instance has nothing to reset; the core returns OK and changes nothing.
   The status is dropped because libretro's reset returns void. */
void retro_reset(void)
{
    if (inst != NULL && nesturbator_reset(inst) == NESTURBATOR_OK) {
        invalidate_presentation();
    }
}

/* L7694: one frame. Input is polled once (L7685), the video callback is
   called once with XRGB8888 rows of 1024 bytes, and mono samples are
   duplicated into left/right pairs. Prefer the batch callback (L7465); use
   the per-sample callback only when no batch callback is registered (L7453).
   A JAM still polls input and sends the cached converted frame when it belongs to the running
   timeline (see the presentation cache above), or black; it sends no audio and does not reset
   the instance. Other failed frames send no video or audio. */
void retro_run(void)
{
    nesturbator_frame io;
    nesturbator_input input;
    nesturbator_status status;
    uint32_t i;

    if (input_poll_cb != NULL) {
        input_poll_cb();
    }
    if (inst == NULL) {
        return;
    }
    memset(&input, 0, sizeof input);
    input.size = (uint32_t)sizeof input;
    for (unsigned port = 0; port < 2u; port++) {
        static const unsigned ids[8] = {
            RETRO_DEVICE_ID_JOYPAD_A,      RETRO_DEVICE_ID_JOYPAD_B,
            RETRO_DEVICE_ID_JOYPAD_SELECT, RETRO_DEVICE_ID_JOYPAD_START,
            RETRO_DEVICE_ID_JOYPAD_UP,     RETRO_DEVICE_ID_JOYPAD_DOWN,
            RETRO_DEVICE_ID_JOYPAD_LEFT,   RETRO_DEVICE_ID_JOYPAD_RIGHT};
        for (unsigned button = 0; button < 8u; button++) {
            if (input_state_cb != NULL &&
                input_state_cb(port, RETRO_DEVICE_JOYPAD, 0u, ids[button]) != 0) {
                input.buttons[port] |= (uint8_t)(1u << button);
            }
        }
    }
    (void)nesturbator_set_input(inst, &input);
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = video;
    io.video_pitch = NT_WIDTH;
    io.audio = mono;
    io.audio_capacity = NT_AUDIO_CAPACITY;
    status = nesturbator_run_frame(inst, &io);
    if (status == NESTURBATOR_STOP_JAM) {
        const bool show_cache = cache_is_current();
        uint32_t crc;

        /* The jammed state reached from the cached frame stays on its timeline when loaded. */
        if (show_cache && scratch_state_crc(&crc)) {
            jam_state_crc = crc;
            jam_state_crc_valid = true;
        }
        if (video_cb != NULL) {
            video_cb(show_cache ? xrgb : blank, NT_WIDTH, NT_HEIGHT,
                     (size_t)NT_WIDTH * sizeof xrgb[0]);
        }
        return;
    }
    if (status != NESTURBATOR_OK) {
        return;
    }
    /* D-15: the runner's conversion loop. */
    nesturbator_host_convert(palette, video, NT_WIDTH, xrgb, NT_WIDTH);
    current_frame_number = io.frame_number;
    cached_frame_number = io.frame_number;
    cached_timeline = timeline;
    jam_state_crc_valid = false;
    completed_frame_valid = scratch == NULL || scratch_state_crc(&cached_state_crc);
    if (video_cb != NULL) {
        video_cb(xrgb, NT_WIDTH, NT_HEIGHT, (size_t)NT_WIDTH * sizeof xrgb[0]);
    }
    for (i = 0; i < io.audio_count; i++) {
        stereo[2u * i] = mono[i];
        stereo[2u * i + 1u] = mono[i];
    }
    if (audio_batch_cb != NULL) {
        (void)audio_batch_cb(stereo, io.audio_count);
    } else if (audio_cb != NULL) {
        for (i = 0; i < io.audio_count; i++) {
            audio_cb(stereo[2u * i], stereo[2u * i + 1u]);
        }
    }
}

/* L7707 retro_serialize_size, followed by retro_serialize and retro_unserialize. The state is
   the library's fixed-size, platform-independent save state (nesturbator.h, "Save states"), so
   the three entry points only translate its status codes to the size and bool the frontend
   expects. The size is 0 with no content and for the test card, because neither has a
   cartridge to save; with content it is constant for the loaded board. Only the exact size
   loads, and a refused load leaves the running game unchanged. The core sets no serialization
   quirks and ignores the savestate context and the audio/video enable flags, so the bytes are
   the same whichever the frontend reports. The same bytes serve RetroArch's rewind and its
   single-instance run-ahead (save, run ahead, load every frame); because the savestate context
   is ignored, run-ahead's second instance, rollback netplay and every other context get them
   too. The format is fixed little-endian and byte-identical on every platform, while
   libretro.h L5695-5707 asks the rollback-netplay context for big-endian integers, and netplay
   has no end-to-end test here. inst is NULL before retro_init, which both library calls
   accept. */
size_t retro_serialize_size(void)
{
    return nesturbator_state_size(inst);
}

bool retro_serialize(void *data, size_t len)
{
    return nesturbator_save_state(inst, data, len) == NESTURBATOR_OK;
}

bool retro_unserialize(const void *data, size_t len)
{
    const uint8_t *b = (const uint8_t *)data;
    uint32_t crc;

    if (nesturbator_load_state(inst, data, len) != NESTURBATOR_OK) {
        return false;
    }
    /* A load that returned OK has validated len as the state size, so the header is present. */
    current_frame_number = read_le64(b + NT_STATE_FRAME_OFFSET);
    crc = read_le32(b + NT_STATE_CRC_OFFSET);
    if (crc == cached_state_crc || (jam_state_crc_valid && crc == jam_state_crc)) {
        timeline = cached_timeline;
    } else {
        timeline = cached_timeline + 1u;
    }
    return true;
}

/* Game Genie text decoding. The adapter owns parsing; the core owns
   substitution. The alphabet and bit shuffle are the documented Game Genie
   encoding (NESdev "Game Genie" and nesgg.txt): letters map to nibbles, the
   address is $8000 plus a shuffle of the code nibbles, the value comes from
   n0/n1 and n5 or n7, and an eight-letter code adds a compare byte from
   n5/n6/n7. */
static const char GG_ALPHABET[] = "APZLGITYEOXUKSVN";

/* Nibble for a letter, or -1. ASCII letters are uppercased first. */
static int gg_nibble(char c)
{
    const char *p;

    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }
    p = strchr(GG_ALPHABET, c);
    return p != NULL ? (int)(p - GG_ALPHABET) : -1;
}

static int gg_isspace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

/* Decodes one 6- or 8-letter code into out. Surrounding ASCII whitespace is
   trimmed and letters are case-insensitive. Returns 1 on success and 0 for
   any other length or a character outside the alphabet. */
static int gg_decode(const char *code, nesturbator_cheat *out)
{
    unsigned n[8];
    const char *start;
    const char *end;
    size_t len;
    size_t i;

    if (code == NULL) {
        return 0;
    }
    start = code;
    while (gg_isspace(*start)) {
        start++;
    }
    end = start + strlen(start);
    while (end > start && gg_isspace(end[-1])) {
        end--;
    }
    len = (size_t)(end - start);
    if (len != 6u && len != 8u) {
        return 0;
    }
    for (i = 0u; i < len; i++) {
        int nibble = gg_nibble(start[i]);
        if (nibble < 0) {
            return 0;
        }
        n[i] = (unsigned)nibble;
    }
    memset(out, 0, sizeof *out);
    out->size = (uint32_t)sizeof *out;
    out->address =
        (uint16_t)(0x8000u | ((n[3] & 7u) << 12) | ((n[5] & 7u) << 8) | ((n[4] & 8u) << 8) |
                   ((n[2] & 7u) << 4) | ((n[1] & 8u) << 4) | (n[4] & 7u) | (n[3] & 8u));
    out->value = (uint8_t)(((n[1] & 7u) << 4) | ((n[0] & 8u) << 4) | (n[0] & 7u) |
                           ((len == 8u ? n[7] : n[5]) & 8u));
    if (len == 8u) {
        out->has_compare = 1u;
        out->compare =
            (uint8_t)(((n[7] & 7u) << 4) | ((n[6] & 8u) << 4) | (n[6] & 7u) | (n[5] & 8u));
    }
    return 1;
}

/* One WARN line per refusal, naming the frontend index (L4040-4089). */
static void cheat_warn(unsigned index, const char *reason)
{
    if (log_cb != NULL) {
        log_cb(RETRO_LOG_WARN, "nesturbator: cheat %u refused: %s\n", index, reason);
    }
}

/* Hands the compact table to the core. Slots are scanned in ascending index
   order, so a read matching two codes takes the lower index. */
static void cheat_rebuild(void)
{
    nesturbator_cheat table[NESTURBATOR_CHEAT_MAX];
    uint32_t count = 0u;
    uint32_t i;

    if (inst == NULL) {
        return;
    }
    for (i = 0u; i < NESTURBATOR_CHEAT_MAX; i++) {
        if (cheat_slot_valid[i] != 0u) {
            table[count] = cheat_slot[i];
            count++;
        }
    }
    (void)nesturbator_set_rom_cheats(inst, count == 0u ? NULL : table, count);
}

/* Clears every slot without logging: the frontend asked for removal. */
static void cheat_clear_all(void)
{
    memset(cheat_slot, 0, sizeof cheat_slot);
    memset(cheat_slot_valid, 0, sizeof cheat_slot_valid);
}

void retro_cheat_reset(void)
{
    cheat_clear_all();
    if (inst != NULL) {
        (void)nesturbator_set_rom_cheats(inst, NULL, 0u);
    }
}

void retro_cheat_set(unsigned index, bool enabled, const char *code)
{
    nesturbator_cheat decoded;

    if (inst == NULL) {
        cheat_warn(index, "no instance");
        return;
    }
    if (index >= NESTURBATOR_CHEAT_MAX) {
        cheat_warn(index, "index out of range");
        return;
    }
    if (!enabled) {
        memset(&cheat_slot[index], 0, sizeof cheat_slot[index]);
        cheat_slot_valid[index] = 0u;
        cheat_rebuild();
        return;
    }
    if (!gg_decode(code, &decoded)) {
        cheat_warn(index, "unsupported code");
        return;
    }
    cheat_slot[index] = decoded;
    cheat_slot_valid[index] = 1u;
    cheat_rebuild();
}

/* The names in the frontend's remap menu (libretro.h: SET_INPUT_DESCRIPTORS), matching the ids
   retro_run reads. File scope because the strings must stay valid until the game is unloaded. */
static const struct retro_input_descriptor input_descriptors[17] = {
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_UP, "Up"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_DOWN, "Down"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_LEFT, "Left"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_RIGHT, "Right"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_SELECT, "Select"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_START, "Start"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_B, "B"},
    {0u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_A, "A"},
    {1u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_UP, "Up"},
    {1u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_DOWN, "Down"},
    {1u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_LEFT, "Left"},
    {1u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_RIGHT, "Right"},
    {1u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_SELECT, "Select"},
    {1u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_START, "Start"},
    {1u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_B, "B"},
    {1u, RETRO_DEVICE_JOYPAD, 0u, RETRO_DEVICE_ID_JOYPAD_A, "A"},
    {0u, 0u, 0u, 0u, NULL}};

#define NT_LOAD_FAILED "nesturbator: load failed: "

/* Tells the player why a load failed, in two independent ways: one WARN line in the frontend's
   log and one on-screen message (libretro.h: GET_MESSAGE_INTERFACE_VERSION, SET_MESSAGE_EXT,
   SET_MESSAGE for older frontends). A frontend with neither still just sees the load fail. */
static void report_refusal(const char *prefix, const char *sentence)
{
    /* Static: a frontend should copy the string, but it costs nothing to keep it alive. */
    static char text[256];
    unsigned version = 0u;
    struct retro_message_ext extended;
    struct retro_message legacy;

    (void)snprintf(text, sizeof text, "%s%s", prefix, sentence);
    if (log_cb != NULL)
        log_cb(RETRO_LOG_WARN, "%s\n", text);

    memset(&extended, 0, sizeof extended);
    extended.msg = text;
    extended.duration = 5000u;
    extended.priority = 3u;
    extended.level = RETRO_LOG_ERROR;
    extended.target = RETRO_MESSAGE_TARGET_OSD;
    extended.type = RETRO_MESSAGE_TYPE_NOTIFICATION;
    extended.progress = -1;
    if (env_cb(RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION, &version) && version >= 1u &&
        env_cb(RETRO_ENVIRONMENT_SET_MESSAGE_EXT, &extended))
        return;
    legacy.msg = text;
    legacy.frames = 300u;
    (void)env_cb(RETRO_ENVIRONMENT_SET_MESSAGE, &legacy);
}

/* Tells the player that a name-picked PAL could not load and the game runs at NTSC instead. One
   WARN line and one on-screen message, through the same interface chain as report_refusal. */
static void report_notice(const char *sentence)
{
    static char text[256];
    unsigned version = 0u;
    struct retro_message_ext extended;
    struct retro_message legacy;

    (void)snprintf(text, sizeof text, "nesturbator: %s", sentence);
    if (log_cb != NULL)
        log_cb(RETRO_LOG_WARN, "%s\n", text);

    memset(&extended, 0, sizeof extended);
    extended.msg = text;
    extended.duration = 5000u;
    extended.priority = 3u;
    extended.level = RETRO_LOG_WARN;
    extended.target = RETRO_MESSAGE_TARGET_OSD;
    extended.type = RETRO_MESSAGE_TYPE_NOTIFICATION;
    extended.progress = -1;
    if (env_cb(RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION, &version) && version >= 1u &&
        env_cb(RETRO_ENVIRONMENT_SET_MESSAGE_EXT, &extended))
        return;
    legacy.msg = text;
    legacy.frames = 300u;
    (void)env_cb(RETRO_ENVIRONMENT_SET_MESSAGE, &legacy);
}

/* L7761. Stage a replacement machine and its presentation buffer before
   retiring the active game. A refused replacement keeps all adapter state and tells the player
   why through report_refusal. */
bool retro_load_game(const struct retro_game_info *game)
{
    enum retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
    enum nesturbator_board board = NESTURBATOR_BOARD_DEFAULT;
    enum nesturbator_region_preference region = NESTURBATOR_REGION_PREFERENCE_AUTO;
    nesturbator *replacement;
    uint8_t *replacement_scratch = NULL;
    uint8_t *replacement_save = NULL;
    size_t replacement_save_size = 0u;
    size_t replacement_scratch_size;
    const char *failure = "out of memory";
    char detail[64];
    int fallback_notice = 0;

    /* Without an environment there is no frontend to tell. */
    if (env_cb == NULL)
        return false;
    if (game != NULL && (game->data == NULL || game->size == 0u)) {
        report_refusal(NT_LOAD_FAILED, "no content data");
        return false;
    }
    /* A NULL instance means retro_init was not called or could not create one. */
    replacement = inst != NULL ? create_machine() : NULL;
    if (replacement == NULL) {
        report_refusal(NT_LOAD_FAILED, "the core could not be created");
        return false;
    }
    if (game != NULL) {
        struct retro_game_info_ext *ext = NULL;
        const char *content_name = NULL;
        bool in_archive = false;
        struct nesturbator_host_region_choice choice;
        nesturbator_status status;

        region = load_region_preference();
        board = load_board_preference();
        /* The content name the frontend knows. GET_GAME_INFO_EXT is restricted to this call
           (L2247-2253), and with need_fullpath false game->path may be NULL (L6059-6062). For
           an archive, name is the archive's basename, so archive_file is the content that
           carries the region tag (L6186-6202). If the reply described an archive but omitted
           archive_file, the archive's own name is never used as a fallback. The strings are
           read now; none is retained. */
        if (env_cb(RETRO_ENVIRONMENT_GET_GAME_INFO_EXT, &ext) && ext != NULL) {
            in_archive = ext->file_in_archive;
            if (in_archive)
                content_name = ext->archive_file;
            else
                content_name = ext->full_path != NULL ? ext->full_path : ext->name;
        }
        if (content_name == NULL && !in_archive && game->path != NULL)
            content_name = game->path;
        choice = nesturbator_host_region_choose(region, board, (const uint8_t *)game->data,
                                                game->size, content_name);
        status = nesturbator_load_cartridge_board(replacement, game->data, game->size, board,
                                                  choice.preference);
        if (status == NESTURBATOR_ERR_CARTRIDGE && choice.source == NESTURBATOR_HOST_REGION_NAME) {
            /* A name-picked PAL that cannot load runs as it did before the change: retry with
               AUTO on the same instance, then report the retry's own answer. The notice waits
               until the load is fully committed, so a later failure never tells the player the
               game runs at NTSC when it did not load. */
            status = nesturbator_load_cartridge_board(replacement, game->data, game->size, board,
                                                      NESTURBATOR_REGION_PREFERENCE_AUTO);
            if (status == NESTURBATOR_OK)
                fallback_notice = 1;
            else
                choice.preference = NESTURBATOR_REGION_PREFERENCE_AUTO;
        }
        if (status == NESTURBATOR_ERR_CARTRIDGE) {
            char reason[256];
            nesturbator_host_reject_reason((const uint8_t *)game->data, game->size, board,
                                           choice.preference, NESTURBATOR_HOST_LIBRETRO, reason,
                                           sizeof reason);
            report_refusal("nesturbator: cartridge refused: ", reason);
            failure = NULL; /* Already reported. */
        } else if (status != NESTURBATOR_OK && status != NESTURBATOR_ERR_NO_MEMORY) {
            (void)snprintf(detail, sizeof detail, "cannot load cartridge (status %d)", (int)status);
            failure = detail;
        }
        if (status != NESTURBATOR_OK)
            goto refuse;
    }

    replacement_scratch_size = nesturbator_state_size(replacement);
    if (replacement_scratch_size != 0u) {
        replacement_scratch = (uint8_t *)malloc(replacement_scratch_size);
        if (replacement_scratch == NULL)
            goto refuse;
    }
    if (!env_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format)) {
        failure = "the frontend does not support the XRGB8888 pixel format";
        goto refuse;
    }
    if (game != NULL)
        (void)nesturbator_get_memory(replacement, NESTURBATOR_MEMORY_SAVE_RAM, &replacement_save,
                                     &replacement_save_size);

    invalidate_presentation();
    free_scratch();
    nesturbator_destroy(inst);
    inst = replacement;
    scratch = replacement_scratch;
    scratch_size = replacement_scratch_size;
    save_data = replacement_save;
    save_size = replacement_save_size;
    nesturbator_get_palette(inst, palette, 512u);
    cheat_clear_all();
    /* The environment call takes a non-const pointer; the frontend only reads it. */
    (void)env_cb(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS, (void *)input_descriptors);
    if (fallback_notice)
        report_notice(nesturbator_host_region_fallback_notice());
    return true;

refuse:
    if (failure != NULL)
        report_refusal(NT_LOAD_FAILED, failure);
    free(replacement_scratch);
    nesturbator_destroy(replacement);
    return false;
}

bool retro_load_game_special(unsigned game_type, const struct retro_game_info *info,
                             size_t num_info)
{
    (void)game_type;
    (void)info;
    (void)num_info;
    return false;
}

/* L7790: the instance stays; the cartridge goes and the span with it. */
void retro_unload_game(void)
{
    save_data = NULL;
    save_size = 0u;
    invalidate_presentation();
    free_scratch();
    nesturbator_unload_cartridge(inst);
    cheat_clear_all();
}

/* L7812: report the region of the active machine. */
unsigned retro_get_region(void)
{
    return nesturbator_get_region(inst) == NESTURBATOR_REGION_PAL ? RETRO_REGION_PAL
                                                                  : RETRO_REGION_NTSC;
}

/* L7826, L498-517: RETRO_MEMORY_SAVE_RAM is the battery span. The host reads it to write the
   .srm and writes a loaded .srm into it after retro_load_game and before the first retro_run;
   the adapter does no file I/O. Every other id, no game and a board without battery RAM give
   NULL and 0 (L498 allows it). */
void *retro_get_memory_data(unsigned id)
{
    return id == RETRO_MEMORY_SAVE_RAM ? save_data : NULL;
}

size_t retro_get_memory_size(unsigned id)
{
    return id == RETRO_MEMORY_SAVE_RAM ? save_size : 0u;
}
