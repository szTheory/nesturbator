/* Mapper 23, Konami VRC2/VRC4: one board carrying VRC2b, VRC4f, VRC4e and the
   combined/legacy path, selected on demand from the header's submapper (the
   MMC3 pattern). Source: NESdev Wiki "VRC2 and VRC4" (r24812), "VRC2 pinout"
   (r24815), "NES 2 submappers" (r24451) and "Mirroring" (r24072).

   The variant is derived from mapper.submapper: 3 is VRC2b, 1 is VRC4f, 2 is
   VRC4e and 0 is the combined/legacy path (every iNES 1 header is 0).
   Submapper 4 and above is refused by the loader, so the board never loads it.
   The variant is never serialized: the state header already carries and checks
   the submapper, and init must not touch a register.

   Register select: VRC2b and VRC4f use CPU A0-A1; VRC4e uses A2-A3. The
   combined/legacy path tries the A0/A1 map first ($x000-$x003) and only then
   the A2/A3 map ($x004/$x008/$x00C). The two maps must not be applied at once:
   $B001 is A0/A1 register 1 and A2/A3 register 0, so a naive pair of masks writes
   two CHR registers and corrupts VRC2b CHR banking.

   PRG: $8000 block = prg[0] (5-bit), $A000 block = prg[1] (5-bit). VRC2 fixes
   $C000-$FFFF to the last 16 KiB. VRC4 fixes $E000-$FFFF to the last 8 KiB and
   puts the second-last 8 KiB at $C000-$DFFF; $9002 bit 1 swaps $8000 and $C000.

   CHR: eight 1 KiB windows at $B000-$EFFF. Each register is written as a low
   nibble at the even address and the high bits at the odd address; VRC2 is
   8-bit (bit 8 ignored) and VRC4 is 9-bit.

   Mirroring: $9000 block. VRC2b uses $9000-$9003 bit 0 only (the m bit is
   ignored). VRC4 uses $9000 bits 1-0 (vertical, horizontal, one-screen A/B).
   For the combined/legacy path a write to $9002 is the presumed VRC4 RAM/swap
   control (.... ..MW): bit 0 = PRG RAM enable, bit 1 = PRG swap. That is the
   documented $9002 collision: a VRC2b image writing $01 there for mirroring
   enables the presumed RAM instead.

   $6000-$6FFF is the VRC2b latch while the presumed VRC4 RAM is disabled: the
   page is open bus and cpu_read substitutes (value & $FE) | latch; a write
   latches D0. While RAM is enabled 2 KiB of PRG RAM is mirrored once over
   $6000-$6FFF and the latch is not substituted. $7000-$7FFF is always open
   bus. VRC2b has no RAM/swap register and keeps the latch always; VRC4f/e have
   no latch and put RAM/swap at $9002 (f) or $9008 (e).

   Known limit of the combined model: a legacy VRC2b image under the VRC4
   presumption can have VRC4 one-screen mirroring and PRG swap applied. NESdev
   documents Wai Wai World corrupting backgrounds in vertically scrolling
   stages and the ending under VRC4 capabilities. The owner-local reference run
   reports per-title results; a broken VRC2b title is a host header-override
   follow-up, never a heuristic.

   IRQ (VRC4f, VRC4e and the combined/legacy path; VRC2b has none): one 8-bit
   counter. The IRQ registers follow the same select as the CHR and control
   blocks: VRC4f uses A0/A1 ($F000-$F003), VRC4e uses A2/A3 ($F000/$F004/$F008/
   $F00C), and the combined/legacy path takes the A2/A3 map when its bits are
   nonzero and the A0/A1 map otherwise. At the selected offsets $F000 writes
   the latch's low nibble and $F004/$F001 its high nibble; the counter is
   internal and reloads from the latch. $F008/$F002 is .... .MEA: M=1
   clocks the counter every CPU cycle, M=0 clocks it through the 114/114/113
   scanline prescaler (start 341, subtract 3 per CPU cycle, add 341 and clock
   at or below zero). Any control write acknowledges the line and resets the
   prescaler; with E set it also reloads the counter, and with E clear the
   counter is unchanged and neither the counter nor the prescaler clocks.
   $F00C/$F003 copies A to E and acknowledges without touching the counter or
   prescaler. On each counter clock the counter increments, or at $FF reloads
   from the latch and trips. Source: NESdev Wiki "VRC IRQ" (r22720).

   The scanline mode is a model choice: hardware clocks the counter on PPU A12
   rises, and this board has no A12 hook, so the documented prescaler runs over
   CPU cycles instead. The same-cycle rule is an inference from the bus order:
   src/bus.c runs the write hook after the cycle's clock and before the
   interrupt sample, so a register write wins over a counter event tied on its
   own cycle; the owned same-cycle test proves it.

   Power-on $9002 = 0, seeded in the loader, deliberately the opposite of
   MMC3's RAM-enabled seed, so a VRC2b title that never writes $9002 still reads
   its latch. init sets the watch bits only and never touches a register. */
