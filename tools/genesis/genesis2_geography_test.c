#include "genesis2/world.h"
#include "genesis2/visuals.h"
#include "genesis2/forest.h"
#include "genesis2/assets.generated.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Independent reconstruction from the published tile grid and immutable
 * geography labels. Planner flags, parent trees and cached BFS are not used
 * as evidence that the result is reachable. */
static unsigned sSeed, sMap, sCell;
static uint16_t sNativeAttributes[512];
#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr,"geography seed=%u map=%u cell=%u line=%u: %s\n", \
            sSeed,sMap,sCell,(unsigned)__LINE__,#expr); abort(); } } while (0)

struct Counts { unsigned opened, blocked, modules, domains, ports, puddles, islands, lakes; };

static void VerifyNativeDecorations(void)
{
    /* Native General 003 is a sign, 004 is flowers, 00E/00F are tree
     * crowns and 002 is a soil edge. Their silhouettes must survive every
     * biome, including protected event islands that keep native physics. */
    static const uint16_t ids[]={2,3,4,0xE,0xF,0x16,0x17};
    for(unsigned i=0;i<sizeof(sG2Maps)/sizeof(sG2Maps[0]);++i){
        const struct G2_Map *m=&sG2Maps[i];
        const struct G2_VisualBank *bank=m->geography->visual;
        struct G2_Map sample=*m;
        struct G2_Geography geography=*m->geography;
        geography.forest=NULL;sample.geography=&geography;
        struct G2_Entry e={0};
        uint16_t tile;
        uint8_t biome;
        sMap=m->mapId;sCell=0;
        e.tiles=&tile;e.biomes=&biome;
        for(biome=0;biome<G2_BIOME_COUNT;++biome)
            for(unsigned j=0;j<sizeof(ids)/sizeof(ids[0]);++j){
                tile=(uint16_t)(0x3C00u|ids[j]);
                CHECK(G2_VisualCell(&sample,&e,0)==bank->remap[(unsigned)biome*512u+ids[j]]);
                CHECK(tile==(uint16_t)(0x3C00u|ids[j]));
                if(ids[j]==3 || ids[j]==4)CHECK(G2_VisualCell(&sample,&e,0)==ids[j]);
            }
    }
}

static int Neighbor(const struct G2_Map *m,unsigned k,unsigned direction)
{
    unsigned x=k%m->width,y=k/m->width;
    if(direction==0 && x)return (int)k-1;
    if(direction==1 && x+1u<m->width)return (int)k+1;
    if(direction==2 && y)return (int)k-(int)m->width;
    if(direction==3 && y+1u<m->height)return (int)k+(int)m->width;
    return -1;
}

static int Passable(uint16_t value)
{ return (value&G2_COLLISION_MASK)==0; }

static int Water(uint16_t value)
{
    unsigned id=value&G2_ID_MASK;
    unsigned behavior=id<512u?sNativeAttributes[id]&255u:0;
    return behavior==0x10u || behavior==0x15u;
}

static int Navigable(const struct G2_Map *m,const uint16_t *tiles,unsigned k)
{
    if(!Passable(tiles[k]))return 0;
    /* Derive water from native metatile behaviors, independently of the
     * planner's elevation shortcut. This checks the actual authored modules
     * used by the game, where collision-free water still needs Surf. */
    if(m->geography->media[k]==G2_MEDIUM_SEA)return Water(tiles[k]);
    if(m->geography->media[k]==G2_MEDIUM_DEEP)return 1;
    return !Water(tiles[k]);
}

static int Editable(const struct G2_Map *m,unsigned k)
{ return (m->editable[k/8u]&(1u<<(k%8u)))!=0; }

/* Reviewed native left/right roles, including passable tips and mixed pairs.
 * Check the baked envelope independently of Python's union-find groups. */
static unsigned ForestRole(uint16_t value)
{
    switch(value&G2_ID_MASK){
    case 0x1C6u: case 0x1CEu:return 2;
    case 0x1C7u: case 0x1CFu:return 3;
    case 0x1D4u: case 0x1D6u:return 4;
    case 0x1D5u: case 0x1D7u:return 5;
    case 0x1DCu: case 0x1DEu:return 6;
    case 0x1DDu: case 0x1DFu:return 7;
    case 0x1E4u: case 0x1E6u:return 8;
    case 0x1E5u: case 0x1E7u:return 9;
    default:return 0;
    }
}

