/* Linked only into an isolated test ROM tail. Never part of the deliverable. */
#include "global.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "genesis2/mirage.h"
#include "genesis2/runtime.h"
#include "genesis_route_first.h"
#include "item.h"
#include "overworld.h"
#include "constants/flags.h"
#include "constants/maps.h"
#include "constants/vars.h"

u32 Mirage_ArmRulesFixture(u32 context)
{
    const u32 *addresses=(const u32 *)context;
    void **runtime=(void **)addresses[0];
    struct G2_MirageEntrance *cached=(void *)addresses[1];
    bool8 *valid=(void *)addresses[2];
    struct G2_RuntimeStats *stats=(void *)addresses[3];
    void *oldRuntime=*runtime;
    struct G2_MirageEntrance oldEntrance=*cached;
    bool8 oldValid=*valid;
    u32 oldStatus=stats->status;
    u8 oldTerrain=gSaveBlock2Ptr->optionsGenesisTerrain;
    struct WarpData oldLocation=gSaveBlock1Ptr->location;
    u16 oldState=VarGet(VAR_MIRAGE_TOWER_STATE);
    u32 result=1;
    s8 group,num,warp,x,y;
#define CHECK(test) do { if(!(test)){result=__LINE__;goto restore;} } while(0)
    /* White-box only the candidate cache. No emulation frame runs while this
     * non-dereferenced runtime sentinel is present; restore before returning. */
    *runtime=(void *)1;*valid=TRUE;stats->status=3;
    *cached=(struct G2_MirageEntrance){MAP_ROUTE104,20,7,20,8};
    gSaveBlock2Ptr->optionsGenesisTerrain=GENESIS_TERRAIN_TRAILS;
    gSaveBlock1Ptr->location.mapGroup=MAP_GROUP(MAP_ROUTE104);
    gSaveBlock1Ptr->location.mapNum=MAP_NUM(MAP_ROUTE104);
    VarSet(VAR_MIRAGE_TOWER_STATE,0);
    CHECK(G2_MirageIsRelocated());
    CHECK(G2_MirageInteractionAt(20,7)!=NULL);
    CHECK(G2_MirageInteractionAt(21,7)==NULL);
    CHECK(G2_MirageVisualAt(MAP_ROUTE104,20,7,1)==3);
    CHECK(G2_MirageVisualAt(MAP_ROUTE104,21,7,1)==1);
    CHECK(G2_MirageVisualAt(MAP_ROUTE103,20,7,1)==1);
    ClearBag();G2_MirageBeginEntry();CHECK(!gSpecialVar_Result);
    CHECK(AddBagItem(ITEM_GO_GOGGLES,1));G2_MirageBeginEntry();CHECK(gSpecialVar_Result);
    CHECK(FlagGet(FLAG_MIRAGE_TOWER_VISIBLE));
    gSaveBlock1Ptr->location.mapGroup=MAP_GROUP(MAP_MIRAGE_TOWER_1F);
    gSaveBlock1Ptr->location.mapNum=MAP_NUM(MAP_MIRAGE_TOWER_1F);
    group=MAP_GROUP(MAP_ROUTE111);num=MAP_NUM(MAP_ROUTE111);warp=3;x=-1;y=-1;
    G2_MirageRewriteWarp(&group,&num,&warp,&x,&y);
    CHECK(group==MAP_GROUP(MAP_GENESIS_MIRAGE_APPROACH) && num==MAP_NUM(MAP_GENESIS_MIRAGE_APPROACH));
    CHECK(warp==WARP_ID_NONE && x==19 && y==59);
    gSaveBlock1Ptr->location.mapGroup=MAP_GROUP(MAP_MIRAGE_TOWER_4F);
    gSaveBlock1Ptr->location.mapNum=MAP_NUM(MAP_MIRAGE_TOWER_4F);
    group=MAP_GROUP(MAP_ROUTE111);num=MAP_NUM(MAP_ROUTE111);warp=WARP_ID_NONE;x=19;y=59;
    G2_MirageRewriteWarp(&group,&num,&warp,&x,&y);
    CHECK(group==MAP_GROUP(MAP_GENESIS_MIRAGE_APPROACH) && num==MAP_NUM(MAP_GENESIS_MIRAGE_APPROACH));
    gSaveBlock1Ptr->location.mapGroup=MAP_GROUP(MAP_GENESIS_MIRAGE_APPROACH);
    gSaveBlock1Ptr->location.mapNum=MAP_NUM(MAP_GENESIS_MIRAGE_APPROACH);
    CHECK(G2_MirageFallingLocalId()==1);
    group=MAP_GROUP(MAP_ROUTE111);num=MAP_NUM(MAP_ROUTE111);warp=3;x=-1;y=-1;
    G2_MirageRewriteWarp(&group,&num,&warp,&x,&y);
    CHECK(group==MAP_GROUP(MAP_ROUTE104) && num==MAP_NUM(MAP_ROUTE104) && x==20 && y==8);
    gSaveBlock2Ptr->optionsGenesisTerrain=GENESIS_TERRAIN_NATIVE;
    group=MAP_GROUP(MAP_ROUTE111);num=MAP_NUM(MAP_ROUTE111);warp=3;x=-1;y=-1;
    G2_MirageRewriteWarp(&group,&num,&warp,&x,&y);
    CHECK(group==MAP_GROUP(MAP_ROUTE111) && num==MAP_NUM(MAP_ROUTE111) && x==19 && y==59);
    CHECK(!G2_MirageIsRelocated());
    gSaveBlock2Ptr->optionsGenesisTerrain=GENESIS_TERRAIN_TRAILS;
    VarSet(VAR_MIRAGE_TOWER_STATE,2);
    CHECK(G2_MirageVisualAt(MAP_ROUTE104,20,7,1)==1);
    CHECK(G2_MirageInteractionAt(20,7)==NULL);
restore:
    *runtime=oldRuntime;*cached=oldEntrance;*valid=oldValid;stats->status=oldStatus;
    gSaveBlock2Ptr->optionsGenesisTerrain=oldTerrain;
    gSaveBlock1Ptr->location=oldLocation;VarSet(VAR_MIRAGE_TOWER_STATE,oldState);
    return result;
#undef CHECK
}

