#ifndef GUARD_GENESIS2_CREATOR_H
#define GUARD_GENESIS2_CREATOR_H

#include "global.h"

#define G2_CREATOR_NEMESIS   (1u << 0)
#define G2_CREATOR_MUTATIONS (1u << 1)
#define G2_CREATOR_ENCOUNTERS (1u << 2)
#define G2_CREATOR_FEATURES 7u
#define G2_CREATOR_SEED_LENGTH 16

struct SaveBlock4;
struct G2_CreatorConfig
{
    u32 seed;
    u8 features;
    bool8 nativeTerrain;
    bool8 hard;
    bool8 spanish;
    u8 textSpeed;
    bool8 animations;
};

void G2Creator_Defaults(struct G2_CreatorConfig *cfg);
/* ASCII, uppercase UI alphabet; empty text is resolved by the caller. */
u32 G2Creator_ParseSeed(const char *text);
void G2Creator_Begin(const struct G2_CreatorConfig *cfg);
void G2Creator_Cancel(void);
void G2Creator_ApplyOptions(void);
void G2Creator_FinishNewGame(void);
void G2Creator_WriteConfig(struct SaveBlock4 *block);
bool32 G2Creator_TerrainLocked(void);
bool32 G2Creator_TerrainIsNative(void);
bool32 G2Creator_IsHard(void);
/* Requested features: consumers must enforce these at their own boundaries.
 * Legacy saves return all bits set. Not a claim that a consumer is installed. */
u8 G2Creator_GetFeatureFlags(void);
u32 G2Creator_DeriveSeed(u32 master, u32 domain);

#endif
