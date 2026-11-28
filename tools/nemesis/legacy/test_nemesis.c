#include "nemesis_demo_data.h"
#include "nemesis_builder.h"
#include "nemesis_validator.h"
#include "nemesis_rng.h"
#include "nemesis_roles.h"
#include "nemesis_counter.h"
#include "nemesis_synergy.h"
#include <stdio.h>
#include <string.h>
static int fails;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);fails++;}}while(0)
static bool ok(NemesisStatus s){return s==NEMESIS_OK||s==NEMESIS_ERR_FALLBACK_USED;}
int main(void){NemesisDataProvider p;NemesisProfileRegistry r;NemesisCandidatePool pool;u16 ids[]={19,545,373,113,227,36,279,184,485,445,748,785,10001};NemesisTrainerConfig c={0};NemesisBuildResult x,y;NemesisValidationReport rep;u32 i;u32 valid=0,fallback=0,failed=0;u64 seen=0;NemesisDemo_FillProvider(&p);CHECK(NemesisProfiles_LoadDefaults(&r)==NEMESIS_OK);pool.species_ids=ids;pool.species_count=(u16)(sizeof(ids)/sizeof(ids[0]));c.difficulty=100;c.profile_id=1;c.player_progress=8;
{NemesisStatus s=NemesisBuilder_BuildForArchetype(&c,&r,&p,&pool,27,&x);printf("Baton Pass: %d, first=%u, second=%u\n",s,x.team.sets[0].species_id,x.team.sets[1].species_id);CHECK(s==NEMESIS_OK);CHECK(x.team.sets[0].species_id==545);CHECK((NemesisRoles_FeaturesOfSet(&x.team.sets[1],&p)&FEAT_BATON_RECEIVER)!=0);CHECK(x.team.sets[0].ability_id==6);CHECK(x.team.sets[1].species_id==373&&(x.team.sets[1].flags&SET_FLAG_MEGA)&&x.team.sets[1].mega_stone_id==987);}
{NemesisStatus s=NemesisBuilder_BuildForArchetype(&c,&r,&p,&pool,29,&x);printf("FEAR: %d, first=%u\n",s,x.team.sets[0].species_id);CHECK(s==NEMESIS_OK);CHECK(x.team.sets[0].species_id==19&&x.team.sets[0].level==1&&x.team.sets[0].item_id==101);}
{NemesisStatus s=NemesisBuilder_BuildForArchetype(&c,&r,&p,&pool,24,&x);printf("Dual screens: %d\n",s);CHECK(s==NEMESIS_OK);}
{NemesisStatus s=NemesisBuilder_BuildForArchetype(&c,&r,&p,&pool,11,&x);printf("Toxic stall: %d\n",s);CHECK(s==NEMESIS_OK);}
{NemesisStatus s=NemesisBuilder_BuildForArchetype(&c,&r,&p,&pool,17,&x);printf("Rain: %d\n",s);CHECK(s==NEMESIS_OK);}
{NemesisStatus s=NemesisBuilder_BuildForArchetype(&c,&r,&p,&pool,28,&x);printf("Perish trap: %d\n",s);CHECK(s==NEMESIS_OK);}
CHECK(NemesisBuilder_BuildForArchetype(&c,&r,&p,&pool,21,&x)==NEMESIS_ERR_FALLBACK_USED);CHECK(x.archetype_id==2);CHECK(NemesisValidator_ValidateContext(&x.team,&x.archetype,&c,&p,&rep)==NEMESIS_OK);
{x.team.count=255;CHECK(NemesisValidator_Validate(&x.team,NULL,&p,&rep)==NEMESIS_ERR_VALIDATION);}
{NemesisTeam t={0};t.count=1;t.sets[0].species_id=19;t.sets[0].level=1;t.sets[0].ability_id=2;t.sets[0].move_id[0]=60;t.sets[0].ev[0]=252;t.sets[0].ev[1]=252;t.sets[0].ev[2]=200;CHECK(NemesisValidator_Validate(&t,NULL,&p,&rep)==NEMESIS_ERR_VALIDATION);CHECK(rep.issues[0].code==NEMESIS_VALIDATE_ERR_EV);}
{NemesisDataProvider missing=p;missing.species_can_learn=NULL;missing.move_legal=NULL;CHECK(NemesisBuilder_Build(&c,&r,&missing,&pool,&x)==NEMESIS_ERR_PROVIDER_MISSING);}
{NemesisDerivedSeeds a,b;c.mutagen_concentration=256;c.world_rules_flags=0;NemesisSeeds_DeriveAll(&c,&a);c.mutagen_concentration=0;c.world_rules_flags=1;NemesisSeeds_DeriveAll(&c,&b);CHECK(a.archetype!=b.archetype);}
for(i=0;i<1000;i++){NemesisStatus a,b;NemesisSynergyScore sc;c.world_seed=i*2654435761u;c.difficulty=(u8)(i%101);c.profile_id=(u16)(1+i%9);c.player_progress=(u16)(i%16);a=NemesisBuilder_Build(&c,&r,&p,&pool,&x);b=NemesisBuilder_Build(&c,&r,&p,&pool,&y);CHECK(a==b);CHECK(x.archetype_id==y.archetype_id&&x.team.count==y.team.count);CHECK(memcmp(&x.team,&y.team,sizeof(x.team))==0);if(ok(a)){CHECK(NemesisValidator_ValidateContext(&x.team,&x.archetype,&c,&p,&rep)==NEMESIS_OK);CHECK(NemesisSynergy_Evaluate(&x.team,&p,&sc)<=10000);if(a==NEMESIS_OK){valid++;seen|=1ULL<<x.archetype_id;}else fallback++;}else{failed++;CHECK(!x.team.count);}}
printf("1000 configs x2: normal=%u fallback=%u failed=%u; archetype mask=%llx; failures=%d\n",valid,fallback,failed,(unsigned long long)seen,fails);CHECK(valid>0&&failed==0);return fails?1:0;}
