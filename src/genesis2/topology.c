#include "genesis2/world.h"
#include "genesis2/visuals.h"
#include "genesis2/forest.h"

#define G2_DONE_NODE UINT16_C(0xFFFE)

int G2_HasTopology(const struct G2_Map *m)
{
    return m && m->topology && m->catalog && m->catalog->modules && m->catalog->count;
}

static int Soft(const struct G2_Map *m, uint32_t k)
{
    uint16_t v = m->native[k], id = v & G2_ID_MASK;
    if (m->geography) return G2_GeographicCell(m,k);
    return (m->topology[k / 8u] & (1u << (k % 8u)))
        && (m->editable[k / 8u] & (1u << (k % 8u)))
        && !(v & G2_COLLISION_MASK) && (v & 0xF000u) == 0x3000u
        && (id == G2_GRASS || id == G2_TALL);
}

static uint16_t Neighbor(const struct G2_Map *m, const struct G2_Work *s, uint32_t k, unsigned d)
{
    uint32_t x;
    if (d==2) return k>=m->width ? (uint16_t)(k-m->width) : G2_NO_NODE;
    if (d==3) return k+m->width<(uint32_t)m->width*m->height ? (uint16_t)(k+m->width) : G2_NO_NODE;
    /* The geography BFS does not need heap positions. Reuse that workspace
     * as cached columns; four-neighbor walks no longer divide every edge. */
    x=m->geography ? s->position[k] : k%m->width;
    if (d==0 && x) return (uint16_t)(k-1u);
    if (d==1 && x+1u<m->width) return (uint16_t)(k+1u);
    return G2_NO_NODE;
}

static int Less(const struct G2_Work *s, uint16_t a, uint16_t b)
{
    return s->distance[a] < s->distance[b]
        || (s->distance[a] == s->distance[b] && a < b);
}

static void Swap(struct G2_Work *s, uint32_t a, uint32_t b)
{
    uint16_t v = s->heap[a];
    s->heap[a] = s->heap[b]; s->heap[b] = v;
    s->position[s->heap[a]] = (uint16_t)a;
    s->position[s->heap[b]] = (uint16_t)b;
}

static int Push(struct G2_Work *s, uint16_t node)
{
    uint32_t p = s->position[node];
    if (p == G2_DONE_NODE) return 1;
    if (p == G2_NO_NODE)
    {
        if (s->heapCount >= s->capacity) return 0;
        p = s->heapCount++;
        s->heap[p] = node; s->position[node] = (uint16_t)p;
    }
    while (p)
    {
        uint32_t parent = (p - 1u) / 2u;
        if (!Less(s, s->heap[p], s->heap[parent])) break;
        Swap(s, p, parent); p = parent;
    }
    return 1;
}

static uint16_t Pop(struct G2_Work *s)
{
    uint16_t node = s->heap[0];
    uint32_t p = 0;
    s->position[node] = G2_DONE_NODE;
    if (!--s->heapCount) return node;
    s->heap[0] = s->heap[s->heapCount]; s->position[s->heap[0]] = 0;
    for (;;)
    {
        uint32_t left = p * 2u + 1u, best = left;
        if (left >= s->heapCount) break;
        if (left + 1u < s->heapCount && Less(s, s->heap[left + 1u], s->heap[left])) ++best;
        if (!Less(s, s->heap[best], s->heap[p])) break;
        Swap(s, p, best); p = best;
    }
    return node;
}

static void Fallback(struct G2_Entry *e, struct G2_Work *s)
{
    e->plan.fallback = 1; e->plan.placementCount = 0;
    s->cursor = 0; e->phase = G2_PLAN_FALLBACK;
}

