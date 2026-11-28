#include "genesis2/fauna.h"
#include "constants/species.h"

/* Ecological pools are curated by habitat, not inferred from elemental type.
 * Each record has a minimum geographical progression and rarity class. No
 * legendary, mythical, ultra-beast or fully evolved pseudo-legendary is in
 * the ambient fauna. Slot weights remain the game's native encounter weights. */
struct Candidate { uint16_t species; uint8_t progression, rarity, methods; };
struct Pool { const struct Candidate *mons; uint8_t count; };
#define M(species, tier, rarity) { SPECIES_##species, tier, rarity, UINT8_MAX }
#define POOL(name) {name, (uint8_t)(sizeof(name) / sizeof((name)[0]))}
static const struct Candidate sPlains[] = {
    M(ZIGZAGOON,0,0), M(POOCHYENA,0,0), M(BIDOOF,0,0), M(RATTATA,0,0),
    M(LILLIPUP,0,0), M(SENTRET,0,0), M(STARLY,0,0), M(PIDOVE,0,0),
    M(WOOLOO,0,0), M(SKWOVET,0,0), M(PATRAT,0,0), M(FLETCHLING,0,0),
    M(SHINX,0,1), M(MAREEP,0,1), M(NIDORAN_F,0,1), M(NIDORAN_M,0,1),
    M(DODUO,1,1), M(PONYTA,1,1), M(DEERLING,1,1), M(LITLEO,1,1),
    M(ABRA,1,2), M(EEVEE,2,2), M(RALTS,0,2), M(TAUROS,3,2),
    M(LINOONE,3,0), M(HERDIER,3,0), M(STARAVIA,3,1), M(MIGHTYENA,3,1)
};
static const struct Candidate sForest[] = {
    M(WURMPLE,0,0), M(CATERPIE,0,0), M(WEEDLE,0,0), M(SCATTERBUG,0,0),
    M(SEEDOT,0,0), M(SHROOMISH,0,0), M(LECHONK,0,0), M(HOOTHOOT,0,0),
    M(VENONAT,0,1), M(PARAS,0,1), M(PINECO,1,1), M(NINCADA,0,1),
    M(SLAKOTH,0,1), M(PHANTUMP,1,1), M(FOMANTIS,0,1), M(DEERLING,1,1),
    M(HERACROSS,2,2), M(SCYTHER,2,2), M(PIKACHU,1,2), M(FOONGUS,1,2),
    M(NUZLEAF,3,0), M(NOCTOWL,3,0), M(BRELOOM,4,1), M(BUTTERFREE,2,1)
};
static const struct Candidate sJungle[] = {
    M(ODDISH,0,0), M(BELLSPROUT,0,0), M(BUDEW,0,0), M(SEWADDLE,0,0),
    M(PARAS,0,0), M(BOUNSWEET,0,0), M(SPINARAK,0,0), M(VENIPEDE,0,0),
    M(AIPOM,1,1), M(TROPIUS,3,2), M(CARNIVINE,2,1), M(KECLEON,2,2),
    M(PASSIMIAN,3,2), M(ORANGURU,3,2), M(YANMA,1,1), M(MORELULL,1,1),
    M(GLOOM,3,0), M(WEEPINBELL,3,0), M(ARIADOS,3,1), M(ROSELIA,2,1)
};
static const struct Candidate sDesert[] = {
    M(SANDSHREW,0,0), M(DIGLETT,0,0), M(TRAPINCH,0,0), M(CACNEA,0,0),
    M(SANDILE,0,0), M(HIPPOPOTAS,0,0), M(HELIOPTILE,0,0), M(EKANS,0,0),
    M(BALTOY,1,1), M(SCRAGGY,1,1), M(DWEBBLE,0,1), M(SILICOBRA,1,1),
    M(SANDYGAST,1,1), M(RHYHORN,2,1), M(MARACTUS,2,2), M(SKORUPI,1,2),
    M(GIBLE,5,2), M(SANDSLASH,4,0), M(KROKOROK,4,1), M(VIBRAVA,6,1)
};
static const struct Candidate sTundra[] = {
    M(SNORUNT,0,0), M(SWINUB,0,0), M(VANILLITE,0,0), M(CUBCHOO,0,0),
    M(SNOM,0,0), M(SPHEAL,0,0), M(BERGMITE,0,0), M(SANDSHREW_ALOLA,0,0),
    M(DELIBIRD,1,1), M(SNEASEL,1,1), M(VULPIX_ALOLA,1,1), M(SNOVER,1,1),
    M(SMOOCHUM,0,1), M(AMAURA,4,2), M(LAPRAS,4,2), M(EISCUE,3,2),
    M(PILOSWINE,5,0), M(SEALEO,5,0), M(GLALIE,6,1), M(ABOMASNOW,6,1)
};
static const struct Candidate sWetland[] = {
    M(LOTAD,0,0), M(WOOPER,0,0), M(TYMPOLE,0,0), M(SHELLOS,0,0),
    M(PSYDUCK,0,0), M(POLIWAG,0,0), M(SURSKIT,0,0), M(AZURILL,0,0),
    M(CROAGUNK,1,1), M(STUNFISK,2,1), M(GOOMY,3,2), M(CHEWTLE,0,1),
    M(DUCKLETT,1,1), M(WOOPER_PALDEA,0,1), M(MARILL,1,1), M(CORPHISH,1,2),
    M(QUAGSIRE,4,0), M(PALPITOAD,4,0), M(GASTRODON,5,1), M(LOMBRE,3,1)
};
static const struct Candidate sAshland[] = {
    M(SLUGMA,0,0), M(NUMEL,0,0), M(ROLYCOLY,0,0), M(GEODUDE,0,0),
    M(KOFFING,0,0), M(SALANDIT,0,0), M(PONYTA,0,0), M(LITLEO,0,0),
    M(GROWLITHE,1,1), M(LITWICK,1,1), M(HOUNDOUR,1,1), M(MAGBY,0,1),
    M(TORKOAL,2,2), M(TURTONATOR,5,2), M(HEATMOR,3,2), M(CARKOL,3,1),
    M(MAGCARGO,5,0), M(CAMERUPT,5,1), M(WEEZING,5,1), M(MAGMAR,4,2)
};
static const struct Candidate sFreshwater[] = {
    M(MAGIKARP,0,0), M(GOLDEEN,0,0), M(WOOPER,0,0), M(POLIWAG,0,0),
    M(BARBOACH,0,0), M(SURSKIT,0,0), M(LOTAD,0,0), M(TYMPOLE,0,0),
    M(BUIZEL,1,1), M(CORPHISH,1,1), M(BASCULIN_RED_STRIPED,1,1), M(CARVANHA,2,1),
    M(FEEBAS,2,2), M(DRATINI,5,2), M(MARILL,1,1), M(PSYDUCK,1,1),
    M(SEAKING,5,0), M(WHISCASH,5,1), M(CRAWDAUNT,6,2), M(GYARADOS,6,2)
};
static const struct Candidate sColdWater[] = {
    M(MAGIKARP,0,0), M(SPHEAL,0,0), M(SEEL,0,0), M(SHELLDER,0,0),
    M(REMORAID,0,0), M(FINNEON,0,0), M(BASCULIN_RED_STRIPED,1,1), M(CHINCHOU,1,1),
    M(CLAUNCHER,2,1), M(EISCUE,3,1), M(LAPRAS,4,2), M(FEEBAS,2,2),
    M(SEALEO,5,0), M(DEWGONG,5,1), M(CLOYSTER,6,2), M(LANTURN,5,1)
};
static const struct Candidate sSaltwater[] = {
    M(TENTACOOL,0,0), {SPECIES_WINGULL,0,0,1u << G2_FAUNA_WATER}, M(FINNEON,0,0), M(REMORAID,0,0),
    M(WAILMER,1,0), M(HORSEA,0,0), M(KRABBY,0,0), M(FRILLISH,1,1),
    M(STARYU,1,1), M(CHINCHOU,1,1), M(CLAUNCHER,2,1), M(SKRELP,2,1),
    M(LUVDISC,2,1), M(ALOMOMOLA,3,2), M(RELICANTH,5,2), M(MANTYKE,1,2),
    M(TENTACRUEL,5,0), M(PELIPPER,4,0), M(SEADRA,5,1), M(LUMINEON,5,1)
};
static const struct Candidate sDeepWater[] = {
    M(CLAMPERL,0,0), M(CHINCHOU,0,0), M(REMORAID,0,0), M(FRILLISH,1,0),
    M(SKRELP,2,0), M(STARYU,1,0), M(HORSEA,0,0), M(TENTACOOL,0,0),
    M(INKAY,1,1), M(CLAUNCHER,2,1), M(LANTURN,4,1), M(SEADRA,4,1),
    M(RELICANTH,5,2), M(HUNTAIL,6,2), M(GOREBYSS,6,2), M(JELLICENT,6,2)
};
static const struct Candidate sCave[] = {
    M(ZUBAT,0,0), M(GEODUDE,0,0), M(WHISMUR,0,0), M(ROGGENROLA,0,0),
    M(NOIBAT,1,1), M(WOOBAT,0,0), M(NOSEPASS,1,1), M(CARBINK,2,1),
    M(ARON,1,1), M(SABLEYE,2,2), M(MAWILE,2,2), M(ONIX,2,1),
    M(DEINO,6,2), M(BAGON,6,2), M(GOLBAT,4,0), M(BOLDORE,4,0)
};
static const struct Candidate sRocks[] = {
    M(GEODUDE,0,0), M(ROGGENROLA,0,0), M(DWEBBLE,0,0), M(SHUCKLE,1,1),
    M(NOSEPASS,1,1), M(ARON,1,1), M(CARBINK,2,2), M(BINACLE,1,1),
    M(GRAVELER,4,0), M(BOLDORE,4,1), M(CRUSTLE,5,2)
};
static const struct Candidate sDesertRocks[] = {
    M(GEODUDE,0,0), M(DWEBBLE,0,0), M(SANDSHREW,0,0), M(DIGLETT,0,0),
    M(RHYHORN,2,0), M(SHUCKLE,1,1), M(NOSEPASS,1,1), M(BALTOY,1,1),
    M(ONIX,2,2), M(CARBINK,2,2), M(GRAVELER,4,0), M(CRUSTLE,5,2)
};
static const struct Candidate sAshRocks[] = {
    M(GEODUDE,0,0), M(ROLYCOLY,0,0), M(SLUGMA,0,0), M(ROGGENROLA,0,0),
    M(NOSEPASS,1,1), M(ARON,1,1), M(MAGBY,0,1), M(CARKOL,3,1),
    M(TORKOAL,2,2), M(CARBINK,2,2), M(GRAVELER,4,0), M(MAGCARGO,5,2)
};
static const struct Pool sLand[] = {
    POOL(sPlains), POOL(sForest), POOL(sJungle), POOL(sDesert),
    POOL(sTundra), POOL(sWetland), POOL(sAshland)
};

