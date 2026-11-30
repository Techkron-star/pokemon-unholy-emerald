#include "genesis2/trainers.h"
#include "constants/species.h"
#define G2_TRAINER_LEVELS
#include "genesis2/trainers.generated.h"

static uint32_t Mix(uint32_t value)
{
    value ^= value >> 16; value *= UINT32_C(0x7FEB352D);
    value ^= value >> 15; value *= UINT32_C(0x846CA68B);
    return value ^ (value >> 16);
}

uint16_t G2Trainers_Select(const struct G2_Habitat *habitat, uint32_t identity,
                          unsigned member, unsigned level, unsigned area,
                          const uint16_t *used, unsigned usedCount)
{
    static const uint8_t geographicalMinima[] = {2,5,10,15,20,25,30,36,42};
    struct G2_Habitat local;
    struct G2_FaunaSlot slots[G2_FAUNA_MAX_SLOTS];
    unsigned count, start, pass, i, j;
    if (!habitat || !level || level > 100u || member >= 6u || usedCount > 6u
        || (usedCount && !used) || habitat->progression > 8u) return 0;
    local = *habitat;
    /* A low-level authored trainer in a late map must not acquire its
     * region's advanced community. Never scale toward the player's party. */
    while (local.progression && geographicalMinima[local.progression] > level) --local.progression;
    count = (unsigned)G2_FaunaBuild(&local, area, slots, G2_FAUNA_MAX_SLOTS);
    if (!count) return 0;
    start = Mix(local.seed ^ local.regionKey ^ identity ^ ((member+1u)*UINT32_C(0x9E3779B1))) % count;
    for (pass = 0; pass < 2u; ++pass)
        for (i = 0; i < count; ++i)
        {
            uint16_t species = slots[(start+i)%count].species;
            if (SpeciesLevelFloor(species) > level) continue;
            if (!pass)
            {
                for (j = 0; j < usedCount && used[j] != species; ++j) {}
                if (j < usedCount) continue;
            }
            return species;
        }
    return 0;
}
