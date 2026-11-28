#ifndef GUARD_GENESIS2_FAUNA_H
#define GUARD_GENESIS2_FAUNA_H
#include <stdint.h>
#include <stddef.h>
#include "genesis2/climate.h"

/* Map-local coordinates never include the engine's seven-cell border. */
struct G2_Habitat {
    uint32_t seed, regionKey;
    uint8_t biome, secondaryBiome, blend, progression, habitatFlags;
};
enum G2_HabitatFlags {
    G2_HABITAT_FRESHWATER = 1, G2_HABITAT_SALTWATER = 2,
    G2_HABITAT_CAVE = 4, G2_HABITAT_DEEP = 8,
    G2_HABITAT_NO_LAND = 16, G2_HABITAT_NO_WATER = 32
};
enum G2_FaunaArea {
    G2_FAUNA_LAND, G2_FAUNA_WATER, G2_FAUNA_ROCKS,
    G2_FAUNA_FISHING, G2_FAUNA_HIDDEN, G2_FAUNA_AREA_COUNT
};
#define G2_FAUNA_MAX_SLOTS 12u
struct G2_FaunaSlot { uint8_t minLevel, maxLevel; uint16_t species; };

/* Deterministic, allocation-free, RNG-free table construction. The caller's
 * battle RNG subsequently selects a weighted slot, nature, IVs and level.
 * progression belongs to geography, never the player's current badge count. */
size_t G2_FaunaBuild(const struct G2_Habitat *habitat, unsigned area,
                     struct G2_FaunaSlot *slots, size_t capacity);
uint8_t G2_FaunaRate(const struct G2_Habitat *habitat, unsigned area);
int G2_FaunaSpeciesFits(uint16_t species, const struct G2_Habitat *habitat,
                        unsigned area);
int G2_GetHabitat(int32_t mapX, int32_t mapY, struct G2_Habitat *out);
/* Negative x,y request the map's representative ecological community. This
 * is suitable for distant summaries, not a union of every local community. */
int G2_GetMapHabitat(uint16_t mapId, int32_t mapX, int32_t mapY, struct G2_Habitat *out);
#endif
