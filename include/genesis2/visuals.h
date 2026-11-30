#ifndef GUARD_GENESIS2_VISUALS_H
#define GUARD_GENESIS2_VISUALS_H
#include <stdint.h>
#include "genesis2/climate.h"

#define G2_VISUAL_STYLE_COUNT 7u
#define G2_VISUAL_TRANSITION_MASKS 16u
#define G2_VISUAL_METATILE_CAPACITY 2048u
#define G2_VISUAL_GRAPHICS_CAPACITY 1024u
#define G2_VISUAL_NO_METATILE UINT16_C(0xFFFF)

struct G2_VisualStyle {
    uint16_t floor, tall, tree[4], pond;
};
/* Combined native General + original secondary + appended variants. Nothing
 * changes the original metatile/graphics indices or their attributes.
 * Physical map cells retain native IDs below 1024. IDs 1024..2047 are drawing
 * aliases, resolved directly against metatiles by the appearance renderer.
 * Primary split is exactly 512 metatiles and 512 graphics tiles. Palettes are
 * contiguous 16x16 native BGR555 words; only banks 0..12 are map palettes.
 * Tile data is uncompressed 4bpp, 8x8 GBA tile order, padded to exactly 1024
 * graphics tiles so native secondary loaders can always read 512 tiles. */
struct G2_VisualBank {
    const uint16_t *metatiles, *attributes, *palettes;
    const uint8_t *tiles;
    const struct G2_VisualStyle *styles;
    /* [fromBiome][toBiome][N=1,E=2,S=4,W=8], flattened7x7x16.
     * For an unavailable blend, returns the from-biome ground. */
    const uint16_t *transitions;
    uint32_t hash;
    uint16_t metatileCount, tileCount, paletteMask;
    uint8_t styleMask;
    /* [biome][original General metatile], flattened 7x512. Appearance only;
     * original movement, collision, elevation and events remain unchanged. */
    const uint16_t *remap;
    /* Fortree's secondary long-grass fringe, one appearance ID per biome.
     * Other secondary banks use G2_VISUAL_NO_METATILE for this alias. */
    const uint16_t *longGrassRoots;
};
#endif
