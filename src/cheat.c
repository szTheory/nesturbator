/* The public read-time ROM substitution table (CHEAT-01, CHEAT-02).

   The table is host configuration, not machine state: it is never serialized,
   reset and state load keep it, and a successful cartridge load or unload
   clears it. The bus applies it through nesturbator__cheat_read on CPU read
   cycles only, so the cartridge bytes and the write-cycle bus-conflict read
   stay original. */
#include "internal.h"

nesturbator_status nesturbator_set_rom_cheats(nesturbator *inst, const nesturbator_cheat *cheats,
                                              uint32_t count)
{
    if (inst == NULL || (cheats == NULL && count != 0u))
        return NESTURBATOR_ERR_ARGUMENT;
    if (count > NESTURBATOR_CHEAT_MAX)
        return NESTURBATOR_ERR_ARGUMENT;
    /* Validate the whole input before writing any state, so a refused call
       leaves the previous table unchanged. */
    for (uint32_t i = 0u; i < count; ++i) {
        if (nesturbator__check_size_in(&cheats[i], NESTURBATOR_CHEAT_SIZE_V1,
                                       (uint32_t)sizeof(nesturbator_cheat)) != NESTURBATOR_OK)
            return NESTURBATOR_ERR_STRUCT_SIZE;
        if (cheats[i].address < 0x8000u || cheats[i].has_compare > 1u)
            return NESTURBATOR_ERR_ARGUMENT;
    }
    for (uint32_t i = 0u; i < count; ++i) {
        inst->cheats[i].address = cheats[i].address;
        inst->cheats[i].value = cheats[i].value;
        inst->cheats[i].compare = cheats[i].compare;
        inst->cheats[i].has_compare = cheats[i].has_compare;
    }
    inst->cheat_count = count;
    return NESTURBATOR_OK;
}
