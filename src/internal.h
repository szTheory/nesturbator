/* Declarations shared by the core's source files. Not installed.
   The core holds no mutable static or global variable: all state is here. */
#ifndef NESTURBATOR_INTERNAL_H
#define NESTURBATOR_INTERNAL_H

#include "nesturbator.h"

/* Keep the two constant APU instantiations. Ordinary inline heuristics
   otherwise retain a runtime region check inside the APU hot path. */
#if defined(_MSC_VER)
#define NESTURBATOR__TIMING_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define NESTURBATOR__TIMING_INLINE inline __attribute__((always_inline))
#else
#define NESTURBATOR__TIMING_INLINE inline
#endif
#include "mapper.h"

/* Time unit: one tick is half a master-clock period; NTSC has 24 ticks per
   CPU cycle and 8 per PPU dot (ARCHITECTURE section 2). An average NTSC frame
   is 89341 and a half dots, 714732 ticks, which is exactly the reported frame rate
   39375000/655171 (01-RESEARCH Open Question 1). */
#define NESTURBATOR_TICKS_PER_FRAME 714732u
#define NESTURBATOR_PAL_TICKS_PER_FRAME 1063920u

/* Audio: 352 samples at 48000 Hz per 13125 CPU cycles, that is per 315000
   ticks (D-09, 01-RESEARCH Pattern 2). */
#define NESTURBATOR_AUDIO_SAMPLES_PER_PERIOD 352u
#define NESTURBATOR_AUDIO_TICKS_PER_PERIOD 315000u
#define NESTURBATOR_PAL_AUDIO_SAMPLES_PER_PERIOD 640u
#define NESTURBATOR_PAL_AUDIO_TICKS_PER_PERIOD 709379u
#define NESTURBATOR_SYNTH_TAPS 16u
#define NESTURBATOR_SYNTH_PHASES 32u
#define NESTURBATOR_SYNTH_RING_CAPACITY 1024u

/* Video output size in pixels. */
#define NESTURBATOR_WIDTH 256u
#define NESTURBATOR_HEIGHT 240u

/* Size of each boundary struct as first released: the smallest a caller may
   pass. These equal this build's sizeof except nesturbator_info, which grew
   when mapper was appended; its first released size stays 28. */
#define NESTURBATOR_VERSION_SIZE_V1 ((uint32_t)sizeof(nesturbator_version))
#define NESTURBATOR_CONFIG_SIZE_V1 ((uint32_t)sizeof(nesturbator_config))
#define NESTURBATOR_INFO_SIZE_V1 28u
#define NESTURBATOR_FRAME_SIZE_V1 ((uint32_t)sizeof(nesturbator_frame))
#define NESTURBATOR_INPUT_SIZE_V1 ((uint32_t)sizeof(nesturbator_input))
#define NESTURBATOR_CHEAT_SIZE_V1 ((uint32_t)sizeof(nesturbator_cheat))
#define NESTURBATOR_CART_CHECK_INFO_SIZE_V1 ((uint32_t)sizeof(nesturbator_cartridge_check_info))

enum nesturbator_entry_origin {
    NESTURBATOR_ENTRY_NONE = 0,
    NESTURBATOR_ENTRY_BRK = 1,
    NESTURBATOR_ENTRY_IRQ = 2,
    NESTURBATOR_ENTRY_NMI = 3
};

enum nesturbator_entry_vector {
    NESTURBATOR_ENTRY_VECTOR_NONE = 0,
    NESTURBATOR_ENTRY_VECTOR_IRQ = 1,
    NESTURBATOR_ENTRY_VECTOR_NMI = 2
};

enum nesturbator_nmi_request {
    NESTURBATOR_NMI_NONE = 0,
    NESTURBATOR_NMI_RECOGNIZED = 1,
    NESTURBATOR_NMI_INHIBITED = 2
};

/* 6502 core state (D-10). P is kept exactly as loaded or pulled: flag
   writes touch only their own bits, so bits 4 and 5 change only on a pull.
   nmi_prev is the asserted-high PPU line at the detector sample, nmi_pending
   distinguishes a recognized edge from an inhibited candidate that still
   requires a held input at the next T1. nmi_polled records only recognized
   requests at an instruction poll.
   These historical values are separate from the live PPU line and are
   serialized. irq_captured retains the IRQ level at the same close-edge
   detector sample, distinct from irq_line and the most recent bus-opening
   poll_latch. irq_accepted records a legal instruction poll that accepted the
   IRQ and must survive later I changes or source acknowledgment until the
   next entry arbitration; NMI priority consumes that shared entry event.
   halted_in_read is set for the current read when DMC DMA or the one-shot
   aborted halt stalls that read; bus_read_cycle clears it at the start of
   every read and store_sh reads it after its dummy read to decide whether the
   store keeps the reg & (hi + 1) AND. The bus samples interrupt lines at its
   clock seam.
   The power-on state comes from cartridge load, which sets S, P and PC from
   the reset vector. The CPU runs during every frame. nesturbator__cpu_reset
   runs the soft-reset sequence (I set, S lowered by 3, PC from the vector)
   and clears jammed. */
