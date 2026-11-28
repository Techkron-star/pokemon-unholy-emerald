#include "genesis2/fauna.h"
#include "constants/species.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int Contains(const uint16_t *values, size_t count, uint16_t value)
{
    size_t i;
    for (i = 0; i < count; ++i) if (values[i] == value) return 1;
    return 0;
}

static uint32_t Digest(const struct G2_FaunaSlot *slots, size_t count)
{
    uint32_t hash = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < count; ++i)
    {
        hash = (hash ^ slots[i].species) * UINT32_C(16777619);
        hash = (hash ^ slots[i].minLevel) * UINT32_C(16777619);
        hash = (hash ^ slots[i].maxLevel) * UINT32_C(16777619);
    }
    return hash;
}

static void IndependentEcology(void)
{
    /* These authored expectation sets deliberately do not read the production
     * pools. They catch biome-index swaps, rarity leaks and sea/river mixing. */
    static const uint16_t coldCommon[] = {
        SPECIES_SNORUNT, SPECIES_SWINUB, SPECIES_VANILLITE, SPECIES_CUBCHOO,
        SPECIES_SNOM, SPECIES_SPHEAL, SPECIES_BERGMITE, SPECIES_SANDSHREW_ALOLA
    };
    static const uint16_t desertCommon[] = {
        SPECIES_SANDSHREW, SPECIES_DIGLETT, SPECIES_TRAPINCH, SPECIES_CACNEA,
        SPECIES_SANDILE, SPECIES_HIPPOPOTAS, SPECIES_HELIOPTILE, SPECIES_EKANS
    };
    static const uint16_t forestCommon[] = {
        SPECIES_WURMPLE, SPECIES_CATERPIE, SPECIES_WEEDLE, SPECIES_SCATTERBUG,
        SPECIES_SEEDOT, SPECIES_SHROOMISH, SPECIES_LECHONK, SPECIES_HOOTHOOT
    };
    static const uint16_t freshwaterCommon[] = {
        SPECIES_MAGIKARP, SPECIES_GOLDEEN, SPECIES_WOOPER, SPECIES_POLIWAG,
        SPECIES_BARBOACH, SPECIES_SURSKIT, SPECIES_LOTAD, SPECIES_TYMPOLE
    };
    static const uint16_t seaCommon[] = {
        SPECIES_TENTACOOL, SPECIES_WINGULL, SPECIES_FINNEON, SPECIES_REMORAID,
        SPECIES_WAILMER, SPECIES_HORSEA, SPECIES_KRABBY
    };
    struct G2_Habitat h = {0, 0x1234, G2_BIOME_TUNDRA, G2_BIOME_TUNDRA, 0, 0, 0};
    struct G2_FaunaSlot slots[G2_FAUNA_MAX_SLOTS];
    uint32_t seed;
    size_t i;
    for (seed = 0; seed < 512u; ++seed)
    {
        h.seed = seed;
        h.biome = h.secondaryBiome = G2_BIOME_TUNDRA;
        assert(G2_FaunaBuild(&h, G2_FAUNA_LAND, slots, 12) == 12);
        for (i = 0; i < 6; ++i) assert(Contains(coldCommon, 8, slots[i].species));
        h.biome = h.secondaryBiome = G2_BIOME_DESERT;
        assert(G2_FaunaBuild(&h, G2_FAUNA_LAND, slots, 12) == 12);
        for (i = 0; i < 6; ++i) assert(Contains(desertCommon, 8, slots[i].species));
        h.biome = h.secondaryBiome = G2_BIOME_FOREST;
        assert(G2_FaunaBuild(&h, G2_FAUNA_LAND, slots, 12) == 12);
        for (i = 0; i < 6; ++i) assert(Contains(forestCommon, 8, slots[i].species));
        h.habitatFlags = G2_HABITAT_FRESHWATER;
        assert(G2_FaunaBuild(&h, G2_FAUNA_WATER, slots, 12) == 5);
        for (i = 0; i < 2; ++i) assert(Contains(freshwaterCommon, 8, slots[i].species));
        h.habitatFlags = G2_HABITAT_SALTWATER;
        assert(G2_FaunaBuild(&h, G2_FAUNA_WATER, slots, 12) == 5);
        for (i = 0; i < 2; ++i) assert(Contains(seaCommon, 7, slots[i].species));
        for (i = 0; i < 5; ++i)
            assert(slots[i].species != SPECIES_LOTAD && slots[i].species != SPECIES_BARBOACH);
        assert(G2_FaunaBuild(&h, G2_FAUNA_FISHING, slots, 12) == 10);
        for (i = 0; i < 10; ++i) assert(slots[i].species != SPECIES_WINGULL);
        h.habitatFlags = 0;
    }
}

