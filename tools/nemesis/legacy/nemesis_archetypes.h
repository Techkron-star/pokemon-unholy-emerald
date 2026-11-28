#ifndef NEMESIS_ARCHETYPES_H
#define NEMESIS_ARCHETYPES_H
#include "nemesis_database.h"
#define FEAT_HAZARD_SETTER (1u<<0)
#define FEAT_HAZARD_REMOVER (1u<<1)
#define FEAT_SCREEN_SETTER (1u<<2)
#define FEAT_WEATHER_SETTER (1u<<3)
#define FEAT_WEATHER_ABUSER (1u<<4)
#define FEAT_BATON_PASSER (1u<<5)
#define FEAT_BATON_RECEIVER (1u<<6)
#define FEAT_FEAR (1u<<7)
#define FEAT_TRAP (1u<<8)
#define FEAT_PRIORITY (1u<<9)
#define FEAT_RECOVERY (1u<<10)
#define FEAT_PIVOT (1u<<11)
#define FEAT_SETUP (1u<<12)
#define FEAT_STATUS (1u<<13)
#define FEAT_CLERIC (1u<<14)
#define FEAT_PHASING (1u<<15)
typedef enum {NEMESIS_WIN_SWEEP=0, NEMESIS_WIN_STALL=1, NEMESIS_WIN_HAZARD=2, NEMESIS_WIN_WEATHER=3, NEMESIS_WIN_TRAP=4, NEMESIS_WIN_SETUP_CHAIN=5, NEMESIS_WIN_FEAR=6, NEMESIS_WIN_DISRUPTION=7, NEMESIS_WIN_TRICKROOM=8, NEMESIS_WIN_CHIP=9, NEMESIS_WIN_COUNT=10} NemesisWinCondition;
typedef enum {NEMESIS_WEATHER_NONE=0, NEMESIS_WEATHER_RAIN=1, NEMESIS_WEATHER_SUN=2, NEMESIS_WEATHER_SAND=3, NEMESIS_WEATHER_SNOW=4, NEMESIS_WEATHER_TERRAIN=5, NEMESIS_WEATHER_COUNT=6} NemesisWeather;
#define ARCH_FLAG_LEVEL_EXCEPTION 1u
#define ARCH_FLAG_MALICIOUS 2u
#define ARCH_FLAG_DOUBLES_FRIENDLY 4u
typedef struct {u8 id;const char *name;u16 required_features,preferred_features;u32 preferred_roles;u8 min_difficulty,team_size_min,team_size_max,win_condition,weather_id,aggression,flags;} NemesisArchetypeProfile;
typedef struct {u8 archetype_id;u16 required_features,preferred_features;u32 preferred_roles;u8 min_difficulty,team_size_min,team_size_max,win_condition,weather,aggression,flags;} NemesisResolvedArchetype;
const NemesisArchetypeProfile *NemesisArchetype_Get(u8);
u8 NemesisArchetype_Count(void);
u8 NemesisArchetype_Select(const NemesisTrainerProfile*,u8,u8,u32);
void NemesisArchetype_Resolve(u8,NemesisResolvedArchetype*);
/* Explicit strategy support; unsupported definitions never report success. */
bool NemesisArchetype_IsSupported(u8,u8);
bool NemesisArchetype_CheckTeam(const NemesisTeam*,const NemesisResolvedArchetype*,const NemesisDataProvider*);
#endif
