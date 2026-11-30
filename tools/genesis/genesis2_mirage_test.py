#!/usr/bin/env python3
"""Verify Mirage event capsule geometry and execute the production warp policy."""
import collections
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[2]

class MirageTest(unittest.TestCase):
    def test_native_facade_and_scene_coordinates(self):
        native=struct.unpack('<5600H',(ROOT/'data/layouts/Route111/map.bin').read_bytes())
        capsule=struct.unpack('<3200H',(ROOT/'data/layouts/GenesisMirageApproach/map.bin').read_bytes())
        for y in range(53,59):
            for x in range(18,21):self.assertEqual(capsule[y*40+x],native[y*40+x])
        meta=json.loads((ROOT/'data/maps/GenesisMirageApproach/map.json').read_text())
        actor=meta['object_events'][0]
        self.assertEqual((actor['x'],actor['y']),(19,53))
        self.assertEqual(actor['flag'],'FLAG_HIDE_ROUTE_111_PLAYER_DESCENT')
        self.assertEqual(meta['map_type'],'MAP_TYPE_UNDERGROUND')
        self.assertEqual(meta['warp_events'][0]['dest_map'],'MAP_MIRAGE_TOWER_1F')
        self.assertEqual(meta['warp_events'][1]['dest_map'],'MAP_ROUTE111')

    def test_both_layouts_allow_landing_to_exit(self):
        for name in ('GenesisMirageApproach','GenesisMirageApproachNoTower'):
            with self.subTest(layout=name):
                cells=struct.unpack('<3200H',(ROOT/'data/layouts'/name/'map.bin').read_bytes())
                start=60*40+19;seen={start};queue=collections.deque([start])
                while queue:
                    k=queue.popleft();x,y=k%40,k//40
                    for xx,yy in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                        j=yy*40+xx
                        if 0<=xx<40 and 0<=yy<80 and j not in seen and not cells[j]&0xC00:
                            seen.add(j);queue.append(j)
                self.assertIn(64*40+11,seen)
                self.assertIn(65*40+11,seen)  # South approach to native cave door.
                self.assertIn(59*40+19,seen)
                if name=='GenesisMirageApproach':self.assertIn(58*40+19,seen)
                self.assertTrue(all(cells[k]&0xC00 for k in range(40)))
                self.assertTrue(all(cells[79*40+k]&0xC00 for k in range(40)))

    def test_gate_scene_and_fossils_are_retained(self):
        script=(ROOT/'data/maps/GenesisMirageApproach/scripts.inc').read_text()
        self.assertIn('checkitem ITEM_GO_GOGGLES',script)
        self.assertIn('special StartMirageTowerDisintegration',script)
        self.assertIn('clearflag FLAG_HIDE_DESERT_UNDERPASS_FOSSIL',script)
        self.assertIn('goto_if_set FLAG_CHOSE_CLAW_FOSSIL',script)
        self.assertIn('setvar VAR_MIRAGE_TOWER_STATE, 2',script)
        self.assertIn('LOCALID_GENESIS_MIRAGE_PLAYER_FALLING',script)
        # Interior fossil rewards, cracked-floor/Mach Bike puzzle and collapse
        # scripts remain authored. The warp hook changes their destination.
        fourth=(ROOT/'data/maps/MirageTower_4F/scripts.inc').read_text()
        self.assertIn('giveitem ITEM_ROOT_FOSSIL',fourth)
        self.assertIn('giveitem ITEM_CLAW_FOSSIL',fourth)
        self.assertIn('warp MAP_ROUTE111, 19, 59',fourth)

    def test_production_warp_policy(self):
        with tempfile.TemporaryDirectory() as td:
            binary=Path(td)/'policy'
            subprocess.run(['cc','-std=c99','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
                '-fno-omit-frame-pointer','-no-pie','-Iinclude','src/genesis2/mirage_policy.c',
                'tools/genesis/genesis2_mirage_policy_test.c','-o',str(binary)],cwd=ROOT,check=True)
            import os
            subprocess.run([str(binary)],cwd=ROOT,check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})

if __name__=='__main__':unittest.main()