struct nesturbator__cpu {
    uint16_t pc;
    uint8_t a, x, y, s, p;
    uint8_t nmi_prev, nmi_pending, nmi_polled, irq_line, irq_captured, poll_latch;
    uint8_t irq_accepted;
    uint8_t halted_in_read; /* set when the current read stalls; cleared by the next read */
    uint8_t jammed;         /* set by a JAM opcode; cleared by cpu_reset */
    /* Active interrupt continuation; action is the next unperformed C1-C7
       bus action (BRK starts at C2 because its opcode fetch is already done). */
    uint8_t entry_origin, entry_next_action, entry_vector, entry_vector_low;
};

/* Bus-side state: 2048 bytes of internal RAM, the external open-bus latch
   (the last value driven on the external data bus, D-12) and the serialized
   internal data-bus latch. The two latches differ on a $4015 read: the APU
   status is returned on the internal bus and does not drive the external
   bus. An OAM DMA source read is a memory-only read that drives both latches,
   so a following $4015 activation takes its open-bus bit 5 from the fetched
   byte; a DMC memory get drives only the external latch. */
struct nesturbator__bus {
    uint8_t ram[2048];
    uint8_t open_bus;
    uint8_t internal_bus;
    uint8_t apu_get_put_phase; /* 1: GET, 0: PUT at the current CPU bus cycle. */
    uint8_t oam_dma_pending, oam_dma_page;
    uint8_t input_pending[2], input_buttons[2];
    uint8_t controller_latch[2], controller_shift[2], controller_strobe;
};

struct nesturbator__pulse {
    uint16_t timer;
    uint16_t counter;
    uint8_t reg[4];
    uint8_t phase, length, env_divider, env_decay, env_start, sweep_divider, sweep_reload;
};

struct nesturbator__triangle {
    uint16_t timer, counter;
    uint8_t reg[4];
    uint8_t phase, length, linear, linear_reload, linear_reload_flag;
};

struct nesturbator__noise {
    uint16_t lfsr, counter;
    uint8_t reg[4];
    uint8_t length, env_divider, env_decay, env_start;
};

struct nesturbator__dmc {
    uint16_t timer, counter, address, remaining;
    /* bits clocks through audible and silent eight-bit cycles; silence latches
       the empty-buffer or unavailable-fresh-byte decision for the complete
       output cycle, so a save mid-byte resumes the same next action. */
    uint8_t reg[4], output, shift, bits, silence, sample_buffer, buffer_empty;
    /* The next halt attempt's phase; an eligible write advances it to retry
       on the following CPU cycle. The first load/reload targets GET/PUT. */
    uint8_t irq, dma_pending, dma_halt_phase, dma_load_waiting, enable_delay;
    /* One-shot aborted-halt countdown: 0 inactive, else the number of future
       CPU clocks (1..3) until a single halted read with no sample fetch. A
       stop two or three clocks before a reload schedules it; a CPU write
       consumes it without retrying. Separate from a normal sample request,
       which retries after writes. [HWC.01 rev 23450, Bugs; HWC.19] */
    uint8_t abort_delay;
};

struct nesturbator__apu {
    struct nesturbator__pulse pulse[2];
    struct nesturbator__triangle triangle;
    struct nesturbator__noise noise;
    struct nesturbator__dmc dmc;
    uint8_t enabled;
    uint8_t pulse_clock_phase;
    uint8_t frame_mode, frame_pending_mode, frame_irq_inhibit, frame_irq;
    uint8_t frame_irq_clear_pending;
    uint8_t frame_reset_delay;
    uint32_t frame_cycle;
    uint32_t sample_phase;
    int16_t *sample_output;
    uint32_t sample_limit;
    uint32_t sample_count;
    /* Derived mixer-cache validity, not guest state; invalidated after load. */
    uint8_t mixed_level_valid;
};

typedef void (*nesturbator__transition_sink)(void *context, uint64_t cpu_cycle, int32_t level);

