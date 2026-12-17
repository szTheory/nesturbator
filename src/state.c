/* Save states (STATE-01, STATE-02): nesturbator_state_size, nesturbator_save_state and
   nesturbator_load_state over a fixed-size little-endian format.

   Layout. A 64-byte header, then the body, then the cartridge RAM:
     header   magic, format version, header size, total size, behaviour revision, mapper,
              submapper, region, ROM CRC-32, state CRC-32, frame_number, ticks, reserved zeros
     body     CORE, CPU, BUS, APU, SYNTH, PPU and MAPPER fields, in struct order, no tags
     RAM      the whole PRG-RAM allocation, then the 8 KiB CHR-RAM when the board has it
   One field list per struct drives the SIZE, WRITE, VALIDATE and APPLY passes (state.h), so the
   four cannot drift apart. A struct is never copied as a whole: padding, pointers and host-owned
   buffers never reach the bytes (PROH-12-01-01).

   Not in a state: the allocator, save_generation, the transition sink, bus.input_pending (the host
   sets it before every frame), the frame-scoped APU and PPU pointers and counters, and the PCM
   ring indices. PAL retains unread PCM across frame calls and stores those samples in order.
   The pages in nesturbator__map are derived from the registers after a load.

   The CRC-32 covers every byte except its own field (offsets 28 to 31). */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "internal.h"
#include "state.h"

#define STATE_HEADER_SIZE 64u
#define STATE_CHR_RAM_SIZE 8192u
/* Ceiling on the header's ticks: thousands of years of emulated time, far from 2^64 wrapping. */
#define STATE_TICKS_MAX (UINT64_C(1) << 62)

/* Header offsets. */
#define H_MAGIC 0u
#define H_VERSION 8u
#define H_HEADER_SIZE 10u
#define H_TOTAL_SIZE 12u
#define H_BEHAVIOUR 16u
#define H_MAPPER 20u
#define H_SUBMAPPER 22u
#define H_REGION 23u
#define H_ROM_CRC 24u
#define H_STATE_CRC 28u
#define H_FRAME 32u
#define H_TICKS 40u
#define H_BOARD 48u
#define H_RESERVED 49u

/* PNG-style magic: a high-bit byte, "NTS", CR LF, DOS end of file, LF. A text-mode transfer that
   strips the high bit or rewrites line ends breaks it. */
static const uint8_t state_magic[8] = {0x89u, 0x4eu, 0x54u, 0x53u, 0x0du, 0x0au, 0x1au, 0x0au};

/* Tripwires: a field added to one of these structs fails the build until the field list below
   visits it and the number is updated (Pitfall P14). The structs hold only fixed-width integers
   and arrays of them, so the sizes are the same on every platform. Structs that also hold
   pointers are checked by the offset of their last saved field instead. Where a pointer follows
   that field, its offset is the field's end rounded up to the pointer's alignment, so a build with
   4-byte pointers also catches a new field that 8-byte pointer padding would hide. */
_Static_assert(sizeof(struct nesturbator__cpu) == 20u, "cpu fields changed: update cpu_io");
_Static_assert(sizeof(struct nesturbator__bus) == 2062u, "bus fields changed: update bus_io");
_Static_assert(sizeof(struct nesturbator__pulse) == 16u, "pulse fields changed: update pulse_io");
_Static_assert(sizeof(struct nesturbator__triangle) == 14u,
               "triangle fields changed: update triangle_io");
_Static_assert(sizeof(struct nesturbator__noise) == 12u, "noise fields changed: update noise_io");
_Static_assert(sizeof(struct nesturbator__dmc) == 24u, "dmc fields changed: update dmc_io");
_Static_assert(offsetof(struct nesturbator__apu, sample_phase) == 96u,
               "apu fields changed: update apu_io");
_Static_assert(offsetof(struct nesturbator__apu, sample_output) ==
                   ((offsetof(struct nesturbator__apu, sample_phase) + 4u + _Alignof(int16_t *) -
                     1u) &
                    ~(_Alignof(int16_t *) - 1u)),
               "apu fields changed: update apu_io");
_Static_assert(offsetof(struct nesturbator__synth, pcm) ==
                   offsetof(struct nesturbator__synth, lp_output_q30) + 8u,
               "synth fields changed: update synth_io");
_Static_assert(offsetof(struct nesturbator__ppu, video_output) ==
                   ((offsetof(struct nesturbator__ppu, at_latch_hi) + 1u + _Alignof(uint16_t *) -
                     1u) &
                    ~(_Alignof(uint16_t *) - 1u)),
               "ppu fields changed: update ppu_io");
_Static_assert(offsetof(struct nesturbator__ppu, reset_flag) -
                       offsetof(struct nesturbator__ppu, ppu_ticks) ==
                   21u,
               "ppu fields changed: update ppu_io");
_Static_assert(sizeof(struct nesturbator__profile) == 2u, "profile fields changed: update core_io");
_Static_assert(offsetof(struct nesturbator, audio_rem) ==
                   offsetof(struct nesturbator, profile) + 4u,
               "instance fields changed: update core_io");

/* ---- Field lists ----
   Each takes the walk's mode from the visitor. A bound marked S keeps a later index, shift count
   or signed product defined; L keeps the next frame finite; the rest are invariants the core
   always keeps (RESEARCH section 3). */

