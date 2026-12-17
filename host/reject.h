/* The reason a cartridge was refused, shared by the runner and the libretro
 * adapter so both say the same thing. Not part of the core and not installed. */
#ifndef NESTURBATOR_HOST_REJECT_H
#define NESTURBATOR_HOST_REJECT_H

#include <stddef.h>
#include <stdint.h>

#include "nesturbator.h"

/* Which host is asking. Only the hints about choosing the FC-GMK board differ:
 * the runner names --board fc-gmk, the adapter the Cartridge board option. */
enum nesturbator_host_front { NESTURBATOR_HOST_RUNNER = 0, NESTURBATOR_HOST_LIBRETRO = 1 };

/* Writes why an image that the loader answered with NESTURBATOR_ERR_CARTRIDGE
 * was refused. data may be NULL only when size is 0. board and preference are
 * the ones given to the loader. out is always NUL-terminated (cap must be at
 * least 1) and holds one sentence with no host prefix and no newline, under 200
 * characters. */
void nesturbator_host_reject_reason(const uint8_t *data, size_t size, enum nesturbator_board board,
                                    enum nesturbator_region_preference preference,
                                    enum nesturbator_host_front front, char *out, size_t cap);

#endif /* NESTURBATOR_HOST_REJECT_H */
