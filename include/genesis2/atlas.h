#ifndef GUARD_GENESIS2_ATLAS_H
#define GUARD_GENESIS2_ATLAS_H
#include <stdint.h>
#include "genesis2/climate.h"

enum G2_AtlasSide { G2_ATLAS_LEFT, G2_ATLAS_RIGHT, G2_ATLAS_UP, G2_ATLAS_DOWN };
struct G2_AtlasSeam {
    int16_t dx,dy;
    uint16_t spanStart,spanEnd;
    uint8_t direction,width;
};
struct G2_Atlas {
    int32_t worldX,worldY;
    uint16_t width,height;
    const struct G2_AtlasSeam *seams;
    uint8_t seamCount;
};

/* Only the climate coordinate changes. Gameplay, map tiles and object
 * coordinates never use this correction. Returns 0 for malformed metadata
 * or Q8 coordinate overflow, without publishing a partial point. */
int G2_AtlasPointQ8(const struct G2_Atlas *atlas,int32_t x,int32_t y,
                    int32_t *worldXQ8,int32_t *worldYQ8);
void G2_ClimateInterpolate4(const struct G2_ClimateSample *a,
                           const struct G2_ClimateSample *b,
                           const struct G2_ClimateSample *c,
                           const struct G2_ClimateSample *d,
                           uint8_t fx,uint8_t fy,struct G2_ClimateSample *out);
void G2_ClimateSampleAtQ8(uint32_t seed,int32_t worldXQ8,int32_t worldYQ8,
                         struct G2_ClimateSample *out);
int G2_AtlasClimateAt(uint32_t seed,const struct G2_Atlas *atlas,
                      int32_t x,int32_t y,struct G2_ClimateSample *out);
#endif