static void ProgressionAndEcotone(void)
{
    struct G2_Habitat h = {0, 32, G2_BIOME_DESERT, G2_BIOME_TUNDRA, 0, 0, 0};
    struct G2_FaunaSlot slots[12];
    uint32_t seed;
    unsigned before = 0, after = 0, cold = 0, sand = 0;
    for (seed = 0; seed < 1000u; ++seed)
    {
        size_t i;
        h.seed = seed; h.progression = 0; h.blend = 0;
        assert(G2_FaunaBuild(&h, G2_FAUNA_LAND, slots, 12) == 12);
        for (i = 0; i < 12; ++i)
        {
            assert(slots[i].minLevel == 2 && slots[i].maxLevel == 5);
            before += slots[i].species == SPECIES_GIBLE;
        }
        h.progression = 5;
        assert(G2_FaunaBuild(&h, G2_FAUNA_LAND, slots, 12) == 12);
        for (i = 0; i < 12; ++i) after += slots[i].species == SPECIES_GIBLE;
        h.progression = 0; h.blend = 127;
        assert(G2_FaunaBuild(&h, G2_FAUNA_LAND, slots, 12) == 12);
        for (i = 0; i < 6; ++i)
        {
            cold += slots[i].species == SPECIES_SNORUNT || slots[i].species == SPECIES_CUBCHOO;
            sand += slots[i].species == SPECIES_TRAPINCH || slots[i].species == SPECIES_CACNEA;
        }
    }
    assert(before == 0 && after > 0 && cold > 50 && sand > 50);
}