static void core_io(struct nesturbator__sio *io, struct nesturbator *nes)
{
    nesturbator__sio_u64(io, &nes->cpu_cycle);
    nesturbator__sio_u32(io, &nes->audio_rem, nesturbator__sample_ticks_denominator(nes) - 1u);
    nesturbator__sio_u8(io, &nes->profile.ane_magic, 255u);
    nesturbator__sio_u8(io, &nes->profile.lxa_magic, 255u);
}

static uint8_t cpu_entry_state_valid(uint8_t origin, uint8_t next_action, uint8_t vector,
                                     uint8_t vector_low, uint8_t jammed, uint8_t nmi_polled,
                                     uint8_t poll_latch, uint8_t irq_accepted, uint8_t nmi_pending,
                                     uint8_t nmi_prev)
{
    /* Reachable completed-action matrix [NES-HARDWARE-CPU-APU.md section 2, subsection 3;
       21-INTERRUPT-TIMING-ANNEX.md section 3]:
       idle => action/vector/low = 0/none/0; BRK => C2-C7; IRQ => C1-C7;
       NMI => C1-C7 with the NMI pair fixed. BRK/IRQ select no pair through
       C4, then IRQ or NMI for C5-C7; the low byte is nonzero only at C7.
       Entry actions do not poll, so active histories have no polled/accepted
       request. The after-C4/before-C5 choice is the finite-margin Visual6502
       crosswalk inference documented in the annex; no exact-tie winner is
       claimed there. Do not correlate retained capture with today's PPU line. */
    /* An inhibited candidate exists only after C5 sampled an assertion, or
       after C7 before the handler's first T1. It has no accepted poll, and
       the last close still sampled high; today's PPU line may already be low.
       Recognized history1 remains independent of line history as before. */
    if (nmi_pending == NESTURBATOR_NMI_INHIBITED &&
        (nmi_prev == 0u || nmi_polled != 0u || poll_latch != 0u || irq_accepted != 0u ||
         jammed != 0u || (origin != NESTURBATOR_ENTRY_NONE && next_action < 6u)))
        return 0u;
    /* BRK/IRQ consumed any recognized edge at their C4 vector decision.
       A fresh post-choice input is inhibited, not recognized. NMI-origin
       entry can still carry a distinct edge recognized during its C1-C4. */
    if (origin != NESTURBATOR_ENTRY_NONE && origin != NESTURBATOR_ENTRY_NMI && next_action >= 5u &&
        nmi_pending == NESTURBATOR_NMI_RECOGNIZED)
        return 0u;
    if (origin == NESTURBATOR_ENTRY_NONE)
        return (uint8_t)(next_action == 0u && vector == NESTURBATOR_ENTRY_VECTOR_NONE &&
                         vector_low == 0u);

    if (origin > NESTURBATOR_ENTRY_NMI || next_action == 0u || next_action > 7u || jammed != 0u ||
        nmi_polled != 0u || poll_latch != 0u || irq_accepted != 0u)
        return 0u;
    if (origin == NESTURBATOR_ENTRY_BRK && next_action < 2u)
        return 0u;
    if (origin == NESTURBATOR_ENTRY_NMI) {
        if (vector != NESTURBATOR_ENTRY_VECTOR_NMI)
            return 0u;
    } else if (next_action < 5u) {
        if (vector != NESTURBATOR_ENTRY_VECTOR_NONE)
            return 0u;
    } else if (vector != NESTURBATOR_ENTRY_VECTOR_IRQ && vector != NESTURBATOR_ENTRY_VECTOR_NMI) {
        return 0u;
    }
    if (next_action < 7u && vector_low != 0u)
        return 0u;
    return 1u;
}

static void cpu_io(struct nesturbator__sio *io, struct nesturbator__cpu *c)
{
    uint8_t nmi_prev;
    uint8_t nmi_pending;
    uint8_t nmi_polled;
    uint8_t poll_latch;
    uint8_t irq_accepted;
    uint8_t entry_origin;
    uint8_t entry_next_action;
    uint8_t entry_vector;
    uint8_t entry_vector_low;
    uint8_t jammed;
    nesturbator__sio_u16(io, &c->pc, 0xffffu);
    nesturbator__sio_u8(io, &c->a, 255u);
    nesturbator__sio_u8(io, &c->x, 255u);
    nesturbator__sio_u8(io, &c->y, 255u);
    nesturbator__sio_u8(io, &c->s, 255u);
    nesturbator__sio_u8(io, &c->p, 255u);
    /* The detector line, recognized request or inhibited candidate, and last
       instruction poll are separate history. Live PPU status/control may lower
       the line without clearing a recognized request or poll result. Only an
       unrecognized inhibited candidate still requires a held input. */
    nmi_prev = nesturbator__sio_u8(io, &c->nmi_prev, 1u);
    nmi_pending = nesturbator__sio_u8(io, &c->nmi_pending, NESTURBATOR_NMI_INHIBITED);
    nesturbator__sio_cross(io);
    nmi_polled = nesturbator__sio_u8(io, &c->nmi_polled, 1u);
    nesturbator__sio_check(io, nmi_polled == 0u || nmi_pending == NESTURBATOR_NMI_RECOGNIZED);
    nesturbator__sio_u8(io, &c->irq_line, 1u);
    nesturbator__sio_u8(io, &c->irq_captured, 1u);
    poll_latch = nesturbator__sio_u8(io, &c->poll_latch, 1u);
    irq_accepted = nesturbator__sio_u8(io, &c->irq_accepted, 1u);
    entry_origin = nesturbator__sio_u8(io, &c->entry_origin, NESTURBATOR_ENTRY_NMI);
    entry_next_action = nesturbator__sio_u8(io, &c->entry_next_action, 7u);
    entry_vector = nesturbator__sio_u8(io, &c->entry_vector, NESTURBATOR_ENTRY_VECTOR_NMI);
    entry_vector_low = nesturbator__sio_u8(io, &c->entry_vector_low, UINT8_MAX);
    /* Set when a DMC or aborted-halt stall owns the current read; the next read clears it, so
       0 and 1 are both valid and a stalled read is recorded rather than inferred. */
    nesturbator__sio_u8(io, &c->halted_in_read, 1u);
    jammed = nesturbator__sio_u8(io, &c->jammed, 1u);
    /* These are completed-action cutpoints only. The vector is unselected
       through the C4 action, selected for C5-C7, and the low byte exists only
       while the high-vector read remains. A live line may differ from retained
       detector history; do not validate against PPUCTRL/PPUSTATUS here. */
    nesturbator__sio_check(io,
                           cpu_entry_state_valid(entry_origin, entry_next_action, entry_vector,
                                                 entry_vector_low, jammed, nmi_polled, poll_latch,
                                                 irq_accepted, nmi_pending, nmi_prev));
}

