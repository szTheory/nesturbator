/* Owned model of one sprite output unit, written from the documented rules and sharing no code
   with src. A unit has a pattern shifter, a counter loaded with the sprite's X and a drawing
   state. The documented rules, each used below:
   - The counter counts down on every visible dot, including dots where rendering is off, and the
     unit starts drawing when it reaches zero. [NESdev forum t=26291: counters "do not stop until
     they have expired"; AccuracyCoin Stale Sprite Shift Regs subtests 2 and 3, asm lines
     2996-3125]
   - The shifter moves only while rendering is on; with rendering off it holds its bits.
     [NESdev forum t=26291: shifters clock only while rendering is on and the line is visible;
     AccuracyCoin Stale Sprite Shift Regs subtest 3, Stale BG Shift Registers subtest 3]
   - Dot 339 loads the counters only while rendering is on. With rendering off at dot 339 the unit
     keeps its drawing state from the previous line and draws from the first dot of the next line.
     [NESdev forum t=26291; AccuracyCoin Stale Sprite Shift Regs subtests 5 and 6]
   Ordering convention (the sources do not fix it): on a dot where rendering is on, a unit that was
   already drawing shifts before the dot's pixel is output, and a unit that starts on the dot
   outputs its first bit unshifted.
   `sprite_model_correct` follows the rules. The named wrong models each break one of them:
   `sprite_model_wrong_counters_need_rendering` counts only on dots with rendering on,
   `sprite_model_wrong_shift_while_off` shifts on every dot, `sprite_model_wrong_never_arm_at_339`
   leaves every unit drawing at the start of the line, and `sprite_model_wrong_arm_always` loads
   the counter at dot 339 whether rendering is on or not. No ROM bytes are used. */
#ifndef NESTURBATOR_TESTS_PPU_SPRITE_UNIT_MODEL_H
#define NESTURBATOR_TESTS_PPU_SPRITE_UNIT_MODEL_H

#include <stdint.h>

struct sprite_model_line {
    uint8_t pattern;        /* one plane; bit 7 is the first pixel */
    uint8_t x;              /* the sprite's X */
    uint8_t render_at_339;  /* rendering is on at dot 339 of the previous line */
    uint8_t render_on[256]; /* rendering is on at the dot that outputs pixel x */
};

enum sprite_model_flaw {
    SPRITE_MODEL_NONE = 0,
    SPRITE_MODEL_COUNTERS_NEED_RENDERING,
    SPRITE_MODEL_SHIFT_WHILE_OFF,
    SPRITE_MODEL_NEVER_ARM,
    SPRITE_MODEL_ARM_ALWAYS
};

/* Fills out[x] with 1 where the unit outputs a set pixel bit at x (before the rendering-on mask
   that hides sprites with rendering off). */
static inline void sprite_model_run(const struct sprite_model_line *in, enum sprite_model_flaw flaw,
                                    uint8_t out[256])
{
    uint8_t shifter = in->pattern;
    uint8_t counter = in->x;
    int armed = flaw == SPRITE_MODEL_ARM_ALWAYS ? 1 : in->render_at_339 != 0u;
    int drawing = flaw == SPRITE_MODEL_NEVER_ARM ? 1 : !armed;
    for (unsigned x = 0u; x < 256u; ++x) {
        int on = in->render_on[x] != 0u;
        if (drawing && x > 0u && (on || flaw == SPRITE_MODEL_SHIFT_WHILE_OFF))
            shifter = (uint8_t)(shifter << 1);
        if (!drawing && (on || flaw != SPRITE_MODEL_COUNTERS_NEED_RENDERING)) {
            if (counter == 0u)
                drawing = 1;
            else
                counter--;
        }
        out[x] = (uint8_t)(drawing && (shifter & 0x80u) != 0u);
    }
}

static inline void sprite_model_correct(const struct sprite_model_line *in, uint8_t out[256])
{
    sprite_model_run(in, SPRITE_MODEL_NONE, out);
}

static inline void sprite_model_wrong_counters_need_rendering(const struct sprite_model_line *in,
                                                              uint8_t out[256])
{
    sprite_model_run(in, SPRITE_MODEL_COUNTERS_NEED_RENDERING, out);
}

static inline void sprite_model_wrong_shift_while_off(const struct sprite_model_line *in,
                                                      uint8_t out[256])
{
    sprite_model_run(in, SPRITE_MODEL_SHIFT_WHILE_OFF, out);
}

static inline void sprite_model_wrong_never_arm_at_339(const struct sprite_model_line *in,
                                                       uint8_t out[256])
{
    sprite_model_run(in, SPRITE_MODEL_NEVER_ARM, out);
}

static inline void sprite_model_wrong_arm_always(const struct sprite_model_line *in,
                                                 uint8_t out[256])
{
    sprite_model_run(in, SPRITE_MODEL_ARM_ALWAYS, out);
}

/* The background shifters hold their 16-bit pattern bits across dots with rendering off.
   [AccuracyCoin Stale BG Shift Registers subtest 3: "the BG shifters are not clocked in HBlank"]
   The wrong model shifts them on every dot. */
static inline uint16_t sprite_model_bg_hold(uint16_t before, unsigned off_dots)
{
    (void)off_dots;
    return before;
}

static inline uint16_t sprite_model_wrong_bg_shift_while_off(uint16_t before, unsigned off_dots)
{
    return off_dots >= 16u ? 0u : (uint16_t)(before << off_dots);
}

#endif
