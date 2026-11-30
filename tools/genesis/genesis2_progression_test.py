#!/usr/bin/env python3
"""Check physical C worlds against native movement interfaces and story gates."""
import argparse
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

from genesis2_progression import (Capability, State, STAGES, WATER,
    attributes, compare_partitions, component_signatures, interface_cells,
    movement_reachable, native_contracts, object_blockers, ordinary_components,
    parse_world, refine_regions, verify_story, words, pre_surf_reachable, _passable)

ROOT = Path(__file__).resolve().parents[2]


class ProgressionTest(unittest.TestCase):
    def test_walkable_puddles_are_not_surf_water(self):
        attrs = [0]*512
        attrs[0xC8] = 0x16
        attrs[0x170] = 0x15
        values = [0x3001, 0x30C8, 0x1170]
        self.assertEqual(ordinary_components(values, 3, 1, attrs, STAGES[0]), [1, 1, 0])
        self.assertEqual(ordinary_components(values, 3, 1, attrs, STAGES[3]), [1, 1, 1])

    def test_bridge_preserves_incoming_elevation(self):
        attrs = [0]*512
        values = [0x3001, 0xF001, 0x4001]
        seen = movement_reachable(values, 3, 1, attrs, STAGES[0], (0,))
        self.assertEqual(seen, {0, 1})

    def test_signature_expansion_does_not_join_story_sides(self):
        # A blocked native forest cell between two differently gated regions
        # cannot become a generated shortcut just because both use LAND.
        labels = refine_regions([1]*5, [(1, 1), (1, 1), None, (2, 1), (2, 1)], 5, 1)
        self.assertEqual(labels[2], 0)
        self.assertEqual(labels[0], labels[1])
        self.assertEqual(labels[3], labels[4])
        self.assertNotEqual(labels[1], labels[3])

    def test_expansion_respects_immutable_component_outside_envelope(self):
        # A source floor outside the General-only editable envelope still
        # has a real movement contract. Opening a neighbor must not bridge it.
        labels = refine_regions([0, 7, 7, 7], [(2, 1), None, None, (1, 1)], 4, 1)
        self.assertEqual(labels[0], 0)
        self.assertEqual(labels[1], 0)
        self.assertTrue(labels[2])

    def test_interface_rejects_new_connections_and_obstructions(self):
        with self.assertRaises(AssertionError): compare_partitions([1, 2], [1, 1], [0, 1])
        with self.assertRaises(AssertionError): compare_partitions([1, 1], [1, 0], [0, 1])
        compare_partitions([1, 1, 2], [8, 8, 5], [0, 1, 2])

    def test_native_story_anchors_before_and_after_flags(self):
        layouts = {l['id']: l for l in json.loads((ROOT/'data/layouts/layouts.json').read_text())['layouts']}
        checks = 0
        for name in ('PetalburgWoods', 'Route119'):
            meta = json.loads((ROOT/'data/maps'/name/'map.json').read_text())
            layout = layouts[meta['layout']]
            native = words(ROOT/layout['blockdata_filepath'])
            attrs = attributes(ROOT, layout)
            checks += verify_story(name, meta, native, native, layout['width'], layout['height'], attrs)
            signatures = component_signatures(ROOT, name, meta, layout, native)
            self.assertEqual(len(signatures), len(native))
        self.assertGreater(checks, 20)

    def test_world_wire_format_rejects_corruption(self):
        with tempfile.TemporaryDirectory() as td:
            path = Path(td)/'world.bin'
            valid = b'G2PW'+struct.pack('<IIHHHHIHH', 12, 1, 16, 2, 1, 0, 2, 0x3001, 0x30C8)
            path.write_bytes(valid)
            seed, maps = parse_world(path)
            self.assertEqual((seed, maps), (12, {16: [0x3001, 0x30C8]}))
            for corrupt in (valid[:-1], valid+b'\0', b'BAD!'+valid[4:]):
                path.write_bytes(corrupt)
                with self.assertRaises(ValueError): parse_world(path)

    def test_pre_surf_landmark_reach_excludes_late_continent(self):
        reachable = pre_surf_reachable(ROOT)
        for name in ('PetalburgWoods', 'Route104', 'Route110', 'Route111', 'Route112',
                     'Route113', 'Route114', 'Route115', 'Route116', 'Route117', 'JaggedPass'):
            self.assertTrue(reachable.get(name), name)
        self.assertNotIn('Route119', reachable)
        self.assertNotIn('FortreeCity', reachable)
        self.assertNotIn('LilycoveCity', reachable)
        self.assertNotIn('MossdeepCity', reachable)