static uint32_t Hash(uint32_t value)
{
    value ^= value >> 16; value *= UINT32_C(0x7FEB352D);
    value ^= value >> 15; value *= UINT32_C(0x846CA68B);
    return value ^ (value >> 16);
}
static struct Pool HabitatPool(const struct G2_Habitat *h, unsigned area, uint8_t biome)
{
    if (area == G2_FAUNA_WATER || area == G2_FAUNA_FISHING
        || (area == G2_FAUNA_HIDDEN && (h->habitatFlags & G2_HABITAT_DEEP)))
    {
        if (h->habitatFlags & G2_HABITAT_DEEP) { const struct Pool p = POOL(sDeepWater); return p; }
        if (biome == G2_BIOME_TUNDRA) { const struct Pool p = POOL(sColdWater); return p; }
        if (h->habitatFlags & G2_HABITAT_SALTWATER) { const struct Pool p = POOL(sSaltwater); return p; }
        { const struct Pool p = POOL(sFreshwater); return p; }
    }
    if (h->habitatFlags & G2_HABITAT_CAVE) { const struct Pool p = POOL(sCave); return p; }
    if (area == G2_FAUNA_ROCKS)
    {
        if (biome == G2_BIOME_DESERT) { const struct Pool p = POOL(sDesertRocks); return p; }
        if (biome == G2_BIOME_ASHLAND) { const struct Pool p = POOL(sAshRocks); return p; }
        { const struct Pool p = POOL(sRocks); return p; }
    }
    return sLand[biome];
}

