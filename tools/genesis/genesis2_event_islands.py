"""Reviewed event islands and fail-closed scripted movement contracts.

A movement label alone does not describe the actor's starting position after
previous applies/calls. Translation scenes therefore need a reviewed island,
bound to script and object metadata hashes. Unknown/dynamic geometry commands
return reasons; the caller must disable new geometry for that map while it
may still render movement-equivalent climate appearances.
"""
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import re

MACROS_SHA = 'd5eb0a9630c52d3b8ba99d2bc1d54b0f5aaadeab6e2c5776732352bd0a4087da'
COMMON_SHA = 'a2f2945392150ca11a68defacab2fb1ef13786a0cd2dab6c899c7536bead58d8'

# Inclusive bounds include staging, intermediate jump cells and departure.
# Choreographies were reviewed in the checked source, not inferred from the
# initial object radius. Changing either file requires reviewing that island.
REVIEWS = {
    'Route104': ('ec5bf776cc7ae88a6a7f9c33825fccdc37be7b173dfa65011efde980b6bf4155',
                 'c33dec5fb55aa866e7694e6db7c59eb4f84c67aa8394b9f42b696f382c090595',
                 ((10,49,19,56),(10,54,14,79))),
    'Route101': ('f2adde9c70125be3544e35cc7ac60a2c93aea57c4798ce0992496aeaa11dd5ad',
                 'dfe03125dde767699063b84c8401d85be93bb1f4a980589b0423b138df1a4427',
                 ((0,10,14,19),)),
    'Route103': ('a00eb645fdf673e14ca78e33518c67cc38be9aa398c714e628613ab60998f59b',
                 'f24d3b6c65dce7d862d1505ac1e1d613424f7ccee39b31dfe6bd451a1d334831',
                 ((7,0,13,12),)),
    'PetalburgWoods': ('1108c54edd44f6a9307d6f4a8d0b1bf7168f9a44fa0f61ed51046d8f584d93ba',
                       '09d0a721ee2c95c76843ed549303a8b7db4a8e47c859cf41527770fa770b7e79',
                       ((23,14,29,26),)),
    'Route118': ('f10e3f5aac5e68b39471da2a0f9b70fff94344e7c49c819f7d6d36529061df71',
                 '0fd2110be29123e4bb144a6ee74a459318e11033af4953ed2bc17258771cb3a3',
                 ((40,5,57,13),)),
    'Route119': ('8bd515d529b1437729401bc766558bf9671060840a14d629963b809f7be1f803',
                 '0d9cd9a966a994ad8b02fe75e97f3e9c3e945ec1f0e8a4c56a8ccd6c5ca07f13',
                 ((15,22,30,35),)),
    'Route120': ('f198facc670a4c5e18ed8c6cac6eb3467bf9c7b7b9754ed07a12a89bb3fa34d5',
                 '1755ce8b23b7474fa03a696e47b12c787b32cddec64f5401de9694b13fa520ba',
                 ((4,12,16,19),)),
    'Route121': ('675314131e9795dff67e665a26186b64c6c45f0c79c2fdfc7e8bfdb9183a5f41',
                 'a842424832b5ea550cf148495ee6466b4df3091bf8b17509a8d7b5c7bf9014f5',
                 ((27,4,33,18),)),
    'Route128': ('663c502c9c21bc103ecbfbc74fb211ab74cdee85d0868ecdd47a7f853aa02dfa',
                 '2cc18d7e619a869b3b8c543360a224d545a228eb45b329135b4ca9046bde2481',
                 ((30,10,42,26),)),
}

LABEL = re.compile(r'^([A-Za-z_][A-Za-z_0-9]*):{1,2}$')
DIRECTIONS = {'up': (0,-1),'down': (0,1),'left': (-1,0),'right': (1,0)}
ZERO_ACTIONS = {'lock_facing_direction','unlock_facing_direction','nurse_joy_bow',
                'enable_jump_landing_ground_effect','disable_jump_landing_ground_effect',
                'disable_anim','restore_anim','set_invisible','set_visible','reveal_trainer',
                'rock_smash_break','cut_tree','set_fixed_priority','clear_fixed_priority',
                'init_affine_anim','clear_affine_anim','hide_reflection','show_reflection',
                'lock_anim','unlock_anim','exit_pokeball','enter_pokeball'}


