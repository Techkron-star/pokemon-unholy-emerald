#include "genesis2/world.h"
#include "genesis2/visuals.h"
#include "genesis2/forest.h"

int G2_GeographicCell(const struct G2_Map *m, uint32_t k)
{
    return m && m->geography && m->geography->regions && m->geography->regions[k];
}
int G2_SameDomain(const struct G2_Map *m, uint32_t a, uint32_t b)
{
    return !m->geography || (m->geography->regions[a]
        && m->geography->regions[a] == m->geography->regions[b]);
}
uint8_t G2_CellBiome(const struct G2_Map *m, const struct G2_Entry *e, uint32_t seed, uint32_t k)
{
    struct G2_ClimateSample fresh;
    const struct G2_ClimateSample *c = &fresh;
    uint32_t x = k % m->width, y = k / m->width, roll, second, main;
    uint8_t alternative;
    if (e && e->biomes && e->biomes[k]<G2_BIOME_COUNT) return e->biomes[k];
    if (e && e->climates)
    {
        uint32_t cx = ((uint32_t)m->worldX & 7u) + x;
        uint32_t cy = ((uint32_t)m->worldY & 7u) + y;
        uint32_t q=(cy/8u)*e->climateWidth+cx/8u;
        G2_ClimateInterpolate4(&e->climates[q],&e->climates[q+1u],
            &e->climates[q+e->climateWidth],&e->climates[q+e->climateWidth+1u],
            (uint8_t)((cx&7u)*32u),(uint8_t)((cy&7u)*32u),&fresh);
    }
    else G2_ClimateSampleAt(seed,m->worldX + (int32_t)x,m->worldY + (int32_t)y,&fresh);
    /* Spatial ordered mixing: ecotones occupy patches, not changing random
     * cells on every entry. Strong climate weights give homogeneous biomes. */
    roll = G2_Hash(seed ^ UINT32_C(0x45434F54),
                   (m->worldX + (int32_t)x) / 3, (m->worldY + (int32_t)y) / 3) % 255u;
    alternative = G2_ClimateSecondary(c);
    second = c->weights[alternative]; main = c->weights[c->dominant];
    if (!(second * 2u > main && main && roll < (second * 2u - main) * 127u / main)) alternative=c->dominant;
    if (e && e->biomes) e->biomes[k]=alternative;
    return alternative;
}
uint16_t G2_GroundCell(const struct G2_Map *m, const struct G2_Entry *e,
                       uint32_t seed, uint32_t k, int encounter)
{
    const struct G2_Geography *g = m->geography;
    uint16_t floor, elevation = m->native[k] & 0xF000u;
    uint8_t biome, medium;
    if (!g) return G2_RenderCell(m,seed,k);
    medium = g->media[k];
    if (medium == G2_MEDIUM_SEA) return m->native[k];
    if (medium == G2_MEDIUM_DEEP)
        return (uint16_t)(0x3000u | (encounter ? 0x281u : 0x2A9u));
    if (medium != G2_MEDIUM_LAND) return m->native[k];
    if (g->elevations) elevation = (uint16_t)((uint16_t)g->elevations[k] << 12);
    biome = G2_CellBiome(m,e,seed,k);
    floor = encounter ? G2_TALL : biome == G2_BIOME_DESERT ? G2_SAND : G2_GRASS;
    return (uint16_t)(elevation | floor);
}
int G2_GroundValue(const struct G2_Map *m, uint32_t k, uint16_t value)
{
    uint32_t i;
    const struct G2_Geography *g = m->geography;
    uint16_t id = value & G2_ID_MASK;
    if (!g || !(m->editable[k / 8u] & (1u << (k % 8u)))) return value == m->native[k];
    if (g->media[k] == G2_MEDIUM_SEA) return value == m->native[k];
    if (g->media[k] == G2_MEDIUM_DEEP)
        return value == m->native[k] || value == 0x3281u || value == 0x32A9u || value==0x0613u;
    if (value & G2_COLLISION_MASK) return 0;
    if ((value >> 12) != (g->elevations ? g->elevations[k] : m->native[k] >> 12)) return 0;
    if (id == G2_GRASS || id == G2_TALL || id == G2_SAND) return 1;
    if (g->visual)
        for (i = 0; i < G2_BIOME_COUNT; ++i)
            if ((g->visual->styleMask & (1u << i))
                && (id == g->visual->styles[i].floor || id == g->visual->styles[i].tall)) return 1;
    return 0;
}

uint16_t G2_VisualCell(const struct G2_Map *m, const struct G2_Entry *e, uint32_t k)
{
    const struct G2_Geography *g=m->geography;
    uint16_t id=e->tiles[k]&G2_ID_MASK;
    uint8_t biome;
    if (!g || !g->visual) return id;
    biome=G2_CellBiome(m,e,e->seed,k);
    if (e->plan.owner && e->plan.owner[k])
    {
        const struct G2_Placement *p=&e->plan.placements[e->plan.owner[k]-1u];
        const struct G2_Module *module=&m->catalog->modules[p->module];
        if (module->kind==G2_MODULE_TREE)
        {
            biome=G2_CellBiome(m,e,e->seed,p->origin);
            /* The crown is passable but belongs to the same complete tree.
             * Remap all six shapes with its origin biome, including the tip. */
            if (!(g->visual->styleMask & (1u<<biome))) return id;
            return g->visual->remap ? g->visual->remap[(uint32_t)biome*512u+id] : id;
        }
    }
    if (!e->plan.owner || !e->plan.owner[k])
        id=G2_ForestVisualId(g->forest,m->native,e->tiles,m->width,m->height,k,id);
    if (!(g->visual->styleMask & (1u<<biome))) return id;
    if (id==0x208u && g->visual->longGrassRoots
        && g->visual->longGrassRoots[biome]!=G2_VISUAL_NO_METATILE)
        return g->visual->longGrassRoots[biome];
    /* Only plain generated ground selects the biome floor. Native soil
     * edges (002), signs (003), flowers (004) and tree crowns (00E/00F)
     * need their complete original shape, even on protected event islands.
     * The per-metatile remap below can recolor natural art without erasing it. */
    if (id==G2_GRASS || id==G2_SAND)
        return g->visual->styles[biome].floor;
    if (id==G2_TALL) return g->visual->styles[biome].tall;
    if (id<512u && g->visual->remap) return g->visual->remap[(uint32_t)biome*512u+id];
    return id;
}
