/* The region a host asks the loader for, and why, shared by the runner and the
 * libretro adapter so both hosts choose identically. Not part of the core and
 * not installed. */
#ifndef NESTURBATOR_HOST_REGION_H
#define NESTURBATOR_HOST_REGION_H

#include <stddef.h>
#include <stdint.h>

#include "nesturbator.h"

/* Why the preference was chosen. The chooser applies one order: an explicit
 * preference; otherwise, under AUTO, a single-region NES 2.0 declaration, then
 * the FC-GMK board (which keeps NTSC and does not consult the name), then the
 * content base name, then the default (NTSC). */
enum nesturbator_host_region_source {
    NESTURBATOR_HOST_REGION_OPTION = 0,
    NESTURBATOR_HOST_REGION_HEADER = 1,
    NESTURBATOR_HOST_REGION_NAME = 2,
    NESTURBATOR_HOST_REGION_DEFAULT = 3
};

struct nesturbator_host_region_choice {
    enum nesturbator_region_preference preference;
    enum nesturbator_host_region_source source;
};

/* Chooses the preference to pass to the loader and records why. preference is
 * the host's explicit choice; only AUTO consults the image and the name. image
 * may be NULL only when size is 0. name may be NULL, which means no name. */
struct nesturbator_host_region_choice
nesturbator_host_region_choose(enum nesturbator_region_preference preference,
                               enum nesturbator_board board, const uint8_t *image, size_t size,
                               const char *name);

/* Whether the content base name marks the game as PAL: the last path component,
 * extension removed, PAL when any complete parenthesised group's comma-separated
 * tokens are all approved PAL names. Case-insensitive, ASCII only,
 * allocation-free. */
int nesturbator_host_region_name_is_pal(const char *content_path);

/* The one sentence both hosts print when a name-picked PAL could not load and
 * the game runs at NTSC instead. No prefix, no newline, under 200 characters. */
const char *nesturbator_host_region_fallback_notice(void);

#endif /* NESTURBATOR_HOST_REGION_H */
