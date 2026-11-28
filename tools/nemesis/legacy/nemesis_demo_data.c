/* Synthetic fixtures, not a canonical Pokemon database. IDs deliberately sparse. */
#include "nemesis_demo_data.h"
#include <string.h>
#define NUM(a) ((u16)(sizeof(a)/sizeof((a)[0])))
#define X 65535u
static const NemesisSpecies sp[]={
{19,0,255,{30,56,35,25,35,72},{2,X,X},0},
{545,11,7,{60,100,89,55,69,112},{4,6,X},0},
{373,14,9,{95,135,80,110,80,100},{7,X,X},1},
{113,0,255,{250,5,5,35,105,50},{2,X,X},0},
{227,16,9,{65,80,140,40,70,70},{2,X,X},0},
{36,17,255,{95,70,73,95,90,60},{2,X,X},0},
{279,2,9,{60,50,100,95,70,65},{2,X,X},0},
{184,2,17,{100,50,80,60,80,50},{8,X,X},0},
{485,1,16,{91,90,106,130,106,77},{2,X,X},0},
{445,14,8,{108,130,95,80,85,102},{7,X,X},0},
{748,7,2,{50,63,152,53,142,35},{9,X,X},0},
{785,3,17,{70,115,85,95,75,130},{2,X,X},0},
{10001,14,9,{95,145,130,120,90,120},{7,X,X},2}};
#define M(id,t,c,p,pri,f,g,h,a,b,v) {id,t,c,p,100,15,pri,f,3,g,h,a,b,v}
static const NemesisMove mv[]={
M(2,0,2,0,4,F_PROTECT,0,0,0,0,0),M(3,0,2,0,0,0,0,F3_SUBSTITUTE,0,0,0),M(4,0,2,0,0,F_SETUP,0,0,2,0,0),M(5,0,2,0,0,F_PIVOT,F2_BATON_PASS,0,0,0,0),M(6,14,2,0,0,F_SETUP,0,0,1,0,1),M(7,10,2,0,0,F_SETUP,0,0,0,1,0),M(13,12,2,0,0,F_HAZARD,0,0,0,0,0),M(14,8,2,0,0,F_HAZARD,0,0,0,0,0),M(16,9,2,0,0,0,F2_REMOVE_HAZARD,0,0,0,0),M(18,1,1,90,0,0,0,0,0,0,0),M(23,2,1,80,0,0,0,F3_BURN,0,0,0),M(24,2,1,90,0,0,0,0,0,0,0),M(26,2,0,40,1,F_PRIORITY,0,0,0,0,0),M(27,3,1,90,0,0,0,0,0,0,0),M(29,3,1,70,0,F_PIVOT,0,0,0,0,0),M(30,5,1,90,0,0,0,0,0,0,0),M(37,14,0,80,0,F_CONTACT,0,0,0,0,0),M(39,8,0,100,0,0,0,0,0,0,0),M(46,11,0,70,0,F_PIVOT,0,0,0,0,0),M(49,0,2,0,0,F_RECOVER,0,0,0,0,0),M(50,9,2,0,0,F_RECOVER,0,0,0,0,0),M(54,7,2,0,0,F_STATUS,0,F3_TOXIC,0,0,0),M(56,3,2,0,0,F_STATUS,0,F3_PARALYSIS,0,0,0),M(59,0,0,0,0,0,F2_ENDEAVOR,0,0,0,0),M(60,0,0,40,1,F_PRIORITY,0,0,0,0,0),M(70,17,1,95,0,0,0,0,0,0,0),M(77,16,0,80,0,0,0,F3_FLINCH,0,0,0),M(84,15,2,0,0,0,0,F3_TAUNT,0,0,0),M(87,0,2,0,-6,0,F2_PHASING,0,0,0,0),M(88,0,2,0,0,0,0,F3_PERISH,0,0,0),M(89,0,2,0,0,0,F2_TRAP,0,0,0,0),M(90,10,2,0,0,0,F2_SCREEN,F3_REFLECT,0,0,0),M(91,10,2,0,0,0,F2_SCREEN,F3_LIGHT_SCREEN,0,0,0),M(92,2,2,0,0,0,F2_WEATHER_RAIN,0,0,0,0),M(99,7,1,90,0,0,0,0,0,0,0),M(301,9,0,100,0,0,0,0,0,0,0),M(302,11,0,80,0,0,0,0,0,0,0),M(303,2,0,90,0,0,0,0,0,0,0),M(304,0,1,90,0,0,0,0,0,0,0)};
static const NemesisAbility ab[]={{2,0},{4,0},{6,AB_SPEED_BOOST},{7,0},{8,AB_RAIN},{9,AB_REGENERATOR}};
static const NemesisItem it[]={{101,ITEM_SASH},{205,ITEM_RECOVERY},{333,ITEM_SCREEN},{987,0}};
static const u16 learn[][13]={{19,59,60,2,3,0},{545,2,3,4,5,46,302,0},{373,37,39,301,6,50,0},{113,49,54,2,3,304,56,0},{227,13,14,16,87,50,77,2,0},{36,90,91,7,70,49,56,2,88,89,0},{279,23,24,92,46,50,0},{184,26,303,70,92,0},{485,18,77,39,54,2,0},{445,37,39,6,13,0},{748,49,54,2,3,99,23,0},{785,27,29,70,56,90,91,0},{10001,37,39,301,0}};
#define FIND(fn,T,a) static const T*fn(void*u,u16 id){u16 i;(void)u;for(i=0;i<NUM(a);i++)if(a[i].id==id)return &a[i];return NULL;}
FIND(gs,NemesisSpecies,sp) FIND(gm,NemesisMove,mv) FIND(ga,NemesisAbility,ab) FIND(gi,NemesisItem,it)
#define CAT(field,a) static u16 field##_count(void*u){(void)u;return NUM(a);}static u16 field##_at(void*u,u16 i){(void)u;return i<NUM(a)?a[i].id:X;}
CAT(species,sp) CAT(move,mv) CAT(item,it)
static bool can(void*u,u16 s,u16 m){u16 i,j;(void)u;for(i=0;i<NUM(learn);i++)if(learn[i][0]==s){for(j=1;j<13&&learn[i][j];j++)if(learn[i][j]==m)return true;}return false;}
static NemesisStatus legal(void*u,u16 s,u8 f,u16 m,u8 l,u16 pr,bool*o){(void)pr;*o=!f&&l>0&&can(u,s,m);return NEMESIS_OK;}
static u16 tm(void*u,u8 a,u8 d){/* deliberately small fixture chart, neutral otherwise */(void)u;if((a==3&&d==8)||(a==0&&d==13))return 0;if((a==1&&(d==11||d==16))||(a==2&&(d==1||d==8))||(a==5&&(d==14||d==9||d==8))||(a==17&&d==14)||(a==8&&d==1))return 2000;if((a==1&&d==2)||(a==3&&d==14)||(a==14&&d==16)||(a==2&&d==2))return 500;return 1000;}
static u8 lev(void*u,const NemesisTrainerConfig*c){(void)u;return (u8)(c->player_progress>15?80:5+c->player_progress*5);}
static bool allowed(void*u,u16 id,const NemesisTrainerConfig*c){(void)u;(void)c;return id!=10001;}
static u16 mega(void*u,u16 id,const NemesisTrainerConfig*c){(void)u;return id==373&&c->player_progress>=5?987:0;}
void NemesisDemo_FillProvider(NemesisDataProvider*p){if(!p)return;memset(p,0,sizeof(*p));p->species_get=gs;p->move_get=gm;p->ability_get=ga;p->item_get=gi;p->type_multiplier=tm;p->species_can_learn=can;p->species_count=species_count;p->species_id_at=species_at;p->move_count=move_count;p->move_id_at=move_at;p->move_legal=legal;p->item_count=item_count;p->item_id_at=item_at;p->trainer_level=lev;p->species_allowed=allowed;p->mega_stone_for=mega;}
u16 NemesisDemo_SpeciesCount(void){return NUM(sp);}u16 NemesisDemo_MoveCount(void){return NUM(mv);}u16 NemesisDemo_AbilityCount(void){return NUM(ab);}u16 NemesisDemo_ItemCount(void){return NUM(it);}
