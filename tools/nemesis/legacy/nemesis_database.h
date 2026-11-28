#ifndef NEMESIS_DATABASE_H
#define NEMESIS_DATABASE_H
#include "nemesis_core.h"
#include "nemesis_profiles.h"
#define F_CONTACT 0x1u
#define F_PROTECT 0x2u
#define F_SOUND 0x4u
#define F_PUNCH 0x8u
#define F_BULLET 0x10u
#define F_PRIORITY 0x20u
#define F_SETUP 0x40u
#define F_HAZARD 0x80u
#define F_RECOVER 0x100u
#define F_PIVOT 0x200u
#define F_STATUS 0x400u
#define F2_REMOVE_HAZARD 0x1u
#define F2_TRAP 0x2u
#define F2_WEATHER_RAIN 0x4u
#define F2_WEATHER_SUN 0x8u
#define F2_WEATHER_SAND 0x10u
#define F2_WEATHER_SNOW 0x20u
#define F2_SCREEN 0x40u
#define F2_CLERIC 0x80u
#define F2_PHASING 0x100u
#define F2_BATON_PASS 0x200u
#define F2_ENDEAVOR 0x400u
#define F2_TRICK_ROOM 0x800u
#define F2_TAILWIND 0x1000u
#define F2_TERRAIN 0x2000u
/* Additional semantic tags, independent of numerical game IDs. */
#define F3_TOXIC (1u<<0)
#define F3_PARALYSIS (1u<<1)
#define F3_FLINCH (1u<<2)
#define F3_SUBSTITUTE (1u<<3)
#define F3_REFLECT (1u<<4)
#define F3_LIGHT_SCREEN (1u<<5)
#define F3_PERISH (1u<<6)
#define F3_WISH (1u<<7)
#define F3_EVASION (1u<<8)
#define F3_STORED_POWER (1u<<9)
#define F3_SELF_DROP (1u<<10)
#define F3_TRICK (1u<<11)
#define F3_ENCORE (1u<<12)
#define F3_DESTINY (1u<<13)
#define F3_BURN (1u<<14)
#define F3_TAUNT (1u<<15)
#define AB_SPEED_BOOST 1u
#define AB_REGENERATOR 2u
#define AB_CONTRARY 4u
#define AB_PRESSURE 8u
#define AB_RAIN 16u
#define AB_SUN 32u
#define AB_SAND 64u
#define AB_SNOW 128u
#define AB_SERENE_GRACE 256u
#define ITEM_SASH 1u
#define ITEM_CHOICE 2u
#define ITEM_RECOVERY 4u
#define ITEM_SCREEN 8u
#define SET_FLAG_MEGA 1u
#define SET_FLAG_FEAR 2u
#define SPECIES_MEGA_ELIGIBLE 1u
#define SPECIES_BATTLE_ONLY 2u
#define NEMESIS_MAX_MOVE_CATALOG 2048u
typedef struct {u16 id;u8 type1,type2,base_stats[6];u16 abilities[3];u8 flags;} NemesisSpecies;
typedef struct {u16 id;u8 type,category,power,accuracy,pp;s8 priority;u16 flags;u8 stamina_cost;u16 flags2;u32 flags3;s8 boost_atk,boost_spa,boost_spe;} NemesisMove;
typedef struct {u16 id,flags;} NemesisAbility;
typedef struct {u16 id,flags;} NemesisItem;
typedef struct {void *userdata;const NemesisSpecies *(*species_get)(void*,u16);const NemesisMove *(*move_get)(void*,u16);const NemesisAbility *(*ability_get)(void*,u16);const NemesisItem *(*item_get)(void*,u16);u16 (*type_multiplier)(void*,u8,u8);u8 (*move_stamina_cost)(void*,u16);u16 (*mutation_effect_id)(void*,u16);u16 (*artifact_effect_id)(void*,u16);u16 (*enchantment_effect_id)(void*,u16);bool (*species_can_learn)(void*,u16,u16);
u16 (*species_count)(void*);u16 (*species_id_at)(void*,u16);u16 (*move_count)(void*);u16 (*move_id_at)(void*,u16);NemesisStatus (*move_legal)(void*,u16,u8,u16,u8,u16,bool*);u16 (*item_count)(void*);u16 (*item_id_at)(void*,u16);bool (*species_allowed)(void*,u16,const NemesisTrainerConfig*);u8 (*trainer_level)(void*,const NemesisTrainerConfig*);bool (*item_allowed)(void*,u16,u16,const NemesisTrainerConfig*);u16 (*mega_stone_for)(void*,u16,const NemesisTrainerConfig*);} NemesisDataProvider;
const NemesisSpecies *NemesisDB_Species(const NemesisDataProvider*,u16);
const NemesisMove *NemesisDB_Move(const NemesisDataProvider*,u16);
const NemesisAbility *NemesisDB_Ability(const NemesisDataProvider*,u16);
const NemesisItem *NemesisDB_Item(const NemesisDataProvider*,u16);
u16 NemesisDB_TypeMul(const NemesisDataProvider*,u8,u8);
bool NemesisDB_CanLearn(const NemesisDataProvider*,u16,u16);
NemesisStatus NemesisDB_MoveLegal(const NemesisDataProvider*,u16,u8,u16,u8,u16,bool*);
NemesisStatus NemesisDB_SpeciesIdAt(const NemesisDataProvider*,u16,u16*);
NemesisStatus NemesisDB_MoveIdAt(const NemesisDataProvider*,u16,u16*);
bool NemesisDB_HasCatalog(const NemesisDataProvider*);
typedef struct {u32 magic,version;NemesisDataProvider provider;NemesisProfileRegistry profiles;u32 generations,validations_failed;} NemesisEngine;
#define NEMESIS_ENGINE_MAGIC 0x4E454D53u
NemesisStatus NemesisEngine_Init(NemesisEngine*,const NemesisDataProvider*);
NemesisStatus NemesisEngine_SetProvider(NemesisEngine*,const NemesisDataProvider*);
bool NemesisEngine_IsReady(const NemesisEngine*);
#endif
