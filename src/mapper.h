/* The per-board cartridge interface (MAP-01). A board is a small module that
   fills the ops below and owns its bank registers in nesturbator__mapper. The
   bus and the PPU look up the page tables and the four-entry nametable map in
   nesturbator__map, and call a hook only when its bit in map.watch is set. The
   PPU never names a board. The bus and the APU name one only for FC-GMK audio.
   Source: NESdev Wiki "Cartridge connector", "Bus conflict" and "IRQ".

   The ops table has no audio hook. For FC-GMK the APU asks
   nesturbator__mapper_fc_gmk_audio_level directly, and the bus commits the
   combined level once per CPU clock: after cpu_clock on a read cycle, and after
   any board register write on a write cycle.

   Hook rules: a hook receives time as an argument and never reads nes->ticks.
   The one exception is ppu_a12, which may read nes->cpu_cycle, the count of
   completed CPU cycles, as its M2 fall clock: inside a hook it is the number of
   M2 falls strictly before the dot (D-05), and it is correct on every region.
   It never advances time, touches the bus or allocates. It updates only
   nes->mapper and may call nesturbator__irq_update; the exception is that the
   FC-GMK hooks also clear nes->apu.mixed_level_valid when the expansion level
   may have changed. A member is called only when its watch bit is set, never
   chosen by a NULL test, so a board leaves the members it does not watch
   NULL. The one exception is reset, which follows no bus event and has no watch
   bit: nesturbator_reset calls it when it is not NULL. */
#ifndef NESTURBATOR_MAPPER_H
#define NESTURBATOR_MAPPER_H

#include <stdint.h>

struct nesturbator;
struct nesturbator__sio;
struct nesturbator__mapper;

/* Events a board asks the core to report. */
#define NESTURBATOR_WATCH_CPU_WRITE 1u
#define NESTURBATOR_WATCH_BUS_CONFLICT 2u
#define NESTURBATOR_WATCH_PPU_A12 4u
#define NESTURBATOR_WATCH_PPU_READ 8u
#define NESTURBATOR_WATCH_CPU_CLOCK 16u
#define NESTURBATOR_WATCH_CPU_READ 32u
#define NESTURBATOR_WATCH_CPU_NOTIFY 64u
#define NESTURBATOR_WATCH_PPU_FETCH 128u
#define NESTURBATOR_WATCH_PPU_NT_WRITE 256u

/* Where a PPU read came from, so a board can tell a sprite fetch from a
   background fetch of the same address. */
enum nesturbator__ppu_source {
    NESTURBATOR__PPU_NT = 0,
    NESTURBATOR__PPU_AT,
    NESTURBATOR__PPU_BG_PATTERN,
    NESTURBATOR__PPU_SPR_PATTERN,
    NESTURBATOR__PPU_PPUDATA,
    NESTURBATOR__PPU_OTHER
};

/* The four documented nametable sources stored in map.nt[]. */
#define NESTURBATOR__NT_CIRAM0 0u
#define NESTURBATOR__NT_CIRAM1 1u
#define NESTURBATOR__NT_EXRAM 2u
#define NESTURBATOR__NT_FILL 3u

