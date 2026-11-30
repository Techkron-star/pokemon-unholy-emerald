"""Natural movement envelopes and immutable event islands.

Native components are contracts, not layout templates: natural obstacles in an
unambiguous component may become ground, and its ground may become obstacles.
Directions, bridges, HM boundaries and event islands remain authored.
"""
from collections import deque
import re
from genesis_bake import load_words
from genesis2_event_islands import event_islands
from genesis2_forest_regions import forest_regions, SMALL_BODIES
from genesis2_progression import component_signatures, refine_regions
from genesis2_visuals import tileset_folder

LAND, SEA, DEEP, CAVE = 1, 2, 3, 4
# Reviewed General nature. In particular 1DB is a gym door, not a tree.
TREES = {0x1D4,0x1D5,0x1D6,0x1D7,0x1DC,0x1DD,0x1DE,0x1DF,
         0x1E4,0x1E5,0x1E6,0x1E7} | SMALL_BODIES
FLOORS = {0x001,0x002,0x003,0x004,0x00D,0x00E,0x00F,0x119,0x121,0x129,
          0x1C6,0x1C7,0x1CE,0x1CF,0x1D0,0x1D1,0x1D2,0x1D8,0x1D9,0x1DA,
          0x1E0,0x1E1,0x1E2}

def forest_footprints(words,w,h):
    """Native crowns are vertical strips of matched left/right pieces.

    Reserve a complete strip when an authored island clips any of it. A
    forest edge may share leaves across trees; the strip retains its native
    top, intermediate crown and bottom instead of leaving half a trunk.
    """
    # The passable crown row is still part of the tree graphic. Forest
    # continuation and exterior pieces may pair across variants, e.g. D4/D7.
    rows = (({0x1C6, 0x1CE}, {0x1C7, 0x1CF}),
            ({0x1D4, 0x1D6}, {0x1D5, 0x1D7}),
            ({0x1DC, 0x1DE}, {0x1DD, 0x1DF}),
            ({0x1E4, 0x1E6}, {0x1E5, 0x1E7}))
    roles = {mid: (row, side) for row, halves in enumerate(rows)
             for side, ids in enumerate(halves) for mid in ids}
    cells = {k for k, v in enumerate(words) if v & 1023 in roles or v & 1023 in TREES}
    parent = {k: k for k in cells}
    def root(k):
        while parent[k] != k:
            parent[k] = parent[parent[k]]
            k = parent[k]
        return k
    def join(a, b):
        parent[root(a)] = root(b)
    for k in sorted(cells):
        role = roles.get(words[k] & 1023)
        if role is None:
            continue
        below = roles.get(words[k+w] & 1023) if k+w < w*h else None
        if k+w in cells and below is not None and role[1] == below[1]:
            join(k, k+w)
        right = roles.get(words[k+1] & 1023) if k%w+1 < w else None
        if k+1 in cells and role[1] == 0 and right == (role[0], 1):
            join(k, k+1)
    groups={}
    for k in cells:groups.setdefault(root(k),set()).add(k)
    return list(groups.values())


def progression(name):
    fixed={'LittlerootTown':0,'OldaleTown':0,'PetalburgCity':0,'PetalburgWoods':0,
           'RustboroCity':1,'DewfordTown':1,'SlateportCity':2,'MauvilleCity':2,
           'VerdanturfTown':2,'FallarborTown':3,'LavaridgeTown':3,'FortreeCity':5,
           'LilycoveCity':6,'MossdeepCity':6,'SootopolisCity':7,'PacifidlogTown':7,
           'EverGrandeCity':8}
    if name in fixed:return fixed[name]
    m=re.search(r'Route(1\d\d)',name)
    if m:
        n=int(m[1])
        return 0 if n<=104 else 1 if n<=109 else 2 if n<=110 else 3 if n<=115 else 1 if n==116 else 2 if n==117 else 5 if n<=120 else 6 if n<=125 else 7
    return 6