#include "internal.h"
#include "state.h"

enum vrc_variant {
    VRC_VARIANT_LEGACY = 0,
    VRC_VARIANT_VRC4F,
    VRC_VARIANT_VRC4E,
    VRC_VARIANT_VRC2B
};

static enum vrc_variant vrc_variant_of(const struct nesturbator__mapper *m)
{
    switch (m->submapper) {
    case 3u:
        return VRC_VARIANT_VRC2B;
    case 1u:
        return VRC_VARIANT_VRC4F;
    case 2u:
        return VRC_VARIANT_VRC4E;
    default:
        return VRC_VARIANT_LEGACY;
    }
}

static int vrc_has_latch(enum vrc_variant v)
{
    return v == VRC_VARIANT_VRC2B || v == VRC_VARIANT_LEGACY;
}

static int vrc_has_ram_control(enum vrc_variant v)
{
    return v != VRC_VARIANT_VRC2B;
}

static int vrc_nine_bit_chr(enum vrc_variant v)
{
    return v != VRC_VARIANT_VRC2B;
}

static int vrc_has_irq(enum vrc_variant v)
{
    return v != VRC_VARIANT_VRC2B;
}

#define VRC_IRQ_CONTROL_MODE 0x04u   /* .... .M..: 1 cycle, 0 scanline */
#define VRC_IRQ_CONTROL_ENABLE 0x02u /* .... ..E. */
#define VRC_IRQ_CONTROL_ACK 0x01u    /* .... ...A */

static void vrc_init(struct nesturbator *nes)
{
    nes->map.watch =
        NESTURBATOR_WATCH_CPU_WRITE | NESTURBATOR_WATCH_CPU_READ | NESTURBATOR_WATCH_CPU_CLOCK;
}

/* One 8 KiB PRG window (window 0 is $8000) from an 8 KiB bank number. Every
   page wraps by true modulo against the validated size, so a 5-bit register
   value cannot point outside the allocation. */
static void map_prg_window(struct nesturbator *nes, uint32_t window, uint32_t bank_8k)
{
    for (uint32_t i = 0u; i < 8u; ++i) {
        nes->map.cpu_r[16u + window * 8u + i] = nesturbator__map_prg(nes, bank_8k * 8u + i);
        nes->map.cpu_w[16u + window * 8u + i] = NULL;
    }
}

/* One 1 KiB CHR page; writable only for CHR-RAM, as the shared helpers are. */
static void map_chr_1k(struct nesturbator *nes, uint32_t page, uint32_t bank_1k)
{
    nes->map.chr_r[page] = nesturbator__map_chr(nes, bank_1k);
    nes->map.chr_w[page] = nes->cart.chr_is_ram != 0u ? nesturbator__map_chr(nes, bank_1k) : NULL;
}

