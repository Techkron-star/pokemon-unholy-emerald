#include "nemesis_v16.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static N16Event event(uint32_t seq,uint16_t turn,uint8_t slot,uint16_t move,uint8_t damage,uint8_t healing){N16Event e={0};e.seq=seq;e.turn=turn;e.slot=slot;e.move=move;e.kind=healing?N14_RECOVER:N14_ATTACK;e.damage=damage;e.healing=healing;return e;}
static N15Candidate candidate(uint16_t move,uint8_t actor,uint8_t mask){N15Candidate a={0};a.move=move;a.actor=actor;a.target_mask=mask;a.kind=N15_MOVE;a.legal=1;a.reserve_slot=N14_NONE;return a;}
static bool sim(void *ctx,const N15Candidate *a,const N15Candidate *b,const N16Public *p,uint8_t w,N16ForecastResult *f){
 const N15Candidate *v[2]={a,b};unsigned i;bool disable=*(const bool*)ctx;(void)w;
 memset(f,0,sizeof(*f));f->base.first=a?0:1;
 for(i=0;i<2u;i++)if(v[i]){unsigned k=v[i]->target_mask==4u?0u:1u;if(v[i]->move==999u){if(disable&&p->prediction[k].move_id==300u&&p->threat[k].repeat_share>=60u)f->denied[k]=90;else return false;}else{unsigned n=(unsigned)f->damage[k]+40u;f->damage[k]=(uint8_t)(n>100u?100u:n);}}
 f->focus_damage[0]=f->damage[0];f->focus_damage[1]=f->damage[1];f->base.foe_damage=(uint16_t)((unsigned)f->damage[0]+f->damage[1]);return true;
}
static void threat(void){
 N16Runtime r;N16Event e;N16Rating a,b;N15Profile p=N15_Profile(N15_BOSS,N15_BALANCED,100);N15Candidates left={0},right={0};N15Pair pair;bool sw[2]={false,false},disable=false;unsigned i;
 N16_Begin(&r,p,1);CHECK(N16_See(&r,0,445,100));CHECK(N16_See(&r,1,242,100));CHECK(N16_Switch(&r,0,0,false,1));CHECK(N16_Switch(&r,1,1,false,1));
 for(i=1;i<=3u;i++){e=event(i*2u-1u,(uint16_t)i,0,300,5,0);CHECK(N16_Observe(&r,&e));CHECK(!N16_Observe(&r,&e));e=event(i*2u,(uint16_t)i,1,400,0,70);CHECK(N16_Observe(&r,&e));}
 a=N16_Rate(&r.threat,0);b=N16_Rate(&r.threat,1);CHECK(a.dominant_move==300u&&a.repeat_share==100u&&a.move_impact<10u);CHECK(b.score>a.score&&b.dominant_move==400u);
 left.count=2;left.a[0]=candidate(1,0,4);left.a[1]=candidate(1,0,8);right.count=2;right.a[0]=candidate(2,1,4);right.a[1]=candidate(2,1,8);
 CHECK(N16_Choose(&r,3,&left,&right,sw,sim,&disable,&pair));CHECK(pair.action[0].target_mask==8u&&pair.action[1].target_mask==8u);
 CHECK(N16_Advance(&r.threat,25));CHECK(N16_Rate(&r.threat,1).score==0u);
 N16_End(&r);CHECK(!N16_Observe(&r,&e));CHECK(!N16_Choose(&r,25,&left,&right,sw,sim,&disable,&pair));
 N16_Begin(&r,p,1);CHECK(N16_See(&r,0,445,100));CHECK(N16_Switch(&r,0,0,false,1));
 for(i=1;i<=4u;i++){e=event(i,(uint16_t)i,0,300,95,0);CHECK(N16_Observe(&r,&e));}
 a=N16_Rate(&r.threat,0);CHECK(a.move_impact>=90u&&a.confidence>=65u);left.count=2;left.a[0]=candidate(1,0,4);left.a[1]=candidate(999,0,4);disable=true;
 CHECK(N16_Choose(&r,4,&left,NULL,sw,sim,&disable,&pair));CHECK(pair.action[0].move==999u);disable=false;CHECK(N16_Choose(&r,4,&left,NULL,sw,sim,&disable,&pair));CHECK(pair.action[0].move==1u);
 e=event(5,3,0,300,100,0);CHECK(!N16_Observe(&r,&e));e=event(5,4,2,300,100,0);CHECK(!N16_Observe(&r,&e));
 printf("PASS threat, focus healing, Disable, legality, duplicate events, lifecycle\n");
}
static void world(void){N16World w={0};N16Config c,d;uint8_t b[N16_WIRE_SIZE],copy[N16_WIRE_SIZE];unsigned i;uint16_t sp[]={1,2},it[]={0,300};w.world.difficulty=90;w.world.seed=0x12345678u;w.world.rebirth=1024;w.species_count=2;w.species[0]=1;w.species[1]=2;w.item_count=1;w.items[0]=300;w.forced_profile=999;w.forced_archetype=12;
 CHECK(N16_BuildConfig(&w,500,5,1,&c));CHECK(c.profile==999&&c.archetype==12&&c.rebirth==1024);CHECK(N16_ValidatePool(&w,sp,it,2));sp[1]=3;CHECK(!N16_ValidatePool(&w,sp,it,2));sp[1]=2;it[1]=301;CHECK(!N16_ValidatePool(&w,sp,it,2));
 CHECK(N16_Serialise(&c,b,sizeof(b)));CHECK(b[6]==0x78&&b[9]==0x12);CHECK(N16_Deserialise(b,sizeof(b),&d));CHECK(N16_Serialise(&d,copy,sizeof(copy)));CHECK(memcmp(b,copy,sizeof(b))==0);for(i=0;i<sizeof(b);i++){b[i]^=1u;CHECK(!N16_Deserialise(b,sizeof(b),&d));b[i]^=1u;}CHECK(!N16_Deserialise(b,sizeof(b)-1u,&d));CHECK(!N16_BuildConfig(&w,500,5,2,&c));w.species_count=65;CHECK(!N16_AllowedSpecies(&w,1));printf("PASS Genesis pool and portable config, corruption detection\n");}