static void ExhaustiveContexts(void)
{
    static const size_t expected[] = {12,5,5,10,3};
    struct G2_FaunaSlot a[12], b[12], unused[12];
    uint32_t previous[G2_BIOME_COUNT] = {0};
    unsigned diversity[G2_BIOME_COUNT] = {0};
    uint32_t seed;
    unsigned biome, tier, area, medium;
    size_t constructions = 0;
    for (seed = 0; seed < 128u; ++seed)
        for (biome = 0; biome < G2_BIOME_COUNT; ++biome)
            for (tier = 0; tier <= 8u; ++tier)
                for (medium = 0; medium < 4u; ++medium)
                    for (area = 0; area < G2_FAUNA_AREA_COUNT; ++area)
                    {
                        struct G2_Habitat h = {seed, seed * 0x89u + 7u, (uint8_t)biome,
                            (uint8_t)((biome + 1u) % G2_BIOME_COUNT),
                            (uint8_t)(seed % 2u ? 127u : 0u), (uint8_t)tier,
                            (uint8_t)(medium == 0 ? G2_HABITAT_FRESHWATER : medium == 1
                                ? G2_HABITAT_SALTWATER : medium == 2 ? G2_HABITAT_DEEP : G2_HABITAT_CAVE)};
                        size_t n = G2_FaunaBuild(&h, area, a, 12), i;
                        unsigned nextArea = (area + 1u) % 5u;
                        assert(n == (medium == 2u && (area == G2_FAUNA_LAND || area == G2_FAUNA_ROCKS)
                            ? 0u : expected[area]));
                        /* Visiting arbitrary habitats in between cannot alter
                         * the fixed community or consume a hidden global RNG. */
                        ++h.regionKey;
                        assert(G2_FaunaBuild(&h, nextArea, unused, 12)
                            == (medium == 2u && (nextArea == G2_FAUNA_LAND || nextArea == G2_FAUNA_ROCKS)
                                ? 0u : expected[nextArea]));
                        --h.regionKey;
                        assert(G2_FaunaBuild(&h, area, b, 12) == n);
                        assert(memcmp(a,b,n*sizeof(*a)) == 0);
                        for (i = 0; i < n; ++i)
                        {
                            assert(a[i].species > SPECIES_NONE && a[i].species < NUM_SPECIES);
                            assert(a[i].minLevel > 0 && a[i].maxLevel <= 58);
                            assert(a[i].minLevel <= a[i].maxLevel);
                            assert(G2_FaunaSpeciesFits(a[i].species,&h,area));
                            if (tier == 0) assert(a[i].maxLevel <= 5);
                            if (area == G2_FAUNA_FISHING && i < 2u) assert(a[i].maxLevel <= 15);
                        }
                        if (!tier && !medium && !area)
                        {
                            uint32_t digest = Digest(a,n);
                            diversity[biome] += previous[biome] != digest;
                            previous[biome] = digest;
                        }
                        ++constructions;
                    }
    for (biome = 0; biome < G2_BIOME_COUNT; ++biome) assert(diversity[biome] > 100u);
    printf("Fauna: %zu deterministic ecological contexts validated\n", constructions);
}

static void InvalidInputs(void)
{
    struct G2_Habitat h = {0,0,G2_BIOME_FOREST,G2_BIOME_FOREST,0,0,0};
    struct G2_FaunaSlot slots[12], before[12];
    memset(slots, 0xAB, sizeof(slots));
    memcpy(before,slots,sizeof(slots));
    assert(!G2_FaunaBuild(&h,G2_FAUNA_LAND,slots,11));
    assert(!memcmp(slots,before,sizeof(slots)));
    assert(!G2_FaunaBuild(NULL,0,slots,12));
    assert(!G2_FaunaBuild(&h,0,NULL,12));
    assert(!G2_FaunaBuild(&h,99,slots,12));
    h.biome = UINT8_MAX;
    assert(!G2_FaunaBuild(&h,0,slots,12));
    h.biome = G2_BIOME_FOREST; h.progression = UINT8_MAX;
    assert(!G2_FaunaBuild(&h,0,slots,12));
    h.progression = 0; h.habitatFlags = G2_HABITAT_NO_LAND;
    assert(!G2_FaunaBuild(&h,G2_FAUNA_LAND,slots,12));
    h.habitatFlags = G2_HABITAT_NO_WATER;
    assert(!G2_FaunaBuild(&h,G2_FAUNA_WATER,slots,12));
    assert(!G2_FaunaBuild(&h,G2_FAUNA_FISHING,slots,12));
    assert(!memcmp(slots,before,sizeof(slots)));
    h.habitatFlags = G2_HABITAT_DEEP | G2_HABITAT_SALTWATER;
    assert(!G2_FaunaBuild(&h,G2_FAUNA_LAND,slots,12));
    assert(!G2_FaunaBuild(&h,G2_FAUNA_ROCKS,slots,12));
    assert(G2_FaunaBuild(&h,G2_FAUNA_HIDDEN,slots,12) == 3);
    assert(G2_FaunaRate(&h,G2_FAUNA_HIDDEN) == 1);
}

int main(void)
{
    clock_t start = clock();
    IndependentEcology();
    ProgressionAndEcotone();
    ExhaustiveContexts();
    InvalidInputs();
    printf("Fauna ecology, progression, ecotones and bounds: OK (%.3fs)\n",
           (double)(clock()-start)/CLOCKS_PER_SEC);
    return 0;
}
