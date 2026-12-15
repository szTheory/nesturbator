/* Owned model of OAM corruption (OAM-09), written from the AccuracyCoin comment on "OAM
   Corruption" (asm lines 14300-14420, pinned commit 6bee919529289c555803b612b8c9e4f7eaaeeabb)
   and the NESdev Errata, sharing no code with src. The rules, each used below:
   - Rendering turned off on a visible line or the pre-render line leaves a pending corruption;
     on the first rendering dot after it is turned back on, OAM row 0 (bytes 0-7) replaces OAM
     row `seed` and secondary-OAM byte 0 replaces byte `seed`. Nothing changes at the disable.
   - The seed is the secondary-OAM address when the change lands. Dots 1-64: cycles 1 and 2 give
     0, 3 and 4 give 1, and so on up to $1F at cycles 63 and 64, the address after the landing
     dot's own step on alignments 1 and 2, so the seed is dot / 2 (dot 64 wraps to 0). Dots
     65-256: the address rounded up to a multiple of 4, where the address counts the secondary
     writes of earlier dots (a copy on the landing dot itself is not counted: an inference, no
     source says). Dots 257-320: the loop address with the increment counted before use on
     alignments 1 and 2: 1 at dot 257, one more at loop offsets 1 and 2, none at offsets 3-6,
     one more at offset 7 (an address of 6 at offset 2 corrupts row 7). Dots 321-340: the
     address is 0 after the 32 fetch increments, so nothing changes (forum t=24239, recalled,
     low-medium confidence).
   - A $2001 write lands three dots after the write on this alignment: a write after dot 7 lands
     on dot 10 and corrupts row 5. The ROM comment lists landing dots 7, 9 and 10 as rows 3, 4
     and 5, which `oc_anchor_row` repeats.
   `oc_flaw` names the wrong variants, each breaking one rule: `wrong_apply_at_disable` copies
   the row when rendering goes off, `wrong_seed_zero` always uses row 0, `wrong_no_landing_step`
   uses the address before the landing dot's step, `wrong_no_ceiling` skips the round-up in dots
   65-256, `wrong_delay_two` and `wrong_delay_four` land the write two and four dots later. No
   ROM bytes are used. */
#ifndef NESTURBATOR_TESTS_PPU_OAM_CORRUPT_MODEL_H
#define NESTURBATOR_TESTS_PPU_OAM_CORRUPT_MODEL_H

#include <stdint.h>

enum oc_flaw {
    OC_CORRECT = 0,
    OC_WRONG_APPLY_AT_DISABLE,
    OC_WRONG_SEED_ZERO,
    OC_WRONG_NO_LANDING_STEP,
    OC_WRONG_NO_CEILING,
    OC_WRONG_DELAY_TWO,
    OC_WRONG_DELAY_FOUR,
    OC_FLAW_COUNT
};

static const char *const OC_FLAW_NAME[OC_FLAW_COUNT] = {
    "correct",          "wrong_apply_at_disable", "wrong_seed_zero", "wrong_no_landing_step",
    "wrong_no_ceiling", "wrong_delay_two",        "wrong_delay_four"};

/* The ROM's documented rows for landing dots 7, 9 and 10 (no delay, two dots, three dots). */
static inline unsigned oc_anchor_row(unsigned landing_dot)
{
    return landing_dot == 7u ? 3u : landing_dot == 9u ? 4u : landing_dot == 10u ? 5u : 99u;
}

/* Secondary-OAM writes made before `landing_dot` when sprites 0..sprites-1 of primary OAM are in
   range and nothing else is: each copy writes on four even dots, 66 + 8k to 72 + 8k. */
static inline unsigned oc_writes_before(unsigned landing_dot, unsigned sprites)
{
    unsigned count = 0u;
    for (unsigned k = 0u; k < sprites; ++k)
        for (unsigned d = 66u + 8u * k; d <= 72u + 8u * k; d += 2u)
            if (d < landing_dot)
                ++count;
    return count;
}

/* 1 when the copy is made when rendering goes off instead of after it comes back. */
static inline int oc_applied_at_disable(enum oc_flaw flaw)
{
    return flaw == OC_WRONG_APPLY_AT_DISABLE;
}

/* The corrupted row for a change that lands on `landing` (the write comes three dots earlier on
   this alignment; 0 stands for the idle dot after 340). Row 0 stands for "nothing changes". The
   wrong delays land one dot earlier or later than the write's three dots. */
static inline unsigned oc_row(enum oc_flaw flaw, unsigned landing, unsigned sprites)
{
    unsigned land = landing;
    if (flaw == OC_WRONG_SEED_ZERO)
        return 0u;
    if (flaw == OC_WRONG_DELAY_TWO)
        land = landing - 1u;
    else if (flaw == OC_WRONG_DELAY_FOUR)
        land = landing + 1u;
    if (land <= 1u || land > 320u)
        return 0u;
    if (land < 65u)
        return (flaw == OC_WRONG_NO_LANDING_STEP ? (land - 1u) / 2u : land / 2u) & 31u;
    if (land <= 256u) {
        unsigned writes = oc_writes_before(land, sprites);
        return (flaw == OC_WRONG_NO_CEILING ? writes : (writes + 3u) & ~3u) & 31u;
    }
    unsigned offset = land - 257u;
    unsigned slot = offset / 8u;
    unsigned k = offset % 8u;
    unsigned step = k < 3u ? k + 1u : (k < 7u ? 3u : 4u);
    unsigned before = k < 3u ? k : 3u;
    return (4u * slot + (flaw == OC_WRONG_NO_LANDING_STEP ? before : step)) & 31u;
}

#endif
