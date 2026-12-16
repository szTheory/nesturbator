/* Generated FC-GMK runner guest, native reference, and snapshot checks. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio_hash.h"
#include "fc_gmk_fixture.h"
#include "internal.h"
#include "nesturbator.h"

#define PIXELS (256u * 240u)
#define AUDIO_CAPACITY 1024u

static int read_file(const char *path, uint8_t **bytes, size_t *size)
{
    FILE *file = fopen(path, "rb");
    long length;
    uint8_t *buffer;
    if (file == NULL || fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        if (file != NULL)
            fclose(file);
        return 0;
    }
    buffer = (uint8_t *)malloc((size_t)length);
    if (buffer == NULL || fread(buffer, 1u, (size_t)length, file) != (size_t)length) {
        free(buffer);
        fclose(file);
        return 0;
    }
    if (fclose(file) != 0) {
        free(buffer);
        return 0;
    }
    *bytes = buffer;
    *size = (size_t)length;
    return 1;
}

static int write_bytes(const char *path, const uint8_t *bytes, size_t size)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (file == NULL)
        return 0;
    ok = fwrite(bytes, 1u, size, file) == size;
    if (fclose(file) != 0)
        ok = 0;
    return ok;
}

static int write_fixture(const char *path)
{
    uint8_t image[FC_GMK_FIXTURE_IMAGE_SIZE];
    fc_gmk_fixture_make(image);
    return write_bytes(path, image, sizeof image);
}

static int write_variant(const char *source, const char *destination, const char *variant)
{
    uint8_t *image = NULL;
    size_t size = 0u;
    int ok = 0;
    if (!read_file(source, &image, &size) || size != FC_GMK_FIXTURE_IMAGE_SIZE)
        goto done;
    if (strcmp(variant, "nes2-dual") == 0) {
        image[7] = (uint8_t)((image[7] & 0xf3u) | 0x08u);
        image[12] = 2u;
    } else if (strcmp(variant, "nes2-pal") == 0) {
        image[7] = (uint8_t)((image[7] & 0xf3u) | 0x08u);
        image[12] = 1u;
    } else if (strcmp(variant, "trainer") == 0) {
        image[6] |= 0x04u;
    } else {
        fprintf(stderr, "fc_gmk_fixture: unknown variant %s\n", variant);
        goto done;
    }
    ok = write_bytes(destination, image, size);
done:
    free(image);
    return ok;
}

static nesturbator *load_instance(const char *rom_path, const char *state_path)
{
    nesturbator_config config;
    nesturbator *instance = NULL;
    uint8_t *rom = NULL;
    uint8_t *state = NULL;
    size_t rom_size = 0u;
    size_t state_size = 0u;
    if (!read_file(rom_path, &rom, &rom_size)) {
        fprintf(stderr, "fc_gmk_fixture: cannot read ROM %s\n", rom_path);
        return NULL;
    }
    memset(&config, 0, sizeof config);
    config.size = (uint32_t)sizeof config;
    config.abi = NESTURBATOR_ABI_VERSION;
    if (nesturbator_create(&config, &instance) != NESTURBATOR_OK || instance == NULL ||
        nesturbator_load_cartridge_board(instance, rom, rom_size, NESTURBATOR_BOARD_FC_GMK,
                                         NESTURBATOR_REGION_PREFERENCE_AUTO) != NESTURBATOR_OK) {
        fprintf(stderr, "fc_gmk_fixture: cannot create instance or admit FC-GMK ROM\n");
        free(rom);
        nesturbator_destroy(instance);
        return NULL;
    }
    free(rom);
    if (state_path != NULL) {
        if (!read_file(state_path, &state, &state_size)) {
            fprintf(stderr, "fc_gmk_fixture: cannot read state %s\n", state_path);
            nesturbator_destroy(instance);
            return NULL;
        }
        if (nesturbator_load_state(instance, state, state_size) != NESTURBATOR_OK) {
            fprintf(stderr, "fc_gmk_fixture: cannot load state %s\n", state_path);
            free(state);
            nesturbator_destroy(instance);
            return NULL;
        }
        free(state);
    }
    return instance;
}

static int check_guest(const nesturbator *instance, uint32_t expected_marker)
{
    const struct nesturbator__psg_5b *psg;
    uint8_t marker = 0u;
    if (nesturbator_peek_cpu_ram(instance, 0u, &marker) != NESTURBATOR_OK ||
        marker != expected_marker) {
        fprintf(stderr, "guest FC-GMK marker mismatch: expected %u, got %u\n", expected_marker,
                marker);
        return 0;
    }
    if (instance->mapper.board != NESTURBATOR_BOARD_FC_GMK || instance->mapper.id != 69u) {
        fprintf(stderr, "guest FC-GMK board identity mismatch\n");
        return 0;
    }
    if (instance->mapper.irq == 0u || instance->cpu.irq_line == 0u) {
        fprintf(stderr, "guest FC-GMK mapper IRQ is not pending\n");
        return 0;
    }
    psg = &instance->mapper.reg.fc_gmk.psg;
    if (psg->regs[0] != 0x17u || psg->regs[7] != 0x3eu || psg->regs[8] != 0x0cu ||
        (psg->tone_count[0] == 0u && psg->tone_outputs == 0u)) {
        fprintf(stderr, "guest FC-GMK PSG registers or noninitial phase mismatch\n");
        return 0;
    }
    return 1;
}

static void hash_video(const uint16_t *video, char hex[65])
{
    nesturbator_run_sha256 hash;
    uint8_t digest[32];
    uint8_t row[256u * 2u];
    nesturbator_run_sha256_init(&hash);
    for (uint32_t y = 0u; y < 240u; y++) {
        for (uint32_t x = 0u; x < 256u; x++) {
            uint16_t pixel = video[y * 256u + x];
            row[2u * x] = (uint8_t)pixel;
            row[2u * x + 1u] = (uint8_t)(pixel >> 8);
        }
        nesturbator_run_sha256_update(&hash, row, sizeof row);
    }
    nesturbator_run_sha256_final(&hash, digest);
    nesturbator_run_sha256_hex(digest, hex);
}

static int hash_state(const nesturbator *instance, char hex[65], size_t *size_out)
{
    size_t size = nesturbator_state_size(instance);
    uint8_t *bytes = size != 0u ? (uint8_t *)malloc(size) : NULL;
    nesturbator_run_sha256 hash;
    uint8_t digest[32];
    if (bytes == NULL || nesturbator_save_state(instance, bytes, size) != NESTURBATOR_OK) {
        free(bytes);
        return 0;
    }
    nesturbator_run_sha256_init(&hash);
    nesturbator_run_sha256_update(&hash, bytes, size);
    nesturbator_run_sha256_final(&hash, digest);
    nesturbator_run_sha256_hex(digest, hex);
    free(bytes);
    *size_out = size;
    return 1;
}

static int verify_state(const char *rom_path, const char *state_path, uint32_t expected_marker)
{
    nesturbator *instance = load_instance(rom_path, state_path);
    if (instance == NULL)
        return 1;
    int ok = check_guest(instance, expected_marker);
    if (ok)
        printf("guest FC-GMK marker %u; pending mapper IRQ; noninitial PSG phase\n",
               expected_marker);
    nesturbator_destroy(instance);
    return ok ? 0 : 9;
}

static int reference_suffix(const char *rom_path, uint32_t first, uint32_t last)
{
    nesturbator *instance;
    static uint16_t video[PIXELS];
    static int16_t audio[AUDIO_CAPACITY];
    nesturbator_frame frame;
    nesturbator_input input;
    nesturbator_run_audio_hash audio_hash;
    char video_hash[65], transitions_hash[65], pcm_hash[65], state_hash[65];
    size_t state_size = 0u;
    int non_silent = 0;
    if (first == 0u || first > last || last > 1024u)
        return 2;
    instance = load_instance(rom_path, NULL);
    if (instance == NULL)
        return 1;
    nesturbator_run_audio_hash_init(&audio_hash);
    memset(&input, 0, sizeof input);
    input.size = (uint32_t)sizeof input;
    memset(&frame, 0, sizeof frame);
    frame.size = (uint32_t)sizeof frame;
    frame.video = video;
    frame.video_pitch = 256u;
    frame.audio = audio;
    frame.audio_capacity = AUDIO_CAPACITY;
    for (uint32_t n = 1u; n <= last; n++) {
        nesturbator_status status = nesturbator_set_input(instance, &input);
        if (status != NESTURBATOR_OK) {
            fprintf(stderr, "fc_gmk_fixture: cannot set input at frame %u (status %d)\n", n,
                    (int)status);
            goto fail;
        }
        if (n == first)
            nesturbator__apu_set_transition_sink(instance, nesturbator_run_audio_hash_transition,
                                                 &audio_hash);
        status = nesturbator_run_frame(instance, &frame);
        if (status != NESTURBATOR_OK) {
            fprintf(stderr, "fc_gmk_fixture: native frame %u failed (status %d)\n", n, (int)status);
            goto fail;
        }
        if (!check_guest(instance, 1u))
            goto fail;
        if (n >= first) {
            nesturbator_run_audio_hash_pcm(&audio_hash, audio, frame.audio_count);
            for (uint32_t sample = 0u; sample < frame.audio_count; sample++)
                non_silent |= audio[sample] != 0;
        }
    }
    if (video[(PIXELS / 2u)] != FC_GMK_FIXTURE_FRAME_COLOR ||
        video[PIXELS - 1u] != FC_GMK_FIXTURE_FRAME_COLOR) {
        fprintf(stderr, "guest FC-GMK visible frame marker mismatch: center=%04x tail=%04x\n",
                video[PIXELS / 2u], video[PIXELS - 1u]);
        goto fail;
    }
    if (!non_silent) {
        fprintf(stderr, "guest FC-GMK generated silent PCM for suffix %u..%u\n", first, last);
        goto fail;
    }
    if (!hash_state(instance, state_hash, &state_size)) {
        fprintf(stderr, "fc_gmk_fixture: cannot hash native state at frame %u\n", last);
        goto fail;
    }
    hash_video(video, video_hash);
    nesturbator_run_audio_hash_final(&audio_hash, transitions_hash, pcm_hash);
    printf("frame %u ticks %llu sha256 %s\n", last, (unsigned long long)instance->ticks,
           video_hash);
    printf("state %u ticks %llu size %lu sha256 %s\n", last, (unsigned long long)instance->ticks,
           (unsigned long)state_size, state_hash);
    printf("audio transitions sha256 %s\n", transitions_hash);
    printf("audio pcm sha256 %s\n", pcm_hash);
    printf("visible frame marker 0x%02x; non-silent PCM\n", FC_GMK_FIXTURE_FRAME_COLOR);
    nesturbator_destroy(instance);
    return 0;
fail:
    nesturbator_destroy(instance);
    return 1;
}

int main(int argc, char **argv)
{
    char *end = NULL;
    unsigned long value;
    if (argc == 3 && strcmp(argv[1], "write") == 0)
        return write_fixture(argv[2]) ? 0 : 1;
    if (argc == 5 && strcmp(argv[1], "variant") == 0)
        return write_variant(argv[2], argv[3], argv[4]) ? 0 : 1;
    if (argc == 5 && strcmp(argv[1], "verify") == 0) {
        value = strtoul(argv[4], &end, 10);
        if (end == argv[4] || *end != '\0' || value > 255u)
            return 2;
        return verify_state(argv[2], argv[3], (uint32_t)value);
    }
    if (argc == 5 && strcmp(argv[1], "reference") == 0) {
        unsigned long first = strtoul(argv[3], &end, 10);
        if (end == argv[3] || *end != '\0' || first > UINT32_MAX)
            return 2;
        unsigned long last = strtoul(argv[4], &end, 10);
        if (end == argv[4] || *end != '\0' || last > UINT32_MAX)
            return 2;
        return reference_suffix(argv[2], (uint32_t)first, (uint32_t)last);
    }
    fprintf(stderr, "usage: runner.fc_gmk_fixture write <rom> | variant <rom> <output> <kind> | "
                    "verify <rom> <state> <marker> | reference <rom> <first-frame> <last-frame>\n");
    return 2;
}