def extract_envelope(root,name,meta,layout,words):
    w,h=layout['width'],layout['height'];n=w*h
    deep=meta.get('map_type')=='MAP_TYPE_UNDERWATER'
    city=meta.get('map_type') in {'MAP_TYPE_TOWN','MAP_TYPE_CITY'}
    cave=meta.get('map_type')=='MAP_TYPE_UNDERGROUND' and name!='PetalburgWoods'
    if cave:return None
    attrs=load_words(root/'data/tilesets/primary/general/metatile_attributes.bin')
    attrs=tuple(attrs)+tuple(load_words(tileset_folder(root,layout['secondary_tileset'])/'metatile_attributes.bin'))
    long_grass=layout['secondary_tileset']=='gTileset_Fortree'
    secondary=layout['secondary_tileset']=='gTileset_Underwater'
    # Unreviewed secondary terrain is protected, including bridges/buildings.
    floor={k for k,v in enumerate(words) if not v&0xC00 and (
        (not deep and (v&1023 in FLOORS or (long_grass and v&1023 in (0x15,0x208))) and v>>12 in (0,3,4)) or
        (not deep and v&1023<512 and attrs[v&1023]&255 in (0x10,0x15) and v>>12==1) or
        (deep and secondary and v&1023 in (0x281,0x2A9) and v>>12==3))}
    medium=[0]*n; elevations=[v>>12 for v in words]
    for k in floor:
        medium[k]=DEEP if deep else SEA if (attrs[words[k]&1023]&255 in (0x10,0x15)) else LAND
    # Label native movement before expanding into original forest. Distinct
    # elevation/component contracts are never joined by a generated shortcut.
    regions=[0]*n;component=0
    def neighbors(k):
        x,y=k%w,k//w
        return [j for j,ok in ((k-1,x>0),(k+1,x+1<w),(k-w,y>0),(k+w,y+1<h)) if ok]
    for k in sorted(floor):
        if regions[k]:continue
        component+=1;regions[k]=component;q=deque([k]);elevation=words[k]>>12
        while q:
            a=q.popleft()
            for b in neighbors(a):
                if b in floor and not regions[b] and medium[b]==medium[k] and words[b]>>12==elevation:
                    regions[b]=component;q.append(b)
    # Immutable authored islands include physical area for actors, arrival,
    # triggers and scripted tile mutations, not only the trigger coordinate.
    locked=set()
    def lock(x,y,rx,ry=None):
        ry=rx if ry is None else ry
        locked.update(b*w+a for b in range(max(0,y-ry),min(h,y+ry+1)) for a in range(max(0,x-rx),min(w,x+rx+1)))
    for field,radius in (('object_events',2),('warp_events',2),('coord_events',2),('bg_events',1)):
        for e in meta.get(field,[]):
            sight=max(0,int(e.get('trainer_sight_or_berry_tree_id',0))-1) if e.get('trainer_type','TRAINER_TYPE_NONE')!='TRAINER_TYPE_NONE' else 0
            rx=max(radius,sight)+int(e.get('movement_range_x',0));ry=max(radius,sight)+int(e.get('movement_range_y',0))
            lock(e['x'],e['y'],rx,ry)
    script=(root/'data/maps'/name/'scripts.inc').read_text()
    for x,y in re.findall(r'\bsetmetatile\s+(\d+)\s*,\s*(\d+)',script):lock(int(x),int(y),2)
    for x,y in re.findall(r'\bsetobjectxy(?:perm)?\s+[^,\n]+,\s*(\d+)\s*,\s*(\d+)',script):lock(int(x),int(y),4)
    if name=='Route101':
        # Entire reviewed rescue choreography and the player's exit guards.
        locked.update(y*w+x for y in range(10,h) for x in range(min(w,15)))
    event_locked,event_reasons=event_islands(root,name,meta,w,h)
    locked.update(event_locked)
    # Natural directional/HM mechanics (ledge, current, waterfall, stairs,
    # bridge) and their approach/landing must retain their exact surroundings.
    for k,v in enumerate(words):
        tid=v&1023
        if tid<512 and attrs[tid]&255 not in (0,2,0x10,0x15) and not (long_grass and tid==0x15):
            lock(k%w,k//w,2)
    forest_info=forest_regions(words,w,h,long_grass=long_grass)
    forest=forest_info.footprints if not deep else []
    locked.update(forest_info.reserved)
    for group in forest:
        if group&locked or any(k%w in (0,w-1) or k//w in (0,h-1) for k in group):locked.update(group)
    # Geometry may expand into neutral original forest, never roofs or cliffs.
    obstacles={k for k,v in enumerate(words) if not city and not deep and v&1023 in TREES and v&0xC00}
    if deep and secondary:obstacles={k for k,v in enumerate(words) if v&1023==0x213 and v&0xC00}
    if not city:
        dist=[-1]*n;q=deque()
        for k in floor:dist[k]=0;q.append(k)
        while q:
            a=q.popleft()
            for b in neighbors(a):
                if b not in obstacles or b in locked or dist[b]>=0:continue
                if not deep and medium[a]!=LAND:continue
                labels={regions[j] for j in neighbors(b) if dist[j]>=0 and regions[j]}
                if len(labels)!=1:continue
                regions[b]=regions[a];medium[b]=medium[a];elevations[b]=elevations[a];dist[b]=dist[a]+1;q.append(b)
        # A one-cell neutral separator prevents different authored components
        # being joined even after both expand through a former forest barrier.
        for k in obstacles:
            if regions[k] and any(regions[j] and regions[j]!=regions[k] for j in neighbors(k)):
                regions[k]=0;medium[k]=0
    # Preserve the finite story/HM partitions as well as native elevations.
    # In particular, opening a forest cannot go around Aqua or a Cut gate.
    regions=refine_regions(regions,component_signatures(root,name,meta,layout,words),w,h)
    editable=bytearray((n+7)//8)
    for k in range(n):
        x,y=k%w,k//w
        # Boundary remains the authored movement interface; appearance may
        # change there and its connection preview is published from cache.
        if k in locked or not regions[k] or x==0 or y==0 or x==w-1 or y==h-1:
            regions[k]=0
        elif k in floor or k in obstacles:
            editable[k//8]|=1<<(k%8)
        else:regions[k]=0
    for group in forest:
        active={k for k in group if editable[k//8]&(1<<(k%8))}
        if active and (active!=group or len({regions[k] for k in group})!=1):
            for k in active:
                editable[k//8]&=~(1<<(k%8));regions[k]=0
    if city or event_reasons:
        # City geometry/buildings stay fixed. Terrain visuals can blend right
        # up to buildings because appearance never changes movement behavior.
        regions=[0]*n
    if event_reasons:
        editable=bytearray(len(editable))
    # Its sparse native trees all touch protected slope/HM art. Keep the
    # reviewed Jagged Pass climate/fauna/appearance, with no physical edits.
    if not any(editable) and not event_reasons and name!='JaggedPass':return None
    return dict(eventReasons=event_reasons,regions=regions,media=medium,elevations=elevations,editable=list(editable),forest=forest_info.parts,
                progression=progression(name),flags=(1 if city else 4 if deep else 8 if meta.get('map_type')=='MAP_TYPE_OCEAN_ROUTE' else 0))
