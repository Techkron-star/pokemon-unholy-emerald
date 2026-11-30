/* Whole-world physical export for the independent Python movement verifier.
 * Format is deliberately pointer-free and little endian. */
#include "genesis2/world.h"
#include "genesis2/assets.generated.h"
#include <stdio.h>
#include <stdlib.h>

static int U16(FILE *out, unsigned value)
{ return fputc((int)(value&255u),out)!=EOF && fputc((int)((value>>8)&255u),out)!=EOF; }
static int U32(FILE *out, uint32_t value)
{ return U16(out,value&65535u) && U16(out,value>>16); }

int main(int argc,char **argv)
{
    unsigned count=(unsigned)(sizeof(sG2Maps)/sizeof(sG2Maps[0]));
    struct G2_World world;
    struct G2_Entry *entries=calloc(count,sizeof(*entries));
    size_t bytes=G2_StorageBytes(sG2Maps,count);
    void *storage=malloc(bytes);
    FILE *out;
    uint32_t seed;
    if(argc!=3 || !entries || !storage)return 2;
    seed=(uint32_t)strtoul(argv[1],NULL,0);
    if(!G2_Begin(&world,sG2Maps,count,entries,storage,bytes,seed))return 3;
    while(!G2_Complete(&world))G2_Tick(&world,4096u);
    if(world.failed)return 4;
    out=fopen(argv[2],"wb");if(!out)return 5;
    if(fwrite("G2PW",1,4,out)!=4 || !U32(out,seed) || !U32(out,count))return 6;
    for(unsigned i=0;i<count;++i){
        const struct G2_Map *m=&sG2Maps[i];
        unsigned n=(unsigned)m->width*m->height;
        if(entries[i].phase!=G2_READY || !U16(out,m->mapId) || !U16(out,m->width)
            || !U16(out,m->height) || !U16(out,0) || !U32(out,n))return 7;
        for(unsigned k=0;k<n;++k)if(!U16(out,entries[i].tiles[k]))return 8;
    }
    free(entries);free(storage);
    return fclose(out)!=0;
}
