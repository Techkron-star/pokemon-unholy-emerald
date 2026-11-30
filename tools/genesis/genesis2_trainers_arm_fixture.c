/* Injected into an isolated test ROM; never part of the deliverable. */
#include "global.h"
#include "data.h"
#include "battle.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "trainer_util.h"
#include "genesis2/trainers.h"
#include "unholy_save.h"
#include "malloc.h"
#include "random.h"
#include "constants/characters.h"
#include "constants/trainers.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/abilities.h"

extern u8 __iwram_start[], __iwram_lma[], __iwram_end[];
extern u8 __ewram_start[], __ewram_lma[], __ewram_end[];
#define CHECK(condition) do { *(volatile u32 *)0x40150000 = __LINE__; if (!(condition)) return __LINE__; } while (0)

static bool32 NativeMoveAtLevel(enum Species species, enum Move move, u32 level)
{
    const struct LevelUpMove *learnset = GetSpeciesLevelUpLearnset(species);
    for (u32 i = 0; learnset[i].move != MOVE_UNAVAILABLE; ++i)
        if (learnset[i].move == move && learnset[i].level <= level) return TRUE;
    return FALSE;
}

u32 G2Trainers_ArmFixture(void)
{
    const volatile u8 *src = __iwram_lma;
    for (volatile u8 *dst = __iwram_start; dst < __iwram_end;) *dst++ = *src++;
    src = __ewram_lma;
    for (volatile u8 *dst = __ewram_start; dst < __ewram_end;) *dst++ = *src++;
    InitHeap(gHeap, HEAP_SIZE);
    gSaveBlock1Ptr = (void *)0x40100000;
    gSaveBlock2Ptr = (void *)0x40110000;
    gSaveBlock3Ptr = (void *)0x40120000;
    gPokemonStoragePtr = (void *)0x40130000;
    gBattleStruct = (void *)0x40140000;
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    memset(gSaveBlock2Ptr, 0, sizeof(*gSaveBlock2Ptr));
    memset(gSaveBlock3Ptr, 0, sizeof(*gSaveBlock3Ptr));
    memset(gPokemonStoragePtr, 0, sizeof(*gPokemonStoragePtr));
    memset(gBattleStruct, 0, sizeof(*gBattleStruct));
    UnholySave4_Reset(); UnholySave5_Reset();
    const u8 evs[] = {60,40,20,80,100,120};
    struct TrainerMon source = {
        .species=SPECIES_BULBASAUR, .ability=ABILITY_OVERGROW,
        .gender=TRAINER_MON_FEMALE, .heldItem=ITEM_LEFTOVERS,
        .iv=TRAINER_PARTY_IVS(17,21,19,16,24,12), .ev=evs, .nature=NATURE_TIMID,
        .moves={MOVE_BLAST_BURN,MOVE_FRENZY_PLANT,MOVE_HYDRO_CANNON,MOVE_DRAGON_ASCENT}};
    const u8 levels[] = {7,35,50};
    for (u32 biome = 0; biome < G2_BIOME_COUNT; ++biome)
        for (u32 aquatic = 0; aquatic < 2; ++aquatic)
            for (u32 l = 0; l < ARRAY_COUNT(levels); ++l)
            {
                struct G2_TrainerContext context = {0};
                context.habitat = (struct G2_Habitat){12,42,(u8)biome,(u8)biome,0,6,G2_HABITAT_FRESHWATER};
                context.identity = 1234;
                context.area = aquatic ? G2_FAUNA_WATER : G2_FAUNA_LAND;
                source.lvl = levels[l];
                struct TrainerMon adapted;
                rng_value_t rngBefore = gRngValue;
                CHECK(G2Trainers_Adapt(&context,0,&source,&adapted));
                CHECK(!memcmp(&gRngValue,&rngBefore,sizeof(rngBefore)));
                CHECK(adapted.species != source.species);
                CHECK(adapted.lvl == source.lvl && adapted.iv == source.iv && adapted.ev == source.ev);
                CHECK(adapted.ability == ABILITY_NONE && adapted.gender == TRAINER_MON_RANDOM_GENDER);
                CHECK(adapted.heldItem == ITEM_LEFTOVERS);
                struct TrainerGenerator generator = {0};
                generator.otID = OTID_STRUCT_PRESET(0xAABBCCDD);
                generator.localRngState = LocalRandomSeed(0x12345678);
                generator.trainerClass = TRAINER_CLASS_YOUNGSTER;
                generator.name[0] = EOS;
                struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];
                GenerateMonFromTrainerMon(mon,&adapted,&generator);
                CHECK(GetMonData(mon,MON_DATA_SANITY_HAS_SPECIES));
                CHECK(!GetMonData(mon,MON_DATA_SANITY_IS_BAD_EGG));
                CHECK(GetMonData(mon,MON_DATA_SPECIES) == adapted.species);
                CHECK(GetMonData(mon,MON_DATA_LEVEL) == source.lvl);
                CHECK(GetMonData(mon,MON_DATA_HELD_ITEM) == ITEM_LEFTOVERS);
                CHECK(GetMonData(mon,MON_DATA_IVS) == source.iv);
                CHECK(GetMonData(mon,MON_DATA_HP_EV) == evs[0] && GetMonData(mon,MON_DATA_SPEED_EV) == evs[5]);
                CHECK(GetMonAbility(mon) == GetSpeciesAbility(adapted.species,GetMonData(mon,MON_DATA_ABILITY_NUM)));
                u32 count = 0;
                for (u32 move = 0; move < MAX_MON_MOVES; ++move)
                {
                    enum Move id = GetMonData(mon,MON_DATA_MOVE1+move);
                    if (id == MOVE_NONE) continue;
                    CHECK(NativeMoveAtLevel(adapted.species,id,source.lvl));
                    CHECK(GetMonData(mon,MON_DATA_PP1+move) > 0);
                    ++count;
                }
                CHECK(count > 0);
            }
    source.heldItem = ITEM_CHARIZARDITE_X;
    struct G2_TrainerContext context = {0};
    context.habitat = (struct G2_Habitat){12,42,G2_BIOME_TUNDRA,G2_BIOME_TUNDRA,0,6,G2_HABITAT_FRESHWATER};
    struct TrainerMon adapted;
    CHECK(G2Trainers_Adapt(&context,0,&source,&adapted) && adapted.heldItem == ITEM_NONE);
    CHECK(source.species == SPECIES_BULBASAUR && source.heldItem == ITEM_CHARIZARDITE_X);
    return 0;
}