static void VerifyTreeBiome(void)
{
    unsigned checked=0;
    for(unsigned i=0;i<sizeof(sG2Maps)/sizeof(sG2Maps[0]);++i){
        const struct G2_Map *source=&sG2Maps[i];
        if(!source->catalog)continue;
        for(unsigned j=0;j<source->catalog->count;++j){
            const struct G2_Module *tree=&source->catalog->modules[j];
            if(tree->kind!=G2_MODULE_TREE)continue;
            struct G2_Map m=*source;
            struct G2_Entry e={0};
            struct G2_Placement placement={0,(uint16_t)j};
            uint16_t cells[6],owners[6]={1,1,1,1,1,1};
            uint8_t biomes[6];
            m.width=2;m.height=3;
            CHECK(tree->width==2 && tree->height==3);
            memcpy(cells,tree->cells,sizeof(cells));
            e.tiles=cells;e.biomes=biomes;e.plan.owner=owners;e.plan.placements=&placement;
            for(unsigned biome=0;biome<G2_BIOME_COUNT;++biome){
                memset(biomes,(int)((biome+1u)%G2_BIOME_COUNT),sizeof(biomes));
                biomes[0]=(uint8_t)biome;
                for(unsigned k=0;k<6;++k)
                    CHECK(G2_VisualCell(&m,&e,k)==m.geography->visual->remap[biome*512u+(cells[k]&G2_ID_MASK)]);
            }
            ++checked;
        }
    }
    CHECK(checked>1u);
}

static unsigned GeometryHash(const struct G2_Map *m,const struct G2_Entry *e)
{
    unsigned hash=2166136261u,n=(unsigned)m->width*m->height;
    for(unsigned k=0;k<n;++k)hash=(hash^(unsigned)(e->tiles[k]&0xFC00u))*16777619u;
    return hash;
}

static struct Counts Verify(const struct G2_Map *m,const struct G2_Entry *e)
{
    const struct G2_Geography *g=m->geography;
    unsigned n=(unsigned)m->width*m->height,domainCount=0;
    unsigned *domain=calloc(n,sizeof(*domain)),*queue=malloc(n*sizeof(*queue));
    unsigned *ownerCounts=calloc(n,sizeof(*ownerCounts));
    unsigned char *visited=calloc(n,1),*ports=calloc(n,1);
    struct Counts result={0};
    CHECK(domain && queue && ownerCounts && visited && ports && g);
    CHECK(e->phase==G2_READY);
    CHECK((uintptr_t)e->tiles%2u==0);
    CHECK((uintptr_t)e->edits%2u==0);
    if(e->plan.region)CHECK((uintptr_t)e->plan.region%2u==0);
    for(unsigned k=0;k<n;++k){
        uint16_t old=m->native[k],now=e->tiles[k];
        unsigned owner=e->plan.owner?e->plan.owner[k]:0;
        sCell=k;
        unsigned role=ForestRole(old);
        if(g->forest){
            unsigned part=g->forest[k];
            if(part==G2_FOREST_BIG_TOP_LEFT){
                CHECK(k+m->width+1u<n && k%m->width+1u<m->width);
                CHECK(Editable(m,k)==Editable(m,k+1u));
                CHECK(Editable(m,k)==Editable(m,k+m->width));
                CHECK(Editable(m,k)==Editable(m,k+m->width+1u));
            }
            if(part==G2_FOREST_BIG_CROWN_LEFT || part==G2_FOREST_BIG_CROWN_RIGHT || part==G2_FOREST_SMALL_CROWN){
                CHECK(k+m->width<n);
                CHECK(Editable(m,k)==Editable(m,k+m->width));
            }
        }else if(role){
            if(k%m->width+1u<m->width && !(role&1u)
                && ForestRole(m->native[k+1u])==role+1u)
                CHECK(Editable(m,k)==Editable(m,k+1u));
            if(k+m->width<n){
                unsigned below=ForestRole(m->native[k+m->width]);
                if(below && (below&1u)==(role&1u))
                    CHECK(Editable(m,k)==Editable(m,k+m->width));
            }
        }
        if(!Editable(m,k))CHECK(old==now);
        if((g->flags&G2_GEO_CITY)!=0){
            CHECK(!g->regions[k]);
            CHECK((old&0xFC00u)==(now&0xFC00u));
        }
        if(Passable(old) && Passable(now) && !owner)CHECK((old&0xF000u)==(now&0xF000u));
        if(!Passable(old) && Passable(now)){
            CHECK(Editable(m,k) && g->regions[k]);
            CHECK(g->media[k]==G2_MEDIUM_LAND || g->media[k]==G2_MEDIUM_DEEP);
            if(!owner && (now>>12)!=g->elevations[k])
                fprintf(stderr,"opened native=%04x generated=%04x expected elevation=%u\n",
                        old,now,g->elevations[k]);
            if(!owner)CHECK((now>>12)==g->elevations[k]);
            ++result.opened;
        }
        if(Passable(old) && !Passable(now)){
            CHECK(Editable(m,k) && g->regions[k]);
            CHECK(g->media[k]==G2_MEDIUM_LAND || g->media[k]==G2_MEDIUM_DEEP);
            ++result.blocked;
        }
        if(g->media[k]==G2_MEDIUM_SEA && !owner)CHECK(old==now);
        if(g->media[k]==G2_MEDIUM_DEEP && Passable(now))
            CHECK(old==now || now==0x3281u || now==0x32A9u);
        /* Opening former forest must not connect a different authored
         * movement contract across an otherwise impassable separator. */
        for(unsigned d=0;d<4;++d){
            int j=Neighbor(m,k,d);
            if(j<0 || !g->regions[k] || !g->regions[j]
                || !Passable(now) || !Passable(e->tiles[j]))continue;
            if(g->regions[k]!=g->regions[j])
                CHECK(Passable(old) && Passable(m->native[j]));
            if(g->media[k]!=g->media[j])
                CHECK(Passable(old) && Passable(m->native[j]));
        }
    }

