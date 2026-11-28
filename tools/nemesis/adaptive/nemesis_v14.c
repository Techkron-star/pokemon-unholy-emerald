#include "nemesis_v14.h"
#include <string.h>
#include <limits.h>
static uint16_t inc16(uint16_t x) { return x == UINT16_MAX ? x : (uint16_t)(x + 1u); }
static uint8_t inc8(uint8_t x) { return x == UINT8_MAX ? x : (uint8_t)(x + 1u); }
static bool seen(const N14Model *m, uint8_t s) { return m && s < N14_TEAM && m->mon[s].seen != 0u; }
void N14_Init(N14Model *m) { if(m) { memset(m,0,sizeof(*m)); m->active[0]=N14_NONE; m->active[1]=N14_NONE; } }
bool N14_See(N14Model *m,uint8_t s,uint16_t species,uint8_t hp) {
 if(!m || s>=N14_TEAM || !species || hp>100u) return false;
 m->mon[s].seen=1; m->mon[s].species=species; m->mon[s].hp=hp; return true;
}
bool N14_ObserveMove(N14Model *m,uint8_t s,uint16_t move,N14Kind kind,uint16_t turn) {
 uint8_t i; N14SeenMon *p;
 if(!seen(m,s)||!move||(kind!=N14_ATTACK && kind!=N14_SETUP && kind!=N14_RECOVER && kind!=N14_OTHER)) return false;
 p=&m->mon[s];
 for(i=0;i<p->count;i++) if(p->moves[i].id==move) break;
 if(i==p->count && i<N14_MOVES) { p->count++; p->moves[i].id=move; }
 /* A fifth observed move (e.g. copied) updates tendencies, not the four remembered IDs. */
 if(i<N14_MOVES) { p->moves[i].uses=inc16(p->moves[i].uses); p->moves[i].last_turn=turn; p->moves[i].kind=(uint8_t)kind; }
 m->actions[kind]=inc16(m->actions[kind]); m->turn=turn; return true;
}
bool N14_ObserveSwitch(N14Model *m,uint8_t position,uint8_t s,bool voluntary,uint16_t turn) {
 if(!seen(m,s)||position>=2u||m->mon[s].hp==0u||m->active[1u-position]==s) return false;
 if(voluntary && m->active[position]!=s) m->actions[N14_SWITCH]=inc16(m->actions[N14_SWITCH]);
 m->active[position]=s; m->turn=turn; return true;
}
bool N14_ObserveItem(N14Model *m,uint8_t s,uint16_t item) { if(!seen(m,s)) return false; m->mon[s].item=item; m->mon[s].item_known=1; return true; }
bool N14_ObserveStatus(N14Model *m,uint8_t s,uint8_t status) { if(!seen(m,s)) return false; m->mon[s].status=status; return true; }
bool N14_Predict(const N14Model *m,uint8_t pos,bool can_switch,const int16_t matchup[N14_TEAM],N14Prediction *out) {
 uint32_t w[N14_ACTIONS]={40,15,10,10,10,15}, rem[N14_ACTIONS],sum=0,observations=0,best_move=0;
 uint8_t i,left=100,slot; int32_t best_switch=INT32_MIN; const N14SeenMon *p;
 if(!m||!out||pos>=2u) return false;
 memset(out,0,sizeof(*out)); out->switch_slot=N14_NONE; slot=m->active[pos];
 if(!seen(m,slot)||m->mon[slot].hp==0u) { out->probability[N14_UNKNOWN]=100; return true; }
 p=&m->mon[slot];
 for(i=0;i<N14_ACTIONS;i++) { observations+=m->actions[i]; w[i]+=(uint32_t)(m->actions[i]>30u?30u:m->actions[i])*4u; }
 for(i=0;i<p->count;i++) { const N14SeenMove *mv=&p->moves[i]; uint32_t score=(uint32_t)(mv->uses>100u?100u:mv->uses)*4u; uint16_t age=(uint16_t)(m->turn-mv->last_turn); if(age<5u) score+=5u-age; if(score>best_move) { best_move=score; out->move_id=mv->id; } }
 if(p->hp<30u) { w[N14_SWITCH]+=20u; w[N14_RECOVER]+=15u; }
 if(can_switch) for(i=0;i<N14_TEAM;i++) { int32_t score; if(!seen(m,i)||!m->mon[i].hp||i==m->active[0]||i==m->active[1]) continue; score=m->mon[i].hp+(matchup?matchup[i]:0); if(score>best_switch) { best_switch=score; out->switch_slot=i; } }
 if(!can_switch) w[N14_SWITCH]=0; /* unknown bench remains possible when switching is legal */
 for(i=0;i<N14_ACTIONS;i++) sum+=w[i];
 for(i=0;i<N14_ACTIONS;i++) { out->probability[i]=(uint8_t)(w[i]*100u/sum); rem[i]=w[i]*100u%sum; left=(uint8_t)(left-out->probability[i]); }
 while(left) { uint8_t best=0; for(i=1;i<N14_ACTIONS;i++) if(rem[i]>rem[best]) best=i; out->probability[best]++; rem[best]=0; left--; }
 out->confidence=(uint8_t)(20u+(observations>12u?12u:observations)*4u+(uint32_t)p->count*5u);
 if(out->confidence>85u) out->confidence=85u;
 return true;
}
void N14_Log(N14Memory *m,N14Action a) { if(m) { m->log[m->head]=a; m->head=(uint8_t)((m->head+1u)%N14_LOG); if(m->count<N14_LOG) m->count++; } }
static bool same(N14Action a,N14Action b) { return a.move==b.move&&a.state==b.state&&a.actor==b.actor&&a.target==b.target&&a.kind==b.kind; }
bool N14_Loop(const N14Memory *m) { N14Action a,b,c,d; uint8_t h; if(!m||m->count<4u) return false; h=m->head; a=m->log[(h+N14_LOG-4u)%N14_LOG]; b=m->log[(h+N14_LOG-3u)%N14_LOG]; c=m->log[(h+N14_LOG-2u)%N14_LOG]; d=m->log[(h+N14_LOG-1u)%N14_LOG]; return !a.progressed&&!b.progressed&&!c.progressed&&!d.progressed&&same(a,c)&&same(b,d); }
void N14_PlanResult(N14Memory *m,uint8_t plan,bool success) { if(!m||plan>=16u)return; m->attempts[plan]=inc8(m->attempts[plan]); if(success) { if(m->failures[plan]) m->failures[plan]--; } else m->failures[plan]=inc8(m->failures[plan]); }
uint8_t N14_PlanPenalty(const N14Memory *m,uint8_t plan) { if(!m||plan>=16u)return 0; return (uint8_t)((m->failures[plan]>5u?5u:m->failures[plan])*8u); }
uint16_t N14_StagePermille(int8_t s) { int32_t n=s; if(n>6)n=6; if(n< -6)n=-6; return (uint16_t)(n>=0?(2+n)*500:2000/(2-n)); }
/* Exact marginalization for independent damage and attack order, O(16).
   Weight per attack = 1600; total joint/order weight = 256000000.
   Host handles dependent effects, recoil, multi-hit, and healing separately. */
