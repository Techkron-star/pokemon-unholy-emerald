"""Reviewed event islands and fail-closed scripted movement contracts.

A movement label alone does not describe the actor's starting position after
previous applies/calls. Translation scenes therefore need a reviewed island,
bound to script and object metadata hashes. Unknown/dynamic geometry commands
return reasons; the caller must disable new geometry for that map while it
may still render movement-equivalent climate appearances.
"""
from functools import lru_cache
import hashlib
from pathlib import Path
import re

MACROS_SHA = 'd5eb0a9630c52d3b8ba99d2bc1d54b0f5aaadeab6e2c5776732352bd0a4087da'
COMMON_SHA = 'a2f2945392150ca11a68defacab2fb1ef13786a0cd2dab6c899c7536bead58d8'

# Inclusive bounds include staging, intermediate jump cells and departure.
# Choreographies were reviewed in the checked source, not inferred from the
# initial object radius. Changing either file requires reviewing that island.
REVIEWS = {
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
    locked,reasons = set(),[]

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
            if len(args) != 2:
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
    review = REVIEWS.get(name)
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