typedef struct {int live[2],stage[2],fail;uint8_t n;bool active;} Tx;
static bool begin(void *v,uint8_t n){Tx *t=v;t->n=n;t->active=true;return true;}
static bool stage(void *v,uint8_t i,const void *set){Tx *t=v;if((int)i==t->fail)return false;t->stage[i]=*(const int*)set;return true;}
static bool commit(void *v){Tx *t=v;if(t->fail==2)return false;memcpy(t->live,t->stage,sizeof(t->live));t->active=false;return true;}
static void abort_tx(void *v){Tx *t=v;t->active=false;}
static void transaction(void){Tx t={{1,2},{0,0},1,0,false};int a=3,b=4;const void *sets[]={&a,&b};N16Transaction tx={&t,begin,stage,commit,abort_tx};CHECK(!N16_ApplyTeam(&tx,sets,2)&&t.live[0]==1&&t.live[1]==2&&!t.active);t.fail=2;CHECK(!N16_ApplyTeam(&tx,sets,2)&&t.live[0]==1&&!t.active);t.fail=-1;CHECK(N16_ApplyTeam(&tx,sets,2)&&t.live[0]==3&&t.live[1]==4);printf("PASS atomic team staging and rollback\n");}
static void massive(void){uint32_t i;for(i=0;i<100000u;i++){N16Config c={0},d;uint8_t a[N16_WIRE_SIZE],b[N16_WIRE_SIZE];c.seed=i*2654435761u;c.trainer=(uint16_t)i;c.profile=(uint16_t)(i%1000u);c.progress=(uint16_t)(i>>1);c.rebirth=(uint16_t)(i%200u);c.encounter=(uint16_t)(i%512u);c.mutagen=(uint16_t)(i%1000u);c.difficulty=(uint8_t)(i%101u);c.format=(uint8_t)(i%2u);c.archetype=(uint8_t)(i%36u);CHECK(N16_Serialise(&c,a,sizeof(a)));CHECK(N16_Deserialise(a,sizeof(a),&d));CHECK(N16_Serialise(&d,b,sizeof(b)));CHECK(!memcmp(a,b,sizeof(a)));}printf("PASS 100000 configuration round trips (not team generation)\n");}
int main(void){threat();world();transaction();massive();printf("sizeof N16Runtime=%zu N16Threat=%zu\n",sizeof(N16Runtime),sizeof(N16Threat));return 0;}