/* Per-instance band-limited synthesis, filters, and caller-frame staging. The
   impulse cursor advances only when the 48 kHz sample clock emits a sample. */
struct nesturbator__synth {
    int32_t mixed_level;
    int64_t impulse[NESTURBATOR_SYNTH_TAPS];
    uint8_t impulse_head;
    int64_t integrator_q15;
    int64_t hp_input_q30[2];
    int64_t hp_output_q30[2];
    int64_t lp_output_q30;
    int16_t pcm[NESTURBATOR_SYNTH_RING_CAPACITY];
    uint16_t pcm_read, pcm_write, pcm_count;
    uint8_t overflow;
};

struct nesturbator__ppu {
    uint8_t control, mask, status, oam_addr;
    uint8_t address_latch, fine_x, read_buffer;
    /* The last value on the PPU I/O bus, as written or read; it reads as zero once it has decayed
       (see nesturbator__ppu_io_bus). Read it through that helper, never directly. */
    uint8_t io_bus;
    uint8_t vblank_suppress;
    uint16_t v, t;
    uint8_t nametable[2048];
    uint8_t palette[32];
    uint8_t oam[256];
    uint8_t secondary_oam[32];
    uint8_t eval_count, eval_n, eval_m, eval_remaining;
    uint8_t eval_copy_remaining;
    uint8_t eval_latch, eval_done;
    uint8_t eval_sprite_zero; /* set when slot 0 holds sprite zero; no other slot is read */
    /* Secondary-OAM address counter and overflow latch. The counter advances
       four times per copied sprite during evaluation and four times per fetch
       slot at 8-dot offsets 0, 1, 2 and 7; a step past 31 wraps to 0 and raises
       the latch, which inhibits further increments and freezes fetches on
       OAM2[0]. Only the address resets at evaluation start and dot 257; the
       latch clears at dots 63, 255 and 339 while rendering is enabled and is
       not the $2002 sprite-overflow bit. Serialized with the state format 7
       bump. [HWP.18 obj_eval; NESdev Wiki, PPU sprite evaluation] */
    uint8_t oam2_addr, oam2_overflow;
    /* A $2001 write that changes the rendering enable (bits 4-3) while the PPU
       is on an active line takes effect after the documented effect delay of
       about three dots; the pending register value and its countdown are
       in-flight state. When no transition is pending the pending value equals
       the applied mask. Serialized with the state format 7 bump. [HWP.04] */
    uint8_t mask_pending, mask_delay;
    /* The eight sprite output units, packed one per byte lane: lane i (byte i of each word) is
       secondary-OAM slot i. spr_lo and spr_hi are the two pattern planes, bit 7 of a lane being
       the pixel output now. spr_cnt is the sprite's X, held unchanged until the unit starts and
       zero afterwards. spr_halted has bit 7 of a lane set while that unit is drawing (its
       shifter moves and its output counts) and no other bit ever set; a lane that is not set is
       waiting for its X. The counters keep counting through forced blanking and the shifters
       hold their bits while rendering is off, and dot 339 starts the counters only while
       rendering is on, so a unit can be left drawing. [NESdev forum t=26291: counters start
       when rendering is on at dot 339 and run to expiry, shifters clock only on visible lines
       while rendering is on; AccuracyCoin Stale Sprite Shift Regs, asm lines 2996-3125] */
    uint64_t spr_lo, spr_hi, spr_cnt, spr_halted;
    uint8_t sprite_attr[8];
    /* Sprite zero occupies lane 0 for the line being drawn. */
    uint8_t spr_zero;
    /* A dot-340 skip pixel is pending (written and validated here, first used by a later plan). */
    uint8_t spr_skip;
    /* Bit 7 pending, bits 0-4 seed for the OAM corruption a mid-line rendering change leaves;
       armed and applied in ppu.c (corruption_seed, corruption_apply). */
    uint8_t corrupt;
    /* Derived, not saved: X of the next waiting unit, 256 when none, or 1 while spr_skip is set.
       Rebuilt after a state load. */
    uint16_t spr_next;
    /* Derived, not saved: 1 while spr_lo | spr_hi is not zero, so the per-dot paths test one byte.
       Kept exact wherever the shifters change; rebuilt after a state load. */
    uint8_t spr_live;
    /* Fetch pipeline state. NESdev "PPU rendering": the PPU puts a 14-bit address on its pins,
       an ALE latch keeps the low 8 bits for the read dot, and each background tile is fetched
       as nametable, attribute, pattern low and pattern high bytes. Two 16-bit shifters hold
       pattern bits and two 8-bit shifters hold attribute bits, each fed by a 1-bit latch. */
    uint16_t bus_addr;
    uint8_t ale_latch;
    uint8_t bg_nt, bg_at, bg_lo, bg_hi;
    uint16_t bg_shift_lo, bg_shift_hi;
    uint8_t at_shift_lo, at_shift_hi, at_latch_lo, at_latch_hi;
    uint16_t *video_output;
    uint32_t video_pitch;
    uint64_t ppu_ticks;
    /* The value ppu_ticks had when io_bus was last set. Not saved: the saved age is derived. */
    uint64_t io_bus_stamp;
    uint16_t scanline;
    uint16_t dot;
    uint8_t odd_frame;
    /* Set by a soft reset, cleared at scanline 261 dot 1: while set, writes to
       $2000, $2001, $2005 and $2006 are dropped. Load and unload zero the PPU,
       so power-on has no such window (D-17). */
    uint8_t reset_flag;
    /* Derived timing profile, refreshed from the loaded cartridge before a PPU step. These
       values are not serialized; PAL snapshots are fenced and NTSC retains its 8-tick path. */
    uint8_t dot_ticks;
    uint16_t pre_render_line;
    /* $2007 data port: dots left until a rendering-time read loads the buffer
       and the byte the last fetch read left on the pins. Both bytes are saved. */
    uint8_t dp_wait, fetch_byte;
    /* Derived, not saved: nonzero while mask_delay or dp_wait is. */
    uint8_t busy;
};

