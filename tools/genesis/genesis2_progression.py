#!/usr/bin/env python3
"""Independent native-interface and reviewed story movement contracts.

This verifier reads published physical grids from the real C generator. It
does not accept planner flags, parent paths or cached component numbers as
proof of movement. Ordinary components form a substitution contract around
unchanged HM/bridge/current/ledge interfaces; reviewed story fixtures also run
a directed player search which retains elevation while crossing bridges.
"""
from collections import deque
from dataclasses import dataclass
from enum import IntFlag
from functools import lru_cache
import json
from pathlib import Path
import re
import struct


class Capability(IntFlag):
    WALK = 0
    CUT = 1
    ROCK_SMASH = 2
    SURF = 4
    DIVE = 8
    WATERFALL = 16
    BIKE = 32


@dataclass(frozen=True)
class State:
    name: str
    capabilities: Capability = Capability.WALK
    hidden_flags: frozenset = frozenset()


# Badge access is grounded in field_move.c and unholy_qol.c. A capability
# means the matching HM is actually available too, not merely its badge.
STAGES = (
    State('walk-0'),
    State('cut-1', Capability.CUT),
    State('rock-smash-3', Capability.CUT | Capability.ROCK_SMASH),
    State('surf-5', Capability.CUT | Capability.ROCK_SMASH | Capability.SURF),
    State('dive-7', Capability.CUT | Capability.ROCK_SMASH | Capability.SURF | Capability.DIVE),
    State('waterfall-8', Capability.CUT | Capability.ROCK_SMASH | Capability.SURF
          | Capability.DIVE | Capability.WATERFALL | Capability.BIKE),
)
WATER = frozenset((0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x19, 0x22, 0x2A,
                   0x50, 0x51, 0x52, 0x53))
FORCED = frozenset(range(0x38, 0x54))
BRIDGES = frozenset(range(0x70, 0x80))
DIRECTIONS = ((-1, 0), (1, 0), (0, -1), (0, 1))
ROUTE119_AQUA = 'FLAG_HIDE_ROUTE_119_TEAM_AQUA'
WOODS_FLAGS = frozenset(('FLAG_HIDE_PETALBURG_WOODS_AQUA_GRUNT',
                          'FLAG_HIDE_PETALBURG_WOODS_DEVON_EMPLOYEE'))


