#include "global.h"
#include "genesis2/mirage.h"
#include "event_data.h"
#include "item.h"
#include "mirage_tower.h"
#include "overworld.h"
#include "unholy_localization.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/map_event_ids.h"
#include "constants/maps.h"
#include "constants/metatile_labels.h"
#include "constants/vars.h"
#include "constants/map_groups.h"

extern const u8 GenesisMirageApproach_EventScript_Enter[];

static u16 CurrentMap(void)
{
    return (u16)((u16)gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
}

bool32 G2_MirageIsRelocated(void)
{
    struct G2_MirageEntrance entrance;
    return G2_GetMirageEntrance(&entrance);
}

const u8 *G2_MirageInteractionAt(s32 x, s32 y)
{
    struct G2_MirageEntrance entrance;
    if (VarGet(VAR_MIRAGE_TOWER_STATE) >= 2 || !G2_GetMirageEntrance(&entrance)
        || CurrentMap() != entrance.mapId || x != entrance.x || y != entrance.y)
        return NULL;
    return GenesisMirageApproach_EventScript_Enter;
}

u16 G2_MirageVisualAt(u16 mapId, s32 x, s32 y, u16 value)
{
    struct G2_MirageEntrance entrance;
    if (VarGet(VAR_MIRAGE_TOWER_STATE) < 2 && G2_GetMirageEntrance(&entrance)
        && mapId == entrance.mapId && x == entrance.x && y == entrance.y)
        return 0x003; /* Complete native General sign metatile. */
    return value;
}

void G2_MirageBeginEntry(void)
{
    struct G2_MirageEntrance entrance;
    gSpecialVar_Result = FALSE;
    if (!CheckBagHasItem(ITEM_GO_GOGGLES, 1) || VarGet(VAR_MIRAGE_TOWER_STATE) >= 2
        || !G2_GetMirageEntrance(&entrance) || CurrentMap() != entrance.mapId)
        return;
    FlagSet(FLAG_MIRAGE_TOWER_VISIBLE);
    FlagSet(FLAG_FORCE_MIRAGE_TOWER_VISIBLE);
    gSpecialVar_Result = TRUE;
}

void G2_MirageStartPulse(void)
{
    TryStartMirageTowerPulseBlendEffect();
}

void G2_MirageCheckLanguage(void)
{
    gSpecialVar_Result = UnholyIsSpanish();
}

u8 G2_MirageFallingLocalId(void)
{
    return CurrentMap() == MAP_GENESIS_MIRAGE_APPROACH
        ? LOCALID_GENESIS_MIRAGE_PLAYER_FALLING : LOCALID_ROUTE111_PLAYER_FALLING;
}

void G2_MirageRewriteWarp(s8 *group, s8 *num, s8 *warpId, s8 *x, s8 *y)
{
    struct G2_MirageEntrance entrance;
    struct G2_MirageWarp target, result;
    bool32 relocated = G2_GetMirageEntrance(&entrance);
    target.mapId = (u16)((u16)(u8)*group << 8) | (u8)*num;
    target.warpId = *warpId; target.x = *x; target.y = *y;
    if (!G2_MirageResolveWarp(CurrentMap(), &target, relocated ? &entrance : NULL, &result))
        return;
    *group = (s8)MAP_GROUP(result.mapId); *num = (s8)MAP_NUM(result.mapId);
    *warpId = result.warpId; *x = result.x; *y = result.y;
}
