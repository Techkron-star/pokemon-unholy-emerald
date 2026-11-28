#ifndef NEMESIS_V16_H
#define NEMESIS_V16_H
#include "nemesis_v15.h"
#define N16_HISTORY 8u
#define N16_SPECIES_CAP 64u
#define N16_ITEMS_CAP 32u
#define N16_WIRE_SIZE 34u
#define N16_NO_PROFILE UINT16_MAX
/* Public, resolved impact only. Values are actual useful HP percentage points
   (sum across recipients, capped at 200 per event), not raw damage/overheal. */
typedef struct {
    uint32_t seq; uint16_t turn, move;
    uint8_t slot, kind, damage, healing, support, control, kos;
} N16Event;
typedef struct { uint16_t id, last; uint16_t uses, impact; } N16MoveHistory;
typedef struct { uint16_t damage, healing, support, control, kos; N16MoveHistory move[N16_HISTORY]; } N16ThreatMon;
typedef struct { N16ThreatMon mon[N14_TEAM]; uint32_t last_seq; uint16_t turn; } N16Threat;
typedef struct { uint8_t score, confidence, repeat_share, move_impact; uint16_t dominant_move; } N16Rating;
void N16_ThreatInit(N16Threat *t,uint16_t turn);
bool N16_Advance(N16Threat *t,uint16_t turn);
bool N16_Record(N16Threat *t,const N16Event *e);
N16Rating N16_Rate(const N16Threat *t,uint8_t slot);
/* Position-indexed public context. Threat for a reserve is not a legal target. */
typedef struct { N14Prediction prediction[2]; N16Rating threat[2]; uint8_t slot[2]; uint8_t loop; } N16Public;
typedef struct { N15Outcome base; uint8_t damage[2], ko[2], denied[2], focus_damage[2], focus_ko[2]; } N16ForecastResult;
/* damage/ko: total per enemy position including replacements. focus_damage/ko:
   portion attributable to the ORIGINAL publicly observed occupant, not a replacement.
   denied: probability-weighted next-turn impact prevented by a legal counter,
   e.g. Disable, Taunt, immunity pivot. Exclude KO and effects already counted
   in base.control/future. Must not consult hidden player information. */
typedef bool (*N16Forecast)(void *ctx,const N15Candidate *a,const N15Candidate *b,const N16Public *pub,uint8_t prediction_weight,N16ForecastResult *out);
typedef struct { N14Model player; N14Memory memory; N16Threat threat; N15Profile profile; bool active; } N16Runtime;
void N16_Begin(N16Runtime *rt,N15Profile p,uint16_t turn);
void N16_End(N16Runtime *rt);
bool N16_Observe(N16Runtime *rt,const N16Event *e);
bool N16_See(N16Runtime *rt,uint8_t slot,uint16_t species,uint8_t hp);
bool N16_Switch(N16Runtime *rt,uint8_t position,uint8_t slot,bool voluntary,uint16_t turn);
void N16_LogResolved(N16Runtime *rt,N14Action action);
bool N16_Choose(N16Runtime *rt,uint16_t turn,const N15Candidates *left,const N15Candidates *right,const bool can_switch[2],N16Forecast forecast,void *ctx,N15Pair *out);
/* Generation context: explicit fields, no native structure serialization. */
typedef struct { uint32_t seed; uint16_t trainer,profile,progress,rebirth,encounter,mutagen; uint8_t difficulty,format,entropy,hostility,rules,archetype; } N16Config;
typedef struct { N16Config world; uint16_t species[N16_SPECIES_CAP],items[N16_ITEMS_CAP]; uint16_t forced_profile; uint8_t species_count,item_count,forced_archetype; } N16World;
bool N16_BuildConfig(const N16World *w,uint16_t trainer,uint16_t profile,uint8_t format,N16Config *out);
bool N16_AllowedSpecies(const N16World *w,uint16_t id);
bool N16_AllowedItem(const N16World *w,uint16_t id);
bool N16_ValidatePool(const N16World *w,const uint16_t *species,const uint16_t *items,uint8_t count);
bool N16_Serialise(const N16Config *cfg,uint8_t *buf,uint32_t size);
bool N16_Deserialise(const uint8_t *buf,uint32_t size,N16Config *cfg);
/* Host staging MUST be isolated from live party until atomic commit. */
typedef struct { void *ctx; bool (*begin)(void *,uint8_t); bool (*stage)(void *,uint8_t,const void *); bool (*commit)(void *); void (*abort)(void *); } N16Transaction;
bool N16_ApplyTeam(const N16Transaction *tx,const void *const sets[],uint8_t count);
#endif
