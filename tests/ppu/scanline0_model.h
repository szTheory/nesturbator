/* Owned model of what scanline 0 shows, written from the documented rules and sharing no code
   with src. The rules, each used below:
   - The pre-render line neither clears nor evaluates secondary OAM, so whatever the visible
     lines left there is what its sprite fetch loads. [NESdev forum t=26291, Fiskbit, 9 Oct 2025:
     "OAM2 init cannot clear OAM2", the fetch phase "should work as normal, so it will load the
     8 sprites from OAM2"; NESdev Wiki, PPU sprite evaluation: "Sprite evaluation does not happen
     on the pre-render scanline"]
   - The fetch's range test uses only the low eight bits of the line and does not wrap: line 261
     is checked as line 5, so a slot shows row 5 - Y when that is 0-7, and a hidden Y = $FF never
     does. [forum t=26291: "the in-range check only uses the bottom 8 bits of the vertical
     counter"]
   - The sprite-zero flag is forced to 0 at dot 65 with rendering on, so a stale 1 cannot make a
     hit on line 0; with rendering off at dot 65 it is not cleared. [forum t=26291]
   - On an odd frame the skipped dot 340 leaves every unit drawing at line 0 dot 1, so each
     unit's first pixel is output at x = 0, and the other seven pixels are drawn in place, at
     X + 1 to X + 7; nothing is drawn at X. A unit whose X is 255 has no pixel past the first.
     [forum t=26291, Fiskbit, 9 Oct 2025: "The first pixel shifting cancels out with the delayed
     count, so the remaining 7 pixels are drawn in the same place they normally are", and 12 Oct
     2025: "The other 7 pixels of each sprite are drawn as normal". The AccuracyCoin comment (asm
     lines 15800-15835) says "shifted left by 1 pixel"; the forum's hardware analysis is
     followed]
   - Rendering turned off during the secondary-OAM clear leaves the bytes the clear had not
     reached; the fetch range-tests whatever secondary OAM holds, so a stale in-range sprite in
     such a slot is drawn. The clear writes one byte per even dot with rendering on, in order.
     [forum t=26291; NESdev Wiki, PPU sprite evaluation]
   - $2004 on dots 65-256 of the pre-render line returns the secondary-OAM byte at the counter,
     which stays 0 there. This is a model choice: no source states it.
   `s0_flaw` names the model's wrong variants; each breaks one rule: `wrong_prerender_clear`
   clears secondary OAM on the pre-render line, `wrong_wrap8` range-tests with an eight-bit wrap,
   `wrong_no_latch_clear` keeps a stale sprite-zero flag, `wrong_no_skip_pixel` has no first pixel
   at x = 0, `wrong_shift_left` puts the other seven pixels one pixel left, `wrong_count_drops`
   drops every slot when rendering goes off during the clear, and `wrong_view_ff` reads $FF on
   $2004 during dots 65-256. No ROM bytes are used. */
#ifndef NESTURBATOR_TESTS_PPU_SCANLINE0_MODEL_H
#define NESTURBATOR_TESTS_PPU_SCANLINE0_MODEL_H

#include <stdint.h>
#include <string.h>

enum s0_flaw {
    S0_CORRECT = 0,
    S0_WRONG_PRERENDER_CLEAR,
    S0_WRONG_WRAP8,
    S0_WRONG_NO_LATCH_CLEAR,
    S0_WRONG_NO_SKIP_PIXEL,
    S0_WRONG_SHIFT_LEFT,
    S0_WRONG_COUNT_DROPS,
    S0_WRONG_VIEW_FF,
    S0_FLAW_COUNT
};

struct s0_slot {
    uint8_t y;
    uint8_t x;
};

/* Sprite pixels on line 0 of 8x8 sprites. `pattern[r]` is the low-plane byte of row r, bit 7
   leftmost, shared by every slot. A slot with Y = $FF and no sprite is the same thing. */
static inline void s0_model_line0(enum s0_flaw flaw, const struct s0_slot slots[8],
                                  const uint8_t pattern[8], int odd_frame, uint8_t out[256])
{
    memset(out, 0, 256u);
    if (flaw == S0_WRONG_PRERENDER_CLEAR)
        return; /* the clear wipes every slot to $FF before the fetch */
    for (unsigned s = 0u; s < 8u; ++s) {
        int row = 5 - (int)slots[s].y;
        if (flaw == S0_WRONG_WRAP8)
            row = (int)(uint8_t)(5 - (int)slots[s].y);
        if (row < 0 || row >= 8)
            continue;
        for (unsigned k = 0u; k < 8u; ++k) {
            int x;
            if ((pattern[row] & (0x80u >> k)) == 0u)
                continue;
            x = (int)slots[s].x + (int)k;
            if (odd_frame != 0 && flaw != S0_WRONG_NO_SKIP_PIXEL) {
                if (k == 0u)
                    x = 0;
                else if (flaw == S0_WRONG_SHIFT_LEFT)
                    x = (int)slots[s].x + (int)k - 1;
            }
            if (x >= 0 && x < 256)
                out[x] = 1u;
        }
    }
}

/* Whether a sprite-zero hit happens on line 0 when the flag is stale (1) before the pre-render
   line, the sprite and an opaque background overlap at x >= 8, and rendering is (or is not) on
   at dot 65. */
static inline int s0_model_hit(enum s0_flaw flaw, int rendering_on_at_dot_65)
{
    if (flaw == S0_WRONG_NO_LATCH_CLEAR)
        return 1;
    return rendering_on_at_dot_65 == 0;
}

/* Whether the secondary-OAM byte `index` was written by the clear, with rendering on at the even
   dots flagged in `on[dot]` (dots 2-64). The clear writes bytes 0, 1, 2, ... in order, one per
   even dot with rendering on. */
static inline int s0_model_clear_reached(const uint8_t on[65], unsigned index)
{
    unsigned written = 0u;
    for (unsigned dot = 2u; dot <= 64u; dot += 2u) {
        if (on[dot] == 0u)
            continue;
        if (written == index)
            return 1;
        written++;
    }
    return 0;
}

/* Whether a stale in-range sprite in the slot whose bytes start at `first_byte` survives to the
   fetch. Correct: it survives unless the clear wrote any of its bytes. `wrong_count_drops`
   loses every slot once rendering went off at an even dot after the clear began. */
static inline int s0_model_slot_survives(enum s0_flaw flaw, const uint8_t on[65],
                                         unsigned first_byte)
{
    int went_off = 0;
    for (unsigned dot = 4u; dot <= 64u; dot += 2u)
        if (on[dot] == 0u)
            went_off = 1;
    if (flaw == S0_WRONG_COUNT_DROPS && went_off != 0)
        return 0;
    for (unsigned b = 0u; b < 4u; ++b)
        if (s0_model_clear_reached(on, first_byte + b) != 0)
            return 0;
    return 1;
}

/* $2004 on dots 65-256 of the pre-render line: the secondary-OAM byte at the counter. */
static inline uint8_t s0_model_view(enum s0_flaw flaw, uint8_t secondary_byte_at_counter)
{
    return flaw == S0_WRONG_VIEW_FF ? 0xffu : secondary_byte_at_counter;
}

#endif