static void bus_io(struct nesturbator__sio *io, struct nesturbator__bus *b)
{
    nesturbator__sio_bytes(io, b->ram, sizeof b->ram);
    nesturbator__sio_u8(io, &b->open_bus, 255u);
    nesturbator__sio_u8(io, &b->internal_bus, 255u);
    nesturbator__sio_u8(io, &b->apu_get_put_phase, 1u);
    nesturbator__sio_u8(io, &b->oam_dma_pending, 1u);
    nesturbator__sio_u8(io, &b->oam_dma_page, 255u);
    /* input_pending is the host's, set before every frame: not saved. */
    nesturbator__sio_bytes(io, b->input_buttons, sizeof b->input_buttons);
    nesturbator__sio_bytes(io, b->controller_latch, sizeof b->controller_latch);
    nesturbator__sio_bytes(io, b->controller_shift, sizeof b->controller_shift);
    nesturbator__sio_u8(io, &b->controller_strobe, 1u);
}

static void pulse_io(struct nesturbator__sio *io, struct nesturbator__pulse *p)
{
    nesturbator__sio_u16(io, &p->timer, 0x7ffu);
    nesturbator__sio_u16(io, &p->counter, 0x7ffu);
    nesturbator__sio_bytes(io, p->reg, sizeof p->reg);
    /* S: duty[...] >> (7 - phase) in pulse_output. */
    nesturbator__sio_u8(io, &p->phase, 7u);
    nesturbator__sio_u8(io, &p->length, 255u);
    nesturbator__sio_u8(io, &p->env_divider, 15u);
    /* S: the channel level indexes the mixer tables. */
    nesturbator__sio_u8(io, &p->env_decay, 15u);
    nesturbator__sio_u8(io, &p->env_start, 1u);
    nesturbator__sio_u8(io, &p->sweep_divider, 7u);
    nesturbator__sio_u8(io, &p->sweep_reload, 1u);
}

static void triangle_io(struct nesturbator__sio *io, struct nesturbator__triangle *t)
{
    nesturbator__sio_u16(io, &t->timer, 0x7ffu);
    nesturbator__sio_u16(io, &t->counter, 0x7ffu);
    nesturbator__sio_bytes(io, t->reg, sizeof t->reg);
    /* S: indexes the 32-entry triangle sequence. */
    nesturbator__sio_u8(io, &t->phase, 31u);
    nesturbator__sio_u8(io, &t->length, 255u);
    nesturbator__sio_u8(io, &t->linear, 0x7fu);
    nesturbator__sio_u8(io, &t->linear_reload, 0x7fu);
    nesturbator__sio_u8(io, &t->linear_reload_flag, 1u);
}

static void noise_io(struct nesturbator__sio *io, struct nesturbator__noise *n)
{
    nesturbator__sio_u16(io, &n->lfsr, 0x7fffu);
    /* The largest entry of the noise period table is 4068. */
    nesturbator__sio_u16(io, &n->counter, 0xfffu);
    nesturbator__sio_bytes(io, n->reg, sizeof n->reg);
    nesturbator__sio_u8(io, &n->length, 255u);
    nesturbator__sio_u8(io, &n->env_divider, 15u);
    /* S: the channel level indexes the mixer tables. */
    nesturbator__sio_u8(io, &n->env_decay, 15u);
    nesturbator__sio_u8(io, &n->env_start, 1u);
}