/* $6000-$6FFF: 2 KiB of PRG RAM mirrored once over the four 1 KiB pages, or
   NULL pages when disabled. $7000-$7FFF is always NULL (open bus). */
static void map_prg_ram_2k(struct nesturbator *nes, int enabled)
{
    for (uint32_t i = 0u; i < 4u; ++i) {
        uint8_t *page = enabled && nes->cart.prg_ram != NULL
                            ? nes->cart.prg_ram + (size_t)(i & 1u) * 1024u
                            : NULL;
        nes->map.cpu_r[8u + i] = page;
        nes->map.cpu_w[8u + i] = page;
    }
    for (uint32_t i = 12u; i < 16u; ++i) {
        nes->map.cpu_r[i] = NULL;
        nes->map.cpu_w[i] = NULL;
    }
}

static void vrc_rebuild(struct nesturbator *nes)
{
    const struct nesturbator__mapper *m = &nes->mapper;
    const enum vrc_variant v = vrc_variant_of(m);
    const uint32_t banks_8k = (uint32_t)(nes->cart.prg_size / 8192u);
    const uint32_t second_last = banks_8k >= 2u ? banks_8k - 2u : 0u;
    const uint32_t last = banks_8k - 1u;
    const uint32_t prg0 = (uint32_t)(m->reg.vrc.prg[0] & 0x1fu);
    const uint32_t prg1 = (uint32_t)(m->reg.vrc.prg[1] & 0x1fu);
    const int swap = vrc_has_ram_control(v) && (m->reg.vrc.prg_control & 2u) != 0u;
    map_prg_window(nes, 0u, swap ? second_last : prg0);
    map_prg_window(nes, 1u, prg1);
    map_prg_window(nes, 2u, swap ? prg0 : second_last);
    map_prg_window(nes, 3u, last);
    for (uint32_t i = 0u; i < 8u; ++i)
        map_chr_1k(nes, i, (uint32_t)m->reg.vrc.chr[i]);
    {
        /* The four nametable arrangements, in the MMC3 order: bit 0 clear is
           vertical (0,1,0,1) and set is horizontal (0,0,1,1); bits 1-0 select
           one-screen A (0,0,0,0) or B (1,1,1,1). NESdev Wiki "Mirroring". */
        static const uint8_t arrangements[4][4] = {
            {0u, 1u, 0u, 1u},
            {0u, 0u, 1u, 1u},
            {0u, 0u, 0u, 0u},
            {1u, 1u, 1u, 1u},
        };
        const uint32_t arrangement = v == VRC_VARIANT_VRC2B ? (uint32_t)(m->reg.vrc.mirror & 1u)
                                                            : (uint32_t)(m->reg.vrc.mirror & 3u);
        for (uint32_t i = 0u; i < 4u; ++i)
            nes->map.nt[i] = arrangements[arrangement][i];
    }
    map_prg_ram_2k(nes, vrc_has_ram_control(v) && (m->reg.vrc.prg_control & 1u) != 0u);
}

/* One CHR register: a low nibble at the even address and the high bits at the
   odd address. VRC2 stores 8 bits (bit 8 ignored); VRC4 stores 9. */
static void write_chr(struct nesturbator__mapper *m, uint32_t index, int high, uint8_t value,
                      int nine_bit)
{
    uint16_t cur = m->reg.vrc.chr[index];
    if (!high) {
        cur = (uint16_t)((cur & 0x1f0u) | (value & 0x0fu));
    } else {
        const uint16_t bits = (uint16_t)(nine_bit ? (value & 0x1fu) : (value & 0x0fu));
        cur = (uint16_t)((cur & 0x00fu) | (uint16_t)(bits << 4u));
    }
    m->reg.vrc.chr[index] = cur;
}

/* Decode a write in the $B000-$EFFF CHR block. VRC2b and VRC4f select the
   register pair with A1 and the low/high half with A0; VRC4e uses A3 and A2.
   The combined path uses A0/A1 when bits 2-3 are clear and A2/A3 otherwise. */
