#ifndef NEMESIS_PLANNER_H
#define NEMESIS_PLANNER_H
#include "nemesis_archetypes.h"
#define NEMESIS_VOL_TAUNT 1u
#define NEMESIS_VOL_ENCORE 2u
#define NEMESIS_VOL_SUBSTITUTE 4u
#define NEMESIS_VOL_LEECHSEED 8u
#define NEMESIS_VOL_MEANLOOK 16u
#define NEMESIS_VOL_CONFUSED 32u
#define NEMESIS_VOL_RECHARGE 64u
#define NEMESIS_NO_SLOT 255u
typedef enum {NEMESIS_BOOST_ATK,NEMESIS_BOOST_DEF,NEMESIS_BOOST_SPA,NEMESIS_BOOST_SPD,NEMESIS_BOOST_SPE,NEMESIS_BOOST_ACC,NEMESIS_BOOST_EVA,NEMESIS_BOOST_COUNT} NemesisBoostIndex;
typedef struct {u16 species_id;u8 form,hp_percent,status;s8 boosts[7];u16 moves_revealed[4];u8 moves_revealed_count,item_revealed;u16 item_id;u8 volatile_flags,perish_counter,is_active;u8 level;u16 hp,max_hp;u16 ability_id;u8 pp[4];} NemesisBattleMon;
/* The host supplies all our own moves in slot order and only observed opponent data.
 * Legal masks are mandatory and authoritative, including PP, locks, recharge, traps,
 * targets, custom effects and stamina. No assumptions about engine PASS semantics. */
typedef struct {NemesisBattleMon ours[6];u8 our_count,our_active;NemesisBattleMon theirs[6];u8 their_count,their_active;u8 weather,weather_turns,reflect_turns_ours,light_screen_turns_ours,reflect_turns_theirs,light_screen_turns_theirs,tailwind_turns_ours,tailwind_turns_theirs,trick_room_turns;u8 our_hazards[4],their_hazards[4];u8 our_stamina[6],our_max_stamina[6],our_stamina_regen[6];u16 turn;u8 format;u8 legality_known,legal_moves,legal_switches,legal_pass,legal_recipients;u8 opponent_trapped,opponent_hp_exact_known;u8 our_hazards_present;u8 opponent_recharging;u8 protect_chain;} NemesisBattleSnapshot;
typedef enum {NEMESIS_PLAN_GENERIC,NEMESIS_PLAN_BATON_PASS,NEMESIS_PLAN_FEAR,NEMESIS_PLAN_PERISH_TRAP,NEMESIS_PLAN_DUAL_SCREENS,NEMESIS_PLAN_HAZARD_STACK,NEMESIS_PLAN_WEATHER_SWEEP,NEMESIS_PLAN_STALL,NEMESIS_PLAN_TRICK_ROOM} NemesisPlanKind;
typedef enum {NEMESIS_PHASE_IDLE,NEMESIS_PHASE_SETUP,NEMESIS_PHASE_TRANSFER,NEMESIS_PHASE_SWEEP,NEMESIS_PHASE_STALL,NEMESIS_PHASE_TRAP,NEMESIS_PHASE_FINISH,NEMESIS_PHASE_ABORT} NemesisPlanPhase;
typedef struct {u8 kind,phase,prev_phase,essential_slot,receiver_slot,trap_slot,screen_slot,hazard_slot,weather_slot,fear_slot,turns_in_phase,flags;u16 phase_seed;u8 weather,boost_kind,transfer_observed;} NemesisPlan;
#define NEMESIS_PLAN_ESSENTIAL_LOST 4u
bool NemesisPlanner_SnapshotValid(const NemesisBattleSnapshot*);
NemesisStatus NemesisPlanner_Init(NemesisPlan*,const NemesisTeam*,const NemesisResolvedArchetype*,u32,const NemesisDataProvider*);
NemesisStatus NemesisPlanner_Update(NemesisPlan*,const NemesisBattleSnapshot*,const NemesisDataProvider*);
const char *NemesisPlanner_PlanName(u8);
const char *NemesisPlanner_PhaseName(u8);
#endif