static void dmc_io(struct nesturbator__sio *io, struct nesturbator__dmc *d)
{
    /* The timer is half a rate-table entry; the largest entry is 428. */
    nesturbator__sio_u16(io, &d->timer, 214u);
    nesturbator__sio_u16(io, &d->counter, 214u);
    nesturbator__sio_u16(io, &d->address, 0xffffu);
    /* (255 << 4) | 1, the longest sample. */
    nesturbator__sio_u16(io, &d->remaining, 4081u);
    nesturbator__sio_bytes(io, d->reg, sizeof d->reg);
    /* S: indexes the 128-entry last dimension of the TND mixer table. */
    nesturbator__sio_u8(io, &d->output, 127u);
    nesturbator__sio_u8(io, &d->shift, 255u);
    nesturbator__sio_u8(io, &d->bits, 8u);
    /* The latched silence meaning for the current eight-bit cycle: a save can
       land mid-byte, and the restored machine must apply the same next action. */
    nesturbator__sio_u8(io, &d->silence, 1u);
    nesturbator__sio_u8(io, &d->sample_buffer, 255u);
    nesturbator__sio_u8(io, &d->buffer_empty, 1u);
    nesturbator__sio_u8(io, &d->irq, 1u);
    nesturbator__sio_u8(io, &d->dma_pending, 1u);
    nesturbator__sio_u8(io, &d->dma_halt_phase, 1u);
    nesturbator__sio_u8(io, &d->dma_load_waiting, 1u);
    nesturbator__sio_u8(io, &d->enable_delay, 4u);
    /* 0 inactive, or 1..3 future CPU clocks until a one-shot aborted halt. */
    nesturbator__sio_u8(io, &d->abort_delay, 3u);
}

static void apu_io(struct nesturbator__sio *io, struct nesturbator *nes)
{
    struct nesturbator__apu *a = &nes->apu;
    uint8_t frame_mode;
    pulse_io(io, &a->pulse[0]);
    pulse_io(io, &a->pulse[1]);
    triangle_io(io, &a->triangle);
    noise_io(io, &a->noise);
    dmc_io(io, &a->dmc);
    nesturbator__sio_u8(io, &a->enabled, 0x1fu);
    nesturbator__sio_u8(io, &a->pulse_clock_phase, 1u);
    frame_mode = nesturbator__sio_u8(io, &a->frame_mode, 1u);
    nesturbator__sio_u8(io, &a->frame_pending_mode, 1u);
    nesturbator__sio_u8(io, &a->frame_irq_inhibit, 1u);
    nesturbator__sio_u8(io, &a->frame_irq, 1u);
    nesturbator__sio_u8(io, &a->frame_irq_clear_pending, 1u);
    nesturbator__sio_u8(io, &a->frame_reset_delay, 4u);
    uint8_t pal = nesturbator__is_pal(nes);
    uint32_t cycle = nesturbator__sio_u32(io, &a->frame_cycle, pal != 0u ? 41565u : 37281u);
    if (pal != 0u && frame_mode == 0u)
        nesturbator__sio_check(io, cycle <= 33253u);
    /* The phase selects one of the synthesis kernel's 32 rows. */
    nesturbator__sio_u32(io, &a->sample_phase, nesturbator__sample_ticks_denominator(nes) - 1u);
    /* Frame staging and derived mixed_level_valid are not saved. */
}

/* History bounds. A mixer transition adds at most 2^15 times a 2^15 kernel coefficient to each of
   the 16 impulse slots, and the largest value seen in practice is about 2^29, so 2^40 leaves wide
   margin while keeping integrator * 32768 inside 64 bits. The filter memories are Q30 products of
   a 2^15 signal, theoretically below 2^45; 2^52 keeps multiply_q30 inside 64 bits (all S). */
#define SYNTH_HISTORY_BOUND (INT64_C(1) << 40)
#define SYNTH_FILTER_BOUND (INT64_C(1) << 52)

static void synth_io(struct nesturbator__sio *io, struct nesturbator__synth *s)
{
    int64_t sum = 0;
    int32_t level;
    int64_t integrator;
    /* S: the mixer clamps at 32767; level - mixed_level must not overflow int32_t. */
    nesturbator__sio_cross(io);
    level = nesturbator__sio_i32(io, &s->mixed_level, 0, 32767);
    for (size_t i = 0u; i < NESTURBATOR_SYNTH_TAPS; ++i) {
        int64_t v;
        nesturbator__sio_cross(io);
        v = nesturbator__sio_i64(io, &s->impulse[i], SYNTH_HISTORY_BOUND);
        /* Only VALIDATE sums: its values are in range, so the sum cannot overflow. */
        if (io->mode == NESTURBATOR__SIO_VALIDATE)
            sum += v;
    }
    /* S: indexes impulse[]. */
    nesturbator__sio_u8(io, &s->impulse_head, (uint8_t)(NESTURBATOR_SYNTH_TAPS - 1u));
    nesturbator__sio_cross(io);
    integrator = nesturbator__sio_i64(io, &s->integrator_q15, SYNTH_HISTORY_BOUND);
    /* The kernel coefficients sum to 32768, so the integrator and the impulses always add up to
       the mixed level in Q15. Every term is bounded above, so the sum cannot overflow. */
    if (io->mode == NESTURBATOR__SIO_VALIDATE)
        nesturbator__sio_check(io, integrator + sum == (int64_t)level * 32768);
    for (size_t i = 0u; i < 2u; ++i)
        nesturbator__sio_i64(io, &s->hp_input_q30[i], SYNTH_FILTER_BOUND);
    for (size_t i = 0u; i < 2u; ++i)
        nesturbator__sio_i64(io, &s->hp_output_q30[i], SYNTH_FILTER_BOUND);
    nesturbator__sio_i64(io, &s->lp_output_q30, SYNTH_FILTER_BOUND);
}

