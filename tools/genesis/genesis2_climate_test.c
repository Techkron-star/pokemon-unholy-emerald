#include "genesis2/climate.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static unsigned Difference(uint8_t a, uint8_t b)
{ return a > b ? (unsigned)a - b : (unsigned)b - a; }

static void Validate(const struct G2_ClimateSample *s)
{
    unsigned i, sum = 0;
    assert(s->dominant < G2_BIOME_COUNT);
    for (i = 0; i < G2_BIOME_COUNT; ++i)
    {
        sum += s->weights[i];
        assert(s->weights[i] <= s->weights[s->dominant]);
    }
    assert(sum == 255);
    assert(G2_ClimateSecondary(s) != s->dominant);
    assert(G2_ClimateBlend(s) <= 127);
}

int main(void)
{
    struct G2_ClimateSample a,b;
    unsigned seed, axis, maximum = 0, present[G2_BIOME_COUNT] = {0};
    unsigned homogeneous[G2_BIOME_COUNT] = {0}, diverse = 0;
    int32_t x,y;
    for (seed = 0; seed < 256u; ++seed)
    {
        unsigned counts[G2_BIOME_COUNT] = {0}, distinct = 0;
        for (y = -512; y <= 512; y += 64)
            for (x = -512; x <= 512; x += 64)
            {
                G2_ClimateSampleAt(seed,x,y,&a);
                G2_ClimateSampleAt(seed,x,y,&b);
                assert(memcmp(&a,&b,sizeof(a)) == 0);
                Validate(&a);
                ++counts[a.dominant]; ++present[a.dominant];
            }
        for (axis = 0; axis < G2_BIOME_COUNT; ++axis)
        {
            distinct += counts[axis] > 0;
            if (counts[axis] > 260u) ++homogeneous[axis];
        }
        diverse += distinct >= 4u;
        /* Includes both sides of lattice crossings and negative coordinates.
         * This asserts quantitative continuity, rather than sampling the
         * same point twice and calling it a seam check. */
        for (x = -260; x <= 260; ++x)
        {
            G2_ClimateSampleAt(seed,x,-129,&a);
            G2_ClimateSampleAt(seed,x+1,-129,&b);
            assert(Difference(a.temperature,b.temperature) <= 8);
            assert(Difference(a.moisture,b.moisture) <= 8);
            for (axis = 0; axis < G2_BIOME_COUNT; ++axis)
            {
                unsigned d = Difference(a.weights[axis],b.weights[axis]);
                if (d > maximum) maximum = d;
                assert(d <= 16);
            }
        }
    }
    for (axis = 0; axis < G2_BIOME_COUNT; ++axis)
    {
        assert(present[axis] > 100u);
        assert(homogeneous[axis] > 0u);
    }
    assert(diverse > 30u);
    /* Public coordinate API is total at int32 extrema; no signed shifts or
     * overflows at the native climate domain boundaries. */
    G2_ClimateSampleAt(UINT32_MAX,INT32_MIN,INT32_MAX,&a); Validate(&a);
    G2_ClimateSampleAt(0,INT32_MAX,INT32_MIN,&b); Validate(&b);
    G2_ClimateSampleAt(0,0,0,NULL);
    printf("Genesis climate: 256 seeds, all seven biomes, homogeneous and mixed worlds; max neighboring weight delta %u/255\n",maximum);
    return 0;
}
