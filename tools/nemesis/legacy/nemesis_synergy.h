#ifndef NEMESIS_SYNERGY_H
#define NEMESIS_SYNERGY_H
#include "nemesis_database.h"
typedef struct {s16 offensive_coverage,defensive_synergy,balance,speed_control,recovery,hazard_control,weather_dependency,win_condition,stall_vulnerability,resilience;s32 total;} NemesisSynergyScore;
s32 NemesisSynergy_Evaluate(const NemesisTeam*,const NemesisDataProvider*,NemesisSynergyScore*);
#endif