static void pal_pcm_io(struct nesturbator__sio *io, struct nesturbator__synth *s)
{
    const uint16_t mask = NESTURBATOR_SYNTH_RING_CAPACITY - 1u;
    uint16_t count = nesturbator__sio_u16(io, &s->pcm_count, NESTURBATOR_SYNTH_RING_CAPACITY);
    /* Store the unread samples in playback order, with zero padding for a fixed size. */
    for (uint16_t i = 0u; i < NESTURBATOR_SYNTH_RING_CAPACITY; ++i) {
        uint16_t bits = 0u;
        if (io->mode == NESTURBATOR__SIO_WRITE && i < count)
            bits = (uint16_t)s->pcm[(s->pcm_read + i) & mask];
        bits = nesturbator__sio_u16(io, &bits, UINT16_MAX);
        nesturbator__sio_check(io, i < count || bits == 0u);
        if (io->mode == NESTURBATOR__SIO_APPLY)
            s->pcm[i] = bits <= INT16_MAX ? (int16_t)bits : (int16_t)((int32_t)bits - 65536);
    }
    if (io->mode == NESTURBATOR__SIO_APPLY) {
        s->pcm_read = 0u;
        s->pcm_write = count & mask;
    }
}

static void flags_io(struct nesturbator__sio *io, uint8_t *p, size_t n, uint8_t max)
{
    for (size_t i = 0u; i < n; ++i)
        nesturbator__sio_u8(io, &p[i], max);
}