static void write_chr_register(struct nesturbator__mapper *m, enum vrc_variant v, uint16_t addr,
                               uint8_t value)
{
    const uint32_t range_index = ((uint32_t)(addr >> 12u) & 0xfu) - 0xbu; /* 0..3 for $B-$E */
    uint32_t pair;
    uint32_t nibble;
    if (v == VRC_VARIANT_VRC4E || (v == VRC_VARIANT_LEGACY && (addr & 0x0cu) != 0u)) {
        pair = ((uint32_t)addr >> 3u) & 1u;
        nibble = ((uint32_t)addr >> 2u) & 1u;
    } else {
        pair = ((uint32_t)addr >> 1u) & 1u;
        nibble = (uint32_t)addr & 1u;
    }
    write_chr(m, range_index * 2u + pair, nibble != 0u, value, vrc_nine_bit_chr(v));
}

/* Decode a write in the $9000 block. Returns 0 when the address names no
   register for this variant, so the caller does not rebuild. */
static int write_mirror_or_control(struct nesturbator__mapper *m, enum vrc_variant v, uint16_t addr,
                                   uint8_t value)
{
    switch (v) {
    case VRC_VARIANT_VRC2B:
        if ((addr & 0xfffcu) != 0x9000u)
            return 0;
        m->reg.vrc.mirror = (uint8_t)(value & 1u);
        return 1;
    case VRC_VARIANT_VRC4F:
        if ((addr & 3u) == 0u)
            m->reg.vrc.mirror = (uint8_t)(value & 3u);
        else if ((addr & 3u) == 2u)
            m->reg.vrc.prg_control = (uint8_t)(value & 3u);
        else
            return 0;
        return 1;
    case VRC_VARIANT_VRC4E:
        if ((((uint32_t)addr >> 2u) & 3u) == 0u)
            m->reg.vrc.mirror = (uint8_t)(value & 3u);
        else if ((((uint32_t)addr >> 2u) & 3u) == 2u)
            m->reg.vrc.prg_control = (uint8_t)(value & 3u);
        else
            return 0;
        return 1;
    default:
        /* Combined/legacy: the A0/A1 map first, then the A2/A3 map. $9002 is
           the single behavioural collision and is handled once, as the VRC4
           RAM/swap control under the legacy presumption. */
        if ((addr & 0x0cu) == 0u) {
            const uint32_t a0a1 = (uint32_t)addr & 3u;
            if (a0a1 == 2u)
                m->reg.vrc.prg_control = (uint8_t)(value & 3u);
            else
                m->reg.vrc.mirror = (uint8_t)(value & 3u);
        } else {
            const uint32_t a2a3 = ((uint32_t)addr >> 2u) & 3u;
            if (a2a3 == 2u)
                m->reg.vrc.prg_control = (uint8_t)(value & 3u);
            else if (a2a3 == 0u)
                m->reg.vrc.mirror = (uint8_t)(value & 3u);
            else
                return 0;
        }
        return 1;
    }
}

/* One counter clock: the counter counts up and at $FF reloads from the latch
   and trips. Returns 1 when it tripped, so the caller updates the line. */
static int vrc_counter_clock(struct nesturbator__mapper *m)
{
    if (m->reg.vrc.irq_counter == 0xffu) {
        m->reg.vrc.irq_counter = m->reg.vrc.irq_latch;
        m->irq = 1u;
        return 1;
    }
    m->reg.vrc.irq_counter = (uint8_t)(m->reg.vrc.irq_counter + 1u);
    return 0;
}

/* The IRQ sub-register a write names, on the same A0/A1 (VRC4f) or A2/A3
   (VRC4e) select as the CHR and control blocks. The combined/legacy path takes
   the A2/A3 map when its bits are nonzero and the A0/A1 map otherwise, so
   $F000-$F003 and $F004/$F008/$F00C both arm the same four registers. */
