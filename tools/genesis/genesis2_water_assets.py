"""Reviewed walkable puddles and locally native coastal island compositions.

Puddles are exact Route104 footprints, not Surf water. Larger islands extrude
the reviewed Route110 island's ordinary middle row/column. Every resulting
2x2 neighborhood must occur verbatim in another reviewed General layout.
Only physical native metatiles are emitted; no object, item or script is copied.
"""
import hashlib
import json
from pathlib import Path
import struct
import zlib

POND, ISLAND, PUDDLE = 3, 4, 5
MAX_CELLS = 36
SEA_FLAT = 0x1170
PUDDLE_IDS = frozenset((0xC8, 0xC9, 0xCA, 0xD0, 0xD1, 0xD2, 0xD8, 0xD9, 0xDA))
GENERAL_REVIEW_SHA256 = 'b10166cd6694de1041500e7e810b01bd74e58a34b59a188e48043d8a36d27f6f'

PUDDLE_RECIPES = (
    ('puddle_route104_round', 18, 5, 2, 2,
     (0x30C8, 0x30CA, 0x30D8, 0x30DA),
     'f4da030b7f2d7728dbe1840ad1f5d62f394c8510220e72471230bb41afe98acd'),
    ('puddle_route104_bent', 28, 2, 3, 3,
     (0x30C8, 0x30CA, 0x3001, 0x30D8, 0x30D1, 0x30CA, 0x3001, 0x30D8, 0x30DA),
     '41e5291b1fa89f5a92886a9943e963b1b9918d67dacd37b6e90d4e487c5374aa'),
)
ISLAND_BASE = (
    0x1170, 0x1170, 0x1170, 0x1170, 0x1170,
    0x1178, 0x3002, 0x3002, 0x3002, 0x1179,
    0x1192, 0x3001, 0x3001, 0x3001, 0x1190,
    0x119A, 0x118A, 0x3001, 0x3001, 0x1190,
    0x1170, 0x119A, 0x1189, 0x1189, 0x1198,
)
ISLAND_BASE_HALO_SHA256 = 'cbb9d8434e5dac12464ba72b3092c77cbf76913cb16425d086acf673454e52bb'

