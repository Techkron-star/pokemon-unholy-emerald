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
                   for name in ('Petalburg','Rustboro','Mauville')}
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
            self.assertEqual(set(bank['tiles'][len(native):])-{0},set())
            # No new graphic slots can overlap native animation write ranges.
            for ref in bank['metatiles'][bank['original']['metatileCount']*8:bank['metatileCount']*8]:
                self.assertLess(ref&1023,512)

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
        self.assertEqual(bank,v.build_visual_bank(ROOT,layout()))
        self.assertEqual(bank['hash'],v.crc({k:x for k,x in bank.items() if k!='hash'}))
        sources=bank['provenance']['sourceSha256']
        self.assertEqual(len(sources),38)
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
