#ifndef NEMESIS_RNG_H
#define NEMESIS_RNG_H
#include "nemesis_core.h"
typedef struct {u32 s[4];} NemesisRng;
void NemesisRng_Init(NemesisRng *rng,u32 seed);
u32 NemesisRng_Next(NemesisRng *rng);
u32 NemesisRng_Range(NemesisRng *rng,u32 max_exclusive);
NemesisStatus NemesisRng_TryRange(NemesisRng *rng,u32 max_exclusive,u16 budget,u32 *out);
u32 NemesisRng_HashCoord(u32 seed,s32 x,s32 y);
void NemesisSeeds_DeriveAll(const NemesisTrainerConfig *cfg,NemesisDerivedSeeds *out);
NemesisStatus NemesisSeeds_ValidateVersion(u32 stored_version);
#endif