def _lines(text):
    return [line.split('@',1)[0].strip() for line in text.splitlines()]


def _labels(text):
    lines = _lines(text)
    return {match[1]: (lines,i+1) for i,line in enumerate(lines)
            if (match := LABEL.fullmatch(line))}


@lru_cache(maxsize=8)
def _global_labels(root):
    labels = {}
    for path in sorted((Path(root)/'data/scripts').glob('*.inc')):
        for name,block in _labels(path.read_text()).items():
            # Named labels are global assembly symbols; duplicates are not a
            # valid basis for choosing one arbitrary movement definition.
            if name in labels:
                labels[name] = None
            else:
                labels[name] = block
    return labels


def action_delta(action):
    """Known physical displacement, zero for known in-place actions.

    None means unreviewed semantics. It never means 'probably stationary'.
    """
    if action in ZERO_ACTIONS or action.startswith(('face_','delay_','emote_',
                                                   'walk_in_place_','jump_in_place_')):
        return 0,0
    if action == 'step_end':
        return 0,0
    for direction,vector in DIRECTIONS.items():
        if action.endswith('_'+direction):
            prefix = action[:-(len(direction)+1)]
            if prefix in {'walk','walk_slow','walk_fast','walk_faster','slide','player_run',
                          'jump','jump_special','ride_water_current','walk_slow_stairs'}:
                return vector
            if prefix == 'jump_2':
                return vector[0]*2,vector[1]*2
    return None


def movement_path(label, labels):
    """Relative visited cells through one literal movement, plus diagnostics.

    This is useful for validating reviewed chained scenes, not for assuming
    the start of each applymovement is the object's original spawn.
    """
    block = labels.get(label)
    if block is None:
        return None,'unknown or ambiguous movement '+label
    lines,index = block
    path = [(0,0)]
    for line in lines[index:]:
        if not line or LABEL.fullmatch(line):
            continue  # Adjacent labels can be aliases of the same movement.
        parts = line.split()
        if len(parts) != 1:
            return None,'parameterized movement action '+line
        action = parts[0]
        delta = action_delta(action)
        if delta is None:
            return None,'unknown movement action '+action
        if action == 'step_end':
            return path,None
        dx,dy = delta
        for _ in range(max(abs(dx),abs(dy))):
            px,py = path[-1]
            path.append((px+(dx>0)-(dx<0),py+(dy>0)-(dy<0)))
    return None,'unterminated movement '+label


def _literal(value):
    value = value.strip()
    if not re.fullmatch(r'-?(?:0[xX][0-9a-fA-F]+|[0-9]+)',value):
        return None
    return int(value,16 if value.lstrip('-').lower().startswith('0x') else 10)


