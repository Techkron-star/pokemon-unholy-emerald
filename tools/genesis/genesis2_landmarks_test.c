#define GENESIS2_LANDMARK_ASSETS
#include "genesis2/landmarks.h"
#include "genesis2/assets.generated.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    unsigned count=(unsigned)(sizeof(sG2Maps)/sizeof(sG2Maps[0])),found=0;
    size_t bytes=G2_StorageBytes(sG2Maps,count);
    void *storage=malloc(bytes);struct G2_Entry *entries=calloc(count,sizeof(*entries));
    assert(storage && entries);
    for(unsigned seed=0;seed<32;++seed){
        struct G2_World world;struct G2_LandmarkPoint a={0},b={0};
        assert(G2_Begin(&world,sG2Maps,count,entries,storage,bytes,seed));
        while(!G2_Complete(&world))G2_Tick(&world,4096);
        assert(!world.failed);
        int valid=G2_SelectMirageEntrance(sG2Maps,entries,count,sG2MirageAnchors,
            sizeof(sG2MirageAnchors)/sizeof(sG2MirageAnchors[0]),seed,&a);
        assert(valid==G2_SelectMirageEntrance(sG2Maps,entries,count,sG2MirageAnchors,
            sizeof(sG2MirageAnchors)/sizeof(sG2MirageAnchors[0]),seed,&b));
        assert(!memcmp(&a,&b,sizeof(a)));
        if(!valid)continue;
        ++found;assert(a.x<=126 && a.y<=125 && a.approachX==a.x && a.approachY==a.y+1u);
        for(unsigned i=0;i<count;++i)if(sG2Maps[i].mapId==a.mapId){
            unsigned k=(unsigned)a.y*sG2Maps[i].width+a.x;
            assert(entries[i].biomes[k]==G2_BIOME_DESERT);
            assert(!(entries[i].tiles[k]&G2_COLLISION_MASK));
            assert(!entries[i].plan.owner[k]);
        }
    }
    assert(found);
    assert(!G2_SelectMirageEntrance(NULL,entries,count,sG2MirageAnchors,1,0,NULL));
    printf("PASS landmark selection: %u/32 worlds have safe desert entrances; early-route preference, repeatability, bounds and native fallback checked\n",found);
    free(entries);free(storage);return 0;
}
