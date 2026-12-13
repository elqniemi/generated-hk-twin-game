"""Offline geometry, access, merge and snapshot checks. Run at repository root."""
import argparse
from collections import Counter, defaultdict
from contextlib import chdir, redirect_stdout
import hashlib
import io
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from zipfile import ZipFile
import zlib

import numpy as np
import shapely as sh

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from inspect_tile import decode
from interiors import BUILDING, HALL, LEVEL, LIFT, OPENING, ROOM, TENANT
from venue_import import (Floor, Source, attach, cache_floor, compile_venue_floor, connect_cores,
                          hall_rings, import_venues, read_cache, save_cache, stable_id)
from venue_import_imdf import Deck, classify, extract, floor_numbers, generic, kind, label, project


def source():
    return Source('Arcade', 'shoppingcenter', Counter())


def deck(number=0):
    return Deck(number, 'G/F', sh.box(0, 0, 30, 20))


class Venues(unittest.TestCase):
    def test_floor_numbers(self):
        def numbers(rows):
            features = [{'id': i, 'properties': {'ordinal': n, 'short_name': {'en': code}}}
                        for i, (n, code) in enumerate(rows)]
            lookup = floor_numbers(list(reversed(features)))
            return [lookup[i] for i in range(len(rows))]
        self.assertEqual(numbers([(-2, 'B2'), (-1, 'B1'), (0, 'LG/F'), (1, 'G'), (2, 'L1')]),
                         [-3, -2, -1, 0, 1])
        self.assertEqual(numbers([(0, 'G/F'), (5, 'UG/F'), (10, '1/F'), (10, '1/F'), (11, '2/F')]),
                         [0, 1, 2, 2, 3])
        self.assertEqual(numbers([(0, '1/F'), (1, '2/F'), (2, '3/F')]), [0, 1, 2])
        self.assertEqual(numbers([(0, 'B2'), (1, 'B1'), (2, '1/F'), (3, '2/F')]), [-2, -1, 0, 1])
        self.assertEqual(numbers([(0, 'G/F '), (1, '1/F'), (2, '2/F'), (3, '3/F'), (4, '5/F')]),
                         [0, 1, 2, 3, 5])

    def test_wings_with_independent_ordinals(self):
        def level(key, n, title, height):
            return dict(id=key, properties=dict(ordinal=n, short_name={'en': title}),
                        geometry=dict(coordinates=[[[114, 22, height]]]))
        features = [level('ground', 0, 'G/F', 11), level('mezz', 1, 'M/F', 13.7),
                    level('east', 1, '1/F', 16.3), level('west', 2, '1F', 16.3),
                    level('top', 2, '2/F', 20.3)]
        self.assertEqual(floor_numbers(features), dict(ground=0, mezz=1, east=2, west=2, top=3))
        split = [level('lower', 0, 'G/F', 6.7), level('upper', 1, 'G', 9.7),
                 level('deck', 2, '1/F', 13.7)]
        self.assertEqual(floor_numbers(split), dict(lower=0, upper=0, deck=1))
        self.assertEqual(floor_numbers([level('a', 0, 'L1/F', 3), level('b', 1, 'L2/F', 8)]),
                         dict(a=0, b=1))
        # A tower starting L1 from its own podium well above the other.
        towers = [level('ground', 0, 'G/F', 4), level('a', 1, 'L1', 9),
                  level('b', 2, 'L2', 13), level('c', 3, 'L3', 17),
                  level('d', 4, 'L4', 21), level('upper', 7, 'L1', 21.3)]
        self.assertEqual(floor_numbers(towers), dict(ground=0, a=1, b=2, c=3, d=4, upper=4))

    def test_access_and_names(self):
        shop = {'category': 'room', 'name': {'en': 'Shop', 'zh': '商店'}}
        occupant = {'category': 'shopping', 'name': {'en': 'Central Bakery', 'zh': '中環餅家'}}
        self.assertEqual(classify(shop, [occupant]), ('room', 8, '中環餅家|Central Bakery'))
        self.assertEqual(label({'zh': '/', 'en': 'Tea | Bakery'}), 'Tea Bakery')
        for restriction in ('restricted', 'employeesonly', 'private'):
            self.assertIsNone(classify(dict(shop, restriction=restriction), [occupant]))
        for cat in ('nonpublic', 'storage', 'kitchen', 'opentobelow'):
            self.assertIsNone(classify(dict(shop, category=cat), [occupant]))
        for title in ('Domestic Room', 'Management Office', 'FLAT', "Fireman's Lift", 'Private Shop'):
            self.assertIsNone(classify(dict(shop, name={'en': title}), [occupant]))
        self.assertIsNone(classify(dict(shop, name={'en': 'Smoke Lobby'}), []))
        self.assertTrue(generic('商店|SHOP A 110'))
        self.assertTrue(generic("商店|SHOP 'C2'"))
        for ref in ('RETAIL G15b (ZONE 5)', 'F&B 209', 'Combined to0033', '2003 & 2005-6'):
            self.assertEqual(classify(dict(shop, name={'en': ref}), [occupant])[2], '中環餅家|Central Bakery')
        self.assertEqual(classify(dict(shop, unitnumbername='G11'), [])[2], '商店|Shop G11')
        self.assertFalse(generic('皇玥|Imperial Patisserie'))
        self.assertFalse(generic('7-Eleven'))
        for title, expected in [('眼鏡|Zoff', 3), ('小熊數碼', 4), ('Apple, Causeway Bay', 4),
                                ('NEWSPAPER KIOSK', 1), ('皇玥|Imperial Patisserie', 8),
                                ('Aesop', 0), ('茶餐廳|Example', 5), ('中環診所|Example', 22)]:
            self.assertEqual(kind('room', 'shopping', title), expected)
        self.assertEqual(kind('classroom', '', 'Function Room'), 11)
        for category, title in [('classroom', 'Workshop A'), ('room', 'Capacitor Bank Room'),
                                ('foodservice', 'Food Preparation Area'), ('room', 'Market Waste Room'),
                                ('conferenceroom', 'BMS ROOM'), ('room', 'Bank Veult'),
                                ('classroom', 'Electrical Work Shop'), ('foodservice', 'Employee Cafeteria'),
                                ('room', 'PABX Room'), ('room', 'Luggage Store'), ('room', 'STEAM RM.')]:
            self.assertIsNone(classify(dict(shop, category=category, name={'en': title}), [occupant]))
        self.assertIsNone(classify(dict(shop, category='office', name={'en': 'BANK OFFICE'}), []))
        for title in ('EXECUTIVE LAV.', 'M.EXE. LAV.', 'EXECTIVE TOILET (F)', 'F.LAV. (商戶專用）',
                      'F. LAV. & DRESSING RM.', 'MALE LAV & CHANGING'):
            self.assertIsNone(classify(dict(shop, category='restroom.unisex', name={'en': title}), []))
        self.assertIsNone(classify(dict(shop, category='classroom', name={'en': 'Tutorial Room'}), []))
        self.assertIsNone(classify(dict(shop, category='conferenceroom', name={'en': 'Meeting Room'}), []))
        self.assertEqual(classify(dict(shop, category='conferenceroom', name={'en': 'Community Hall'}), []),
                         ('room', 11, 'Community Hall'))

    def test_zip_joins_and_restrictions(self):
        # A tiny WGS84 archive, including a third (height) coordinate.
        polygon = {'type': 'Polygon', 'coordinates': [[[114.15, 22.27, 105], [114.1501, 22.27, 105],
                   [114.1501, 22.2701, 105], [114.15, 22.2701, 105], [114.15, 22.27, 105]]]}
        door = {'type': 'LineString', 'coordinates': [[114.15, 22.27], [114.15001, 22.27]]}
        def feature(key, geometry, **props):
            return dict(id=key, type='Feature', geometry=geometry, properties=props)
        layers = {
            'level': [feature('a', polygon, ordinal=0, short_name={'en': 'G/F'}),
                      feature('b', polygon, ordinal=1, restriction='restricted')],
            'unit': [feature(key, polygon, category='room', level_id=key, name={'en': 'SHOP'}) for key in 'ab']
                    + [feature('wc', polygon, category='restroom', level_id='a')],
            'anchor': [feature('x', None, unit_id='a')],
            'occupant': [feature('y', None, anchor_id='x', category='restaurant', name={'en': 'Tea House'}),
                         feature('z', None, anchor_id='x', unit_id='b', category='bank', name={'en': 'Other'})],
            'opening': [feature('yes', door, category='pedestrian', level_id='a'),
                        feature('locked', door, category='pedestrian', level_id='a', access_control=['keyaccess']),
                        feature('no', door, category='service', level_id='a')],
        }
        with tempfile.TemporaryDirectory(dir='raw') as tmp:
            filename = Path(tmp) / 'sample.zip'
            with ZipFile(filename, 'w') as archive:
                for key, features in layers.items():
                    archive.writestr('folder/' + key + '.geojson', json.dumps({'features': features}))
            decks, stats = extract(filename)
            layers['opening'] = layers['opening'][1:]
            with ZipFile(filename, 'w') as archive:
                for key, features in layers.items():
                    archive.writestr(key + '.geojson', json.dumps({'features': features}))
            locked, excluded = extract(filename)
            self.assertEqual(excluded['controlled_only'], 1)
            self.assertFalse(any(d.rooms for d in locked.values()))
            with ZipFile(filename, 'a') as archive:
                archive.writestr('venue.geojson', json.dumps({'features': [
                    feature('site', polygon, restriction='employeesonly')]}))
            limited, stats_limited = extract(filename)
            self.assertFalse(limited)
            self.assertEqual(stats_limited['restricted_venue'], 1)
        self.assertEqual(list(decks), ['a'])
        self.assertEqual(stats['excluded_levels'], 1)
        self.assertEqual(stats['unverified_washrooms'], 1)
        self.assertEqual(decks['a'].rooms[0][:3], ('a', 5, 'Tea House'))
        self.assertTrue(110 < decks['a'].outline.area < 120)
        self.assertTrue(1 < decks['a'].doors[0][2] < 1.1)
        self.assertEqual([d[0] for d in decks['a'].doors], ['yes'])

    def test_washroom_requires_public_frontage(self):
        src = source()
        wc = (src, stable_id('wc'), 14, 'Toilet', sh.box(4, 4, 10, 10))
        floor = Floor(rooms=[wc], doors=[(1, sh.Point(4, 7), 1.2, False)])
        _, packed = compile_venue_floor(floor, deck().outline, 0, [])
        self.assertFalse(packed)
        floor.halls = [(2, sh.box(10, 1, 13, 14))]
        _, packed = compile_venue_floor(floor, deck().outline, 0, [])
        room, hall = decode(b''.join(b for _, b in packed))
        self.assertEqual((room[0], hall[0]), (ROOM, HALL))
        edge = int(room[4])
        self.assertEqual(room[7][edge, 0], 10)
        self.assertEqual(room[7][(edge + 1) % len(room[7]), 0], 10)

    def test_split_wings(self):
        d = deck()
        d.rooms = [('a', 7, 'West', sh.box(-1, 1, 7, 7)), ('b', 5, 'East', sh.box(18, 1, 25, 7))]
        d.halls = [('h', sh.box(0, 7, 30, 10))]
        polys = [sh.box(0, 0, 14, 20), sh.box(16, 0, 30, 20), sh.box(2, 1, 9, 8)]
        info = [(None, i, 0, 0, 2, 2, 'Arcade', 10) for i in range(3)]
        additions = defaultdict(lambda: defaultdict(Floor))
        attach(d, source(), info, polys, sh.STRtree(polys), additions)
        self.assertEqual(set(additions), {0, 1})
        for i in (0, 1):
            f = additions[i][0]
            self.assertEqual(len(f.rooms), 1)
            self.assertEqual(f.rooms[0][3], ('West', 'East')[i])
            self.assertTrue(polys[i].covers(f.rooms[0][-1]))
            self.assertTrue(polys[i].covers(f.halls[0][-1]))

    def test_guest_floor(self):
        for category in ('resort', 'hotel'):
            d = deck(3)
            d.halls = [('corridor', sh.box(1, 2, 20, 5))]
            d.rooms = [('service', 7, 'Laundry', sh.box(2, 5, 6, 12))]
            src = Source('Tower', category, Counter())
            dest = defaultdict(lambda: defaultdict(Floor))
            polys = [d.outline]
            info = [(None, 1, 0, 0, 2, 2, 'Tower', 10)]
            attach(d, src, info, polys, sh.STRtree(polys), dest)
            self.assertFalse(dest)
            self.assertEqual(src.stats['private_decks'], 1)
            self.assertEqual(src.stats['private_units'], 1)
            podium = deck(0)
            podium.rooms = [('retail', 8, 'Bakery', sh.box(4, 5, 11, 12))]
            if category == 'resort':
                podium.rooms.append(('club', 11, 'Function Room', sh.box(15, 5, 20, 12)))
            attach(podium, src, info, polys, sh.STRtree(polys), dest)
            self.assertEqual([r[3] for r in dest[0][0].rooms], ['Bakery'])
            if category == 'resort':
                floor = dest[0][0]
                _, records = compile_venue_floor(floor, d.outline, 0, [])
                self.assertFalse(any(tag == ROOM for tag, _ in records))
                self.assertEqual(src.stats['unverified_frontage'], 1)
                floor.doors.append((3, sh.Point(11, 8), 1.4, False))
                _, records = compile_venue_floor(floor, d.outline, 0, [])
                self.assertEqual(sum(tag == ROOM for tag, _ in records), 1)

    def test_frontage_and_precedence(self):
        src = source()
        geom = sh.orient_polygons(sh.box(4, 4, 15, 11))
        door = sh.Point(6.7, 11)
        f = Floor(rooms=[(src, stable_id('a'), 7, 'Shop', geom)],
                  halls=[(2, sh.box(0, 11, 29, 14))],
                  doors=[(3, door, 1.3, False), (4, sh.Point(27, 15), 2., False)])
        row = (TENANT, 11, 8, 0, True, 'OSM Bakery', sh.Point(9, 6))
        other = (TENANT, 12, 8, 0, True, 'Neighbour', sh.Point(15.15, 6))
        rows, packed = compile_venue_floor(f, deck().outline, 0, [row, other])
        self.assertEqual(rows, [other])
        output = list(decode(b''.join(b for _, b in packed)))
        self.assertEqual([r[0] for r in output], [ROOM, OPENING, HALL])
        k, sub, flags, idx, front, t, text, p, _ = output[0]
        self.assertEqual((sub, text, flags), (8, 'OSM Bakery', 512))
        p = p[:, ::2]
        point = p[int(front)]*(1-t) + p[(int(front)+1) % len(p)]*t
        self.assertLess(door.distance(sh.Point(point)), .01)
        osm_room = (ROOM, 13, 5, 0, True, 'Original', geom)
        rows, packed = compile_venue_floor(f, deck().outline, 0, [osm_room])
        self.assertEqual(rows, [osm_room])
        self.assertEqual([r[0] for r in packed], [HALL])

    def test_shop_splits_aisle(self):
        src = source()
        shop = sh.box(5, 0, 20, 20)
        floor = Floor(rooms=[(src, 1, 7, 'Shop', shop)],
                      doors=[(2, sh.Point(5, 8), 1.6, False)])
        _, records = compile_venue_floor(floor, deck().outline, 0, [])
        unit, = decode(b''.join(b for _, b in records))
        edge = int(unit[4])
        self.assertEqual(unit[7][edge, 0], 20)
        self.assertEqual(unit[7][(edge+1) % len(unit[7]), 0], 20)
        self.assertEqual(src.stats['surveyed_doors'], 0)

    def test_partition_crossing_approach(self):
        src = source()
        shop, wall = sh.box(6, 4, 12, 10), sh.box(12.05, 4, 12.25, 5.7)
        floor = Floor(rooms=[(src, 1, 7, 'Shop', shop), (src, 2, 7, 'Narrow', wall)],
                      doors=[(3, sh.Point(12, 5), 1.6, False)])
        _, records = compile_venue_floor(floor, deck().outline, 0, [])
        unit, = decode(b''.join(b for _, b in records))
        edge, fraction, xy = int(unit[4]), unit[5], unit[7][:, ::2]
        door = xy[edge]*(1-fraction) + xy[(edge+1) % len(xy)]*fraction
        self.assertGreater(wall.distance(sh.Point(door)), .42)
        self.assertEqual(src.stats['surveyed_doors'], 0)

    def test_public_lift_core(self):
        d = deck()
        core = sh.box(5, 6, 11, 12)
        store = sh.box(2, 2, 28, 18).difference(core)
        self.assertIsNone(connect_cores(store, d))
        d.lifts.append(('lift', 15, sh.Point(8, 9)))
        d.halls.append(('passage', sh.box(0, 0, 2, 20)))
        bay = connect_cores(store, d)
        self.assertTrue(bay.is_valid and not bay.interiors)
        self.assertLess(bay.intersection(core).area, .01)
        self.assertGreater(bay.area, .92*store.area)
        public = d.outline.difference(bay).buffer(-.32)
        self.assertTrue(any(g.contains(sh.Point(8, 9)) and g.contains(sh.Point(1, 9))
                            for g in sh.get_parts(public)))

    def test_cache_invalidated_on_new_wing(self):
        src = source()
        shell = deck().outline
        f = Floor(rooms=[(src, 1, 7, 'Shop', sh.box(3, 3, 11, 10))],
                  outlines=[(src, 'G/F', shell)])
        rows = [(TENANT, 11, 8, 0, True, 'Bakery', sh.Point(6, 6))]
        cache_floor(f, shell, 0, rows)
        self.assertFalse(src.stats)
        with tempfile.TemporaryDirectory(dir='raw') as tmp:
            path = Path(tmp) / 'unit.pickle'
            save_cache(path, 'archive-1', (src, f))
            self.assertIsNone(read_cache(path, 'archive-2'))
            saved, copy = read_cache(path, 'archive-1')
            retained, output = compile_venue_floor(copy, shell, 0, rows)
            self.assertFalse(retained)
            self.assertEqual(saved.stats['osm_names'], 1)
            self.assertEqual(sum(tag == ROOM for tag, _ in output), 1)
            self.assertEqual(saved.stats['surveyed_doors'], 0)
            path.write_bytes(b'archive-1\n')
            self.assertIsNone(read_cache(path, 'archive-1'))
        # A second survey of the same floor adds a measured door. A stale
        # cached standalone result would omit this opening.
        wing = source()
        f.extend(Floor(doors=[(5, sh.Point(11, 5), 1.4, False)], outlines=[(wing, 'G/F', shell)]))
        self.assertIsNone(f.compiled)
        retained, output = compile_venue_floor(f, shell, 0, rows)
        self.assertFalse(retained)
        self.assertEqual(src.stats['surveyed_doors'], 1)
        self.assertEqual(sum(tag == OPENING for tag, _ in output), 1)

    def test_offline_snapshot(self):
        # Isolate all paths, including the downloader's default relative paths.
        with tempfile.TemporaryDirectory(dir='raw', prefix='venue-fixture-') as tmp, chdir(tmp), redirect_stdout(io.StringIO()):
            Path('data').mkdir()
            Path('data/blocks.hk').write_bytes(b'blocks')
            Path('raw/venues').mkdir(parents=True)
            Path('raw/hong-kong-latest.osm.pbf').write_bytes(b'osm')
            with self.assertRaises(FileNotFoundError):
                import_venues([], [], {}, {})
            items = [dict(Type=kind, Venue_ID=f'00000000-0000-0000-0000-{i:012}',
                          Venue_Eng_name='Arcade', Venue_Chi_name='', GeoJSON='private-link')
                     for i, kind in enumerate(('shoppingcenter', 'trainstation', 'hotel', 'stadium'))]
            Path('raw/index.json').write_text(json.dumps({'features': [{'attributes': d} for d in items]}))
            files = [Path('raw/venues') / (d['Venue_ID'] + '.zip') for d in items]
            polygon = {'type': 'Polygon', 'coordinates': [[[114.15, 22.27], [114.1501, 22.27],
                       [114.1501, 22.2701], [114.15, 22.2701], [114.15, 22.27]]]}
            with ZipFile(files[0], 'w') as archive:
                for layer, props in [('level', dict(ordinal=0)), ('unit', dict(category='lobby', level_id='level'))]:
                    f = dict(id=layer, properties=props, geometry=polygon)
                    archive.writestr(layer+'.geojson', json.dumps({'features': [f]}))
            files[1].write_bytes(files[0].read_bytes())
            files[2].with_suffix('.tmp').write_bytes(b'partial')
            files[3].write_bytes(b'badzip')
            info = [(None, 42, 0, 0, 2, 2, 'Arcade', 10)]
            shells = [project(dict(geometry=polygon), 0)]
            results = import_venues(info, shells, {}, {})
            additions, sources, catalogue, local, snapshot = results
            self.assertEqual((len(additions), len(sources), len(catalogue), len(local)), (1, 1, 3, 2))
            self.assertEqual(list(snapshot['archives']), [files[0].stem])
            self.assertNotIn('private-link', json.dumps(snapshot))
            pin = Path('snapshot.json')
            pin.write_text(json.dumps(snapshot))
            files[2].write_bytes(files[0].read_bytes())
            self.assertEqual(len(import_venues(info, shells, {}, {}, replay=pin)[1]), 1)
            files[0].write_bytes(b'changed')
            with self.assertRaisesRegex(ValueError, 'Input changed'):
                import_venues(info, shells, {}, {}, replay=pin)
            files[0].unlink()
            with self.assertRaisesRegex(ValueError, 'Missing local'):
                import_venues(info, shells, {}, {}, replay=pin)
            Path('data/blocks.hk').write_bytes(b'different atlas')
            with self.assertRaisesRegex(ValueError, 'does not match'):
                import_venues(info, shells, {}, {}, replay=pin)

    def test_islands_in_public_halls(self):
        islands = sh.union_all([sh.box(x, z, x+3, z+3)
                                for x in range(10, 70, 5) for z in range(5, 35, 6)])
        hall = sh.box(1, 1, 80, 45).difference(islands)
        parts = list(hall_rings(hall))
        self.assertTrue(all(g.is_valid and g.exterior.is_ccw and not g.interiors for g in parts))
        self.assertAlmostEqual(sum(g.area for g in parts), hall.area, places=4)
        self.assertLess(sh.union_all(parts).symmetric_difference(hall).area, .01)

    def test_disconnected_deck(self):
        shell = sh.union_all([sh.box(0, 0, 20, 20), sh.box(25, 0, 30, 8), sh.box(19, 2, 26, 2.2)])
        src = source()
        floor = Floor(rooms=[(src, 1, 7, 'Shop', sh.box(26, 2, 29, 6))],
                      outlines=[(src, 'G', sh.box(0, 0, 20, 20)), (src, 'G', sh.box(25, 0, 30, 8))])
        _, packed = compile_venue_floor(floor, shell, 0, [])
        self.assertFalse(any(k == ROOM for k, _ in packed))
        self.assertEqual([k for k, _ in packed], [LEVEL])