def event_islands(root, name, meta, width, height):
    """Return (locked_cell_indices, reasons_to_disable_new_geometry).

    Callers must honor nonempty reasons. Appearance changes with proven
    movement equivalence may remain enabled independently of this geometry
    contract. This helper never mutates scripts, events or native tile data.
    """
    if width <= 0 or height <= 0:
        raise ValueError('invalid event-island dimensions')
    root = Path(root)
    script_path = root/'data/maps'/name/'scripts.inc'
    script = script_path.read_text()
    lines = _lines(script)
    locked,reasons = transport_cells(root,name,meta,width,height)
    review = REVIEWS.get(name)
    review_valid = bool(review and
        hashlib.sha256(script_path.read_bytes()).hexdigest() == review[0] and
        hashlib.sha256((script_path.parent/'map.json').read_bytes()).hexdigest() == review[1] and
        hashlib.sha256((root/'data/scripts/movement.inc').read_bytes()).hexdigest() == COMMON_SHA)

    def rectangle(x0,y0,x1,y1):
        locked.update(y*width+x for y in range(max(0,y0),min(height,y1+1))
                      for x in range(max(0,x0),min(width,x1+1)))

    for field,radius in (('coord_events',2),('warp_events',2),('object_events',2),('bg_events',1)):
        for event in meta.get(field,[]):
            rectangle(event['x']-radius,event['y']-radius,event['x']+radius,event['y']+radius)
    for line in lines:
        match = re.fullmatch(r'(setobjectxy(?:perm)?|setmetatile)\s+(.+)',line)
        if not match:
            continue
        args = [part.strip() for part in match[2].split(',')]
        coord_args = args[1:3] if match[1].startswith('setobject') else args[:2]
        if len(coord_args) != 2 or any(_literal(value) is None for value in coord_args):
            reasons.append('dynamic '+match[1]+' coordinates')
            continue
        x,y = (_literal(value) for value in coord_args)
        radius = 3 if match[1].startswith('setobject') else 2
        rectangle(x-radius,y-radius,x+radius,y+radius)

    applies = []
    for line in lines:
        match = re.fullmatch(r'applymovement\s+(.+)',line)
        if match:
            args = [part.strip() for part in match[1].split(',')]
            # One literal remote-actor call in the reviewed Briney boat
            # choreography; never accept arbitrary third arguments.
            known_remote = (name == 'Route104' and review_valid and args ==
                ['LOCALID_ROUTE104_BOAT','Route104_Movement_SailToDewfordAfterDadCalls','MAP_ROUTE104'])
            if len(args) != 2 and not known_remote:
                reasons.append('dynamic or cross-map applymovement')
            else:
                applies.append((args[0],args[1]))
    if not applies:
        return locked,sorted(set(reasons))
    if hashlib.sha256((root/'asm/macros/movement.inc').read_bytes()).hexdigest() != MACROS_SHA:
        reasons.append('movement action definitions require review')
    labels = dict(_global_labels(str(root.resolve())))
    labels.update(_labels(script))
    translated = False
    for _,label in applies:
        path,error = movement_path(label,labels)
        if error:
            reasons.append(error)
        elif len(path) > 1:
            translated = True
    if review:
        script_sha,meta_sha,rects = review
        if (hashlib.sha256(script_path.read_bytes()).hexdigest() != script_sha
            or hashlib.sha256((script_path.parent/'map.json').read_bytes()).hexdigest() != meta_sha
            or hashlib.sha256((root/'data/scripts/movement.inc').read_bytes()).hexdigest() != COMMON_SHA):
            reasons.append('scripted island review changed for '+name)
        else:
            for rect in rects:
                rectangle(*rect)
    elif translated:
        reasons.append('scripted displacement requires an island review for '+name)
    return locked,sorted(set(reasons))


# These scripted transports move across live map connections, not via a warp.
# Bind both directions, docks, connection offsets and dimensions to review.
TRANSPORT_FILES = {
    'asm/macros/movement.inc': MACROS_SHA,
    'data/scripts/movement.inc': COMMON_SHA,
    'data/maps/Route104/map.json': 'c33dec5fb55aa866e7694e6db7c59eb4f84c67aa8394b9f42b696f382c090595',
    'data/maps/Route105/map.json': '3ffb516abcb3731e5019b73c7c786fa0012bfc4318be5a17b93c3482afc28925',
    'data/maps/Route106/map.json': '3cb24f56b5570f4e93d4e9d6396779ec5343882d37d9b306e30c7207b2fbf94b',
    'data/maps/DewfordTown/map.json': 'd67cd6444fc99fa8ffdbb733d88cbfd51dbd2a0f65d64454e8cea5404bf02aae',
    'data/maps/Route107/map.json': '99d5c96b706a955d115b9c6bc24d5f2afb407eba100152511f659e426e648c23',
    'data/maps/Route108/map.json': '9434cfb285a05b3541b527e913921befca1a0f60051e7026180407aff3bdfd30',
    'data/maps/Route109/map.json': '292034d7e924b23c27a23b1d33df88ba255353b6311f9054cf06f73cd00cafaa',
    'data/maps/Route104/scripts.inc': 'ec5bf776cc7ae88a6a7f9c33825fccdc37be7b173dfa65011efde980b6bf4155',
    'data/maps/DewfordTown/scripts.inc': '49f8dcc44cb6a7309dea7486a9912f183b8e535ca65a2346ab301d55856f3bad',
    'data/maps/Route109/scripts.inc': 'f22f628f1dc6143347f61dd78eb8be5e03ec052a88c3424fd24582301ddc0c7a',
    'data/maps/Route104_MrBrineysHouse/scripts.inc': 'c99108701570a0950ab2794a9794fd84ec6d80e10011450debac3968055d56af',
}
TRANSPORT_DIMENSIONS = {'Route104':(40,80),'Route105':(40,80),'Route106':(80,20),
                        'DewfordTown':(20,20),'Route107':(60,20),'Route108':(60,20),
                        'Route109':(40,63)}

