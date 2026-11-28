#ifndef NEMESIS_COUNTER_H
#define NEMESIS_COUNTER_H
#include "nemesis_database.h"
#define NEMESIS_MAX_THREATS 8
typedef struct {u16 player_species_id;s16 threat_level;u8 our_counter_idx,our_check_idx;} NemesisThreatEntry;
typedef struct {NemesisThreatEntry entries[8];u8 count;s32 overall_threat;} NemesisThreatAnalysis;
NemesisStatus NemesisCounter_Analyze(const u16*,u8,const NemesisTeam*,const NemesisDataProvider*,NemesisThreatAnalysis*);
#endif
