#!/usr/bin/env python3
"""One Hoenn atlas without silently splitting a continent into map climates.

Native connection offsets can contain a non-Euclidean cycle. Keep the solved
atlas and report the offending seams with residuals. A renderer may blend the
returned corrections near those seams; this never changes a gameplay warp,
connection offset, map size or player coordinate.
"""
import argparse
import json
import re
from collections import deque
from pathlib import Path

OUTDOOR_TYPES = {'MAP_TYPE_ROUTE', 'MAP_TYPE_TOWN', 'MAP_TYPE_CITY',
                 'MAP_TYPE_OCEAN_ROUTE', 'MAP_TYPE_UNDERWATER'}
OPPOSITE = {'left': 'right', 'right': 'left', 'up': 'down', 'down': 'up'}
CONNECTION_TYPES = set(OPPOSITE) | {'dive','emerge'}


def outdoor_maps(root):
    layouts = {item['id']: item for item in
               json.loads((root/'data/layouts/layouts.json').read_text())['layouts']}
    maps = {}
    for path in sorted((root/'data/maps').glob('*/map.json')):
        meta = json.loads(path.read_text())
        layout = layouts[meta['layout']]
        if layout.get('layout_version') == 'emerald' and meta['map_type'] in OUTDOOR_TYPES:
            maps[meta['id']] = (meta, layout)
    return maps


def expected_origin(point, layout, target, connection):
    x, y = point
    # SetDiveWarp in overworld.c preserves x/y exactly. Its connection offset
    # is not applied to the player coordinate, even if a future map sets it.
    if connection['direction'] in ('dive','emerge'):
        return x,y
    offset = connection['offset']
    return {'right': (x+layout['width'], y+offset),
            'left': (x-target['width'], y+offset),
            'down': (x+offset, y+layout['height']),
            'up': (x+offset, y-target['height'])}[connection['direction']]


def solve_maps(maps):
    """Return (coordinates, conflicts), both indexed by native MAP_* IDs.

    A deterministic spanning tree fixes an atlas for each connected component.
    Inconsistent non-tree edges are explicit dictionaries, never a reason to
    reset every origin to zero or salt climate by map ID. Disconnected outdoor
    areas occupy separate atlas patches at a reproducible 4096-tile distance.
    """
    coordinates, conflicts = {}, []
    component = 0
    for start in sorted(maps):
        if start in coordinates:
            continue
        coordinates[start] = (component*4096, 0)
        component += 1
        queue = deque([start])
        while queue:
            mid = queue.popleft()
            meta, layout = maps[mid]
            # Preserve the authored connection order. Sorting by target would
            # choose a different cycle seam when an unrelated map is added.
            for connection in meta.get('connections') or []:
                other = connection['map']
                if other not in maps or connection['direction'] not in CONNECTION_TYPES:
                    continue
                expected = expected_origin(coordinates[mid],layout,maps[other][1],connection)
                if other not in coordinates:
                    coordinates[other] = expected
                    queue.append(other)
                elif coordinates[other] != expected:
                    actual = coordinates[other]
                    conflicts.append(dict(source=mid,target=other,
                                          direction=connection['direction'],
                                          offset=connection['offset'],
                                          expected=expected,actual=actual,
                                          delta=(expected[0]-actual[0],expected[1]-actual[1])))
    return coordinates, conflicts


def _warp_index(value):
    try:
        return int(value)
    except (TypeError,ValueError):
        return -1


def warp_climate_anchors(maps, coordinates, mid):
    """World points at matching outdoor warps, without changing gameplay.

    These points also expose why one translation cannot make a compressed
    outdoor tunnel match every exit: Petalburg Woods is taller than the gap
    between its Route104 entrances. A renderer can use the returned per-warp
    points for additional local interpolation if exact seam matching is needed.
    """
    result = []
    meta = maps[mid][0]
    for warp in meta.get('warp_events',[]):
        other = warp.get('dest_map')
        if other not in maps or other == mid:
            continue
        other_warps = maps[other][0].get('warp_events',[])
        index = _warp_index(warp.get('dest_warp_id'))
        if not 0 <= index < len(other_warps):
            continue
        target = other_warps[index]
        ox,oy = coordinates[other]
        result.append(dict(x=warp['x'],y=warp['y'],target=other,
                           worldX=ox+target['x'],worldY=oy+target['y']))
    return result


def script_dive_points(root,maps):
    """Literal script-driven dive destinations absent from connections.

    Sootopolis and the Route134 diving entrance use setdivewarp rather than
    native dive/emerge connections. Reciprocal destination coordinates give
    a real alignment; unrelated Fly/ferry destinations do not.
    """
    result = {}
    for mid,(meta,_) in maps.items():
        name = meta.get('name')
        if not name:
            continue
        path = Path(root)/'data/maps'/name/'scripts.inc'
        if not path.exists():
            continue
        for line in path.read_text().splitlines():
            line = line.split('@',1)[0].strip()
            match = re.fullmatch(r'setdivewarp\s+(MAP_[A-Z_0-9]+)\s*,\s*(\d+)\s*,\s*(\d+)',line)
            if match and match[1] in maps:
                result.setdefault(mid,[]).append((match[1],int(match[2]),int(match[3])))
    return result


