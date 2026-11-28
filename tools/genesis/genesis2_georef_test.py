#!/usr/bin/env python3
"""Geographic equations and explicit climate-seam corrections."""
import unittest
from pathlib import Path
from genesis2_georef import (corrected_point, expected_origin, outdoor_maps,
                            seam_corrections, solve_maps,solve_georeference,
                            warp_climate_anchors)

ROOT = Path(__file__).resolve().parents[2]


class GeoreferenceTest(unittest.TestCase):
    def test_native_atlas_keeps_continent_coordinates(self):
        maps = outdoor_maps(ROOT)
        coordinates, conflicts = solve_maps(maps)
        self.assertEqual(len(coordinates),82)
        self.assertGreater(len(set(coordinates.values())),65)
        self.assertEqual({(c['source'],c['target']) for c in conflicts},
                         {('MAP_OLDALE_TOWN','MAP_ROUTE103'),
                          ('MAP_ROUTE103','MAP_OLDALE_TOWN')})
        self.assertEqual({c['delta'] for c in conflicts},{(0,-2),(0,2)})
        for mid,(meta,layout) in maps.items():
            for c in meta.get('connections') or []:
                if c['map'] not in maps or c['direction'] not in ('up','down','left','right','dive','emerge'):
                    continue
                actual = coordinates[c['map']]
                expected = expected_origin(coordinates[mid],layout,maps[c['map']][1],c)
                if actual != expected:
                    self.assertTrue(any(item['source']==mid and item['target']==c['map']
                                        and item['actual']==actual and item['expected']==expected
                                        for item in conflicts))

    def test_actual_conflicting_seam_and_fade(self):
        maps = outdoor_maps(ROOT)
        coordinates, conflicts = solve_maps(maps)
        corrections = seam_corrections(maps,conflicts)
        for x in range(20):
            city = corrected_point('MAP_OLDALE_TOWN',x,0,coordinates,maps,corrections)
            route = corrected_point('MAP_ROUTE103',x,21,coordinates,maps,corrections)
            self.assertEqual(city[0],route[0])
            self.assertEqual(city[1]-route[1],256)
        for mid, y in [('MAP_OLDALE_TOWN',7),('MAP_ROUTE103',14)]:
            point = corrected_point(mid,3,y,coordinates,maps,corrections)
            self.assertEqual(point,((coordinates[mid][0]+3)*256,(coordinates[mid][1]+y)*256))
        # The unaffected end of a partially shared edge also fades out.
        self.assertEqual(corrected_point('MAP_ROUTE103',40,21,coordinates,maps,corrections),
                         ((coordinates['MAP_ROUTE103'][0]+40)*256,
                          (coordinates['MAP_ROUTE103'][1]+21)*256))

    def test_ocean_depth_and_forest_are_in_the_same_region(self):
        maps = outdoor_maps(ROOT)
        coordinates, _ = solve_georeference(ROOT)
        self.assertIn('MAP_ROUTE124',coordinates)
        for mid,(meta,_) in maps.items():
            for c in meta.get('connections') or []:
                if c['direction'] in ('dive','emerge') and c['map'] in coordinates:
                    self.assertEqual(coordinates[mid],coordinates[c['map']])
        woods = coordinates['MAP_PETALBURG_WOODS']
        route = coordinates['MAP_ROUTE104']
        self.assertLess(abs(woods[0]-route[0]),20)
        self.assertLess(abs(woods[1]-route[1]),40)
        anchors = warp_climate_anchors(maps,coordinates,'MAP_PETALBURG_WOODS')
        self.assertEqual(len(anchors),6)
        for a in anchors:
            self.assertEqual(a['target'],'MAP_ROUTE104')
            self.assertLess(abs(woods[0]+a['x']-a['worldX']),3)
            self.assertLess(abs(woods[1]+a['y']-a['worldY']),20)

    def test_script_driven_dive_origins(self):
        coordinates,_ = solve_georeference(ROOT)
        city = coordinates['MAP_SOOTOPOLIS_CITY']
        depth = coordinates['MAP_UNDERWATER_SOOTOPOLIS_CITY']
        self.assertEqual((city[0]+29,city[1]+53),(depth[0]+9,depth[1]+6))
        sea = coordinates['MAP_ROUTE134']
        chamber = coordinates['MAP_UNDERWATER_ROUTE134']
        self.assertEqual((sea[0]+60,sea[1]+31),(chamber[0]+8,chamber[1]+6))

    def test_odd_residual_halves_still_align(self):
        maps = {'A': ({},dict(width=20,height=20)),
                'B': ({},dict(width=20,height=20))}
        coordinates = {'A': (0,0), 'B': (23,0)}
        conflicts = [dict(source='A',target='B',direction='right',offset=0,delta=(-3,0)),
                     dict(source='B',target='A',direction='left',offset=0,delta=(3,0))]
        corrections = seam_corrections(maps,conflicts)
        for y in range(20):
            a = corrected_point('A',19,y,coordinates,maps,corrections)
            b = corrected_point('B',0,y,coordinates,maps,corrections)
            self.assertEqual(b[0]-a[0],256)
            self.assertEqual(a[1],b[1])

    def test_exact_connections_need_no_correction(self):
        maps = {'A': (dict(connections=[dict(map='B',direction='right',offset=3)]),
                      dict(width=20,height=20)),
                'B': (dict(connections=[dict(map='A',direction='left',offset=-3)]),
                      dict(width=30,height=40))}
        coordinates, conflicts = solve_maps(maps)
        self.assertEqual(coordinates['B'],(20,3))
        self.assertFalse(conflicts)
        self.assertFalse(seam_corrections(maps,conflicts))

    def test_nonoverlapping_bad_connection_is_explicit(self):
        maps = {'A': ({},dict(width=20,height=20)),
                'B': ({},dict(width=20,height=20))}
        with self.assertRaises(ValueError):
            seam_corrections(maps,[dict(source='A',target='B',direction='down',offset=22,delta=(0,2))])


if __name__ == '__main__':
    unittest.main()
