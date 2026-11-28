#include "nemesis_v15.h"
#include <string.h>
#include <limits.h>
static uint8_t clamp100(unsigned v) { return (uint8_t)(v>100u?100u:v); }
static uint8_t scale(uint8_t v, unsigned mult) { return clamp100((unsigned)v*mult/100u); }
N15Profile N15_Profile(N15Class trainer, N15Style style, uint8_t difficulty)
{
    static const uint8_t base[]={30,45,65,70,75,85,95,100};
    unsigned t=(unsigned)trainer, d=clamp100(difficulty), q;
    N15Profile p;
    if(t>=sizeof(base)) t=(unsigned)N15_NORMAL;
    q=(unsigned)base[t]*(70u+d*60u/100u)/100u;
    p.width=(uint8_t)(4u+q*12u/130u);
    p.prediction=clamp100(q); p.memory=clamp100(q); p.chain=clamp100(q);
    p.switching=clamp100(q); p.sacrifice=clamp100(q*3u/4u);
    p.damage=70; p.survival=70; p.control=65; p.setup=65; p.risk=60;
    switch(style) {
    case N15_AGGRESSIVE: p.damage=100; p.survival=55; p.risk=80; break;
    case N15_DEFENSIVE: p.damage=55; p.survival=100; p.risk=25; break;
    case N15_CONTROL: p.control=100; p.setup=85; p.risk=40; break;
    case N15_ATTRITION: p.control=90; p.survival=95; p.damage=50; p.risk=35; break;
    default: break;
    }
    p.control=scale(p.control,80u+d/5u); p.setup=scale(p.setup,80u+d/5u);
    return p;
}
static bool valid(const N15Candidate *a, uint8_t actor)
{
    if(!a || !a->legal || a->actor!=actor || (a->target_mask & ~N15_MASK)!=0u) return false;
    switch(a->kind) {
    case N15_MOVE: return a->move!=0 && a->second==0 && a->reserve_slot==N14_NONE;
    case N15_CHAIN: return a->move!=0 && a->second!=0 && a->reserve_slot==N14_NONE && a->target_mask!=0;
    case N15_SWITCH: return a->reserve_slot<N14_TEAM && a->move==0 && a->second==0 && a->target_mask==0;
    case N15_WAIT: return a->move==0 && a->second==0 && a->target_mask==0 && a->reserve_slot==N14_NONE;
    default: return false;
    }
}
static bool compatible(const N15Candidate *a,const N15Candidate *b)
{
    return !a || !b || a->kind!=N15_SWITCH || b->kind!=N15_SWITCH || a->reserve_slot!=b->reserve_slot;
}
static int32_t rank(const N15Candidate *a,const N15Profile *p)
{
    int32_t r=a->prior;
    if(a->kind==N15_SWITCH) r-=(100-(int32_t)p->switching)/2;
    if(a->kind==N15_CHAIN) r-=(100-(int32_t)p->chain)/2;
    return r;
}
/* Keep best per (kind,target mask) first to preserve coordination options,
   then fill by prior. Selection is stable on ties. */
