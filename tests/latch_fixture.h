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

#define LATCH_FIXTURE_CAP (16u + 16u * INES_PRG_BANK + 32u * INES_CHR_BANK)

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

/* Mapper 71 (Camerica): 128 KiB PRG, 8 KiB CHR RAM, legacy iNES 1, boot in the
   fixed $E000 bank. The program fills CHR RAM tile 1, selects PRG bank 5
   through $C000, reads that bank's marker at $8100 and uses the byte for the
   backdrop, the three background colours and the place of a row of tile 1, so
   a wrong bank changes the picture. */
static inline size_t latch_m71_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    static const uint8_t boot[] = {
        0x78u,                                           /* SEI */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu,               /* wait: BIT $2002; BPL wait */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu,               /* wait for a second vblank */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,               /* PPUADDR $0010: CHR RAM tile 1 */
        0xa9u, 0x10u, 0x8du, 0x06u, 0x20u, 0xa2u, 0x10u, /* LDX #$10 */
        0x8au, 0x8du, 0x07u, 0x20u,                      /* TXA; STA $2007 */
        0xcau, 0xd0u, 0xf9u,                             /* DEX; BNE to TXA */
        0xa9u, 0x05u, 0x8du, 0x00u, 0xc0u,               /* LDA #$05; STA $C000 (PRG bank 5) */
        0xadu, 0x00u, 0x81u, 0x85u, 0x00u,               /* LDA $8100; STA $00 (bank marker) */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u,               /* PPUADDR $3F00 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa5u, 0x00u, 0x8du, 0x07u, 0x20u, /* $3F00 = marker */
        0x18u, 0x69u, 0x05u, 0x8du, 0x07u, 0x20u, /* $3F01 = marker + 5 */
        0x69u, 0x05u, 0x8du, 0x07u, 0x20u,        /* $3F02 = marker + 10 */
        0x69u, 0x05u, 0x8du, 0x07u, 0x20u,        /* $3F03 = marker + 15 */
        0xa9u, 0x20u, 0x8du, 0x06u, 0x20u,        /* PPUADDR $20xx, xx = marker */
        0xa5u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa2u, 0x20u, 0xa9u, 0x01u, /* LDX #$20; LDA #$01 */
        0x8du, 0x07u, 0x20u,                                           /* STA $2007 (tile 1) */
        0xcau, 0xd0u, 0xfau,                                           /* DEX; BNE to STA */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, /* PPUADDR $0000 restores the scroll */
        0x8du, 0x06u, 0x20u, 0xa9u, 0x0au, 0x8du, 0x01u, 0x20u, /* LDA #$0A; STA $2001 (background)
                                                                 */
        0x4cu, 0x00u, 0x00u,                                    /* JMP loop (patched below) */
    };
    struct latch_fixture_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 71u;
    spec.nes2 = nes2;
    spec.prg_16k = 8u;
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

/* Mapper 118 (TxSROM): 128 KiB PRG, 128 KiB CHR ROM, legacy iNES 1, boot in the
   fixed $E000 bank. With R0 bit 7 clear and R1 bit 7 set the program fills
   CIRAM page 0 (through $2000) with tile 1 in palette 0 and page 1 (through
   $2800) with tile 2 in palette 1. It then sets CHR mode 1 and bit 7 of R2 to
   R5 to put pages 0, 1, 1, 0 at $2000-$2C00, writes $A000 (which this board
   does not wire), reads a PRG marker for the backdrop and scrolls to (128, 120)
   so each quarter of the screen shows one nametable slot. A wrong arrangement
   changes the colours of a quarter. */