def records(filename):
    data = filename.read_bytes()
    n, = struct.unpack_from('<I', data)
    for x, z, offset, length, size in struct.iter_unpack('<hhIII', data[4:4+16*n]):
        buf = zlib.decompress(data[offset:offset+length])
        assert len(buf) == size
        for row in decode(buf):
            yield (x, z), row


def check_new_geometry(merged, original):
    """Independently verify clipping in the final, float32 game coordinates."""
    additions = defaultdict(list)
    for r in (merged-original).elements():
        if r[2] in (ROOM, HALL, LEVEL, OPENING, LIFT):
            additions[r[0], r[1]].append(r)
    wanted = {part for part, floor in additions}
    shells = {}
    for tile, (_, _, _, idx, _, _, _, p, _) in records(Path('data/blocks.hk')):
        part = (tile, idx, p[0, 0], p[0, 2])
        if part in wanted:
            shell = sh.Polygon(p[:, ::2])
            shells[part] = shell if shell.is_valid else sh.make_valid(shell)
    limits = {key: shell.buffer(.008) for key, shell in shells.items()}
    for limit in limits.values():
        sh.prepare(limit)
    for (part, level), group in additions.items():
        for _, _, tag, _, idx, edge, fraction, name, data in group:
            xy = np.frombuffer(data, dtype='<f4').reshape(-1, 3)[:, ::2]
            if tag in (LIFT, OPENING):
                feature = sh.Point(xy[0])
            else:
                feature = sh.Polygon(xy)
                assert feature.is_valid and feature.exterior.is_ccw, (part, level, tag, idx, name)
            assert limits[part].covers(feature), (part, level, tag, idx, name, 'outside block')
            if tag == ROOM:
                a, b = xy[int(edge)], xy[(int(edge)+1) % len(xy)]
                assert np.linalg.norm(b-a) * min(fraction, 1-fraction) > .54, (part, level, idx, name)
    print(sum(map(len, additions.values())), 'new observations within matching block shells')

    # Check across overlapping towers as well as within a single part.
    by_floor = defaultdict(list)
    for r in merged.elements():
        if r[2] == ROOM:
            by_floor[r[1]].append(r)
    for floor, rows in by_floor.items():
        polygons = [sh.Polygon(np.frombuffer(r[-1], dtype='<f4').reshape(-1, 3)[:, ::2]) for r in rows]
        tree = sh.STRtree(polygons)
        areas = sh.area(polygons)
        for i, g in enumerate(polygons):
            if rows[i] in original:
                continue
            for j in tree.query(g, predicate='intersects'):
                if j == i:
                    continue
                area = g.intersection(polygons[j]).area
                assert area <= max(.36, .04*min(areas[i], areas[j])), (floor, rows[i][4], rows[j][4], area)