static void ppu_io(struct nesturbator__sio *io, struct nesturbator *nes)
{
    struct nesturbator__ppu *p = &nes->ppu;
    uint8_t status, mask, oam2_addr, oam2_overflow, mask_delay, mask_pending;
    uint8_t eval_count, eval_copy_remaining, spr_skip, corrupt;
    uint16_t scanline, dot;
    uint64_t ppu_ticks, spr_halted;
    uint32_t io_age, io_age_value = nesturbator__ppu_io_age(p);
    uint8_t io_bus, io_bus_value = nesturbator__ppu_io_bus(p);
    nesturbator__sio_u8(io, &p->control, 255u);
    mask = nesturbator__sio_u8(io, &p->mask, 255u);
    /* Only bits 7 to 5 are ever set. */
    nesturbator__sio_cross(io);
    status = nesturbator__sio_u8(io, &p->status, 255u);
    nesturbator__sio_check(io, (status & 0x1fu) == 0u);
    nesturbator__sio_u8(io, &p->oam_addr, 255u);
    nesturbator__sio_u8(io, &p->address_latch, 1u);
    /* S: 7 - fine_x and 15 - fine_x are shift counts. */
    nesturbator__sio_u8(io, &p->fine_x, 7u);
    nesturbator__sio_u8(io, &p->read_buffer, 255u);
    /* The saved pair is the byte with its decay applied and the age capped at the decay limit; the
       stamp the core keeps instead is derived (nesturbator__ppu_io_age). A save changes nothing,
       so the pair goes through locals, and a load holds the age in the stamp until ppu_ticks is
       known (nesturbator__ppu_rebuild_io_stamp). A byte that has decayed is always saved as zero,
       so a state with the age at the limit and a byte that is not zero would not save back to
       itself: it is invalid. */
    io_bus = nesturbator__sio_u8(io, &io_bus_value, 255u);
    nesturbator__sio_cross(io);
    io_age = nesturbator__sio_u32(io, &io_age_value, NESTURBATOR__PPU_IO_DECAY_DOTS);
    nesturbator__sio_check(io, io_age < NESTURBATOR__PPU_IO_DECAY_DOTS || io_bus == 0u);
    if (io->mode == NESTURBATOR__SIO_APPLY) {
        p->io_bus = io_bus;
        p->io_bus_stamp = io_age;
    }
    nesturbator__sio_u8(io, &p->vblank_suppress, 1u);
    /* 15 bits; the core masks v with 0x7fff on every increment. */
    nesturbator__sio_u16(io, &p->v, 0x7fffu);
    nesturbator__sio_u16(io, &p->t, 0x7fffu);
    nesturbator__sio_bytes(io, p->nametable, sizeof p->nametable);
    /* A palette entry is six bits: pixel bits 9 to 15 stay zero. */
    flags_io(io, p->palette, sizeof p->palette, 0x3fu);
    nesturbator__sio_bytes(io, p->oam, sizeof p->oam);
    nesturbator__sio_bytes(io, p->secondary_oam, sizeof p->secondary_oam);
    /* S: eval_count indexes secondary_oam. */
    nesturbator__sio_cross(io);
    eval_count = nesturbator__sio_u8(io, &p->eval_count, 8u);
    /* S: eval_n indexes oam (64 sprites; the walk wraps and eval_done marks it). */
    nesturbator__sio_u8(io, &p->eval_n, 63u);
    /* S: eval_m is the byte within a sprite. */
    nesturbator__sio_u8(io, &p->eval_m, 3u);
    nesturbator__sio_u8(io, &p->eval_remaining, 3u);
    /* S: eval_copy_remaining pairs with eval_count - 1 as a slot index, so it needs a slot. */
    nesturbator__sio_cross(io);
    eval_copy_remaining = nesturbator__sio_u8(io, &p->eval_copy_remaining, 3u);
    nesturbator__sio_check(io, eval_copy_remaining == 0u || eval_count >= 1u);
    nesturbator__sio_u8(io, &p->eval_latch, 255u);
    nesturbator__sio_u8(io, &p->eval_done, 1u);
    nesturbator__sio_u8(io, &p->eval_sprite_zero, 1u);
    /* The secondary-OAM address is five bits. It advances four times per
       copied sprite and at fetch offsets 0, 1, 2 and 7; a step past 31 wraps
       to 0 and raises the latch, which inhibits further increments and freezes
       fetches on OAM2[0]. A latched counter therefore always reads address 0.
       [HWP.18 obj_eval; NESdev Wiki, PPU sprite evaluation] */
    nesturbator__sio_cross(io);
    oam2_addr = nesturbator__sio_u8(io, &p->oam2_addr, 31u);
    nesturbator__sio_cross(io);
    oam2_overflow = nesturbator__sio_u8(io, &p->oam2_overflow, 1u);
    nesturbator__sio_check(io, oam2_overflow == 0u || oam2_addr == 0u);
    /* The pending $2001 mask and its effect countdown are in-flight state: a
       save taken mid-transition must resume the same three-dot delay. When the
       delay is zero no transition is pending, so the pending value equals the
       applied mask; a save carries that canonical value. [HWP.04] */
    nesturbator__sio_cross(io);
    mask_delay = nesturbator__sio_u8(io, &p->mask_delay, 3u);
    nesturbator__sio_cross(io);
    mask_pending = nesturbator__sio_u8(io, &p->mask_pending, 255u);
    nesturbator__sio_check(io, mask_delay != 0u || mask_pending == mask);
    nesturbator__sio_u64(io, &p->spr_lo);
    nesturbator__sio_u64(io, &p->spr_hi);
    nesturbator__sio_u64(io, &p->spr_cnt);
    /* Only bit 7 of each lane is ever set: it marks a drawing unit. */
    nesturbator__sio_cross(io);
    spr_halted = nesturbator__sio_u64(io, &p->spr_halted);
    nesturbator__sio_check(io, (spr_halted & ~0x8080808080808080ull) == 0u);
    nesturbator__sio_bytes(io, p->sprite_attr, sizeof p->sprite_attr);
    nesturbator__sio_u8(io, &p->spr_zero, 1u);
    nesturbator__sio_cross(io);
    spr_skip = nesturbator__sio_u8(io, &p->spr_skip, 1u);
    /* Pending corruption: 0, or bit 7 with a five-bit seed and bits 5 and 6 clear. */
    nesturbator__sio_cross(io);
    corrupt = nesturbator__sio_u8(io, &p->corrupt, 255u);
    nesturbator__sio_check(io, corrupt == 0u || (corrupt & 0xe0u) == 0x80u);
    nesturbator__sio_u16(io, &p->bus_addr, 0x3fffu);
    nesturbator__sio_u8(io, &p->ale_latch, 255u);
    nesturbator__sio_u8(io, &p->bg_nt, 255u);
    nesturbator__sio_u8(io, &p->bg_at, 3u);
    nesturbator__sio_u8(io, &p->bg_lo, 255u);
    nesturbator__sio_u8(io, &p->bg_hi, 255u);
    nesturbator__sio_u16(io, &p->bg_shift_lo, 0xffffu);
    nesturbator__sio_u16(io, &p->bg_shift_hi, 0xffffu);
    nesturbator__sio_u8(io, &p->at_shift_lo, 255u);
    nesturbator__sio_u8(io, &p->at_shift_hi, 255u);
    nesturbator__sio_u8(io, &p->at_latch_lo, 1u);
    nesturbator__sio_u8(io, &p->at_latch_hi, 1u);
    /* video_output and video_pitch belong to the frame: not saved. */
    nesturbator__sio_cross(io);
    ppu_ticks = nesturbator__sio_u64(io, &p->ppu_ticks);
    /* Bound the next frame's catch-up work and prevent tick arithmetic from wrapping.
       A reset can leave the PPU behind. Deferred $2006 processing at a tile boundary
       can advance it one dot, with PAL's CPU and PPU clocks carrying different phases. */
    nesturbator__sio_check(
        io, io->ticks <= STATE_TICKS_MAX &&
                (ppu_ticks <= io->ticks
                     ? io->ticks - ppu_ticks < nesturbator__frame_ticks(nes)
                     : (nesturbator__is_pal(nes) != 0u ? ppu_ticks - io->ticks <= 10u
                                                       : ppu_ticks - io->ticks == 8u)));
    scanline = nesturbator__sio_u16(io, &p->scanline, p->pre_render_line);
    dot = nesturbator__sio_u16(io, &p->dot, 340u);
    nesturbator__sio_u8(io, &p->odd_frame, 1u);
    nesturbator__sio_u8(io, &p->reset_flag, 1u);
    nesturbator__sio_u8(io, &p->dp_wait, 5u);
    nesturbator__sio_u8(io, &p->fetch_byte, UINT8_MAX);
    /* A skip pixel is pending only before the first visible dots of line 0. */
    nesturbator__sio_check(io, spr_skip == 0u || (scanline == 0u && dot <= 257u));
    /* spr_next is derived from the saved counters and halted bits, not serialized. */
}

static void mapper_io(struct nesturbator__sio *io, struct nesturbator *nes)
{
    /* The mapper, submapper and board are in the header. */
    io->irq = nesturbator__sio_u8(io, &nes->mapper.irq, 1u);
    /* The board registers, in struct field order; the page tables are rebuilt after APPLY. */
    nes->map.ops.state(&nes->mapper, io);
}

