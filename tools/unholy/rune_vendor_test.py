#!/usr/bin/env python3
"""Check the native tower's access with the new stationary rune seller."""
from collections import deque
import json
from pathlib import Path
import struct
import unittest

ROOT = Path(__file__).resolve().parents[2]


class RuneVendorMapTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.meta = json.loads((ROOT/'data/maps/MtPyre_1F/map.json').read_text())
        cls.layout = next(l for l in json.loads((ROOT/'data/layouts/layouts.json').read_text())['layouts']
                          if l['id'] == cls.meta['layout'])
        raw = (ROOT/cls.layout['blockdata_filepath']).read_bytes()
        cls.cells = struct.unpack('<'+'H'*(len(raw)//2), raw)
        cls.w, cls.h = cls.layout['width'], cls.layout['height']

    def flood(self, start, blocked):
        queue, seen = deque([start]), {start}
        while queue:
            x, y = queue.popleft()
            for x2, y2 in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                p = x2, y2
                if (0 <= x2 < self.w and 0 <= y2 < self.h and p not in blocked
                        and not self.cells[y2*self.w+x2]&0xC00 and p not in seen):
                    seen.add(p)
                    queue.append(p)
        return seen

    def test_vendor_has_native_sprite_and_does_not_reuse_story_npc(self):
        objects = self.meta['object_events']
        self.assertEqual([o['script'] for o in objects[:3]], [
            'MtPyre_1F_EventScript_CleanseTagWoman', 'MtPyre_1F_EventScript_PokefanF',
            'MtPyre_1F_EventScript_Man'])
        vendor, = [o for o in objects if o['script'] == 'MtPyre_1F_EventScript_RuneMedium']
        self.assertEqual(vendor['graphics_id'], 'OBJ_EVENT_GFX_HEX_MANIAC')
        self.assertEqual(vendor['movement_type'], 'MOVEMENT_TYPE_FACE_DOWN')
        self.assertEqual((vendor['movement_range_x'],vendor['movement_range_y']), (0,0))
        self.assertEqual(vendor['flag'], '0')
        self.assertEqual(len({(o['x'],o['y']) for o in objects}), len(objects))
        self.assertNotIn((vendor['x'],vendor['y']),
                         {(e['x'],e['y']) for e in self.meta['warp_events']})

    def test_every_native_entrance_keeps_its_access(self):
        objects = self.meta['object_events']
        old = {(o['x'],o['y']) for o in objects if o['script'] != 'MtPyre_1F_EventScript_RuneMedium'}
        blocked = {(o['x'],o['y']) for o in objects}
        vendor, = blocked-old
        anchors = {(e['x'],e['y']) for e in self.meta['warp_events']}
        self.assertEqual(len(anchors), 6)
        for start in anchors:
            before = self.flood(start,old)
            after = self.flood(start,blocked)
            self.assertEqual(before-{vendor},after)
        reachable = self.flood((17,18),blocked)
        x,y=vendor
        self.assertTrue(reachable & {(x-1,y),(x+1,y),(x,y-1),(x,y+1)})


if __name__ == '__main__':
    unittest.main()
