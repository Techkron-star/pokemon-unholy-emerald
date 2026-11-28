#include "nemesis_database.h"
#include <string.h>
#define GET(Name,Field,Type) const Type *NemesisDB_##Name(const NemesisDataProvider*p,u16 id){return p&&p->Field&&id!=NEMESIS_NULL_ID&&id?p->Field(p->userdata,id):NULL;}
GET(Species,species_get,NemesisSpecies)
GET(Move,move_get,NemesisMove)
GET(Ability,ability_get,NemesisAbility)
GET(Item,item_get,NemesisItem)
u16 NemesisDB_TypeMul(const NemesisDataProvider*p,u8 a,u8 d){return p&&p->type_multiplier&&a<18&&d<18?p->type_multiplier(p->userdata,a,d):1000u;}
bool NemesisDB_CanLearn(const NemesisDataProvider*p,u16 s,u16 m){return NemesisDB_Species(p,s)&&NemesisDB_Move(p,m)&&p->species_can_learn&&p->species_can_learn(p->userdata,s,m);}
NemesisStatus NemesisDB_MoveLegal(const NemesisDataProvider*p,u16 s,u8 f,u16 m,u8 l,u16 g,bool*out){if(!out)return NEMESIS_ERR_INVALID_ARG;*out=false;if(!p||!l||l>100||!NemesisDB_Species(p,s)||!NemesisDB_Move(p,m))return NEMESIS_ERR_INVALID_ARG;if(p->move_legal)return p->move_legal(p->userdata,s,f,m,l,g,out);if(!p->species_can_learn)return NEMESIS_ERR_PROVIDER_MISSING;*out=NemesisDB_CanLearn(p,s,m);return NEMESIS_OK;}
#define INDEX(Name,field,lookup) NemesisStatus NemesisDB_##Name##IdAt(const NemesisDataProvider*p,u16 i,u16*out){u16 id;if(!out)return NEMESIS_ERR_INVALID_ARG;if(!p||!p->field##_count||!p->field##_id_at)return NEMESIS_ERR_PROVIDER_MISSING;if(i>=p->field##_count(p->userdata))return NEMESIS_ERR_NOT_FOUND;id=p->field##_id_at(p->userdata,i);if(!NemesisDB_##lookup(p,id))return NEMESIS_ERR_NOT_FOUND;*out=id;return NEMESIS_OK;}
INDEX(Species,species,Species)
INDEX(Move,move,Move)
bool NemesisDB_HasCatalog(const NemesisDataProvider*p){return p&&p->move_count&&p->move_id_at&&(p->move_legal||p->species_can_learn);}
static bool ready(const NemesisDataProvider*p){return p&&p->species_get&&p->move_get&&p->ability_get&&p->item_get&&p->type_multiplier;}
NemesisStatus NemesisEngine_Init(NemesisEngine*e,const NemesisDataProvider*p){NemesisStatus st;if(!e)return NEMESIS_ERR_INVALID_ARG;memset(e,0,sizeof(*e));e->magic=NEMESIS_ENGINE_MAGIC;e->version=NEMESIS_VERSION_WORD;st=NemesisProfiles_LoadDefaults(&e->profiles);if(st)return st;return NemesisEngine_SetProvider(e,p);}
NemesisStatus NemesisEngine_SetProvider(NemesisEngine*e,const NemesisDataProvider*p){if(!e||e->magic!=NEMESIS_ENGINE_MAGIC||e->version!=NEMESIS_VERSION_WORD)return NEMESIS_ERR_UNINITIALIZED;if(!ready(p))return NEMESIS_ERR_PROVIDER_MISSING;e->provider=*p;return NEMESIS_OK;}
bool NemesisEngine_IsReady(const NemesisEngine*e){return e&&e->magic==NEMESIS_ENGINE_MAGIC&&e->version==NEMESIS_VERSION_WORD&&e->profiles.count&&e->profiles.count<=32&&ready(&e->provider);}
