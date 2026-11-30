#ifndef GUARD_GENESIS2_MIRAGE_H
#define GUARD_GENESIS2_MIRAGE_H
#include "global.h"
#include "genesis2/mirage_policy.h"
/* Runtime supplies one validated, seed-stable entrance, or FALSE in Native. */
bool32 G2_GetMirageEntrance(struct G2_MirageEntrance *out);
const u8 *G2_MirageInteractionAt(s32 x, s32 y);
u16 G2_MirageVisualAt(u16 mapId, s32 x, s32 y, u16 value);
void G2_MirageRewriteWarp(s8 *group, s8 *num, s8 *warpId, s8 *x, s8 *y);
bool32 G2_MirageIsRelocated(void);
u8 G2_MirageFallingLocalId(void);
void G2_MirageBeginEntry(void);
void G2_MirageCheckLanguage(void);
void G2_MirageStartPulse(void);
#endif