/* The PPU I/O bus holds its last value for 160000 dots, then reads zero. The decay is modelled
   at the conservative 30 ms end of the measured 3-30 ms range, without platform time sources.
   [HWP.04] NTSC dots are eight ticks; PAL dots are ten. The subtraction wraps, so a stamp moved
   below zero by nesturbator__ppu_io_set_age still gives the age it was given. */
#define NESTURBATOR__PPU_IO_DECAY_DOTS 160000u

/* Dots since the bus byte was set, capped at the decay limit. */
static inline uint32_t nesturbator__ppu_io_age(const struct nesturbator__ppu *p)
{
    uint64_t delta = p->ppu_ticks - p->io_bus_stamp;
    uint64_t age = p->dot_ticks == 10u ? delta / 10u : delta >> 3;
    return age < NESTURBATOR__PPU_IO_DECAY_DOTS ? (uint32_t)age : NESTURBATOR__PPU_IO_DECAY_DOTS;
}

/* The bus byte with the decay applied. */
static inline uint8_t nesturbator__ppu_io_bus(const struct nesturbator__ppu *p)
{
    return nesturbator__ppu_io_age(p) < NESTURBATOR__PPU_IO_DECAY_DOTS ? p->io_bus : 0u;
}

/* A register access puts a value on the bus and restarts the decay. */
static inline void nesturbator__ppu_io_set(struct nesturbator__ppu *p, uint8_t value)
{
    p->io_bus = value;
    p->io_bus_stamp = p->ppu_ticks;
}

/* Gives the byte the age a loader or a test wants (at most the decay limit). */
static inline void nesturbator__ppu_io_set_age(struct nesturbator__ppu *p, uint32_t age)
{
    uint64_t ticks = p->dot_ticks == 10u ? (uint64_t)age * 10u : (uint64_t)age << 3;
    p->io_bus_stamp = p->ppu_ticks - ticks;
}

/* Moves ppu_ticks and keeps the age of the bus byte, as a running PPU would. */
static inline void nesturbator__ppu_set_ticks(struct nesturbator__ppu *p, uint64_t ticks)
{
    p->io_bus_stamp += ticks - p->ppu_ticks;
    p->ppu_ticks = ticks;
}

struct nesturbator__cartridge {
    uint8_t *bytes;
    size_t size;
    uint8_t *prg;
    size_t prg_size;
    uint8_t *chr;
    uint8_t *prg_ram;
    size_t prg_ram_size; /* the whole PRG-RAM allocation, laid out [V work][N NVRAM] (D-06) */
    uint8_t *save;       /* the battery span: prg_ram + V, or NULL */
    size_t save_size;    /* N */
    size_t chr_size;     /* CHR-ROM size the loader validated, or 8192 for CHR-RAM */
    /* The writable CHR RAM and its size, or NULL and 0: chr itself on a CHR RAM board, and a
       buffer of its own beside CHR ROM on mapper 119. */
    uint8_t *chr_ram;
    size_t chr_ram_size;
    uint8_t chr_is_ram;
    uint8_t m2_delta; /* additional half-master ticks per M2 interval */
    uint8_t region;   /* enum nesturbator_region; NTSC when no cartridge is loaded */
    /* CRC-32 of the 16 header bytes (byte 15 counted as zero), the PRG ROM and the CHR ROM (not CHR
       RAM, not the trainer), set once by nesturbator_load_cartridge. A state carries it as the
       ROM's identity. */
    uint32_t rom_crc32;
};

