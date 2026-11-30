#include "genesis2/forest.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Nine dense native trees, removed in all 512 combinations. Body collision
 * is the truth: drawing caps never add roots over a passable physical cell. */
int main(void)
{
    enum { W=6, H=7, N=W*H };
    uint8_t parts[N];
    uint16_t native[N], tiles[N], before[N];
    for (unsigned k=0;k<N;++k) {
        unsigned x=k%W,y=k/W;
        if(!y){parts[k]=(uint8_t)(x%2?G2_FOREST_BIG_CROWN_RIGHT:G2_FOREST_BIG_CROWN_LEFT);native[k]=(uint16_t)(x%2?0x31CF:0x31CE);}
        else if(y%2){parts[k]=(uint8_t)(x%2?G2_FOREST_BIG_TOP_RIGHT:G2_FOREST_BIG_TOP_LEFT);native[k]=(uint16_t)(x%2?(x==W-1?0x35D7:0x35D5):(x?0x35D4:0x35D6));}
        else{parts[k]=(uint8_t)(x%2?G2_FOREST_BIG_BOTTOM_RIGHT:G2_FOREST_BIG_BOTTOM_LEFT);native[k]=(uint16_t)(x%2?(y==H-1?(x==W-1?0x35E7:0x35E5):(x==W-1?0x35DF:0x35DD)):(y==H-1?(x?0x35E4:0x35E6):(x?0x35DC:0x35DE)));}
    }
    for(unsigned mask=0;mask<512u;++mask){
        memcpy(tiles,native,sizeof(tiles));
        for(unsigned cell=0;cell<N;++cell){
            unsigned y=cell/W,x=cell%W;
            unsigned unit=y?((y-1u)/2u)*3u+x/2u:x/2u;
            if(mask&(1u<<unit))tiles[cell]=0x3001;
        }
        memcpy(before,tiles,sizeof(before));
        for(unsigned k=0;k<N;++k){
            unsigned id=G2_ForestVisualId(parts,native,tiles,W,H,k,tiles[k]&1023u);
            assert(id<512u);
            if(tiles[k]&0xC00u){
                /* A retained solid body stays a body, never a crown/floor. */
                assert((id>=0x1D4u && id<=0x1D7u) || (id>=0x1DCu && id<=0x1DFu) || (id>=0x1E4u && id<=0x1E7u));
                if(parts[k]==G2_FOREST_BIG_BOTTOM_LEFT || parts[k]==G2_FOREST_BIG_BOTTOM_RIGHT){
                    unsigned below=k+W;
                    int hasNext=below<N && (tiles[below]&0xC00u);
                    assert((id>=0x1DCu && id<=0x1DFu)==hasNext);
                }
            }else{
                assert(id==1u || id==0x1CEu || id==0x1CFu);
                if(id==0x1CEu || id==0x1CFu){
                    assert(k+W<N && (tiles[k+W]&0xC00u));
                    assert(parts[k+W]==G2_FOREST_BIG_TOP_LEFT || parts[k+W]==G2_FOREST_BIG_TOP_RIGHT);
                }
            }
            if(!mask)assert(id==(native[k]&1023u));
        }
        assert(!memcmp(before,tiles,sizeof(tiles)));
    }
    {
        uint8_t small[]={G2_FOREST_SMALL_CROWN,G2_FOREST_SMALL_BODY,G2_FOREST_SMALL_BODY,G2_FOREST_SMALL_BODY};
        uint16_t old[]={0x300E,0x04C6,0x04C6,0x0416};
        uint16_t now[]={0x300E,0x04C6,0x3001,0x0416};
        assert(G2_ForestVisualId(small,old,now,1,4,1,0xC6)==0x16);
        assert(G2_ForestVisualId(small,old,now,1,4,2,1)==0xE);
        assert(G2_ForestVisualId(small,old,now,1,4,3,0x16)==0x16);
        now[2]=0x1170;
        assert(G2_ForestVisualId(small,old,now,1,4,2,0x170)==0x170);
    }
    assert(G2_ForestVisualId(NULL,native,tiles,W,H,0,7)==7);
    assert(G2_ForestVisualId(parts,native,tiles,0,H,0,7)==7);
    assert(G2_ForestVisualId(parts,native,tiles,W,H,N,7)==7);
    {
        uint8_t grass[12];uint16_t old[12],now[12],copy[12];
        for(unsigned k=0;k<12;++k){grass[k]=(uint8_t)(k<9?G2_FOREST_LONG_GRASS:G2_FOREST_LONG_GRASS_ROOT);old[k]=(uint16_t)(k<9?0x3015:0x3208);}
        for(unsigned mask=0;mask<512;++mask){
            memcpy(now,old,sizeof(now));
            for(unsigned k=0;k<12;++k)if(mask&(1u<<(k<9?k:k-3u)))now[k]=0x3001;
            memcpy(copy,now,sizeof(now));
            for(unsigned k=0;k<12;++k){
                unsigned id=G2_ForestVisualId(grass,old,now,3,4,k,now[k]&1023u);
                if((now[k]&1023u)==1u && k>=3 && now[k-3]==0x3015)assert(id==0x208u);
                else assert(id==(now[k]&1023u));
                assert(!(now[k]&0xC00u));
            }
            assert(!memcmp(copy,now,sizeof(now)));
        }
    }
    puts("PASS forest caps: 512 large-tree subsets, native identity, whole solid bodies, passable crowns, small-tree gaps, bounds and no physical mutation");
    return 0;
}