static inline size_t latch_m118_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    static const uint8_t boot[] = {
        0x78u,                                           /* SEI */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu,               /* wait: BIT $2002; BPL wait */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu,               /* wait for a second vblank */
        0xa9u, 0x00u, 0x8du, 0x00u, 0x80u,               /* select R0 */
        0xa9u, 0x00u, 0x8du, 0x01u, 0x80u,               /* R0 = $00: $2000 is page 0 */
        0xa9u, 0x01u, 0x8du, 0x00u, 0x80u,               /* select R1 */
        0xa9u, 0x80u, 0x8du, 0x01u, 0x80u,               /* R1 = $80: $2800 is page 1 */
        0xa9u, 0x20u, 0x8du, 0x06u, 0x20u,               /* PPUADDR $2000 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa9u, 0x01u, /* LDA #$01: tile 1 */
        0xa2u, 0x04u, 0xa0u, 0xc0u,                      /* 960 tiles */
        0x8du, 0x07u, 0x20u, 0x88u, 0xd0u, 0xfau,        /* STA $2007; DEY; BNE */
        0xcau, 0xd0u, 0xf7u,                             /* DEX; BNE */
        0xa9u, 0x00u, 0xa0u, 0x40u,                      /* 64 attributes: palette 0 */
        0x8du, 0x07u, 0x20u, 0x88u, 0xd0u, 0xfau,        /* STA $2007; DEY; BNE */
        0xa9u, 0x28u, 0x8du, 0x06u, 0x20u,               /* PPUADDR $2800 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa9u, 0x02u, /* LDA #$02: tile 2 */
        0xa2u, 0x04u, 0xa0u, 0xc0u,                      /* 960 tiles */
        0x8du, 0x07u, 0x20u, 0x88u, 0xd0u, 0xfau,        /* STA $2007; DEY; BNE */
        0xcau, 0xd0u, 0xf7u,                             /* DEX; BNE */
        0xa9u, 0x55u, 0xa0u, 0x40u,                      /* 64 attributes: palette 1 */
        0x8du, 0x07u, 0x20u, 0x88u, 0xd0u, 0xfau,        /* STA $2007; DEY; BNE */
        0xa9u, 0x82u, 0x8du, 0x00u, 0x80u,               /* CHR mode 1, select R2 */
        0xa9u, 0x00u, 0x8du, 0x01u, 0x80u,               /* $2000 is page 0 */
        0xa9u, 0x83u, 0x8du, 0x00u, 0x80u,               /* select R3 */
        0xa9u, 0x80u, 0x8du, 0x01u, 0x80u,               /* $2400 is page 1 */
        0xa9u, 0x84u, 0x8du, 0x00u, 0x80u,               /* select R4 */
        0xa9u, 0x80u, 0x8du, 0x01u, 0x80u,               /* $2800 is page 1 */
        0xa9u, 0x85u, 0x8du, 0x00u, 0x80u,               /* select R5 */
        0xa9u, 0x00u, 0x8du, 0x01u, 0x80u,               /* $2C00 is page 0 */
        0xa9u, 0x01u, 0x8du, 0x00u, 0xa0u,               /* $A000 = 1: no effect */
        0xa9u, 0x86u, 0x8du, 0x00u, 0x80u,               /* select R6 */
        0xa9u, 0x05u, 0x8du, 0x01u, 0x80u,               /* PRG bank 5 at $8000 */
        0xadu, 0x00u, 0x81u, 0x85u, 0x00u,               /* LDA $8100; STA $00 (marker) */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u,               /* PPUADDR $3F00 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa5u, 0x00u, 0x8du, 0x07u, 0x20u, /* backdrop */
        0xa9u, 0x00u, 0x8du, 0x07u, 0x20u, 0x8du, 0x07u, 0x20u,               /* $3F01, $3F02 */
        0xa9u, 0x16u, 0x8du, 0x07u, 0x20u,                                    /* $3F03: red */
        0xa9u, 0x00u, 0x8du, 0x07u, 0x20u,                                    /* $3F04 */
        0x8du, 0x07u, 0x20u, 0x8du, 0x07u, 0x20u,                             /* $3F05, $3F06 */
        0xa9u, 0x2au, 0x8du, 0x07u, 0x20u,                                    /* $3F07: green */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0x8du, 0x06u, 0x20u,               /* PPUADDR $0000 */
        0xa9u, 0x10u, 0x8du, 0x00u, 0x20u, /* background from $1000 */
        0xa9u, 0x80u, 0x8du, 0x05u, 0x20u, /* scroll X 128 */
        0xa9u, 0x78u, 0x8du, 0x05u, 0x20u, /* scroll Y 120 */
        0xa9u, 0x0au, 0x8du, 0x01u, 0x20u, /* show background */
        0x4cu, 0x00u, 0x00u,               /* JMP loop (patched below) */
    };
    struct latch_fixture_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 118u;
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