def words(path):
    data = Path(path).read_bytes()
    if len(data) % 2:
        raise ValueError('odd native metatile data')
    return list(struct.unpack('<'+'H'*(len(data)//2), data))


def attributes(root, layout):
    """Resolve actual native tileset symbols, including nontrivial aliases."""
    from genesis2_visuals import tileset_folder
    return words(tileset_folder(root, layout['primary_tileset'])/'metatile_attributes.bin') + words(
        tileset_folder(root, layout['secondary_tileset'])/'metatile_attributes.bin')


def neighbors(k, width, height):
    x, y = k % width, k // width
    if x: yield k-1
    if x+1 < width: yield k+1
    if y: yield k-width
    if y+1 < height: yield k+width


def object_blockers(meta, width, state, story_only=False):
    """Literal reviewed story actors plus ordinary Cut/Rock Smash objects.

    Moving NPCs and general script-state interpretation remain outside this
    finite model. Native interface substitution protects their authored area.
    """
    result = set()
    for event in meta.get('object_events', []):
        gfx = event.get('graphics_id', '')
        flag = event.get('flag', '0')
        if 'CUTTABLE_TREE' in gfx:
            present = not state.capabilities & Capability.CUT
        elif 'ROCK_SMASH' in gfx or 'BREAKABLE_ROCK' in gfx:
            present = not state.capabilities & Capability.ROCK_SMASH
        elif 'PUSHABLE_BOULDER' in gfx:
            # Pushing requires an actual puzzle-state solver. Leave these
            # blocked in this conservative pre-Surf reachability model.
            present = True
        elif flag in (ROUTE119_AQUA, *WOODS_FLAGS):
            present = flag not in state.hidden_flags
        else:
            present = False
        if present:
            result.add(event['y']*width+event['x'])
    return result


def _passable(value, attrs, state, underwater=False, ordinary=False):
    if value & 0xC00:
        return False
    if underwater and not state.capabilities & Capability.DIVE:
        return False
    behavior = attrs[value & 1023] & 255
    if ordinary and (behavior == 0x13 or 0x30 <= behavior <= 0x37):
        return False
    if behavior == 0x13:
        return bool(state.capabilities & Capability.WATERFALL)
    if not underwater and behavior in WATER and not state.capabilities & Capability.SURF:
        return False
    if ordinary and ((value >> 12) == 15 or behavior in FORCED or behavior in BRIDGES):
        return False
    return True


def _elevations_match(a, b, attrs, state, underwater=False):
    ea, eb = a >> 12, b >> 12
    wa, wb = attrs[a & 1023] & 255 in WATER, attrs[b & 1023] & 255 in WATER
    if not underwater and wa != wb and state.capabilities & Capability.SURF:
        return eb == 1 if wb else eb in (0, 3)
    return not ea or not eb or ea == eb


def ordinary_components(values, width, height, attrs, state, blocked=(), underwater=False):
    """Undirected ordinary components; special mechanics are fixed interfaces."""
    blocked = set(blocked)
    labels = [0]*len(values)
    component = 0
    for start, value in enumerate(values):
        if labels[start] or start in blocked or not _passable(value, attrs, state, underwater, True):
            continue
        component += 1
        labels[start] = component
        queue = deque([start])
        while queue:
            k = queue.popleft()
            for j in neighbors(k, width, height):
                if labels[j] or j in blocked or not _passable(values[j], attrs, state, underwater, True):
                    continue
                if not _elevations_match(values[k], values[j], attrs, state, underwater):
                    continue
                labels[j] = component
                queue.append(j)
    return labels


def contract_states(name):
    if name == 'Route119':
        return (State('aqua-present'), State('aqua-gone', hidden_flags=frozenset((ROUTE119_AQUA,))),
                State('aqua-present-surf', Capability.CUT | Capability.ROCK_SMASH | Capability.SURF),
                State('aqua-gone-surf', Capability.CUT | Capability.ROCK_SMASH | Capability.SURF,
                      frozenset((ROUTE119_AQUA,))))
    if name == 'PetalburgWoods':
        return (State('devon-present'), State('devon-gone', hidden_flags=WOODS_FLAGS),
                State('woods-cut', Capability.CUT, WOODS_FLAGS))
    return STAGES


def native_contracts(root, name, meta, layout, values):
    """Bake-time API: finite native partitions, without changing any grid.

    Each record contains a state and its ordinary component labels. Forest
    expansion may inherit a signature only from one neighboring signature;
    a zero label is not permission to merge two components. Map edges and
    special mechanics must remain protected independently.
    """
    attrs = attributes(root, layout)
    width, height = layout['width'], layout['height']
    underwater = meta.get('map_type') == 'MAP_TYPE_UNDERWATER'
    return [dict(state=state, labels=ordinary_components(values, width, height, attrs, state,
                    object_blockers(meta, width, state), underwater)) for state in contract_states(name)]


def component_signatures(root, name, meta, layout, values):
    contracts = native_contracts(root, name, meta, layout, values)
    result = []
    for k in range(len(values)):
        signature = tuple(contract['labels'][k] for contract in contracts)
        result.append(signature if any(signature) else None)
    return result


def refine_regions(regions, signatures, width, height):
    """Split an existing envelope by native story/capability signatures.

    Signature-less original obstacles inherit only an unambiguous neighboring
    signature inside the old region. Ambiguous separators remain protected.
    Callers must clear editability when the returned label is zero, and retain
    their independent art-footprint and authored-island protection.
    """
    if len(regions) != width*height or len(signatures) != len(regions):
        raise ValueError('signature/envelope dimensions differ')
    assigned = list(signatures)
    pending = {k for k, region in enumerate(regions) if region and assigned[k] is None}
    while pending:
        updates = {}
        for k in pending:
            labels = {assigned[j] for j in neighbors(k, width, height)
                      if regions[j] == regions[k] and assigned[j] is not None}
            if len(labels) == 1:
                updates[k] = labels.pop()
        if not updates:
            break
        for k, signature in updates.items():
            assigned[k] = signature
            pending.remove(k)
    # Two expansion fronts cannot create a new connection across signatures.
    separators = {k for k, signature in enumerate(assigned) if regions[k]
                  and signatures[k] is None and signature is not None
                  and any(assigned[j] is not None and assigned[j] != signature
                          and (regions[j] == regions[k] or signatures[j] is not None)
                          for j in neighbors(k, width, height))}
    ids, output = {}, [0]*len(regions)
    for k, region in enumerate(regions):
        if region and assigned[k] is not None and k not in separators:
            key = (region, assigned[k])
            output[k] = ids.setdefault(key, len(ids)+1)
    return output


def movement_reachable(values, width, height, attrs, state, starts, blocked=(), underwater=False):
    """Directed tile/elevation player search for the two reviewed story maps.

    Elevation 15 retains the arriving elevation, as ObjectEventUpdateElevation
    does. Elevation 0 is a transition; treating bridge tiles as ordinary floor
    would accidentally join upper and lower paths.
    """
    blocked = set(blocked)
    states = {(k, (values[k] >> 12) if (values[k] >> 12) != 15 else 3)
              for k in starts if k not in blocked and _passable(values[k], attrs, state, underwater)}
    queue = deque(states)
    while queue:
        k, elevation = queue.popleft()
        x, y = k % width, k // width
        current_water = attrs[values[k] & 1023] & 255 in WATER
        for dx, dy in DIRECTIONS:
            xx, yy = x+dx, y+dy
            if not (0 <= xx < width and 0 <= yy < height):
                continue
            j = yy*width+xx
            behavior = attrs[values[j] & 1023] & 255
            # Native ledges allow a directional two-cell jump despite their
            # own collision. Their approach/landing remain authored.
            jump = {0x38: ((1,0),), 0x39: ((-1,0),), 0x3A: ((0,-1),),
                    0x3B: ((0,1),), 0x3C: ((0,-1),(1,0)),
                    0x3D: ((0,-1),(-1,0)), 0x3E: ((0,1),(1,0)),
                    0x3F: ((0,1),(-1,0))}.get(behavior, ())
            if (dx, dy) in jump:
                xx += dx; yy += dy
                if not (0 <= xx < width and 0 <= yy < height):
                    continue
                j = yy*width+xx
            if j in blocked or not _passable(values[j], attrs, state, underwater):
                continue
            target_elevation = values[j] >> 12
            target_water = attrs[values[j] & 1023] & 255 in WATER
            if not underwater and current_water != target_water and state.capabilities & Capability.SURF:
                if target_water and target_elevation != 1:
                    continue
                if not target_water and target_elevation not in (0, 3):
                    continue
            elif elevation and target_elevation not in (0, 15, elevation):
                continue
            next_elevation = elevation if target_elevation == 15 else target_elevation
            node = (j, next_elevation)
            if node not in states:
                states.add(node)
                queue.append(node)
    return {k for k, _ in states}


def interface_cells(meta, editable, width, height):
    n = width*height
    active = [bool(editable[k//8] & (1 << (k%8))) for k in range(n)]
    result = {k for k in range(n) if k % width in (0, width-1) or k//width in (0, height-1)}
    for k in range(n):
        if active[k]:
            result.update(j for j in neighbors(k, width, height) if not active[j])
    for event in meta.get('warp_events', []):
        k = event['y']*width+event['x']
        result.add(k)
        result.update(neighbors(k, width, height))
    return sorted(result)


def compare_partitions(reference, candidate, interface):
    forward, reverse = {}, {}
    for k in interface:
        a, b = reference[k], candidate[k]
        if bool(a) != bool(b):
            raise AssertionError(f'interface passability changed at cell {k}')
        if a and (forward.setdefault(a, b) != b or reverse.setdefault(b, a) != a):
            raise AssertionError(f'interface connectivity changed at cell {k}')


def parse_world(path):
    data = memoryview(Path(path).read_bytes())
    if bytes(data[:4]) != b'G2PW' or len(data) < 12:
        raise ValueError('unknown progression world format')
    seed, count = struct.unpack_from('<II', data, 4)
    result, offset = {}, 12
    for _ in range(count):
        if offset+12 > len(data): raise ValueError('truncated world header')
        mid, width, height, reserved, n = struct.unpack_from('<HHHHI', data, offset)
        offset += 12
        if reserved or n != width*height or n > 10240 or offset+n*2 > len(data) or mid in result:
            raise ValueError('invalid progression world entry')
        result[mid] = list(struct.unpack_from('<'+'H'*n, data, offset))
        offset += n*2
    if offset != len(data): raise ValueError('trailing progression bytes')
    return seed, result


def verify_story(name, meta, native, generated, width, height, attrs):
    """Return explicit reviewed story invariants, not generic flag guessing."""
    if name not in ('PetalburgWoods', 'Route119'):
        return 0
    starts = (38*width+16,) if name == 'PetalburgWoods' else (139*width+16,)
    checks = 0
    for state in contract_states(name):
        blocked = object_blockers(meta, width, state)
        expected = movement_reachable(native, width, height, attrs, state, starts, blocked)
        actual = movement_reachable(generated, width, height, attrs, state, starts, blocked)
        anchors = {e['y']*width+e['x'] for e in meta.get('warp_events', [])}
        anchors |= {k for e in meta.get('warp_events', []) for k in
                    neighbors(e['y']*width+e['x'], width, height)}
        if name == 'Route119':
            anchors |= {y*width+width-1 for y in range(6, 11)}
            assert 33*width+6 in expected, 'native institute approach not reached'
            assert 33*width+6 in actual, 'generated institute approach blocked'
            fortree = any(y*width+width-1 in actual for y in range(6, 11))
            expected_fortree = any(y*width+width-1 in expected for y in range(6, 11))
            assert fortree == expected_fortree, 'Aqua bridge gate changed'
            if not state.capabilities & Capability.SURF:
                assert expected_fortree == (ROUTE119_AQUA in state.hidden_flags), 'native Aqua gate model changed'
        else:
            for e in meta['warp_events']:
                approaches = set(neighbors(e['y']*width+e['x'], width, height))
                assert approaches & expected and approaches & actual, 'woods warp approach lost'
        for k in anchors:
            assert (k in expected) == (k in actual), f'{name}/{state.name} anchor changed at {k%width},{k//width}'
            checks += 1
    return checks


@lru_cache(maxsize=2)
def _pre_surf_reachable(root_string):
    """Conservative native access after Flannery, before receiving Surf.

    Outdoor connections, Woods, Fiery Path, Meteor Falls 1F and Rusturf Tunnel
    are traversed. Literal native warps are used; arbitrary script teleports,
    flight and post-Surf passage floors are not guessed. Reviewed Briney and
    cable-car transports supply their actual walking arrival coordinates.
    """
    root = Path(root_string)
    layouts = {l['id']: l for l in json.loads((root/'data/layouts/layouts.json').read_text())['layouts']}
    passages = {'PetalburgWoods', 'FieryPath', 'MeteorFalls_1F_1R', 'RusturfTunnel',
                'Route112_CableCarStation', 'MtChimney_CableCarStation'}
    allowed_types = {'MAP_TYPE_ROUTE', 'MAP_TYPE_CITY', 'MAP_TYPE_TOWN', 'MAP_TYPE_OCEAN_ROUTE'}
    maps, by_id = {}, {}
    state = State('after-flannery-before-surf', Capability.CUT | Capability.ROCK_SMASH,
                  WOODS_FLAGS)
    for path in sorted((root/'data/maps').glob('*/map.json')):
        meta = json.loads(path.read_text())
        name = path.parent.name
        layout = layouts[meta['layout']]
        if layout.get('layout_version') != 'emerald' or meta.get('region') != 'REGION_HOENN':
            continue
        if meta.get('map_type') not in allowed_types and name not in passages:
            continue
        values = words(root/layout['blockdata_filepath'])
        attrs = attributes(root, layout)
        w, h = layout['width'], layout['height']
        maps[name] = dict(meta=meta, width=w, height=h, values=values, attrs=attrs,
                          blockers=object_blockers(meta, w, state), starts=set(), reached=set())
        by_id[meta['id']] = name
    if 'LittlerootTown' not in maps:
        raise ValueError('native pre-Surf start missing')

    def add_start(name, x, y):
        if name not in maps:
            return False
        m = maps[name]
        if not (0 <= x < m['width'] and 0 <= y < m['height']):
            return False
        k = y*m['width']+x
        if k in m['blockers'] or not _passable(m['values'][k], m['attrs'], state):
            return False
        if k in m['starts']:
            return False
        m['starts'].add(k)
        return True

    add_start('LittlerootTown', 10, 10)
    queue, queued = deque(['LittlerootTown']), {'LittlerootTown'}

    def enqueue(name, x, y):
        if add_start(name, x, y) and name not in queued:
            queue.append(name)
            queued.add(name)

    def entered(name, x, y):
        m = maps[name]
        return 0 <= x < m['width'] and 0 <= y < m['height'] and y*m['width']+x in m['reached']

    # The scripted travel contracts validate all ship paths and metadata.
    # Reuse their stale-review rejection before accepting their dock edges.
    from genesis2_event_islands import transport_cells, movement_path, _labels
    for name in ('Route104', 'DewfordTown', 'Route109'):
        m = maps[name]
        _, reasons = transport_cells(root, name, m['meta'], m['width'], m['height'])
        if reasons:
            raise ValueError('pre-Surf transport review stale: '+str(reasons))
    cable = (root/'src/field_specials.c').read_text()
    function = cable.split('void CableCarWarp(void)', 1)[1].split('\n}', 1)[0]
    for symbol in ('MAP_ROUTE112_CABLE_CAR_STATION', 'MAP_MT_CHIMNEY_CABLE_CAR_STATION'):
        if not re.search(r'SetWarpDestination\(MAP_GROUP\('+symbol+r'\), MAP_NUM\('+symbol+r'\), WARP_ID_NONE, 6, 4\)', function):
            raise ValueError('pre-Surf cable-car destination requires review')
    for name in ('Route112_CableCarStation', 'MtChimney_CableCarStation'):
        labels = _labels((root/'data/maps'/name/'scripts.inc').read_text())
        path, error = movement_path(name+'_Movement_ExitCableCar', labels)
        if error or path[-1] != (0, 3):
            raise ValueError('pre-Surf cable-car landing requires review')

    while queue:
        name = queue.popleft();queued.remove(name)
        m = maps[name]
        reached = movement_reachable(m['values'], m['width'], m['height'], m['attrs'],
                                     state, m['starts'], m['blockers'])
        if reached == m['reached']:
            continue
        m['reached'] = reached
        w, h = m['width'], m['height']
        # Native edge offsets convert source coordinate to destination-local.
        for connection in m['meta'].get('connections') or []:
            other = by_id.get(connection['map'])
            if other is None or connection['direction'] not in ('left', 'right', 'up', 'down'):
                continue
            target = maps[other]
            direction, offset = connection['direction'], connection['offset']
            if direction in ('left', 'right'):
                x = 0 if direction == 'left' else w-1
                for y in range(h):
                    if y*w+x in reached:
                        enqueue(other, target['width']-1 if direction == 'left' else 0, y-offset)
            else:
                y = 0 if direction == 'up' else h-1
                for x in range(w):
                    if y*w+x in reached:
                        enqueue(other, x-offset, target['height']-1 if direction == 'up' else 0)
        # Colliding door arrivals take their authored step south before free
        # movement. No generic teleport through an unreachable wall is added.
        for warp in m['meta'].get('warp_events', []):
            other = by_id.get(warp.get('dest_map'))
            try: index = int(warp.get('dest_warp_id'))
            except (ValueError, TypeError): continue
            if other is None or not 0 <= index < len(maps[other]['meta'].get('warp_events', [])):
                continue
            x, y = warp['x'], warp['y'];k = y*w+x
            usable = k in reached
            if m['values'][k] & 0xC00:
                usable = entered(name, x, y+1)
            if not usable:
                continue
            landing = maps[other]['meta']['warp_events'][index]
            tx, ty = landing['x'], landing['y']
            target = maps[other]
            tk = ty*target['width']+tx
            if target['values'][tk] & 0xC00:
                ty += 1
            enqueue(other, tx, ty)
        if name == 'Route104' and entered(name, 13, 51):
            enqueue('DewfordTown', 12, 9)
            enqueue('Route109', 21, 23)
        if name in ('DewfordTown', 'Route109'):
            # At this story checkpoint Peeko/Devon deliveries are complete.
            if entered('Route104', 13, 51):
                enqueue('DewfordTown', 12, 9)
                enqueue('Route109', 21, 23)
        if name == 'Route112_CableCarStation' and entered(name, 6, 8):
            enqueue('MtChimney_CableCarStation', 6, 7)
        if name == 'MtChimney_CableCarStation' and entered(name, 6, 8):
            enqueue('Route112_CableCarStation', 6, 7)
    return {name: frozenset(m['reached']) for name, m in maps.items() if m['reached']}


def pre_surf_reachable(root):
    """Return map-name -> immutable native cells accessible with four badges.

    Use this only for selecting optional pre-Surf landmark anchors. This is
    a conservative, reviewed transport/passages model, not a save flag solver.
    """
    return _pre_surf_reachable(str(Path(root).resolve()))