def anchor_warp_islands(maps, coordinates, script_dives=None):
    """Place isolated outdoor layouts near their connected outdoor entrances.

    Native cardinal/dive components retain their exact atlas. Only layouts
    without those connections are translated, so no solved equation changes.
    The mean of all known entrance-origin estimates avoids privileging one
    exit of a compressed forest while moving the other out of its region.
    """
    stable = {mid for mid,(meta,_) in maps.items()
              if any(c['map'] in maps and c['direction'] in CONNECTION_TYPES
                     for c in meta.get('connections') or [])}
    unresolved = set(maps)-stable
    script_dives = script_dives or {}
    while unresolved:
        changed = False
        for mid in sorted(unresolved):
            anchors = [a for a in warp_climate_anchors(maps,coordinates,mid)
                       if a['target'] in stable]
            for other,ox,oy in script_dives.get(mid,[]):
                if other not in stable:
                    continue
                for target,x,y in script_dives.get(other,[]):
                    if target == mid:
                        anchors.append(dict(x=x,y=y,target=other,
                                            worldX=coordinates[other][0]+ox,
                                            worldY=coordinates[other][1]+oy))
            if not anchors:
                continue
            count = len(anchors)
            coordinates[mid] = (sum(a['worldX']-a['x'] for a in anchors)//count,
                                sum(a['worldY']-a['y'] for a in anchors)//count)
            stable.add(mid)
            unresolved.remove(mid)
            changed = True
        if not changed:
            break
    return coordinates


def solve_georeference(root):
    maps = outdoor_maps(Path(root))
    coordinates, conflicts = solve_maps(maps)
    return anchor_warp_islands(maps,coordinates,script_dive_points(root,maps)), conflicts


def seam_corrections(maps, conflicts, blend_width=7):
    """Per-map atlas corrections for the explicitly inconsistent seams.

    Both sides move half the residual, fading to zero inside the map over
    blend_width tiles. Odd residuals use complementary halves, not two rounded
    copies: the seam still aligns exactly. span_end is exclusive.
    """
    if blend_width <= 0:
        raise ValueError('blend width must be positive')
    result, handled = {}, set()
    for conflict in conflicts:
        if conflict['direction'] not in OPPOSITE:
            # A contradictory surface/depth origin cannot be fixed by fading
            # a border strip: keep it explicit for the renderer to reject.
            raise ValueError('conflicting dive/emerge origin: '+conflict['source'])
        pair = tuple(sorted((conflict['source'],conflict['target'])))
        if pair in handled:
            continue
        handled.add(pair)
        source, target = conflict['source'], conflict['target']
        direction = conflict['direction']
        offset = conflict['offset']
        delta = conflict['delta']
        source_size = maps[source][1]['height' if direction in ('left','right') else 'width']
        target_size = maps[target][1]['height' if direction in ('left','right') else 'width']
        start, end = max(0,offset), min(source_size,offset+target_size)
        if start >= end:
            raise ValueError(f'non-overlapping inconsistent connection: {source}->{target}')
        source_shift = tuple(-(v//2) for v in delta)
        target_shift = tuple(v+s for v,s in zip(delta,source_shift))
        for mid, facing, lo, hi, shift in (
                (source,direction,start,end,source_shift),
                (target,OPPOSITE[direction],start-offset,end-offset,target_shift)):
            result.setdefault(mid,[]).append(dict(direction=facing,
                                                  dx=shift[0],dy=shift[1],
                                                  span_start=lo,span_end=hi,
                                                  width=blend_width))
    return result


def corrected_point(mid, x, y, coordinates, maps, corrections):
    """Host reference for integer atlas corrections (Q8 output).

    Q8 avoids a two-tile integer jump for a small native map-size residual.
    Climate adapters can interpolate their field with these fixed-point world
    coordinates or round only at the final sampler. No game tile is moved.
    """
    layout = maps[mid][1]
    wx, wy = coordinates[mid]
    result_x, result_y = (wx+x)*256, (wy+y)*256
    for seam in corrections.get(mid,[]):
        normal, along = {
            'left': (x,y), 'right': (layout['width']-1-x,y),
            'up': (y,x), 'down': (layout['height']-1-y,x),
        }[seam['direction']]
        tangent = max(0,seam['span_start']-along,along-(seam['span_end']-1))
        distance = max(0,normal)+tangent
        blend = max(0,seam['width']-distance)*256//seam['width']
        result_x += seam['dx']*blend
        result_y += seam['dy']*blend
    return result_x, result_y


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,default=Path('.'))
    parser.add_argument('--output',type=Path)
    args = parser.parse_args()
    maps = outdoor_maps(args.root)
    coordinates, conflicts = solve_georeference(args.root)
    result = dict(coordinates=coordinates,conflicts=conflicts,
                  corrections=seam_corrections(maps,conflicts))
    text = json.dumps(result,indent=2)+'\n'
    if args.output:
        args.output.write_text(text)
    else:
        print(text,end='')


if __name__ == '__main__':
    main()
