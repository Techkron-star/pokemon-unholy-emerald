#include "nemesis_archetypes.h"
#include "nemesis_rng.h"
#include "nemesis_roles.h"
#define R(x) (1u<<(x))
static const NemesisArchetypeProfile a[]={
{NEMESIS_ARCH_HYPER_OFFENSE,"Hyper Offense",FEAT_SETUP,FEAT_PRIORITY,R(NEMESIS_ROLE_SETUP_SWEEPER),50,3,6,NEMESIS_WIN_SWEEP,0,95,0},
{NEMESIS_ARCH_BULKY_OFFENSE,"Bulky Offense",FEAT_RECOVERY,FEAT_SETUP,R(NEMESIS_ROLE_TANK),35,3,6,NEMESIS_WIN_SWEEP,0,65,0},
{NEMESIS_ARCH_BALANCED_OFFENSE,"Balanced Offense",0,FEAT_PIVOT,R(NEMESIS_ROLE_PHYSICAL_SWEEPER),0,1,6,NEMESIS_WIN_SWEEP,0,60,0},
{NEMESIS_ARCH_PHYSICAL_SWEEP,"Physical Sweep",0,FEAT_SETUP,R(NEMESIS_ROLE_PHYSICAL_SWEEPER),30,2,6,NEMESIS_WIN_SWEEP,0,85,0},
{NEMESIS_ARCH_SPECIAL_SWEEP,"Special Sweep",0,FEAT_SETUP,R(NEMESIS_ROLE_SPECIAL_SWEEPER),30,2,6,NEMESIS_WIN_SWEEP,0,85,0},
{NEMESIS_ARCH_MIXED_OFFENSE,"Mixed Offense",0,0,R(NEMESIS_ROLE_MIXED_SWEEPER),40,2,6,NEMESIS_WIN_SWEEP,0,80,0},
{NEMESIS_ARCH_PRIORITY_SPAM,"Priority Spam",FEAT_PRIORITY,0,R(NEMESIS_ROLE_REVENGE_KILLER),40,2,6,NEMESIS_WIN_SWEEP,0,85,0},
{NEMESIS_ARCH_CHOICE_SPAM,"Choice Spam",0,FEAT_PIVOT,R(NEMESIS_ROLE_WALLBREAKER),45,3,6,NEMESIS_WIN_SWEEP,0,80,0},
{NEMESIS_ARCH_DRAGON_SPAM,"Dragon Spam",0,FEAT_SETUP,R(NEMESIS_ROLE_PHYSICAL_SWEEPER),55,3,6,NEMESIS_WIN_SWEEP,0,85,0},
{NEMESIS_ARCH_FULL_STALL,"Full Stall",FEAT_RECOVERY,FEAT_HAZARD_SETTER,R(NEMESIS_ROLE_PHYSICAL_WALL),50,4,6,NEMESIS_WIN_STALL,0,10,0},
{NEMESIS_ARCH_SEMI_STALL,"Semi Stall",FEAT_RECOVERY,FEAT_HAZARD_SETTER,R(NEMESIS_ROLE_TANK),40,3,6,NEMESIS_WIN_STALL,0,30,0},
{NEMESIS_ARCH_TOXIC_STALL,"Toxic Stall",FEAT_STATUS|FEAT_RECOVERY,FEAT_HAZARD_SETTER,R(NEMESIS_ROLE_STATUS_SPREADER),50,3,6,NEMESIS_WIN_CHIP,0,15,2},
{NEMESIS_ARCH_PP_STALL,"Pp Stall",FEAT_RECOVERY,0,R(NEMESIS_ROLE_SPECIAL_WALL),60,4,6,NEMESIS_WIN_STALL,0,10,2},
{NEMESIS_ARCH_REGENERATOR_CORE,"Regenerator Core",FEAT_PIVOT|FEAT_RECOVERY,0,R(NEMESIS_ROLE_PIVOT),55,3,6,NEMESIS_WIN_STALL,0,40,0},
{NEMESIS_ARCH_WISH_PASSING,"Wish Passing",FEAT_CLERIC,FEAT_PIVOT,R(NEMESIS_ROLE_CLERIC),50,3,6,NEMESIS_WIN_STALL,0,45,0},
{NEMESIS_ARCH_SUBSTITUTE_STALL,"Substitute Stall",FEAT_RECOVERY,FEAT_STATUS,R(NEMESIS_ROLE_PHYSICAL_WALL),55,3,6,NEMESIS_WIN_STALL,0,20,2},
{NEMESIS_ARCH_EVASION_STALL,"Evasion Stall",FEAT_STATUS|FEAT_RECOVERY,0,R(NEMESIS_ROLE_DISRUPTOR),65,3,6,NEMESIS_WIN_STALL,0,15,2},
{NEMESIS_ARCH_RAIN_OFFENSE,"Rain Offense",FEAT_WEATHER_SETTER|FEAT_WEATHER_ABUSER,FEAT_PIVOT,R(NEMESIS_ROLE_WEATHER_SETTER),40,3,6,NEMESIS_WIN_WEATHER,1,80,0},
{NEMESIS_ARCH_SUN_OFFENSE,"Sun Offense",FEAT_WEATHER_SETTER|FEAT_WEATHER_ABUSER,FEAT_SETUP,R(NEMESIS_ROLE_WEATHER_SETTER),40,3,6,NEMESIS_WIN_WEATHER,2,80,0},
{NEMESIS_ARCH_SANDSTORM_STALL,"Sandstorm Stall",FEAT_WEATHER_SETTER|FEAT_RECOVERY,0,R(NEMESIS_ROLE_WEATHER_SETTER),55,3,6,NEMESIS_WIN_WEATHER,3,30,0},
{NEMESIS_ARCH_SNOW_OFFENSE,"Snow Offense",FEAT_WEATHER_SETTER|FEAT_WEATHER_ABUSER,0,R(NEMESIS_ROLE_WEATHER_SETTER),55,3,6,NEMESIS_WIN_WEATHER,4,75,0},
{NEMESIS_ARCH_TERRAIN_OFFENSE,"Terrain Offense",FEAT_WEATHER_SETTER,0,R(NEMESIS_ROLE_WEATHER_SETTER),55,3,6,NEMESIS_WIN_WEATHER,5,80,0},
{NEMESIS_ARCH_TRICK_ROOM,"Trick Room",0,0,R(NEMESIS_ROLE_SETUP_SWEEPER),60,3,6,NEMESIS_WIN_TRICKROOM,0,75,0},
{NEMESIS_ARCH_TAILWIND_OFFENSE,"Tailwind Offense",0,0,R(NEMESIS_ROLE_LEAD),55,3,6,NEMESIS_WIN_SWEEP,0,85,0},
{NEMESIS_ARCH_DUAL_SCREENS,"Dual Screens",FEAT_SCREEN_SETTER|FEAT_SETUP,0,R(NEMESIS_ROLE_SCREEN_SETTER),45,2,6,NEMESIS_WIN_SETUP_CHAIN,0,70,0},
{NEMESIS_ARCH_HAZARD_STACK,"Hazard Stack",FEAT_HAZARD_SETTER|FEAT_PHASING,FEAT_HAZARD_REMOVER,R(NEMESIS_ROLE_HAZARD_SETTER),50,3,6,NEMESIS_WIN_HAZARD,0,50,0},
{NEMESIS_ARCH_VOLTTURN,"Voltturn",FEAT_PIVOT,0,R(NEMESIS_ROLE_PIVOT),50,3,6,NEMESIS_WIN_SWEEP,0,65,0},
{NEMESIS_ARCH_BATON_PASS_CHAIN,"Baton Pass Chain",FEAT_BATON_PASSER|FEAT_BATON_RECEIVER,FEAT_SETUP,R(NEMESIS_ROLE_BATON_PASSER),60,2,6,NEMESIS_WIN_SETUP_CHAIN,0,75,0},
{NEMESIS_ARCH_PERISH_TRAP,"Perish Trap",FEAT_TRAP,0,R(NEMESIS_ROLE_TRAPPER),65,2,6,NEMESIS_WIN_TRAP,0,30,2},
{NEMESIS_ARCH_FEAR,"Fear",FEAT_FEAR,FEAT_PRIORITY,R(NEMESIS_ROLE_SACRIFICIAL),55,2,6,NEMESIS_WIN_FEAR,0,60,3},
{NEMESIS_ARCH_PARAFLINCH,"Paraflinch",FEAT_STATUS,0,R(NEMESIS_ROLE_DISRUPTOR),60,3,6,NEMESIS_WIN_DISRUPTION,0,40,2},
{NEMESIS_ARCH_CONTRARY_SWEEP,"Contrary Sweep",0,FEAT_SETUP,R(NEMESIS_ROLE_SETUP_SWEEPER),60,3,6,NEMESIS_WIN_SWEEP,0,85,0},
{NEMESIS_ARCH_STORED_POWER,"Stored Power",FEAT_SETUP,0,R(NEMESIS_ROLE_SETUP_SWEEPER),65,3,6,NEMESIS_WIN_SETUP_CHAIN,0,80,0},
{NEMESIS_ARCH_STATUS_CONTROL,"Status Control",FEAT_STATUS,FEAT_RECOVERY,R(NEMESIS_ROLE_STATUS_SPREADER),50,2,6,NEMESIS_WIN_DISRUPTION,0,40,2},
{NEMESIS_ARCH_TRICK_ENCORE,"Trick Encore",0,0,R(NEMESIS_ROLE_DISRUPTOR),55,3,6,NEMESIS_WIN_DISRUPTION,0,50,2},
{NEMESIS_ARCH_DESTINY_BOND,"Destiny Bond",0,0,R(NEMESIS_ROLE_SACRIFICIAL),55,3,6,NEMESIS_WIN_DISRUPTION,0,55,2}
};
const NemesisArchetypeProfile *NemesisArchetype_Get(u8 id){return id<NEMESIS_ARCH_COUNT?&a[id]:NULL;}
u8 NemesisArchetype_Count(void){return NEMESIS_ARCH_COUNT;}
bool NemesisArchetype_IsSupported(u8 id,u8 format){
 if(format!=NEMESIS_FORMAT_SINGLES)return false; /* Doubles tactical contract pending */
 switch(id){case 0:case 1:case 2:case 3:case 4:case 5:case 6:case 9:case 10:case 11:case 15:case 17:case 18:case 19:case 20:case 22:case 23:case 24:case 25:case 26:case 27:case 28:case 29:case 30:case 31:case 32:case 33:case 34:case 35:return true;default:return false;}}