static uint32_t vrc_irq_subregister(enum vrc_variant v, uint16_t addr)
{
    if (v == VRC_VARIANT_VRC4E)
        return ((uint32_t)addr >> 2u) & 3u;
    if (v == VRC_VARIANT_LEGACY && (((uint32_t)addr >> 2u) & 3u) != 0u)
        return ((uint32_t)addr >> 2u) & 3u;
    return (uint32_t)addr & 3u;
}

/* The VRC4 IRQ registers at the variant's selected offsets. The latch is split
   across the low (low nibble) and high (high nibble) registers. Any control
   write acknowledges and resets the prescaler; with E set it reloads the
   counter. The acknowledge-copy register copies A to E without touching the
   counter or prescaler. */
static void vrc_irq_write(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    struct nesturbator__mapper *m = &nes->mapper;
    switch (vrc_irq_subregister(vrc_variant_of(m), addr)) {
    case 0u:
        m->reg.vrc.irq_latch = (uint8_t)((m->reg.vrc.irq_latch & 0xf0u) | (value & 0x0fu));
        return;
    case 1u:
        m->reg.vrc.irq_latch = (uint8_t)((m->reg.vrc.irq_latch & 0x0fu) | ((value & 0x0fu) << 4u));
        return;
    case 2u:
        m->reg.vrc.irq_control = (uint8_t)(value & 0x07u);
        m->irq = 0u;
        m->reg.vrc.irq_prescaler = 341u;
        if ((m->reg.vrc.irq_control & VRC_IRQ_CONTROL_ENABLE) != 0u)
            m->reg.vrc.irq_counter = m->reg.vrc.irq_latch;
        break;
    default: /* The acknowledge-copy register: E := A; counter and prescaler untouched. */
        m->reg.vrc.irq_control =
            (uint8_t)((m->reg.vrc.irq_control & ~VRC_IRQ_CONTROL_ENABLE) |
                      ((value & VRC_IRQ_CONTROL_ACK) != 0u ? VRC_IRQ_CONTROL_ENABLE : 0u));
        m->irq = 0u;
        break;
    }
    nesturbator__irq_update(nes);
}

/* One completed CPU cycle. With E set, cycle mode clocks every cycle and
   scanline mode clocks through the 114/114/113 prescaler; with E clear neither
   the counter nor the prescaler clocks. */
static void vrc_cpu_clock(struct nesturbator *nes, uint64_t cpu_cycle)
{
    struct nesturbator__mapper *m = &nes->mapper;
    int tripped = 0;
    (void)cpu_cycle;
    if (!vrc_has_irq(vrc_variant_of(m)))
        return;
    if ((m->reg.vrc.irq_control & VRC_IRQ_CONTROL_ENABLE) == 0u)
        return;
    if ((m->reg.vrc.irq_control & VRC_IRQ_CONTROL_MODE) != 0u) {
        tripped = vrc_counter_clock(m);
    } else if (m->reg.vrc.irq_prescaler <= 3u) {
        m->reg.vrc.irq_prescaler = (uint16_t)(m->reg.vrc.irq_prescaler + 341u - 3u);
        tripped = vrc_counter_clock(m);
    } else {
        m->reg.vrc.irq_prescaler = (uint16_t)(m->reg.vrc.irq_prescaler - 3u);
    }
    if (tripped)
        nesturbator__irq_update(nes);
}

