/* Contract harness links the actual native encounter adapter and Pokelocator
 * data code. Only the surrounding save/player/world query boundary is supplied
 * here; encounter slot construction and UI aggregation are production code. */
#include "global.h"
#include "field_player_avatar.h"
#include "wild_encounter.h"
#include "pokelocator.h"
#include "genesis2/fauna.h"
#include "genesis2/creator.h"
#include <assert.h>
#include <stdio.h>

static struct SaveBlock1 sSave;
struct SaveBlock1 *gSaveBlock1Ptr = &sSave;
static struct G2_Habitat sCurrent = {0x12345678, 42, G2_BIOME_TUNDRA, G2_BIOME_TUNDRA, 0, 0, 0};
static struct G2_Habitat sRemote = {0x12345678, 777, G2_BIOME_FOREST, G2_BIOME_FOREST, 0, 0, 0};
static bool8 sEnabled, sRemoteEnabled;
static u32 sCurrentQueries, sRemoteQueries;
static u8 sFeatures=G2_CREATOR_FEATURES;
u8 G2Creator_GetFeatureFlags(void) { return sFeatures; }

void PlayerGetDestCoords(s16 *x, s16 *y) { *x = 12; *y = 13; }
u16 VarGet(u16 id) { (void)id; return 0; }
enum TimeOfDay GetTimeOfDay(void) { return TIME_OF_DAY_DEFAULT; }
int G2_GetHabitat(int32_t x, int32_t y, struct G2_Habitat *out)
{
    ++sCurrentQueries;
    if (!sEnabled || x < 0 || y < 0 || x >= 40 || y >= 40) return 0;
    *out = sCurrent;
    return 1;
}
int G2_GetMapHabitat(uint16_t mapId, int32_t x, int32_t y, struct G2_Habitat *out)
{
    ++sRemoteQueries;
    assert(x == -1 && y == -1);
    if (!sRemoteEnabled || mapId != MAP_ROUTE111) return 0;
    *out = sRemote;
    return 1;
}

static u16 Header(u16 map)
{
    u16 i;
    for (i = 0; gWildMonHeaders[i].mapGroup != MAP_GROUP(MAP_UNDEFINED); ++i)
        if (gWildMonHeaders[i].mapGroup == (map >> 8) && gWildMonHeaders[i].mapNum == (map & 255u)) return i;
    return HEADER_NONE;
}
static void SetMap(u16 map)
{
    sSave.location.mapGroup = (s8)(map >> 8);
    sSave.location.mapNum = (s8)(map & 255u);
}
static void CheckGenerated(const struct WildPokemonInfo *info, const struct G2_Habitat *h, unsigned area)
{
    struct G2_FaunaSlot slots[12];
    size_t i, count = G2_FaunaBuild(h,area,slots,12);
    assert(info != NULL && info->wildPokemon != NULL && count != 0);
    for (i = 0; i < count; ++i)
    {
        assert(info->wildPokemon[i].species == slots[i].species);
        assert(info->wildPokemon[i].minLevel == slots[i].minLevel);
        assert(info->wildPokemon[i].maxLevel == slots[i].maxLevel);
    }
}

