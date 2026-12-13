"""Bake the station renderer's small, read-only survey overlay.

Run from the repository root with numpy, pyproj and shapely >=2.1.
Only data/fitout.hk is written. No changes to walkable or train geometry.
"""
import argparse
from collections import Counter, defaultdict
from heapq import heappush, heappop
import json
import math
from pathlib import Path
import struct
import zlib

import numpy as np
from pyproj import Transformer
import shapely as sh


project = Transformer.from_crs(4326, 2326, always_xy=True)
counts = Counter()


def xy(lon, lat):
    x, y = project.transform(lon, lat)
    return x - 835000, 820000 - y


def at(pos, y):
    return pos[0], y, pos[1]


def centroid(g):
    return g.centroid.coords[0]


def layers(folder, name):
    path = folder / (name + '.geojson')
    if not path.exists():
        return
    for f in json.loads(path.read_text(encoding='utf-8-sig'))['features']:
        if not f['geometry']:
            continue
        shape = sh.geometry.shape(f['geometry'])
        if shape.is_empty:
            continue
        y = sh.get_coordinates(shape, include_z=True)[0, 2]
        yield f['id'], f['properties'], sh.transform(shape, xy, interleaved=False), round(y, 2)


def emit(buf, kind, sub, pts, label='', flags=0):
    # The common Pack/Feature format. Station indices live in the directory.
    name = label.encode()
    buf.extend(struct.pack('<BBHIffHH', kind, sub, flags, 0, 0, 0, len(pts), len(name)))
    buf.extend(name)
    buf.extend(np.asarray(pts, dtype='<f4').tobytes())
    counts[kind, sub] += 1


def shopfronts(folder, walls, buf):
    # A cash machine can be an occupant of a public corridor. Applying the
    # occupant's label to that unit's entire boundary turns a whole station
    # into the same shop. Match compact shop units to covered intervals and
    # use the point anchor for a machine instead.
    source = folder/'occupant.geojson'
    if not source.exists():
        return
    anchors = {i: (centroid(g), y) for i, p, g, y in layers(folder, 'anchor')}
    tenants = {}
    for item in json.loads(source.read_text(encoding='utf-8-sig'))['features']:
        p = item['properties']
        tenants[p.get('unit_id')] = p
    if not tenants:
        return
    units = list(layers(folder, 'unit'))
    public = [(g, y) for i, u, g, y in units if u['category'] in ('platform', 'walkway', 'concourse')]
    for i, unit, g, y in units:
        if i not in tenants:
            continue
        tenant = tenants[i]
        name = tenant.get('name') or {}
        title = '|'.join(dict.fromkeys(filter(None, [name.get('zh'), name.get('en')])))
        if not title:
            continue
        kind = tenant['category']
        if unit['category'] in ('platform', 'walkway', 'concourse', 'openarea', 'lobby') or g.area > 260:
            anchor = anchors.get(tenant.get('anchor_id'))
            if anchor and (kind == 'bank' or 'bank' in title.lower()):
                emit(buf, 13, 6, [at(*anchor)], title)
            continue
        cells = {'bank': 9, 'restaurant': 5, 'healthcare': 0, 'bakery': 8, 'conveniencestore': 1,
                 'fashion': 7, 'electronics': 4}
        cell = cells.get(kind, 1)
        if any(v in title.lower() for v in ('bakery', 'cakes', 'choux', 'bread', '餅')):
            cell = 8
        shape = g.buffer(.125)
        panels = []
        for width, h, line in walls:
            if abs(y-h) > .21 or width < 1.24 or not shape.intersects(line):
                continue
            for part in sh.get_parts(line.intersection(shape)):
                if part.length < 1.24 or part.geom_type != 'LineString':
                    continue
                a, b = part.coords[0], part.coords[-1]
                if line.project(sh.Point(a)) > line.project(sh.Point(b)):
                    a, b = b, a
                point = sh.Point((a[0]+b[0])/2+(b[1]-a[1])*.58/part.length,
                                 (a[1]+b[1])/2+(a[0]-b[0])*.58/part.length)
                frontage = any(abs(h-z) < .24 and u.contains(point) for u, z in public)
                panels.append((frontage, part.length, at(a, h), at(b, h)))
        if panels:
            _, _, a, b = max(panels)
            emit(buf, 13, 5, [a, b], title, cell)