# Exact native 2x2 neighborhoods, including the repetitions introduced by
# extrusion. These literal coordinates are review contracts, not a search
# which could silently approve newly changed art at the same numeric IDs.
COAST_MOTIFS = (
    ('LAYOUT_ROUTE110', 15, 22, (0x1170, 0x1170, 0x1178, 0x3002)),
    ('LAYOUT_SLATEPORT_CITY', 32, 11, (0x1170, 0x1170, 0x3002, 0x1179)),
    ('LAYOUT_SLATEPORT_CITY', 34, 12, (0x1170, 0x1170, 0x3002, 0x3002)),
    ('LAYOUT_ROUTE110', 24, 46, (0x1178, 0x3002, 0x1192, 0x3001)),
    ('LAYOUT_ROUTE103', 43, 7, (0x118A, 0x3001, 0x119A, 0x1189)),
    ('LAYOUT_SLATEPORT_CITY', 1, 19, (0x1192, 0x3001, 0x1192, 0x3001)),
    ('LAYOUT_ROUTE110', 32, 28, (0x1192, 0x3001, 0x119A, 0x118A)),
    ('LAYOUT_ROUTE110', 24, 48, (0x119A, 0x118A, 0x1170, 0x119A)),
    ('LAYOUT_ROUTE110', 17, 26, (0x3001, 0x1190, 0x1189, 0x1198)),
    ('LAYOUT_ROUTE103', 21, 9, (0x3001, 0x1190, 0x3001, 0x1190)),
    ('LAYOUT_SLATEPORT_CITY', 26, 17, (0x3001, 0x3001, 0x1189, 0x1189)),
    ('LAYOUT_ROUTE103', 48, 7, (0x3001, 0x3001, 0x118A, 0x3001)),
    ('LAYOUT_PETALBURG_CITY', 4, 8, (0x3001, 0x3001, 0x3001, 0x3001)),
    ('LAYOUT_SLATEPORT_CITY', 37, 13, (0x3002, 0x1179, 0x3001, 0x1190)),
    ('LAYOUT_PETALBURG_CITY', 19, 9, (0x3002, 0x3002, 0x3001, 0x3001)),
)
POND_MOTIFS = (
    ('LAYOUT_ROUTE117', 19, 9, (0x3001, 0x3001, 0x3001, 0x10B0)),
    ('LAYOUT_PETALBURG_CITY', 19, 2, (0x3001, 0x3001, 0x10B0, 0x10B1)),
    ('LAYOUT_PETALBURG_CITY', 20, 2, (0x3001, 0x3001, 0x10B1, 0x10B1)),
    ('LAYOUT_PETALBURG_CITY', 10, 22, (0x3001, 0x3001, 0x10B1, 0x10B2)),
    ('LAYOUT_SOOTOPOLIS_CITY', 41, 39, (0x3001, 0x3001, 0x10B2, 0x3001)),
    ('LAYOUT_SOOTOPOLIS_CITY', 17, 38, (0x3001, 0x10B0, 0x3001, 0x10B8)),
    ('LAYOUT_PETALBURG_CITY', 19, 3, (0x10B0, 0x10B1, 0x10B8, 0x10A1)),
    ('LAYOUT_PETALBURG_CITY', 23, 2, (0x10B1, 0x10B1, 0x10A1, 0x10A1)),
    ('LAYOUT_PETALBURG_CITY', 24, 2, (0x10B1, 0x10B2, 0x10A1, 0x10BA)),
    ('LAYOUT_SOOTOPOLIS_CITY', 39, 37, (0x10B2, 0x3001, 0x10BA, 0x3001)),
    ('LAYOUT_SOOTOPOLIS_CITY', 34, 33, (0x3001, 0x10B8, 0x3001, 0x10B8)),
    ('LAYOUT_PETALBURG_CITY', 19, 4, (0x10B8, 0x10A1, 0x10B8, 0x10A1)),
    ('LAYOUT_PETALBURG_CITY', 23, 3, (0x10A1, 0x10A1, 0x10A1, 0x10A1)),
    ('LAYOUT_PETALBURG_CITY', 24, 3, (0x10A1, 0x10BA, 0x10A1, 0x10BA)),
    ('LAYOUT_PETALBURG_CITY', 6, 20, (0x10BA, 0x3001, 0x10BA, 0x3001)),
    ('LAYOUT_ROUTE104', 12, 21, (0x3001, 0x10B8, 0x3001, 0x3002)),
    ('LAYOUT_PETALBURG_CITY', 19, 8, (0x10B8, 0x10A1, 0x3002, 0x3002)),
    ('LAYOUT_PETALBURG_CITY', 20, 8, (0x10A1, 0x10A1, 0x3002, 0x3002)),
    ('LAYOUT_ROUTE102', 44, 6, (0x10A1, 0x10BA, 0x3002, 0x3002)),
    ('LAYOUT_ROUTE123', 41, 8, (0x10BA, 0x3001, 0x3002, 0x3001)),
)


class WaterAssetError(ValueError):
    pass


def canonical(value):
    return json.dumps(value, sort_keys=True, separators=(',', ':')).encode()


def checksum(value):
    return zlib.crc32(canonical(value))


