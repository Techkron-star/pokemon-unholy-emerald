/* Synthetic native-entry regression: executes the actual ROM's ARM code.
 * No owned saves, no user input or production save files are used. */
#include <mgba/core/core.h>
#include <mgba/core/timing.h>
#include <mgba/gba/core.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/gbax-savx-bridge.h>
#include <mgba-util/vfs.h>
#include "genesis2/world.h"
#include "genesis2/assets.generated.h"
#include "genesis2/visuals.h"
#include "constants/metatile_behaviors.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct mCore *core;
static uint16_t sMiragePoint[5];
static int sHasMirage;
static uint16_t ExpectedAppearance(const struct G2_Map *m,const struct G2_Entry *e,unsigned k)
{
    if(sHasMirage && m->mapId==sMiragePoint[0] && k%m->width==sMiragePoint[1] && k/m->width==sMiragePoint[2])return 3;
    return e->appearance[k];
}
static uint32_t call(uint32_t fn)
{
    const uint32_t stop=0x03007E00;
    uint32_t before=mTimingCurrentTime(&((struct GBA *)core->board)->timing);
    int32_t pc=0;
    unsigned steps=0;
    assert(core->writeRegister(core,"cpsr",fn&1u?0xFF:0xDF));
    assert(core->writeRegister(core,"sp",0x03007C00));
    assert(core->writeRegister(core,"lr",stop|1));
    assert(core->writeRegister(core,"pc",fn&~1u));
    do {
        core->step(core);
        assert(core->readRegister(core,"pc",&pc));
        if (++steps>2000000) { fprintf(stderr,"function %08x timed out at %08x\n",fn,(unsigned)pc); abort(); }
    } while ((uint32_t)pc!=stop+2);
    return mTimingCurrentTime(&((struct GBA *)core->board)->timing)-before;
}
static uint32_t read32(uint32_t a) { return core->busRead32(core,a); }
static void write32(uint32_t a,uint32_t v) { core->busWrite32(core,a,v); }
static void native_grid(const struct G2_Map *m,uint32_t base)
{
    for(unsigned y=0;y<m->height;++y)for(unsigned x=0;x<m->width;++x)
        core->busWrite16(core,base+2*((y+7)*(m->width+15)+x+7),m->native[y*m->width+x]);
}
static uint32_t live_cell(const struct G2_Map *m,uint32_t base,unsigned k)
{return base+2*((k/m->width+7)*(m->width+15)+k%m->width+7);}
static void copy_header(uint32_t destination,uint32_t source)
{for(unsigned j=0;j<28;j+=4)write32(destination+j,read32(source+j));}
static void arguments(uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t e)
{
    assert(core->writeRegister(core,"r0",a));assert(core->writeRegister(core,"r1",b));
    assert(core->writeRegister(core,"r2",c));assert(core->writeRegister(core,"r3",d));
    write32(0x03007C00,e);
}
int main(int argc,char **argv)
{
    setvbuf(stdout,NULL,_IOLBF,0);
    assert(argc==27);
    uint32_t s[25];
    for(unsigned i=0;i<25;++i)s[i]=(uint32_t)strtoul(argv[i+2],NULL,16);
    /* stats,start,tick,apply,commit,load,save1ptr,save2ptr,save3ptr,
     * save1,save2,save3,mapHeader,backup,backupData,mapGroups,rng */
    core=GBACoreCreate(); assert(core && core->init(core));
    mCoreInitConfig(core,NULL); core->opts.useBios=false; core->opts.skipBios=true;
    assert(mCoreLoadFile(core,argv[1])); core->reset(core);
    /* Synthetic entry skips AgbMain. Match its cartridge prefetch/waitstate
     * configuration before measuring guest code, rather than reset defaults. */
    core->busWrite16(core,0x04000204,0x40B4);
    core->busWrite16(core,0x04000208,0);
    if (((struct GBA *)core->board)->memory.gbax) {
        uint32_t identity=0;core->checksum(core,&identity,mCHECKSUM_CRC32);
        assert(GBAXSaveAttach(&((struct GBA *)core->board)->memory,VFileMemChunk(NULL,0),VFileMemChunk(NULL,0),identity));
    }
    write32(s[6],s[9]); write32(s[7],s[10]); write32(s[8],s[11]);
    write32(s[16],getenv("G2_ARM_SEED")?(uint32_t)strtoul(getenv("G2_ARM_SEED"),NULL,0):0x12345678);
    call(s[1]);
    if(!((struct GBA *)core->board)->memory.gbax) {
        assert(read32(s[0]+32)==1);
        call(s[4]); call(s[5]);
        assert(read32(s[0]+32)==1);
        puts("PASS ARM runtime: unmarked ROM preserves native fallback without extended access");
        core->unloadROM(core); mCoreConfigDeinit(&core->config); core->deinit(core);
        return 0;
    }
    assert(read32(s[0]+32)==2);
    uint32_t maxTick=0,ticks=0;
    while(read32(s[0]+32)==2) {
        uint32_t cycles=call(s[2]);
        if(cycles>maxTick)maxTick=cycles;
        ++ticks;
        if(ticks%5000==0)fprintf(stderr,"generation %u ticks: map %u ready%u phase%u work%u\n",ticks,read32(s[0]+44),read32(s[0]+4),read32(s[0]+40),read32(s[0]+36));
        assert(ticks<250000);
    }
    assert(read32(s[0]+32)==3 && read32(s[0]+4)==sizeof(sG2Maps)/sizeof(sG2Maps[0]));
    uint32_t seed=read32(s[0]);
    arguments(0x0203F180,0,0,0,0);call(s[24]);
    int32_t mirage=0;assert(core->readRegister(core,"r0",&mirage));sHasMirage=mirage!=0;
    if(sHasMirage)for(unsigned j=0;j<5;++j)sMiragePoint[j]=core->busRead16(core,0x0203F180+j*2);

    call(s[4]);
    assert(read32(s[0]+48)==1); /* SDK committed cache, not a standard flash save. */
    uint32_t restoreCycles=call(s[5]);
    assert(read32(s[0])==seed && read32(s[0]+32)==3 && read32(s[0]+48)==2);
    assert(read32(s[0]+8)==0); /* No generation ticks on Continue. */
    arguments(0x0203F180,0,0,0,0);call(s[24]);
    assert(core->readRegister(core,"r0",&mirage) && (mirage!=0)==sHasMirage);
    if(sHasMirage)for(unsigned j=0;j<5;++j)assert(sMiragePoint[j]==core->busRead16(core,0x0203F180+j*2));
    printf("PASS persistent cache: native SDK/DMA restore %.3f ms, zero generation ticks\n",restoreCycles*1000.0/16777216.0);
    while(read32(s[0]+32)==2) call(s[2]);
    uint32_t maxApply=0, changed=0,expectedHits=0,moduleTests=0;
    unsigned solidReloads=0,doorReloads=0,blockedArrivals=0,waterArrivals=0,decorationChecks=0;
    for(unsigned i=1;i<sizeof(sG2Maps)/sizeof(sG2Maps[0]);++i) {
        const struct G2_Map *m=&sG2Maps[i];
        struct G2_World hostWorld;struct G2_Entry expectedEntry;
        size_t hostBytes=G2_StorageBytes(m,1);void *hostStorage=malloc(hostBytes);assert(hostStorage);
        assert(G2_Begin(&hostWorld,m,1,&expectedEntry,hostStorage,hostBytes,seed));
        while(!G2_Complete(&hostWorld))G2_Tick(&hostWorld,257);
        assert(expectedEntry.phase==G2_READY);
        uint32_t group=read32(s[15]+4*(m->mapId>>8));
        uint32_t header=read32(group+4*(m->mapId&255));
        copy_header(s[12],header);
        assert(core->busRead16(core,s[12]+0x12)==m->layoutId);
        core->busWrite8(core,s[9]+4,m->mapId>>8);
        core->busWrite8(core,s[9]+5,m->mapId&255);
        write32(s[13],m->width+15); write32(s[13]+4,m->height+14); write32(s[13]+8,s[14]);
        unsigned landing=0;
        while(landing<(unsigned)m->width*m->height && ((m->native[landing]&0xC00u) || expectedEntry.tiles[landing]!=m->native[landing])) ++landing;
        assert(landing<(unsigned)m->width*m->height);
        core->busWrite16(core,s[9],landing%m->width);core->busWrite16(core,s[9]+2,landing/m->width);
        arguments(s[12],0,0,0,0);call(s[22]);
        int32_t cached=0;assert(core->readRegister(core,"r0",&cached) && cached);
        for(unsigned k=0;k<(unsigned)m->width*m->height;++k)
            core->busWrite16(core,live_cell(m,s[14],k),core->busRead16(core,(uint32_t)cached+2*k));
        uint32_t nTicks=read32(s[0]+8), cycles=call(s[3]);
        ++expectedHits;
        if(cycles>maxApply)maxApply=cycles;
        assert(read32(s[0]+8)==nTicks);
        uint32_t editedLive=0;
        for(unsigned y=0;y<m->height;++y)for(unsigned x=0;x<m->width;++x) {
            uint16_t expected=expectedEntry.tiles[y*m->width+x];
            uint16_t got=core->busRead16(core,s[14]+2*((y+7)*(m->width+15)+x+7));
            assert(got==expected);
            if(got!=m->native[y*m->width+x]) {
                ++changed;
                editedLive=s[14]+2*((y+7)*(m->width+15)+x+7);
            }
        }
        /* A building exit can target its unchanged, colliding native door.
         * That is a valid authored arrival, not a generated obstruction.
         * Exercise two returns after an ineligible interior clears drawing
         * publication, plus genuine generated tree/water landing hazards. */
        unsigned n=(unsigned)m->width*m->height,cases[4]={n,n,n,n};
        for(unsigned k=0;k<n;++k){
            uint16_t old=m->native[k],now=expectedEntry.tiles[k];
            unsigned id=old&G2_ID_MASK;
            unsigned behavior=m->geography->visual->attributes[id]&255u;
            if(old==now && (now&G2_COLLISION_MASK)){
                if(cases[0]==n)cases[0]=k;
                if(cases[1]==n && (behavior==MB_ANIMATED_DOOR || behavior==MB_NON_ANIMATED_DOOR))cases[1]=k;
            }
            if(old!=now && !(old&G2_COLLISION_MASK) && (now&G2_COLLISION_MASK) && cases[2]==n)cases[2]=k;
            if(old!=now && (old>>12)!=1u && (now>>12)==1u && cases[3]==n)cases[3]=k;
        }
        for(unsigned kind=0;kind<4;++kind){
            unsigned k=cases[kind];
            if(k==n)continue;
            for(unsigned revisit=0;revisit<(kind<2?2u:1u);++revisit){
                arguments(0,0,0,0,0);call(s[22]);
                core->busWrite16(core,s[12]+0x12,0xFFFF);call(s[3]);
                copy_header(s[12],header);
                core->busWrite16(core,s[9],k%m->width);core->busWrite16(core,s[9]+2,k/m->width);
                arguments(s[12],0,0,0,0);call(s[22]);
                int32_t reload=0;assert(core->readRegister(core,"r0",&reload));
                if(kind<2){
                    if(!reload)fprintf(stderr,"native collision incorrectly rejected: map=%u cell=%u kind=%u value=%04x\n",m->mapId,k,kind,m->native[k]);
                    assert(reload==cached);
                    for(unsigned cell=0;cell<n;++cell)
                        core->busWrite16(core,live_cell(m,s[14],cell),core->busRead16(core,(uint32_t)reload+2*cell));
                    call(s[3]);++expectedHits;
                    assert(read32(s[12])!=read32(header)); /* Drawing bank reinstalled. */
                    for(unsigned cell=0;cell<n;++cell){
                        assert(core->busRead16(core,live_cell(m,s[14],cell))==expectedEntry.tiles[cell]);
                        if(cell%31u)continue;
                        arguments(cell%m->width+7,cell/m->width+7,expectedEntry.tiles[cell]&G2_ID_MASK,0,0);call(s[21]);
                        int32_t visual=0;assert(core->readRegister(core,"r0",&visual));
                        assert((uint16_t)visual==ExpectedAppearance(m,&expectedEntry,cell));
                    }
                    if(kind==0)++solidReloads;else ++doorReloads;
                }else{
                    assert(!reload);native_grid(m,s[14]);call(s[3]);
                    assert(read32(s[12])==read32(header)); /* Native entry fallback. */
                    for(unsigned cell=0;cell<n;++cell)
                        assert(core->busRead16(core,live_cell(m,s[14],cell))==m->native[cell]);
                    if(kind==2)++blockedArrivals;else ++waterArrivals;
                }
                assert(read32(s[0]+8)==nTicks);
            }
        }
        copy_header(s[12],header);
        core->busWrite16(core,s[9],landing%m->width);core->busWrite16(core,s[9]+2,landing/m->width);
        arguments(s[12],0,0,0,0);call(s[22]);
        native_grid(m,s[14]);
        for(unsigned k=0;k<n;++k)core->busWrite16(core,live_cell(m,s[14],k),core->busRead16(core,(uint32_t)cached+2*k));
        call(s[3]);++expectedHits;
        for(unsigned k=0;k<n;++k){
            unsigned id=expectedEntry.tiles[k]&G2_ID_MASK;
            if(id!=2 && id!=3 && id!=4 && id!=0xE && id!=0xF)continue;
            uint16_t expected=m->geography->visual->remap[(unsigned)expectedEntry.biomes[k]*512u+id];
            arguments(k%m->width+7,k/m->width+7,id,0,0);call(s[21]);
            int32_t visual=0;assert(core->readRegister(core,"r0",&visual));
            assert((uint16_t)visual==expected && expectedEntry.appearance[k]==expected);
            if(id==3 || id==4)assert((uint16_t)visual==id);
            ++decorationChecks;
        }
        /* Actual guest habitat and drawing cache agree with world identity. */
        arguments(m->width/2,m->height/2,0x0203F100,0,0);call(s[20]);
        int32_t habitatReady=0;assert(core->readRegister(core,"r0",&habitatReady) && habitatReady);
        assert(read32(0x0203F100)==seed);
        for(unsigned k=0;k<(unsigned)m->width*m->height;k+=31) {
            arguments(k%m->width+7,k/m->width+7,expectedEntry.tiles[k]&1023u,0,0);call(s[21]);
            int32_t visual=0;assert(core->readRegister(core,"r0",&visual));
            assert((uint16_t)visual==ExpectedAppearance(m,&expectedEntry,k));
        }
        /* A script change survives a second publication. */
        uint32_t live=editedLive?editedLive:s[14]+2*(7*(m->width+15)+7);
        core->busWrite16(core,live,0xFFFF);
        call(s[3]);++expectedHits; assert(core->busRead16(core,live)==0xFFFF);
        for(unsigned p=0;p<expectedEntry.plan.placementCount;++p){
            const struct G2_Placement *place=&expectedEntry.plan.placements[p];
            const struct G2_Module *module=&m->catalog->modules[place->module];
            if(module->kind!=G2_MODULE_TREE)continue;
            unsigned origin=place->origin,ox=origin%m->width,oy=origin/m->width;
            /* Check every crown/body shape using the real guest drawing
             * cache, then retire the whole six-cell tree with one delta. */
            native_grid(m,s[14]);call(s[3]);++expectedHits;
            for(unsigned y=0;y<module->height;++y)for(unsigned x=0;x<module->width;++x){
                unsigned k=(oy+y)*m->width+ox+x;
                arguments(ox+x+7,oy+y+7,expectedEntry.tiles[k]&G2_ID_MASK,0,0);call(s[21]);
                int32_t visual=0;assert(core->readRegister(core,"r0",&visual));
                assert((uint16_t)visual==ExpectedAppearance(m,&expectedEntry,k));
            }
            native_grid(m,s[14]);core->busWrite16(core,live_cell(m,s[14],origin),0xFFFF);
            call(s[3]);++expectedHits;
            for(unsigned y=0;y<module->height;++y)for(unsigned x=0;x<module->width;++x){
                unsigned k=(oy+y)*m->width+ox+x;
                assert(core->busRead16(core,live_cell(m,s[14],k))==(k==origin?0xFFFF:m->native[k]));
            }
            /* A saved player position inside the footprint leaves it native. */
            native_grid(m,s[14]);core->busWrite16(core,s[9],ox);core->busWrite16(core,s[9]+2,oy);
            call(s[3]);++expectedHits;
            for(unsigned y=0;y<module->height;++y)for(unsigned x=0;x<module->width;++x){
                unsigned k=(oy+y)*m->width+ox+x;
                assert(core->busRead16(core,live_cell(m,s[14],k))==m->native[k]);
            }
            core->busWrite16(core,s[9],0);core->busWrite16(core,s[9]+2,0);
            native_grid(m,s[14]);call(s[3]);++expectedHits;
            const uint32_t view=0x0203F000;
            for(unsigned y=0;y<module->height;++y)for(unsigned x=0;x<module->width;++x){
                unsigned j=y*module->width+x,k=(oy+y)*m->width+ox+x;
                core->busWrite16(core,view+j*2,j?expectedEntry.tiles[k]:0xFFFF);
            }
            arguments(ox+7,oy+7,view,module->width,module->height);call(s[17]);
            for(unsigned y=0;y<module->height;++y)for(unsigned x=0;x<module->width;++x){
                unsigned k=(oy+y)*m->width+ox+x;uint16_t value=core->busRead16(core,view+(y*module->width+x)*2);
                int32_t restore;
                arguments(ox+x+7,oy+y+7,value,0,0);call(s[18]);assert(core->readRegister(core,"r0",&restore));
                if(restore)core->busWrite16(core,live_cell(m,s[14],k),value);
                assert(core->busRead16(core,live_cell(m,s[14],k))==(k==origin?0xFFFF:m->native[k]));
            }
            /* A later on-load tile change also retires the complete module. */
            native_grid(m,s[14]);call(s[3]);++expectedHits;
            core->busWrite16(core,live_cell(m,s[14],origin),0xFFFF);call(s[19]);
            for(unsigned y=0;y<module->height;++y)for(unsigned x=0;x<module->width;++x){
                unsigned k=(oy+y)*m->width+ox+x;
                assert(core->busRead16(core,live_cell(m,s[14],k))==(k==origin?0xFFFF:m->native[k]));
            }
            /* Native mode must not reintroduce trees from its saved view. */
            uint16_t options=core->busRead16(core,s[10]+0x14);
            core->busWrite16(core,s[10]+0x14,(uint16_t)((options&0x1FFFu)|0xA000u));
            native_grid(m,s[14]);call(s[3]);++expectedHits;
            for(unsigned y=0;y<module->height;++y)for(unsigned x=0;x<module->width;++x){
                unsigned k=(oy+y)*m->width+ox+x;int32_t restore;
                arguments(ox+x+7,oy+y+7,expectedEntry.tiles[k],0,0);call(s[18]);
                assert(core->readRegister(core,"r0",&restore) && !restore);
                assert(core->busRead16(core,live_cell(m,s[14],k))==m->native[k]);
            }
            core->busWrite16(core,s[10]+0x14,options);
            ++moduleTests;
        }
        printf("map %u %ux%u apply %.3f ms\n",m->mapId,m->width,m->height,cycles*1000.0/16777216.0);
        free(hostStorage);
    }
    assert(changed && read32(s[0]+16)==expectedHits);
    assert(solidReloads && doorReloads && decorationChecks);
    if(seed==12)assert(moduleTests);
    assert(blockedArrivals);
    /* A particular world need not contain every module kind. The default
     * seed supplies the generated-water regression; seed 12 covers trees. */
    if(seed==UINT32_C(0x12345678))assert(waterArrivals);
    printf("PASS reload fixtures: %u native solid returns, %u door returns, %u generated blocked and %u water fallbacks, %u intact decorations\n",
           solidReloads,doorReloads,blockedArrivals,waterArrivals,decorationChecks);
    fprintf(stderr,"ARM profile: %u ticks, maxTick %.3fms, maxApply %.3fms\n",ticks,maxTick*1000.0/16777216.0,maxApply*1000.0/16777216.0);
    assert(maxTick < 167772); /* <10 ms: intro/UI keeps the rest of a frame */
    assert(maxApply < 100000);
    /* A foreign SAVX owner remains untouched; the world can regenerate. */
    struct GBAMemory *memory=&((struct GBA *)core->board)->memory;
    GBAXSaveWriteRegister(memory,GBAX_SAVX_MMIO+8,GBAX_SAVX_CMD_LOAD);
    core->busWrite32(core,GBAX_SAVX_STAGE,0xF00DBAADu);
    GBAXSaveWriteRegister(memory,GBAX_SAVX_MMIO+8,GBAX_SAVX_CMD_COMMIT);
    assert(GBAXSaveReadRegister(memory,GBAX_SAVX_MMIO+4)==GBAX_SAVX_COMMITTED);
    write32(s[0]+48,0);call(s[23]);
    assert(read32(s[0]+48)==4 && read32(GBAX_SAVX_STAGE)==0xF00DBAADu);
    call(s[5]);assert(read32(s[0]+32)==2 && read32(s[0]+48)==3);
    /* A damaged identity is rejected, never reinitialized or overwritten. */
    core->busWrite8(core,s[11]+4+12+1040+4,0xFF);
    call(s[5]);
    assert(read32(s[0]+32)==0);
    assert(core->busRead8(core,s[11]+4+12+1040+4)==0xFF);
    printf("PASS ARM runtime: seed %08x, %u ticks, max tick %.3f ms, max publish %.3f ms, %u changed cells, %u atomic-module fixtures.\n",seed,ticks,maxTick*1000.0/16777216.0,maxApply*1000.0/16777216.0,changed,moduleTests);
    core->unloadROM(core); mCoreConfigDeinit(&core->config); core->deinit(core);
    return 0;
}