/* Machine profile: values that differ between chips of the same model
   (D-14). ANE (0x8B) computes A = (A | ane_magic) & X & imm and LXA (0xAB)
   computes A = X = (A | lxa_magic) & imm. */
struct nesturbator__profile {
    uint8_t ane_magic;
    uint8_t lxa_magic;
};

/* NTSC RP2A03G: both constants are 0xEE. The 65x02 nes6502 vectors fit 0xEE
   in all 10000 tests of each opcode, and the NESdev Wiki "CPU unofficial
   opcodes" (revision 23975) describes the constant as chip dependent. LXA's
   value is settled against a console test ROM in Phase 3 (deferred). */
#define NESTURBATOR_RP2A03G_ANE_MAGIC 0xEEu
#define NESTURBATOR_RP2A03G_LXA_MAGIC 0xEEu

/* One validated read-time substitution. Host configuration, not machine
   state: never serialized. */
struct nesturbator__cheat_entry {
    uint16_t address;
    uint8_t value;
    uint8_t compare;
    uint8_t has_compare;
};

struct nesturbator {
    nesturbator_allocator allocator; /* copy of the config's, defaults filled in */
    uint64_t frame_number;           /* frames run since power-on, restored by a state load */
    /* CPU bus writes that reached the battery span since create (D-12). Only
       create zeroes it: load, reset and unload leave it, so a host cache cannot
       miss a change after a reload. */
    uint64_t save_generation;
    uint64_t ticks;              /* ticks run since power-on, restored by a state load */
    struct nesturbator__cpu cpu; /* the 6502 */
    struct nesturbator__bus bus; /* RAM and the open-bus latch */
    struct nesturbator__apu apu;
    struct nesturbator__synth synth;
    nesturbator__transition_sink transition_sink;
    void *transition_sink_context;
    struct nesturbator__ppu ppu;
    struct nesturbator__cartridge cart;
    struct nesturbator__mapper mapper; /* board registers: a soft reset keeps them, except
                                          where the board has ops.reset */
    struct nesturbator__map map;       /* derived pages, rebuilt by mapper_load */
    /* CPU bus cycles run since load: kept by nesturbator_reset, zeroed by load
       and unload. Unlike ticks / 24 it is correct on every region (D-04). A
       write's stamp for the mapper hook is this count minus one, the zero-based
       index of the write's own cycle (D-14). */
    uint64_t cpu_cycle;
    struct nesturbator__profile profile; /* chip-dependent constants */
    uint32_t audio_rem;                  /* sample fraction carried over, in units
                                            of 1/315000 sample per tick */
    /* Read-time ROM substitution (CHEAT-01). Host configuration: kept by reset
       and state load, cleared by a successful load and by unload, never
       serialized. Zero from create, so an empty table is the default. */
    uint32_t cheat_count;
    struct nesturbator__cheat_entry cheats[NESTURBATOR_CHEAT_MAX];
};

static inline uint8_t nesturbator__is_pal(const struct nesturbator *nes)
{
    return (uint8_t)(nes->cart.region == NESTURBATOR_REGION_PAL);
}

static inline uint32_t nesturbator__frame_ticks(const struct nesturbator *nes)
{
    return nesturbator__is_pal(nes) != 0u ? NESTURBATOR_PAL_TICKS_PER_FRAME
                                          : NESTURBATOR_TICKS_PER_FRAME;
}

static inline uint32_t nesturbator__sample_ticks_numerator(const struct nesturbator *nes)
{
    return nesturbator__is_pal(nes) != 0u ? NESTURBATOR_PAL_AUDIO_SAMPLES_PER_PERIOD
                                          : NESTURBATOR_AUDIO_SAMPLES_PER_PERIOD;
}

static inline uint32_t nesturbator__sample_ticks_denominator(const struct nesturbator *nes)
{
    return nesturbator__is_pal(nes) != 0u ? NESTURBATOR_PAL_AUDIO_TICKS_PER_PERIOD
                                          : NESTURBATOR_AUDIO_TICKS_PER_PERIOD;
}

/* Applies the host's read-time substitution table to a CPU read-cycle value.
   Only $8000-$FFFF is eligible. The first entry whose address matches and
   whose compare is absent or equal to the original byte wins. One fast-path
   branch keeps an empty table at the cost of a load and a compare. */
