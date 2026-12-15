/* Owned $2007 model, based on AccuracyCoin TEST_2007_Stress and TEST_ALERead
   plus NESdev PPU rendering/scrolling. The ROM table sets the four-dot load;
   NESdev supplies fetch parity, ALE and the scrolling increments. */
#ifndef NESTURBATOR_TESTS_PPU_DATAPORT_MODEL_H
#define NESTURBATOR_TESTS_PPU_DATAPORT_MODEL_H

#include <stdint.h>

enum dataport_wrong_model {
    DATAPORT_MODEL = 0,
    DATAPORT_WRONG_DELAY_THREE,
    DATAPORT_WRONG_DELAY_FIVE,
    DATAPORT_WRONG_INC_AT_ACCESS,
    DATAPORT_WRONG_INC_AT_THIRD_DOT,
    DATAPORT_WRONG_RETURNS_NEW_BYTE,
    DATAPORT_WRONG_EXTRA_READ_AT_V,
    DATAPORT_WRONG_NO_REAL_READ,
    DATAPORT_WRONG_NO_LATCH_UPDATE,
    DATAPORT_WRONG_PALETTE_BUFFER_RETURN,
    DATAPORT_WRONG_ABANDON_ON_RENDER_OFF,
    DATAPORT_WRONG_OVERLAP_OVERRIDE,
    DATAPORT_WRONG_DELAYED_WRITE,
    DATAPORT_WRONG_STATE_NOT_SAVED,
    DATAPORT_WRONG_MODEL_COUNT
};

static const char *const DATAPORT_WRONG_NAME[DATAPORT_WRONG_MODEL_COUNT] = {
    "correct",
    "wrong_delay_three",
    "wrong_delay_five",
    "wrong_inc_at_access",
    "wrong_inc_at_third_dot",
    "wrong_returns_new_byte",
    "wrong_extra_read_at_v",
    "wrong_no_real_read",
    "wrong_no_latch_update",
    "wrong_palette_buffer_return",
    "wrong_abandon_on_render_off",
    "wrong_overlap_override",
    "wrong_delayed_write",
    "wrong_state_not_saved",
};

/* The read ends after D; four later dots reach the selected load. AccuracyCoin
   TEST_2007_Stress's table and COMMON MISTAKES text supply this timing. */
static inline unsigned dataport_model_load_offset(enum dataport_wrong_model wrong)
{
    if (wrong == DATAPORT_WRONG_DELAY_THREE)
        return 3u;
    if (wrong == DATAPORT_WRONG_DELAY_FIVE)
        return 5u;
    return 4u;
}

/* NESdev PPU scrolling: coarse X then fine/coarse Y, regardless of PPUCTRL. */
static inline uint16_t dataport_model_increment(uint16_t v)
{
    if ((v & 0x001fu) == 31u)
        v = (uint16_t)((v & (uint16_t)~0x001fu) ^ 0x0400u);
    else
        v = (uint16_t)(v + 1u);

    if ((v & 0x7000u) != 0x7000u) {
        v = (uint16_t)(v + 0x1000u);
    } else {
        v = (uint16_t)(v & (uint16_t)~0x7000u);
        uint16_t y = (uint16_t)((v & 0x03e0u) >> 5);
        if (y == 29u) {
            y = 0u;
            v ^= 0x0800u;
        } else if (y == 31u) {
            y = 0u;
        } else {
            y = (uint16_t)(y + 1u);
        }
        v = (uint16_t)((v & (uint16_t)~0x03e0u) | (uint16_t)(y << 5));
    }
    return v;
}

static inline uint16_t dataport_model_access_v(uint16_t v, enum dataport_wrong_model wrong)
{
    return wrong == DATAPORT_WRONG_INC_AT_ACCESS ? dataport_model_increment(v) : v;
}

static inline int dataport_model_incremented_by_dot_three(enum dataport_wrong_model wrong)
{
    return wrong == DATAPORT_WRONG_INC_AT_THIRD_DOT;
}