void NemesisArchetype_Resolve(u8 id,NemesisResolvedArchetype *o){const NemesisArchetypeProfile *x=NemesisArchetype_Get(id);if(!o)return;if(!x)x=&a[2];*o=(NemesisResolvedArchetype){x->id,x->required_features,x->preferred_features,x->preferred_roles,x->min_difficulty,x->team_size_min,x->team_size_max,x->win_condition,x->weather_id,x->aggression,x->flags};}
u8 NemesisArchetype_Select(const NemesisTrainerProfile *p,u8 d,u8 n,u32 seed){u8 c[108],k=0,i;NemesisRng r;u32 z;if(!p||d>100)return 255;for(i=0;i<NEMESIS_ARCH_COUNT;i++){const NemesisArchetypeProfile *x=&a[i];if(!NemesisArchetype_IsSupported(i,p->format)||!NemesisArch_Has(&p->allowed,(NemesisArchetype)i)||d<x->min_difficulty||n<x->team_size_min||n>x->team_size_max)continue;if((x->flags&2u)&&d<100&&!(p->flags&2u))continue;if(i==29&&d<100&&!(p->flags&1u))continue;c[k++]=i;if(NemesisArch_Has(&p->preferred,(NemesisArchetype)i)){c[k++]=i;c[k++]=i;}}if(!k)return 255;NemesisRng_Init(&r,seed);if(NemesisRng_TryRange(&r,k,32,&z)!=NEMESIS_OK)return 255;return c[z];}

