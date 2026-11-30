#!/usr/bin/env python3
import json
from pathlib import Path
import shutil
import tempfile
import unittest
from genesis2_event_islands import (REVIEWS, TRANSPORT_FILES, TRANSPORT_DIMENSIONS,
    event_islands, transport_cells, movement_path, _labels, _transport_trace)

ROOT = Path(__file__).resolve().parents[2]


class EventIslandsTest(unittest.TestCase):
    def layout(self,name):
        meta = json.loads((ROOT/'data/maps'/name/'map.json').read_text())
        layouts = json.loads((ROOT/'data/layouts/layouts.json').read_text())['layouts']
        return meta,next(l for l in layouts if l['id']==meta['layout'])

    def test_reviewed_scenes_include_chained_departures(self):
        points = {'Route104': [(13,51),(12,54),(12,79),(17,53)],
                  'Route101': [(0,15),(6,18),(10,19)],
                  'Route103': [(9,8),(9,9),(9,10)],
                  'PetalburgWoods': [(26,16),(27,24),(26,24)],
                  'Route118': [(54,10),(44,9)],
                  'Route119': [(17,33),(25,30),(27,24)],
                  'Route120': [(12,16),(7,16)],
                  'Route121': [(30,16),(31,15)],
                  'Route128': [(33,13),(33,14),(39,21)]}
        for name in REVIEWS:
            meta,layout = self.layout(name)
            locked,reasons = event_islands(ROOT,name,meta,layout['width'],layout['height'])
            self.assertFalse(reasons,(name,reasons))
            self.assertLess(len(locked),layout['width']*layout['height'])
            for x,y in points[name]:
                self.assertIn(y*layout['width']+x,locked,name)

    def test_boat_corridors_cover_every_crossed_map_and_keep_room(self):
        for name,(w,h) in TRANSPORT_DIMENSIONS.items():
            meta,_ = self.layout(name)
            locked,reasons = transport_cells(ROOT,name,meta,w,h)
            self.assertFalse(reasons,(name,reasons))
            self.assertGreater(len(locked), 30)
            self.assertLess(len(locked), w*h//2)
        for name,point in {'Route104':(12,79),'Route105':(22,61),
                           'Route106':(72,19),'Route107':(20,8),
                           'Route108':(20,8),'Route109':(21,26)}.items():
            meta,layout = self.layout(name);w,h=layout['width'],layout['height']
            cells,reasons = transport_cells(ROOT,name,meta,w,h)
            self.assertFalse(reasons)
            self.assertIn(point[1]*w+point[0],cells,name)

    def test_boat_before_and_after_call_equal_unsplit_journey(self):
        labels = _labels((ROOT/'data/maps/Route104/scripts.inc').read_text())
        before,error = movement_path('Route104_Movement_SailToDewfordBeforeDadCalls',labels)
        self.assertIsNone(error)
        after,error = movement_path('Route104_Movement_SailToDewfordAfterDadCalls',labels)
        self.assertIsNone(error)
        full,error = movement_path('Route104_Movement_SailToDewford',labels)
        self.assertIsNone(error)
        joined=before+[(before[-1][0]+x,before[-1][1]+y) for x,y in after[1:]]
        self.assertEqual(joined,full)

    def test_changed_transport_connection_and_remote_map_fail_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            for source in [*TRANSPORT_FILES,'data/layouts/layouts.json']:
                dest=root/source;dest.parent.mkdir(parents=True,exist_ok=True)
                shutil.copy2(ROOT/source,dest)
            meta,layout=self.layout('Route104')
            path=root/'data/maps/Route105/map.json'
            data=json.loads(path.read_text());data['connections'][1]['offset'] += 1
            path.write_text(json.dumps(data))
            _,reasons=event_islands(root,'Route104',meta,layout['width'],layout['height'])
            self.assertTrue(any('Briney transport review changed' in r for r in reasons))
            shutil.copy2(ROOT/'data/maps/Route105/map.json',path)
            path=root/'data/maps/Route104/scripts.inc'
            path.write_text(path.read_text().replace(
                'Route104_Movement_SailToDewfordAfterDadCalls, MAP_ROUTE104',
                'Route104_Movement_SailToDewfordAfterDadCalls, VAR_0x8000'))
            _,reasons=event_islands(root,'Route104',meta,layout['width'],layout['height'])
            self.assertIn('dynamic or cross-map applymovement',reasons)

    def test_rival_chain_tracks_jump_and_final_position(self):
        labels = _labels((ROOT/'data/maps/Route103/scripts.inc').read_text())
        x,y = 10,3
        visited = {(x,y)}
        for label in ('Route103_Movement_RivalExitFacingNorth1',
                      'Route103_Movement_RivalExitFacingNorth2'):
            path,error = movement_path(label,labels)
            self.assertIsNone(error)
            visited.update((x+dx,y+dy) for dx,dy in path)
            x,y = x+path[-1][0],y+path[-1][1]
        self.assertEqual((x,y),(9,10))
        self.assertTrue({(9,5),(9,6),(9,8),(9,9),(9,10)} <= visited)

    def test_aliases_and_stationary_commands(self):
        labels = _labels('Alias::\nReal:\n face_player\n delay_16\n step_end\n')
        self.assertEqual(movement_path('Alias',labels),([(0,0)],None))

    def _copy_root(self,target,name):
        for path in ('asm/macros/movement.inc','data/scripts/movement.inc',
                     'data/scripts/kecleon.inc',f'data/maps/{name}/scripts.inc',
                     f'data/maps/{name}/map.json'):
            dest = target/path
            dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(ROOT/path,dest)

    def test_changed_review_disables_geometry(self):
        meta,layout = self.layout('Route103')
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp);self._copy_root(root,'Route103')
            path = root/'data/maps/Route103/scripts.inc'
            path.write_text(path.read_text()+'\n@ changed choreography contract\n')
            _,reasons = event_islands(root,'Route103',meta,layout['width'],layout['height'])
            self.assertIn('scripted island review changed for Route103',reasons)

    def test_changed_object_position_disables_geometry(self):
        meta,layout = self.layout('Route103')
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp);self._copy_root(root,'Route103')
            path = root/'data/maps/Route103/map.json'
            changed = json.loads(path.read_text());changed['object_events'][1]['x'] += 1
            path.write_text(json.dumps(changed))
            _,reasons = event_islands(root,'Route103',changed,layout['width'],layout['height'])
            self.assertIn('scripted island review changed for Route103',reasons)

    def test_unknown_movement_and_dynamic_geometry_fail_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp);self._copy_root(root,'Route103')
            dest = root/'data/maps/Synthetic';dest.mkdir()
            (dest/'scripts.inc').write_text('Synthetic::\n'
                ' applymovement 1, MissingMovement\n'
                ' setmetatile VAR_0x8000, 9, 1, FALSE\n'
                ' setobjectxy 1, 0x4, 0x8\n')
            locked,reasons = event_islands(root,'Synthetic',{},20,20)
            self.assertIn('unknown or ambiguous movement MissingMovement',reasons)
            self.assertIn('dynamic setmetatile coordinates',reasons)
            self.assertIn(8*20+4,locked)

    def test_unreviewed_translation_is_not_assumed_safe(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp);self._copy_root(root,'Route103')
            dest = root/'data/maps/Synthetic';dest.mkdir()
            (dest/'scripts.inc').write_text('Synthetic::\n'
                ' applymovement 1, Common_Movement_WalkUp5\n')
            _,reasons = event_islands(root,'Synthetic',{},20,20)
            self.assertIn('scripted displacement requires an island review for Synthetic',reasons)


if __name__ == '__main__':
    unittest.main()
