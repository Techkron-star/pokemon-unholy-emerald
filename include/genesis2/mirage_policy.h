#ifndef GUARD_GENESIS2_MIRAGE_POLICY_H
#define GUARD_GENESIS2_MIRAGE_POLICY_H
#include <stdint.h>
struct G2_MirageEntrance { uint16_t mapId, x, y, approachX, approachY; };
struct G2_MirageWarp { uint16_t mapId; int8_t warpId, x, y; };
/* Pure warp policy shared with host tests. No RNG or mutable warp slots. */
int G2_MirageResolveWarp(uint16_t current, const struct G2_MirageWarp *target,
    const struct G2_MirageEntrance *entrance, struct G2_MirageWarp *result);
#endif
