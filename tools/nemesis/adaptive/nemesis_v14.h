#ifndef NEMESIS_V14_H
#define NEMESIS_V14_H
#include <stdint.h>
#include <stdbool.h>
#define N14_TEAM 6u
#define N14_MOVES 4u
#define N14_NONE 255u
#define N14_LOG 12u
#define N14_ACTIONS 6u
#define N14_ROLLS 16u
/* Independent adapter contract. Public observations only on opposing side. */
typedef enum { N14_ATTACK, N14_SWITCH, N14_SETUP, N14_RECOVER, N14_OTHER, N14_UNKNOWN } N14Kind;
typedef struct { uint16_t id, uses, last_turn; uint8_t kind; } N14SeenMove;
typedef struct { uint16_t species, item; uint8_t seen, hp, status, item_known, count; N14SeenMove moves[N14_MOVES]; } N14SeenMon;
typedef struct { N14SeenMon mon[N14_TEAM]; uint16_t turn, actions[N14_ACTIONS]; uint8_t active[2]; } N14Model;
typedef struct { uint8_t probability[N14_ACTIONS], confidence, switch_slot; uint16_t move_id; } N14Prediction;
void N14_Init(N14Model *m);
bool N14_See(N14Model *m, uint8_t slot, uint16_t species, uint8_t hp);
bool N14_ObserveMove(N14Model *m, uint8_t slot, uint16_t move, N14Kind kind, uint16_t turn);
bool N14_ObserveSwitch(N14Model *m, uint8_t position, uint8_t slot, bool voluntary, uint16_t turn);
bool N14_ObserveItem(N14Model *m, uint8_t slot, uint16_t item);
bool N14_ObserveStatus(N14Model *m, uint8_t slot, uint8_t status);
bool N14_Predict(const N14Model *m, uint8_t position, bool can_switch, const int16_t matchup[N14_TEAM], N14Prediction *out);
/* Record concrete actions, including state progress. A switch is distinct by target. */
typedef struct { uint16_t move, state; uint8_t actor, target, kind, progressed; } N14Action;
typedef struct { N14Action log[N14_LOG]; uint8_t head, count, attempts[16], failures[16]; } N14Memory;
void N14_Log(N14Memory *m, N14Action action);
bool N14_Loop(const N14Memory *m);
void N14_PlanResult(N14Memory *m, uint8_t plan, bool success);
uint8_t N14_PlanPenalty(const N14Memory *m, uint8_t plan);
/* Damage is HP units, not percentages. Host supplies 16 equally likely damage rolls
   conditional on hit, plus accuracy. Host resolves priority/speed/ties and rules. */
typedef struct { uint16_t roll[N14_ROLLS]; uint8_t accuracy; } N14Damage;
typedef struct { uint16_t expected_damage; uint8_t ko_probability, survival_probability; int16_t score; } N14Risk;
typedef struct { uint16_t hp, enemy_hp, residual, enemy_residual; uint8_t first_probability; N14Damage outgoing, incoming; } N14Duel;
bool N14_Assess(const N14Duel *d, N14Risk *out);
/* Signed stage ratio, for adapter use only; host damage calculator is authoritative. */
uint16_t N14_StagePermille(int8_t stage);
typedef struct { uint16_t hp; int16_t future_value; uint8_t legal, essential; } N14Sacrifice;
int N14_ChooseSacrifice(const N14Sacrifice *mons, uint8_t count, int16_t benefit);
/* Chain candidates are ordered pairs, executed within ONE turn. Host checks PP,
   status, field/support exclusion, target validity, and real per-pair stamina cost.
   Evaluation must include KO cancellation and never redirect to replacement. */
typedef struct { uint16_t move_id; uint8_t slot; } N14Move;
typedef struct { uint8_t legal, cost_first, cost_second; int32_t score; } N14ChainEval;
typedef bool (*N14EvalPair)(void *ctx, uint8_t first_slot, uint8_t second_slot, uint8_t target, N14ChainEval *out);
typedef struct { uint8_t first, second, target, cost, feasible; int32_t score; } N14Chain;
bool N14_BestChain(const N14Move *moves, uint8_t count, uint8_t target, uint8_t stamina, uint8_t reserve, bool unlimited, int32_t single_score, N14EvalPair eval, void *ctx, N14Chain *out);
/* Execution guard: call after first attack resolves, with stable occupant tokens
   (not species IDs). Host revalidates all legality and actual stamina. */
bool N14_ContinueChain(uint32_t original_target, uint32_t current_target, bool target_alive, bool still_legal, uint8_t stamina, uint8_t cost, bool unlimited);
bool N14_StaminaTurn(uint8_t current, uint8_t max, uint8_t regen, uint8_t cost, uint8_t *after);
#endif
