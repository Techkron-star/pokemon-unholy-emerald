#ifndef GUARD_GENESIS2_RUNTIME_H
#define GUARD_GENESIS2_RUNTIME_H
#include "global.h"
void G2_StartNewGame(void);
void G2_StartConfiguredWorld(u32 seed, bool32 nativeTerrain);
void G2_CancelNewGame(void);
bool32 G2_RuntimeSucceeded(void);
u32 G2_RuntimeMapCount(void);
bool32 G2_StorePreparedCache(void);
void G2_CommitNewGame(void);
void G2_LoadWorld(void);
void G2_RuntimeTick(void);
bool32 G2_RuntimeComplete(void);
bool32 G2_ApplyCurrentMap(void);
const u16 *G2_MapSourceForLoad(const struct MapHeader *header);
const u16 *G2_ConnectionMapSource(const struct MapHeader *header);
bool32 G2_IsGeneratedCell(s32 x, s32 y);
bool32 G2_HasWorldRecord(void);
void G2_PrepareSavedView(s32 x, s32 y, const u16 *view, u32 width, u32 height);
bool32 G2_ShouldRestoreSavedCell(s32 x, s32 y, u16 value);
void G2_ReconcileCurrentModules(void);
u16 G2_VisualMetatileAt(s32 x, s32 y, u16 metatileId);
const u16 *G2_VisualTilesAt(s32 x, s32 y, u16 metatileId);
struct G2_RuntimeStats {
    u32 seed, mapsReady, ticks, maxTickVBlanks, cacheHits, cacheMisses;
    u32 publishedCells, maxPublishVBlanks, status;
    u32 workUnits, phase, current;
    u32 cacheStatus; /* 1 stored, 2 restored, 3 miss, 4 foreign owner, 5 I/O */
};
extern struct G2_RuntimeStats gGenesis2Stats;
#endif
