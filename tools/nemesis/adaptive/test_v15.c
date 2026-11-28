#include "nemesis_v15.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define ATTACK 300u
#define SPREAD 301u
#define PROTECT 302u
#define CHAIN 303u
#define SUPPORT 304u
static N15Candidate move(uint8_t actor,uint16_t id,uint8_t mask,int16_t prior)
{
    N15Candidate a={0};a.actor=actor;a.kind=N15_MOVE;a.move=id;a.target_mask=mask;a.prior=prior;a.reserve_slot=N14_NONE;a.legal=1;return a;
}
static N15Candidate sw(uint8_t actor,uint8_t slot)
{
    N15Candidate a={0};a.actor=actor;a.kind=N15_SWITCH;a.reserve_slot=slot;a.legal=1;return a;
}
static void push(N15Candidates *c,N15Candidate a) {assert(c->count<N15_MAX_CANDIDATES);c->a[c->count++]=a;}
typedef struct { unsigned mode,calls; uint8_t prediction; } Mock;
/* Synthetic host: actual damage and order are host responsibilities. */
static bool forecast(void *ctx,const N15Candidate *a,const N15Candidate *b,uint8_t pred,N15Outcome *o)
{
    Mock *m=ctx; const N15Candidate *v[2]={a,b}; unsigned i; unsigned hit[2]={0,0};
    m->calls++;m->prediction=pred;o->first=a?0:1;
    if(b&&b->move==PROTECT) o->first=1; /* faster/priority in this mock */
    if(a&&b&&a->kind==N15_SWITCH&&b->kind==N15_SWITCH&&a->reserve_slot==b->reserve_slot) {assert(0);return false;}
    if(m->mode==1) { /* safe stall against a field effect */
        if(a&&a->move==PROTECT&&b&&b->move==PROTECT) {o->future=100;return true;}
        o->ally_loss=100;return true;
    }
    if(m->mode==2) { /* prefer switches; both must be distinct */
        for(i=0;i<2;i++) if(v[i]&&v[i]->kind==N15_SWITCH) o->future+=50;
        return true;
    }
    if(m->mode==3) { /* style contrast */
        if(a&&a->move==ATTACK) {o->foe_damage=90;o->ally_loss=70;}
        else if(a&&a->move==PROTECT) o->future=10;
        return true;
    }
    if(m->mode==4) {o->foe_damage=201;return true;}
    for(i=0;i<2;i++) if(v[i]) {
        const N15Candidate *x=v[i],*partner=v[1u-i];
        if(x->move==ATTACK) {
            if(x->target_mask&4u) hit[0]+=70;
            if(x->target_mask&8u) hit[1]+=70;
        } else if(x->move==SPREAD) {
            hit[0]+=100;hit[1]+=100;
            if(partner&&partner->move!=PROTECT) {o->ally_loss=100;o->ally_ko=100;}
        } else if(x->move==SUPPORT) {o->control+=30;}
        else if(x->kind==N15_CHAIN) { /* forecast accounts for cancellation */
            hit[0]+=100;
        }
    }
    for(i=0;i<2;i++) {if(hit[i]>=100) {hit[i]=100;o->foe_ko+=100;}o->foe_damage=(uint16_t)(o->foe_damage+hit[i]);}
    return true;
}
static bool effects(void *ctx,const N15Effects *v,N15Modifiers *out)
{
    (void)ctx;assert(v->ability==0&&v->artifact==0&&v->mutation==55&&v->enchantment==99);
    out->stat_permille[0]=850;out->stat_permille[4]=1200;out->regen_delta=-2;return true;
}
static bool bad_effects(void *ctx,const N15Effects *v,N15Modifiers *out)
{ (void)ctx;(void)v;out->dealt_permille=99;return false; }
static void test_joint(void)
{
    N15Candidates a={0},b={0};N15Pair p;Mock m={0};N15Profile cfg=N15_Profile(N15_BOSS,N15_BALANCED,100);
    push(&a,move(0,SPREAD,14,90));push(&a,move(0,ATTACK,4,80));
    push(&b,move(1,ATTACK,4,90));push(&b,move(1,PROTECT,2,0));
    assert(N15_Choose(&a,&b,&cfg,forecast,&m,&p));assert(p.action[0].move==SPREAD&&p.action[1].move==PROTECT);assert(p.outcome.first==1&&p.outcome.ally_loss==0&&p.outcome.foe_ko==200);assert(m.prediction==cfg.prediction);
    /* Focus fire versus overkill: two 70 hits can KO one enemy, rather than two non-KOs. */
    a.count=b.count=0;push(&a,move(0,ATTACK,4,0));push(&b,move(1,ATTACK,8,100));push(&b,move(1,ATTACK,4,0));
    assert(N15_Choose(&a,&b,&cfg,forecast,&m,&p));assert(p.action[1].target_mask==4&&p.outcome.foe_damage==100&&p.outcome.foe_ko==100);
    /* With Protect, both can survive a lethal field condition; no arbitrary prohibition. */
    push(&a,move(0,PROTECT,1,0));push(&b,move(1,PROTECT,2,0));m.mode=1;
    assert(N15_Choose(&a,&b,&cfg,forecast,&m,&p));assert(p.action[0].move==PROTECT&&p.action[1].move==PROTECT);
    a.count=b.count=0;push(&a,sw(0,2));push(&b,sw(1,2));push(&b,sw(1,3));m.mode=2;
    assert(N15_Choose(&a,&b,&cfg,forecast,&m,&p));assert(p.action[0].reserve_slot!=p.action[1].reserve_slot&&p.evaluated==1);
    b.count=1;assert(!N15_Choose(&a,&b,&cfg,forecast,&m,&p));
}
static void test_chain_pair(void)
{
    N15Candidates a={0},b={0};N15Pair p;Mock m={0};N15Profile cfg=N15_Profile(N15_BOSS,N15_BALANCED,100);
    N15Candidate c=move(0,CHAIN,4,10);c.kind=N15_CHAIN;c.second=500;c.cost=15;
    push(&a,move(0,ATTACK,4,10));push(&a,c);push(&b,move(1,ATTACK,8,10));
    assert(N15_Choose(&a,&b,&cfg,forecast,&m,&p));assert(p.action[0].kind==N15_CHAIN&&p.action[0].second==500&&p.outcome.foe_damage==170);
    a.a[1].legal=0;assert(N15_Choose(&a,&b,&cfg,forecast,&m,&p));assert(p.action[0].kind==N15_MOVE);
}
static void test_profiles(void)
{
    N15Candidates a={0};N15Pair p;Mock m={3,0,0};N15Profile agg=N15_Profile(N15_GYM,N15_AGGRESSIVE,50),def=N15_Profile(N15_GYM,N15_DEFENSIVE,50);
    N15Profile low=N15_Profile(N15_GRUNT,N15_BALANCED,0),high=N15_Profile(N15_BOSS,N15_BALANCED,100);
    assert(low.width<high.width&&low.prediction<high.prediction);
    push(&a,move(0,ATTACK,4,0));push(&a,move(0,PROTECT,1,0));
    assert(N15_Choose(&a,NULL,&agg,forecast,&m,&p)&&p.action[0].move==ATTACK);
    assert(N15_Choose(&a,NULL,&def,forecast,&m,&p)&&p.action[0].move==PROTECT);
    /* Explicit actor retained when left is missing. */
    a.count=0;push(&a,move(1,PROTECT,2,0));assert(N15_Choose(NULL,&a,&def,forecast,&m,&p));assert(p.count==1&&p.action[0].actor==1&&p.outcome.first==1);
    a.a[0].legal=0;assert(!N15_Choose(NULL,&a,&def,forecast,&m,&p));a.a[0].legal=1;
    m.mode=4;assert(!N15_Choose(NULL,&a,&def,forecast,&m,&p));
    a.count=65;assert(!N15_Choose(NULL,&a,&def,forecast,&m,&p));
}
static void test_ext(void)
{
    N15Effects ids={100,55,200,99,10};N15Modifiers x,y;
    assert(N15_Extensions(&ids,effects,NULL,&x));assert(N15_Extensions(&ids,effects,NULL,&y));assert(x.stat_permille[0]==y.stat_permille[0]&&x.regen_delta==-2);
    assert(N15_ScaleStat(200,x.stat_permille[0])==170&&N15_ScaleStat(200,x.stat_permille[4])==240);
    assert(N15_ScaleStat(65535,65535)==65535);
    assert(!N15_Extensions(&ids,bad_effects,NULL,&x)&&x.dealt_permille==1000);
    assert(!N15_Extensions(&ids,NULL,NULL,&x)&&x.stat_permille[0]==1000);
}
static uint32_t rng=0x12345678u;
static uint32_t next(void) {rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static void test_random(void)
{
    unsigned n,i,j;N15Profile cfg=N15_Profile(N15_BOSS,N15_BALANCED,100);
    for(n=0;n<1000;n++) {
        N15Candidates a={0},b={0};N15Pair p,q;Mock m={0};
        for(i=0;i<2;i++) {
            N15Candidates *l=i?&b:&a;
            for(j=0;j<64;j++) {
                N15Candidate c=move((uint8_t)i,(next()&1u)?ATTACK:SUPPORT,(next()&1u)?4:8,(int16_t)(next()%100u));
                if(j>0&&next()%3u==0) c.legal=0;
                push(l,c);
            }
        }
        assert(N15_Choose(&a,&b,&cfg,forecast,&m,&p));assert(p.evaluated<=256&&p.count==2&&p.action[0].legal&&p.action[1].legal);
        assert(N15_Choose(&a,&b,&cfg,forecast,&m,&q));assert(p.score==q.score&&p.action[0].move==q.action[0].move&&p.action[1].target_mask==q.action[1].target_mask&&p.evaluated==q.evaluated);
    }
}
int main(void) {test_joint();test_chain_pair();test_profiles();test_ext();test_random();printf("IV-B: joint cases, profiles, extensions and 1000 deterministic scenarios passed\n");printf("Host sizes: candidate=%zu list=%zu pair=%zu profile=%zu\n",sizeof(N15Candidate),sizeof(N15Candidates),sizeof(N15Pair),sizeof(N15Profile));return 0;}
