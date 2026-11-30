#include "genesis2/landmarks.h"

static int Plain(uint16_t value)
{
    uint16_t id=value&G2_ID_MASK;
    return !(value&G2_COLLISION_MASK) && (value>>12)!=1u
        && (id==G2_GRASS || id==G2_TALL || id==G2_SAND || id==2u);
}

int G2_SelectMirageEntrance(const struct G2_Map *maps,const struct G2_Entry *entries,
                          uint32_t mapCount,const uint16_t (*anchors)[4],uint32_t anchorCount,
                          uint32_t seed,struct G2_LandmarkPoint *out)
{
    uint32_t best=UINT32_MAX,i,bestStage=UINT32_MAX;
    int found=0;
    if (!maps || !entries || !anchors || !out) return 0;
    for (i=0;i<anchorCount;++i)
    {
        uint32_t index=anchors[i][0],k=anchors[i][1],approach=anchors[i][2],x,y,score;
        const struct G2_Map *m;
        const struct G2_Entry *e;
        int valid=1;
        if (index>=mapCount) continue;
        m=&maps[index];e=&entries[index];
        if (!m->geography || e->phase!=G2_READY || !e->biomes
            || k>=(uint32_t)m->width*m->height || approach>=(uint32_t)m->width*m->height
            || e->biomes[k]!=G2_BIOME_DESERT) continue;
        x=k%m->width;y=k/m->width;
        if (x<1u || y<1u || x+1u>=m->width || y+1u>=m->height
            || x>126u || y>125u || approach!=k+m->width) continue;
        score=G2_Hash(seed^UINT32_C(0x4D495241),(int32_t)m->mapId,(int32_t)k);
        if (found && (anchors[i][3]>bestStage || (anchors[i][3]==bestStage && score>=best))) continue;
        for (unsigned cell=0;cell<2;++cell)
            {
                uint32_t j=cell?approach:k;
                if (!Plain(e->tiles[j]) || e->biomes[j]!=G2_BIOME_DESERT
                    || !G2_SameDomain(m,k,j) || m->geography->media[j]!=G2_MEDIUM_LAND
                    || (e->plan.owner && e->plan.owner[j])) valid=0;
            }
        if (!valid) continue;
        *out=(struct G2_LandmarkPoint){m->mapId,(uint16_t)x,(uint16_t)y,
            (uint16_t)(approach%m->width),(uint16_t)(approach/m->width)};
        best=score;bestStage=anchors[i][3];found=1;
    }
    return found;
}
