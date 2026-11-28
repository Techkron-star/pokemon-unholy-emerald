#ifndef NEMESIS_TACTICS_H
#define NEMESIS_TACTICS_H
#include "nemesis_planner.h"
#define NEMESIS_ACTION_MOVE 0u
#define NEMESIS_ACTION_SWITCH 1u
#define NEMESIS_ACTION_PASS 2u
#define NEMESIS_ACTION_NONE 255u
/* target is opponent slot; recipient is own slot for Baton Pass/pivot (or 255).
 * The host must resolve normal battle mechanics, not directly transfer stats. */
typedef struct {u8 kind,slot,target;s8 priority;u8 recipient;} NemesisAction;
typedef struct {u8 default_plan,aggression,primary_win_condition;u16 required_features;u32 preferred_roles;s16 w_damage,w_ko,w_setup,w_recovery,w_status,w_pivot,w_plan,w_survival,w_preserve,w_stamina_save,w_hazard,w_screen,w_weather,w_trap,w_baton;u8 max_move_evals,max_switch_evals,max_plan_evals,difficulty;} NemesisTacticsConfig;
/* Optional host estimators. Damage is percent of target max HP, 0..200.
 * Incoming estimates must use observed/public data only. Legal action checks
 * may reject candidates for extra rules not represented in masks. */
typedef struct {void*userdata;u8 (*damage_pct)(void*,const NemesisBattleSnapshot*,u8,u8);u8 (*incoming_pct)(void*,const NemesisBattleSnapshot*,u8);bool (*action_legal)(void*,const NemesisBattleSnapshot*,const NemesisAction*);} NemesisBattleEvaluator;
typedef struct {u32 rng_seed;u16 turn;NemesisPlan plan;NemesisTacticsConfig cfg;u32 evals_used,fallbacks;u16 total_turns;NemesisAction last_action;u8 diagnostics,wins,losses;bool turn_seen;u8 previous_active,consecutive_switches;NemesisBattleEvaluator evaluator;} NemesisTacticsState;
void NemesisTactics_InitState(NemesisTacticsState*,u32);
void NemesisTactics_ConfigFromArchetype(NemesisTacticsConfig*,const NemesisResolvedArchetype*,u8);
NemesisStatus NemesisTactics_AttachPlan(NemesisTacticsState*,const NemesisTeam*,const NemesisResolvedArchetype*,const NemesisDataProvider*);
NemesisStatus NemesisTactics_ChooseAction(const NemesisBattleSnapshot*,NemesisTacticsState*,const NemesisDataProvider*,NemesisAction*);
void NemesisTactics_NotifyFaint(NemesisTacticsState*,u8);
#endif