/* Mapper 119 (TQROM): 128 KiB PRG, 64 KiB CHR ROM, legacy iNES 1, boot in the
   fixed $E000 bank. The program maps CHR ROM pages 4 and 5 at $0000, CHR RAM
   pages 2 and 3 (bank value $42) at $0800 and CHR ROM page 9 at $1000. It reads
   tile 0 of page 9 through $2007, writes those sixteen bytes to CHR RAM, puts a
   row of the RAM tile $80 among the ROM tile 0 that fills the screen, reads a
   PRG marker for the backdrop and shows the background. A board that does not
   select CHR RAM shows another tile in that row. */
static inline size_t latch_m119_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    static const uint8_t boot[] = {
        0x78u,                                                  /* SEI */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu,                      /* wait: BIT $2002; BPL wait */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu,                      /* wait for a second vblank */
        0xa9u, 0x00u, 0x8du, 0x00u, 0x80u,                      /* select R0 */
        0xa9u, 0x04u, 0x8du, 0x01u, 0x80u,                      /* ROM pages 4, 5 at $0000 */
        0xa9u, 0x01u, 0x8du, 0x00u, 0x80u,                      /* select R1 */
        0xa9u, 0x42u, 0x8du, 0x01u, 0x80u,                      /* RAM pages 2, 3 at $0800 */
        0xa9u, 0x02u, 0x8du, 0x00u, 0x80u,                      /* select R2 */
        0xa9u, 0x09u, 0x8du, 0x01u, 0x80u,                      /* ROM page 9 at $1000 */
        0xa9u, 0x10u, 0x8du, 0x06u, 0x20u,                      /* PPUADDR $1000 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xadu, 0x07u, 0x20u, /* prime the read buffer */
        0xa2u, 0x00u,                                           /* LDX #$00 */
        0xadu, 0x07u, 0x20u, 0x95u, 0x10u,                      /* read: LDA $2007; STA $10,X */
        0xe8u, 0xe0u, 0x10u, 0xd0u, 0xf6u,                      /* INX; CPX #$10; BNE read */
        0xa9u, 0x08u, 0x8du, 0x06u, 0x20u,                      /* PPUADDR $0800: RAM page 2 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0xa2u, 0x00u,        /* LDX #$00 */
        0xb5u, 0x10u, 0x8du, 0x07u, 0x20u,                      /* write: LDA $10,X; STA $2007 */
        0xe8u, 0xe0u, 0x10u, 0xd0u, 0xf6u,                      /* INX; CPX #$10; BNE write */
        0xa9u, 0x21u, 0x8du, 0x06u, 0x20u,                      /* PPUADDR $2100: tile row 8 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,                      /* */
        0xa9u, 0x80u, 0xa2u, 0x20u,                             /* 32 tiles of $80 */
        0x8du, 0x07u, 0x20u, 0xcau, 0xd0u, 0xfau,               /* STA $2007; DEX; BNE */
        0xa9u, 0x06u, 0x8du, 0x00u, 0x80u,                      /* select R6 */
        0xa9u, 0x05u, 0x8du, 0x01u, 0x80u,                      /* PRG bank 5 at $8000 */
        0xadu, 0x00u, 0x81u, 0x85u, 0x00u,                      /* LDA $8100; STA $00 (marker) */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u,                      /* PPUADDR $3F00 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,                      /* */
        0xa5u, 0x00u, 0x8du, 0x07u, 0x20u,                      /* backdrop: the marker */
        0xa9u, 0x16u, 0x8du, 0x07u, 0x20u,                      /* $3F01 */
        0xa9u, 0x2au, 0x8du, 0x07u, 0x20u,                      /* $3F02 */
        0xa9u, 0x30u, 0x8du, 0x07u, 0x20u,                      /* $3F03 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,                      /* PPUADDR $0000 */
        0x8du, 0x06u, 0x20u,                                    /* */
        0xa9u, 0x0au, 0x8du, 0x01u, 0x20u,                      /* show background */
        0x4cu, 0x00u, 0x00u,                                    /* JMP loop (patched below) */
    };
    struct latch_fixture_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 119u;
    spec.nes2 = nes2;
    spec.prg_16k = 8u;
    spec.chr_8k = 8u;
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
    /* A NES 2.0 image declares the 8 KiB of CHR RAM beside its CHR ROM. */
    if (nes2 != 0u)
        out[11] = 0x07u;
    return size;
}