def check_original(merged, original):
    """Every original POI removed from the point layer must be in its unit."""
    bound = defaultdict(list)
    for part, floor, tag, sub, idx, a, b, name, data in (merged-original).elements():
        if tag == ROOM:
            polygon = sh.Polygon(np.frombuffer(data, dtype='<f4').reshape(-1, 3)[:, ::2])
            bound[part, floor, sub, name].append(polygon)
    missing = original - merged
    for part, floor, tag, sub, idx, a, b, name, data in missing.elements():
        assert tag == TENANT, (part, floor, tag, idx, 'lost or displaced OSM survey')
        point = sh.Point(np.frombuffer(data, dtype='<f4')[[0, 2]])
        assert any(p.distance(point) < .008 for p in bound[part, floor, sub, name]), (part, floor, idx, name)
    print(missing.total(), 'OSM points bound to named units on the same part and floor')


def check_examples(merged):
    """Public landmarks in the published snapshot. IDs are streamed parts."""
    examples = {
        (1103131528, 1): ('Imperial Patisserie', False),
        (1810079763, 1): ('Aesop', True),
        (1810079778, 9): ('Eslite Bookstore', True),
        (1108246782, 1): ('Chow Tai Fook', True),
        (1102438652, 2): ("Maxim's Cakes", True),
        (1108247146, 0): ('FISH STALL', False),
        (1108245321, -1): ('274 275', True),
        (1108227642, 0): ('NEWSPAPER KIOSK', False),
        (1810137351, 0): ('Dragon City Cafe', True),
        (1103125036, 1): ('Exhibition Venue', True),
        (1109346173, -1): ('Auditorium', False),
        (1108247458, 0): ('BARBER SHOP', True),
    }
    rooms, openings = defaultdict(list), defaultdict(list)
    for part, floor, tag, sub, idx, edge, fraction, name, data in merged.elements():
        key = (part[1], floor)
        if key not in examples:
            continue
        xy = np.frombuffer(data, dtype='<f4').reshape(-1, 3)[:, ::2]
        if tag == OPENING:
            openings[key].append(xy[0])
        elif tag == ROOM and examples[key][0] in name:
            rooms[key].append(xy[int(edge)]*(1-fraction) + xy[(int(edge)+1) % len(xy)]*fraction)
    for key, (title, measured) in examples.items():
        assert rooms[key], (key, title)
        if measured:
            assert any(np.linalg.norm(q-p) < .35 for q in rooms[key] for p in openings[key]), (key, title)
    print(len(examples), 'representative public units on their expected floors')


