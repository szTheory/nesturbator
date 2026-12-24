/* Owned latch-board ROM fixtures. Every instruction and marker is authored here.
 *
 * Two builders live here. `latch_fixture_build` is the Phase 64 two-board
 * builder; its committed nina and j87 fixtures and their hash rows are pinned,
 * so its bytes are kept exactly. `latch_fixture_build_spec` is the parameterised
 * builder new boards use: one spec carries the mapper, the PRG and CHR sizes,
 * the boot address and program, an optional IRQ handler and an optional PRG
 * RAM size. It places boot code in the fixed $E000 bank and gives every 1 KiB
 * page a marker so a hash row proves which bank was selected. The vectors are
 * written last, after the markers and the boot code. */
#ifndef NESTURBATOR_TESTS_LATCH_FIXTURE_H
#define NESTURBATOR_TESTS_LATCH_FIXTURE_H

#include "ines.h"

#define LATCH_FIXTURE_CAP (16u + 8u * INES_PRG_BANK + 16u * INES_CHR_BANK)

/* ---- Phase 64 two-board builder (bytes pinned) ---- */
static inline size_t latch_fixture_build(uint8_t *out, size_t cap, uint8_t nes2, uint16_t mapper)
{
    const uint8_t wait_ppu[] = {
        0x78u,                             /* SEI */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu, /* BIT $2002; BPL back to BIT */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu, /* Wait for a second vblank */
    };
    const uint8_t nina_probe[] = {
        0xa9u, 0x0fu, 0x8du, 0x00u, 0x41u, /* LDA #$0F; STA $4100 */
        0xadu, 0x00u, 0x81u,               /* LDA $8100 in the selected PRG bank */
    };
    const uint8_t j87_probe[] = {
        0xa9u, 0x03u, 0x8du, 0x00u, 0x60u,                      /* LDA #$03; STA $6000 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0x8du, 0x06u, 0x20u, /* PPUADDR $0000 */
        0xadu, 0x07u, 0x20u, 0xadu, 0x07u, 0x20u, /* Prime the read buffer; read the marker */
    };
    const uint8_t paint[] = {
        0x85u, 0x00u,                      /* Keep the marker in $00 for the fixture test */
        0xaau,                             /* TAX */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u, /* PPUADDR $3F00 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0x8eu, 0x07u, 0x20u, /* STX $2007 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0x8du, 0x06u, 0x20u, /* Restore PPUADDR */
        0xa9u, 0x08u, 0x8du, 0x01u, 0x20u,                      /* Enable background */
        0x4cu, 0x00u, 0x80u,                                    /* JMP patched to itself */
    };
    const struct ines_spec spec = {
        .mapper = mapper,
        .nes2 = nes2,
        .prg_16k = mapper == 79u ? 4u : 2u,
        .chr_8k = mapper == 79u ? 8u : 4u,
        .mirroring_vertical = 1u,
        .reset_vector = 0x8000u,
    };
    const uint8_t *probe = mapper == 79u ? nina_probe : j87_probe;
    const size_t probe_size = mapper == 79u ? sizeof nina_probe : sizeof j87_probe;
    const size_t size = ines_build(out, cap, &spec);
    const size_t prg_size = (size_t)spec.prg_16k * INES_PRG_BANK;
    const size_t code_size = sizeof wait_ppu + probe_size + sizeof paint;
    if (size == 0u)
        return 0u;

    uint8_t *prg = out + 16u;
    memcpy(prg, wait_ppu, sizeof wait_ppu);
    memcpy(prg + sizeof wait_ppu, probe, probe_size);
    memcpy(prg + sizeof wait_ppu + probe_size, paint, sizeof paint);
    prg[code_size - 2u] = (uint8_t)(code_size - 3u);
    if (mapper == 79u) {
        /* Continue execution across the bank change and boot from bank zero. */
        memcpy(prg + 2u * INES_PRG_BANK, prg, code_size);
        prg[2u * INES_PRG_BANK - 3u] = 0x80u;
    }
    for (size_t page = 0u; page < prg_size / 1024u; ++page)
        prg[page * 1024u + 0x100u] = (uint8_t)(page < 32u ? page : 0x21u + page - 32u);
    for (size_t bank = 0u; bank < spec.chr_8k; ++bank)
        prg[prg_size + bank * INES_CHR_BANK] = (uint8_t)(0x20u + bank);

    return size;
}

