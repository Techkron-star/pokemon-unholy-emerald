#include "genesis2/cache.h"
#include <string.h>

size_t G2_CachePrefixBytes(const struct G2_World *w)
{
    if (!w || !w->maps || !w->entries || !w->mapCount || w->mapCount>1024u) return 0;
    return sizeof(struct G2_CacheHeader)+(size_t)w->mapCount*sizeof(struct G2_CacheEntry);
}
int G2_CacheWriteMetadata(const struct G2_World *w,void *dest,size_t bytes)
{
    struct G2_CacheHeader *h=dest;
    struct G2_CacheEntry *out;
    size_t prefix=G2_CachePrefixBytes(w),body;
    uint32_t i;
    if (!prefix || !dest || (uintptr_t)dest%4u || !G2_Complete(w) || w->failed) return 0;
    body=G2_StorageBytes(w->maps,w->mapCount);
    if (!body || body>UINT32_MAX || prefix>bytes || body>bytes-prefix) return 0;
    h->magic=0;
    out=(struct G2_CacheEntry *)(h+1);
    for (i=0;i<w->mapCount;++i)
    {
        const struct G2_Entry *e=&w->entries[i];
        struct G2_CacheEntry *q=&out[i];
        if (e->phase!=G2_READY) return 0;
        q->crc=e->crc;q->fingerprint=e->fingerprint;q->changed=e->changed;
        q->digest=e->plan.digest;q->corridorCells=e->plan.corridorCells;
        q->softCells=e->plan.softCells;q->removedModules=e->plan.removedModules;
        q->waterCells=e->waterCells;q->encounterAnchor=e->encounterAnchor;
        q->regions=e->plan.regions;q->placementCount=e->plan.placementCount;
        q->grammar=e->plan.grammar;q->fallback=e->plan.fallback;
    }
    h->format=G2_CACHE_VERSION;h->generator=w->version;h->catalog=w->catalogVersion;
    h->seed=w->seed;h->maps=w->mapCount;h->bodyBytes=(uint32_t)body;
    h->entryBytes=sizeof(*out);h->magic=G2_CACHE_MAGIC;
    return 1;
}
int G2_CacheCheck(const struct G2_World *w,const void *source,size_t bytes)
{
    const struct G2_CacheHeader *h=source;
    const struct G2_CacheEntry *in;
    size_t prefix=G2_CachePrefixBytes(w),body;
    uint32_t i;
    if (!prefix || !source || (uintptr_t)source%4u || bytes<sizeof(*h)) return 0;
    body=G2_StorageBytes(w->maps,w->mapCount);
    if (h->magic!=G2_CACHE_MAGIC || h->format!=G2_CACHE_VERSION || h->generator!=w->version
        || h->catalog!=w->catalogVersion || h->seed!=w->seed || h->maps!=w->mapCount
        || h->entryBytes!=sizeof(struct G2_CacheEntry) || h->bodyBytes!=body
        || prefix>bytes || body>bytes-prefix) return 0;
    in=(const struct G2_CacheEntry *)(h+1);
    for (i=0;i<w->mapCount;++i)
    {
        const struct G2_Entry *e=&w->entries[i];
        const struct G2_CacheEntry *q=&in[i];
        uint32_t n=(uint32_t)w->maps[i].width*w->maps[i].height;
        if (q->fingerprint!=e->fingerprint || q->changed>n || q->regions>n
            || q->placementCount>e->plan.placementCapacity || q->waterCells>n
            || q->softCells>n || q->corridorCells>n || q->grammar>2 || q->fallback>1
            || (q->encounterAnchor!=G2_NO_NODE && q->encounterAnchor>=n)) return 0;
    }
    return 1;
}
void G2_CachePublish(struct G2_World *w,const void *source)
{
    const struct G2_CacheEntry *in=(const void *)((const struct G2_CacheHeader *)source+1);
    uint32_t i;
    for (i=0;i<w->mapCount;++i)
    {
        struct G2_Entry *e=&w->entries[i];const struct G2_CacheEntry *q=&in[i];
        e->crc=q->crc;e->changed=q->changed;e->waterCells=q->waterCells;
        e->encounterAnchor=q->encounterAnchor;e->cursor=(uint32_t)w->maps[i].width*w->maps[i].height;
        e->plan.digest=q->digest;e->plan.corridorCells=q->corridorCells;e->plan.softCells=q->softCells;
        e->plan.removedModules=q->removedModules;e->plan.regions=q->regions;
        e->plan.placementCount=q->placementCount;e->plan.grammar=q->grammar;e->plan.fallback=q->fallback;
        e->phase=G2_READY;
    }
    w->current=w->mapCount;w->failed=0;
}