/* The body, in the order the format fixes. */
static void body_io(struct nesturbator__sio *io, struct nesturbator *nes)
{
    core_io(io, nes);
    cpu_io(io, &nes->cpu);
    bus_io(io, &nes->bus);
    apu_io(io, nes);
    synth_io(io, &nes->synth);
    if (nesturbator__is_pal(nes) != 0u)
        pal_pcm_io(io, &nes->synth);
    ppu_io(io, nes);
    mapper_io(io, nes);
}

/* ---- Header bytes ---- */

static void put_le(uint8_t *p, uint64_t v, unsigned width)
{
    for (unsigned i = 0u; i < width; ++i)
        p[i] = (uint8_t)(v >> (8u * i));
}

static uint64_t get_le(const uint8_t *p, unsigned width)
{
    uint64_t v = 0u;
    for (unsigned i = 0u; i < width; ++i)
        v |= (uint64_t)p[i] << (8u * i);
    return v;
}

/* CRC-32 over every byte except the CRC field itself. */
static uint32_t state_crc(const uint8_t *b, size_t size)
{
    uint32_t crc = nesturbator__crc32(0u, b, H_STATE_CRC);
    return nesturbator__crc32(crc, b + H_STATE_CRC + 4u, size - (H_STATE_CRC + 4u));
}

size_t nesturbator_state_size(const nesturbator *inst)
{
    struct nesturbator__sio io;
    if (inst == NULL || inst->cart.bytes == NULL)
        return 0u;
    memset(&io, 0, sizeof io);
    io.mode = NESTURBATOR__SIO_SIZE;
    /* SIZE and WRITE only read through the field pointers, and the instance is not a const
       object, so this cast is defined (Pitfall P15). */
    body_io(&io, (struct nesturbator *)inst);
    return STATE_HEADER_SIZE + io.n + inst->cart.prg_ram_size +
           (inst->cart.chr_is_ram != 0u ? STATE_CHR_RAM_SIZE : 0u);
}

size_t nesturbator__state_bounds(const struct nesturbator *inst,
                                 struct nesturbator__state_bound *out, size_t cap)
{
    struct nesturbator__sio io;
    if (inst == NULL || inst->cart.bytes == NULL)
        return 0u;
    memset(&io, 0, sizeof io);
    io.mode = NESTURBATOR__SIO_RECORD;
    io.rec = out;
    io.rec_cap = cap;
    /* RECORD only reads through the field pointers, as SIZE does. */
    body_io(&io, (struct nesturbator *)inst);
    return io.rec_n;
}

nesturbator_status nesturbator_save_state(const nesturbator *inst, void *buf, size_t capacity)
{
    struct nesturbator__sio io;
    uint8_t *b = (uint8_t *)buf;
    size_t size;
    if (inst == NULL || buf == NULL)
        return NESTURBATOR_ERR_ARGUMENT;
    if (inst->cart.bytes == NULL)
        return NESTURBATOR_ERR_STATE_CARTRIDGE;
    size = nesturbator_state_size(inst);
    if (capacity < size)
        return NESTURBATOR_ERR_BUFFER_TOO_SMALL;
    /* Every check has passed: from here the buffer is written. */
    memset(b, 0, STATE_HEADER_SIZE);
    memcpy(b + H_MAGIC, state_magic, sizeof state_magic);
    put_le(b + H_VERSION, NESTURBATOR_STATE_FORMAT_VERSION, 2u);
    put_le(b + H_HEADER_SIZE, STATE_HEADER_SIZE, 2u);
    put_le(b + H_TOTAL_SIZE, size, 4u);
    put_le(b + H_BEHAVIOUR, NESTURBATOR_BEHAVIOUR_REVISION, 4u);
    put_le(b + H_MAPPER, inst->mapper.id, 2u);
    b[H_SUBMAPPER] = inst->mapper.submapper;
    b[H_REGION] = inst->cart.region;
    put_le(b + H_ROM_CRC, inst->cart.rom_crc32, 4u);
    put_le(b + H_FRAME, inst->frame_number, 8u);
    put_le(b + H_TICKS, inst->ticks, 8u);
    b[H_BOARD] = inst->mapper.board;
    memset(&io, 0, sizeof io);
    io.mode = NESTURBATOR__SIO_WRITE;
    io.w = b + STATE_HEADER_SIZE;
    body_io(&io, (struct nesturbator *)inst); /* WRITE only reads the fields, as in state_size */
    if (inst->cart.prg_ram_size != 0u) {
        memcpy(io.w, inst->cart.prg_ram, inst->cart.prg_ram_size);
        io.w += inst->cart.prg_ram_size;
    }
    if (inst->cart.chr_is_ram != 0u)
        memcpy(io.w, inst->cart.chr, STATE_CHR_RAM_SIZE);
    put_le(b + H_STATE_CRC, state_crc(b, size), 4u);
    return NESTURBATOR_OK;
}