def barriers(folder, walks, buf):
    # The paid / unpaid section boundary is independently surveyed. Keep
    # only the shared portions on a public floor and leave all routes open.
    sections = list(layers(folder, 'section'))
    floors = [(g, y) for _, p, g, y in layers(folder, 'unit')
              if p['category'] in ('walkway', 'concourse', 'openarea', 'lobby')]
    gates = [(g, y) for _, p, g, y in layers(folder, 'opening')
             if (p.get('door') or {}).get('type') == 'turnstile']
    for _, prop, paid, y in sections:
        if prop['category'] != 'paidarea':
            continue
        unpaid = [g.boundary for _, p, g, h in sections if p['category'] == 'ticketing' and abs(y-h) < .24]
        openings = [g for g, h in gates if abs(h-y) < .24]
        if not unpaid or not openings:
            continue
        floor = sh.union_all([g.buffer(0) for g, h in floors if abs(h-y) < .24]).buffer(-.18)
        joint = paid.boundary.intersection(sh.union_all(unpaid).buffer(.077))
        spans = sh.line_merge(joint.intersection(floor)).simplify(.064)
        paths = []
        for _, pts in walks:
            for a, b in zip(pts, pts[1:]):
                if min(a[1], b[1])-.24 <= y <= max(a[1], b[1])+.24 and math.dist(a, b) > .05:
                    paths.append([(a[0], a[2]), (b[0], b[2])])
        clear = sh.MultiLineString(paths).buffer(.55, quad_segs=2)
        spans = spans.difference(clear).difference(sh.union_all(openings).buffer(.645, quad_segs=2))
        for line in sh.get_parts(spans):
            if line.geom_type != 'LineString' or line.length < .73:
                continue
            for a, b in zip(line.coords, list(line.coords)[1:]):
                if math.dist(a, b) > .696:
                    emit(buf, 13, 7, [at(a, y), at(b, y)])


def openings(folder, buf):
    levels = {i: (p.get('short_name') or {}).get('en') or ''
              for i, p, g, y in layers(folder, 'level')}
    paid = [(g, y) for _, p, g, y in layers(folder, 'section') if p['category'] == 'paidarea']
    rooms, gates = [], []
    for _, p, g, y in layers(folder, 'unit'):
        cat = p['category']
        name = (p.get('name') or {}).get('en') or ''
        if cat == 'elevator' or cat.startswith('restroom'):
            rooms.append((g, y, cat))
        if 'CUSTOMER SERVICE' in name.upper() and g.geom_type == 'Polygon' and 2 < g.area < 80:
            emit(buf, 13, 4, [at(q, y) for q in list(g.simplify(.08).exterior.coords)[:-1]])
    for _, p, g, y in layers(folder, 'amenity'):
        if p['category'] == 'faregate':
            gates.append((g, y, (p.get('name') or {}).get('en', '').lower().startswith('exit')))
    # Use the actual opening tangent. Gate and lift POIs can be a couple of
    # metres away and sometimes represent the midpoint of the entire room.
    for _, p, g, y in layers(folder, 'opening'):
        if g.geom_type != 'LineString' or g.length < .49:
            continue
        door = (p.get('door') or {}).get('type')
        a, b = np.array(g.coords[0]), np.array(g.coords[-1])
        mid = (a+b)*.5
        w = math.dist(a, b)
        if w < .49:
            continue
        normal = np.array([a[1]-b[1], b[0]-a[0]]) / w
        if door == 'turnstile':
            near = [(g.distance(q), leave) for q, h, leave in gates if abs(h-y) < .6]
            leave = min(near, default=(0, False))[1]
            # Face the traveller approaching the reader.
            def inside(side):
                return any(z.contains(sh.Point(mid+normal*side*.44))
                           for z, h in paid if abs(h-y) < .6)
            if inside(-1) == leave and inside(1) != leave:
                a, b = b, a
            emit(buf, 13, 2, [at(a, y), at(b, y)], flags=int(leave))
        else:
            c = sh.Point(mid)
            candidates = [(u.boundary.distance(c), cat, centroid(u)) for u, h, cat in rooms
                          if abs(h-y) < .32 and u.distance(c) < .14]
            if not candidates:
                continue
            d, cat, center = min(candidates)
            if d > .14 or w > 4.2:
                continue
            if (np.array(center)-mid) @ normal > 0:
                a, b = b, a
            lift = cat == 'elevator'
            name = levels.get(p.get('level_id'), '') if lift else cat
            emit(buf, 13, 1 if lift else 3, [at(a, y), at(b, y), at(center, y)], name)


