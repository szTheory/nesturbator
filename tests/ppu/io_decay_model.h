/* Owned model of the PPU I/O bus decay, written only from the rule and sharing no code with src.
   The rule: a value put on the bus by a register write or read is held for 160000 dots counted
   from that access, then reads as zero (the 30 ms end of the measured 3-30 ms range, 160000 dots
   of 186.2 ns [HWP.04]). A read of a write-only register and a status read are accesses and
   restart the count. A save holds the byte with the decay applied and the dots since the access,
   capped at 160000. A soft reset that lowers the PPU clock by one dot (the deferred second $2006
   write seam) leaves the age as it was: the clamp moves the count with the clock.
   `iod_flaw` names the wrong variants, each breaking one rule: `wrong_decay_early` and
   `wrong_decay_late` move the decay by one dot, `wrong_save_undecayed` saves the byte without the
   decay, `wrong_save_uncapped` saves the dots without the cap, `wrong_reset_drops_dot` loses the
   dot the reset clamp removes, `wrong_no_refresh` does not restart the count on a read. */
#ifndef NESTURBATOR_TESTS_PPU_IO_DECAY_MODEL_H
#define NESTURBATOR_TESTS_PPU_IO_DECAY_MODEL_H

#include <stdint.h>

#define IOD_LIMIT 160000u

enum iod_flaw {
    IOD_CORRECT = 0,
    IOD_WRONG_DECAY_EARLY,
    IOD_WRONG_DECAY_LATE,
    IOD_WRONG_SAVE_UNDECAYED,
    IOD_WRONG_SAVE_UNCAPPED,
    IOD_WRONG_RESET_DROPS_DOT,
    IOD_WRONG_NO_REFRESH,
    IOD_FLAW_COUNT
};

static const char *const IOD_FLAW_NAME[IOD_FLAW_COUNT] = {"correct",
                                                          "wrong_decay_early",
                                                          "wrong_decay_late",
                                                          "wrong_save_undecayed",
                                                          "wrong_save_uncapped",
                                                          "wrong_reset_drops_dot",
                                                          "wrong_no_refresh"};

/* The byte read `dots` dots after it was put on the bus. */
static inline uint8_t iod_read(uint8_t byte, uint64_t dots, enum iod_flaw flaw)
{
    uint64_t limit = IOD_LIMIT;
    if (flaw == IOD_WRONG_DECAY_EARLY)
        limit -= 1u;
    if (flaw == IOD_WRONG_DECAY_LATE)
        limit += 1u;
    return dots < limit ? byte : 0u;
}

/* Whether a read restarts the count. */
static inline int iod_read_refreshes(enum iod_flaw flaw)
{
    return flaw != IOD_WRONG_NO_REFRESH;
}

/* The dots since the last access that a later read sees, given a read of the bus `first` dots
   after the write and the second read `second` dots after the first. */
static inline uint64_t iod_age_at_second_read(uint64_t first, uint64_t second, enum iod_flaw flaw)
{
    return iod_read_refreshes(flaw) ? second : first + second;
}

/* The pair a save holds `dots` dots after the access. */
static inline uint8_t iod_saved_byte(uint8_t byte, uint64_t dots, enum iod_flaw flaw)
{
    return flaw == IOD_WRONG_SAVE_UNDECAYED ? byte : iod_read(byte, dots, IOD_CORRECT);
}

static inline uint64_t iod_saved_age(uint64_t dots, enum iod_flaw flaw)
{
    if (flaw == IOD_WRONG_SAVE_UNCAPPED)
        return dots;
    return dots < IOD_LIMIT ? dots : IOD_LIMIT;
}

/* The age after a reset that lowers the PPU clock by `lowered` dots. */
static inline uint64_t iod_age_after_reset(uint64_t age, uint64_t lowered, enum iod_flaw flaw)
{
    return flaw == IOD_WRONG_RESET_DROPS_DOT ? age - lowered : age;
}

#endif