static int ModuleValid(const struct G2_Module *m)
{
    static const uint16_t tree[] = {0x31CEu,0x31CFu,0x35D6u,0x35D7u,0x35E6u,0x35E7u};
    uint32_t i, n = (uint32_t)m->width * m->height;
    if (!m->width || !m->height || n < 4 || n > G2_MODULE_MAX_CELLS
        || m->kind < G2_MODULE_TREE || m->kind > G2_MODULE_PUDDLE) return 0;
    if (m->kind == G2_MODULE_TREE && (m->width != 2u || m->height != 3u)) return 0;
    for (i = 0; i < n; ++i)
    {
        uint16_t v = m->cells[i];
        if ((v & G2_ID_MASK) >= 512u) return 0;
        if ((m->kind == G2_MODULE_TREE || m->kind == G2_MODULE_CLEARING) && (v & 0xF000u) != 0x3000u) return 0;
        if ((m->kind == G2_MODULE_POND || m->kind == G2_MODULE_ISLAND)
            && ((v & G2_COLLISION_MASK) || ((v>>12)!=1u && (v>>12)!=3u))) return 0;
        if (m->kind == G2_MODULE_TREE && v != tree[i]) return 0;
        if (m->kind == G2_MODULE_PUDDLE)
        {
            uint16_t id = v & G2_ID_MASK;
            if ((v & 0xFC00u) != 0x3000u || (id != G2_GRASS
                && id != 0xC8u && id != 0xC9u && id != 0xCAu
                && id != 0xD0u && id != 0xD1u && id != 0xD2u
                && id != 0xD8u && id != 0xD9u && id != 0xDAu)) return 0;
        }
        if (m->kind == G2_MODULE_CLEARING && (v & (G2_ID_MASK | G2_COLLISION_MASK)) != G2_GRASS) return 0;
    }
    return 1;
}

static int NativeTree(uint16_t value)
{
    switch (value & G2_ID_MASK)
    {
    case 0xEu: case 0xFu: case 0x16u: case 0x17u:
    case 0x1Du: case 0x1Eu: case 0x1Fu: case 0x25u: case 0x2Eu: case 0x2Fu:
    case 0xC6u: case 0xC7u: case 0xCEu:
    case 0x1C6u: case 0x1C7u: case 0x1CEu: case 0x1CFu:
    case 0x1D4u: case 0x1D5u: case 0x1D6u: case 0x1D7u:
    case 0x1DCu: case 0x1DDu: case 0x1DEu: case 0x1DFu:
    case 0x1E3u: case 0x1E4u: case 0x1E5u: case 0x1E6u: case 0x1E7u:
        return 1;
    default: return 0;
    }
}