def services(stations, tiles):
    # Keep one record per real simulated stop, including occasions on which
    # several branches use a platform. No second list of assumed termini.
    with open('data/rail.hk', 'rb') as f:
        return read_services(f, stations, tiles)


def read_services(f, stations, tiles):

    def read(fmt):
        return struct.unpack('<'+fmt, f.read(struct.calcsize('<'+fmt)))

    def string():
        return f.read(read('H')[0]).decode()

    targets = defaultdict(list)
    for svc in range(read('I')[0]):
        line, branch, direction = string(), string(), string()
        samples, n = read('II')
        path = np.frombuffer(f.read(20*samples), dtype='<f4').reshape(-1, 5)
        stops = [(*read('Iffff'), string()) for _ in range(n)]
        names = ' '.join(stations[t[0]] for t in stops)
        for i, (station, s, x, y, z, number) in enumerate(stops):
            k = abs(path[:, 3]-s).argmin()
            pad = (x, y, z)
            assert abs(path[k, 3]-s) < .02
            point = path[k, :3]
            tangent = path[min(k+1, samples-1), :3]-path[max(k-1, 0), :3]
            emit(tiles[station], 14, i, [pad, point, point+tangent],
                 '|'.join([line, number, names]), flags=svc)
            if i+1 < n:
                targets[station].append(pad)
    assert not f.read(1)
    return targets


def metro():
    # Read walk polylines and exit goals for the signs and recover wall
    # segments for the correspondence with survey units.
    data = Path('data/metro.hk').read_bytes()
    n, = struct.unpack_from('<I', data)
    for station, _, offset, size, _ in struct.iter_unpack('<hhIII', data[4:4+16*n]):
        s = zlib.decompress(data[offset:offset+size])
        i = 0
        walks, exits, walls = [], [], []
        while i < len(s):
            k, t, _, _, _, _, npnt, ntext = struct.unpack_from('<BBHIffHH', s, i)
            i += 20
            name = s[i:i+ntext].decode()
            i += ntext
            if k == 12 or (k == 10 and t == 1) or (k == 8 and t != 1):
                pts = list(struct.iter_unpack('<fff', s[i:i+12*npnt]))
                if k == 8:
                    length = math.dist(*pts)
                    if length > 1.23:
                        walls.append((length, pts[0][1], sh.LineString([(x, z) for x, y, z in pts])))
                elif k == 12:
                    walks.append((t, pts))
                else:
                    exits.append((pts[0], name.split()[-1]))
            i += 12*npnt
            if k == 7:
                i += 2+2*struct.unpack_from('<H', s, i)[0]
        yield station, walks, exits, walls