static inline size_t latch_nina_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    return latch_fixture_build(out, cap, nes2, 79u);
}

static inline size_t latch_j87_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    return latch_fixture_build(out, cap, nes2, 87u);
}

/* ---- Parameterised builder for new boards ---- */
struct latch_fixture_spec {
    uint16_t mapper;
    uint8_t nes2;
    uint8_t submapper;
    uint8_t prg_16k;
    uint8_t chr_8k;             /* 0 means CHR RAM */
    uint8_t mirroring_vertical; /* the iNES header bit */
    uint8_t prg_ram_shift;      /* NES 2.0 byte 10 low nibble, 0 for none */
    uint16_t boot_addr;         /* where the boot program runs, in the fixed $E000 bank */
    const uint8_t *boot;
    size_t boot_len;
    const uint8_t *irq_handler; /* placed at irq_handler_addr when non-NULL */
    size_t irq_handler_len;
    uint16_t irq_handler_addr; /* 0 means no IRQ handler */
};

static inline size_t latch_fixture_build_spec(uint8_t *out, size_t cap,
                                              const struct latch_fixture_spec *s)
{
    struct ines_spec spec;
    size_t size;
    size_t prg_size;
    uint8_t *prg;

    if (s->prg_16k == 0u || s->boot == NULL || s->boot_len == 0u || s->boot_addr < 0xe000u ||
        (size_t)s->boot_addr + s->boot_len > 0x10000u ||
        (s->irq_handler_addr != 0u &&
         (s->irq_handler_addr < 0xe000u ||
          (size_t)s->irq_handler_addr + s->irq_handler_len > 0x10000u)))
        return 0u;
    memset(&spec, 0, sizeof spec);
    spec.mapper = s->mapper;
    spec.nes2 = s->nes2;
    spec.submapper = s->submapper;
    spec.prg_16k = s->prg_16k;
    spec.chr_8k = s->chr_8k;
    spec.mirroring_vertical = s->mirroring_vertical;
    spec.prg_ram_shift = s->prg_ram_shift;
    spec.reset_vector = s->boot_addr;
    spec.nmi_vector = s->boot_addr;
    spec.irq_vector = s->irq_handler_addr != 0u ? s->irq_handler_addr : s->boot_addr;
    size = ines_build(out, cap, &spec);
    if (size == 0u)
        return 0u;
    prg_size = (size_t)s->prg_16k * INES_PRG_BANK;
    prg = out + 16u;

    /* One marker per 1 KiB PRG page, at offset $100, so a read through a
       selected window proves which bank is mapped. */
    for (size_t page = 0u; page < prg_size / 1024u; ++page)
        prg[page * 1024u + 0x100u] = (uint8_t)(page & 0xffu);
    /* CHR markers use the MMC5 scheme: 0x80 everywhere, byte 0 = 0x40 +
       (page & $3F), byte 1 = page >> 6. */
    if (s->chr_8k != 0u) {
        for (size_t page = 0u; page < (size_t)s->chr_8k * 8u; ++page) {
            uint8_t *chr = prg + prg_size + page * 1024u;
            memset(chr, 0x80, 1024u);
            chr[0] = (uint8_t)(0x40u + (page & 0x3fu));
            chr[1] = (uint8_t)(page >> 6u);
        }
    }
    /* Boot code in the fixed $E000 bank, then the optional IRQ handler. */
    memcpy(prg + (prg_size - 8192u) + (size_t)(s->boot_addr - 0xe000u), s->boot, s->boot_len);
    if (s->irq_handler != NULL && s->irq_handler_len != 0u && s->irq_handler_addr != 0u)
        memcpy(prg + (prg_size - 8192u) + (size_t)(s->irq_handler_addr - 0xe000u), s->irq_handler,
               s->irq_handler_len);
    /* The vectors are written last so they win over markers and boot bytes. */
    {
        const uint16_t vectors[3] = {s->boot_addr, s->boot_addr,
                                     s->irq_handler_addr != 0u ? s->irq_handler_addr
                                                               : s->boot_addr};
        for (unsigned i = 0u; i < 3u; ++i) {
            prg[prg_size - 6u + 2u * i] = (uint8_t)(vectors[i] & 0xffu);
            prg[prg_size - 5u + 2u * i] = (uint8_t)(vectors[i] >> 8u);
        }
    }
    return size;
}