def _transport_trace(maps,dimensions,start,path):
    """Trace reviewed literal steps through exact connection intervals."""
    symbols = {m['id']: name for name,m in maps.items()}
    name,x,y = start
    visited = [(name,x,y)]
    for (ax,ay),(bx,by) in zip(path,path[1:]):
        x += bx-ax; y += by-ay
        w,h = dimensions[name]
        if not (0 <= x < w and 0 <= y < h):
            direction = 'left' if x < 0 else 'right' if x >= w else 'up' if y < 0 else 'down'
            candidates = []
            for connection in maps[name].get('connections') or []:
                if connection['direction'] != direction: continue
                target = symbols.get(connection['map'])
                if target is None: continue
                tw,th = dimensions[target];offset = connection['offset']
                tx = x+tw if direction == 'left' else x-w if direction == 'right' else x-offset
                ty = y+th if direction == 'up' else y-h if direction == 'down' else y-offset
                if 0 <= tx < tw and 0 <= ty < th: candidates.append((target,tx,ty))
            if len(candidates) != 1:
                raise ValueError('ambiguous or missing Briney connection '+name+' '+direction)
            name,x,y = candidates[0]
        visited.append((name,x,y))
    return visited

def transport_cells(root,name,meta,width,height):
    """Immutable Briney boat corridors, including ida/vuelta and both docks.

    Returns reasons to disable geometry if any reviewed dependency changes.
    The check intentionally runs per extraction rather than caching hashes:
    a changed connection must not retain stale authority in a long process.
    """
    if name not in TRANSPORT_DIMENSIONS: return set(),[]
    root = Path(root)
    for filename,digest in TRANSPORT_FILES.items():
        path = root/filename
        if not path.exists() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            return set(),['Briney transport review changed: '+filename]
    layouts = {l['id']:l for l in json.loads((root/'data/layouts/layouts.json').read_text())['layouts']}
    maps = {n:json.loads((root/'data/maps'/n/'map.json').read_text()) for n in TRANSPORT_DIMENSIONS}
    if meta != maps[name] or (width,height) != TRANSPORT_DIMENSIONS[name]:
        return set(),['Briney transport input changed: '+name]
    for n,m in maps.items():
        l = layouts.get(m['layout'],{})
        if (l.get('width'),l.get('height')) != TRANSPORT_DIMENSIONS[n]:
            return set(),['Briney transport dimensions changed: '+n]
    specs = [('Route104','Route104_Movement_SailToDewford',('Route104',12,54),('DewfordTown',12,8)),
             ('DewfordTown','DewfordTown_Movement_SailToPetalburg',('DewfordTown',12,8),('Route104',12,54)),
             ('DewfordTown','DewfordTown_Movement_SailToSlateport',('DewfordTown',12,8),('Route109',21,26)),
             ('Route109','Route109_Movement_SailToDewford',('Route109',21,26),('DewfordTown',12,8))]
    points = []
    try:
        for source,label,start,end in specs:
            labels = _labels((root/'data/maps'/source/'scripts.inc').read_text())
            path,error = movement_path(label,labels)
            if error: raise ValueError(error)
            visited = _transport_trace(maps,TRANSPORT_DIMENSIONS,start,path)
            if visited[-1] != end: raise ValueError('Briney transport endpoint changed: '+label)
            points.extend(visited)
    except ValueError as error:
        return set(),[str(error)]
    locked = set()
    for map_name,x,y in points:
        if map_name == name:
            locked.update(yy*width+xx for yy in range(max(0,y-2),min(height,y+3))
                          for xx in range(max(0,x-2),min(width,x+3)))
    # House exit, embarkation and rival's staging include land beside the dock.
    if name == 'Route104':
        locked.update(yy*width+xx for yy in range(49,57) for xx in range(10,20))
    return locked,[]