static int CanPlace(const struct G2_Map *m, const struct G2_Entry *e,
                    uint32_t origin, const struct G2_Module *module)
{
    uint32_t x = origin % m->width, y = origin / m->width, dx, dy;
    if (!m->geography && module->kind>G2_MODULE_CLEARING) return 0;
    if (m->geography && module->kind == G2_MODULE_CLEARING) return 0;
    if (m->geography && module->kind == G2_MODULE_PUDDLE)
    {
        uint8_t biome=G2_CellBiome(m,e,e->seed,origin);
        if (biome==G2_BIOME_DESERT || biome==G2_BIOME_TUNDRA || biome==G2_BIOME_ASHLAND) return 0;
    }
    if (m->geography && m->geography->media[origin]!=(module->kind==G2_MODULE_ISLAND ? G2_MEDIUM_SEA : G2_MEDIUM_LAND)) return 0;
    /* Validate the immutable recipe once in MODULE_CHECK before READY. Here
     * only its bounded header is needed; no candidate ever publishes early. */
    if (!module->width || !module->height || module->kind<G2_MODULE_TREE || module->kind>G2_MODULE_PUDDLE
        || (uint32_t)module->width*module->height>G2_MODULE_MAX_CELLS
        || x + module->width > m->width
        || y + module->height > m->height) return 0;
    for (dy = 0; dy < module->height; ++dy)
        for (dx = 0; dx < module->width; ++dx)
        {
            uint32_t k = (y + dy) * m->width + x + dx;
            if (!(e->plan.flags[k] & G2_SOFT) || e->plan.owner[k] || k == e->encounterAnchor
                || !G2_SameDomain(m,origin,k)) return 0;
            if (m->geography && m->geography->media[k] != (module->kind==G2_MODULE_ISLAND ? G2_MEDIUM_SEA : G2_MEDIUM_LAND)) return 0;
            if (m->geography && (module->kind==G2_MODULE_POND || module->kind==G2_MODULE_TREE || module->kind==G2_MODULE_PUDDLE)
                && m->geography->elevations[k]!=3u) return 0;
            /* This catalog has a grass base. A dry/sandy biome needs its own
             * reviewed art, not a green-backed tree stamped onto sand. */
            if (module->kind!=G2_MODULE_ISLAND)
            {
                uint16_t value=e->tiles[k],id=value&G2_ID_MASK;
                /* Geography renders physical ground IDs, never appearance
                 * aliases. SOFT has already checked the immutable envelope. */
                if ((value&G2_COLLISION_MASK) || (id!=G2_GRASS && id!=G2_TALL
                    && (!m->geography || id!=G2_SAND))) return 0;
            }
            if (module->kind != G2_MODULE_CLEARING && module->kind != G2_MODULE_PUDDLE
                && (e->plan.flags[k] & (G2_PORT | G2_CORRIDOR))) return 0;
        }
    /* Include retained native crowns in the clearance, not just other new
     * modules: their visible leaves can extend above a colliding trunk. */
    for (dy = y ? y - 1u : 0; dy <= y + module->height && dy < m->height; ++dy)
        for (dx = x ? x - 1u : 0; dx <= x + module->width && dx < m->width; ++dx)
        {
            uint32_t k = dy * m->width + dx;
            if (e->plan.owner[k] || NativeTree(e->tiles[k])
                || (m->geography && m->geography->forest
                    && (m->geography->forest[k]==G2_FOREST_LONG_GRASS || m->geography->forest[k]==G2_FOREST_LONG_GRASS_ROOT)
                    && ((e->tiles[k]&G2_ID_MASK)==0x15u || (e->tiles[k]&G2_ID_MASK)==0x208u))) return 0;
        }
    return 1;
}

static uint16_t ModuleValue(const struct G2_Map *m, const struct G2_Entry *e,
                            const struct G2_Placement *p, const struct G2_Module *module,
                            uint32_t index)
{
    (void)m; (void)e; (void)p;
    return module->cells[index];
}

int G2_ModuleCellValid(const struct G2_Map *m, const struct G2_Entry *e,
                       uint32_t k, uint16_t value)
{
    uint32_t owner, x, y, ox, oy;
    const struct G2_Placement *p;
    const struct G2_Module *module;
    if (!G2_HasTopology(m) || !e->plan.owner || !e->plan.owner[k]) return 0;
    owner = e->plan.owner[k] - 1u;
    if (owner >= e->plan.placementCount) return 0;
    p = &e->plan.placements[owner];
    if (p->module >= m->catalog->count || p->origin >= (uint32_t)m->width * m->height) return 0;
    module = &m->catalog->modules[p->module];
    x = k % m->width; y = k / m->width;
    ox = p->origin % m->width; oy = p->origin / m->width;
    return ModuleValid(module) && Soft(m,k) && x >= ox && y >= oy
        && x - ox < module->width && y - oy < module->height
        && value == ModuleValue(m,e,p,module,(y - oy) * module->width + x - ox)
        && (module->kind == G2_MODULE_CLEARING || module->kind == G2_MODULE_PUDDLE
            || !(e->plan.flags[k] & (G2_PORT | G2_CORRIDOR)));
}

static int Passable(const struct G2_Map *m,const struct G2_Entry *e,uint32_t k)
{
    uint16_t v=e->tiles[k];
    if (v&G2_COLLISION_MASK) return 0;
    if (!m->geography) return 1;
    if (m->geography->media[k]==G2_MEDIUM_SEA) return (v>>12)==1u;
    return (v>>12)!=1u;
}

