#include "genesis2/mirage_policy.h"
#include "constants/maps.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const struct G2_MirageEntrance entrance={MAP_ROUTE104,20,7,20,8};
    struct G2_MirageWarp target={MAP_ROUTE111,3,-1,-1},result;
    assert(G2_MirageResolveWarp(MAP_MIRAGE_TOWER_1F,&target,&entrance,&result));
    assert(result.mapId==MAP_GENESIS_MIRAGE_APPROACH && result.x==19 && result.y==59 && result.warpId==WARP_ID_NONE);
    assert(!G2_MirageResolveWarp(MAP_MIRAGE_TOWER_1F,&target,NULL,&result));
    assert(result.mapId==MAP_ROUTE111 && result.warpId==3);
    target=(struct G2_MirageWarp){MAP_ROUTE111,WARP_ID_NONE,19,59};
    assert(G2_MirageResolveWarp(MAP_MIRAGE_TOWER_4F,&target,&entrance,&result));
    assert(result.mapId==MAP_GENESIS_MIRAGE_APPROACH && result.x==19 && result.y==59);
    assert(!G2_MirageResolveWarp(MAP_ROUTE104,&target,&entrance,&result));
    assert(!G2_MirageResolveWarp(MAP_MIRAGE_TOWER_4F,&target,NULL,&result));
    target=(struct G2_MirageWarp){MAP_ROUTE111,3,-1,-1};
    assert(G2_MirageResolveWarp(MAP_GENESIS_MIRAGE_APPROACH,&target,&entrance,&result));
    assert(result.mapId==MAP_ROUTE104 && result.warpId==WARP_ID_NONE && result.x==20 && result.y==8);
    assert(G2_MirageResolveWarp(MAP_GENESIS_MIRAGE_APPROACH,&target,NULL,&result));
    assert(result.mapId==MAP_ROUTE111 && result.x==19 && result.y==59);
    struct G2_MirageEntrance corrupt=entrance;corrupt.approachY=128;
    assert(G2_MirageResolveWarp(MAP_GENESIS_MIRAGE_APPROACH,&target,&corrupt,&result));
    assert(result.mapId==MAP_ROUTE111 && result.x==19 && result.y==59);
    target=(struct G2_MirageWarp){MAP_MIRAGE_TOWER_1F,0,-1,-1};
    assert(!G2_MirageResolveWarp(MAP_GENESIS_MIRAGE_APPROACH,&target,&entrance,&result));
    assert(result.mapId==MAP_MIRAGE_TOWER_1F && result.warpId==0);
    assert(!G2_MirageResolveWarp(MAP_ROUTE104,NULL,&entrance,&result));
    assert(!G2_MirageResolveWarp(MAP_ROUTE104,&target,&entrance,NULL));
    puts("PASS Mirage policy: relocated entrance/exit/collapse, Native fallback, unrelated warps and signed coordinate bounds");
    return 0;
}
