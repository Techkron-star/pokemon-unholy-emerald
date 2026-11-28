#ifndef NEMESIS_OPTIMIZER_H
#define NEMESIS_OPTIMIZER_H
#include "nemesis_roles.h"
#define OPT_DEFAULT_IV 31
typedef struct {u8 ev[6],iv[6],nature,level;u16 ability_id,item_id,moves[4];} NemesisOptimizedSet;
NemesisStatus NemesisOptimizer_Optimize(NemesisSet*,u32,u8,const NemesisDataProvider*);
NemesisStatus NemesisOptimizer_ForPlan(NemesisSet*,u32,u8,const NemesisResolvedArchetype*,const NemesisTrainerConfig*,const NemesisDataProvider*,u32);
#endif
