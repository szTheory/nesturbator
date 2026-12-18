#include "press.h"

#include <stddef.h>
#include <string.h>

#include "nesturbator.h"

/* The eight libretro descriptors on player 1 and the bit each one sets, the
   same bits the adapter's id loop reads (libretro/libretro.c:385-392) and the
   values of enum nesturbator_button (include/nesturbator.h:341-350). */
typedef struct button_name {
    const char *name;
    uint8_t mask;
} button_name;

static const button_name button_names[8] = {
    {"Up", NESTURBATOR_BUTTON_UP},         {"Down", NESTURBATOR_BUTTON_DOWN},
    {"Left", NESTURBATOR_BUTTON_LEFT},     {"Right", NESTURBATOR_BUTTON_RIGHT},
    {"Select", NESTURBATOR_BUTTON_SELECT}, {"Start", NESTURBATOR_BUTTON_START},
    {"B", NESTURBATOR_BUTTON_B},           {"A", NESTURBATOR_BUTTON_A},
};

/* Compares a name of name_len characters with text in ASCII without case. */
static int same_name(const char *text, size_t name_len, const char *name)
{
    if (strlen(name) != name_len) {
        return 0;
    }
    for (size_t k = 0; k < name_len; k++) {
        char a = text[k];
        char b = name[k];
        if (a >= 'A' && a <= 'Z') {
            a = (char)(a - 'A' + 'a');
        }
        if (b >= 'A' && b <= 'Z') {
            b = (char)(b - 'A' + 'a');
        }
        if (a != b) {
            return 0;
        }
    }
    return 1;
}

/* Parses len characters of text as a decimal frame from 1 to 4294967295,
   with no sign and no trailing text. Returns 0 on any other text. */
static int parse_frame(const char *text, size_t len, uint32_t *out)
{
    uint64_t v = 0;
    if (text == NULL || len == 0u) {
        return 0;
    }
    for (size_t k = 0; k < len; k++) {
        char c = text[k];
        if (c < '0' || c > '9') {
            return 0;
        }
        v = v * 10u + (uint64_t)(c - '0');
        if (v > 0xffffffffu) {
            return 0;
        }
    }
    if (v == 0u) {
        return 0;
    }
    *out = (uint32_t)v;
    return 1;
}

int nesturbator_press_parse(const char *text, nesturbator_press *press)
{
    const char *at;
    size_t name_len;
    uint32_t frame;
    if (text == NULL || press == NULL) {
        return 0;
    }
    at = strchr(text, '@');
    if (at == NULL) {
        return 0;
    }
    name_len = (size_t)(at - text);
    if (!parse_frame(at + 1, strlen(at + 1), &frame)) {
        return 0;
    }
    for (size_t k = 0; k < 8u; k++) {
        if (same_name(text, name_len, button_names[k].name)) {
            press->frame = frame;
            press->mask = button_names[k].mask;
            return 1;
        }
    }
    return 0;
}

uint8_t nesturbator_press_mask(const nesturbator_press *presses, uint32_t count, uint32_t frame)
{
    uint8_t mask = 0u;
    if (presses == NULL) {
        return 0u;
    }
    for (uint32_t k = 0; k < count; k++) {
        if (presses[k].frame == frame) {
            mask |= presses[k].mask;
        }
    }
    return mask;
}
