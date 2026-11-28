#include "genesis2/atlas.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static unsigned Difference(uint8_t a,uint8_t b)
{ return a>b?(unsigned)a-b:(unsigned)b-a; }
static void Valid(const struct G2_ClimateSample *sample)
{
    unsigned sum=0;
    assert(sample->dominant<G2_BIOME_COUNT);
    for(unsigned i=0;i<G2_BIOME_COUNT;++i)sum+=sample->weights[i];
    assert(sum==255u);
}
int main(void)
{
    const struct G2_AtlasSeam oldaleSeam={0,1,0,20,G2_ATLAS_UP,7};
    const struct G2_AtlasSeam routeSeam={0,-1,0,20,G2_ATLAS_DOWN,7};
    const struct G2_Atlas oldale={100,-120,20,20,&oldaleSeam,1};
    const struct G2_Atlas route={100,-140,80,22,&routeSeam,1};
    struct G2_ClimateSample a,b,c,d,mixed;
    int32_t ax,ay,bx,by;
    for(int32_t x=0;x<20;++x){
        assert(G2_AtlasPointQ8(&oldale,x,0,&ax,&ay));
        assert(G2_AtlasPointQ8(&route,x,21,&bx,&by));
        assert(ax==bx && ay-by==256);
        assert(G2_AtlasPointQ8(&oldale,x,7,&ax,&ay));
        assert(ax==(100+x)*256 && ay==(-120+7)*256);
    }
    for(unsigned seed=0;seed<128u;++seed){
        for(int32_t x=-64;x<64;++x){
            G2_ClimateSampleAt(seed,x,-65,&a);
            G2_ClimateSampleAtQ8(seed,x*256,-65*256,&b);
            assert(memcmp(&a,&b,sizeof(a))==0);
            G2_ClimateSampleAtQ8(seed,x*256+127,-65*256+53,&c);Valid(&c);
        }
        assert(G2_AtlasClimateAt(seed,&oldale,10,0,&a));
        assert(G2_AtlasClimateAt(seed,&route,10,21,&b));
        for(unsigned i=0;i<G2_BIOME_COUNT;++i)assert(Difference(a.weights[i],b.weights[i])<=16u);
    }
    G2_ClimateSampleAt(12,0,0,&a);G2_ClimateSampleAt(12,8,0,&b);
    G2_ClimateSampleAt(12,0,8,&c);G2_ClimateSampleAt(12,8,8,&d);
    G2_ClimateInterpolate4(&a,&b,&c,&d,128,128,&mixed);Valid(&mixed);
    G2_ClimateInterpolate4(&a,&b,&c,&d,0,0,&mixed);
    assert(memcmp(&a,&mixed,sizeof(a))==0);
    {
        struct G2_Atlas malformed=oldale;
        struct G2_AtlasSeam invalid=oldaleSeam;
        malformed.worldX=INT32_MAX;
        ax=7;ay=9;assert(!G2_AtlasPointQ8(&malformed,1,1,&ax,&ay));assert(ax==7 && ay==9);
        malformed=oldale;invalid.width=0;malformed.seams=&invalid;
        assert(!G2_AtlasPointQ8(&malformed,0,0,&ax,&ay));
        malformed=oldale;malformed.seams=NULL;
        assert(!G2_AtlasPointQ8(&malformed,0,0,&ax,&ay));
    }
    G2_ClimateSampleAtQ8(0,INT32_MIN,INT32_MAX,&a);Valid(&a);
    puts("Genesis atlas: exact Q8 seams, 128 seed fractional interpolation, negative coordinates and bounds");
    return 0;
}
