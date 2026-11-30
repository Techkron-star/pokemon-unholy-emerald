#!/usr/bin/env python3
"""Native provenance, local forest units and C/Python silhouette parity."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import random
import struct
import subprocess
import tempfile
import unittest

from genesis2_forest_regions import (BIG_TOP_LEFT, BIG_TOP_RIGHT,
                                     BIG_BOTTOM_LEFT, BIG_BOTTOM_RIGHT,
                                     SMALL_BODY, forest_regions, forest_visual_id)

ROOT = Path(__file__).resolve().parents[2]


def native_map(name):
    meta = json.loads((ROOT/'data/maps'/name/'map.json').read_text())
    layouts = json.loads((ROOT/'data/layouts/layouts.json').read_text())['layouts']
    layout = next(l for l in layouts if l['id'] == meta['layout'])
    raw = (ROOT/layout['blockdata_filepath']).read_bytes()
    words = list(struct.unpack('<'+'H'*(len(raw)//2), raw))
    return layout['width'], layout['height'], words


class ForestRegionsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.directory = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.directory.cleanup)
        library = Path(cls.directory.name)/'forest.so'
        subprocess.run(['cc', '-O2', '-std=c99', '-Wall', '-Wextra', '-Wconversion',
                        '-Werror', '-shared', '-fPIC', '-I'+str(ROOT/'include'),
                        str(ROOT/'src/genesis2/forest.c'), '-o', str(library)], check=True)
        cls.library = ctypes.CDLL(str(library))
        cls.caps = cls.library.G2_ForestVisualId
        cls.caps.argtypes = [ctypes.POINTER(ctypes.c_uint8), ctypes.POINTER(ctypes.c_uint16),
                            ctypes.POINTER(ctypes.c_uint16), ctypes.c_uint16, ctypes.c_uint16,
                            ctypes.c_uint32, ctypes.c_uint16]
        cls.caps.restype = ctypes.c_uint16

    def test_big_bodies_stop_at_each_two_row_unit(self):
        cells = [0x31CE,0x31CF,0x35D6,0x35D7,0x35DE,0x35DF,
                 0x35D6,0x35D7,0x35E6,0x35E7]
        result = forest_regions(cells, 2, 5)
        self.assertEqual(result.footprints, [set(range(6)), set(range(6,10))])
        self.assertFalse(result.unknown)
        self.assertFalse(result.reserved)

    def test_small_bodies_keep_only_their_own_passable_crown(self):
        result = forest_regions([0x300E,0x04C6,0x04C7,0x0417], 1, 4)
        self.assertEqual(result.footprints, [{0,1},{2},{3}])
        self.assertEqual(result.parts[1:], [SMALL_BODY]*3)

    def test_unknown_fringe_reserves_one_dependency_unit_not_a_whole_strip(self):
        words = [0x31CE,0x31CF,0x3001,0x3001,
                 0x35D6,0x35D7,0x05F2,0x3001,
                 0x35DE,0x35DF,0x3001,0x3001,
                 0x35D6,0x35D7,0x3001,0x3001,
                 0x35E6,0x35E7,0x3001,0x3001]
        result = forest_regions(words, 4, 5)
        self.assertIn(6, result.unknown)
        self.assertTrue(result.footprints[0] <= result.reserved)
        self.assertFalse(result.footprints[1] & result.reserved)

    def test_native_cap_tables_are_exact_overlay_dependencies(self):
        primary = ROOT/'data/tilesets/primary/general'
        raw = (primary/'metatiles.bin').read_bytes()
        self.assertEqual(hashlib.sha256(raw).hexdigest(),
                         '17974b0ba1bb9d105d5ba255c69a3b80d8484a26ea0b8ff22c6c6567c6c22910')
        words = struct.unpack('<'+'H'*(len(raw)//2),raw)
        meta = lambda mid:words[mid*8:mid*8+8]
        for middle,bottom,crown in ((0x1DC,0x1E4,0x1CE),(0x1DD,0x1E5,0x1CF),
                                    (0x1DE,0x1E6,0x1CE),(0x1DF,0x1E7,0x1CF)):
            self.assertEqual(meta(middle)[:4],meta(bottom)[:4])
            self.assertEqual(meta(middle)[4:],meta(crown)[4:])
            self.assertEqual(meta(bottom)[4:],(0,0,0,0))
        self.assertEqual(meta(0x16),meta(0x17))
        self.assertEqual(meta(0xE),meta(0xF))
        self.assertEqual(meta(0xC6),meta(0xC7))

    def test_real_native_maps_and_random_complete_removals_match_c(self):
        for name in ('PetalburgWoods','Route119','Route101','Route102','Route117'):
            width,height,words = native_map(name)
            info = forest_regions(words,width,height)
            parts = (ctypes.c_uint8*len(words))(*info.parts)
            native = (ctypes.c_uint16*len(words))(*words)
            eligible = [g for g in info.footprints if not g & info.reserved]
            rng = random.Random(72613)
            for iteration in range(10):
                tiles = list(words)
                if iteration:
                    for group in eligible:
                        if rng.randrange(2):
                            for k in group:
                                tiles[k] = 0x3001
                current = (ctypes.c_uint16*len(words))(*tiles)
                for k in range(len(words)):
                    got = self.caps(parts,native,current,width,height,k,tiles[k]&1023)
                    expected = forest_visual_id(info.parts,words,tiles,width,height,k)
                    self.assertEqual(got,expected,(name,iteration,k))
                    if not iteration:
                        self.assertEqual(got,words[k]&1023)
                    if not tiles[k]&0xC00 and got != tiles[k]&1023 and got in (0x1CE,0x1CF,0xE):
                        self.assertTrue(k+width<len(words) and tiles[k+width]&0xC00)
                self.assertEqual(list(current),tiles)
                self.assertEqual(list(native),words)

    def test_strict_sanitized_caps_harness(self):
        binary = Path(self.directory.name)/'forest-caps-test'
        subprocess.run(['cc','-O2','-std=c99','-Wall','-Wextra','-Wconversion','-Werror',
                        '-g','-fno-omit-frame-pointer','-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all','-no-pie','-I'+str(ROOT/'include'),
                        str(ROOT/'src/genesis2/forest.c'),
                        str(ROOT/'tools/genesis/genesis2_forest_regions_test.c'),
                        '-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True,
                       env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})


    def test_long_grass_and_secondary_roots_are_local_passable_units(self):
        values=[0x3015]*9+[0x3208]*3
        info=forest_regions(values,3,4,long_grass=True)
        self.assertEqual(len(info.footprints),9)
        self.assertFalse(info.unknown)
        self.assertEqual(info.footprints[-3:],[{6,9},{7,10},{8,11}])
        self.assertFalse(any(forest_regions(values,3,4).parts))
        parts=(ctypes.c_uint8*12)(*info.parts)
        native=(ctypes.c_uint16*12)(*values)
        for mask in range(512):
            tiles=list(values)
            for i,unit in enumerate(info.footprints):
                if mask&(1<<i):
                    for k in unit:tiles[k]=0x3001
            current=(ctypes.c_uint16*12)(*tiles)
            for k,value in enumerate(tiles):
                actual=self.caps(parts,native,current,3,4,k,value&1023)
                expected=forest_visual_id(info.parts,values,tiles,3,4,k)
                self.assertEqual(actual,expected,(mask,k))
                if actual==0x208 and value&1023!=0x208:
                    self.assertGreaterEqual(k,3)
                    self.assertEqual(tiles[k-3],0x3015)
                self.assertFalse(value&0xC00)
            self.assertEqual(list(current),tiles)


if __name__ == '__main__':
    unittest.main()
