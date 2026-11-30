#include "global.h"
#include "data.h"
#include "battle.h"
#include "pokemon.h"
#include "item.h"
#include "genesis2/trainers.h"
#include "genesis2/creator.h"
#include "genesis_route_first.h"
#include "unholy_cofradia.h"
#include "constants/trainers.h"
#include "constants/battle.h"
#include "constants/hold_effects.h"
#include "constants/moves.h"
#include "constants/abilities.h"
#define G2_TRAINER_ANCHORS
#include "genesis2/trainers.generated.h"

/* Positive class allowlist supplements the map/object/script bindings. A
 * trainer newly added to a story encounter cannot inherit adaptation merely
 * because it happens outside: important and unknown classes fail closed. */
static int OrdinaryClass(unsigned trainerClass)
{
    switch (trainerClass)
    {
    case TRAINER_CLASS_HIKER: case TRAINER_CLASS_PKMN_BREEDER:
    case TRAINER_CLASS_COOLTRAINER: case TRAINER_CLASS_BIRD_KEEPER:
    case TRAINER_CLASS_COLLECTOR: case TRAINER_CLASS_SWIMMER_M:
    case TRAINER_CLASS_EXPERT: case TRAINER_CLASS_BLACK_BELT:
    case TRAINER_CLASS_HEX_MANIAC: case TRAINER_CLASS_AROMA_LADY:
    case TRAINER_CLASS_RUIN_MANIAC: case TRAINER_CLASS_TUBER_F:
    case TRAINER_CLASS_TUBER_M: case TRAINER_CLASS_LADY:
    case TRAINER_CLASS_BEAUTY: case TRAINER_CLASS_RICH_BOY:
    case TRAINER_CLASS_POKEMANIAC: case TRAINER_CLASS_GUITARIST:
    case TRAINER_CLASS_KINDLER: case TRAINER_CLASS_CAMPER:
    case TRAINER_CLASS_PICNICKER: case TRAINER_CLASS_BUG_MANIAC:
    case TRAINER_CLASS_PSYCHIC: case TRAINER_CLASS_GENTLEMAN:
    case TRAINER_CLASS_SCHOOL_KID: case TRAINER_CLASS_SR_AND_JR:
    case TRAINER_CLASS_POKEFAN: case TRAINER_CLASS_YOUNGSTER:
    case TRAINER_CLASS_FISHERMAN: case TRAINER_CLASS_TRIATHLETE:
    case TRAINER_CLASS_DRAGON_TAMER: case TRAINER_CLASS_NINJA_BOY:
    case TRAINER_CLASS_BATTLE_GIRL: case TRAINER_CLASS_PARASOL_LADY:
    case TRAINER_CLASS_SWIMMER_F: case TRAINER_CLASS_TWINS:
    case TRAINER_CLASS_SAILOR: case TRAINER_CLASS_COOLTRAINER_2:
    case TRAINER_CLASS_BUG_CATCHER: case TRAINER_CLASS_PKMN_RANGER:
    case TRAINER_CLASS_LASS: case TRAINER_CLASS_YOUNG_COUPLE:
    case TRAINER_CLASS_OLD_COUPLE: case TRAINER_CLASS_SIS_AND_BRO:
        return 1;
    default: return 0;
    }
}

int G2Trainers_Begin(struct G2_TrainerContext *context, uint16_t trainerId, unsigned trainerClass)
{
    uint16_t map;
    unsigned i;
    if (!context || !gSaveBlock1Ptr || !gSaveBlock2Ptr
        || !(gBattleTypeFlags & BATTLE_TYPE_TRAINER)
        || (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_FRONTIER | BATTLE_TYPE_RECORDED
            | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_SECRET_BASE
            | BATTLE_TYPE_TRAINER_HILL | BATTLE_TYPE_TOWER_LINK_MULTI))
        || CofradiaBattleActive() || !OrdinaryClass(trainerClass)
        || gSaveBlock2Ptr->optionsGenesisTerrain == GENESIS_TERRAIN_NATIVE
        || !(G2Creator_GetFeatureFlags() & G2_CREATOR_ENCOUNTERS)) return 0;
    map = (uint16_t)(((uint16_t)(uint8_t)gSaveBlock1Ptr->location.mapGroup<<8)
                     | (uint8_t)gSaveBlock1Ptr->location.mapNum);
    for (i = 0; i < ARRAY_COUNT(sTrainerAnchors); ++i)
    {
        const struct G2_TrainerAnchor *anchor = &sTrainerAnchors[i];
        if (anchor->map != map || anchor->trainer != trainerId) continue;
        memset(context, 0, sizeof(*context));
        if (!G2_GetMapHabitat(map, anchor->x, anchor->y, &context->habitat)) return 0;
        context->identity = (uint32_t)anchor->canonical * UINT32_C(0x85EBCA77) ^ map;
        context->area = G2_FAUNA_LAND;
        if ((context->habitat.habitatFlags & (G2_HABITAT_NO_LAND | G2_HABITAT_DEEP))
            || ((trainerClass == TRAINER_CLASS_FISHERMAN || trainerClass == TRAINER_CLASS_SWIMMER_M
                 || trainerClass == TRAINER_CLASS_SWIMMER_F || trainerClass == TRAINER_CLASS_SAILOR
                 || trainerClass == TRAINER_CLASS_TUBER_M || trainerClass == TRAINER_CLASS_TUBER_F)
                && !(context->habitat.habitatFlags & G2_HABITAT_NO_WATER)))
            context->area = G2_FAUNA_WATER;
        return 1;
    }
    return 0;
}

static int SpeciesSpecificItem(enum Item item)
{
    switch (GetItemHoldEffect(item))
    {
    case HOLD_EFFECT_MEGA_STONE: case HOLD_EFFECT_Z_CRYSTAL: case HOLD_EFFECT_MEMORY:
    case HOLD_EFFECT_SOUL_DEW: case HOLD_EFFECT_DEEP_SEA_TOOTH: case HOLD_EFFECT_DEEP_SEA_SCALE:
    case HOLD_EFFECT_LIGHT_BALL: case HOLD_EFFECT_METAL_POWDER: case HOLD_EFFECT_THICK_CLUB:
    case HOLD_EFFECT_QUICK_POWDER: case HOLD_EFFECT_ADAMANT_ORB: case HOLD_EFFECT_LUSTROUS_ORB:
    case HOLD_EFFECT_GRISEOUS_ORB:
        return 1;
    default: return 0;
    }
}

int G2Trainers_Adapt(struct G2_TrainerContext *context, unsigned member,
                     const struct TrainerMon *source, struct TrainerMon *out)
{
    uint16_t species;
    if (!context || !source || !out || member >= PARTY_SIZE || context->usedCount >= PARTY_SIZE) return 0;
    species = G2Trainers_Select(&context->habitat, context->identity, member,
                               source->lvl, context->area, context->used, context->usedCount);
    if (!species) return 0;
    context->used[context->usedCount++] = species;
    *out = *source;
    if (species != source->species)
    {
        unsigned i;
        out->species = species;
        out->nickname = NULL;
        out->ability = ABILITY_NONE;
        out->gender = TRAINER_MON_RANDOM_GENDER;
        out->gigantamaxFactor = FALSE;
        out->teraType = 0;
        for (i = 0; i < MAX_MON_MOVES; ++i) out->moves[i] = MOVE_NONE;
        if (SpeciesSpecificItem(source->heldItem)) out->heldItem = ITEM_NONE;
    }
    return 1;
}