    /* Partition the editable envelope by its declared domain, without using
     * runtime component numbers or flags. Protected event islands may split
     * one authored component into several independent interior domains. */
    for(unsigned start=0;start<n;++start){
        unsigned head=0,tail=0;
        if(!g->regions[start] || domain[start])continue;
        domain[start]=++domainCount;queue[tail++]=start;
        while(head<tail){
            unsigned k=queue[head++];
            for(unsigned d=0;d<4;++d){
                int j=Neighbor(m,k,d);
                if(j<0 || domain[j] || g->regions[j]!=g->regions[k])continue;
                CHECK(tail<n);domain[j]=domainCount;queue[tail++]=(unsigned)j;
            }
        }
    }
    for(unsigned k=0;k<n;++k){
        if(!domain[k])continue;
        for(unsigned d=0;d<4;++d){
            int j=Neighbor(m,k,d);
            if((j<0 && Passable(m->native[k]))
                || (j>=0 && !g->regions[j] && Passable(m->native[j])
                    && (g->media[j]==G2_MEDIUM_NONE || g->media[k]==g->media[j])))ports[k]=1;
        }
        result.ports+=ports[k]!=0;
    }
    if(!e->plan.fallback){
        for(unsigned id=1;id<=domainCount;++id){
            unsigned root=n,head=0,tail=0;
            for(unsigned k=0;k<n;++k)if(domain[k]==id && Navigable(m,e->tiles,k)){root=k;break;}
            CHECK(root<n);queue[tail++]=root;visited[root]=1;
            while(head<tail){
                unsigned k=queue[head++];
                for(unsigned d=0;d<4;++d){
                    int j=Neighbor(m,k,d);
                    if(j<0 || domain[j]!=id || visited[j] || !Navigable(m,e->tiles,(unsigned)j))continue;
                    CHECK(tail<n);visited[j]=1;queue[tail++]=(unsigned)j;
                }
            }
        }
        for(unsigned k=0;k<n;++k){
            sCell=k;
            if(domain[k] && Navigable(m,e->tiles,k))CHECK(visited[k]);
            if(ports[k])CHECK(Navigable(m,e->tiles,k) && visited[k]);
        }
    }else{
        for(unsigned k=0;k<n;++k)CHECK(e->tiles[k]==m->native[k]);
    }
    for(unsigned k=0;k<n;++k){
        unsigned owner=e->plan.owner?e->plan.owner[k]:0;
        sCell=k;
        if(owner){CHECK(owner<=e->plan.placementCount);++ownerCounts[owner-1u];}
        if(Passable(m->native[k]) && !Passable(e->tiles[k]))
            CHECK(owner || (g->media[k]==G2_MEDIUM_DEEP && e->tiles[k]==0x0613u));
    }
    for(unsigned i=0;i<e->plan.placementCount;++i){
        const struct G2_Placement *p=&e->plan.placements[i];
        const struct G2_Module *module;
        CHECK(m->catalog && p->module<m->catalog->count);
        module=&m->catalog->modules[p->module];
        CHECK(ownerCounts[i]==(unsigned)module->width*module->height);
        CHECK(p->origin%m->width+module->width<=m->width);
        CHECK(p->origin/m->width+module->height<=m->height);
        unsigned ox=p->origin%m->width,oy=p->origin/m->width;
        for(unsigned y=oy?oy-1u:0;y<=oy+module->height && y<m->height;++y)
            for(unsigned x=ox?ox-1u:0;x<=ox+module->width && x<m->width;++x){
                unsigned k=y*m->width+x;
                if(x>=ox && x<ox+module->width && y>=oy && y<oy+module->height)continue;
                CHECK(!e->plan.owner[k] && !ForestRole(e->tiles[k]));
            }
        for(unsigned y=0;y<module->height;++y)for(unsigned x=0;x<module->width;++x){
            unsigned k=(p->origin/m->width+y)*m->width+p->origin%m->width+x;
            sCell=k;
            CHECK(Editable(m,k) && g->regions[k]);
            CHECK(g->regions[k]==g->regions[p->origin]);
            CHECK(g->media[k]==(module->kind==G2_MODULE_ISLAND?G2_MEDIUM_SEA:G2_MEDIUM_LAND));
            CHECK(e->plan.owner[k]==i+1u);
            if(module->kind==G2_MODULE_TREE){
                CHECK(Passable(e->tiles[k])==(y==0));
                CHECK((e->tiles[k]>>12)==g->elevations[k]);
            }
            if(module->kind==G2_MODULE_PUDDLE){
                CHECK(Passable(e->tiles[k]) && !Water(e->tiles[k]));
                CHECK((e->tiles[k]>>12)==g->elevations[k]);
            }
            if(module->kind==G2_MODULE_POND && !Water(e->tiles[k]))
                CHECK((e->tiles[k]>>12)==g->elevations[k]);
        }
        ++result.modules;
        result.puddles+=module->kind==G2_MODULE_PUDDLE;
        result.islands+=module->kind==G2_MODULE_ISLAND;
        result.lakes+=module->kind==G2_MODULE_POND;
    }
    result.domains=domainCount;
    free(domain);free(queue);free(ownerCounts);free(visited);free(ports);
    return result;
}

