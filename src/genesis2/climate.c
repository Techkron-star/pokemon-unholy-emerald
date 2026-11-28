#include "genesis2/climate.h"
#include <stddef.h>

static uint32_t Hash(uint32_t seed, int32_t x, int32_t y)
{
    uint32_t h = seed ^ (uint32_t)x * UINT32_C(0x9E3779B1)
                      ^ (uint32_t)y * UINT32_C(0x85EBCA77);
    h ^= h >> 16; h *= UINT32_C(0x7FEB352D);
    h ^= h >> 15; h *= UINT32_C(0x846CA68B);
    return h ^ (h >> 16);
}

static uint32_t Smooth(uint32_t fraction)
{
    /* Q8 smoothstep with exact endpoints. Products fit in 32 bits. */
    return fraction * fraction * (768u - 2u * fraction) / 65536u;
}

static uint32_t Noise(uint32_t seed, int32_t x, int32_t y, unsigned shift)
{
    int32_t step = (int32_t)(1u << shift);
    int32_t gx = x / step - (x % step < 0);
    int32_t gy = y / step - (y % step < 0);
    uint32_t fx = Smooth(((uint32_t)x & ((uint32_t)step - 1u)) * 256u / (uint32_t)step);
    uint32_t fy = Smooth(((uint32_t)y & ((uint32_t)step - 1u)) * 256u / (uint32_t)step);
    uint32_t a = Hash(seed,gx,gy) & 255u, b = Hash(seed,gx + 1,gy) & 255u;
    uint32_t c = Hash(seed,gx,gy + 1) & 255u, d = Hash(seed,gx + 1,gy + 1) & 255u;
    uint32_t top = a * (256u - fx) + b * fx;
    uint32_t bottom = c * (256u - fx) + d * fx;
    return (top * (256u - fy) + bottom * fy) / 65536u;
}

static const uint8_t sPrototypes[G2_BIOME_COUNT][5] = {
    {150,105,100,170, 45}, /* plains */
    {130,185,125,175, 45}, /* forest */
    {225,230, 90,150, 55}, /* jungle */
    {225, 25,125,210, 65}, /* desert */
    { 25, 85,145,180, 35}, /* tundra */
    {165,235, 35,100, 40}, /* wetland */
    {225, 50,185,175,240}, /* ashland */
};

void G2_ClimateSampleAt(uint32_t seed, int32_t x, int32_t y,
                        struct G2_ClimateSample *out)
{
    static const uint32_t tags[5] = {
        UINT32_C(0x54454D50), UINT32_C(0x48554D49), UINT32_C(0x48454947),
        UINT32_C(0x434F4E54), UINT32_C(0x47454F54)
    };
    uint32_t values[5], scores[G2_BIOME_COUNT], remainders[G2_BIOME_COUNT];
    uint32_t total = 0, assigned = 0, regime, axis, biome;
    uint8_t *members[5];
    if (out == NULL) return;
    regime = Hash(seed ^ UINT32_C(0x52454749),0,0) & 15u;
    for (axis = 0; axis < 5u; ++axis)
    {
        uint32_t field = (Noise(seed ^ tags[axis],x,y,8) * 3u
                        + Noise(seed ^ tags[axis] ^ UINT32_C(0x1F123BB5),x,y,6)) / 4u;
        /* Seven of sixteen seed regimes favor a region-wide climate. The
         * others leave room for broad local climate differences. A desert
         * seed can therefore move the desert beyond its authored route. */
        values[axis] = regime < G2_BIOME_COUNT
            ? ((uint32_t)sPrototypes[regime][axis] * 3u + field) / 4u
            : field;
    }
    /* Elevation changes climate, not native collision/elevation layers. It
     * must never create an ocean or invalidate a town by itself. */
    {
        int32_t temperature = (int32_t)values[0] + (128 - (int32_t)values[2]) / 8;
        values[0] = temperature < 0 ? 0u : temperature > 255 ? 255u : (uint32_t)temperature;
    }
    members[0] = &out->temperature; members[1] = &out->moisture;
    members[2] = &out->elevation; members[3] = &out->continentalness;
    members[4] = &out->geothermal;
    for (axis = 0; axis < 5u; ++axis) *members[axis] = (uint8_t)values[axis];
    for (biome = 0; biome < G2_BIOME_COUNT; ++biome)
    {
        uint32_t distance = 0, score;
        for (axis = 0; axis < 5u; ++axis)
        {
            int32_t delta = (int32_t)values[axis] - sPrototypes[biome][axis];
            /* Temperature, moisture and geothermal drive the visible biome;
             * the other two axes shape the habitat within that biome. */
            uint32_t weight = axis == 0 || axis == 1 || axis == 4 ? 3u : 1u;
            distance += (uint32_t)(delta * delta) * weight;
        }
        /* Keep ample precision even far from every prototype. Coarse integer
         * inverse distances would visibly jump when a score changes 6->7.
         * 4096^2 * 255 still fits uint32_t, including the +1 below. */
        score = UINT32_C(16777216) / (4096u + distance);
        scores[biome] = score * score + 1u;
        total += scores[biome];
    }
    for (biome = 0; biome < G2_BIOME_COUNT; ++biome)
    {
        uint32_t scaled = scores[biome] * 255u;
        out->weights[biome] = (uint8_t)(scaled / total);
        remainders[biome] = scaled % total;
        assigned += out->weights[biome];
    }
    while (assigned < 255u)
    {
        uint32_t best = 0;
        for (biome = 1; biome < G2_BIOME_COUNT; ++biome)
            if (remainders[biome] > remainders[best]) best = biome;
        ++out->weights[best];
        remainders[best] = 0;
        ++assigned;
    }
    out->dominant = 0;
    for (biome = 1; biome < G2_BIOME_COUNT; ++biome)
        if (out->weights[biome] > out->weights[out->dominant]) out->dominant = (uint8_t)biome;
}

uint8_t G2_ClimateSecondary(const struct G2_ClimateSample *sample)
{
    uint32_t i, best;
    if (sample == NULL || sample->dominant >= G2_BIOME_COUNT) return G2_BIOME_PLAINS;
    best = sample->dominant == 0 ? 1u : 0u;
    for (i = 0; i < G2_BIOME_COUNT; ++i)
        if (i != sample->dominant && sample->weights[i] > sample->weights[best]) best = i;
    return (uint8_t)best;
}

uint8_t G2_ClimateBlend(const struct G2_ClimateSample *sample)
{
    uint32_t second, sum;
    if (sample == NULL || sample->dominant >= G2_BIOME_COUNT) return 0;
    second = sample->weights[G2_ClimateSecondary(sample)];
    sum = second + sample->weights[sample->dominant];
    return (uint8_t)(sum ? second * 255u / sum : 0u);
}
