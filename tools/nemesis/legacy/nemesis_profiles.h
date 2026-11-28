#ifndef NEMESIS_PROFILES_H
#define NEMESIS_PROFILES_H
#include "nemesis_core.h"
typedef enum {NEMESIS_CLASS_UNKNOWN=0, NEMESIS_CLASS_GRUNT_MAGMA=1, NEMESIS_CLASS_GRUNT_AQUA=2, NEMESIS_CLASS_FISHERMAN=3, NEMESIS_CLASS_GYM_LEADER=4, NEMESIS_CLASS_RIVAL=5, NEMESIS_CLASS_VICTORY_ROAD=6, NEMESIS_CLASS_ELITE_FOUR=7, NEMESIS_CLASS_CHAMPION=8, NEMESIS_CLASS_SPECIAL_BOSS=9, NEMESIS_CLASS_COUNT=10} NemesisTrainerClass;
typedef struct {u16 profile_id,trainer_id_min,trainer_id_max;u8 trainer_class,thematic_type1,thematic_type2,thematic_flex,min_difficulty,max_difficulty;NemesisArchetypeMask preferred,allowed;u8 team_size_min,team_size_max,format,flags;} NemesisTrainerProfile;
typedef struct {NemesisTrainerProfile items[32];u16 count;} NemesisProfileRegistry;
void NemesisProfiles_Init(NemesisProfileRegistry *r);
NemesisStatus NemesisProfiles_Register(NemesisProfileRegistry *r,const NemesisTrainerProfile *p);
const NemesisTrainerProfile *NemesisProfiles_ById(const NemesisProfileRegistry *r,u16 id);
const NemesisTrainerProfile *NemesisProfiles_ByClass(const NemesisProfileRegistry *r,u8 cls,u16 index);
u16 NemesisProfiles_CountByClass(const NemesisProfileRegistry *r,u8 cls);
NemesisStatus NemesisProfiles_LoadDefaults(NemesisProfileRegistry *r);
#endif