struct nesturbator__mapper_ops {
    /* Sets map.watch. Registers are zero from the loader's memset and kept by a
       state load, so init does not touch them. */
    void (*init)(struct nesturbator *nes);
    /* Page tables and nt[] from the bank registers. */
    void (*rebuild)(struct nesturbator *nes);
    /* A CPU write to $4020-$FFFF; cpu_cycle is the zero-based index of the write's own cycle,
       counted from load (nes->cpu_cycle - 1 once the cycle has run). Consecutive writes differ
       by one. */
    void (*cpu_write)(struct nesturbator *nes, uint16_t addr, uint8_t value, uint64_t cpu_cycle);
    /* The PPU address bus bit 12 changed to level at PPU tick tick. */
    void (*ppu_a12)(struct nesturbator *nes, uint8_t level, uint64_t tick);
    /* A PPU pattern read. The handler returns the byte for this read. */
    uint8_t (*ppu_read)(struct nesturbator *nes, uint16_t addr);
    /* Visits the board's registers in struct field order through the state primitives of
       state.h (SIZE, WRITE, VALIDATE and APPLY), each with its legal maximum. Mandatory on every
       board: a board without registers visits nothing. A state save carries these bytes after
       mapper.irq; the page tables are derived and rebuilt after a load. */
    void (*state)(struct nesturbator__mapper *m, struct nesturbator__sio *io);
    /* Completed CPU cycle, before close-edge bus effects and IRQ capture.
       The stamp matches a CPU write on the same cycle. */
    void (*cpu_clock)(struct nesturbator *nes, uint64_t cpu_cycle);
    /* A CPU read of $2002 or $4020-$FFFF. value is what the bus would return;
       the handler returns the byte for this read. */
    uint8_t (*cpu_read)(struct nesturbator *nes, uint16_t addr, uint8_t value);
    /* A CPU write to exactly $2000, $2001 or $4014, before the PPU applies it.
       Mirrors ($2008, $2009, ...) are not reported. */
    void (*cpu_notify)(struct nesturbator *nes, uint16_t addr, uint8_t value);
    /* A PPU read with its fetch source. value is what the core would return;
       the handler returns the byte for this read. */
    uint8_t (*ppu_fetch)(struct nesturbator *nes, uint16_t addr, uint8_t source, uint8_t value);
    /* A nametable or attribute write to a table mapped to ExRAM or fill. */
    void (*ppu_nt_write)(struct nesturbator *nes, uint16_t addr, uint8_t value);
    /* The console's reset line, for a board that is wired to it: nesturbator_reset calls this
       after the PPU reset and before the CPU reads the reset vector, then rebuild. NULL on every
       other board, whose registers a reset keeps. */
    void (*reset)(struct nesturbator *nes);
};

struct nesturbator__psg_5b {
    uint32_t noise_lfsr;
    uint16_t tone_count[3], envelope_count;
    uint8_t select, regs[14], tone_outputs, noise_count;
    uint8_t envelope_subcycle, envelope_level, envelope_up, envelope_hold;
};