/* The MMC3 multicarts (mappers 37 and 47): 256 KiB PRG, 256 KiB CHR ROM, legacy
   iNES 1. The menu runs from the block that is mapped at power-on. It enables
   writes through $A001, selects block `first` through $6000 and reads the marker
   of that block's fixed bank at $C100, then selects block `second`, puts PRG bank
   1 of the block at $8000 and CHR page 4 of the block behind tile 0 and draws.
   Each marker is reduced to its 8 KiB bank number plus 2, so a wrong block
   changes the backdrop, a tile colour or the tile rows. Boot code and vectors
   are copied into the last 8 KiB bank of every block, given in `banks`; the
   builder itself writes them into the file's last bank. */
static inline size_t latch_multicart_build(uint8_t *out, size_t cap, uint8_t nes2, uint16_t mapper,
                                           uint8_t first, uint8_t second, const uint8_t *banks,
                                           size_t bank_count)
{
    const uint8_t boot[] = {
        0x78u,                                     /* SEI */
        0x2cu, 0x02u,  0x20u, 0x10u, 0xfbu,        /* wait: BIT $2002; BPL wait */
        0x2cu, 0x02u,  0x20u, 0x10u, 0xfbu,        /* wait for a second vblank */
        0xa9u, 0x80u,  0x8du, 0x01u, 0xa0u,        /* $A001 = $80: register writable */
        0xa9u, first,  0x8du, 0x00u, 0x60u,        /* select the first block */
        0xadu, 0x00u,  0xc1u, 0x4au, 0x4au, 0x4au, /* LDA $C100; LSR x3: the bank */
        0x18u, 0x69u,  0x02u, 0x85u, 0x00u,        /* CLC; ADC #$02; STA $00 */
        0xa9u, second, 0x8du, 0x00u, 0x60u,        /* select the second block */
        0xa9u, 0x06u,  0x8du, 0x00u, 0x80u,        /* select R6 */
        0xa9u, 0x01u,  0x8du, 0x01u, 0x80u,        /* PRG bank 1 of the block */
        0xadu, 0x00u,  0x81u, 0x4au, 0x4au, 0x4au, /* LDA $8100; LSR x3: the bank */
        0x18u, 0x69u,  0x02u, 0x85u, 0x01u,        /* CLC; ADC #$02; STA $01 */
        0xa9u, 0x00u,  0x8du, 0x00u, 0x80u,        /* select R0 */
        0xa9u, 0x04u,  0x8du, 0x01u, 0x80u,        /* CHR page 4 of the block */
        0xa9u, 0x3fu,  0x8du, 0x06u, 0x20u,        /* PPUADDR $3F00 */
        0xa9u, 0x00u,  0x8du, 0x06u, 0x20u,        /* */
        0xa5u, 0x01u,  0x8du, 0x07u, 0x20u,        /* backdrop: the second block's bank */
        0xa9u, 0x16u,  0x8du, 0x07u, 0x20u,        /* $3F01 */
        0xa9u, 0x2au,  0x8du, 0x07u, 0x20u,        /* $3F02 */
        0xa5u, 0x00u,  0x8du, 0x07u, 0x20u,        /* $3F03: the first block's bank */
        0xa9u, 0x00u,  0x8du, 0x06u, 0x20u,        /* PPUADDR $0000 */
        0x8du, 0x06u,  0x20u,                      /* */
        0xa9u, 0x0au,  0x8du, 0x01u, 0x20u,        /* show background */
        0x4cu, 0x00u,  0x00u,                      /* JMP loop (patched below) */
    };
    struct latch_fixture_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.mapper = mapper;
    spec.nes2 = nes2;
    spec.prg_16k = 16u;
    spec.chr_8k = 32u;
    spec.boot_addr = 0xe000u;
    spec.boot = boot;
    spec.boot_len = sizeof boot;
    size = latch_fixture_build_spec(out, cap, &spec);
    if (size == 0u)
        return 0u;
    {
        uint8_t *prg = out + 16u;
        uint8_t *top = prg + 16u * INES_PRG_BANK - 8192u;
        const uint16_t loop = (uint16_t)(0xe000u + sizeof boot - 3u);
        top[sizeof boot - 2u] = (uint8_t)(loop & 0xffu);
        top[sizeof boot - 1u] = (uint8_t)(loop >> 8u);
        for (size_t i = 0u; i < bank_count; ++i) {
            uint8_t *bank = prg + (size_t)banks[i] * 8192u;
            memcpy(bank, top, sizeof boot);
            memcpy(bank + 8192u - 6u, top + 8192u - 6u, 6u); /* the vectors */
        }
    }
    return size;
}