def audit(filename, baseline, manifest, examples=False):
    # The runtime lookup includes the first coordinate as well as tile and
    # ID. Audit that full key and all original survey geometry.
    parts = {(tile, row[3], row[7][0, 0], row[7][0, 2])
             for tile, row in records(Path('data/blocks.hk'))}
    assert len(parts) == 280434, len(parts)
    def observations(path):
        building = None
        for tile, (k, sub, flags, idx, a, b, name, p, _) in records(path):
            assert np.isfinite(p).all()
            if k == BUILDING:
                building = (tile, idx, p[0, 0], p[0, 2])
                assert building in parts, building
                continue
            assert building[0] == tile and ROOM <= k <= LEVEL
            assert -15 <= flags-512 <= 140
            if k == ROOM:
                assert len(p) >= 3 and a == int(a) and 0 <= a < len(p) and 0 <= b <= 1
                assert sub <= 23
                polygon = sh.Polygon(p[:, ::2])
                assert polygon.is_valid and polygon.exterior.is_ccw, (building, name)
            yield building, flags-512, k, sub, idx, a, b, name, p.tobytes()
    merged = Counter(observations(filename))
    if baseline:
        original = Counter(observations(baseline))
        check_original(merged, original)
        check_new_geometry(merged, original)
    if examples:
        check_examples(merged)
    if manifest:
        meta = json.loads(manifest.read_text())
        assert hashlib.sha256(filename.read_bytes()).hexdigest() == meta['indoor_sha256']
        assert len(meta['archives']) == meta['coverage']['processed']
        assert 'https://' not in manifest.read_text()
        assert all(category != 'trainstation' for name, category, digest in meta['archives'].values())
        assert Counter(str(r[2]) for r in merged.elements()) == meta['merged']['features']
        assert meta['merged']['block_parts'] == len(parts)
        if baseline:
            assert sum(n for r, n in (merged-original).items() if r[2] == ROOM) == meta['coverage']['rooms']
            assert (original-merged).total() == meta['coverage'].get('osm_names', 0)
    rooms = [r for r in merged.elements() if r[2] == ROOM]
    if manifest:
        assert meta['merged']['rooms'] == len(rooms)
        assert meta['merged']['room_floors'] == len({r[:2] for r in rooms})
    print(len(parts), 'parts,', len(rooms), 'mapped rooms on', len({r[:2] for r in rooms}), 'part floors')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pack', type=Path)
    parser.add_argument('--baseline', type=Path)
    parser.add_argument('--manifest', type=Path)
    parser.add_argument('--examples', action='store_true', help='check named units in the shipped snapshot')
    args = parser.parse_args()
    if not unittest.main(argv=[sys.argv[0]], exit=False).result.wasSuccessful():
        sys.exit(1)
    if args.pack:
        audit(args.pack, args.baseline, args.manifest, args.examples)
