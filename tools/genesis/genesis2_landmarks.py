"""Bounded landmark candidates in reviewed outdoor land.

The ecological tier is not an HM contract. Early sites are filtered by native
pre-Surf reachability and preferred over later routes. Script pockets and
water are excluded. Runtime must still validate the generated marker and its
approach; an optional later site never removes the route's native HM gates.
"""
PRE_SURF_MAPS = frozenset((
    'Route101', 'Route102', 'Route103', 'Route104', 'PetalburgWoods',
    'Route110', 'Route111', 'Route112', 'Route113', 'Route114', 'Route115',
    'Route116', 'Route117', 'JaggedPass',
))


def mirage_candidates(root, name, layout, words, geography):
    if name not in PRE_SURF_MAPS and not (name.startswith('Route') and name[5:].isdigit()):
        return []
    w, h = layout['width'], layout['height']
    editable = geography['editable']
    bins = {}
    from genesis2_progression import pre_surf_reachable
    reachable=pre_surf_reachable(root).get(name,frozenset())
    for y in range(2, min(h-2, 126)):
        for x in range(2, min(w-2, 126)):
            k = y*w+x
            region = geography['regions'][k]
            if not region:
                continue
            cells = (k,k+w)
            if any(not editable[j//8] & (1 << (j%8))
                   or geography['regions'][j] != region
                   or geography['media'][j] != 1
                   or words[j] & 0xC00
                   or words[j] & 1023 not in (1, 2, 0xD, 0x15, 0x121)
                   for j in cells):
                continue
            # At most sixteen spatially separated opportunities per map.
            bucket = (min(3, x*4//w), min(3, y*4//h))
            score = ((x*0x9E3779B1) ^ (y*0x85EBCA77)) & 0xFFFFFFFF
            if bucket not in bins or score < bins[bucket][0]:
                bins[bucket] = (score, k, k+w, 4 if k in reachable and k+w in reachable else 5)
    return [dict(marker=v[1], approach=v[2],stage=v[3]) for _, v in sorted(bins.items())]
