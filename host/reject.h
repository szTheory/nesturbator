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

/* The stable lowercase key for one loader check: "ok", "header", "four-screen",
 * "mapper-range", "profile-prg-size" and so on, or "unknown" for a value this
 * build does not know. The runner prints it as its cause field and the sweep
 * reads it, so the strings are fixed. */
const char *nesturbator_host_cause_token(uint32_t check);

/* Writes the refusal sentence for one diagnostic result. info is what
 * nesturbator_check_cartridge_image reported; board and preference are the
 * ones the loader used (the strict loader ignores both). The sentence is a pure
 * function of info->check, so it cannot disagree with the loader's decision.
 * out is always NUL-terminated (cap must be at least 1) and holds one sentence
 * with no host prefix and no newline, under 200 characters. */
void nesturbator_host_reject_reason_info(const nesturbator_cartridge_check_info *info,
                                         enum nesturbator_board board,
                                         enum nesturbator_region_preference preference,
                                         enum nesturbator_host_front front, char *out, size_t cap);

/* The regional convenience for a host that has only the image: reports the
 * regional loader's check and formats it. The runner does not use it, because
 * it must report the mode it actually loaded with; the libretro adapter does.
 * data may be NULL only when size is 0. board and preference are the ones given
 * to the loader. */
void nesturbator_host_reject_reason(const uint8_t *data, size_t size, enum nesturbator_board board,
                                    enum nesturbator_region_preference preference,
                                    enum nesturbator_host_front front, char *out, size_t cap);

#endif /* NESTURBATOR_HOST_REJECT_H */