static inline uint8_t dataport_model_return(uint8_t old_buffer, uint8_t fetched,
                                            enum dataport_wrong_model wrong)
{
    return wrong == DATAPORT_WRONG_RETURNS_NEW_BYTE ? fetched : old_buffer;
}

static inline uint8_t dataport_model_palette_return(uint8_t palette, uint8_t io_bus, int greyscale,
                                                    enum dataport_wrong_model wrong,
                                                    uint8_t old_buffer)
{
    if (wrong == DATAPORT_WRONG_PALETTE_BUFFER_RETURN)
        return old_buffer;
    uint8_t value = (uint8_t)((palette & 0x3fu) | (io_bus & 0xc0u));
    if (greyscale != 0)
        value &= 0xf0u;
    return value;
}

/* Fetch kinds are selected by dot parity and NESdev's eight-dot cadence. */
enum dataport_fetch_kind {
    DATAPORT_FETCH_ADDRESS = 0,
    DATAPORT_FETCH_NAMETABLE,
    DATAPORT_FETCH_ATTRIBUTE,
    DATAPORT_FETCH_PATTERN_LOW,
    DATAPORT_FETCH_PATTERN_HIGH,
    DATAPORT_FETCH_SPRITE_SLOT
};

static inline enum dataport_fetch_kind dataport_model_fetch_kind(unsigned dot)
{
    if (dot >= 257u && dot <= 320u)
        return DATAPORT_FETCH_SPRITE_SLOT;
    if ((dot & 1u) != 0u)
        return DATAPORT_FETCH_ADDRESS;
    switch ((dot - 1u) & 7u) {
    case 1u:
        return DATAPORT_FETCH_NAMETABLE;
    case 3u:
        return DATAPORT_FETCH_ATTRIBUTE;
    case 5u:
        return DATAPORT_FETCH_PATTERN_LOW;
    default:
        return DATAPORT_FETCH_PATTERN_HIGH;
    }
}

static inline uint8_t dataport_model_load_byte(int even_read_dot, uint8_t fetch_byte,
                                               uint8_t real_memory_byte,
                                               enum dataport_wrong_model wrong)
{
    if (even_read_dot != 0 || wrong == DATAPORT_WRONG_NO_REAL_READ)
        return fetch_byte;
    return real_memory_byte;
}

static inline uint8_t dataport_model_ale_latch(uint8_t fetch_byte, uint8_t previous_latch,
                                               enum dataport_wrong_model wrong)
{
    return wrong == DATAPORT_WRONG_NO_LATCH_UPDATE ? previous_latch : fetch_byte;
}

static inline unsigned dataport_model_external_read_count(int odd_address_dot,
                                                          enum dataport_wrong_model wrong)
{
    if (odd_address_dot == 0)
        return 0u;
    if (wrong == DATAPORT_WRONG_NO_REAL_READ)
        return 0u;
    return wrong == DATAPORT_WRONG_EXTRA_READ_AT_V ? 2u : 1u;
}

static inline uint8_t dataport_model_render_off_load(uint8_t v_byte, uint8_t old_buffer,
                                                     enum dataport_wrong_model wrong)
{
    return wrong == DATAPORT_WRONG_ABANDON_ON_RENDER_OFF ? old_buffer : v_byte;
}

static inline unsigned dataport_model_overlap_increment_count(enum dataport_wrong_model wrong)
{
    return wrong == DATAPORT_WRONG_OVERLAP_OVERRIDE ? 1u : 2u;
}

static inline int dataport_model_write_visible_at_access(enum dataport_wrong_model wrong)
{
    return wrong != DATAPORT_WRONG_DELAYED_WRITE;
}

static inline int dataport_model_pending_survives_save(enum dataport_wrong_model wrong)
{
    return wrong != DATAPORT_WRONG_STATE_NOT_SAVED;
}

#endif