static uint8_t beam(const N15Candidates *list,uint8_t actor,const N15Profile *p,uint8_t idx[N15_BEAM])
{
    uint8_t n=0,i,k,width=p->width; bool used[N15_MAX_CANDIDATES]={false};
    if(!list || list->count>N15_MAX_CANDIDATES) return 0;
    if(width>N15_BEAM) width=N15_BEAM;
    if(width==0) width=1;
    for(k=0;k<2;k++) {
        while(n<width) {
            int best=-1; int32_t br=INT32_MIN;
            for(i=0;i<list->count;i++) {
                const N15Candidate *a=&list->a[i]; uint8_t j; bool same=false; int32_t r;
                if(used[i] || !valid(a,actor)) continue;
                if(k==0) {
                    for(j=0;j<n;j++) {
                        const N15Candidate *b=&list->a[idx[j]];
                        if(a->kind==b->kind && a->target_mask==b->target_mask && (a->kind!=N15_SWITCH || a->reserve_slot==b->reserve_slot)) {same=true;break;}
                    }
                    if(same) continue;
                }
                r=rank(a,p); if(r>br) {br=r;best=(int)i;}
            }
            if(best<0) break;
            idx[n++]=(uint8_t)best; used[best]=true;
        }
    }
    return n;
}
static bool outcome_valid(const N15Outcome *o, bool left, bool right)
{
    unsigned max_ally=(left&&right)?200u:100u;
    return o->foe_damage<=200u && o->foe_ko<=200u && o->ally_loss<=max_ally && o->ally_ko<=max_ally && o->essential_loss<=100u && o->uncertainty>=0 && o->loop_penalty>=0 && o->first<2u && ((o->first==0u&&left)||(o->first==1u&&right));
}
static int32_t utility(const N15Outcome *o,const N15Profile *p,const N15Candidate *a,const N15Candidate *b)
{
    int32_t s=0; const N15Candidate *v[2]={a,b}; unsigned i;
    s+=(int32_t)o->foe_damage*p->damage+(int32_t)o->foe_ko*(p->damage+50);
    s-=(int32_t)o->ally_loss*p->survival+(int32_t)o->ally_ko*(p->survival+100-p->sacrifice/2);
    s+=(int32_t)o->control*p->control+(int32_t)o->setup*p->setup+(int32_t)o->future*70;
    s-=(int32_t)o->essential_loss*200+(int32_t)o->uncertainty*(100-p->risk)+(int32_t)o->loop_penalty*p->memory;
    for(i=0;i<2;i++) if(v[i]) {
        if(v[i]->kind==N15_SWITCH) s-=(100-p->switching)*10;
        if(v[i]->kind==N15_CHAIN) s-=(100-p->chain)*10+(int32_t)v[i]->cost*5;
    }
    return s;
}
bool N15_Choose(const N15Candidates *left,const N15Candidates *right,const N15Profile *p,N15Forecast forecast,void *ctx,N15Pair *out)
{
    uint8_t li[N15_BEAM],ri[N15_BEAM],ln,rn,i,j; bool found=false;
    if(!out) return false;
    memset(out,0,sizeof(*out));
    if(!p || !forecast || (!left&&!right) || p->prediction>100 || p->memory>100 || p->chain>100 || p->switching>100 || p->sacrifice>100 || p->damage>100 || p->survival>100 || p->control>100 || p->setup>100 || p->risk>100) return false;
    ln=left?beam(left,0,p,li):1; rn=right?beam(right,1,p,ri):1;
    if(!ln||!rn) return false;
    for(i=0;i<ln;i++) for(j=0;j<rn;j++) {
        const N15Candidate *a=left?&left->a[li[i]]:NULL,*b=right?&right->a[ri[j]]:NULL;
        N15Outcome o; int32_t s;
        if(!compatible(a,b)) continue;
        memset(&o,0,sizeof(o)); out->evaluated++;
        if(!forecast(ctx,a,b,p->prediction,&o)||!outcome_valid(&o,a!=NULL,b!=NULL)) continue;
        s=utility(&o,p,a,b);
        if(!found||s>out->score) {
            found=true;out->score=s;out->outcome=o;out->count=0;
            if(a) out->action[out->count++]=*a;
            if(b) out->action[out->count++]=*b;
        }
    }
    return found;
}
void N15_Neutral(N15Modifiers *out)
{
    unsigned i; if(!out) return; memset(out,0,sizeof(*out));
    for(i=0;i<5;i++) out->stat_permille[i]=1000;
    out->dealt_permille=1000;out->taken_permille=1000;
}
bool N15_Extensions(const N15Effects *ids,N15ResolveEffects resolve,void *ctx,N15Modifiers *out)
{
    N15Effects v;
    if(!out) return false;
    N15_Neutral(out);
    if(!ids) return false;
    v=*ids;
    if(!(v.known_mask&1u)) v.ability=0;
    if(!(v.known_mask&2u)) v.mutation=0;
    if(!(v.known_mask&4u)) v.artifact=0;
    if(!(v.known_mask&8u)) v.enchantment=0;
    if(!resolve) return false;
    if(!resolve(ctx,&v,out)) {N15_Neutral(out);return false;}
    return true;
}
uint16_t N15_ScaleStat(uint16_t base,uint16_t permille)
{
    uint32_t n=(uint32_t)base*permille/1000u;
    return (uint16_t)(n>UINT16_MAX?UINT16_MAX:n);
}