def bearings(walks, exits, targets, buf):
    # Multi-source shortest paths for static signs only. Use points a few
    # metres ahead along a walk to avoid arrows through intervening walls.
    adj = defaultdict(list)
    for kind, pts in walks:
        for a, b in zip(pts, pts[1:]):
            if a == b:
                continue
            length = math.dist(a, b)
            rise = abs(a[1]-b[1])
            slope = rise/max(.01, math.hypot(a[0]-b[0], a[2]-b[2]))
            cost = length + (34 if kind == 10 and rise > .2 else 900 if slope > 1.3
                             else 50 if slope > .84 else 0)
            adj[a].append((b, cost))
            adj[b].append((a, cost))

    def search(goals):
        queue, best = [], {}
        for pos, name in goals:
            a = min(adj, key=lambda p: math.dist(p, pos)**2+8*(p[1]-pos[1])**2)
            if math.dist(pos, a) < 14 and abs(a[1]-pos[1]) < 2.2:
                heappush(queue, (math.dist(pos, a), a, pos, name))
        while queue:
            cost, a, dest, name = heappop(queue)
            if a in best:
                continue
            best[a] = (dest, name)
            for b, weight in adj[a]:
                if b not in best:
                    heappush(queue, (cost+weight, b, a, name))
        return best

    outward = search(exits)
    inward = search([(pos, '') for pos in targets])

    def ahead(p, routes):
        q = p
        for _ in range(32):
            if q not in routes or math.dist(q, p) > 4.8 or abs(q[1]-p[1]) > .45:
                break
            nxt = routes[q][0]
            if nxt == q:
                break
            q = nxt
        return q

    # Pick a representative access walk on each served island and follow
    # the public graph to the concourse. Rendered only as floor inlays.
    routed = set()
    for pad in targets:
        p = min(adj, key=lambda a: math.dist(a, pad)**2+8*(a[1]-pad[1])**2)
        while p in outward and p not in routed:
            routed.add(p)
            q = outward[p][0]
            if abs(q[1]-p[1]) < .16 and math.dist(p, q) > .68:
                emit(buf, 16, 0, [p, q])
            p = q

    seen = set()
    for p, (_, name) in outward.items():
        cell = tuple(round(v/2.5) for v in p)
        if cell in seen:
            continue
        seen.add(cell)
        emit(buf, 15, 0, [p, ahead(p, outward), ahead(p, inward)], name)


def main(root, output):
    stations = [s.split()[0] for s in Path('data/stations.txt').read_text().splitlines()]
    venues = json.loads((root/'manifest.json').read_text())['resources']
    assert len(venues) == len(stations)
    tiles = [bytearray() for _ in stations]
    targets = services(stations, tiles)
    for i, walks, exits, walls in metro():
        bearings(walks, exits, targets[i], tiles[i])
        folder = root/'extracted'/Path(venues[i]['extracted_to']).name
        folder = next(folder.rglob('unit.geojson')).parent
        openings(folder, tiles[i])
        shopfronts(folder, walls, tiles[i])
        barriers(folder, walks, tiles[i])
    pending = output.with_suffix('.hk.tmp')
    with open(pending, 'wb') as f:
        f.write(struct.pack('<I', len(tiles)))
        f.seek(4+16*len(tiles))
        directory = []
        for i, data in enumerate(tiles):
            compressed = zlib.compress(data, 9)
            directory.append(struct.pack('<hhIII', i, 0, f.tell(), len(compressed), len(data)))
            f.write(compressed)
        f.seek(4)
        f.writelines(directory)
    pending.replace(output)
    print('Fittings', {sub: n for (k, sub), n in counts.items() if k == 13})
    print('Stops', sum(n for (k, _), n in counts.items() if k == 14),
          'directions', counts[15, 0], 'guidance strips', counts[16, 0],
          output.stat().st_size, 'bytes')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--maps', type=Path, default=Path('raw/maps'))
    cli.add_argument('--output', type=Path, default=Path('data/fitout.hk'))
    args = cli.parse_args()
    main(args.maps, args.output)
