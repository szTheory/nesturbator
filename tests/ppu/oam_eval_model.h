/* Owned model of the primary OAM address walk during sprite evaluation.
   `correct_step`: an out-of-range Y advances 4 and masks with $FC while
   secondary OAM has room; once it is full the sprite index n and the byte
   offset m each advance by one without carry from m into n ("If the value is
   not in range, increment n and m (without carry)", NESdev Wiki, PPU sprite
   evaluation, step 3b); the copied X byte repeats the range test with +1 then
   $FC. The model used to advance the full-OAM2 address by exactly 5, which
   carries from m = 3 into n; the hardware does no such carry, so that
   assertion was replaced and the address plus 5 is now the named wrong model.
   `wrong_step` also keeps the other superseded behaviour, no X re-test. No ROM
   bytes are used; the addresses are the test's own named dots. */
#ifndef NESTURBATOR_TESTS_PPU_OAM_EVAL_MODEL_H
#define NESTURBATOR_TESTS_PPU_OAM_EVAL_MODEL_H

#include <stdint.h>

enum oam_eval_role { OAM_EVAL_Y = 0, OAM_EVAL_X = 1 };

struct oam_eval_step {
    uint8_t n;
    uint8_t m;
};

/* The walk position for an address; the six-bit sprite index wraps. */
static inline struct oam_eval_step oam_eval_step_from_address(uint16_t address)
{
    struct oam_eval_step out;
    out.n = (uint8_t)((address >> 2) & 63u);
    out.m = (uint8_t)(address & 3u);
    return out;
}

static inline struct oam_eval_step oam_eval_correct_step(uint8_t n, uint8_t m, uint8_t eval_count,
                                                         enum oam_eval_role role, int in_range)
{
    uint16_t address = (uint16_t)((uint16_t)n * 4u + m);
    if (in_range != 0)
        return oam_eval_step_from_address((uint16_t)(address + 1u));
    if (role == OAM_EVAL_Y) {
        if (eval_count == 8u) {
            struct oam_eval_step full;
            full.n = (uint8_t)((n + 1u) & 63u);
            full.m = (uint8_t)((m + 1u) & 3u);
            return full;
        }
        return oam_eval_step_from_address((uint16_t)((address + 4u) & 0xfcu));
    }
    return oam_eval_step_from_address((uint16_t)((address + 1u) & 0xfcu));
}

static inline struct oam_eval_step oam_eval_wrong_step(uint8_t n, uint8_t m, uint8_t eval_count,
                                                       enum oam_eval_role role, int in_range)
{
    uint16_t address = (uint16_t)((uint16_t)n * 4u + m);
    struct oam_eval_step out;
    if (in_range != 0 || role == OAM_EVAL_X)
        return oam_eval_step_from_address((uint16_t)(address + 1u));
    if (eval_count == 8u)
        return oam_eval_step_from_address((uint16_t)(address + 5u));
    out.n = (uint8_t)((n + 1u) & 63u);
    out.m = 0u;
    return out;
}

static inline int oam_eval_step_equal(struct oam_eval_step a, struct oam_eval_step b)
{
    return a.n == b.n && a.m == b.m;
}

/* Owned model of the secondary-OAM address counter and overflow latch.
   `correct_step` advances at the 8-dot fetch offsets 0, 1, 2 and 7, wraps a
   step past 31 to 0 while raising the latch, and does not move once latched.
   `wrong_step` is the superseded core: it advances on every fetch offset and
   never latches, so its address and latch diverge from the correct step.
   [AccuracyCoin Frozen OAM2 Increment and Misaligned OAM2 Address; HWP.18
   obj_eval; NESdev Wiki, PPU sprite evaluation] */
struct oam2_step {
    uint8_t addr;
    uint8_t overflow;
};

static inline int oam2_correct_step_increments(unsigned offset)
{
    return offset == 0u || offset == 1u || offset == 2u || offset == 7u;
}

static inline struct oam2_step oam2_correct_step(struct oam2_step before, unsigned offset)
{
    struct oam2_step out = before;
    if (out.overflow != 0u || !oam2_correct_step_increments(offset))
        return out;
    if (out.addr == 31u) {
        out.addr = 0u;
        out.overflow = 1u;
    } else {
        out.addr = (uint8_t)(out.addr + 1u);
    }
    return out;
}

static inline struct oam2_step oam2_wrong_step(struct oam2_step before, unsigned offset)
{
    struct oam2_step out = before;
    (void)offset;
    out.addr = (uint8_t)((out.addr + 1u) & 31u);
    out.overflow = 0u;
    return out;
}

static inline int oam2_step_equal(struct oam2_step a, struct oam2_step b)
{
    return a.addr == b.addr && a.overflow == b.overflow;
}

/* The address-model readback returns OAM2[addr]; the superseded core always
   returned OAM2[0], which is the wrong observable when the address is not
   zero. The documented empty-slot fallback is asserted in test_oam2.c. */
static inline uint8_t oam2_readback_correct(const uint8_t *secondary_oam, uint8_t addr)
{
    return secondary_oam[addr];
}

static inline uint8_t oam2_readback_wrong(const uint8_t *secondary_oam, uint8_t addr)
{
    (void)addr;
    return secondary_oam[0];
}

#endif /* NESTURBATOR_TESTS_PPU_OAM_EVAL_MODEL_H */
