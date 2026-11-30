/* Production trainer ecology linked to explicit world/save/item boundaries. */
#include "global.h"
#include "data.h"
#include "pokemon.h"
#include "item.h"
#include "genesis2/trainers.h"
#include "genesis2/creator.h"
#include "genesis_route_first.h"
#include "constants/trainers.h"
#include "constants/hold_effects.h"
#include "constants/battle.h"
#include "constants/moves.h"
#include "constants/abilities.h"
#include <assert.h>
#include <stdio.h>

static struct SaveBlock1 sSave1;
static struct SaveBlock2 sSave2;
struct SaveBlock1 *gSaveBlock1Ptr = &sSave1;
struct SaveBlock2 *gSaveBlock2Ptr = &sSave2;
u32 gBattleTypeFlags = BATTLE_TYPE_TRAINER;
static u8 sFeatures = G2_CREATOR_FEATURES;
static bool8 sCofradia, sReady = TRUE;
static unsigned sQueries;
static struct G2_Habitat sHabitat = {12,42,G2_BIOME_TUNDRA,G2_BIOME_TUNDRA,0,0,G2_HABITAT_FRESHWATER};
u8 G2Creator_GetFeatureFlags(void) { return sFeatures; }
bool32 CofradiaBattleActive(void) { return sCofradia; }
int G2_GetMapHabitat(uint16_t map, int32_t x, int32_t y, struct G2_Habitat *out)
{
    ++sQueries;
    assert(map == MAP_ROUTE102 && x == 33 && y == 14);
    if (!sReady) return 0;
    *out = sHabitat;
    return 1;
}
enum HoldEffect GetItemHoldEffect(enum Item item)
{
    return item == ITEM_CHARIZARDITE_X ? HOLD_EFFECT_MEGA_STONE : HOLD_EFFECT_NONE;
}

static void SetMap(u16 map)
{
    sSave1.location.mapGroup = (s8)(map >> 8);
    sSave1.location.mapNum = (s8)(map & 255u);
}