/* Mapper 23 (Konami VRC2/VRC4), legacy iNES 1 (submapper 0): 128 KiB PRG,
   128 KiB CHR, boot in the fixed $E000 bank. The program selects PRG banks 1
   and 2, eight CHR pages 6-13, the vertical arrangement, writes $9002 = 0 and
   latches D0 = 1 through $6000, then reads the latch, the PRG markers and a
   CHR marker and paints them into the palette, so the frame hash proves the
   register exercise and the latch readback. */
static inline size_t latch_m23_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    static const uint8_t boot[] = {
        0x78u,                             /* SEI */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu, /* wait: BIT $2002; BPL wait */
        0xa9u, 0x01u, 0x8du, 0x00u, 0x80u, /* LDA #$01; STA $8000 (PRG 1) */
        0xa9u, 0x02u, 0x8du, 0x00u, 0xa0u, /* LDA #$02; STA $A000 (PRG 2) */
        0xa9u, 0x00u, 0x8du, 0x00u, 0x90u, /* LDA #$00; STA $9000 (vertical) */
        0xa9u, 0x06u, 0x8du, 0x00u, 0xb0u, /* CHR0 = 6: $B000 low, $B001 high */
        0xa9u, 0x00u, 0x8du, 0x01u, 0xb0u, 0xa9u,
        0x07u, 0x8du, 0x02u, 0xb0u, /* CHR1 = 7 */
        0xa9u, 0x00u, 0x8du, 0x03u, 0xb0u, 0xa9u,
        0x08u, 0x8du, 0x00u, 0xc0u, /* CHR2 = 8 */
        0xa9u, 0x00u, 0x8du, 0x01u, 0xc0u, 0xa9u,
        0x09u, 0x8du, 0x02u, 0xc0u, /* CHR3 = 9 */
        0xa9u, 0x00u, 0x8du, 0x03u, 0xc0u, 0xa9u,
        0x0au, 0x8du, 0x00u, 0xd0u, /* CHR4 = 10 */
        0xa9u, 0x00u, 0x8du, 0x01u, 0xd0u, 0xa9u,
        0x0bu, 0x8du, 0x02u, 0xd0u, /* CHR5 = 11 */
        0xa9u, 0x00u, 0x8du, 0x03u, 0xd0u, 0xa9u,
        0x0cu, 0x8du, 0x00u, 0xe0u, /* CHR6 = 12 */
        0xa9u, 0x00u, 0x8du, 0x01u, 0xe0u, 0xa9u,
        0x0du, 0x8du, 0x02u, 0xe0u, /* CHR7 = 13 */
        0xa9u, 0x00u, 0x8du, 0x03u, 0xe0u, 0xa9u,
        0x00u, 0x8du, 0x02u, 0x90u,        /* LDA #$00; STA $9002 (RAM off) */
        0xa9u, 0x01u, 0x8du, 0x00u, 0x60u, /* LDA #$01; STA $6000 (latch 1) */
        0xadu, 0x00u, 0x60u, 0x85u, 0x00u, /* LDA $6000; STA $00 */
        0xadu, 0x00u, 0x81u, 0x85u, 0x01u, /* LDA $8100; STA $01 */
        0xadu, 0x00u, 0xa1u, 0x85u, 0x02u, /* LDA $A100; STA $02 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, /* PPUADDR $0000 */
        0x8du, 0x06u, 0x20u, 0xadu, 0x07u, 0x20u,
        0xadu, 0x07u, 0x20u, 0x85u, 0x03u, /* read CHR; STA $03 */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u, /* PPUADDR $3F00 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa5u,
        0x00u, 0x8du, 0x07u, 0x20u,        /* $3F00 = latch */
        0xa5u, 0x01u, 0x8du, 0x07u, 0x20u, /* $3F01 = PRG 1 marker */
        0xa5u, 0x02u, 0x8du, 0x07u, 0x20u, /* $3F02 = PRG 2 marker */
        0xa5u, 0x03u, 0x8du, 0x07u, 0x20u, /* $3F03 = CHR marker */
        0xa9u, 0x08u, 0x8du, 0x01u, 0x20u, /* LDA #$08; STA $2001 */
        0x4cu, 0x00u, 0x00u,               /* JMP loop (patched below) */
    };
    struct latch_fixture_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 23u;
    spec.nes2 = nes2;
    spec.prg_16k = 8u;
    spec.chr_8k = 16u;
    spec.boot_addr = 0xe000u;
    spec.boot = boot;
    spec.boot_len = sizeof boot;
    size = latch_fixture_build_spec(out, cap, &spec);
    if (size == 0u)
        return 0u;
    {
        const size_t prg_size = 8u * INES_PRG_BANK;
        const size_t at = 16u + (prg_size - 8192u) + sizeof boot;
        const uint16_t loop = (uint16_t)(0xe000u + sizeof boot - 3u);
        out[at - 2u] = (uint8_t)(loop & 0xffu);
        out[at - 1u] = (uint8_t)(loop >> 8u);
    }
    return size;
}

