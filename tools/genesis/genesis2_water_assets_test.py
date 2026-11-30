#!/usr/bin/env python3
"""Provenance, complete coast neighborhoods and capability tests for water art."""
import copy
import json
from pathlib import Path
import shutil
import struct
import tempfile
import unittest

import genesis2_water_assets as water

ROOT = Path(__file__).resolve().parents[2]


class WaterAssetsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.modules = water.all_water_modules(ROOT)
        cls.attrs, cls.metas = water._assets(ROOT)

    def fixture(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        root = Path(directory.name)
        layouts = water._layouts(ROOT)
        needed_layouts = {'LAYOUT_ROUTE104', 'LAYOUT_ROUTE110'}
        needed_layouts.update(p[0] for p in water.COAST_MOTIFS+water.POND_MOTIFS)
        paths = ['data/layouts/layouts.json', 'data/maps/Route104/map.json',
                 'data/maps/Route110/map.json']
        paths += [layouts[name]['blockdata_filepath'] for name in sorted(needed_layouts)]
        paths += ['data/tilesets/primary/general/'+name for name in
                  ['tiles.png', 'metatiles.bin', 'metatile_attributes.bin']+
                  [f'palettes/{i:02}.pal' for i in range(6)]]
        for name in paths:
            path = root/name
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT/name, path)
        return root

    def mutate_cell(self, root, layout_id, x, y, value=0x3001):
        layout = water._layouts(root)[layout_id]
        path = root/layout['blockdata_filepath']
        raw = bytearray(path.read_bytes())
        struct.pack_into('<H', raw, (y*layout['width']+x)*2, value)
        path.write_bytes(raw)

    def test_reproducible_catalog_and_bounded_physical_ids(self):
        self.assertEqual(self.modules, water.all_water_modules(ROOT))
        self.assertEqual(len(self.modules), 9)
        self.assertEqual([m['kind'] for m in self.modules], [5, 5, 4, 4, 4, 3, 3, 3, 3])
        self.assertEqual({(m['width'], m['height']) for m in self.modules if m['kind'] == 4},
                         {(6, 5), (5, 6), (6, 6)})
        for module in self.modules:
            self.assertLessEqual(len(module['cells']), 36)
            self.assertEqual(len(module['cells']), module['width']*module['height'])
            self.assertEqual(module['hash'], water.checksum({k: v for k, v in module.items() if k != 'hash'}))
            self.assertTrue(water.validate_water_module(module, self.attrs, self.metas))
            for cell in module['cells']:
                mid = cell & 1023
                self.assertLess(mid, 512)
                self.assertFalse(cell & 0xC00)
                for reference in self.metas[mid*8:mid*8+8]:
                    self.assertLess(reference & 1023, 512)
                    self.assertLess(reference >> 12, 6)

    def test_puddles_are_exact_route104_walkable_art(self):
        for module, recipe in zip(self.modules[:2], water.PUDDLE_RECIPES):
            name, x, y, width, height, cells, halo = recipe
            self.assertEqual(module['cells'], list(cells))
            self.assertEqual(module['source']['halo_sha256'], halo)
            self.assertFalse(module['source']['requires_surf'])
            self.assertEqual(module['media'], ['land']*(width*height))
            self.assertTrue(any(self.attrs[c & 1023] & 255 == 0x16 for c in cells))
            for cell in cells:
                self.assertEqual(cell >> 12, 3)
                self.assertIn(self.attrs[cell & 1023] & 255, (0, 0x16))

    def test_all_composed_neighborhoods_have_exact_native_sources(self):
        layouts = water._layouts(ROOT)
        for module in self.modules[2:]:
            sources = module['source']['native_2x2_motifs']
            width, height = module['width'], module['height']
            for y in range(height-1):
                for x in range(width-1):
                    cells = tuple(module['cells'][(y+dy)*width+x+dx] for dy in range(2) for dx in range(2))
                    source = sources[','.join(f'{v:04x}' for v in cells)]
                    layout = layouts[source['layout']]
                    raw = water.words((ROOT/layout['blockdata_filepath']).read_bytes())
                    actual = tuple(raw[(source['y']+dy)*layout['width']+source['x']+dx]
                                   for dy in range(2) for dx in range(2))
                    self.assertEqual(cells, actual)

    def test_walk_and_surf_are_distinct_and_water_has_no_trapped_component(self):
        # Independent flood over emitted attributes, rather than trusting the
        # module's media labels or its validator's own connected-component code.
        for module in self.modules:
            width, height = module['width'], module['height']
            cells = module['cells']
            land = {k for k, v in enumerate(cells) if self.attrs[v & 1023] & 255 in (0, 0x16)}
            water_cells = set(range(len(cells)))-land
            for group in (land, water_cells):
                if not group:
                    continue
                queue = [next(iter(group))]
                seen = set(queue)
                for k in queue:
                    x, y = k % width, k // width
                    for xx, yy in ((x-1, y), (x+1, y), (x, y-1), (x, y+1)):
                        j = yy*width+xx
                        if 0 <= xx < width and 0 <= yy < height and j in group and j not in seen:
                            seen.add(j)
                            queue.append(j)
                self.assertEqual(seen, group)
            edge = {k for k in range(len(cells)) if k % width in (0, width-1) or k // width in (0, height-1)}
            if module['kind'] == water.ISLAND:
                self.assertTrue(edge <= water_cells)
                self.assertTrue(land)
            else:
                self.assertTrue(edge <= land)
            if module['kind'] == water.PUDDLE:
                self.assertFalse(water_cells)

    def test_source_events_are_explicitly_excluded(self):
        for module in self.modules:
            self.assertFalse(module['source']['imports_objects'])
            self.assertNotIn('object_events', module)
            self.assertNotIn('warp_events', module)
        for module in self.modules[2:5]:
            excluded = module['source']['excluded_source_events']
            self.assertTrue(any(e.get('trainer_sight_or_berry_tree_id') == 'ITEM_RARE_CANDY' for e in excluded))

    def test_changed_puddle_or_halo_fails_closed(self):
        for x, y in ((18, 5), (17, 4)):
            with self.subTest(x=x, y=y):
                root = self.fixture()
                self.mutate_cell(root, 'LAYOUT_ROUTE104', x, y, 0x300D)
                with self.assertRaises(water.WaterAssetError):
                    water.puddle_modules(root)

    def test_new_event_in_puddle_approach_fails_closed(self):
        root = self.fixture()
        path = root/'data/maps/Route104/map.json'
        data = json.loads(path.read_text())
        data['warp_events'].append(dict(x=17, y=4))
        path.write_text(json.dumps(data))
        with self.assertRaises(water.WaterAssetError):
            water.puddle_modules(root)

    def test_changed_coast_or_pond_native_motif_fails_closed(self):
        for factory, layout, x, y in ((water.island_modules, 'LAYOUT_SLATEPORT_CITY', 1, 19),
                                      (water.pond_modules, 'LAYOUT_PETALBURG_CITY', 19, 2)):
            with self.subTest(factory=factory):
                root = self.fixture()
                self.mutate_cell(root, layout, x, y, 0x300D)
                with self.assertRaises(water.WaterAssetError):
                    factory(root)

    def test_changed_graphics_or_behavior_fails_closed(self):
        for name in ('tiles.png', 'metatile_attributes.bin', 'palettes/00.pal'):
            with self.subTest(name=name):
                root = self.fixture()
                path = root/'data/tilesets/primary/general'/name
                raw = bytearray(path.read_bytes())
                raw[-1] ^= 1
                path.write_bytes(raw)
                with self.assertRaises(water.WaterAssetError):
                    water.all_water_modules(root)

    def test_invalid_collision_elevation_and_perimeter_rejected(self):
        cases = []
        for index, offset, value in ((0, 0, 0x10C8), (0, 0, 0x34C8),
                                      (2, 0, 0x3001), (5, 0, 0x10A1)):
            module = copy.deepcopy(self.modules[index])
            module['cells'][offset] = value
            cases.append(module)
        for module in cases:
            with self.assertRaises(water.WaterAssetError):
                water.validate_water_module(module, self.attrs, self.metas)


if __name__ == '__main__':
    unittest.main()