static inline uint8_t nesturbator__cheat_read(const struct nesturbator *nes, uint16_t addr,
                                              uint8_t value)
{
    if (nes->cheat_count != 0u && addr >= 0x8000u) {
        for (uint32_t i = 0u; i < nes->cheat_count; ++i) {
            const struct nesturbator__cheat_entry *cheat = &nes->cheats[i];
            if (cheat->address == addr && (cheat->has_compare == 0u || cheat->compare == value))
                return cheat->value;
        }
    }
    return value;
}

/* A 1 KiB PRG page by bank number. A true modulo against the loader-validated
   size, because NES2 sizes need not be powers of two, so a register value
   cannot point outside the allocation (D-03). */
static inline const uint8_t *nesturbator__map_prg(const struct nesturbator *nes, uint32_t bank_1k)
{
    return nes->cart.prg + (size_t)(bank_1k % (uint32_t)(nes->cart.prg_size / 1024u)) * 1024u;
}

/* A 1 KiB CHR page by bank number; the same modulo rule. */
static inline uint8_t *nesturbator__map_chr(const struct nesturbator *nes, uint32_t bank_1k)
{
    return nes->cart.chr + (size_t)(bank_1k % (uint32_t)(nes->cart.chr_size / 1024u)) * 1024u;
}

/* Nametable mirroring from the header bit: flags 6 bit 0 set is vertical
   {0,1,0,1}, clear is horizontal {0,0,1,1}. Source: NESdev Wiki "INES"
   [HWP.14]. */
static inline void nesturbator__map_header_mirroring(struct nesturbator *nes)
{
    struct nesturbator__map *map = &nes->map;
    if ((nes->cart.bytes[6] & 1u) != 0u) {
        map->nt[0] = 0u;
        map->nt[1] = 1u;
        map->nt[2] = 0u;
        map->nt[3] = 1u;
    } else {
        map->nt[0] = 0u;
        map->nt[1] = 0u;
        map->nt[2] = 1u;
        map->nt[3] = 1u;
    }
}

/* $6000-$7FFF as one 8 KiB bank of PRG RAM, or as NULL pages (open bus reads,
   dropped writes) when ram_8k is NULL. */
static inline void nesturbator__map_prg_ram_8k(struct nesturbator *nes, uint8_t *ram_8k)
{
    for (uint32_t i = 8u; i < 16u; ++i) {
        uint8_t *ram = ram_8k != NULL ? ram_8k + (i - 8u) * 1024u : NULL;
        nes->map.cpu_r[i] = ram;
        nes->map.cpu_w[i] = ram;
    }
}

/* $6000-$7FFF is bank 0 of PRG RAM when the loader allocated any. */
static inline void nesturbator__map_prg_ram(struct nesturbator *nes)
{
    nesturbator__map_prg_ram_8k(nes, nes->cart.prg_ram);
}

/* One 8 KiB CHR bank into the pattern-table pages; writable only for CHR-RAM. */
static inline void nesturbator__map_chr_8k(struct nesturbator *nes, uint32_t bank_8k)
{
    for (uint32_t i = 0u; i < 8u; ++i) {
        nes->map.chr_r[i] = nesturbator__map_chr(nes, bank_8k * 8u + i);
        nes->map.chr_w[i] =
            nes->cart.chr_is_ram != 0u ? nesturbator__map_chr(nes, bank_8k * 8u + i) : NULL;
    }
}

/* One 4 KiB CHR bank into pattern-table half 0 ($0000) or 1 ($1000); writable
   only for CHR-RAM, as the 8 KiB helper is. */
static inline void nesturbator__map_chr_4k(struct nesturbator *nes, uint32_t half, uint32_t bank_4k)
{
    for (uint32_t i = 0u; i < 4u; ++i) {
        nes->map.chr_r[half * 4u + i] = nesturbator__map_chr(nes, bank_4k * 4u + i);
        nes->map.chr_w[half * 4u + i] =
            nes->cart.chr_is_ram != 0u ? nesturbator__map_chr(nes, bank_4k * 4u + i) : NULL;
    }
}

/* A CPU read of $4020-$FFFF through the page table. A NULL page is open bus
   (D-03), and so is everything below $4020, which has no page (WR-03). */
static inline uint8_t nesturbator__map_cpu_read(struct nesturbator *nes, uint16_t addr)
{
    const uint8_t *page;
    if (addr < 0x4020u)
        return nes->bus.open_bus;
    page = nes->map.cpu_r[(addr - 0x4000u) >> 10];
    return page != NULL ? page[addr & 0x3ffu] : nes->bus.open_bus;
}