/* Mapper 37: the blocks end in 8 KiB banks 7, 15 and 31. The menu reads block
   3's fixed bank and draws from block 7. */
static inline size_t latch_m37_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    static const uint8_t banks[] = {7u, 15u};
    return latch_multicart_build(out, cap, nes2, 37u, 3u, 7u, banks, sizeof banks);
}

/* Mapper 47: the blocks end in 8 KiB banks 15 and 31. The menu reads block 0's
   fixed bank and draws from block 1. */
static inline size_t latch_m47_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    static const uint8_t banks[] = {15u};
    return latch_multicart_build(out, cap, nes2, 47u, 0u, 1u, banks, sizeof banks);
}

/* Mapper 69 (Sunsoft FME-7, NESdev Wiki "Sunsoft FME-7"): 128 KiB PRG and
   128 KiB CHR ROM, legacy iNES 1, so the loader gives it 8 KiB of PRG RAM. The
   program maps PRG banks 5, 6 and 7 and reads their markers, reads a PRG ROM
   marker through $6000, then turns that window into RAM, writes it and reads it
   back; the four bytes are the palette. Each NMI puts CHR page 9 behind tile 0
   and loads the CPU-cycle counter with 14000; the IRQ it raises in the middle of
   the picture puts CHR page 70 there, so the top and the bottom differ. */
