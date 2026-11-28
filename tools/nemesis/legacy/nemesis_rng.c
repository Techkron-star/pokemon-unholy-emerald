/* Nemesis v1.0, revised seed algorithm (revision 2). */
#include "nemesis_rng.h"

static u32 mix32(u32 x)
{
    x ^= x >> 16; x *= 0x7FEB352Du;
    x ^= x >> 15; x *= 0x846CA68Bu;
    x ^= x >> 16; return x;
}
static u32 rotl32(u32 x, unsigned k) { return (x << k) | (x >> (32u-k)); }
void NemesisRng_Init(NemesisRng *rng, u32 seed)
{
    u32 s = seed; int i;
    if (!rng) return;
    for (i=0; i<4; ++i) { s += 0x9E3779B9u; rng->s[i]=mix32(s); }
    if (!(rng->s[0]|rng->s[1]|rng->s[2]|rng->s[3])) rng->s[0]=1u;
}
u32 NemesisRng_Next(NemesisRng *rng)
{
    u32 result, t;
    if (!rng) return 0u;
    result=rotl32(rng->s[1]*5u,7u)*9u; t=rng->s[1]<<9;
    rng->s[2]^=rng->s[0]; rng->s[3]^=rng->s[1];
    rng->s[1]^=rng->s[2]; rng->s[0]^=rng->s[3];
    rng->s[2]^=t; rng->s[3]=rotl32(rng->s[3],11u);
    return result;
}
/* Bounded exact rejection: on budget exhaustion, return an error, not
 * a biased value. A valid initialized RNG is required. */
NemesisStatus NemesisRng_TryRange(NemesisRng *rng, u32 max_exclusive,
                                  u16 budget, u32 *out)
{
    u32 threshold, r;
    if (!rng || !out || !max_exclusive || !budget ||
        !(rng->s[0]|rng->s[1]|rng->s[2]|rng->s[3])) return NEMESIS_ERR_INVALID_ARG;
    threshold = (u32)(0u-max_exclusive) % max_exclusive;
    while (budget--) {
        r=NemesisRng_Next(rng);
        if (r>=threshold) { *out=r%max_exclusive; return NEMESIS_OK; }
    }
    return NEMESIS_ERR_CAPACITY;
}
/* Legacy API: exact rejection sampling; not a hard real-time API.
 * For strict budgets use TryRange. Preserve zero-bound behavior. */
u32 NemesisRng_Range(NemesisRng *rng, u32 max_exclusive)
{
    u32 out=0u;
    NemesisStatus status;
    if (!rng || !max_exclusive) return 0u;
    do { status=NemesisRng_TryRange(rng,max_exclusive,64u,&out); }
    while (status==NEMESIS_ERR_CAPACITY);
    return out;
}
u32 NemesisRng_HashCoord(u32 seed, s32 x, s32 y)
{
    return mix32(seed ^ ((u32)x*0x85EBCA6Bu) ^ ((u32)y*0xC2B2AE35u));
}
static u32 derive_one(const NemesisTrainerConfig *cfg, u8 stream)
{
    u32 h=cfg->world_seed;
    h=mix32(h ^ NEMESIS_VERSION_WORD);
    h=mix32(h ^ 0x4E4D5302u); /* domain + seed revision */
    h=mix32(h ^ cfg->trainer_id);
    h=mix32(h ^ ((u32)cfg->rebirth_index | ((u32)cfg->difficulty<<8) |
                 ((u32)cfg->player_progress<<16)));
    h=mix32(h ^ ((u32)cfg->reencounter_index | ((u32)cfg->profile_id<<8) |
                 ((u32)cfg->format<<24)));
    h=mix32(h ^ ((u32)cfg->genesis_entropy | ((u32)cfg->genesis_hostility<<8) |
                 ((u32)cfg->mutagen_concentration<<16)));
    h=mix32(h ^ (u32)cfg->world_rules_flags); /* no overlapping bits */
    return mix32(h ^ ((u32)stream*0x9E3779B9u)); /* zero seed is valid */
}
void NemesisSeeds_DeriveAll(const NemesisTrainerConfig *cfg, NemesisDerivedSeeds *out)
{
    if (!cfg || !out) return;
    out->archetype=derive_one(cfg,0); out->species_selection=derive_one(cfg,1);
    out->moves=derive_one(cfg,2); out->items=derive_one(cfg,3);
    out->nature_ev_iv=derive_one(cfg,4); out->mutations=derive_one(cfg,5);
    out->artifacts=derive_one(cfg,6); out->enchantments=derive_one(cfg,7);
    out->tactical_plan=derive_one(cfg,8);
}
NemesisStatus NemesisSeeds_ValidateVersion(u32 stored_version)
{
    return stored_version==NEMESIS_VERSION_WORD ? NEMESIS_OK : NEMESIS_ERR_VERSION_MISMATCH;
}
