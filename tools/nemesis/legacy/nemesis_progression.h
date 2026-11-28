#ifndef NEMESIS_PROGRESSION_H
#define NEMESIS_PROGRESSION_H
#include "nemesis_core.h"
typedef struct {u8 ev_optimization,moveset_quality,item_quality,nature_quality,iv_quality,plan_sophistication,ai_budget,allow_malicious,switch_willingness,archetype_diversity,level_exceptions,set_mode;} NemesisDifficultyScaling;
NemesisDifficultyScaling NemesisProgression_ForDifficulty(u8,u8);
u16 NemesisProgression_LevelForTrainer(u8,u16);
#endif