int main(void)
{
    u16 header101 = Header(MAP_ROUTE101), header111 = Header(MAP_ROUTE111), header119 = Header(MAP_ROUTE119);
    const struct WildPokemonInfo *info;
    struct PokelocatorList list;
    u16 total[POKELOCATOR_METHOD_COUNT] = {0};
    u8 i;
    assert(header101 != HEADER_NONE && header111 != HEADER_NONE && header119 != HEADER_NONE);
    SetMap(MAP_ROUTE101);

    /* Exact legacy pointer and null/sentinel behavior while no G2 world is active. */
    info = GetWildMonInfoForArea(header101,WILD_AREA_LAND);
    assert(info == gWildMonHeaders[header101].encounterTypes[TIME_OF_DAY_DEFAULT].landMonsInfo);
    assert(GetWildMonInfoForArea(HEADER_NONE,WILD_AREA_LAND) == NULL);
    assert(GetWildMonInfoForArea(0xFFFEu,WILD_AREA_LAND) == NULL);
    assert(GetWildMonInfoForArea(header101,(enum WildPokemonArea)99) == NULL);
    assert(!MapHasNoEncounterData());
    for (u16 native = 0; gWildMonHeaders[native].mapGroup != MAP_GROUP(MAP_UNDEFINED); ++native)
    {
        SetMap(((u16)gWildMonHeaders[native].mapGroup << 8) | gWildMonHeaders[native].mapNum);
        assert(!MapHasNoEncounterData());
    }
    SetMap(MAP_UNDEFINED);
    assert(MapHasNoEncounterData());
    SetMap(MAP_ROUTE101);

    sEnabled = TRUE;
    CheckGenerated(GetWildMonInfoForArea(header101,WILD_AREA_LAND),&sCurrent,G2_FAUNA_LAND);
    /* A route with no authored water table can still have its new pond fauna. */
    assert(gWildMonHeaders[header101].encounterTypes[TIME_OF_DAY_DEFAULT].waterMonsInfo == NULL);
    sCurrent.habitatFlags = G2_HABITAT_FRESHWATER;
    CheckGenerated(GetWildMonInfoForArea(header101,WILD_AREA_WATER),&sCurrent,G2_FAUNA_WATER);
    CheckGenerated(GetWildMonInfoAt(HEADER_NONE,WILD_AREA_FISHING,13,13),&sCurrent,G2_FAUNA_FISHING);

    /* Conversely, a removed lake never falls back to the map's old population. */
    SetMap(MAP_ROUTE119);
    assert(gWildMonHeaders[header119].encounterTypes[TIME_OF_DAY_DEFAULT].waterMonsInfo != NULL);
    sCurrent.habitatFlags = G2_HABITAT_NO_WATER;
    assert(GetWildMonInfoForArea(header119,WILD_AREA_WATER) == NULL);
    assert(GetWildMonInfoForArea(header119,WILD_AREA_FISHING) == NULL);

    /* Habitat summaries outside the player's current map use generated data. */
    sRemoteEnabled = TRUE;
    CheckGenerated(GetWildMonInfoForArea(header111,WILD_AREA_LAND),&sRemote,G2_FAUNA_LAND);
    assert(sRemoteQueries != 0);
    sRemoteEnabled = FALSE;
    assert(GetWildMonInfoForArea(header111,WILD_AREA_LAND)
        == gWildMonHeaders[header111].encounterTypes[TIME_OF_DAY_DEFAULT].landMonsInfo);

    /* The actual UI displays the same species/levels and preserves native
     * slot chances across each fishing rod, Surf, rocks and land. */
    SetMap(MAP_ROUTE101);
    sCurrent.biome = sCurrent.secondaryBiome = G2_BIOME_DESERT;
    sCurrent.habitatFlags = G2_HABITAT_FRESHWATER;
    Pokelocator_BuildListForHeader(&list,header101,NULL);
    assert(list.count > 0 && list.count <= POKELOCATOR_MAX_ROWS);
    for (i = 0; i < list.count; ++i)
    {
        const struct PokelocatorRow *row = &list.rows[i];
        assert(G2_FaunaSpeciesFits(row->species,&sCurrent,(unsigned)Pokelocator_GetMethodArea(row->method)));
        assert(row->minLevel >= 2 && row->maxLevel <= 5);
        total[row->method] = (u16)(total[row->method] + row->weight);
    }
    for (i = 0; i < POKELOCATOR_METHOD_HIDDEN; ++i) assert(total[i] == 100);
    assert(Pokelocator_GetSearchInfo(HEADER_NONE,POKELOCATOR_METHOD_LAND) != NULL);
    assert(sCurrentQueries != 0);
    sFeatures &= (u8)~G2_CREATOR_ENCOUNTERS;
    for (i=0;i<G2_FAUNA_AREA_COUNT;++i)
        assert(GetWildMonInfoForArea(header101,(enum WildPokemonArea)i)==NULL);
    sEnabled=FALSE;
    assert(GetWildMonInfoForArea(header101,WILD_AREA_LAND)==NULL);
    sFeatures=G2_CREATOR_FEATURES;
    assert(GetWildMonInfoForArea(header101,WILD_AREA_LAND)!=NULL);
    puts("Fauna native adapter: legacy, new ponds, removed water, no-header, remote summaries and Pokelocator OK");
    return 0;
}