/* Mapper 23 (Konami VRC2/VRC4): the VRC4 IRQ fixture. `nes2` and `submapper`
   pick the header (0/0 is the legacy path), and `irq_scale` selects the IRQ
   register map: 1 uses the A0/A1 offsets ($F000/$F001/$F002) and 4 the A2/A3
   offsets ($F000/$F004/$F008). `cycle_mode` selects M=1 (cycle) or M=0
   (scanline) and `latch` is the 8-bit reload value. The boot program disables
   the APU frame IRQ, waits for vblank, writes the latch and control, then
   enables IRQs. The handler at $FF00 acknowledges with the same control value
   (reloading the counter) and counts itself in CPU RAM $10. 128 KiB PRG,
   128 KiB CHR, boot in the fixed $E000 bank. */
static inline size_t latch_m23_irq_variant_build(uint8_t *out, size_t cap, uint8_t nes2,
                                                 uint8_t submapper, uint8_t irq_scale,
                                                 uint8_t cycle_mode, uint8_t latch)
{
    const uint8_t control = (uint8_t)(0x02u | (cycle_mode != 0u ? 0x04u : 0x00u));
    const uint16_t irq_high = (uint16_t)(0xf000u + irq_scale);
    const uint16_t irq_control = (uint16_t)(0xf000u + 2u * irq_scale);
    const uint8_t boot[] = {
        0x78u, /* SEI */
        0xa9u,
        0x40u,
        0x8du,
        0x17u,
        0x40u, /* LDA #$40; STA $4017: APU IRQ off */
        0x2cu,
        0x02u,
        0x20u,
        0x10u,
        0xfbu, /* wait: BIT $2002; BPL wait */
        0xa9u,
        (uint8_t)(latch & 0x0fu),
        0x8du,
        0x00u,
        0xf0u, /* latch low nibble */
        0xa9u,
        (uint8_t)(latch >> 4u),
        0x8du,
        (uint8_t)(irq_high & 0xffu),
        (uint8_t)(irq_high >> 8u), /* latch high nibble */
        0xa9u,
        control,
        0x8du,
        (uint8_t)(irq_control & 0xffu),
        (uint8_t)(irq_control >> 8u), /* E set, mode selected */
        0x58u,                        /* CLI */
        0x4cu,
        0x00u,
        0x00u, /* JMP loop (patched below) */
    };
    const uint8_t handler[] = {
        0x48u, /* PHA */
        0xa9u,
        control,
        0x8du,
        (uint8_t)(irq_control & 0xffu),
        (uint8_t)(irq_control >> 8u), /* acknowledge and reload */
        0xe6u,
        0x10u, /* INC $10: handler count */
        0x68u, /* PLA */
        0x40u  /* RTI */
    };
    struct latch_fixture_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 23u;
    spec.nes2 = nes2;
    spec.submapper = submapper;
    spec.prg_16k = 8u;
    spec.chr_8k = 16u;
    spec.boot_addr = 0xe000u;
    spec.boot = boot;
    spec.boot_len = sizeof boot;
    spec.irq_handler = handler;
    spec.irq_handler_len = sizeof handler;
    spec.irq_handler_addr = 0xff00u;
    size = latch_fixture_build_spec(out, cap, &spec);
    if (size == 0u)
        return 0u;
    {
        const size_t prg_size = 8u * INES_PRG_BANK;
        const size_t at = 16u + (prg_size - 8192u) + sizeof boot;
        const uint16_t loop = (uint16_t)(0xe000u + sizeof boot - 3u);
        out[at - 2u] = (uint8_t)(loop & 0xffu);
        out[at - 1u] = (uint8_t)(loop >> 8u);
    }
    return size;
}

static inline size_t latch_m23_irq_build(uint8_t *out, size_t cap, uint8_t cycle_mode,
                                         uint8_t latch)
{
    return latch_m23_irq_variant_build(out, cap, 0u, 0u, 1u, cycle_mode, latch);
}

