#ifndef GUARD_GENESIS2_CLIMATE_H
#define GUARD_GENESIS2_CLIMATE_H
#include <stdint.h>

/* Shared by geography, terrain rendering and fauna. A map boundary has no
 * climatic meaning: callers supply atlas coordinates, never a map ID. */
enum G2_Biome {
    G2_BIOME_PLAINS, G2_BIOME_FOREST, G2_BIOME_JUNGLE,
    G2_BIOME_DESERT, G2_BIOME_TUNDRA, G2_BIOME_WETLAND,
    G2_BIOME_ASHLAND, G2_BIOME_COUNT
};
struct G2_ClimateSample {
    uint8_t temperature, moisture, elevation, continentalness, geothermal;
    uint8_t dominant;
    /* Largest-remainder quantization, always sums to exactly 255. */
    uint8_t weights[G2_BIOME_COUNT];
};

void G2_ClimateSampleAt(uint32_t seed, int32_t worldX, int32_t worldY,
                        struct G2_ClimateSample *out);
/* Strongest alternative and its share of the leading pair (0..127).
 * This is a blend, not a new random decision at every map entry. */
uint8_t G2_ClimateSecondary(const struct G2_ClimateSample *sample);
uint8_t G2_ClimateBlend(const struct G2_ClimateSample *sample);

#endif