/* Serialisable board state: no pointers. */
struct nesturbator__mapper {
    uint16_t id;
    uint8_t submapper;
    uint8_t irq;   /* the board's IRQ line, ORed in by nesturbator__irq_update */
    uint8_t board; /* Explicit host board selection, or NESTURBATOR_BOARD_DEFAULT. */
    union {
        struct {
            uint8_t unused; /* NROM has no registers; C17 forbids an empty union */
        } nrom;
        struct {
            uint8_t bank; /* 16 KiB bank at $8000: the raw written byte */
        } uxrom;
        struct {
            uint8_t bank; /* 8 KiB CHR bank: the raw written byte */
        } cnrom;
        struct {
            uint8_t bank; /* xxPP xxCC (PRG and CHR bank selects). */
        } gxrom;
        struct {
            uint8_t bank; /* xxxx xxLH */
        } j87;
        struct {
            uint8_t bank; /* .... PCCC */
        } nina;
        struct {
            uint8_t bank; /* CCCC LLPP */
        } colordreams;
        struct {
            uint8_t bank; /* xxxM xPPP: the raw written byte */
        } axrom;
        /* Mapper 71: the 16 KiB bank at $8000, the low four bits of the last
           write to $C000-$FFFF, and the mirroring choice (0 header, 1 and 2
           one-screen page 0 and 1). */
        struct {
            uint8_t prg, mirror;
        } camerica;
        /* Zero is the power-on state, so the loader's memset needs no init write
           (D-16). control_x holds Control XOR $0C, so zero is the power-on Control
           $0C: PRG mode 3, one-screen lower, 8 KiB CHR (NESdev Wiki "MMC1").
           last_write holds the last hook stamp plus one, so zero means never
           written. nesturbator_reset keeps every field, because the cartridge
           sees no reset line. */
        struct {
            uint8_t shift, count, control_x, chr0, chr1, prg;
            uint64_t last_write;
        } mmc1;
        /* Zero is the power-on state (D-08), so init writes no register. select is
           the last $8000 byte; r[] holds R0-R7 as written (the masks are applied at
           rebuild); mirror is the last $A000 byte; a001_x is the last $A001 byte XOR
           $80, so zero is RAM enabled (bit 7) and writable (bit 6 clear): NESdev Wiki
           "MMC3" leaves the $A001 power-on state unspecified, and games and test ROMs
           need RAM to work without a write (D-08). latch, counter, reload and
           irq_enable are the scanline counter. a12 is the board's own last A12 level
           and low_cycle is nes->cpu_cycle at its last A12 fall, zero meaning low
           since load. outer is the block register of the multicarts, mappers 37
           and 47, zero at power-on and on every other MMC3 board. nesturbator_reset
           keeps every field but outer: the MMC3 sees no reset line. */
        struct {
            uint8_t select, r[8], mirror, a001_x, latch, counter, reload, irq_enable, a12;
            uint64_t low_cycle;
            uint8_t outer;
        } mmc3;
        /* MMC2 mapper 9: PRG selector, four CHR selectors, mirror bit and the
           two FE/FD latches. These eight bounded bytes are serialized in order. */
        struct {
            uint8_t prg, chr[4], mirror, latch[2];
        } mmc2;
        /* Mapper 33, Taito TC0190: two 6-bit PRG banks at $8000 and $A000,
           six CHR bank registers (two 2 KiB whose value is the bank number
           unshifted and four 1 KiB), and the $8000 bit 6 mirroring bit. These
           nine bounded bytes are serialized in order. */
        struct {
            uint8_t prg[2];
            uint8_t chr[6];
            uint8_t mirror;
        } tc0190;
        /* Mapper 23, Konami VRC2/VRC4: two 5-bit PRG bank registers, eight
           9-bit CHR registers (a low nibble and the high bits written to an
           address pair), the mirroring field (.... ..mM), the presumed VRC4
           RAM/swap control (.... ..MW), the VRC4 IRQ fields and the VRC2b
           latch bit. The variant (VRC2b, VRC4f, VRC4e or combined) is derived
           from mapper.submapper on demand and is never serialized. */
        struct {
            uint8_t prg[2];
            uint16_t chr[8];
            uint8_t mirror;
            uint8_t prg_control;
            uint8_t irq_latch;
            uint8_t irq_counter;
            uint8_t irq_control;
            uint16_t irq_prescaler;
            uint8_t vrc2_latch;
        } vrc;
        struct {
            uint16_t irq_counter;
            uint8_t command, prg_low, prg[3], chr[8], mirror;
            uint8_t irq_control;
            struct nesturbator__psg_5b psg;
        } fc_gmk;
        /* Mapper 69 on the default board, the FME-7 without the 5B's sound:
           the command register, the whole command $8 byte, three 6-bit PRG
           banks, eight CHR banks, the arrangement and the IRQ counter. */
        struct {
            uint16_t irq_counter;
            uint8_t command, prg_low, prg[3], chr[8], mirror;
            uint8_t irq_control;
        } fme7;
        /* MMC5 mapper 5: the bounded register set this project claims. The
           loader seeds the documented power-on values; every other field is
           zero from the loader's memset. chr[] holds the stored 10-bit CHR
           value, exram is the 1 KiB ExRAM. Derived page pointers and the
           multiplier product are rebuilt, never serialized. */
        struct {
            uint8_t prg_mode, chr_mode, protect1, protect2, exram_mode;
            uint8_t nt_map, fill_tile, fill_palette;
            uint8_t prg[5];
            uint16_t chr[12];
            uint8_t chr_upper;
            uint8_t irq_compare, irq_enable, irq_pending, in_frame;
            uint8_t scanline, match;
            uint16_t last_addr;
            uint8_t idle, ppu_read_seen;
            uint8_t multiplicand, multiplier;
            uint8_t ppu_ctrl, ppu_mask, last_chr_set;
            uint8_t split_control, split_scroll, split_bank;
            uint8_t exram[1024];
        } mmc5_board;
    } reg;
};