int main(int argc,char **argv)
{
    VerifyNativeDecorations();
    VerifyTreeBiome();
    FILE *attributes=fopen("data/tilesets/primary/general/metatile_attributes.bin","rb");
    if(!attributes)attributes=fopen("../../data/tilesets/primary/general/metatile_attributes.bin","rb");
    CHECK(attributes && fread(sNativeAttributes,sizeof(*sNativeAttributes),512u,attributes)==512u);
    CHECK(fclose(attributes)==0);
    unsigned seeds=argc>1?(unsigned)strtoul(argv[1],NULL,10):30u;
    unsigned count=(unsigned)(sizeof(sG2Maps)/sizeof(sG2Maps[0]));
    size_t bytes=G2_StorageBytes(sG2Maps,count);
    struct G2_Entry *entries=calloc(count,sizeof(*entries));
    void *storage=malloc(bytes);
    unsigned *firstHash=calloc(count,sizeof(*firstHash));
    unsigned char *different=calloc(count,1);
    struct Counts total={0};
    unsigned fallback=0,changedRoutes=0;
    CHECK(seeds>0 && seeds<=1000 && count>30 && bytes && entries && storage && firstHash && different);
    for(sSeed=0;sSeed<seeds;++sSeed){
        struct G2_World world;
        unsigned ticks=0;
        CHECK(G2_Begin(&world,sG2Maps,count,entries,storage,bytes,sSeed));
        while(!G2_Complete(&world)){
            CHECK(G2_Tick(&world,4096u)<=4096u);
            CHECK(++ticks<100000u);
        }
        for(unsigned i=0;i<count;++i){
            const struct G2_Map *m=&sG2Maps[i];
            struct Counts observed;
            unsigned hash;
            sMap=m->mapId;sCell=0;
            observed=Verify(m,&entries[i]);
            total.opened+=observed.opened;total.blocked+=observed.blocked;
            total.modules+=observed.modules;total.domains+=observed.domains;total.ports+=observed.ports;
            total.puddles+=observed.puddles;total.islands+=observed.islands;total.lakes+=observed.lakes;
            fallback+=entries[i].plan.fallback!=0;
            hash=GeometryHash(m,&entries[i]);
            if(!sSeed)firstHash[i]=hash;
            else if(hash!=firstHash[i])different[i]=1;
        }
        CHECK(!world.failed);
    }
    for(unsigned i=0;i<count;++i)
        if(sG2Maps[i].mapId>=16u && sG2Maps[i].mapId<=49u && different[i])++changedRoutes;
    if(seeds>1u){CHECK(total.opened>1000u);CHECK(total.modules>20u);CHECK(changedRoutes>=5u);}
    CHECK(!fallback);
    if(seeds>=100u){CHECK(total.puddles>100u);CHECK(total.islands>20u);CHECK(total.lakes>20u);}
    printf("Genesis geography: %u seeds x %u maps; %u opened forest/deep cells, %u complete modules, %u checked domains, %u ports; %u routes with different collision geometry\n",
           seeds,count,total.opened,total.modules,total.domains,total.ports,changedRoutes);
    printf("Water composition: %u walkable puddles, %u islands, %u lakes; native ports and protected cells retained\n",
           total.puddles,total.islands,total.lakes);
    free(entries);free(storage);free(firstHash);free(different);
    return 0;
}
