#ifndef NEMESIS_ROLES_H
#define NEMESIS_ROLES_H
#include "nemesis_archetypes.h"
u16 NemesisRoles_FeaturesOfSet(const NemesisSet*,const NemesisDataProvider*);
u32 NemesisRoles_RolesOfSet(const NemesisSet*,const NemesisDataProvider*);
u8 NemesisRoles_DamageKind(const NemesisSet*,const NemesisDataProvider*);
const char *NemesisRoles_Label(u8);
#endif