int main(void)
{
    struct G2_TrainerContext context, repeat;
    struct TrainerMon source = {.species=SPECIES_BULBASAUR,.lvl=12,.ability=ABILITY_OVERGROW,
        .gender=TRAINER_MON_FEMALE,.heldItem=ITEM_CHARIZARDITE_X,
        .iv=TRAINER_PARTY_IVS(17,21,19,16,24,12),.nature=NATURE_TIMID,
        .moves={MOVE_BLAST_BURN,MOVE_FRENZY_PLANT,MOVE_HYDRO_CANNON,MOVE_DRAGON_ASCENT}};
    struct TrainerMon adapted, again;
    unsigned decisions=0,waterDecisions=0;
    SetMap(MAP_ROUTE102);
    assert(G2Trainers_Begin(&context,TRAINER_CALVIN_1,TRAINER_CLASS_YOUNGSTER));
    assert(context.area==G2_FAUNA_LAND);
    assert(G2Trainers_Adapt(&context,0,&source,&adapted));
    assert(adapted.species!=source.species);
    assert(adapted.lvl==source.lvl && adapted.iv==source.iv && adapted.nature==source.nature);
    assert(adapted.ability==ABILITY_NONE && adapted.gender==TRAINER_MON_RANDOM_GENDER);
    assert(adapted.heldItem==ITEM_NONE);
    for(unsigned i=0;i<4;++i)assert(adapted.moves[i]==MOVE_NONE);
    assert(source.species==SPECIES_BULBASAUR && source.heldItem==ITEM_CHARIZARDITE_X);
    assert(G2Trainers_Begin(&repeat,TRAINER_CALVIN_1,TRAINER_CLASS_FISHERMAN));
    assert(repeat.area==G2_FAUNA_WATER);
    sHabitat.habitatFlags=G2_HABITAT_NO_WATER;
    assert(G2Trainers_Begin(&repeat,TRAINER_CALVIN_1,TRAINER_CLASS_FISHERMAN));
    assert(repeat.area==G2_FAUNA_LAND);
    sHabitat.habitatFlags=G2_HABITAT_FRESHWATER;
    /* Same canonical trainer, position, world and level on a rematch. */
    assert(G2Trainers_Begin(&repeat,TRAINER_CALVIN_5,TRAINER_CLASS_YOUNGSTER));
    assert(G2Trainers_Adapt(&repeat,0,&source,&again));
    assert(adapted.species==again.species && context.identity==repeat.identity);
    source.heldItem=ITEM_LEFTOVERS;
    assert(G2Trainers_Begin(&context,TRAINER_CALVIN_1,TRAINER_CLASS_YOUNGSTER));
    assert(G2Trainers_Adapt(&context,0,&source,&adapted) && adapted.heldItem==ITEM_LEFTOVERS);

    /* Context queries happen only after all mode/identity/class gates. */
    unsigned queries=sQueries;
    const unsigned classes[]={TRAINER_CLASS_LEADER,TRAINER_CLASS_RIVAL,TRAINER_CLASS_CHAMPION,
        TRAINER_CLASS_TEAM_MAGMA,TRAINER_CLASS_TEAM_AQUA,TRAINER_CLASS_MAGMA_ADMIN,
        TRAINER_CLASS_AQUA_ADMIN,TRAINER_CLASS_ELITE_FOUR,TRAINER_CLASS_INTERVIEWER,255};
    for(unsigned i=0;i<ARRAY_COUNT(classes);++i)
        assert(!G2Trainers_Begin(&context,TRAINER_CALVIN_1,classes[i]));
    assert(!G2Trainers_Begin(&context,TRAINER_ROXANNE_1,TRAINER_CLASS_YOUNGSTER));
    assert(!G2Trainers_Begin(&context,TRAINER_NONE,TRAINER_CLASS_YOUNGSTER));
    const u32 modes[]={0,BATTLE_TYPE_LINK,BATTLE_TYPE_RECORDED,BATTLE_TYPE_FRONTIER,
        BATTLE_TYPE_INGAME_PARTNER,BATTLE_TYPE_SECRET_BASE,BATTLE_TYPE_TRAINER_HILL};
    for(unsigned i=0;i<ARRAY_COUNT(modes);++i){
        gBattleTypeFlags=i?BATTLE_TYPE_TRAINER|modes[i]:0;
        assert(!G2Trainers_Begin(&context,TRAINER_CALVIN_1,TRAINER_CLASS_YOUNGSTER));
    }
    gBattleTypeFlags=BATTLE_TYPE_TRAINER;
    sCofradia=TRUE;assert(!G2Trainers_Begin(&context,TRAINER_CALVIN_1,TRAINER_CLASS_YOUNGSTER));sCofradia=FALSE;
    sFeatures=G2_CREATOR_FEATURES&~G2_CREATOR_ENCOUNTERS;
    assert(!G2Trainers_Begin(&context,TRAINER_CALVIN_1,TRAINER_CLASS_YOUNGSTER));sFeatures=G2_CREATOR_FEATURES;
    sSave2.optionsGenesisTerrain=GENESIS_TERRAIN_NATIVE;
    assert(!G2Trainers_Begin(&context,TRAINER_CALVIN_1,TRAINER_CLASS_YOUNGSTER));sSave2.optionsGenesisTerrain=0;
    SetMap(MAP_PETALBURG_CITY);assert(!G2Trainers_Begin(&context,TRAINER_CALVIN_1,TRAINER_CLASS_YOUNGSTER));SetMap(MAP_ROUTE102);
    assert(sQueries==queries);
    sReady=FALSE;assert(!G2Trainers_Begin(&context,TRAINER_CALVIN_1,TRAINER_CLASS_YOUNGSTER));sReady=TRUE;

    /* The same native learnset/evolution contracts remain valid at each
     * geographical stage; duplicate avoidance operates across whole teams. */
    const unsigned levels[]={3,7,14,22,35,44,60};
    for(unsigned seed=0;seed<100;++seed)for(unsigned biome=0;biome<G2_BIOME_COUNT;++biome)
        for(unsigned stage=0;stage<9;++stage)for(unsigned l=0;l<ARRAY_COUNT(levels);++l){
            struct G2_Habitat h={seed,123,(u8)biome,(u8)biome,0,(u8)stage,G2_HABITAT_FRESHWATER};
            struct G2_Habitat effective=h;
            static const unsigned minima[]={2,5,10,15,20,25,30,36,42};
            while(effective.progression && minima[effective.progression]>levels[l])--effective.progression;
            u16 used[6]={0};
            for(unsigned slot=0;slot<6;++slot){
                u16 species=G2Trainers_Select(&h,99,slot,levels[l],G2_FAUNA_LAND,used,slot);
                assert(species && G2_FaunaSpeciesFits(species,&effective,G2_FAUNA_LAND));
                assert(species==G2Trainers_Select(&h,99,slot,levels[l],G2_FAUNA_LAND,used,slot));
                if(levels[l]<42)assert(species!=SPECIES_GLALIE);
                if(levels[l]<32)assert(species!=SPECIES_SEALEO);
                if(levels[l]<23)assert(species!=SPECIES_BRELOOM);
                if(levels[l]<29)assert(species!=SPECIES_KROKOROK);
                if(levels[l]<40)assert(species!=SPECIES_ABOMASNOW);
                used[slot]=species;++decisions;
            }
        }
    const unsigned waters[]={G2_HABITAT_FRESHWATER,G2_HABITAT_SALTWATER,
        G2_HABITAT_SALTWATER|G2_HABITAT_DEEP|G2_HABITAT_NO_LAND};
    for(unsigned seed=0;seed<10;++seed)for(unsigned biome=0;biome<G2_BIOME_COUNT;++biome)
        for(unsigned stage=0;stage<9;++stage)for(unsigned l=0;l<ARRAY_COUNT(levels);++l)
            for(unsigned water=0;water<ARRAY_COUNT(waters);++water){
                struct G2_Habitat h={seed,456,(u8)biome,(u8)biome,0,(u8)stage,(u8)waters[water]};
                struct G2_Habitat effective=h;
                static const unsigned minima[]={2,5,10,15,20,25,30,36,42};
                while(effective.progression && minima[effective.progression]>levels[l])--effective.progression;
                u16 used[6]={0};
                for(unsigned slot=0;slot<6;++slot){
                    u16 species=G2Trainers_Select(&h,99,slot,levels[l],G2_FAUNA_WATER,used,slot);
                    assert(species && G2_FaunaSpeciesFits(species,&effective,G2_FAUNA_WATER));
                    assert(species==G2Trainers_Select(&h,99,slot,levels[l],G2_FAUNA_WATER,used,slot));
                    if(levels[l]<32)assert(species!=SPECIES_SEALEO);
                    if(levels[l]<33)assert(species!=SPECIES_SEAKING);
                    if(levels[l]<27)assert(species!=SPECIES_LANTURN);
                    used[slot]=species;++waterDecisions;
                }
            }
    assert(!G2Trainers_Select(NULL,0,0,3,G2_FAUNA_LAND,NULL,0));
    assert(!G2Trainers_Select(&sHabitat,0,6,3,G2_FAUNA_LAND,NULL,0));
    assert(!G2Trainers_Select(&sHabitat,0,0,0,G2_FAUNA_LAND,NULL,0));
    assert(!G2Trainers_Select(&sHabitat,0,0,101,G2_FAUNA_LAND,NULL,0));
    sHabitat.habitatFlags=G2_HABITAT_NO_LAND;
    assert(!G2Trainers_Select(&sHabitat,0,0,20,G2_FAUNA_LAND,NULL,0));
    puts("PASS trainer ecology: identity/rematches, source integrity, native mode, story/facility exclusions, level floors and deterministic biome teams");
    printf("%u land and %u water ecological team selections checked\n",decisions,waterDecisions);
    return 0;
}
