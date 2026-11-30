#!/usr/bin/env python3
"""Native-data preservation, capacities and drawing-only ID contracts."""
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

import genesis2_visuals as v

ROOT=Path(__file__).resolve().parents[2]


def layout(secondary='Petalburg'):
    return {'layout_version':'emerald','primary_tileset':'gTileset_General',
            'secondary_tileset':'gTileset_'+secondary}


class VisualTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.banks={name:v.build_visual_bank(ROOT,layout(name))
                   for name in ('Petalburg','Rustboro','Mauville','Fortree','Lilycove','Fallarbor')}
        cls.primary=v.tileset_folder(ROOT,'gTileset_General')
        cls.attrs=v.words((cls.primary/'metatile_attributes.bin').read_bytes())

    def test_native_tables_are_exact_prefixes(self):
        for name,bank in self.banks.items():
            secondary=v.tileset_folder(ROOT,'gTileset_'+name)
            for key,filename in (('metatiles','metatiles.bin'),('attributes','metatile_attributes.bin')):
                native=v.words((self.primary/filename).read_bytes())+v.words((secondary/filename).read_bytes())
                self.assertEqual(bank[key][:len(native)],native)

    def test_original_graphics_and_animation_ranges_preserved(self):
        for name,bank in self.banks.items():
            secondary=v.tileset_folder(ROOT,'gTileset_'+name)
            native=[b for tile in v.indexed_png(self.primary/'tiles.png')+v.indexed_png(secondary/'tiles.png') for b in tile]
            self.assertEqual(bank['tiles'][:len(native)],native)
            self.assertEqual(len(bank['tiles']),32768)
            self.assertEqual(set(bank['tiles'][bank['tileCount']*32:])-{0},set())
            texture=bank['provenance']['tundraTexture']
            appended=set(texture.get('graphics',[]))
            if appended:
                self.assertIn('gTileset_'+name,v.ICE_GRAPHICS_SECONDARIES)
                self.assertEqual(appended,set(range(len(native)//32,len(native)//32+4)))
                # All allowed secondary callbacks are NULL; General writes <512.
                self.assertGreaterEqual(min(appended),512)
            for mid in range(bank['original']['metatileCount'],bank['metatileCount']):
                refs=bank['metatiles'][mid*8:mid*8+8]
                if name=='Fortree' and mid in bank['longGrassRoots']:
                    original=bank['metatiles'][0x208*8:0x208*8+8]
                    self.assertEqual([v&0xFFF for v in refs],[v&0xFFF for v in original])
                    self.assertEqual(bank['attributes'][mid],bank['attributes'][0x208])
                else:
                    for ref in refs:self.assertTrue((ref&1023)<512 or (ref&1023) in appended)

    def test_only_unused_map_palettes_are_modified(self):
        for bank in self.banks.values():
            used={x>>12 for x in bank['metatiles'][:bank['original']['metatileCount']*8]}
            for pal in range(16):
                start=pal*16
                if bank['paletteMask']&(1<<pal):
                    self.assertTrue(6<=pal<13)
                    self.assertNotIn(pal,used)
                else:
                    self.assertEqual(bank['palettes'][start:start+16],bank['original']['paletteWords'][start:start+16])

    def test_appearance_capacity_and_virtual_mauville(self):
        for bank in self.banks.values():
            self.assertEqual(len(bank['metatiles']),2048*8)
            self.assertEqual(len(bank['attributes']),2048)
            self.assertLessEqual(bank['metatileCount'],2048)
            self.assertEqual(len(bank['remap']),7*512)
            self.assertEqual(len(bank['transitions']),7*7*16)
            self.assertTrue(all(0<=m<bank['metatileCount'] for m in bank['remap']+bank['transitions']))
        mauville=self.banks['Mauville']
        self.assertEqual(mauville['paletteMask'],1<<12)
        self.assertTrue(mauville['styleMask']&(1<<v.TUNDRA))
        self.assertGreaterEqual(mauville['styles'][v.TUNDRA]['tree'][0],1024)
        self.assertTrue(mauville['virtual']['appearanceOnly'])

    def test_styles_and_remap_preserve_behavior(self):
        for bank in self.banks.values():
            for biome in range(7):
                row=bank['remap'][biome*512:(biome+1)*512]
                for original,alias in enumerate(row):
                    self.assertEqual(bank['attributes'][alias],self.attrs[original])
                self.assertEqual(row[1],bank['styles'][biome]['floor'])
                self.assertEqual(row[0xD],bank['styles'][biome]['tall'])
                for original,alias in zip(v.TREE_IDS,bank['styles'][biome]['tree']):
                    self.assertEqual(row[original],alias)

    def test_native_semantic_whitelist_excludes_doors_and_hm(self):
        self.assertEqual(v.classify_general(0x35D6,self.attrs),'tree')
        self.assertEqual(v.classify_general(0x3025,self.attrs),'tree')
        self.assertEqual(v.classify_general(0x31D8,self.attrs),'ground')
        self.assertEqual(v.classify_general(0x10C4,self.attrs),'water_decoration')
        for mid in (0x1DB,0x26,0x27,0x36,0x37,0x200,0x3FF):
            self.assertIsNone(v.classify_general(mid,self.attrs))
        attrs=list(self.attrs);attrs[1]=0x69
        self.assertIsNone(v.classify_general(1,attrs))

    def test_complete_modules_use_only_physical_native_ids(self):
        baseline=v.natural_modules(ROOT)
        for biome in range(7):
            self.assertEqual(v.natural_modules(ROOT,self.banks['Mauville'],biome),baseline)
        for module in baseline:
            w,h=module['width'],module['height'];cells=module['cells']
            self.assertEqual(len(cells),w*h)
            self.assertLessEqual(len(cells),36)
            for i,cell in enumerate(cells):
                mid=cell&1023;behavior=self.attrs[mid]&255
                self.assertLess(mid,512)
                self.assertEqual(cell&0xC00,0)
                self.assertIn(behavior,(0,0x10,0x15))
                self.assertEqual(cell>>12,3 if behavior==0 else 1)
                if i//w in (0,h-1) or i%w in (0,w-1):
                    self.assertEqual(behavior,0 if module['kind']==3 else 0x15)
            self.assertEqual(module['hash'],v.crc({k:x for k,x in module.items() if k!='hash'}))

    def test_changed_island_source_is_rejected(self):
        layouts=json.loads((ROOT/'data/layouts/layouts.json').read_text())['layouts']
        source=next(x for x in layouts if x['id']=='LAYOUT_ROUTE110')
        with tempfile.TemporaryDirectory() as td:
            dest=Path(td)
            for path in ('data/layouts/layouts.json',source['blockdata_filepath']):
                (dest/path).parent.mkdir(parents=True,exist_ok=True)
                shutil.copyfile(ROOT/path,dest/path)
            data=bytearray((dest/source['blockdata_filepath']).read_bytes())
            data[(45*source['width']+24)*2]^=1
            (dest/source['blockdata_filepath']).write_bytes(data)
            with self.assertRaisesRegex(v.VisualError,'native island changed'):
                v.natural_modules(dest)

    def test_reproducibility_and_source_provenance(self):
        bank=self.banks['Petalburg']
        for name,expected in self.banks.items():
            self.assertEqual(expected,v.build_visual_bank(ROOT,layout(name)))
        self.assertEqual(bank['hash'],v.crc({k:x for k,x in bank.items() if k!='hash'}))
        sources=bank['provenance']['sourceSha256']
        self.assertEqual(len(sources),41)
        self.assertIn('data/tilesets/secondary/seafoam_islands_frlg/tiles.png',sources)
        self.assertTrue(all(len(s)==64 for s in sources.values()))
        self.assertIn('data/tilesets/primary/general/palettes/02.pal',sources)

    def test_invalid_assets_and_layouts_are_rejected(self):
        with self.assertRaises(v.VisualError):v.build_visual_bank(ROOT,dict(layout(),layout_version='firered'))
        with self.assertRaises(v.VisualError):v.build_visual_bank(ROOT,layout(),[7])
        with self.assertRaises(v.VisualError):v.tileset_folder(ROOT,'../general')
        with tempfile.TemporaryDirectory() as td:
            corrupt=Path(td)/'bad.png';data=bytearray((self.primary/'tiles.png').read_bytes());data[30]^=1;corrupt.write_bytes(data)
            with self.assertRaises(v.VisualError):v.indexed_png(corrupt)
            corrupt.write_bytes(data[:12])
            with self.assertRaises(v.VisualError):v.indexed_png(corrupt)

    def test_explicit_palette_shortage_has_native_fallback(self):
        self.assertEqual(self.banks['Petalburg']['styleMask'],127)
        bank=self.banks['Mauville']
        self.assertFalse(bank['styleMask']&(1<<v.ASHLAND))
        self.assertEqual(bank['styles'][v.ASHLAND]['floor'],1)
        self.assertTrue(any('ashland' in w.get('biomes',[]) for w in bank['warnings']))
        self.assertEqual(bank['styles'][v.DESERT]['floor'],0x121)

    def test_icefall_floor_reuses_native_pixels_in_private_slots(self):
        bank=self.banks['Petalburg'];source,tiles,pal=v.ice_floor_source(ROOT)
        refs=bank['metatiles'][bank['styles'][v.TUNDRA]['floor']*8:][:4]
        self.assertEqual(len(set(r&1023 for r in refs)),4)
        for ref,tile in zip(refs,tiles):
            start=(ref&1023)*32
            self.assertEqual(bank['tiles'][start:start+32],tile)
            self.assertEqual(bank['palettes'][(ref>>12)*16+12:(ref>>12)*16+16],pal[1:5])
        animations=(ROOT/'src/tileset_anims.c').read_text()
        for symbol in v.ICE_GRAPHICS_SECONDARIES:
            name=symbol.removeprefix('gTileset_')
            callback=animations.split('void InitTilesetAnim_'+name+'(void)',1)[1].split('}',1)[0]
            self.assertIn('sSecondaryTilesetAnimCallback = NULL;',callback)
        for name in ('Mauville','Rustboro'):
            fallback=self.banks[name]
            self.assertFalse(fallback['provenance']['tundraTexture']['used'])
            floor=fallback['styles'][v.TUNDRA]['floor']
            self.assertTrue(all((r&1023)<512 for r in fallback['metatiles'][floor*8:floor*8+8]))

    def test_complete_frost_canopies_and_natural_edge_layers(self):
        bank=self.banks['Petalburg'];row=bank['remap'][v.TUNDRA*512:(v.TUNDRA+1)*512]
        floor=bank['styles'][v.TUNDRA]['floor'];palette=bank['metatiles'][floor*8]>>12
        native=v.words((self.primary/'metatiles.bin').read_bytes())
        for mid in (0xE,0xF,0x16,0x17,0x1D6,0x1D7,0x1E6,0x1E7,2,0x6E,0x70,0xB0,0x85,0xD6,0x121,0x178):
            self.assertNotEqual(row[mid],mid)
            refs=bank['metatiles'][row[mid]*8:row[mid]*8+8]
            for old,new in zip(native[mid*8:mid*8+8],refs):
                self.assertEqual(old&0xFFF,new&0xFFF)
                self.assertEqual(new>>12,palette if old>>12 in (2,3,5) else old>>12)
        colors=bank['palettes'][palette*16:(palette+1)*16]
        # Canopy retains strong ordered contrast; its shades differ from floor.
        light=[sum((c&31,(c>>5)&31,(c>>10)&31)) for c in colors[1:5]]
        self.assertEqual(light,sorted(light,reverse=True))
        self.assertGreater(light[0]-light[-1],30)
        self.assertNotEqual(colors[1:5],colors[12:16])

    def test_buildings_events_and_hm_are_never_recolored(self):
        for bank in self.banks.values():
            for biome in range(7):
                row=bank['remap'][biome*512:(biome+1)*512]
                for mid in [mid for mid in range(512) if v.classify_general(mid,self.attrs) is None]:
                    self.assertIsNone(v.classify_general(mid,self.attrs))
                    self.assertEqual(row[mid],mid)

    def test_emitted_bank_compiles_c99(self):
        compiler=shutil.which('cc')
        if compiler is None:self.skipTest('no host C compiler')
        lines=['#include "genesis2/visuals.h"']
        self.assertEqual(v.emit_visual_bank(lines,self.banks['Mauville'],'sBank'),'sBank')
        lines.append('int main(void) { return sBank.metatileCount <= G2_VISUAL_METATILE_CAPACITY && sBank.remap[0] == 0 && sizeof(sBankTiles) == 32768 ? 0 : 1; }')
        with tempfile.TemporaryDirectory() as td:
            source=Path(td)/'bank.c';binary=Path(td)/'bank';source.write_text('\n'.join(lines))
            subprocess.run([compiler,'-std=c99','-pedantic','-Wall','-Wextra','-Werror','-I',str(ROOT/'include'),str(source),'-o',str(binary)],check=True,capture_output=True)
            subprocess.run([str(binary)],check=True,capture_output=True)


if __name__=='__main__':unittest.main()
