#include "genesis2/cache.h"
#include "genesis2/assets.generated.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define COUNT (sizeof(sG2Maps)/sizeof(sG2Maps[0]))
int main(void)
{
    size_t bytes=G2_StorageBytes(sG2Maps,COUNT),prefix;
    struct G2_World a,b;
    struct G2_Entry ea[COUNT],eb[COUNT];
    void *sa=malloc(bytes),*sb=malloc(bytes),*packet;
    assert(sa && sb && G2_Begin(&a,sG2Maps,COUNT,ea,sa,bytes,0));
    prefix=G2_CachePrefixBytes(&a);packet=malloc(prefix+bytes);assert(packet);
    assert(!G2_CacheWriteMetadata(&a,packet,prefix+bytes));
    for (unsigned seed=0;seed<8;++seed)
    {
        assert(G2_Begin(&a,sG2Maps,COUNT,ea,sa,bytes,seed));
        while(!G2_Complete(&a))G2_Tick(&a,257);
        assert(!a.failed && G2_CacheWriteMetadata(&a,packet,prefix+bytes));
        memcpy((unsigned char *)packet+prefix,sa,bytes);
        assert(G2_Begin(&b,sG2Maps,COUNT,eb,sb,bytes,seed));
        assert(G2_CacheCheck(&b,packet,prefix+bytes));
        assert(!G2_CacheCheck(&b,packet,prefix+bytes-1));
        assert(!G2_CacheCheck(&b,(unsigned char *)packet+1,prefix+bytes-1));
        struct G2_CacheHeader original=*(struct G2_CacheHeader *)packet;
        for(unsigned field=0;field<8;++field)
        {
            uint32_t *words=packet;words[field]^=1u;
            assert(!G2_CacheCheck(&b,packet,prefix+bytes));
            *(struct G2_CacheHeader *)packet=original;
        }
        struct G2_CacheEntry *q=(void *)((struct G2_CacheHeader *)packet+1),saved=*q;
        q->changed=UINT32_MAX;assert(!G2_CacheCheck(&b,packet,prefix+bytes));*q=saved;
        q->placementCount=UINT16_MAX;assert(!G2_CacheCheck(&b,packet,prefix+bytes));*q=saved;
        q->fingerprint^=1u;assert(!G2_CacheCheck(&b,packet,prefix+bytes));*q=saved;
        q->grammar=3;assert(!G2_CacheCheck(&b,packet,prefix+bytes));*q=saved;
        assert(!G2_Complete(&b) && eb[0].phase==G2_QUEUED);
        memcpy(sb,(unsigned char *)packet+prefix,bytes);G2_CachePublish(&b,packet);
        assert(G2_Complete(&b) && !b.failed);
        for(unsigned i=0;i<COUNT;++i)
        {
            size_t n=(size_t)sG2Maps[i].width*sG2Maps[i].height;
            assert(eb[i].phase==G2_READY && eb[i].crc==ea[i].crc && eb[i].fingerprint==ea[i].fingerprint);
            assert(!memcmp(ea[i].tiles,eb[i].tiles,n*2));
            assert(!memcmp(ea[i].appearance,eb[i].appearance,n*2));
            assert(eb[i].plan.placementCount==ea[i].plan.placementCount);
        }
        assert(G2_Begin(&b,sG2Maps,COUNT,eb,sb,bytes,seed^0x80000000u));
        assert(!G2_CacheCheck(&b,packet,prefix+bytes));
    }
    free(packet);free(sa);free(sb);
    puts("PASS cache: eight worlds, pointer-free metadata, exact restoration, bounds, seed/catalog/format rejection and atomic readiness");
    return 0;
}
