#ifndef GUARD_GENESIS2_GEOGRAPHY_H
#define GUARD_GENESIS2_GEOGRAPHY_H
#include <stdint.h>
#include "genesis2/climate.h"
#include "genesis2/atlas.h"
enum G2_Medium { G2_MEDIUM_NONE, G2_MEDIUM_LAND, G2_MEDIUM_SEA, G2_MEDIUM_DEEP, G2_MEDIUM_CAVE };
enum G2_GeographyFlags { G2_GEO_CITY=1, G2_GEO_CAVE=2, G2_GEO_DEEP=4, G2_GEO_OCEAN=8 };
struct G2_VisualBank;
/* Regions represent authored movement components, not authored paths. A
 * regenerated region may contain formerly solid natural terrain. Different
 * components never merge, so an HM/story barrier cannot be bypassed. */
struct G2_Geography {
    const uint16_t *regions;
    const uint8_t *media;
    const uint8_t *elevations;
    uint8_t progression, flags;
    const struct G2_VisualBank *visual;
    const struct G2_Atlas *atlas;
    /* Reviewed local forest pieces. NULL keeps the legacy native silhouette. */
    const uint8_t *forest;
};
struct G2_Map;
struct G2_Entry;
int G2_GeographicCell(const struct G2_Map *map, uint32_t index);
int G2_SameDomain(const struct G2_Map *map, uint32_t a, uint32_t b);
uint16_t G2_GroundCell(const struct G2_Map *map, const struct G2_Entry *entry, uint32_t seed, uint32_t index, int encounter);
int G2_GroundValue(const struct G2_Map *map, uint32_t index, uint16_t value);
uint8_t G2_CellBiome(const struct G2_Map *map, const struct G2_Entry *entry, uint32_t seed, uint32_t index);
#endif