def physics_key(values, attrs, state, blocked, underwater):
    # Native/biome grass IDs have identical movement. Cache by movement facts,
    # not tile artwork, to avoid proving the same map partition repeatedly.
    blocked = set(blocked)
    return bytes(0 if k in blocked or not _passable(v, attrs, state, underwater, True)
                 else ((v >> 12)+1) | (32 if attrs[v & 1023] & 255 in WATER else 0)
                 for k, v in enumerate(values))


def run_worlds(count, output, seed_start=0):
    output.mkdir(parents=True, exist_ok=True)
    exe = output/'export-world'
    sources = ['src/genesis2/'+name+'.c' for name in ('world', 'topology', 'geography', 'forest', 'climate', 'atlas', 'cache')]
    subprocess.run(['cc', '-O2', '-std=c99', '-Wall', '-Wextra', '-Wconversion', '-Werror', '-Iinclude',
                    *sources, 'tools/genesis/genesis2_progression_export.c', '-o', str(exe)], cwd=ROOT, check=True)
    manifest = json.loads((ROOT/'build/genesis2-assets.json').read_text())['maps']
    layouts = {l['id']: l for l in json.loads((ROOT/'data/layouts/layouts.json').read_text())['layouts']}
    contexts = {}
    for m in manifest:
        meta = json.loads((ROOT/'data/maps'/m['name']/'map.json').read_text())
        attrs = attributes(ROOT, layouts[meta['layout']])
        interface = interface_cells(meta, m['editable'], m['width'], m['height'])
        underwater = meta.get('map_type') == 'MAP_TYPE_UNDERWATER'
        contexts[m['mapId']] = (m, meta, attrs, interface, underwater, {})
    partitions = story_checks = transport_checks = 0
    from genesis2_event_islands import transport_cells
    for seed in range(seed_start, seed_start+count):
        raw = output/'current-world.bin'
        subprocess.run([str(exe), str(seed), str(raw)], cwd=ROOT, check=True)
        actual_seed, grids = parse_world(raw)
        assert seed == actual_seed and len(grids) == len(manifest)
        for mid, generated in grids.items():
            m, meta, attrs, interface, underwater, cache = contexts[mid]
            native, width, height = m['native'], m['width'], m['height']
            assert len(generated) == width*height
            # Story fixtures explicitly follow bridge elevation and flags.
            story_checks += verify_story(m['name'], meta, native, generated, width, height, attrs)
            seen_profiles = set()
            for state in STAGES:
                blocked = object_blockers(meta, width, state)
                nk = physics_key(native, attrs, state, blocked, underwater)
                gk = physics_key(generated, attrs, state, blocked, underwater)
                profile = (nk, gk)
                if profile in seen_profiles:
                    continue
                seen_profiles.add(profile)
                if nk not in cache:
                    cache[nk] = ordinary_components(native, width, height, attrs, state, blocked, underwater)
                if gk not in cache:
                    cache[gk] = ordinary_components(generated, width, height, attrs, state, blocked, underwater)
                try:
                    compare_partitions(cache[nk], cache[gk], interface)
                except AssertionError as error:
                    raise AssertionError(f'seed {seed}, {m["name"]}/{state.name}: {error}') from error
                partitions += 1
            reserved, reasons = transport_cells(ROOT, m['name'], meta, width, height)
            assert not reasons, f'{m["name"]}: stale ship contract {reasons}'
            for k in reserved:
                assert generated[k] == native[k], f'seed {seed}: ship route modified in {m["name"]} at {k%width},{k//width}'
                transport_checks += 1
        if count >= 10 and (seed-seed_start+1) % 10 == 0:
            print(f'Progression {seed-seed_start+1}/{count} worlds', flush=True)
    print(f'PASS progression: {count} real C worlds x {len(manifest)} maps; {partitions} capability/interface '
          f'partitions, {story_checks} reviewed story anchors, {transport_checks} protected ship cells; '
          'native map connections/warps unchanged')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--seeds', type=int, default=0)
    parser.add_argument('--seed-start', type=int, default=0)
    parser.add_argument('--output', type=Path, default=ROOT/'build/genesis2-progression-qa')
    args = parser.parse_args()
    if not 0 <= args.seeds <= 1000:
        parser.error('--seeds must be 0..1000')
    result = unittest.TextTestRunner(verbosity=1).run(unittest.defaultTestLoader.loadTestsFromTestCase(ProgressionTest))
    if not result.wasSuccessful(): raise SystemExit(1)
    if args.seeds: run_worlds(args.seeds, args.output, args.seed_start)


if __name__ == '__main__': main()
