#include "nemesis_v16.h"
#include <string.h>
#include <limits.h>
static uint16_t sat(uint16_t a,unsigned b){unsigned n=(unsigned)a+b;return (uint16_t)(n>UINT16_MAX?UINT16_MAX:n);}
static uint8_t pct(unsigned x){return (uint8_t)(x>100u?100u:x);}
static uint16_t decay(uint16_t x){return (uint16_t)((unsigned)x*3u/4u);}
void N16_ThreatInit(N16Threat *t,uint16_t turn){if(t){memset(t,0,sizeof(*t));t->turn=turn;}}
bool N16_Advance(N16Threat *t,uint16_t turn){
 unsigned d,i,j;if(!t||turn<t->turn)return false;d=(unsigned)turn-t->turn;if(d>40u)d=40u;
 while(d--){for(i=0;i<N14_TEAM;i++){N16ThreatMon *m=&t->mon[i];m->damage=decay(m->damage);m->healing=decay(m->healing);m->support=decay(m->support);m->control=decay(m->control);m->kos=decay(m->kos);for(j=0;j<N16_HISTORY;j++){m->move[j].uses=decay(m->move[j].uses);m->move[j].impact=decay(m->move[j].impact);}}}t->turn=turn;return true;
}
static bool event_valid(const N16Threat *t,const N16Event *e){return t&&e&&e->slot<N14_TEAM&&e->seq>t->last_seq&&e->turn>=t->turn&&e->move&& (e->kind==N14_ATTACK||e->kind==N14_RECOVER||e->kind==N14_SETUP||e->kind==N14_OTHER)&&e->damage<=200u&&e->healing<=200u&&e->support<=100u&&e->control<=100u&&e->kos<=2u;}
bool N16_Record(N16Threat *t,const N16Event *e){
 N16ThreatMon *m;unsigned i,best=0,impact;N16MoveHistory *h;
 if(!event_valid(t,e)||!N16_Advance(t,e->turn))return false;
 t->last_seq=e->seq;m=&t->mon[e->slot];m->damage=sat(m->damage,e->damage);m->healing=sat(m->healing,e->healing);m->support=sat(m->support,e->support);m->control=sat(m->control,e->control);m->kos=sat(m->kos,(unsigned)e->kos*100u);
 for(i=0;i<N16_HISTORY;i++){if(m->move[i].id==e->move){best=i;break;}if(!m->move[i].id){best=i;break;}if(m->move[i].uses<m->move[best].uses||(m->move[i].uses==m->move[best].uses&&m->move[i].last<m->move[best].last))best=i;}
 h=&m->move[best];if(h->id!=e->move){memset(h,0,sizeof(*h));h->id=e->move;}
 impact=(unsigned)e->damage+e->healing+e->support+e->control+(unsigned)e->kos*30u;h->uses=sat(h->uses,16u);h->impact=sat(h->impact,impact);h->last=e->turn;return true;
}
N16Rating N16_Rate(const N16Threat *t,uint8_t slot){
 N16Rating r={0,0,0,0,0};const N16ThreatMon *m;unsigned i,total=0,best=0,score;
 if(!t||slot>=N14_TEAM)return r;
 m=&t->mon[slot];score=((unsigned)m->damage*5u+(unsigned)m->healing*5u+(unsigned)m->support*3u+(unsigned)m->control*4u+(unsigned)m->kos*2u)/20u;r.score=pct(score);
 for(i=0;i<N16_HISTORY;i++){total+=m->move[i].uses;if(m->move[i].uses>m->move[best].uses||(m->move[i].uses==m->move[best].uses&&m->move[i].impact>m->move[best].impact))best=i;}
 if(total){const N16MoveHistory *h=&m->move[best];r.dominant_move=h->id;r.repeat_share=pct((unsigned)h->uses*100u/total);r.confidence=pct(total*2u);r.move_impact=pct((unsigned)h->impact*16u/h->uses);}
 return r;
}
void N16_Begin(N16Runtime *rt,N15Profile p,uint16_t turn){if(rt){memset(rt,0,sizeof(*rt));N14_Init(&rt->player);N16_ThreatInit(&rt->threat,turn);rt->profile=p;rt->active=true;}}
void N16_End(N16Runtime *rt){if(rt)memset(rt,0,sizeof(*rt));}
bool N16_Observe(N16Runtime *rt,const N16Event *e){
 if(!rt||!rt->active||!event_valid(&rt->threat,e)||!rt->player.mon[e->slot].seen)return false;
 if(!N14_ObserveMove(&rt->player,e->slot,e->move,(N14Kind)e->kind,e->turn))return false;
 return N16_Record(&rt->threat,e);
}
bool N16_See(N16Runtime *rt,uint8_t slot,uint16_t species,uint8_t hp){return rt&&rt->active&&N14_See(&rt->player,slot,species,hp);}
bool N16_Switch(N16Runtime *rt,uint8_t position,uint8_t slot,bool voluntary,uint16_t turn){if(!rt||!rt->active||turn<rt->threat.turn)return false;if(!N14_ObserveSwitch(&rt->player,position,slot,voluntary,turn))return false;return N16_Advance(&rt->threat,turn);}
void N16_LogResolved(N16Runtime *rt,N14Action action){if(rt&&rt->active)N14_Log(&rt->memory,action);}
typedef struct { N16Public pub; N16Forecast fn; void *ctx; } Eval;
static bool adapt(void *ctx,const N15Candidate *a,const N15Candidate *b,uint8_t weight,N15Outcome *out){
 Eval *e=ctx;N16ForecastResult f;unsigned i;int32_t bonus=0,v;memset(&f,0,sizeof(f));
 if(!e->fn(e->ctx,a,b,&e->pub,weight,&f))return false;
 if((unsigned)f.damage[0]+f.damage[1]!=f.base.foe_damage||(unsigned)f.ko[0]+f.ko[1]!=f.base.foe_ko)return false;
 for(i=0;i<2u;i++){const N16Rating *r=&e->pub.threat[i];if(f.damage[i]>100u||f.ko[i]>100u||f.denied[i]>100u||f.focus_damage[i]>f.damage[i]||f.focus_ko[i]>f.ko[i]||(e->pub.slot[i]==N14_NONE&&(f.damage[i]||f.ko[i]||f.denied[i])))return false;
 /* Bound adaptive bias. Targeted damage/KO get a small additional value;
    prevention is only rewarded for effective, feasible counterplay. */
 bonus+=(int32_t)((unsigned)r->score*((unsigned)f.focus_damage[i]+f.focus_ko[i])*weight/50000u);
 bonus+=(int32_t)((unsigned)r->move_impact*r->repeat_share*f.denied[i]*r->confidence/1000000u*weight/100u);
 }
 if(bonus>100)bonus=100;
 *out=f.base;v=(int32_t)out->future+bonus;out->future=(int16_t)(v>INT16_MAX?INT16_MAX:v);return true;
}
bool N16_Choose(N16Runtime *rt,uint16_t turn,const N15Candidates *left,const N15Candidates *right,const bool can_switch[2],N16Forecast forecast,void *ctx,N15Pair *out){
 Eval e;unsigned i;if(!rt||!rt->active||!forecast||!can_switch||!out||!N16_Advance(&rt->threat,turn))return false;
 memset(&e,0,sizeof(e));e.fn=forecast;e.ctx=ctx;rt->player.turn=turn;e.pub.loop=N14_Loop(&rt->memory)?1u:0u;
 for(i=0;i<2u;i++){uint8_t s=rt->player.active[i];e.pub.slot[i]=N14_NONE;if(!N14_Predict(&rt->player,(uint8_t)i,can_switch[i],NULL,&e.pub.prediction[i]))return false;if(s<N14_TEAM&&rt->player.mon[s].seen&&rt->player.mon[s].hp){e.pub.slot[i]=s;e.pub.threat[i]=N16_Rate(&rt->threat,s);}}
 return N15_Choose(left,right,&rt->profile,adapt,&e,out);
}
static bool valid_cfg(const N16Config *c){return c&&c->difficulty<=100u&&c->format<=1u&&c->profile!=N16_NO_PROFILE;}
static bool valid_world(const N16World *w){return w&&w->world.difficulty<=100u&&w->species_count>0u&&w->species_count<=N16_SPECIES_CAP&&w->item_count<=N16_ITEMS_CAP;}
bool N16_BuildConfig(const N16World *w,uint16_t trainer,uint16_t profile,uint8_t format,N16Config *out){N16Config c;if(!out||!valid_world(w))return false;c=w->world;c.trainer=trainer;c.profile=w->forced_profile==N16_NO_PROFILE?profile:w->forced_profile;c.format=format;c.archetype=w->forced_archetype;if(!valid_cfg(&c))return false;*out=c;return true;}
bool N16_AllowedSpecies(const N16World *w,uint16_t id){unsigned i;if(!valid_world(w)||!id)return false;for(i=0;i<w->species_count;i++)if(w->species[i]==id)return true;return false;}
bool N16_AllowedItem(const N16World *w,uint16_t id){unsigned i;if(!valid_world(w))return false;if(!id)return true;for(i=0;i<w->item_count;i++)if(w->items[i]==id)return true;return false;}
bool N16_ValidatePool(const N16World *w,const uint16_t *species,const uint16_t *items,uint8_t count){unsigned i;if(!species||!items||!count||count>N14_TEAM)return false;for(i=0;i<count;i++)if(!N16_AllowedSpecies(w,species[i])||!N16_AllowedItem(w,items[i]))return false;return true;}
static void put16(uint8_t *b,uint16_t v){b[0]=(uint8_t)v;b[1]=(uint8_t)(v>>8);}
static uint16_t get16(const uint8_t *b){return (uint16_t)((uint16_t)b[0]|((uint16_t)b[1]<<8));}
static void put32(uint8_t *b,uint32_t v){unsigned i;for(i=0;i<4u;i++)b[i]=(uint8_t)(v>>(8u*i));}
static uint32_t get32(const uint8_t *b){unsigned i;uint32_t v=0;for(i=0;i<4u;i++)v|=(uint32_t)b[i]<<(8u*i);return v;}
static uint32_t hash(const uint8_t *b,unsigned n){uint32_t h=2166136261u;unsigned i;for(i=0;i<n;i++){h^=b[i];h*=16777619u;}return h;}
bool N16_Serialise(const N16Config *c,uint8_t *b,uint32_t size){if(!valid_cfg(c)||!b||size<N16_WIRE_SIZE)return false;memset(b,0,N16_WIRE_SIZE);memcpy(b,"N16C",4);b[4]=1;put32(b+6,c->seed);put16(b+10,c->trainer);put16(b+12,c->profile);put16(b+14,c->progress);put16(b+16,c->rebirth);put16(b+18,c->encounter);put16(b+20,c->mutagen);b[22]=c->difficulty;b[23]=c->format;b[24]=c->entropy;b[25]=c->hostility;b[26]=c->rules;b[27]=c->archetype;put32(b+30,hash(b,30u));return true;}
bool N16_Deserialise(const uint8_t *b,uint32_t size,N16Config *c){N16Config v;if(!b||!c||size!=N16_WIRE_SIZE||memcmp(b,"N16C",4)||b[4]!=1u||b[5]||b[28]||b[29]||get32(b+30)!=hash(b,30u))return false;memset(&v,0,sizeof(v));v.seed=get32(b+6);v.trainer=get16(b+10);v.profile=get16(b+12);v.progress=get16(b+14);v.rebirth=get16(b+16);v.encounter=get16(b+18);v.mutagen=get16(b+20);v.difficulty=b[22];v.format=b[23];v.entropy=b[24];v.hostility=b[25];v.rules=b[26];v.archetype=b[27];if(!valid_cfg(&v))return false;*c=v;return true;}
bool N16_ApplyTeam(const N16Transaction *tx,const void *const sets[],uint8_t count){unsigned i;if(!tx||!sets||!count||count>N14_TEAM||!tx->begin||!tx->stage||!tx->commit||!tx->abort)return false;for(i=0;i<count;i++)if(!sets[i])return false;if(!tx->begin(tx->ctx,count))return false;for(i=0;i<count;i++)if(!tx->stage(tx->ctx,(uint8_t)i,sets[i])){tx->abort(tx->ctx);return false;}if(!tx->commit(tx->ctx)){tx->abort(tx->ctx);return false;}return true;}
