/* Real creator/save/difficulty contracts; only the world-start boundary is fake. */
#include "global.h"
#include "genesis2/creator.h"
#include "genesis_route_first.h"
#include "unholy_save.h"
#include "difficulty.h"
#include <assert.h>
#include <stdio.h>
static struct SaveBlock1 sSave1;
static struct SaveBlock2 sSave2;
static struct SaveBlock3 sSave3;
struct SaveBlock1 *gSaveBlock1Ptr=&sSave1;
struct SaveBlock2 *gSaveBlock2Ptr=&sSave2;
struct SaveBlock3 *gSaveBlock3Ptr=&sSave3;
static u32 sSeed;
static bool32 sNative;
void G2_StartConfiguredWorld(u32 seed,bool32 native){sSeed=seed;sNative=native;}
void G2_CancelNewGame(void){sSeed=0;sNative=FALSE;}
int main(void)
{
    struct G2_CreatorConfig cfg;
    struct SaveBlock3 before;
    struct SaveBlock4 *block;
    assert(G2Creator_ParseSeed("0")==0);
    assert(G2Creator_ParseSeed("4294967295")==UINT32_MAX);
    assert(G2Creator_ParseSeed("0XFFFFFFFF")==UINT32_MAX);
    assert(G2Creator_ParseSeed("0x0")==0);
    assert(G2Creator_ParseSeed("A")==0xC40BF6CCu);
    assert(G2Creator_ParseSeed("nebula-777")==G2Creator_ParseSeed("NEBULA-777"));
    G2Creator_Defaults(&cfg);
    assert(cfg.hard && cfg.spanish && cfg.animations && cfg.features==7);
    assert(cfg.textSpeed==OPTIONS_TEXT_SPEED_FAST);
    assert(!G2Creator_TerrainLocked() && GetCurrentDifficultyLevel()==DIFFICULTY_NORMAL);
    UnholySave4_Reset();block=UnholySave4_Get();assert(block);
    cfg.seed=0xDEADBEEFu;G2Creator_Begin(&cfg);assert(sSeed==cfg.seed && !sNative);
    G2Creator_WriteConfig(block);assert(UnholySave4_Commit());
    assert(G2Creator_TerrainLocked() && !G2Creator_TerrainIsNative());
    assert(G2Creator_IsHard() && GetCurrentDifficultyLevel()==DIFFICULTY_HARD);
    before=sSave3;
    cfg.seed=0;cfg.features=G2_CREATOR_NEMESIS;cfg.nativeTerrain=TRUE;
    cfg.hard=FALSE;cfg.spanish=FALSE;cfg.animations=FALSE;cfg.textSpeed=OPTIONS_TEXT_SPEED_MID;
    G2Creator_Begin(&cfg);assert(sSeed==0 && sNative);
    assert(memcmp(&before,&sSave3,sizeof(before))==0 && G2Creator_GetFeatureFlags()==7);
    G2Creator_Cancel();G2Creator_WriteConfig(block);
    assert(memcmp(&before,&sSave3,sizeof(before))==0);
    G2Creator_Begin(&cfg);G2Creator_WriteConfig(block);assert(UnholySave4_Commit());
    G2Creator_FinishNewGame();
    assert(G2Creator_TerrainIsNative() && !G2Creator_IsHard());
    assert(GetCurrentDifficultyLevel()==DIFFICULTY_NORMAL && G2Creator_GetFeatureFlags()==G2_CREATOR_NEMESIS);
    assert(sSave2.optionsLanguageSpanish==FALSE && sSave2.optionsTextSpeed==OPTIONS_TEXT_SPEED_MID);
    assert(sSave2.optionsBattleSceneOff && sSave2.optionsGenesisTerrain==GENESIS_TERRAIN_NATIVE);
    block->payload[UNHOLY_SAVE4_GENESIS_OFFSET+16u+6u]=2;
    assert(!G2Creator_TerrainLocked());
    puts("PASS creator: literal/text seeds, pending/cancel preservation, CRC config, saved difficulty/options and wildlife flags");
    return 0;
}
