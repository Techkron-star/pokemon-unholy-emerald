#ifndef GUARD_GENESIS2_CACHE_H
#define GUARD_GENESIS2_CACHE_H
#include "genesis2/world.h"
#define G2_CACHE_MAGIC UINT32_C(0x47324331)
#define G2_CACHE_VERSION 1u
/* Pointer-free metadata. The SAVX container supplies ROM identity and CRC;
 * callers must validate that container before accepting this cache. */
struct G2_CacheHeader {
    uint32_t magic, format, generator, catalog, seed, maps, bodyBytes, entryBytes;
};
struct G2_CacheEntry {
    uint32_t crc,fingerprint,changed,digest,corridorCells,softCells,removedModules,waterCells;
    uint16_t encounterAnchor,regions,placementCount;
    uint8_t grammar,fallback;
};
typedef char G2_CacheHeaderSize[(sizeof(struct G2_CacheHeader)==32)?1:-1];
typedef char G2_CacheEntrySize[(sizeof(struct G2_CacheEntry)==40)?1:-1];
size_t G2_CachePrefixBytes(const struct G2_World *world);
int G2_CacheWriteMetadata(const struct G2_World *world,void *dest,size_t bytes);
int G2_CacheCheck(const struct G2_World *world,const void *source,size_t bytes);
void G2_CachePublish(struct G2_World *world,const void *source);
#endif
