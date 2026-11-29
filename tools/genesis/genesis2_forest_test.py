#!/usr/bin/env python3
"""Regression fixtures for native canopies crossing editable boundaries."""
import json
from pathlib import Path
import unittest

from genesis_bake import load_words
from genesis2_geography import LAND, extract_envelope, forest_footprints

ROOT = Path(__file__).resolve().parents[2]


class ForestTest(unittest.TestCase):
    def test_mixed_halves_include_the_passable_crown(self):
        # Actual Route101 combination: continuation left, outer right.
        cells = [0x31C6, 0x31C7, 0x05D4, 0x05D7, 0x05E4, 0x05E7]
        self.assertEqual(forest_footprints(cells, 2, 3), [set(range(6))])

    def test_adjacent_trees_do_not_freeze_the_whole_forest(self):
        cells = [0x31CE, 0x31CF, 0x31CE, 0x31CF,
                 0x35D6, 0x35D7, 0x35D6, 0x35D7,
                 0x35E6, 0x35E7, 0x35E6, 0x35E7]
        groups = forest_footprints(cells, 4, 3)
        self.assertEqual({frozenset(g) for g in groups},
                         {frozenset((0, 1, 4, 5, 8, 9)),
                          frozenset((2, 3, 6, 7, 10, 11))})

    def test_route101_seed12_native_seams_are_protected_together(self):
        meta = json.loads((ROOT/'data/maps/Route101/map.json').read_text())
        layouts = json.loads((ROOT/'data/layouts/layouts.json').read_text())['layouts']
        layout = next(l for l in layouts if l['id'] == meta['layout'])
        words = load_words(ROOT/layout['blockdata_filepath'])
        envelope = extract_envelope(ROOT, 'Route101', meta, layout, words)
        w, h = layout['width'], layout['height']
        def editable(k):
            return bool(envelope['editable'][k//8] & (1 << (k%8)))
        for y in (6, 7, 8):
            self.assertFalse(editable(y*w+13))
            self.assertFalse(editable(y*w+14))
        for x in (14, 15, 16, 17):
            self.assertFalse(editable(15*w+x))
        for group in forest_footprints(words, w, h):
            self.assertLessEqual(len({editable(k) for k in group}), 1)
        # Still a procedural route, with several independent native trees.
        self.assertGreater(sum(editable(k) for k in range(w*h)), 50)
        self.assertGreater(len(forest_footprints(words, w, h)), 10)

    def test_route117_small_crowns_keep_their_movement_interface(self):
        meta = json.loads((ROOT/'data/maps/Route117/map.json').read_text())
        layouts = json.loads((ROOT/'data/layouts/layouts.json').read_text())['layouts']
        layout = next(l for l in layouts if l['id'] == meta['layout'])
        words = load_words(ROOT/layout['blockdata_filepath'])
        envelope = extract_envelope(ROOT, 'Route117', meta, layout, words)
        for x in (55, 56, 57):
            k = 13*layout['width']+x
            self.assertEqual(words[k], 0x300F)
            self.assertFalse(envelope['editable'][k//8] & (1 << (k%8)))
            self.assertEqual(envelope['media'][k], LAND)


if __name__ == '__main__':
    unittest.main()
