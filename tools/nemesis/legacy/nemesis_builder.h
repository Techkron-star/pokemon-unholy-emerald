#ifndef NEMESIS_BUILDER_H
#define NEMESIS_BUILDER_H
#include "nemesis_archetypes.h"
typedef struct {const u16 *species_ids;u16 species_count;} NemesisCandidatePool;
typedef struct {NemesisTeam team;NemesisResolvedArchetype archetype;u8 archetype_id,status,fallback_reason;u32 derived_seeds[9];} NemesisBuildResult;
NemesisStatus NemesisBuilder_Build(const NemesisTrainerConfig*,const NemesisProfileRegistry*,const NemesisDataProvider*,const NemesisCandidatePool*,NemesisBuildResult*);
NemesisStatus NemesisBuilder_BuildForArchetype(const NemesisTrainerConfig*,const NemesisProfileRegistry*,const NemesisDataProvider*,const NemesisCandidatePool*,u8,NemesisBuildResult*);
#endif
