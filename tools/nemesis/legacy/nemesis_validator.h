#ifndef NEMESIS_VALIDATOR_H
#define NEMESIS_VALIDATOR_H
#include "nemesis_archetypes.h"
typedef enum {NEMESIS_VALIDATE_OK=0, NEMESIS_VALIDATE_ERR_TEAM_SIZE=1, NEMESIS_VALIDATE_ERR_SPECIES=2, NEMESIS_VALIDATE_ERR_MOVES=3, NEMESIS_VALIDATE_ERR_ABILITY=4, NEMESIS_VALIDATE_ERR_ITEM=5, NEMESIS_VALIDATE_ERR_EV=6, NEMESIS_VALIDATE_ERR_IV=7, NEMESIS_VALIDATE_ERR_NATURE=8, NEMESIS_VALIDATE_ERR_MEGA=9, NEMESIS_VALIDATE_ERR_WIN_CONDITION=10, NEMESIS_VALIDATE_ERR_ARCHETYPE=11} NemesisValidationCode;
typedef struct {NemesisValidationCode code;u8 mon_index,field_index;} NemesisValidationIssue;
typedef struct {NemesisValidationIssue issues[16];u8 count;} NemesisValidationReport;
NemesisStatus NemesisValidator_Validate(const NemesisTeam*,const NemesisResolvedArchetype*,const NemesisDataProvider*,NemesisValidationReport*);
NemesisStatus NemesisValidator_ValidateContext(const NemesisTeam*,const NemesisResolvedArchetype*,const NemesisTrainerConfig*,const NemesisDataProvider*,NemesisValidationReport*);
#endif
