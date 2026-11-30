"""Native forest units with explicit, collision-preserving silhouette caps.

Large forest bodies repeat every two rows; small forest bodies repeat every
row. Their intervening crowns are drawing dependencies, not a reason to join
an entire map-height strip. Unknown arrangements remain protected by the
caller's legacy footprint handling. The renderer closes only edges exposed
by deleting a classified body; untouched native art is byte-for-byte stable.
"""
from collections import namedtuple

NONE, BIG_CROWN_LEFT, BIG_CROWN_RIGHT, BIG_TOP_LEFT, BIG_TOP_RIGHT, \
    BIG_BOTTOM_LEFT, BIG_BOTTOM_RIGHT, SMALL_CROWN, SMALL_BODY, LONG_GRASS, LONG_GRASS_ROOT = range(11)

BIG_TOP = ({0x1D4, 0x1D6}, {0x1D5, 0x1D7})
BIG_BOTTOM = ({0x1DC, 0x1DE, 0x1E4, 0x1E6},
              {0x1DD, 0x1DF, 0x1E5, 0x1E7})
BIG_CROWN = ({0x1C6, 0x1CE}, {0x1C7, 0x1CF})
SMALL_BODIES = frozenset((0x16, 0x17, 0xC6, 0xC7))
# Non-ordinary crown bases are included in the dependency group, but are not
# granted editable status here. A cliff/flower/grass-dependent crown thus
# keeps its whole tree protected when the caller's floor whitelist excludes it.
SMALL_CROWNS = frozenset((0xE, 0xF, 0x1D, 0x25, 0xCE))
BIG_ART = frozenset().union(*BIG_TOP, *BIG_BOTTOM, *BIG_CROWN)
FOREST_ART = BIG_ART | SMALL_BODIES | SMALL_CROWNS | {0x1E, 0x1F, 0x2E, 0x2F, 0x1E3, 0x1F2, 0x1F3}

ForestRegions = namedtuple('ForestRegions', 'parts footprints unknown reserved')


def forest_regions(words, width, height, long_grass=False):
    """Return roles and complete local physical/dependency footprints.

    Body footprints do not overlap. A passable native crown belongs to its
    immediately following body, while a crown embedded in another body is
    represented by the renderer's cap rule instead of another physical owner.
    No changes to map words, elevations, collisions or events occur here.
    """
    if width <= 0 or height <= 0 or len(words) != width*height:
        raise ValueError('forest dimensions differ from the native grid')
    parts = bytearray(len(words))
    footprints = []
    for y in range(height-1):
        for x in range(width-1):
            k = y*width+x
            cells = (k, k+1, k+width, k+width+1)
            ids = tuple(words[j]&1023 for j in cells)
            if (any(parts[j] for j in cells)
                    or ids[0] not in BIG_TOP[0] or ids[1] not in BIG_TOP[1]
                    or ids[2] not in BIG_BOTTOM[0] or ids[3] not in BIG_BOTTOM[1]
                    or any(not words[j]&0xC00 for j in cells)):
                continue
            for j, role in zip(cells, (BIG_TOP_LEFT, BIG_TOP_RIGHT,
                                      BIG_BOTTOM_LEFT, BIG_BOTTOM_RIGHT)):
                parts[j] = role
            group = set(cells)
            if y and (words[k-width]&1023 in BIG_CROWN[0]
                      and words[k-width+1]&1023 in BIG_CROWN[1]
                      and not (words[k-width]|words[k-width+1])&0xC00):
                parts[k-width] = BIG_CROWN_LEFT
                parts[k-width+1] = BIG_CROWN_RIGHT
                group.update((k-width, k-width+1))
            footprints.append(group)
    for k, value in enumerate(words):
        if value&1023 not in SMALL_BODIES or not value&0xC00:
            continue
        parts[k] = SMALL_BODY
        group = {k}
        if (k >= width and words[k-width]&1023 in SMALL_CROWNS
                and not words[k-width]&0xC00):
            parts[k-width] = SMALL_CROWN
            group.add(k-width)
        footprints.append(group)
    if long_grass:
        for k,value in enumerate(words):
            if value&1023!=0x15 or value&0xC00:
                continue
            parts[k]=LONG_GRASS
            group={k}
            if k+width<len(words) and words[k+width]&1023==0x208 and not words[k+width]&0xC00:
                parts[k+width]=LONG_GRASS_ROOT
                group.add(k+width)
            footprints.append(group)
    unknown = {k for k, v in enumerate(words) if (v&1023 in FOREST_ART or (long_grass and v&1023==0x208)) and not parts[k]}
    # Do not expose an unclassified half-tree by clearing its known neighbor.
    # Its own shape cannot yet be capped, so retain the immediate dependency
    # units as well. This does not propagate into map-height forest strips.
    owner = {k: i for i, group in enumerate(footprints) for k in group}
    reserved = set(unknown)
    dependencies = set()
    for k in unknown:
        x, y = k%width, k//width
        for yy in range(max(0, y-1), min(height, y+2)):
            for xx in range(max(0, x-1), min(width, x+2)):
                i = owner.get(yy*width+xx)
                if i is not None:
                    dependencies.add(i)
    for i in dependencies:
        reserved.update(footprints[i])
    return ForestRegions(list(parts), footprints, unknown, reserved)