static inline size_t latch_m69_build(uint8_t *out, size_t cap, uint8_t nes2)
{
    static const uint8_t boot[] = {
        0x78u,                                                  /* SEI */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu,                      /* wait: BIT $2002; BPL wait */
        0x2cu, 0x02u, 0x20u, 0x10u, 0xfbu,                      /* wait for a second vblank */
        0xa9u, 0x40u, 0x8du, 0x17u, 0x40u,                      /* APU frame IRQ off */
        0xa9u, 0x09u, 0x8du, 0x00u, 0x80u,                      /* command 9 */
        0xa9u, 0x05u, 0x8du, 0x00u, 0xa0u,                      /* bank 5 at $8000 */
        0xa9u, 0x0au, 0x8du, 0x00u, 0x80u,                      /* command A */
        0xa9u, 0x06u, 0x8du, 0x00u, 0xa0u,                      /* bank 6 at $A000 */
        0xa9u, 0x0bu, 0x8du, 0x00u, 0x80u,                      /* command B */
        0xa9u, 0x07u, 0x8du, 0x00u, 0xa0u,                      /* bank 7 at $C000 */
        0xa9u, 0x08u, 0x8du, 0x00u, 0x80u,                      /* command 8 */
        0xa9u, 0x02u, 0x8du, 0x00u, 0xa0u,                      /* ROM bank 2 at $6000 */
        0xadu, 0x00u, 0x61u, 0x85u, 0x03u,                      /* LDA $6100; STA $03 */
        0xa9u, 0xc0u, 0x8du, 0x00u, 0xa0u,                      /* RAM, enabled, at $6000 */
        0xa9u, 0x16u, 0x8du, 0x00u, 0x60u,                      /* LDA #$16; STA $6000 */
        0xadu, 0x00u, 0x60u, 0x85u, 0x01u,                      /* LDA $6000; STA $01 */
        0xadu, 0x00u, 0x81u, 0x85u, 0x00u,                      /* LDA $8100; STA $00 */
        0xadu, 0x00u, 0xa1u, 0x85u, 0x02u,                      /* LDA $A100; STA $02 */
        0xa9u, 0x3fu, 0x8du, 0x06u, 0x20u,                      /* PPUADDR $3F00 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u,                      /* */
        0xa5u, 0x00u, 0x8du, 0x07u, 0x20u,                      /* backdrop: $8100 */
        0xa5u, 0x01u, 0x8du, 0x07u, 0x20u,                      /* $3F01: the RAM byte */
        0xa5u, 0x02u, 0x8du, 0x07u, 0x20u,                      /* $3F02: $A100 */
        0xa5u, 0x03u, 0x8du, 0x07u, 0x20u,                      /* $3F03: ROM at $6100 */
        0xa9u, 0x00u, 0x8du, 0x06u, 0x20u, 0x8du, 0x06u, 0x20u, /* PPUADDR $0000 */
        0xa9u, 0x0au, 0x8du, 0x01u, 0x20u,                      /* show background */
        0xa9u, 0x80u, 0x8du, 0x00u, 0x20u,                      /* NMI on */
        0x58u,                                                  /* CLI */
        0x4cu, 0x00u, 0x00u,                                    /* JMP loop (patched below) */
    };
    /* IRQ: command D = 0 acknowledges and stops the counter; CHR page 70. */
    static const uint8_t irq[] = {
        0x48u,                             /* PHA */
        0xa9u, 0x0du, 0x8du, 0x00u, 0x80u, /* command D */
        0xa9u, 0x00u, 0x8du, 0x00u, 0xa0u, /* off */
        0x8du, 0x00u, 0x80u,               /* command 0 */
        0xa9u, 0x46u, 0x8du, 0x00u, 0xa0u, /* page 70 */
        0x68u, 0x40u,                      /* PLA; RTI */
    };
    /* NMI: CHR page 9, counter 14000 ($36B0), count and interrupt. */
    static const uint8_t nmi[] = {
        0x48u,                             /* PHA */
        0xa9u, 0x00u, 0x8du, 0x00u, 0x80u, /* command 0 */
        0xa9u, 0x09u, 0x8du, 0x00u, 0xa0u, /* page 9 */
        0xa9u, 0x0eu, 0x8du, 0x00u, 0x80u, /* command E */
        0xa9u, 0xb0u, 0x8du, 0x00u, 0xa0u, /* counter low */
        0xa9u, 0x0fu, 0x8du, 0x00u, 0x80u, /* command F */
        0xa9u, 0x36u, 0x8du, 0x00u, 0xa0u, /* counter high */
        0xa9u, 0x0du, 0x8du, 0x00u, 0x80u, /* command D */
        0xa9u, 0x81u, 0x8du, 0x00u, 0xa0u, /* count, IRQ on */
        0x68u, 0x40u,                      /* PLA; RTI */
    };
    struct latch_fixture_spec spec;
    size_t size;
    memset(&spec, 0, sizeof spec);
    spec.mapper = 69u;
    spec.nes2 = nes2;
    spec.prg_16k = 8u;
    spec.chr_8k = 16u;
    spec.boot_addr = 0xe000u;
    spec.boot = boot;
    spec.boot_len = sizeof boot;
    spec.irq_handler = irq;
    spec.irq_handler_len = sizeof irq;
    spec.irq_handler_addr = 0xf000u;
    size = latch_fixture_build_spec(out, cap, &spec);
    if (size == 0u)
        return 0u;
    {
        const size_t prg_size = 8u * INES_PRG_BANK;
        const size_t at = 16u + (prg_size - 8192u) + sizeof boot;
        const uint16_t loop = (uint16_t)(0xe000u + sizeof boot - 3u);
        out[at - 2u] = (uint8_t)(loop & 0xffu);
        out[at - 1u] = (uint8_t)(loop >> 8u);
        /* The builder points NMI at the boot program; put a handler at $F100. */
        memcpy(out + 16u + (prg_size - 8192u) + 0x1100u, nmi, sizeof nmi);
        out[16u + prg_size - 6u] = 0x00u;
        out[16u + prg_size - 5u] = 0xf1u;
    }
    return size;
}

#endif