/* One CPU read cycle at addr: advances time by one CPU cycle and returns the
   value on the data bus (src/bus.c in the library). */
uint8_t nesturbator__bus_read(struct nesturbator *nes, uint16_t addr);
uint8_t nesturbator__bus_read_sync(struct nesturbator *nes, uint16_t addr);
/* One CPU write cycle of value to addr (src/bus.c in the library). */
void nesturbator__bus_write(struct nesturbator *nes, uint16_t addr, uint8_t value);
/* dmc_sample_ready is 0 on the resumed read immediately after a DMC memory
   get and 1 everywhere else: a just-fetched byte is not visible to the
   immediately following output edge (inferred early-G ordering, HWC.19). The
   synchronous bus owns the argument; it cannot cross a public save boundary. */
void nesturbator__apu_clock(struct nesturbator *nes, uint8_t dmc_sample_ready);

/* The one writer of cpu.irq_line: the frame IRQ (unless inhibited), the DMC IRQ
   and the board's IRQ ORed. Every source calls it when it changes (NESdev "IRQ"). */
void nesturbator__irq_update(struct nesturbator *nes);
void nesturbator__apu_write(struct nesturbator *nes, uint16_t addr, uint8_t value);
void nesturbator__apu_finish_fc_gmk_clock(struct nesturbator *nes, uint64_t cpu_cycle);
void nesturbator__apu_set_transition_sink(struct nesturbator *nes,
                                          nesturbator__transition_sink sink, void *context);
uint8_t nesturbator__apu_channel_level(const struct nesturbator *nes, unsigned channel);
uint8_t nesturbator__apu_status_read(struct nesturbator *nes);
uint16_t nesturbator__apu_mixed_level(const struct nesturbator *nes);
void nesturbator__apu_begin_frame(struct nesturbator *nes, int16_t *samples, uint32_t count);
void nesturbator__apu_end_frame(struct nesturbator *nes);
void nesturbator__synth_reset(struct nesturbator *nes);

/* The no-cartridge power-on state, shared by create and unload (src/instance.c).
   Leaves allocator, profile, transition sink, cart and save_generation alone. */
void nesturbator__power_on_no_cartridge(struct nesturbator *nes);
void nesturbator__synth_transition(struct nesturbator *nes, int32_t level);
void nesturbator__synth_sample(struct nesturbator *nes);
uint32_t nesturbator__synth_drain(struct nesturbator *nes, int16_t *out, uint32_t count);
extern const int16_t nesturbator__synth_kernel[NESTURBATOR_SYNTH_PHASES][NESTURBATOR_SYNTH_TAPS];
extern const uint16_t nesturbator__pulse_mix[31];
extern const uint16_t nesturbator__tnd_mix[16][16][128];
void nesturbator__ppu_refresh_timing_profile(struct nesturbator *nes);
void nesturbator__ppu_run_until(struct nesturbator *nes, uint64_t ticks);
/* Rebuild the derived spr_next from the counters and halted bits after a state load. */
void nesturbator__ppu_rebuild_sprite_next(struct nesturbator__ppu *ppu);
/* After a state load: turns the saved age, held in io_bus_stamp, into the stamp. */
void nesturbator__ppu_rebuild_io_stamp(struct nesturbator__ppu *ppu);
uint8_t nesturbator__ppu_read(struct nesturbator *nes, uint16_t addr);
/* A PPU read with its fetch source (enum nesturbator__ppu_source). The old
   entry point above is a wrapper that passes NESTURBATOR__PPU_OTHER. */
uint8_t nesturbator__ppu_fetch(struct nesturbator *nes, uint16_t addr, uint8_t source);
/* The hooked fetch path for a board that watches pattern reads or the richer
   fetch hook. Kept out of the common entry point so its prologue does not tax
   every read on boards that watch neither. */
uint8_t nesturbator__ppu_fetch_slow(struct nesturbator *nes, uint16_t addr, uint8_t source,
                                    uint16_t watch);
void nesturbator__ppu_write(struct nesturbator *nes, uint16_t addr, uint8_t value);
/* The physical /NMI pin asserts when PPUSTATUS.7 and PPUCTRL.7 are set.
   Keep the asserted-high view local to each per-cycle caller. [HWP.03] */
