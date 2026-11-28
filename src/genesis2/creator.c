#include "global.h"
#include "genesis2/creator.h"
#include "genesis2/runtime.h"
#include "genesis_route_first.h"
#include "difficulty.h"
#include "unholy_save.h"

/* Separate from the legacy 16-byte world identity. Byte-coded, no ABI padding. */
#define CREATOR_OFFSET (UNHOLY_SAVE4_GENESIS_OFFSET + 16u)
#define CREATOR_BYTES 12u
STATIC_ASSERT(CREATOR_OFFSET + CREATOR_BYTES <= UNHOLY_SAVE4_COFRADIA_OFFSET, CreatorRecordFitsSave4);
static EWRAM_DATA struct G2_CreatorConfig sPending = {0};
static EWRAM_DATA bool8 sPendingValid = FALSE;
static EWRAM_DATA const struct SaveBlock4 *sCheckedBlock = NULL;
static EWRAM_DATA u32 sCheckedCrc = 0;
static EWRAM_DATA u16 sCheckedFlags = 0;
static EWRAM_DATA u8 sCheckedConfig[CREATOR_BYTES] = {0};

void G2Creator_Defaults(struct G2_CreatorConfig *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->features = G2_CREATOR_FEATURES;
    cfg->hard = TRUE;
    cfg->spanish = TRUE;
    cfg->textSpeed = OPTIONS_TEXT_SPEED_FAST;
    cfg->animations = TRUE;
}

u32 G2Creator_ParseSeed(const char *text)
{
    u32 hash = 2166136261u, number = 0, base = 10, i = 0, n = 0;
    bool32 numeric = TRUE;
    if (text[0] == '0' && (text[1] == 'X' || text[1] == 'x'))
    {
        i = 2;
        base = 16;
    }
    for (; text[i]; ++i)
    {
        u32 digit;
        unsigned char c = text[i];
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
        else digit = base;
        if (digit >= base || number > (UINT32_MAX - digit) / base)
            numeric = FALSE;
        if (numeric) number = number * base + digit;
        ++n;
    }
    if (numeric && n) return number;
    for (i = 0; text[i]; ++i)
    {
        unsigned char c = text[i];
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        hash = (hash ^ c) * 16777619u;
    }
    return hash;
}

u32 G2Creator_DeriveSeed(u32 master, u32 domain)
{
    u32 x = master ^ domain;
    x ^= x >> 16; x *= 0x7FEB352Du;
    x ^= x >> 15; x *= 0x846CA68Bu;
    return x ^ (x >> 16);
}

static const u8 *ReadConfig(void)
{
    const struct SaveBlock4 *block = &gSaveBlock3Ptr->unholySave4;
    const u8 *p = block->payload + CREATOR_OFFSET;
    if (GAME_VERSION != VERSION_EMERALD || block->magic!=UNHOLY_SAVE4_MAGIC
        || block->version!=UNHOLY_SAVE4_VERSION
        || p[0] != 'G' || p[1] != 'W' || p[2] != 'C' || p[3] != 1
        || (p[4] & ~G2_CREATOR_FEATURES) || p[5] > 1 || p[6] > 1)
        return NULL;
    if (sCheckedBlock==block && sCheckedCrc==block->crc32 && sCheckedFlags==block->flags
        && memcmp(sCheckedConfig,p,CREATOR_BYTES)==0) return p;
    if (!UnholySave4_Validate(block)) return NULL;
    sCheckedBlock=block; sCheckedCrc=block->crc32; sCheckedFlags=block->flags;
    memcpy(sCheckedConfig,p,CREATOR_BYTES);
    return p;
}

bool32 G2Creator_TerrainLocked(void)
{
    return ReadConfig() != NULL;
}

bool32 G2Creator_TerrainIsNative(void)
{
    const u8 *p = ReadConfig();
    return p && p[5] == 1;
}

bool32 G2Creator_IsHard(void)
{
    const u8 *p = ReadConfig();
    return p && p[6] == 1;
}

u8 G2Creator_GetFeatureFlags(void)
{
    const u8 *p = ReadConfig();
    return p ? p[4] : G2_CREATOR_FEATURES;
}

void G2Creator_Begin(const struct G2_CreatorConfig *cfg)
{
    sPending = *cfg;
    sPendingValid = TRUE;
    G2_StartConfiguredWorld(cfg->seed, cfg->nativeTerrain);
}

void G2Creator_Cancel(void)
{
    sPendingValid = FALSE;
    sCheckedBlock=NULL;
    G2_CancelNewGame();
}

void G2Creator_WriteConfig(struct SaveBlock4 *block)
{
    u8 *p;
    if (!sPendingValid || !block) return;
    p = block->payload + CREATOR_OFFSET;
    memset(p, 0, CREATOR_BYTES);
    p[0] = 'G'; p[1] = 'W'; p[2] = 'C'; p[3] = 1;
    p[4] = sPending.features & G2_CREATOR_FEATURES;
    p[5] = !!sPending.nativeTerrain;
    p[6] = !!sPending.hard;
}

void G2Creator_ApplyOptions(void)
{
    if (!sPendingValid) return;
    gSaveBlock2Ptr->optionsGenesisTerrain = sPending.nativeTerrain
        ? GENESIS_TERRAIN_NATIVE : GENESIS_TERRAIN_BALANCED;
    gSaveBlock2Ptr->optionsLanguageSpanish = sPending.spanish;
    gSaveBlock2Ptr->optionsTextSpeed = sPending.textSpeed;
    gSaveBlock2Ptr->optionsBattleSceneOff = !sPending.animations;
}

void G2Creator_FinishNewGame(void)
{
    if (!sPendingValid) return;
    G2Creator_ApplyOptions();
    SetCurrentDifficultyLevel(sPending.hard ? DIFFICULTY_HARD : DIFFICULTY_NORMAL);
    sPendingValid = FALSE;
}