/* Derived state, rebuilt by nesturbator__mapper_load and never serialised
   (ARCHITECTURE section 6). Pages are 1 KiB. cpu_r and cpu_w cover
   $4000-$FFFF at index (addr - 0x4000) >> 10; chr_r and chr_w cover the
   pattern tables; nt[] gives the source of each nametable: NESTURBATOR__NT_CIRAM0,
   NESTURBATOR__NT_CIRAM1, NESTURBATOR__NT_EXRAM or NESTURBATOR__NT_FILL. A
   NULL page reads as open bus (CPU) or 0 (PPU), and a write to a NULL page
   is dropped. A zeroed instance therefore has an empty cartridge. */
struct nesturbator__map {
    struct nesturbator__mapper_ops ops;
    const uint8_t *cpu_r[48];
    uint8_t *cpu_w[48];
    const uint8_t *chr_r[8];
    uint8_t *chr_w[8];
    uint8_t nt[4];
    uint16_t watch;
    uint8_t a12; /* last A12 level seen on the PPU address bus */
};

/* The only switch on the board id: fills out and returns 1 when a board
   exists, else 0 (src/cartridge.c). */
int nesturbator__mapper_ops_for(uint16_t id, uint8_t board, struct nesturbator__mapper_ops *out);

/* Chooses the board from nes->mapper.id, then runs init and rebuild
   (src/cartridge.c). Returns 1, or 0 when no board matches the id; registers
   are kept, so a state load can call it. */
int nesturbator__mapper_load(struct nesturbator *nes);

/* Fills out with the NROM board (src/mapper_nrom.c). */
void nesturbator__mapper_nrom_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the UxROM board (src/mapper_uxrom.c). */
void nesturbator__mapper_uxrom_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the CNROM board (src/mapper_cnrom.c). */
void nesturbator__mapper_cnrom_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the AxROM board (src/mapper_axrom.c). */
void nesturbator__mapper_axrom_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the mapper 71 (Camerica) board (src/mapper_camerica.c). */
void nesturbator__mapper_camerica_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the MMC1 board (src/mapper_mmc1.c). */
void nesturbator__mapper_mmc1_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the MMC3 board (src/mapper_mmc3.c). */
void nesturbator__mapper_mmc3_ops(struct nesturbator__mapper_ops *out);

/* Fills out with mapper 118, the MMC3 with CHR-driven nametables
   (src/mapper_mmc3.c). */
void nesturbator__mapper_txsrom_ops(struct nesturbator__mapper_ops *out);

/* Fills out with mapper 119, the MMC3 with CHR ROM and CHR RAM
   (src/mapper_mmc3.c). */
void nesturbator__mapper_tqrom_ops(struct nesturbator__mapper_ops *out);

/* Fill out with mappers 37 and 47, the MMC3 multicarts with an outer block
   register (src/mapper_mmc3.c). */
void nesturbator__mapper_m37_ops(struct nesturbator__mapper_ops *out);
void nesturbator__mapper_m47_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the bounded NTSC MMC2 board (src/mapper_mmc2.c). */
void nesturbator__mapper_mmc2_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the bounded NTSC MMC5 board (src/mapper_mmc5.c). */
void nesturbator__mapper_mmc5_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the mapper 33 (Taito TC0190) board (src/mapper_tc0190.c). */
void nesturbator__mapper_tc0190_ops(struct nesturbator__mapper_ops *out);

/* Fills out with the mapper 23 (Konami VRC2/VRC4) board (src/mapper_vrc.c). */
void nesturbator__mapper_vrc_ops(struct nesturbator__mapper_ops *out);

void nesturbator__mapper_colordreams_ops(struct nesturbator__mapper_ops *out);
void nesturbator__mapper_nina_ops(struct nesturbator__mapper_ops *out);
void nesturbator__mapper_j87_ops(struct nesturbator__mapper_ops *out);
void nesturbator__mapper_gxrom_ops(struct nesturbator__mapper_ops *out);
/* Fills out with the default mapper 69 board (src/mapper_fme7.c). */
void nesturbator__mapper_fme7_ops(struct nesturbator__mapper_ops *out);
void nesturbator__mapper_fc_gmk_ops(struct nesturbator__mapper_ops *out);
uint32_t nesturbator__mapper_fc_gmk_audio_level(const struct nesturbator *nes);

#endif /* NESTURBATOR_MAPPER_H */