/* Every call performs one cell, one heap pop/4 relaxations, one parent step,
 * or one complete <=36-cell module. No unbounded flood or retry loop. */
void G2_PlanStep(struct G2_World *w, struct G2_Entry *e, const struct G2_Map *m)
{
    struct G2_Work *s = &w->work;
    struct G2_Plan *p = &e->plan;
    uint32_t n = (uint32_t)m->width * m->height, k = s->cursor;
    unsigned d;
    if (e->phase == G2_PLAN_INIT)
    {
        uint8_t flags = 0;
        s->position[k] = (uint16_t)(m->geography ? k%m->width : G2_NO_NODE);
        if (Soft(m,k))
        {
            flags = G2_SOFT; ++p->softCells;
            if (m->geography && m->geography->media[k]==G2_MEDIUM_DEEP
                && (G2_Hash(w->seed^UINT32_C(0x4252414E),(int32_t)(k%m->width),(int32_t)(k/m->width))&127u)==0)
                flags|=G2_BRANCH;
            for (d = 0; d < 4; ++d)
            {
                uint16_t j = Neighbor(m,s,k,d);
                if ((j == G2_NO_NODE && !(m->native[k]&G2_COLLISION_MASK))
                    || (j != G2_NO_NODE && !Soft(m,j) && !(m->native[j]&G2_COLLISION_MASK)
                        && (!m->geography || m->geography->media[j] == G2_MEDIUM_NONE
                            || m->geography->media[j] == m->geography->media[k])))
                    flags |= G2_PORT;
            }
        }
        p->flags[k] = flags; p->region[k] = 0; p->parent[k] = G2_NO_NODE; p->owner[k] = 0;
        s->distance[k] = UINT32_MAX;
        if (++s->cursor == n)
        {
            s->scan = 0; s->head = s->tail = 0; s->floodRegion = 0;
            e->phase = G2_PLAN_FLOOD;
        }
    }
    else if (e->phase == G2_PLAN_FLOOD)
    {
        if (s->head < s->tail)
        {
            uint32_t hash;
            k = s->queue[s->head++];
            hash = G2_Hash(w->seed ^ m->mapId ^ UINT32_C(0x524F4F54), (int32_t)k, 0);
            if (((p->flags[k] & G2_PORT) && !s->rootIsPort)
                || (((p->flags[k] & G2_PORT) != 0) == s->rootIsPort && hash < s->rootHash))
            { s->root = (uint16_t)k; s->rootHash = hash; s->rootIsPort = (p->flags[k] & G2_PORT) != 0; }
            for (d = 0; d < 4; ++d)
            {
                uint16_t j = Neighbor(m,s,k,d);
                if (j != G2_NO_NODE && (p->flags[j] & G2_SOFT) && !p->region[j] && G2_SameDomain(m,k,j))
                {
                    if (s->tail >= s->capacity) { Fallback(e,s); return; }
                    p->region[j] = s->floodRegion; s->queue[s->tail++] = j;
                }
            }
        }
        else if (s->scan < n)
        {
            if (s->floodRegion) s->roots[s->floodRegion - 1u] = s->root;
            k = s->scan++;
            if ((p->flags[k] & G2_SOFT) && !p->region[k])
            {
                if (p->regions >= n) { Fallback(e,s); return; }
                s->floodRegion = ++p->regions;
                s->root = (uint16_t)k; s->rootHash = UINT32_MAX; s->rootIsPort = 0;
                s->head = 0; s->tail = 1; s->queue[0] = (uint16_t)k; p->region[k] = s->floodRegion;
            }
        }
        else
        {
            if (s->floodRegion) s->roots[s->floodRegion - 1u] = s->root;
            s->cursor = 0; s->heapCount = 0; s->head=s->tail=0; e->phase = G2_PLAN_ROOTS;
        }
    }
    else if (e->phase == G2_PLAN_ROOTS)
    {
        if (k < p->regions)
        {
            uint16_t root = s->roots[k];
            s->distance[root] = 0; p->parent[root] = root;
            if (m->geography)
            {
                if (s->tail>=s->capacity) { Fallback(e,s); return; }
                s->queue[s->tail++]=root;
            }
            else if (!Push(s,root)) { Fallback(e,s); return; }
            ++s->cursor;
        }
        else e->phase = G2_PLAN_PATHS;
    }
    else if (e->phase == G2_PLAN_PATHS)
    {
        if (m->geography && s->head<s->tail)
        {
            uint32_t order;
            k=s->queue[s->head++];
            order=G2_Hash(w->seed^m->mapId,(int32_t)k,1)&3u;
            for (d=0;d<4;++d)
            {
                uint16_t j=Neighbor(m,s,k,(d+order)&3u);
                if (j==G2_NO_NODE || !(p->flags[j]&G2_SOFT) || p->region[j]!=p->region[k]
                    || s->distance[j]!=UINT32_MAX) continue;
                if (s->tail>=s->capacity) { Fallback(e,s); return; }
                s->distance[j]=s->distance[k]+1u; p->parent[j]=(uint16_t)k; s->queue[s->tail++]=j;
            }
        }
        else if (!m->geography && s->heapCount)
        {
            k = Pop(s);
            for (d = 0; d < 4; ++d)
            {
                uint16_t j = Neighbor(m,s,k,d);
                uint32_t cost, next, hash;
                if (j == G2_NO_NODE || !(p->flags[j] & G2_SOFT) || p->region[k] != p->region[j]) continue;
                hash = G2_Hash(w->seed ^ m->mapId ^ UINT32_C(0x50415448), j % m->width, j / m->width);
                /* Three bounded spatial grammars: clearings, winding woodland
                 * and alternating lanes. Geometry remains inside each domain. */
                cost = p->grammar == 0 ? 8u + (hash & 3u)
                     : p->grammar == 1 ? 3u + (hash & 31u)
                     : 5u + (hash & 7u) + (((j / m->width) / 3u) % 2u) * 12u;
                next = s->distance[k] + cost;
                if (next < s->distance[j])
                {
                    s->distance[j] = next; p->parent[j] = (uint16_t)k;
                    if (!Push(s,j)) { Fallback(e,s); return; }
                }
            }
        }
        else { s->scan = 0; s->trace = G2_NO_NODE; e->phase = G2_PLAN_TRACE; }
    }
    else if (e->phase == G2_PLAN_TRACE)
    {
        if (s->trace != G2_NO_NODE)
        {
            uint16_t parent;
            k = s->trace;
            if (p->flags[k] & G2_CORRIDOR) { s->trace = G2_NO_NODE; return; }
            p->flags[k] |= G2_CORRIDOR;
            parent = p->parent[k];
            if (parent == G2_NO_NODE || ++s->traceSteps > n) { Fallback(e,s); return; }
            s->trace = parent == k ? G2_NO_NODE : parent;
        }
        else if (s->scan < n)
        {
            k = s->scan++;
            if (p->flags[k] & (G2_PORT|G2_BRANCH)) { s->trace = (uint16_t)k; s->traceSteps = 0; }
        }
        else { s->cursor = 0; e->phase = G2_PLAN_PAINT; }
    }
    else if (e->phase == G2_PLAN_PAINT)
    {
        /* A root with no external ports is still a reserved reachable clearing. */
        if ((p->flags[k] & G2_SOFT) && p->parent[k] == k) p->flags[k] |= G2_CORRIDOR;
        if (m->geography && m->geography->media[k]==G2_MEDIUM_DEEP && (p->flags[k]&G2_SOFT))
        {
            int open=(p->flags[k]&G2_CORRIDOR)!=0;
            for (d=0;d<4;++d)
            {
                uint16_t j=Neighbor(m,s,k,d);
                if (j!=G2_NO_NODE && p->region[j]==p->region[k] && (p->flags[j]&G2_CORRIDOR)) open=1;
            }
            if (open) e->tiles[k]=G2_GroundCell(m,e,w->seed,k,(G2_Hash(w->seed,(int32_t)(k%m->width),(int32_t)(k/m->width))&3u)==0);
        }
        if (p->flags[k] & G2_CORRIDOR)
        {
            if (k != e->encounterAnchor)
            {
                if (m->geography) e->tiles[k]=G2_GroundCell(m,e,w->seed,k,0);
                else if ((e->tiles[k]&G2_ID_MASK)!=G2_SAND)
                    e->tiles[k]=(uint16_t)((m->native[k]&0xFC00u)|G2_GRASS);
            }
            ++p->corridorCells;
        }
        if (++s->cursor == n) { s->cursor = 0; e->phase = G2_PLAN_COMPOSE; }
    }
    else if (e->phase == G2_PLAN_COMPOSE)
    {
        uint32_t hash = G2_Hash(w->seed ^ m->mapId ^ UINT32_C(0x4D4F4455), (int32_t)k, 0);
        uint32_t threshold = p->grammar == 0 ? 64u : p->grammar == 1 ? 220u : 150u;
        const struct G2_Module *module = NULL;
        uint16_t moduleIndex = 0;
        /* At most one scan of a bounded validated catalog, never WFC/backtracking. */
        uint32_t j;
        for (j = 0; j < m->catalog->count; ++j)
        {
            uint16_t index = (uint16_t)((hash + j) % m->catalog->count);
            if (CanPlace(m,e,k,&m->catalog->modules[index]))
            { module = &m->catalog->modules[index]; moduleIndex = index; break; }
        }
        if (module && m->geography)
        {
            static const uint8_t trees[G2_BIOME_COUNT]={90,220,245,18,60,150,35};
            static const uint8_t ponds[G2_BIOME_COUNT]={45,80,150,4,50,230,10};
            static const uint8_t puddles[G2_BIOME_COUNT]={45,140,200,0,0,220,0};
            uint8_t biome=G2_CellBiome(m,e,w->seed,k);
            threshold=module->kind==G2_MODULE_TREE ? trees[biome]
                : module->kind==G2_MODULE_POND ? ponds[biome]
                : module->kind==G2_MODULE_PUDDLE ? puddles[biome]
                : module->kind==G2_MODULE_ISLAND ? 64u : threshold;
        }
        if (module && (hash & 255u) < threshold)
        {
            uint32_t dx, dy;
            uint16_t owner;
            if (p->placementCount >= p->placementCapacity) { Fallback(e,s); return; }
            p->placements[p->placementCount] = (struct G2_Placement){(uint16_t)k,moduleIndex};
            owner = ++p->placementCount;
            for (dy = 0; dy < module->height; ++dy)
                for (dx = 0; dx < module->width; ++dx)
                {
                    uint32_t target = (k / m->width + dy) * m->width + k % m->width + dx;
                    e->tiles[target] = ModuleValue(m,e,&p->placements[owner-1u],module,dy * module->width + dx);
                    p->owner[target] = owner; p->flags[target] |= G2_MODULE;
                }
        }
        if (++s->cursor == n) { s->cursor = 0; e->phase = G2_PLAN_NAV_INIT; }
    }
    else if (e->phase == G2_PLAN_NAV_INIT)
    {
        s->seen[k] = 0;
        if (++s->cursor == n)
        { s->scan = 0; s->head = s->tail = 0; s->cursor = 0; e->phase = G2_PLAN_NAV; }
    }
    else if (e->phase == G2_PLAN_NAV)
    {
        if (s->head < s->tail)
        {
            k = s->queue[s->head++];
            for (d = 0; d < 4; ++d)
            {
                uint16_t j = Neighbor(m,s,k,d);
                if (j != G2_NO_NODE && p->region[j] == p->region[k]
                    && !s->seen[j] && Passable(m,e,j))
                {
                    if (s->tail >= s->capacity) { Fallback(e,s); return; }
                    s->seen[j] = 1; s->queue[s->tail++] = j;
                }
            }
        }
        else if (s->scan < p->regions)
        {
            uint16_t root = s->roots[s->scan++];
            if (!Passable(m,e,root)) { Fallback(e,s); return; }
            s->head = 0; s->tail = 1; s->queue[0] = root; s->seen[root] = 1;
        }
        else { s->cursor = 0; e->phase = G2_PLAN_NAV_CHECK; }
    }
    else if (e->phase == G2_PLAN_NAV_CHECK)
    {
        if ((p->flags[k] & G2_SOFT)
            && (((p->flags[k] & G2_PORT) && !Passable(m,e,k))
                || (Passable(m,e,k) && !s->seen[k])))
        {
            if (!p->placementCount) { Fallback(e,s); return; }
            s->cursor = 0; e->phase = G2_PLAN_REPAIR;
        }
        else if (++s->cursor == n)
        { s->cursor = 0; e->phase = G2_PLAN_MODULE_CHECK; }
    }
    else if (e->phase == G2_PLAN_MODULE_CHECK)
    {
        if (k < p->placementCount)
        {
            const struct G2_Placement *place = &p->placements[k];
            const struct G2_Module *module;
            uint32_t dx,dy;
            if (place->module >= m->catalog->count) { e->phase = G2_FAILED; return; }
            module = &m->catalog->modules[place->module];
            if (!ModuleValid(module) || place->origin % m->width + module->width > m->width
                || place->origin / m->width + module->height > m->height)
            { e->phase = G2_FAILED; return; }
            for (dy = 0; dy < module->height; ++dy)
                for (dx = 0; dx < module->width; ++dx)
                {
                    uint32_t target = (place->origin / m->width + dy) * m->width + place->origin % m->width + dx;
                    if (p->owner[target] != k + 1u || !(p->flags[target] & G2_MODULE)
                        || !Soft(m,target) || !G2_SameDomain(m,place->origin,target)
                        || (module->kind!=G2_MODULE_CLEARING && module->kind!=G2_MODULE_PUDDLE
                            && (p->flags[target]&(G2_PORT|G2_CORRIDOR)))
                        || e->tiles[target]!=ModuleValue(m,e,place,module,dy*module->width+dx))
                    { e->phase = G2_FAILED; return; }
                }
            ++s->cursor;
        }
        else
        { e->phase = G2_VALIDATE; e->cursor = 0; e->crc = UINT32_MAX; e->changed = 0; p->digest = UINT32_C(2166136261); }
    }
    else if (e->phase == G2_PLAN_REPAIR)
    {
        const struct G2_Placement *place = &p->placements[p->placementCount - 1u];
        const struct G2_Module *module = &m->catalog->modules[place->module];
        uint32_t target = (place->origin / m->width + k / module->width) * m->width
                          + place->origin % m->width + k % module->width;
        e->tiles[target] = m->geography ? G2_GroundCell(m,e,w->seed,target,0) : G2_RenderCell(m,w->seed,target);
        if ((p->flags[target] & G2_CORRIDOR) && (e->tiles[target] & G2_ID_MASK) != G2_SAND)
            e->tiles[target] = (uint16_t)((e->tiles[target] & 0xFC00u) | G2_GRASS);
        p->owner[target] = 0; p->flags[target] &= (uint8_t)~G2_MODULE;
        if (++s->cursor == (uint32_t)module->width * module->height)
        { --p->placementCount; ++p->removedModules; s->cursor = 0; e->phase = G2_PLAN_NAV_INIT; }
    }
    else if (e->phase == G2_PLAN_FALLBACK)
    {
        e->tiles[k] = m->native[k];
        if (k == e->encounterAnchor) e->tiles[k] = m->native[k];
        p->flags[k] = 0; p->owner[k] = 0; p->region[k] = 0; p->parent[k] = G2_NO_NODE;
        if (++s->cursor == n)
        { e->phase = G2_VALIDATE; e->cursor = 0; e->crc = UINT32_MAX; e->changed = 0; p->digest = UINT32_C(2166136261); }
    }
}