bool NemesisArchetype_CheckTeam(const NemesisTeam*t,const NemesisResolvedArchetype*a0,const NemesisDataProvider*p){u8 i,j,pass=0,receive=0,atkpass=0,spapass=0,physrecv=0,specrecv=0,damage=0,weather=0,abuse=0,slow=0,pivots=0,priority=0,stall=0;u16 f=0;u32 all3=0;bool fear=false,dual=false,perish=false,para=false,sub=false,stored=false,contrary=false,room=false,tail=false;u16 weatherflag=0,abflag=0;if(!t||!a0||!p||!t->count||t->count>6)return false;if(t->count<a0->team_size_min||t->count>a0->team_size_max)return false;if(a0->weather==1){weatherflag=F2_WEATHER_RAIN;abflag=AB_RAIN;}if(a0->weather==2){weatherflag=F2_WEATHER_SUN;abflag=AB_SUN;}if(a0->weather==3){weatherflag=F2_WEATHER_SAND;abflag=AB_SAND;}if(a0->weather==4){weatherflag=F2_WEATHER_SNOW;abflag=AB_SNOW;}for(i=0;i<t->count;i++){const NemesisSet*s=&t->sets[i];const NemesisSpecies*sp=NemesisDB_Species(p,s->species_id);const NemesisAbility*ab=NemesisDB_Ability(p,s->ability_id);u16 sf=NemesisRoles_FeaturesOfSet(s,p),flags2=0;u32 f3=0;bool prot=false,boostA=false,boostS=false,boostV=false;u8 kind=NemesisRoles_DamageKind(s,p);if(!sp)return false;f|=sf;if(kind!=3)damage++;if(kind!=3&&sp->base_stats[5]<=70)slow++;if(sf&FEAT_PIVOT)pivots++;if(sf&FEAT_PRIORITY)priority++;if((sf&FEAT_RECOVERY)&&(sf&FEAT_STATUS))stall++;for(j=0;j<4;j++){const NemesisMove*m=NemesisDB_Move(p,s->move_id[j]);if(!m)continue;flags2|=m->flags2;f3|=m->flags3;if(m->flags&F_PROTECT)prot=true;if(m->boost_atk>0)boostA=true;if(m->boost_spa>0)boostS=true;if(m->boost_spe>0)boostV=true;}all3|=f3;if((sf&FEAT_BATON_PASSER)&&(boostA||boostS)&&(boostV||(ab&&(ab->flags&AB_SPEED_BOOST)))){pass++;if(boostA)atkpass++;if(boostS)spapass++;}if(sf&FEAT_BATON_RECEIVER){receive++;if(kind==0||kind==2)physrecv++;if(kind==1||kind==2)specrecv++;}if(sf&FEAT_FEAR)fear=true;if((f3&(F3_REFLECT|F3_LIGHT_SCREEN))==(F3_REFLECT|F3_LIGHT_SCREEN))dual=true;if((flags2&F2_TRAP)&&(f3&F3_PERISH)&&prot)perish=true;if((f3&(F3_PARALYSIS|F3_FLINCH))==(F3_PARALYSIS|F3_FLINCH))para=true;if((f3&F3_SUBSTITUTE)&&(sf&FEAT_RECOVERY)&&(sf&FEAT_STATUS))sub=true;if((f3&F3_STORED_POWER)&&(sf&FEAT_SETUP))stored=true;if((f3&F3_SELF_DROP)&&ab&&(ab->flags&AB_CONTRARY))contrary=true;if(flags2&F2_TRICK_ROOM)room=true;if(flags2&F2_TAILWIND)tail=true;if(weatherflag&&(flags2&weatherflag))weather++;if(kind!=3&&ab&&abflag&&(ab->flags&abflag))abuse++;}
if(!damage||(f&a0->required_features)!=a0->required_features)return false;
switch(a0->archetype_id){case NEMESIS_ARCH_BATON_PASS_CHAIN:return pass&&receive&&((atkpass&&physrecv)||(spapass&&specrecv));case NEMESIS_ARCH_FEAR:return fear;case NEMESIS_ARCH_DUAL_SCREENS:return dual&&damage>=1&&(f&FEAT_SETUP);case NEMESIS_ARCH_PERISH_TRAP:return perish;case NEMESIS_ARCH_TOXIC_STALL:return (all3&F3_TOXIC)&&stall;case NEMESIS_ARCH_FULL_STALL:case NEMESIS_ARCH_SEMI_STALL:return stall>=1;case NEMESIS_ARCH_SUBSTITUTE_STALL:return sub;case NEMESIS_ARCH_RAIN_OFFENSE:case NEMESIS_ARCH_SUN_OFFENSE:case NEMESIS_ARCH_SNOW_OFFENSE:return weather&&abuse;case NEMESIS_ARCH_SANDSTORM_STALL:return weather&&stall;case NEMESIS_ARCH_TRICK_ROOM:return room&&slow;case NEMESIS_ARCH_TAILWIND_OFFENSE:return tail&&damage>=2;case NEMESIS_ARCH_PARAFLINCH:return para;case NEMESIS_ARCH_STORED_POWER:return stored;case NEMESIS_ARCH_CONTRARY_SWEEP:return contrary;case NEMESIS_ARCH_TRICK_ENCORE:return (all3&(F3_TRICK|F3_ENCORE))==(F3_TRICK|F3_ENCORE);case NEMESIS_ARCH_DESTINY_BOND:return (all3&F3_DESTINY)!=0;case NEMESIS_ARCH_VOLTTURN:return pivots>=2;case NEMESIS_ARCH_PRIORITY_SPAM:return priority>=2;default:return true;}}