def words(data):
    if len(data) % 2:
        raise WaterAssetError('odd native u16 data')
    return list(struct.unpack('<' + 'H' * (len(data)//2), data))


def _assets(root):
    primary = root/'data/tilesets/primary/general'
    paths = ['tiles.png', 'metatiles.bin', 'metatile_attributes.bin']
    paths += [f'palettes/{i:02}.pal' for i in range(6)]
    try:
        sources = {name: hashlib.sha256((primary/name).read_bytes()).hexdigest() for name in paths}
        attrs = words((primary/'metatile_attributes.bin').read_bytes())
        metas = words((primary/'metatiles.bin').read_bytes())
    except OSError as error:
        raise WaterAssetError('missing reviewed General water assets') from error
    if hashlib.sha256(canonical(sources)).hexdigest() != GENERAL_REVIEW_SHA256:
        raise WaterAssetError('reviewed General water assets changed')
    if len(attrs) != 512 or len(metas) != 512*8:
        raise WaterAssetError('reviewed General capacity changed')
    return attrs, metas


def _layouts(root):
    return {l['id']: l for l in json.loads((root/'data/layouts/layouts.json').read_text())['layouts']}


def _patch(root, layouts, layout_id, x, y, width, height, halo=False):
    layout = layouts.get(layout_id)
    if not layout or layout.get('layout_version') != 'emerald' or layout.get('primary_tileset') != 'gTileset_General':
        raise WaterAssetError('reviewed water source layout changed')
    w, h = layout['width'], layout['height']
    radius = int(halo)
    if not (radius <= x and radius <= y and x+width+radius <= w and y+height+radius <= h):
        raise WaterAssetError('water source footprint or halo outside layout')
    raw = (root/layout['blockdata_filepath']).read_bytes()
    grid = words(raw)
    if len(grid) != w*h:
        raise WaterAssetError('water source dimensions changed')
    cells = [grid[(y+dy)*w+x+dx] for dy in range(height) for dx in range(width)]
    neighborhood = [grid[yy*w+xx] for yy in range(y-radius, y+height+radius)
                    for xx in range(x-radius, x+width+radius)]
    source = dict(layout=layout_id, x=x, y=y, blockdata_path=layout['blockdata_filepath'],
                  blockdata_sha256=hashlib.sha256(raw).hexdigest(),
                  halo_radius=radius,
                  halo_sha256=hashlib.sha256(struct.pack('<'+'H'*len(neighborhood), *neighborhood)).hexdigest())
    return cells, source


def validate_water_module(module, attrs, metas):
    width, height, kind = module['width'], module['height'], module['kind']
    cells = module['cells']
    if (width < 2 or height < 2 or width*height > MAX_CELLS or len(cells) != width*height
            or kind not in (PUDDLE, ISLAND, POND)):
        raise WaterAssetError('invalid native water footprint')
    land, sea = set(), set()
    for k, cell in enumerate(cells):
        mid = cell & 1023
        if mid >= 512 or cell & 0xC00:
            raise WaterAssetError('water module references secondary or solid art')
        if any((v & 1023) >= 512 or (v >> 12) >= 6 for v in metas[mid*8:mid*8+8]):
            raise WaterAssetError('water module references secondary graphics/palettes')
        behavior = attrs[mid] & 255
        if kind == PUDDLE:
            if behavior not in (0, 0x16) or cell >> 12 != 3:
                raise WaterAssetError('puddle must remain walkable without Surf at elevation 3')
            if behavior == 0x16 and mid not in PUDDLE_IDS:
                raise WaterAssetError('unreviewed puddle shape')
            land.add(k)
        else:
            expected_water = 0x15 if kind == ISLAND else 0x10
            if behavior not in (0, expected_water) or cell >> 12 != (3 if behavior == 0 else 1):
                raise WaterAssetError('island medium or elevation mismatch')
            (land if behavior == 0 else sea).add(k)
    if kind == PUDDLE:
        if not any(attrs[c & 1023] & 255 == 0x16 for c in cells):
            raise WaterAssetError('puddle has no puddle')
    else:
        if not land or not sea:
            raise WaterAssetError('island needs both land and sea')
        boundary = {k for k in range(len(cells)) if k%width in (0, width-1) or k//width in (0, height-1)}
        if not boundary <= (sea if kind == ISLAND else land):
            raise WaterAssetError('water structure lacks its complete native perimeter')
        for component in (land, sea):
            visited = {min(component)}
            queue = list(visited)
            for k in queue:
                for j in (k-width, k+width, k-1 if k%width else -1,
                          k+1 if k%width+1 < width else -1):
                    if j in component and j not in visited:
                        visited.add(j)
                        queue.append(j)
            if visited != component:
                raise WaterAssetError('disconnected island land or surf perimeter')
    return True


def _finish(module, attrs, metas):
    validate_water_module(module, attrs, metas)
    module['media'] = [{0x15: 'sea', 0x10: 'pond'}.get(attrs[cell & 1023] & 255, 'land')
                       for cell in module['cells']]
    module['source'].update(primary_only=True, imports_objects=False,
                            native_review_sha256=GENERAL_REVIEW_SHA256)
    module['hash'] = checksum(module)
    return module


def puddle_modules(root):
    root = Path(root)
    attrs, metas = _assets(root)
    layouts = _layouts(root)
    metadata = json.loads((root/'data/maps/Route104/map.json').read_text())
    if metadata['layout'] != 'LAYOUT_ROUTE104':
        raise WaterAssetError('Route104 source map binding changed')
    result = []
    for name, x, y, width, height, expected, halo_sha in PUDDLE_RECIPES:
        cells, source = _patch(root, layouts, 'LAYOUT_ROUTE104', x, y, width, height, halo=True)
        if tuple(cells) != expected or source['halo_sha256'] != halo_sha:
            raise WaterAssetError('reviewed Route104 puddle or neighborhood changed')
        for field in ('object_events', 'warp_events', 'coord_events', 'bg_events'):
            if any(x-1 <= event['x'] < x+width+1 and y-1 <= event['y'] < y+height+1
                   for event in metadata.get(field, [])):
                raise WaterAssetError('puddle source contains an event or approach')
        source.update(map='Route104', composition='exact native footprint', requires_surf=False)
        result.append(_finish(dict(name=name, kind=PUDDLE, width=width, height=height,
                                   cells=cells, source=source), attrs, metas))
    return result


def island_modules(root):
    root = Path(root)
    attrs, metas = _assets(root)
    layouts = _layouts(root)
    base, source = _patch(root, layouts, 'LAYOUT_ROUTE110', 24, 45, 5, 5, halo=True)
    if tuple(base) != ISLAND_BASE or source['halo_sha256'] != ISLAND_BASE_HALO_SHA256:
        raise WaterAssetError('reviewed native island or neighborhood changed')
    metadata = json.loads((root/'data/maps/Route110/map.json').read_text())
    if metadata['layout'] != 'LAYOUT_ROUTE110':
        raise WaterAssetError('Route110 source map binding changed')
    source['excluded_source_events'] = [dict(event_type=field, **event)
        for field in ('object_events', 'warp_events', 'coord_events', 'bg_events')
        for event in metadata.get(field, [])
        if 23 <= event['x'] <= 29 and 44 <= event['y'] <= 50]
    motifs = _review_motifs(root, layouts, COAST_MOTIFS)
    result = []
    for add_column, add_row in ((True, False), (False, True), (True, True)):
        rows = [base[y*5:y*5+5] for y in range(5)]
        if add_column:
            rows = [row[:3]+row[2:3]+row[3:] for row in rows]
        if add_row:
            rows = rows[:3]+[list(rows[2])]+rows[3:]
        width, height = len(rows[0]), len(rows)
        used = _used_motifs(rows, motifs)
        origin = dict(source, composition='extrude native middle column/row at index 2',
                      added_column=add_column, added_row=add_row,
                      native_2x2_motifs=used, flat_sea=SEA_FLAT)
        result.append(_finish(dict(name=f'island_native_extrusion_{width}x{height}', kind=ISLAND,
                                   width=width, height=height,
                                   cells=[cell for row in rows for cell in row], source=origin), attrs, metas))
    return result


def _review_motifs(root, layouts, reviews):
    motifs = {}
    for layout, x, y, expected in reviews:
        actual, origin = _patch(root, layouts, layout, x, y, 2, 2)
        if tuple(actual) != expected:
            raise WaterAssetError('reviewed water adjacency changed')
        motifs[expected] = origin
    return motifs


def _used_motifs(rows, motifs):
    used = {}
    for y in range(len(rows)-1):
        for x in range(len(rows[0])-1):
            motif = (rows[y][x], rows[y][x+1], rows[y+1][x], rows[y+1][x+1])
            if motif not in motifs:
                raise WaterAssetError('water composition has no reviewed native adjacency')
            used[','.join(f'{v:04x}' for v in motif)] = motifs[motif]
    return used


def pond_modules(root):
    root = Path(root)
    attrs, metas = _assets(root)
    motifs = _review_motifs(root, _layouts(root), POND_MOTIFS)
    result = []
    for width, height in ((5, 5), (6, 5), (5, 6), (6, 6)):
        rows = [[0x3001]*width,
                [0x3001, 0x10B0]+[0x10B1]*(width-4)+[0x10B2, 0x3001]]
        rows += [[0x3001, 0x10B8]+[0x10A1]*(width-4)+[0x10BA, 0x3001]
                 for _ in range(height-3)]
        rows += [[0x3001]+[0x3002]*(width-2)+[0x3001]]
        source = dict(composition='ordinary General pond edges; every 2x2 is native',
                      native_2x2_motifs=_used_motifs(rows, motifs),
                      required_approach='walkable land perimeter; Surf only inside pond')
        result.append(_finish(dict(name=f'pond_native_composition_{width}x{height}', kind=POND,
                                   width=width, height=height,
                                   cells=[cell for row in rows for cell in row], source=source), attrs, metas))
    return result


def water_modules(root):
    return puddle_modules(root) + island_modules(root) + pond_modules(root)


all_water_modules = water_modules