static inline uint8_t nesturbator__ppu_nmi_line(const struct nesturbator *nes)
{
    return (uint8_t)((nes->ppu.status & nes->ppu.control & 0x80u) != 0u);
}
void nesturbator__ppu_status_read_begin(struct nesturbator *nes, uint8_t suppress_vblank);
uint8_t nesturbator__ppu_status_read_finish(struct nesturbator *nes, uint8_t early_vblank);
uint8_t nesturbator__ppu_status_read(struct nesturbator *nes, uint8_t early_vblank);
uint8_t nesturbator__ppu_register_read(struct nesturbator *nes, uint16_t reg);
void nesturbator__ppu_register_write(struct nesturbator *nes, uint16_t reg, uint8_t value);

/* Runs one whole instruction, opcode fetch to last cycle (D-11). */
void nesturbator__cpu_step(struct nesturbator *nes);
/* Private interrupt-entry stages shared by cpu_step and owned cutpoint tests.
   One action advances exactly one completed production bus access. */
void nesturbator__cpu_entry_begin(struct nesturbator *nes, enum nesturbator_entry_origin origin);
uint8_t nesturbator__cpu_entry_action(struct nesturbator *nes);
void nesturbator__cpu_entry_drain(struct nesturbator *nes);

/* Soft reset of the CPU: I set, seven bus cycles, S lowered by 3, PC from
   $FFFC/$FFFD, jammed and the poll latch cleared (src/cpu.c). */
void nesturbator__cpu_reset(struct nesturbator *nes);

/* Soft reset of the PPU (src/ppu.c): top of the picture, registers and latches
   cleared, write-ignore flag set. Run nesturbator__ppu_run_until first. */
void nesturbator__ppu_reset(struct nesturbator *nes);

/* Soft reset of the APU (src/apu.c): silenced, IRQs and DMC DMA latches cleared,
   the last $4017 write re-applied. */
void nesturbator__apu_reset(struct nesturbator *nes);

/* Schedules the one-shot aborted halt when a reader stop lands two or three
   CPU clocks before the output boundary that would arm the reload. Shared by
   an explicit $4015 disable and a non-looping last-byte completion. The halt
   repeats the parked CPU read once and fetches no sample. [HWC.01 rev 23450,
   Bugs; HWC.19] */
void nesturbator__dmc_stop_window(struct nesturbator *nes);

/* Validates an input struct's size tag before any other field is read.
   's' points at the struct; 'first' is its first released size; 'ours' is
   sizeof in this build. Returns NESTURBATOR_OK or
   NESTURBATOR_ERR_STRUCT_SIZE. */
nesturbator_status nesturbator__check_size_in(const void *s, uint32_t first, uint32_t ours);
/* Writes min(caller size, ours) bytes of a fully built output struct whose own
   size field already holds the caller's value (src/instance.c). */
void nesturbator__write_out(void *out, const void *full, uint32_t ours);
void nesturbator__controller_begin_frame(struct nesturbator *nes);

/* One field of the state whose value range is narrower than its type, or that takes part in a
   cross-field rule (src/state.c, test entry point for tests/core/test_state_reject.c). offset is
   the field's byte offset in the state, width its size in bytes. lo and hi are the inclusive legal
   range; hi is signed so a signed field's upper bound compares correctly, and an unsigned 64-bit
   field, which has no bound, records INT64_MAX. cross is 1 for a participant in a cross-field
   rule (the synthesis sum, ppu_ticks, status bits, eval_count and eval_copy_remaining). */
struct nesturbator__state_bound {
    size_t offset;
    uint8_t width;
    uint8_t is_signed;
    uint8_t cross;
    int64_t lo;
    int64_t hi;
};

/* Writes up to cap records of the loaded cartridge's state layout to out (out may be NULL) and
   returns the number of records, which may exceed cap; 0 without a cartridge. Changes nothing. */
size_t nesturbator__state_bounds(const struct nesturbator *inst,
                                 struct nesturbator__state_bound *out, size_t cap);

/* CRC-32 (Ethernet; reflected polynomial 0xEDB88320) as an update function: feeding a then b
   gives the CRC of a followed by b. Start with crc 0. Accepts a NULL p when n is 0 (src/crc32.c).
 */
uint32_t nesturbator__crc32(uint32_t crc, const uint8_t *p, size_t n);

/* The no-cartridge test card: native pixel at column x, row y (D-01, D-02). */
uint16_t nesturbator__test_pixel(uint32_t x, uint32_t y);

/* Native pixel to XRGB8888 0x00RRGGBB, generated by tools/palgen from NTSC
   signal facts (D-12, D-13). */
extern const uint32_t nesturbator__palette_ntsc[512];

#endif /* NESTURBATOR_INTERNAL_H */
