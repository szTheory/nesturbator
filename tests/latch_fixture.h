/* Owned latch-board ROM fixtures. Every instruction and marker is authored here. */
#ifndef NESTURBATOR_TESTS_LATCH_FIXTURE_H
#define NESTURBATOR_TESTS_LATCH_FIXTURE_H

#include "ines.h"

#define LATCH_FIXTURE_CAP (16u + 4u * INES_PRG_BANK + 8u * INES_CHR_BANK)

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
#endif
