/* nesturbator_run_frame: checks, then the no-cartridge frame. */
#include <string.h>

#include "internal.h"

/* PAL output border: row 0 and the two outer pixels of every line are black,
   independent of the backdrop. Source: NESdev Overscan's PAL section, "The
   border is always black, and it extends into the leftmost and rightmost 2
   pixels and the top scanline, the one that never shows sprites." That page
   cites NESdev BBS threads (refs 7 and 8) rather than hardware documentation,
   so this is the best available statement, not a measured specification. The
   page does not crop the bottom line. Palette entry 0x0F is 0x000000 in both
   display tables. Bounded to 1,212 pixels: 256 in row 0 plus four in each of
   rows 1-239, so a wider pitch keeps its padding untouched. */
static void pal_border_blank(uint16_t *video, uint32_t pitch)
{
    for (uint32_t x = 0; x < NESTURBATOR_WIDTH; x++) {
        video[x] = 0x0Fu;
    }
    for (uint32_t y = 1; y < NESTURBATOR_HEIGHT; y++) {
        uint16_t *row = video + (size_t)y * pitch;
        row[0] = 0x0Fu;
        row[1] = 0x0Fu;
        row[NESTURBATOR_WIDTH - 2u] = 0x0Fu;
        row[NESTURBATOR_WIDTH - 1u] = 0x0Fu;
    }
}

nesturbator_status nesturbator_run_frame(nesturbator *inst, nesturbator_frame *io)
{
    /* Every check comes before any state changes. */
    if (inst == NULL || io == NULL) {
        return NESTURBATOR_ERR_ARGUMENT;
    }
    if (inst->cpu.jammed != 0u) {
        return NESTURBATOR_STOP_JAM;
    }
    nesturbator_status st =
        nesturbator__check_size_in(io, NESTURBATOR_FRAME_SIZE_V1, (uint32_t)sizeof *io);
    if (st != NESTURBATOR_OK) {
        return st;
    }
    if (io->video == NULL) {
        return NESTURBATOR_ERR_ARGUMENT;
    }
    if (io->video_pitch < NESTURBATOR_WIDTH) {
        return NESTURBATOR_ERR_BUFFER_TOO_SMALL;
    }
    /* Carry the selected region's exact sample fraction across nominal frames. */
    const uint32_t frame_ticks = nesturbator__frame_ticks(inst);
    const uint32_t sample_num = nesturbator__sample_ticks_numerator(inst);
    const uint32_t sample_den = nesturbator__sample_ticks_denominator(inst);
    uint64_t acc = (uint64_t)inst->audio_rem + (uint64_t)frame_ticks * sample_num;
    uint32_t n = (uint32_t)(acc / sample_den);
    if (io->audio == NULL && io->audio_capacity > 0u) {
        return NESTURBATOR_ERR_ARGUMENT;
    }
    if (io->audio_capacity < n) {
        return NESTURBATOR_ERR_BUFFER_TOO_SMALL;
    }

    nesturbator__controller_begin_frame(inst);
    if (n > 0u)
        memset(io->audio, 0, (size_t)n * sizeof io->audio[0]);
    if (inst->cart.bytes == NULL) {
        /* No cartridge: test pattern and silence. */
        for (uint32_t y = 0; y < NESTURBATOR_HEIGHT; y++) {
            uint16_t *row = io->video + (size_t)y * io->video_pitch;
            for (uint32_t x = 0; x < NESTURBATOR_WIDTH; x++) {
                row[x] = nesturbator__test_pixel(x, y);
            }
        }
        inst->ticks += frame_ticks;
    } else {
        nesturbator__apu_begin_frame(inst, io->audio, n);
        uint64_t target = nesturbator__is_pal(inst) != 0u ? (inst->frame_number + 1u) * frame_ticks
                                                          : inst->ticks + frame_ticks;
        inst->ppu.video_output = io->video;
        inst->ppu.video_pitch = io->video_pitch;
        while (inst->ticks < target && inst->cpu.jammed == 0u) {
            nesturbator__cpu_step(inst);
        }
        nesturbator__ppu_run_until(inst, inst->ticks);
        if (nesturbator__is_pal(inst) != 0u) {
            pal_border_blank(io->video, io->video_pitch);
        }
        nesturbator__apu_end_frame(inst);
        inst->ppu.video_output = NULL;
        inst->ppu.video_pitch = 0u;
        if (inst->cpu.jammed != 0u) {
            return NESTURBATOR_STOP_JAM;
        }
    }

    inst->audio_rem = (uint32_t)(acc % sample_den);
    inst->frame_number += 1u;
    io->audio_count = n;
    io->frame_number = inst->frame_number;
    io->ticks = inst->ticks;
    return NESTURBATOR_OK;
}