/* Mapper 33 (Taito TC0190): 128 KiB PRG, 128 KiB CHR, boot in the fixed
   $E000 bank. The program selects two distinct bank sets (PRG banks 1/2 and
   3/4, the 2 KiB CHR banks 0/1 and 4/5 with the 1 KiB registers at 2-5 and
   6-9, both mirroring bits) and paints the two markers into the palette, so
   the frame hash proves the register exercise. The four 1 KiB CHR registers
   are written at $A000-$A003. */
static inline size_t latch_m33_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    static const uint8_t boot[] = {
        0x78u,                             /* SEI */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu, /* wait: BIT $2002; BPL wait */
        0xa9u, 0x01u, 0x8du, 0x00u, 0x80u, /* LDA #$01; STA $8000 (PRG 1, vertical) */
        0xa9u, 0x02u, 0x8du, 0x01u, 0x80u, /* LDA #$02; STA $8001 */
        0xa9u, 0x00u, 0x8du, 0x02u, 0x80u, /* LDA #$00; STA $8002 (2 KiB CHR 0) */
        0xa9u, 0x01u, 0x8du, 0x03u, 0x80u, /* LDA #$01; STA $8003 */
        0xa9u, 0x02u, 0x8du, 0x00u, 0xa0u, /* LDA #$02; STA $A000 (1 KiB CHR) */
        0xa9u, 0x03u, 0x8du, 0x01u, 0xa0u, 0xa9u, 0x04u, 0x8du, 0x02u, 0xa0u, 0xa9u,
        0x05u, 0x8du, 0x03u, 0xa0u, 0xadu, 0x00u, 0x81u, 0x85u, 0x00u, /* LDA $8100; STA $00 (PRG
                                                                          marker) */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0x8du, 0x06u, 0x20u,        /* PPUADDR $0000 */
        0xadu, 0x07u, 0x20u, 0xadu, 0x07u, 0x20u, 0x85u, 0x01u,        /* prime; read; STA $01 */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu, /* wait for the next vblank */
        0xa9u, 0x43u, 0x8du, 0x00u, 0x80u, /* LDA #$43; STA $8000 (PRG 3, horizontal) */
        0xa9u, 0x04u, 0x8du, 0x01u, 0x80u, 0xa9u, 0x04u, 0x8du, 0x02u, 0x80u, /* 2 KiB CHR 4 */
        0xa9u, 0x05u, 0x8du, 0x03u, 0x80u, 0xa9u, 0x06u, 0x8du, 0x00u, 0xa0u, 0xa9u,
        0x07u, 0x8du, 0x01u, 0xa0u, 0xa9u, 0x08u, 0x8du, 0x02u, 0xa0u, 0xa9u, 0x09u,
        0x8du, 0x03u, 0xa0u, 0xadu, 0x00u, 0x81u, 0x85u, 0x00u, /* LDA $8100; STA $00 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0x8du, 0x06u, 0x20u, 0xadu, 0x07u, 0x20u,
        0xadu, 0x07u, 0x20u, 0x85u, 0x01u, 0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u, /* PPUADDR $3F00 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa5u, 0x01u, 0x8du, 0x07u, 0x20u, /* $3F00 = CHR marker
                                                                               */
        0xa5u, 0x00u, 0x8du, 0x07u, 0x20u, /* $3F01 = PRG marker */
        0xa9u, 0x08u, 0x8du, 0x01u, 0x20u, /* LDA #$08; STA $2001 (show background) */
        0x4cu, 0x00u, 0x00u,               /* JMP loop (patched below) */
    };
    struct latch_fixture_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 33u;
    spec.nes2 = nes2;
    spec.prg_16k = 8u;
    spec.chr_8k = 16u;
    spec.boot_addr = 0xe000u;
    spec.boot = boot;
    spec.boot_len = sizeof boot;
    size = latch_fixture_build_spec(out, cap, &spec);
    if (size == 0u)
        return 0u;
    {
        const size_t prg_size = 8u * INES_PRG_BANK;
        const size_t at = 16u + (prg_size - 8192u) + sizeof boot;
        const uint16_t loop = (uint16_t)(0xe000u + sizeof boot - 3u);
        out[at - 2u] = (uint8_t)(loop & 0xffu);
        out[at - 1u] = (uint8_t)(loop >> 8u);
    }
    return size;
}

#endif