def forest_visual_id(parts, native, tiles, width, height, k, current_id=None):
    """Python reference of the bounded native C cap renderer for tests."""
    value = tiles[k]
    tid = value&1023 if current_id is None else current_id
    role = parts[k]
    if not role:
        return tid
    if role in (LONG_GRASS,LONG_GRASS_ROOT):
        if tid in (1,2,0xD,0x121) and k>=width and tiles[k-width]&1023==0x15 and not tiles[k-width]&0xC00:
            return 0x208
        return tid
    def removed(j):
        return (0 <= j < width*height and parts[j] in
                (BIG_TOP_LEFT, BIG_TOP_RIGHT, BIG_BOTTOM_LEFT, BIG_BOTTOM_RIGHT, SMALL_BODY)
                and native[j]&0xC00 and not tiles[j]&0xC00)
    def kept(j, expected):
        return 0 <= j < width*height and parts[j] == expected and bool(tiles[j]&0xC00)
    if not value&0xC00:
        # Generated water and whole new modules must not receive native-tree
        # overlays. A crown occupies ordinary, passable, former forest only.
        if tid not in (1, 0xD, 0x121):
            return tid
        if role == BIG_BOTTOM_LEFT and kept(k+width, BIG_TOP_LEFT):
            return 0x1CE
        if role == BIG_BOTTOM_RIGHT and kept(k+width, BIG_TOP_RIGHT):
            return 0x1CF
        if role == SMALL_BODY and kept(k+width, SMALL_BODY):
            return 0xE
        return tid
    old = native[k]&1023
    if role == SMALL_BODY:
        if old in (0xC6, 0xC7) and removed(k+width):
            return 0x16 if old == 0xC6 else 0x17
        return tid
    side = -1 if role in (BIG_TOP_LEFT, BIG_BOTTOM_LEFT) else 1
    lateral = k+side
    lateral_removed = (0 <= k%width+side < width and removed(lateral))
    if role in (BIG_TOP_LEFT, BIG_TOP_RIGHT):
        if lateral_removed:
            return 0x1D6 if side == -1 else 0x1D7
        return tid
    if role in (BIG_BOTTOM_LEFT, BIG_BOTTOM_RIGHT):
        below_removed = removed(k+width)
        if not (lateral_removed or below_removed):
            return tid
        outer = lateral_removed or old in (0x1DE, 0x1DF, 0x1E6, 0x1E7)
        cap = old in (0x1DC, 0x1DD, 0x1DE, 0x1DF) and not below_removed
        if side == -1:
            return 0x1DE if cap and outer else 0x1DC if cap else 0x1E6 if outer else 0x1E4
        return 0x1DF if cap and outer else 0x1DD if cap else 0x1E7 if outer else 0x1E5
    return tid
