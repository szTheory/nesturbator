/* Scripted one-frame button presses for nesturbator-run. */
#ifndef NESTURBATOR_RUN_PRESS_H
#define NESTURBATOR_RUN_PRESS_H

#include <stdint.h>

/* One press: the frame it lands on and the player-1 button mask it holds.
   The button names are the libretro descriptors on player 1, and a press lasts
   exactly one frame: the named frame holds the button and the next releases
   it. */
typedef struct nesturbator_press {
    uint32_t frame;
    uint8_t mask;
} nesturbator_press;

/* Parses BUTTON@FRAME, where FRAME is decimal from 1 to 4294967295 and BUTTON
   is one of the eight names below in any case. Returns 1, or 0 on any other
   text. */
int nesturbator_press_parse(const char *text, nesturbator_press *press);

/* ORs the masks of every press whose frame is frame, or returns 0 when no
   press lands there. */
uint8_t nesturbator_press_mask(const nesturbator_press *presses, uint32_t count, uint32_t frame);

#endif