static void vrc_cpu_write(struct nesturbator *nes, uint16_t addr, uint8_t value, uint64_t cpu_cycle)
{
    struct nesturbator__mapper *m = &nes->mapper;
    const enum vrc_variant v = vrc_variant_of(m);
    (void)cpu_cycle;
    if (addr >= 0x6000u && addr <= 0x6fffu) {
        if (vrc_has_latch(v) && (m->reg.vrc.prg_control & 1u) == 0u)
            m->reg.vrc.vrc2_latch = (uint8_t)(value & 1u);
        return;
    }
    if (addr < 0x8000u)
        return;
    switch (addr & 0xf000u) {
    case 0x8000u:
        m->reg.vrc.prg[0] = (uint8_t)(value & 0x1fu);
        break;
    case 0x9000u:
        if (!write_mirror_or_control(m, v, addr, value))
            return;
        break;
    case 0xa000u:
        m->reg.vrc.prg[1] = (uint8_t)(value & 0x1fu);
        break;
    case 0xb000u:
    case 0xc000u:
    case 0xd000u:
    case 0xe000u:
        write_chr_register(m, v, addr, value);
        break;
    default: /* $F000-$FFFF: the VRC4 IRQ registers, with no page-table change. */
        if (vrc_has_irq(v))
            vrc_irq_write(nes, addr, value);
        return;
    }
    nes->map.ops.rebuild(nes);
}

/* BOARD-07: while the presumed VRC4 RAM is disabled, $6000-$6FFF is open bus
   with the VRC2b latch substituted into D0. $7000-$7FFF and every enabled-RAM
   read pass the bus value through unchanged. VRC4f/e have no latch. */
static uint8_t vrc_cpu_read(struct nesturbator *nes, uint16_t addr, uint8_t value)
{
    const struct nesturbator__mapper *m = &nes->mapper;
    const enum vrc_variant v = vrc_variant_of(m);
    if (!vrc_has_latch(v))
        return value;
    if (addr >= 0x6000u && addr <= 0x6fffu && (m->reg.vrc.prg_control & 1u) == 0u)
        return (uint8_t)((value & 0xfeu) | m->reg.vrc.vrc2_latch);
    return value;
}

/* State: the registers in struct field order (66-CONTEXT.md). The variant is
   not serialized; the state header carries the submapper. VRC2b has no IRQ and
   no RAM/swap register, so a VRC2b state that carries the line up, E set or a
   nonzero prg_control cannot have come from the board. */
static void vrc_state(struct nesturbator__mapper *m, struct nesturbator__sio *io)
{
    for (unsigned i = 0u; i < 2u; ++i)
        nesturbator__sio_u8(io, &m->reg.vrc.prg[i], 31u);
    for (unsigned i = 0u; i < 8u; ++i)
        nesturbator__sio_u16(io, &m->reg.vrc.chr[i], 511u);
    nesturbator__sio_u8(io, &m->reg.vrc.mirror, 3u);
    {
        const uint8_t prg_control = nesturbator__sio_u8(io, &m->reg.vrc.prg_control, 3u);
        nesturbator__sio_u8(io, &m->reg.vrc.irq_latch, 255u);
        nesturbator__sio_u8(io, &m->reg.vrc.irq_counter, 255u);
        {
            const uint8_t control = nesturbator__sio_u8(io, &m->reg.vrc.irq_control, 7u);
            /* The board raises its line only while E is set (NESdev VRC IRQ). */
            nesturbator__sio_check(io, io->irq == 0u || (control & VRC_IRQ_CONTROL_ENABLE) != 0u);
            if (vrc_variant_of(m) == VRC_VARIANT_VRC2B) {
                nesturbator__sio_check(io, io->irq == 0u);
                nesturbator__sio_check(io, (control & VRC_IRQ_CONTROL_ENABLE) == 0u);
                nesturbator__sio_check(io, prg_control == 0u);
            }
        }
    }
    nesturbator__sio_u16(io, &m->reg.vrc.irq_prescaler, 341u);
    nesturbator__sio_u8(io, &m->reg.vrc.vrc2_latch, 1u);
}

void nesturbator__mapper_vrc_ops(struct nesturbator__mapper_ops *out)
{
    out->init = vrc_init;
    out->rebuild = vrc_rebuild;
    out->cpu_write = vrc_cpu_write;
    out->ppu_a12 = NULL;
    out->ppu_read = NULL;
    out->state = vrc_state;
    out->cpu_clock = vrc_cpu_clock;
    out->cpu_read = vrc_cpu_read;
}
