#include "nemesis_v14.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static bool eval(void *ctx,uint8_t a,uint8_t b,uint8_t target,N14ChainEval *e){(void)ctx;(void)target;if(a==b)return false; e->legal=1;e->cost_first=20;e->cost_second=b==1?70:10;e->score=b==1?100:60;return true;}
/* Independent exhaustive oracle, host-only. */
static uint32_t rng=1234567u;
static uint32_t rnd(uint32_t bound){rng=rng*1664525u+1013904223u;return rng%bound;}
static void test_risk_oracle(void){
 unsigned n,i,j,k; for(n=0;n<1000;n++){
  N14Duel d={0}; N14Risk r; uint64_t ko=0,survive=0,damage=0; const uint64_t denom=256000000u;
  d.hp=(uint16_t)(1u+rnd(300));d.enemy_hp=(uint16_t)(1u+rnd(300));d.residual=(uint16_t)rnd(40);d.enemy_residual=(uint16_t)rnd(40);d.first_probability=(uint8_t)rnd(101);d.outgoing.accuracy=(uint8_t)rnd(101);d.incoming.accuracy=(uint8_t)rnd(101);
  for(i=0;i<N14_ROLLS;i++){d.outgoing.roll[i]=(uint16_t)rnd(350);d.incoming.roll[i]=(uint16_t)rnd(350);}
  for(i=0;i<=N14_ROLLS;i++)for(j=0;j<=N14_ROLLS;j++)for(k=0;k<2;k++){
   uint32_t a=i==N14_ROLLS?0u:d.outgoing.roll[i],b=j==N14_ROLLS?0u:d.incoming.roll[j];uint32_t wa=i==N14_ROLLS?16u*(100u-d.outgoing.accuracy):d.outgoing.accuracy,wb=j==N14_ROLLS?16u*(100u-d.incoming.accuracy):d.incoming.accuracy;
   uint64_t w=(uint64_t)wa*wb*(k==0?d.first_probability:100u-d.first_probability);uint32_t hp=d.hp,enemy=d.enemy_hp,dealt=0;
   if(k==0){dealt=a>enemy?enemy:a;enemy-=dealt;if(enemy)hp=b>=hp?0u:hp-b;}else{hp=b>=hp?0u:hp-b;if(hp){dealt=a>enemy?enemy:a;enemy-=dealt;}}
   if(hp)hp=d.residual>=hp?0u:hp-d.residual;
   if(enemy)enemy=d.enemy_residual>=enemy?0u:enemy-d.enemy_residual;
   if(!enemy)ko+=w;
   if(hp)survive+=w;
   damage+=w*dealt;
  }
  assert(N14_Assess(&d,&r));assert(r.ko_probability==ko*100u/denom);assert(r.survival_probability==survive*100u/denom);assert(r.expected_damage==damage/denom);
 }
 puts("PASS: 1000 randomized risk scenarios vs exhaustive oracle");
}
int main(void){
 N14Model m; N14Prediction p; unsigned i,sum=0; N14Memory mem={0}; N14Action a={300,12,0,1,0,0},b={400,12,0,1,0,0}; N14Duel d={0}; N14Risk r; N14Move moves[]={{300,0},{400,1},{500,2}}; N14Chain chain; uint8_t after=0; N14Sacrifice mons[]={{1,0,1,1},{20,40,1,0},{90,80,1,0}};
 N14_Init(&m);assert(!N14_See(&m,6,1,100));assert(N14_See(&m,4,123,20));assert(N14_See(&m,2,124,100));assert(N14_ObserveSwitch(&m,0,4,false,1));assert(N14_ObserveMove(&m,4,700,N14_ATTACK,1));assert(N14_ObserveMove(&m,4,700,N14_ATTACK,2));assert(m.turn==2);assert(N14_Predict(&m,0,true,NULL,&p));assert(p.move_id==700&&p.switch_slot==2&&p.confidence>20);for(i=0;i<N14_ACTIONS;i++)sum+=p.probability[i];assert(sum==100);assert(N14_Predict(&m,0,false,NULL,&p)&&p.probability[N14_SWITCH]==0);assert(N14_ObserveSwitch(&m,1,2,false,2));assert(N14_Predict(&m,0,true,NULL,&p)&&p.switch_slot==N14_NONE);assert(!N14_ObserveMove(&m,1,300,N14_ATTACK,3));assert(N14_ObserveItem(&m,4,800)&&m.mon[4].item==800);assert(N14_ObserveStatus(&m,4,2));
 for(i=0;i<8;i++){N14_Log(&mem,i%2?a:b);}assert(N14_Loop(&mem));a.progressed=1;N14_Log(&mem,a);assert(!N14_Loop(&mem));N14_PlanResult(&mem,2,false);assert(N14_PlanPenalty(&mem,2)==8);N14_PlanResult(&mem,2,true);assert(N14_PlanPenalty(&mem,2)==0);
 assert(N14_StagePermille(-6)==250&&N14_StagePermille(-2)==500&&N14_StagePermille(2)==2000);
 d.hp=100;d.enemy_hp=100;d.first_probability=100;d.outgoing.accuracy=100;d.incoming.accuracy=100;for(i=0;i<N14_ROLLS;i++){d.outgoing.roll[i]=100;d.incoming.roll[i]=100;}assert(N14_Assess(&d,&r)&&r.ko_probability==100&&r.survival_probability==100&&r.expected_damage==100);d.first_probability=0;assert(N14_Assess(&d,&r)&&r.ko_probability==0&&r.survival_probability==0&&r.expected_damage==0);d.first_probability=50;assert(N14_Assess(&d,&r)&&r.ko_probability==50&&r.survival_probability==50);d.first_probability=100;d.outgoing.accuracy=50;assert(N14_Assess(&d,&r)&&r.ko_probability==50&&r.survival_probability==50);d.outgoing.accuracy=0;assert(N14_Assess(&d,&r)&&r.expected_damage==0);d.outgoing.accuracy=100;d.residual=100;assert(N14_Assess(&d,&r)&&r.survival_probability==0);assert(N14_ChooseSacrifice(mons,3,60)==1);assert(N14_ChooseSacrifice(mons,3,10)==-1);
 assert(N14_BestChain(moves,3,0,60,10,false,50,eval,NULL,&chain)&&chain.second!=1&&chain.cost==30);assert(!N14_BestChain(moves,3,0,29,0,false,50,eval,NULL,&chain));assert(!N14_BestChain(moves,3,0,60,10,false,80,eval,NULL,&chain));assert(N14_ContinueChain(1,1,true,true,20,20,false));assert(!N14_ContinueChain(1,2,true,true,100,1,false));assert(!N14_ContinueChain(1,1,false,true,100,1,false));assert(!N14_ContinueChain(1,1,true,false,100,1,false));assert(!N14_ContinueChain(1,1,true,true,5,20,false));assert(N14_StaminaTurn(100,100,5,40,&after)&&after==65);assert(!N14_StaminaTurn(10,100,5,20,&after));assert(N14_StaminaTurn(0,0,0,99,&after));
 test_risk_oracle();
 printf("PASS: predictor, memory, risk, sacrifice, chain, stamina\nModel=%zu Memory=%zu Duel=%zu bytes (host ABI)\n",sizeof(m),sizeof(mem),sizeof(d));return 0;
}
