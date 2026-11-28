#ifndef NEMESIS_V17_H
#define NEMESIS_V17_H
#include "legacy/nemesis_builder.h"
#include "legacy/nemesis_validator.h"
#include "adaptive/nemesis_v16.h"
/* Host maps native trainer, badge/progression and world to policy. Level/count
   are authored bounds, NEVER derived from player's strongest mon. */
#define N17_CAP 64u
#define N17_ALL_TYPES ((1u<<18)-1u)
typedef struct {u8 size,level,badges,difficulty,off_theme_cap,family_cap,power_cap,allow_exception,item_cap,iv_cap;u16 ev_cap,total_power;u32 theme_mask;u8 style; } N17Policy;
/* Species metadata is resolved for this specific context, including branching,
   trade/stone, regional forms and story locks. No invented evolution levels. */
typedef struct {u16 family;u8 power,obsolete,evolution_exception,theme_override;} N17Meta;
typedef bool (*N17Describe)(void*,const NemesisSet*,const NemesisTrainerConfig*,const N17Policy*,N17Meta*);
typedef struct {NemesisSet set;N17Meta meta;u32 roles,coverage;u8 thematic;} N17Option;
typedef struct {N17Option options[N17_CAP];u8 count;} N17Workspace;
/* Fixed theme, no secret player data. Host controls progression and special cases. */
bool N17_ProposePolicy(u8 trainer_class,u8 badges,u8 difficulty,u8 level,u8 size,u32 theme,u8 style,N17Policy *out);
bool N17_PolicyValid(const N17Policy *p);
bool N17_Prepare(const N16World *world,const NemesisTrainerConfig *cfg,const N17Policy *policy,const NemesisDataProvider *db,N17Describe describe,void *ctx,N17Workspace *ws);
bool N17_Select(const N17Workspace *ws,const N17Policy *policy,u32 seed,NemesisTeam *out);
bool N17_Build(const N16World *world,const N16Config *config,const N17Policy *policy,const NemesisDataProvider *db,N17Describe describe,void *ctx,N17Workspace *ws,NemesisTeam *out);
bool N17_GenerateAndApply(const N16World *world,const N16Config *config,const N17Policy *policy,const NemesisDataProvider *db,N17Describe describe,void *ctx,N17Workspace *ws,const N16Transaction *tx,NemesisTeam *out);
/* Maps recovered legacy trainer classes to adaptive decision profiles. */
N15Profile N17_TacticalProfile(u8 trainer_class,u8 style,u8 difficulty);
#endif
