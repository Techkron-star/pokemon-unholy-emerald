#!/usr/bin/env python3
"""Preserving General+secondary visual banks with spatially selectable biomes.

Native graphics/metatiles remain at their original indices. Biome variants
append metatiles with private biome palettes in demonstrably unused MAP palette
banks (6..12, never UI13..15). Native tree/grass shapes retain complete layers.
Tundra reuses the real Icefall/Seafoam floor texture in reviewed unused graphics
slots and falls back to General floor art when the native bank is full. Desert
soil uses real General sand; other variants retain the native pixel shapes.
No building, script, movement behavior or original collision is overwritten.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import zlib

BIOMES = ('plains','forest','jungle','desert','tundra','wetland','ashland')
PLAINS,FOREST,JUNGLE,DESERT,TUNDRA,WETLAND,ASHLAND=range(7)
METATILE_CAPACITY=2048
GRAPHICS_CAPACITY=1024
TREE_IDS=(0x1D6,0x1D7,0x1E6,0x1E7)
TREE_PARTS=frozenset((0x00E,0x00F,0x016,0x017,0x01D,0x01E,0x01F,
                     0x025,0x02E,0x02F,0x0C6,0x0C7,0x0CE,0x1C6,0x1C7,0x1CE,0x1CF,
                     0x1D4,0x1D5,0x1D6,0x1D7,0x1DC,0x1DD,0x1DE,0x1DF,
                     0x1E3,0x1E4,0x1E5,0x1E6,0x1E7))
GROUND_IDS=frozenset((1,2,0x113,0x114,0x115,0x119,0x11A,0x120,0x121,0x122,
                      0x128,0x129,0x12A,0x1D0,0x1D1,0x1D2,0x1D8,0x1D9,0x1DA,
                      0x1E0,0x1E1,0x1E2,0x1E8,0x1E9,0x1EA))
# Reviewed ordinary cliff faces and directional jump ledges. Their pixel
# layers may change tone; the complete native directional behavior is retained.
CLIFF_IDS=(frozenset(range(0x68,0xA7))|frozenset((0xAC,0xAF))
           |frozenset(range(0xD3,0xD8))|frozenset(range(0xDB,0xE8)))
# These secondary callbacks are NULL: no animation can overwrite appended art.
ICE_GRAPHICS_SECONDARIES=frozenset(('gTileset_Petalburg','gTileset_Fortree',
                                   'gTileset_Lilycove','gTileset_Fallarbor'))
ICE_FLOOR_METATILE=0x281
ICE_PRIMARY_GRAPHICS=640
ICE_PRIMARY_METATILES=640
FORTREE_ROOT_REVIEW={
    'tiles.png':'d366e2c756a226d916b010e2027f851ac912ed43d418e4e5efb419b7cf03fe15',
    'metatiles.bin':'6b2cca5405514a7c69ad65575ead55ea69d2936bf6a9925ffad8db32c80e06b0',
    'metatile_attributes.bin':'a26d3ee08beba6c1c5a4b450d30555ec2c1e69ec77c34beb3c3ced7a34df901c',
}
POND_IDS=frozenset((0xA1,0xB0,0xB1,0xB2,0xB8,0xBA,0xC0,0xC2))
PUDDLE_IDS=frozenset((0xC8,0xC9,0xCA,0xD0,0xD1,0xD2,0xD8,0xD9,0xDA))
SHORE_IDS=(2,0xB0,0xB1,0xB2,0xB8,0xBA,0xC0,0xC2)
NATIVE_STYLE={'floor':1,'tall':0xD,'tree':list(TREE_IDS),'pond':0xA1}
NATURAL_REVIEW_SHA256='b10166cd6694de1041500e7e810b01bd74e58a34b59a188e48043d8a36d27f6f'

class VisualError(ValueError): pass
class VisualCapacityError(VisualError): pass


def canonical(v): return json.dumps(v,sort_keys=True,separators=(',',':')).encode()
def crc(v): return zlib.crc32(canonical(v))
def words(data):
    if len(data)%2: raise VisualError('odd native word array')
    return list(struct.unpack('<'+'H'*(len(data)//2),data))

def classify_general(entry, attributes=None):
    """Conservative native-art class; collision/elevation remain caller-owned.

    Buildings/doors, HM ledges, cut/secret-base trees and puzzle behavior are
    excluded. Water-rock graphics are surfable decoration, NEVER solid rocks.
    """
    mid=entry&1023
    if mid>=512:return None
    behavior=(attributes[mid]&255) if attributes is not None else None
    if mid in TREE_PARTS and behavior in (None,0,2):return 'tree'
    if mid in GROUND_IDS and behavior in (None,0):return 'ground'
    if mid==0xD and behavior in (None,2):return 'tall'
    if mid==0x15 and behavior in (None,3):return 'long_grass'
    if mid in CLIFF_IDS and behavior in (None,0,0xC,0x38,0x39,0x3B,0x3E,0x3F):return 'cliff'
    if mid in POND_IDS and behavior in (None,0x10):return 'pond'
    if mid in PUDDLE_IDS and behavior in (None,0x16):return 'puddle'
    if mid in (0xC4,0xCC) and behavior in (None,0x10):return 'water_decoration'
    if mid in (0x14E,0x14F) and behavior in (None,0x12):return 'deep'
    if mid in (0x170,0x171,0x178,0x179,0x180,0x181,0x188,0x189,0x18A,
               0x190,0x191,0x192,0x198,0x199,0x19A,0x19B,0x19C,
               0x11B,0x11C,0x11D,0x123,0x124,0x125,0x12B,0x12C,0x12D,
               0x13D,0x145,0x146) and behavior in (None,0,0x15):return 'sea_coast'
    return None


def indexed_png(path):
    """Dependency-free indexed PNG reader for the original non-interlaced assets."""
    b=Path(path).read_bytes()
    if b[:8]!=b'\x89PNG\r\n\x1a\n':raise VisualError('not PNG')
    pos=8;idat=bytearray();header=None
    while pos<len(b):
        if pos+12>len(b):raise VisualError('truncated PNG chunk')
        n=struct.unpack_from('>I',b,pos)[0];tag=b[pos+4:pos+8];part=b[pos+8:pos+8+n]
        if pos+n+12>len(b):raise VisualError('truncated PNG')
        if zlib.crc32(tag+part)!=struct.unpack_from('>I',b,pos+n+8)[0]:raise VisualError('PNG CRC mismatch')
        if tag==b'IHDR':header=struct.unpack('>IIBBBBB',part)
        if tag==b'IDAT':idat.extend(part)
        pos+=n+12
    if header is None:raise VisualError('missing PNG header')
    w,h,depth,color,comp,filt,interlace=header
    if depth not in (4,8) or color!=3 or comp or filt or interlace or w%8 or h%8 or not 0<w*h<=65536:
        raise VisualError('unsupported native PNG contract')
    try:raw=zlib.decompress(idat)
    except zlib.error as e:raise VisualError('invalid PNG stream') from e
    stride=(w*depth+7)//8
    if len(raw)!=(stride+1)*h:raise VisualError('PNG scanline capacity')
    rows=[];prev=bytearray(stride);at=0
    for _ in range(h):
        f=raw[at];at+=1;row=bytearray(raw[at:at+stride]);at+=stride
        if f>4:raise VisualError('unknown PNG filter')
        for x in range(stride):
            left=row[x-1] if x else 0;up=prev[x];ul=prev[x-1] if x else 0
            if f==1:row[x]=(row[x]+left)&255
            if f==2:row[x]=(row[x]+up)&255
            if f==3:row[x]=(row[x]+(left+up)//2)&255
            if f==4:
                p=left+up-ul;pa,pb,pc=abs(p-left),abs(p-up),abs(p-ul)
                row[x]=(row[x]+(left if pa<=pb and pa<=pc else up if pb<=pc else ul))&255
        pixels=list(row) if depth==8 else [v for q in row for v in (q>>4,q&15)][:w]
        if any(v>15 for v in pixels):raise VisualError('native art exceeds4bpp')
        rows.append(pixels);prev=row
    tiles=[]
    for ty in range(0,h,8):
        for tx in range(0,w,8):
            tile=[]
            for dy in range(8):
                for dx in range(0,8,2):
                    tile.append(rows[ty+dy][tx+dx]|rows[ty+dy][tx+dx+1]<<4)
            tiles.append(tile)
    return tiles


def palette(path):
    rows=Path(path).read_text().splitlines()
    if rows[:3]!=['JASC-PAL','0100','16'] or len(rows)<19:raise VisualError('palette contract')
    values=[]
    for line in rows[3:19]:
        r,g,b=map(int,line.split())
        if not all(0<=v<=255 for v in (r,g,b)):raise VisualError('palette channel')
        values.append((r>>3)|((g>>3)<<5)|((b>>3)<<10))
    return values


def tileset_folder(root, symbol):
    if not re.fullmatch(r'gTileset_[A-Za-z0-9_]+',symbol):raise VisualError('tileset symbol')
    suffix=symbol[len('gTileset_'):]
    text=(root/'src/data/tilesets/metatiles.h').read_text()
    match=re.search(r'\bgMetatiles_'+re.escape(suffix)+r'\[\]\s*=\s*INCBIN_U16\("([^\"]+)/metatiles.bin"\)',text)
    if not match:raise VisualError(f'unknown native tileset alias:{symbol}')
    return root/match.group(1)


def bgr555(r,g,b): return r|(g<<5)|(b<<10)


def variant_palette(source, biome, ice_palette=None):
    result=list(source)
    for i in (1,2,3,4,12,13,14,15):
        v=source[i];r,g,b=v&31,(v>>5)&31,(v>>10)&31;lum=(2*r+3*g+b)//6
        if biome in (JUNGLE,WETLAND):r,g,b=r*3//4,g*4//5,b*3//4
        elif biome==ASHLAND:
            shade=5+lum*3//5;r,g,b=shade,shade,shade+1
        result[i]=bgr555(min(r,31),min(g,31),min(b,31))
    if biome==TUNDRA:
        # Canopy and floor use distinct ramps. The old luminance transform
        # washed every green into near-white and erased the tree silhouette.
        canopy=((30,31,31),(25,29,30),(17,23,26),(10,16,19))
        wood=((19,21,22),(11,13,16),(15,17,19),(7,9,12))
        stone=((28,29,30),(17,21,24),(12,16,20))
        for i,color in enumerate(canopy+wood+stone,1):result[i]=bgr555(*color)
        ice=ice_palette or [0]+[bgr555(*c) for c in ((23,26,28),(23,24,28),(21,22,26),(18,19,21))]
        result[12:16]=ice[1:5]
    elif biome==ASHLAND:
        # These entries appear in retained natural cliff/shore parts, never
        # in buildings: the whitelist alone opts an appearance into this bank.
        for i in range(5,12):
            v=source[i];lum=(2*(v&31)+3*((v>>5)&31)+((v>>10)&31))//6
            shade=5+lum*3//5;result[i]=bgr555(shade,shade,min(31,shade+1))
    return result


def ice_floor_source(root):
    folder=tileset_folder(root,'gTileset_SeafoamIslands')
    refs=words((folder/'metatiles.bin').read_bytes())[(ICE_FLOOR_METATILE-ICE_PRIMARY_METATILES)*8:(ICE_FLOOR_METATILE-ICE_PRIMARY_METATILES+1)*8]
    tiles=indexed_png(folder/'tiles.png')
    # Reviewed ordinary Icefall floor; puzzle ice, walls and cave behavior are
    # not imported. Only the existing four 8x8 pixel shapes are reused.
    if refs!=[0x8281,0x8282,0x8291,0x8292,0,0,0,0]:
        raise VisualError('reviewed Icefall floor changed')
    selected=[tiles[(ref&1023)-ICE_PRIMARY_GRAPHICS] for ref in refs[:4]]
    if any(not 1<=n<=4 for tile in selected for byte in tile for n in (byte&15,byte>>4)):
        raise VisualError('reviewed Icefall floor palette indices changed')
    # Relocate floor colors into General's soil ramp, leaving the tree's own
    # 1..4 canopy ramp available in the same private palette.
    selected=[[((byte&15)+11)|(((byte>>4)+11)<<4) for byte in tile] for tile in selected]
    return folder,selected,palette(folder/'palettes/08.pal')


def build_visual_bank(root,layout,requested_biomes=None):
    root=Path(root)
    if layout.get('layout_version')!='emerald' or layout.get('primary_tileset')!='gTileset_General':
        raise VisualError('visual bank currently requires Emerald General primary')
    primary=tileset_folder(root,layout['primary_tileset']);secondary=tileset_folder(root,layout['secondary_tileset'])
    pm=words((primary/'metatiles.bin').read_bytes());sm=words((secondary/'metatiles.bin').read_bytes())
    pa=words((primary/'metatile_attributes.bin').read_bytes());sa=words((secondary/'metatile_attributes.bin').read_bytes())
    pt=indexed_png(primary/'tiles.png');st=indexed_png(secondary/'tiles.png')
    if len(pm)!=4096 or len(pa)!=512 or len(pt)!=512 or len(sm)%8 or len(sa)!=len(sm)//8:
        raise VisualError('native tileset capacities/attributes differ')
    if len(sm)//8>512 or len(st)>512:raise VisualError('secondary exceeds native capacity')
    metatiles=pm+sm;attributes=pa+sa;tiles=pt+st
    palettes=sum([palette((primary if i<6 else secondary)/'palettes'/f'{i:02}.pal') for i in range(16)],[])
    original={'metatileCount':len(attributes),'tileCount':len(tiles),'paletteWords':list(palettes),
              # Some unused native metatiles (Petalburg 24A/24B) refer to art
              # not present in their PNG. Preserve them without selecting them.
              'unpopulatedGraphicsMetatiles':sorted({i//8 for i,v in enumerate(metatiles) if (v&1023)>=len(tiles)})}
    occupied=set(range(6))|set(range(13,16))|{v>>12 for v in metatiles}
    free=[i for i in range(6,13) if i not in occupied]
    palette_mask=0;warnings=[];styles=[dict(NATIVE_STYLE,tree=list(TREE_IDS)) for _ in BIOMES]
    styles[DESERT]['floor']=0x121
    requested=set(range(7)) if requested_biomes is None else set(requested_biomes)
    if not requested<=set(range(7)):raise VisualError('biome index out of range')
    lookup={(tuple(metatiles[i*8:i*8+8]),attributes[i]):i for i in range(len(attributes))}
    def append_meta(refs,attr):
        key=(tuple(refs),attr)
        if key in lookup:return lookup[key]
        if len(attributes)>=METATILE_CAPACITY:raise VisualCapacityError('appearance metatile bank full')
        mid=len(attributes);metatiles.extend(refs);attributes.append(attr);lookup[key]=mid;return mid
    def clone(mid,bank,natural_edges=False):
        sources=(2,3,5) if natural_edges else (2,)
        refs=[(v&0xFFF)|(bank<<12) if v>>12 in sources else v for v in pm[mid*8:mid*8+8]]
        return append_meta(refs,pa[mid])
    source_palette=palettes[32:48]
    ice_folder,ice_tiles,ice_palette=ice_floor_source(root)
    ice_floor_refs=None
    ice_sources=[ice_folder/'palettes/08.pal']
    ice_texture={'source':'gTileset_SeafoamIslands', 'metatile':ICE_FLOOR_METATILE,
                 'used':False, 'reason':'secondary graphics have no reviewed animation-free space'}
    if TUNDRA in requested and layout['secondary_tileset'] in ICE_GRAPHICS_SECONDARIES and len(tiles)+4<=GRAPHICS_CAPACITY:
        first=len(tiles);tiles.extend(ice_tiles)
        ice_floor_refs=[first+i for i in range(4)]+[0]*4
        ice_texture.update(used=True,reason='four appended graphics; original indices retained',graphics=list(range(first,first+4)))
        ice_sources.extend([ice_folder/'tiles.png',ice_folder/'metatiles.bin'])
    biome_palettes={}
    own_mask=(1<<PLAINS)|(1<<FOREST)|(1<<DESERT)
    # Most distinctive palettes first; the same jungle art serves humid forest
    # and wetland, whose water/land geometry differentiates their silhouettes.
    for biome in (TUNDRA,ASHLAND,JUNGLE):
        aliases=(JUNGLE,WETLAND) if biome==JUNGLE else (biome,)
        if not any(b in requested for b in aliases):continue
        if not free or len(attributes)+6>METATILE_CAPACITY:
            warnings.append({'biomes':[BIOMES[b] for b in aliases], 'reason':'no free map palette or 6 appearance slots'})
            continue
        bank=free.pop(0);palette_mask|=1<<bank
        palettes[bank*16:(bank+1)*16]=variant_palette(source_palette,biome,ice_palette)
        if biome==TUNDRA and ice_floor_refs is not None:
            floor=append_meta([v|(bank<<12) for v in ice_floor_refs[:4]]+[0]*4,pa[1])
        else:floor=clone(1,bank)
        representation={'floor':floor,'tall':clone(0xD,bank),
                        'tree':[clone(mid,bank) for mid in TREE_IDS],'pond':0xA1}
        for b in aliases:
            styles[b]=dict(representation,tree=list(representation['tree']));own_mask|=1<<b
            biome_palettes[b]=bank
    # Desert retains real native sand; ash-gray deadwood is an optional shared
    # vegetation variant rather than recoloring all original trees/buildings.
    if own_mask&(1<<ASHLAND):
        styles[DESERT]['tree']=list(styles[ASHLAND]['tree']);styles[DESERT]['tall']=styles[ASHLAND]['tall']
    remap=[]
    for biome in range(7):
        row=list(range(512));bank=biome_palettes.get(biome)
        if bank is not None:
            edges=biome in (TUNDRA,ASHLAND)
            for mid in range(512):
                kind=classify_general(mid,pa)
                if kind in ('tree','ground','tall','long_grass','puddle') or (edges and kind in ('cliff','pond','sea_coast')):
                    row[mid]=clone(mid,bank,edges)
        row[1]=styles[biome]['floor'];row[0xD]=styles[biome]['tall']
        for mid,variant in zip(TREE_IDS,styles[biome]['tree']):row[mid]=variant
        if biome==DESERT and ASHLAND in biome_palettes:
            for mid in sorted(TREE_PARTS):row[mid]=clone(mid,biome_palettes[ASHLAND])
            row[0x15]=clone(0x15,biome_palettes[ASHLAND])
        remap.extend(row)
    long_grass_roots=[0xFFFF]*7
    if layout['secondary_tileset']=='gTileset_Fortree':
        if any(hashlib.sha256((secondary/name).read_bytes()).hexdigest()!=sha for name,sha in FORTREE_ROOT_REVIEW.items()):
            raise VisualError('Fortree long-grass silhouette assets require review')
        root_refs=sm[8*8:9*8]
        if len(root_refs)!=8 or sa[8]&255!=9 or any(v>>12!=2 for v in root_refs if v&1023):
            raise VisualError('reviewed Fortree long-grass root changed')
        for biome in range(7):
            bank=biome_palettes.get(ASHLAND if biome==DESERT else biome)
            long_grass_roots[biome]=0x208 if bank is None else append_meta(
                [(v&0xFFF)|(bank<<12) if v>>12==2 else v for v in root_refs],sa[8])
    transitions=[];missing=0
    for a in range(7):
        for b in range(7):
            fa,fb=styles[a]['floor'],styles[b]['floor']
            for mask in range(16):
                mid=fa
                # Blend only on the lower-index biome side. Both cells writing
                # opposing half-edges would otherwise produce an A/B/A/B strip.
                if a<b and fa!=fb and mask:
                    qa=metatiles[fa*8:fa*8+8];qb=metatiles[fb*8:fb*8+8]
                    use=(mask&9,mask&3,mask&12,mask&6)
                    refs=[qb[q] if use[q] else qa[q] for q in range(4)]+[0]*4
                    try:mid=append_meta(refs,0)
                    except VisualCapacityError:missing+=1
                transitions.append(mid)
    if missing:warnings.append({'transitionsMissing':missing,'reason':'appearance capacity; from-biome fallback'})
    source_paths=[p for folder in (primary,secondary)
                  for p in [folder/'tiles.png',folder/'metatiles.bin',folder/'metatile_attributes.bin',
                            *sorted((folder/'palettes').glob('*.pal'))]]+ice_sources
    result={'version':1,'primary':layout['primary_tileset'],'secondary':layout['secondary_tileset'],
            'metatiles':metatiles+[0]*(METATILE_CAPACITY*8-len(metatiles)),
            'attributes':attributes+[0]*(METATILE_CAPACITY-len(attributes)),
            'palettes':palettes,'tiles':[v for tile in tiles for v in tile]+[0]*((1024-len(tiles))*32),
            'styles':styles,'transitions':transitions,'remap':remap,'longGrassRoots':long_grass_roots,'paletteMask':palette_mask,'styleMask':own_mask,
            'metatileCount':len(attributes),'tileCount':len(tiles),'original':original,
            'virtual':{'first':1024,'count':max(0,len(attributes)-1024),'appearanceOnly':True},
            'capacity':{'metatilesRemaining':METATILE_CAPACITY-len(attributes),'graphicsRemaining':1024-len(tiles),
                        'mapPalettesRemaining':free,'mapPaletteLimit':13,'reservedUiPalettes':[13,14,15]},
            'warnings':warnings,'provenance':{'mode':'native-index-preserving palette-art variants',
            'groundDesert':'General0x121 sand; default grass shape is never relabeled snow sand',
            'tundra':'Icefall/Seafoam floor texture where reviewed graphics capacity permits; complete General vegetation and natural edge layers in a private frost palette',
            'tundraTexture':ice_texture,
            'ashland':'native General ground/tree pixel shapes with ash-color palette transformation',
            'sourceSha256':{str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest()
                           for p in source_paths}}}
    result['hash']=crc({k:v for k,v in result.items() if k!='hash'})
    return result


def emit_visual_bank(lines,bank,symbol):
    if not re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*',symbol):raise VisualError('invalid C bank symbol')
    def emit(kind,name,data):
        lines.append(f'static const {kind} {name}[] = {{')
        for i in range(0,len(data),16):lines.append('    '+','.join(hex(v) for v in data[i:i+16])+',')
        lines.append('};')
    emit('uint16_t',symbol+'Metatiles',bank['metatiles'])
    emit('uint16_t',symbol+'Attributes',bank['attributes'])
    emit('uint16_t',symbol+'Palettes',bank['palettes'])
    data=bank['tiles'];emit('uint32_t',symbol+'Tiles',[int.from_bytes(bytes(data[i:i+4]),'little') for i in range(0,len(data),4)])
    emit('uint16_t',symbol+'Transitions',bank['transitions'])
    emit('uint16_t',symbol+'Remap',bank['remap'])
    emit('uint16_t',symbol+'LongGrassRoots',bank['longGrassRoots'])
    lines.append(f'static const struct G2_VisualStyle {symbol}Styles[] = {{')
    for s in bank['styles']:
        lines.append('    {'+f'{s["floor"]},{s["tall"]},'+'{'+','.join(map(str,s['tree']))+'},'+str(s['pond'])+'},')
    lines.append('};')
    lines.append(f'static const struct G2_VisualBank {symbol} = '+'{'+','.join([
        symbol+'Metatiles',symbol+'Attributes',symbol+'Palettes','(const uint8_t *)'+symbol+'Tiles',
        symbol+'Styles',symbol+'Transitions',hex(bank['hash'])+'u',str(bank['metatileCount']),
        str(bank['tileCount']),str(bank['paletteMask']),str(bank['styleMask']),symbol+'Remap',symbol+'LongGrassRoots'])+'};')
    return symbol


def natural_modules(root,bank=None,biome=0):
    """Complete native-part modules, with explicit per-cell land/water media.
    Pond is assembled from matching native edge parts. Island is an exact
    5x5 native footprint from Route110, including its water halo. No events or
    objects are imported. Rock metatiles C4/CC remain surfable decoration.
    """
    root=Path(root)
    if not 0<=biome<len(BIOMES):raise VisualError('biome index out of range')
    # Appearance IDs are never packed into a physical cell: collision/elevation
    # share that u16 and the native map-grid metatile mask is only ten bits.
    floor=0x3001;ground=[floor]*4
    pond=[*ground,floor,0x10B0,0x10B2,floor,floor,0x10B8,0x10BA,floor,floor,0x3002,0x3002,floor]
    ls=json.loads((root/'data/layouts/layouts.json').read_text())['layouts']
    source=next(l for l in ls if l['id']=='LAYOUT_ROUTE110');raw=(root/source['blockdata_filepath']).read_bytes();grid=words(raw);w=source['width']
    island=[grid[(45+y)*w+24+x] for y in range(5) for x in range(5)]
    expected=[0x1170]*5+[0x1178,0x3002,0x3002,0x3002,0x1179]+[0x1192,0x3001,0x3001,0x3001,0x1190]+[0x119A,0x118A,0x3001,0x3001,0x1190]+[0x1170,0x119A,0x1189,0x1189,0x1198]
    if island!=expected:raise VisualError('reviewed native island changed')
    primary=tileset_folder(root,'gTileset_General')
    reviewed_paths=['tiles.png','metatiles.bin','metatile_attributes.bin']+[f'palettes/{i:02}.pal' for i in range(6)]
    reviewed_sources={name:hashlib.sha256((primary/name).read_bytes()).hexdigest() for name in reviewed_paths}
    reviewed_hash=hashlib.sha256(canonical(reviewed_sources)).hexdigest()
    if reviewed_hash!=NATURAL_REVIEW_SHA256:raise VisualError('reviewed natural primary assets changed')
    attrs=words((primary/'metatile_attributes.bin').read_bytes())
    metas=words((primary/'metatiles.bin').read_bytes())
    for cell in pond+island:
        mid=cell&1023
        if mid>=512:raise VisualError('module contains secondary metatile')
        behavior=attrs[mid]&255
        if behavior not in (0,0x10,0x15):raise VisualError('module contains unsafe native behavior')
        if (cell>>12)!=(1 if behavior in (0x10,0x15) else 3) or cell&0xC00:
            raise VisualError('module medium/collision mismatch')
        if any((v&1023)>=512 for v in metas[mid*8:mid*8+8]):raise VisualError('module requires secondary graphics')
    result=[]
    for name,width,height,kind,cells,source in [
        ('pond_native_edges',4,4,3,pond,{'layout':'LAYOUT_ROUTE102','composition':'GeneralPondB0/B2+B8/BA+lowerGrass2',
                                      'shorelinePalette':'native; scene ground may use biome variant'}),
        ('island_native_complete',5,5,4,island,{'layout':'LAYOUT_ROUTE110','x':24,'y':45,'sourceSha256':hashlib.sha256(raw).hexdigest()})]:
        source.update(primary_only=True,nativeReviewSha256=reviewed_hash)
        module={'name':name,'width':width,'height':height,'kind':kind,'cells':cells,'source':source,
                'media':['land' if attrs[cell&1023]&255==0 else 'pond' if attrs[cell&1023]&255==0x10 else 'sea' for cell in cells]}
        module['hash']=crc(module);result.append(module)
    return result


def render_preview(bank,path,root=None):
    """Optional exact-asset QA atlas; Pillow is not needed by bank generation."""
    from PIL import Image,ImageDraw
    image=Image.new('RGB',(7*112,280),(24,24,32));draw=ImageDraw.Draw(image)
    def metatile(mid):
        tile=Image.new('RGB',(16,16));refs=bank['metatiles'][mid*8:mid*8+8]
        for q,ref in enumerate(refs):
            graphics=ref&1023;pal=(ref>>12)*16
            for y in range(8):
                for x in range(8):
                    tx=7-x if ref&0x400 else x;ty=7-y if ref&0x800 else y
                    v=bank['tiles'][graphics*32+ty*4+tx//2];color=(v>>(4*(tx&1)))&15
                    if q>=4 and not color:continue
                    rgb=bank['palettes'][pal+color]
                    tile.putpixel(((q%4%2)*8+x,(q%4//2)*8+y),tuple(((rgb>>shift)&31)*255//31 for shift in (0,5,10)))
        return tile
    for biome,name in enumerate(BIOMES):
        left=biome*112;draw.text((left+4,4),name,fill='white');style=bank['styles'][biome]
        for y in range(6):
            for x in range(6):image.paste(metatile(style['floor']),(left+4+x*16,24+y*16))
        for q,mid in enumerate(style['tree']):image.paste(metatile(mid),(left+20+(q%2)*16,40+(q//2)*16))
        for y in range(2):
            for x in range(2):image.paste(metatile(style['tall']),(left+52+x*16,88+y*16))
        draw.text((left+4,128), 'native fallback' if not bank['styleMask']&(1<<biome) else 'available',fill='white')
    if root is not None:
        for index,module in enumerate(natural_modules(root)):
            left=8+index*180;draw.text((left,156),module['name'],fill='white')
            for i,cell in enumerate(module['cells']):image.paste(metatile(cell&1023),(left+(i%module['width'])*16,176+(i//module['width'])*16))
    Path(path).parent.mkdir(parents=True,exist_ok=True);image.save(path)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,default=Path('.'))
    p.add_argument('--secondary',default='gTileset_Petalburg');p.add_argument('--output',type=Path);p.add_argument('--manifest',type=Path)
    p.add_argument('--preview',type=Path)
    a=p.parse_args();bank=build_visual_bank(a.root,{'layout_version':'emerald','primary_tileset':'gTileset_General','secondary_tileset':a.secondary})
    if a.output:
        lines=['/* Generated native-preserving biome bank. */','#include "genesis2/visuals.h"'];emit_visual_bank(lines,bank,'sG2VisualBank')
        a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text('\n'.join(lines)+'\n')
    if a.manifest:a.manifest.parent.mkdir(parents=True,exist_ok=True);a.manifest.write_text(json.dumps(bank)+'\n')
    if a.preview:render_preview(bank,a.preview,a.root)
    print(json.dumps({'secondary':a.secondary,'metatiles':bank['metatileCount'],'graphics':bank['tileCount'],
                      'styleMask':bank['styleMask'],'capacity':bank['capacity'],'warnings':bank['warnings']}))