u32 Mirage_ArmVisit(u32 state)
{
    VarSet(VAR_MIRAGE_TOWER_STATE,state);
    FlagSet(FLAG_HIDE_ROUTE_111_PLAYER_DESCENT);
    FlagSet(FLAG_HIDE_MIRAGE_TOWER_ROOT_FOSSIL);
    FlagSet(FLAG_HIDE_MIRAGE_TOWER_CLAW_FOSSIL);
    FlagSet(FLAG_CHOSE_ROOT_FOSSIL);FlagClear(FLAG_CHOSE_CLAW_FOSSIL);
    SetWarpDestination(MAP_GROUP(MAP_GENESIS_MIRAGE_APPROACH),MAP_NUM(MAP_GENESIS_MIRAGE_APPROACH),WARP_ID_NONE,19,59);
    DoWarp();return 1;
}

u32 Mirage_ArmState(void)
{
    return VarGet(VAR_MIRAGE_TOWER_STATE);
}

u32 Mirage_ArmOtherFossilAvailable(void)
{
    return !FlagGet(FLAG_HIDE_DESERT_UNDERPASS_FOSSIL);
}

u32 Mirage_ArmAtNativeExit(void)
{
    return gSaveBlock1Ptr->location.mapGroup==MAP_GROUP(MAP_ROUTE111)
        && gSaveBlock1Ptr->location.mapNum==MAP_NUM(MAP_ROUTE111)
        && gSaveBlock1Ptr->pos.x==19 && gSaveBlock1Ptr->pos.y==59;
}

u32 Mirage_ArmCoords(void)
{
    return (u16)gSaveBlock1Ptr->pos.x | ((u32)(u16)gSaveBlock1Ptr->pos.y<<16);
}
