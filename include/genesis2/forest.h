#ifndef GUARD_GENESIS2_FOREST_H
#define GUARD_GENESIS2_FOREST_H
#include <stdint.h>

enum G2_ForestPart {
    G2_FOREST_NONE, G2_FOREST_BIG_CROWN_LEFT, G2_FOREST_BIG_CROWN_RIGHT,
    G2_FOREST_BIG_TOP_LEFT, G2_FOREST_BIG_TOP_RIGHT,
    G2_FOREST_BIG_BOTTOM_LEFT, G2_FOREST_BIG_BOTTOM_RIGHT,
    G2_FOREST_SMALL_CROWN, G2_FOREST_SMALL_BODY,
    G2_FOREST_LONG_GRASS, G2_FOREST_LONG_GRASS_ROOT
};

/* Drawing only. Collision/elevation stay in the prepared physical grid.
 * Call after whole generated modules have selected their own appearance,
 * before the returned primary metatile ID is remapped to a biome palette. */
uint16_t G2_ForestVisualId(const uint8_t *parts, const uint16_t *native,
                         const uint16_t *tiles, uint16_t width, uint16_t height,
                         uint32_t index, uint16_t currentId);
#endif