static unsigned Rarity(unsigned area, unsigned slot)
{
    if (area == G2_FAUNA_LAND) return slot < 6u ? 0u : slot < 10u ? 1u : 2u;
    if (area == G2_FAUNA_FISHING) return slot < 2u ? 0u : slot < 5u ? 1u : slot < 8u ? 1u : 2u;
    if (area == G2_FAUNA_HIDDEN) return 2u;
    return slot < 2u ? 0u : slot < 4u ? 1u : 2u;
}

static int Seen(const struct G2_FaunaSlot *out, unsigned slot, uint16_t species)
{
    unsigned i;
    for (i = 0; i < slot; ++i) if (out[i].species == species) return 1;
    return 0;
}

static uint16_t Select(const struct Pool *p, unsigned progression, unsigned rarity,
                       uint32_t hash, const struct G2_FaunaSlot *out, unsigned slot, unsigned area)
{
    unsigned pass, i, start = hash % p->count;
    /* First use an unused candidate of the requested rarity; lower rarity is
     * a safe fallback in early geography. Repeats only when its habitat pool
     * cannot fill every slot. Progression is never relaxed by this fallback. */
    for (pass = 0; pass < 4u; ++pass)
        for (i = 0; i < p->count; ++i)
        {
            const struct Candidate *c = &p->mons[(start + i) % p->count];
            if (c->progression > progression || c->rarity > rarity) continue;
            if (!(c->methods & (1u << area))) continue;
            if ((pass == 0u || pass == 2u) && c->rarity != rarity) continue;
            if (pass < 2u && Seen(out, slot, c->species)) continue;
            return c->species;
        }
    return 0;
}

