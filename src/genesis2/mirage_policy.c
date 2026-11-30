#include "genesis2/mirage_policy.h"
#include "constants/maps.h"

int G2_MirageResolveWarp(uint16_t current, const struct G2_MirageWarp *target,
    const struct G2_MirageEntrance *entrance, struct G2_MirageWarp *result)
{
    if (!target || !result) return 0;
    *result = *target;
    if (current == MAP_GENESIS_MIRAGE_APPROACH && target->mapId == MAP_ROUTE111)
    {
        if (entrance && entrance->approachX <= 127 && entrance->approachY <= 127
            && MAP_GROUP(entrance->mapId) < 127 && MAP_NUM(entrance->mapId) < 127)
        {
            result->mapId = entrance->mapId;
            result->warpId = WARP_ID_NONE;
            result->x = (int8_t)entrance->approachX;
            result->y = (int8_t)entrance->approachY;
        }
        else
        {
            /* Old capsule save, Native mode or no safe desert anchor. */
            result->mapId = MAP_ROUTE111;
            result->warpId = WARP_ID_NONE; result->x = 19; result->y = 59;
        }
        return 1;
    }
    if (!entrance || target->mapId != MAP_ROUTE111) return 0;
    if ((current == MAP_MIRAGE_TOWER_1F && target->warpId == 3)
        || (current == MAP_MIRAGE_TOWER_4F && target->warpId == WARP_ID_NONE
            && target->x == 19 && target->y == 59))
    {
        result->mapId = MAP_GENESIS_MIRAGE_APPROACH;
        result->warpId = WARP_ID_NONE; result->x = 19; result->y = 59;
        return 1;
    }
    return 0;
}
