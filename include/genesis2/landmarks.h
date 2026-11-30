#ifndef GUARD_GENESIS2_LANDMARKS_H
#define GUARD_GENESIS2_LANDMARKS_H
#include "genesis2/world.h"
struct G2_LandmarkPoint {
    uint16_t mapId,x,y,approachX,approachY;
};
/* Bounded baked candidates only. No RNG, allocation, map-entry search or
 * mutation of prepared terrain; returns zero if this world has no safe site. */
int G2_SelectMirageEntrance(const struct G2_Map *maps,const struct G2_Entry *entries,
                          uint32_t mapCount,const uint16_t (*anchors)[4],uint32_t anchorCount,
                          uint32_t seed,struct G2_LandmarkPoint *out);
#endif