static int AreaAvailable(const struct G2_Habitat *h, unsigned area)
{
    if (h->habitatFlags & G2_HABITAT_DEEP)
        return area != G2_FAUNA_LAND && area != G2_FAUNA_ROCKS;
    if ((area == G2_FAUNA_LAND || area == G2_FAUNA_HIDDEN) && (h->habitatFlags & G2_HABITAT_NO_LAND)) return 0;
    if ((area == G2_FAUNA_WATER || area == G2_FAUNA_FISHING) && (h->habitatFlags & G2_HABITAT_NO_WATER)) return 0;
    return 1;
}

size_t G2_FaunaBuild(const struct G2_Habitat *h, unsigned area,
                     struct G2_FaunaSlot *out, size_t capacity)
{
    static const uint8_t counts[G2_FAUNA_AREA_COUNT] = {12,5,5,10,3};
    static const uint8_t minima[] = {2,5,10,15,20,25,30,36,42};
    static const uint8_t maxima[] = {5,11,17,23,28,34,40,47,58};
    unsigned slot, count;
    uint32_t key;
    if (!h || !out || area >= G2_FAUNA_AREA_COUNT || h->biome >= G2_BIOME_COUNT
        || h->secondaryBiome >= G2_BIOME_COUNT || h->progression > 8u) return 0;
    if (!AreaAvailable(h,area)) return 0;
    count = counts[area];
    if (capacity < count) return 0;
    key = Hash(h->seed ^ h->regionKey ^ ((uint32_t)area + 1u) * UINT32_C(0x9E3779B1));
    for (slot = 0; slot < count; ++slot)
    {
        uint32_t hash = Hash(key ^ (slot + 1u) * UINT32_C(0x85EBCA77));
        uint8_t biome = (hash >> 24) < h->blend ? h->secondaryBiome : h->biome;
        struct Pool pool = HabitatPool(h, area, biome);
        unsigned rarity = Rarity(area, slot);
        out[slot].species = Select(&pool, h->progression, rarity, hash, out, slot, area);
        if (!out[slot].species) return 0;
        out[slot].minLevel = minima[h->progression];
        out[slot].maxLevel = maxima[h->progression];
        if (area == G2_FAUNA_FISHING && slot < 2u)
        {
            /* Old Rod retains its role even in late geographical regions. */
            if (out[slot].minLevel > 5u) out[slot].minLevel = 5u;
            if (out[slot].maxLevel > 15u) out[slot].maxLevel = 15u;
        }
    }
    return count;
}

uint8_t G2_FaunaRate(const struct G2_Habitat *h, unsigned area)
{
    if (!h || area >= G2_FAUNA_AREA_COUNT) return 0;
    if (area == G2_FAUNA_HIDDEN) return (h->habitatFlags & G2_HABITAT_DEEP) ? 1 : 0;
    if (area == G2_FAUNA_FISHING) return 35;
    if (area == G2_FAUNA_ROCKS) return 25;
    if (area == G2_FAUNA_WATER) return 4;
    return h->biome == G2_BIOME_JUNGLE || h->biome == G2_BIOME_WETLAND ? 24 : 20;
}

int G2_FaunaSpeciesFits(uint16_t species, const struct G2_Habitat *h, unsigned area)
{
    unsigned b, i;
    if (!h || area >= G2_FAUNA_AREA_COUNT || h->biome >= G2_BIOME_COUNT
        || h->secondaryBiome >= G2_BIOME_COUNT || h->progression > 8u || !species) return 0;
    if (!AreaAvailable(h,area)) return 0;
    for (b = 0; b < 2u; ++b)
    {
        struct Pool p = HabitatPool(h, area, b ? h->secondaryBiome : h->biome);
        if (b && !h->blend) break;
        for (i = 0; i < p.count; ++i)
            if (p.mons[i].species == species && p.mons[i].progression <= h->progression
                && (p.mons[i].methods & (1u << area))) return 1;
    }
    return 0;
}
#undef M
#undef POOL
