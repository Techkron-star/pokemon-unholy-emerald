#include "genesis2/atlas.h"
#include <limits.h>
#include <stddef.h>

int G2_AtlasPointQ8(const struct G2_Atlas *a,int32_t x,int32_t y,
                    int32_t *worldXQ8,int32_t *worldYQ8)
{
    int64_t wx,wy;
    uint32_t i;
    if(!a || !worldXQ8 || !worldYQ8 || !a->width || !a->height
        || (a->seamCount && !a->seams))return 0;
    wx=((int64_t)a->worldX+x)*256;wy=((int64_t)a->worldY+y)*256;
    for(i=0;i<a->seamCount;++i){
        const struct G2_AtlasSeam *s=&a->seams[i];
        int64_t normal,tangent,along,distance,blend;
        if(!s->width || s->spanEnd<=s->spanStart || s->direction>G2_ATLAS_DOWN)return 0;
        if(s->direction==G2_ATLAS_LEFT || s->direction==G2_ATLAS_RIGHT){
            normal=s->direction==G2_ATLAS_LEFT?x:(int64_t)a->width-1-x;along=y;
        }else{
            normal=s->direction==G2_ATLAS_UP?y:(int64_t)a->height-1-y;along=x;
        }
        tangent=along<s->spanStart?s->spanStart-along
                :along>=s->spanEnd?along-s->spanEnd+1:0;
        distance=(normal>0?normal:0)+tangent;
        blend=distance<s->width?((int64_t)s->width-distance)*256/s->width:0;
        wx+=s->dx*blend;wy+=s->dy*blend;
    }
    if(wx<INT32_MIN || wx>INT32_MAX || wy<INT32_MIN || wy>INT32_MAX)return 0;
    *worldXQ8=(int32_t)wx;*worldYQ8=(int32_t)wy;
    return 1;
}

static uint32_t Interpolate(uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint32_t fx,uint32_t fy)
{
    uint32_t top=(uint32_t)a*(256u-fx)+(uint32_t)b*fx;
    uint32_t bottom=(uint32_t)c*(256u-fx)+(uint32_t)d*fx;
    return top*(256u-fy)+bottom*fy;
}

void G2_ClimateInterpolate4(const struct G2_ClimateSample *a,
                           const struct G2_ClimateSample *b,
                           const struct G2_ClimateSample *c,
                           const struct G2_ClimateSample *d,
                           uint8_t fx,uint8_t fy,struct G2_ClimateSample *out)
{
    static const size_t offsets[5]={offsetof(struct G2_ClimateSample,temperature),
        offsetof(struct G2_ClimateSample,moisture),offsetof(struct G2_ClimateSample,elevation),
        offsetof(struct G2_ClimateSample,continentalness),offsetof(struct G2_ClimateSample,geothermal)};
    struct G2_ClimateSample value;
    uint32_t remainder[G2_BIOME_COUNT],assigned=0,i;
    if(!a || !b || !c || !d || !out)return;
    for(i=0;i<5u;++i){
        size_t offset=offsets[i];
        uint32_t mixed=Interpolate(((const unsigned char *)a)[offset],((const unsigned char *)b)[offset],
                                  ((const unsigned char *)c)[offset],((const unsigned char *)d)[offset],fx,fy);
        ((unsigned char *)&value)[offset]=(uint8_t)(mixed>>16);
    }
    for(i=0;i<G2_BIOME_COUNT;++i){
        uint32_t mixed=Interpolate(a->weights[i],b->weights[i],c->weights[i],d->weights[i],fx,fy);
        value.weights[i]=(uint8_t)(mixed>>16);remainder[i]=mixed&65535u;assigned+=value.weights[i];
    }
    /* Valid inputs sum to255; interpolation preserves that sum before
     * quantization. Repair only rounding loss, with deterministic ties. */
    for(i=assigned;i<255u;++i){
        uint32_t best=0,j;
        for(j=1;j<G2_BIOME_COUNT;++j)if(remainder[j]>remainder[best])best=j;
        ++value.weights[best];remainder[best]=0;
    }
    value.dominant=0;
    for(i=1;i<G2_BIOME_COUNT;++i)
        if(value.weights[i]>value.weights[value.dominant])value.dominant=(uint8_t)i;
    *out=value;
}

void G2_ClimateSampleAtQ8(uint32_t seed,int32_t wx,int32_t wy,struct G2_ClimateSample *out)
{
    struct G2_ClimateSample a,b,c,d;
    int32_t x=wx/256-(wx%256<0),y=wy/256-(wy%256<0);
    uint8_t fx=(uint8_t)((uint32_t)wx&255u),fy=(uint8_t)((uint32_t)wy&255u);
    if(!out)return;
    G2_ClimateSampleAt(seed,x,y,&a);
    if(!fx && !fy){*out=a;return;}
    b=a;c=a;d=a;
    if(fx)G2_ClimateSampleAt(seed,x+1,y,&b);
    if(fy)G2_ClimateSampleAt(seed,x,y+1,&c);
    if(fx && fy)G2_ClimateSampleAt(seed,x+1,y+1,&d);
    else d=fx?b:c;
    G2_ClimateInterpolate4(&a,&b,&c,&d,fx,fy,out);
}

int G2_AtlasClimateAt(uint32_t seed,const struct G2_Atlas *atlas,
                      int32_t x,int32_t y,struct G2_ClimateSample *out)
{
    int32_t wx,wy;
    if(!out || !G2_AtlasPointQ8(atlas,x,y,&wx,&wy))return 0;
    G2_ClimateSampleAtQ8(seed,wx,wy,out);
    return 1;
}