nesturbator_status nesturbator_load_state(nesturbator *inst, const void *buf, size_t size)
{
    struct nesturbator__sio io;
    const uint8_t *b = (const uint8_t *)buf;
    const uint8_t *ram;
    int save_changed = 0;
    if (inst == NULL || buf == NULL)
        return NESTURBATOR_ERR_ARGUMENT;
    if (size < STATE_HEADER_SIZE)
        return NESTURBATOR_ERR_STATE_SIZE;
    /* The format check covers the magic and the version only; a bad header size is found after
       the checksum, with the other fields (D-03, D-04). */
    if (memcmp(b + H_MAGIC, state_magic, sizeof state_magic) != 0 ||
        get_le(b + H_VERSION, 2u) != NESTURBATOR_STATE_FORMAT_VERSION)
        return NESTURBATOR_ERR_STATE_FORMAT;
    /* Identity before length: the length depends on the cartridge, so another game's state
       reports the wrong game and not a wrong length. */
    if (inst->cart.bytes == NULL || get_le(b + H_MAPPER, 2u) != inst->mapper.id ||
        b[H_SUBMAPPER] != inst->mapper.submapper || b[H_REGION] != inst->cart.region ||
        b[H_BOARD] != inst->mapper.board || get_le(b + H_ROM_CRC, 4u) != inst->cart.rom_crc32)
        return NESTURBATOR_ERR_STATE_CARTRIDGE;
    if (size != nesturbator_state_size(inst) || get_le(b + H_TOTAL_SIZE, 4u) != size)
        return NESTURBATOR_ERR_STATE_SIZE;
    if (get_le(b + H_STATE_CRC, 4u) != state_crc(b, size))
        return NESTURBATOR_ERR_STATE_CHECKSUM;
    if (get_le(b + H_HEADER_SIZE, 2u) != STATE_HEADER_SIZE)
        return NESTURBATOR_ERR_STATE_INVALID;
    for (size_t i = H_RESERVED; i < STATE_HEADER_SIZE; ++i) {
        if (b[i] != 0u)
            return NESTURBATOR_ERR_STATE_INVALID;
    }
    /* VALIDATE walks the same field lists over the same bytes that APPLY reads, and changes
       nothing in the instance (the primitives pass the field's value along but ignore it), so a
       refused load has written nothing. */
    memset(&io, 0, sizeof io);
    io.mode = NESTURBATOR__SIO_VALIDATE;
    io.r = b + STATE_HEADER_SIZE;
    io.ticks = get_le(b + H_TICKS, 8u);
    /* The next PAL frame targets an absolute tick. A valid frame count cannot run ahead
       of ticks, even when a reset has advanced ticks without completing another frame. */
    if (nesturbator__is_pal(inst) != 0u &&
        get_le(b + H_FRAME, 8u) > io.ticks / NESTURBATOR_PAL_TICKS_PER_FRAME)
        return NESTURBATOR_ERR_STATE_INVALID;
    body_io(&io, inst);
    if (io.bad != 0)
        return NESTURBATOR_ERR_STATE_INVALID;

    /* APPLY cannot fail. */
    ram = io.r;
    /* STATE-05: the battery span inside the state's PRG RAM block is compared before the copy, so
       a load that changes the battery bytes counts once and every other load counts nothing. The
       span sits at the same offset in the instance's allocation and in the state. */
    if (inst->cart.save_size != 0u)
        save_changed = memcmp(inst->cart.save, ram + (size_t)(inst->cart.save - inst->cart.prg_ram),
                              inst->cart.save_size) != 0;
    inst->frame_number = get_le(b + H_FRAME, 8u);
    inst->ticks = io.ticks;
    io.mode = NESTURBATOR__SIO_APPLY;
    io.r = b + STATE_HEADER_SIZE;
    body_io(&io, inst);
    nesturbator__ppu_rebuild_sprite_next(&inst->ppu);
    inst->ppu.busy = (uint8_t)((inst->ppu.mask_delay | inst->ppu.dp_wait) != 0u);
    nesturbator__ppu_rebuild_io_stamp(&inst->ppu);
    /* The $2001 effect-delay fields are serialized: a resumed instance reads
       the saved pending mask and countdown instead of rebuilding them from the
       applied mask. [HWP.04] */
    /* A restored mixed level must be checked on the next CPU clock, even
       when no oscillator or frame-counter event occurs on that clock. */
    inst->apu.mixed_level_valid = 0u;
    /* The NTSC PCM ring is empty at a frame boundary. PAL restored its unread entries. */
    if (nesturbator__is_pal(inst) == 0u) {
        inst->synth.pcm_read = 0u;
        inst->synth.pcm_write = 0u;
        inst->synth.pcm_count = 0u;
    }
    inst->synth.overflow = 0u;
    /* The RAM is copied into the existing allocations, so the pointers a host holds stay valid. */
    if (inst->cart.prg_ram_size != 0u) {
        memcpy(inst->cart.prg_ram, ram, inst->cart.prg_ram_size);
        ram += inst->cart.prg_ram_size;
    }
    if (inst->cart.chr_is_ram != 0u)
        memcpy(inst->cart.chr, ram, STATE_CHR_RAM_SIZE);
    /* Rebuild the pages from the restored registers. The identity check above matched the loaded
       board, so a board exists and this cannot return 0. */
    (void)nesturbator__mapper_load(inst);
    /* map.a12 is the edge filter in front of the board's A12 hook; mapper_load zeroed it. It is
       derived from the PPU address bus, not saved (Pitfall P1). */
    inst->map.a12 = (uint8_t)((inst->ppu.bus_addr >> 12) & 1u);
    if (save_changed != 0)
        inst->save_generation++;
    return NESTURBATOR_OK;
}