bool N14_Assess(const N14Duel *d,N14Risk *out) {
 uint8_t i; uint32_t out_ko=0,out_end_ko=0,in_alive=0,in_end_alive=0;
 uint32_t wfirst,wsecond,enemy_res_ko,self_res_alive; uint64_t out_damage=0,ko,survive,damage;
 const uint32_t W=1600u; const uint64_t denom=256000000u;
 if(!d||!out||!d->hp||!d->enemy_hp||d->first_probability>100u||d->outgoing.accuracy>100u||d->incoming.accuracy>100u) return false;
 memset(out,0,sizeof(*out));
 for(i=0;i<=N14_ROLLS;i++) {
  uint32_t a=i==N14_ROLLS?0u:d->outgoing.roll[i], b=i==N14_ROLLS?0u:d->incoming.roll[i];
  uint32_t wa=i==N14_ROLLS?16u*(100u-d->outgoing.accuracy):d->outgoing.accuracy;
  uint32_t wb=i==N14_ROLLS?16u*(100u-d->incoming.accuracy):d->incoming.accuracy;
  if(a>=d->enemy_hp) out_ko+=wa;
  if(a+d->enemy_residual>=d->enemy_hp) out_end_ko+=wa;
  if(b<d->hp) in_alive+=wb;
  if(b+d->residual<d->hp) in_end_alive+=wb;
  out_damage+=(uint64_t)wa*(a>d->enemy_hp?d->enemy_hp:a);
 }
 wfirst=d->first_probability; wsecond=100u-wfirst;
 enemy_res_ko=d->enemy_residual>=d->enemy_hp?W:0u;
 self_res_alive=d->residual<d->hp?W:0u;
 ko=(uint64_t)wfirst*W*out_end_ko+(uint64_t)wsecond*(in_alive*out_end_ko+(W-in_alive)*enemy_res_ko);
 survive=(uint64_t)wfirst*(out_ko*self_res_alive+(W-out_ko)*in_end_alive)+(uint64_t)wsecond*W*in_end_alive;
 damage=out_damage*((uint64_t)wfirst*W+(uint64_t)wsecond*in_alive);
 out->ko_probability=(uint8_t)(ko*100u/denom); out->survival_probability=(uint8_t)(survive*100u/denom); out->expected_damage=(uint16_t)(damage/denom); out->score=(int16_t)((int32_t)out->ko_probability+(int32_t)out->survival_probability-100); return true;
}
int N14_ChooseSacrifice(const N14Sacrifice *mons,uint8_t count,int16_t benefit) { uint8_t i; int best=-1; int32_t bestnet=0; if(!mons||count>N14_TEAM||benefit<=0)return -1; for(i=0;i<count;i++){ int32_t net; if(!mons[i].legal||mons[i].essential||!mons[i].hp||mons[i].future_value<0)continue; net=(int32_t)benefit-mons[i].future_value; if(net>bestnet){bestnet=net;best=i;} } return best; }
bool N14_BestChain(const N14Move *moves,uint8_t count,uint8_t target,uint8_t stamina,uint8_t reserve,bool unlimited,int32_t single_score,N14EvalPair eval,void *ctx,N14Chain *out) {
 uint8_t i,j; if(!out)return false; memset(out,0,sizeof(*out)); out->first=N14_NONE; out->second=N14_NONE;
 if(!moves||!eval||count>N14_MOVES||target==N14_NONE)return false;
 out->score=single_score;
 for(i=0;i<count;i++)for(j=0;j<count;j++){ N14ChainEval e={0,0,0,0}; uint16_t cost; if(!moves[i].move_id||!moves[j].move_id)continue; /* same slot allowed only if host confirms */
  if(!eval(ctx,moves[i].slot,moves[j].slot,target,&e)||!e.legal)continue;
  cost=(uint16_t)((uint16_t)e.cost_first+e.cost_second); if(cost>UINT8_MAX)continue;
  if(!unlimited && (cost>stamina || (uint16_t)(stamina-cost)<reserve))continue;
  if(e.score>out->score){out->first=moves[i].slot;out->second=moves[j].slot;out->target=target;out->cost=(uint8_t)cost;out->score=e.score;out->feasible=1;}
 }
 return out->feasible!=0u;
}
bool N14_ContinueChain(uint32_t original,uint32_t current,bool alive,bool legal,uint8_t stamina,uint8_t cost,bool unlimited) { return original!=0u&&original==current&&alive&&legal&&(unlimited||stamina>=cost); }
bool N14_StaminaTurn(uint8_t current,uint8_t max,uint8_t regen,uint8_t cost,uint8_t *after){uint16_t next;if(!after)return false;if(!max){*after=current;return true;}if(current>max||current<cost)return false;next=(uint16_t)((uint16_t)(current-cost)+regen);*after=(uint8_t)(next>max?max:next);return true;}
