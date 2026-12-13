"""Bake water traffic from the same OSM snapshot and coast mask as Harbour.

Run .venv/bin/python tools/mobility.py from the project root after shore.py
and terrain generation. Outputs ODbL route coordinates, no runtime GIS.
"""
from pathlib import Path
import struct
import numpy as np
import osmium as osm
import shapely as sh
from shapely.ops import substring
from geo import xy, dem
from shore import water

SEA = water()
PERIOD = 3600
# IDs in mobility_marine.hpp. Radius conservatively encloses the whole vessel.
FERRY, CAT, TUG, JUNK, LAUNCH, LIGHTER = range(6)
RADIUS = (19, 16, 10, 15, 7, 26)
data = []
samples = []
clock = np.arange(PERIOD)


def ways():
    source = osm.FileProcessor('raw/hong-kong-latest.osm.pbf').with_locations()
    source = source.with_filter(osm.filter.EntityFilter(osm.osm.WAY))
    source = source.with_filter(osm.filter.TagFilter(('route', 'ferry'), ('seamark:type', 'fairway')))
    return {w.id: np.column_stack(xy(*np.array([(n.lon, n.lat) for n in w.nodes]).T))
            for w in source if all(n.location.valid() for n in w.nodes)}


def safe(points, clearance):
    # Check every 5 m grid sample under a swept disk including terrain and
    # mapped piers. Allow for the spacing of samples along and across the path.
    radius = int(np.ceil((clearance + 7) / 5))
    x, z = (np.rint(points / 5).astype(int) + [7000, 5600]).T
    valid = np.ones(len(x), bool)
    for dx in range(-radius, radius+1):
        reach = int(np.sqrt(radius**2 - dx**2))
        for dz in range(-reach, reach+1):
            valid &= SEA[z+dz, x+dx] & (dem[z+dz, x+dx] < .6)
    return valid


def smooth(points):
    for _ in range(3):
        a, b = points[:-1], points[1:]
        points = np.vstack((points[0], np.stack((.75*a+.25*b, .25*a+.75*b), 1).reshape(-1, 2), points[-1]))
    return sh.LineString(points)


def longest(line, clearance):
    p = sh.get_coordinates(line)
    x, z = np.rint(p / 5).astype(int).T
    assert min(x) > -6900 and max(x) < 5600 and min(z) > -5500 and max(z) < 3900
    grid = np.linspace(0, line.length, int(line.length/5)+2)
    good = safe(sh.get_coordinates(sh.line_interpolate_point(line, grid)), clearance)
    edges = np.flatnonzero(np.diff(np.r_[False, good, False]))
    i, j = max(zip(edges[::2], edges[1::2]), key=lambda v: v[1]-v[0])
    return substring(line, grid[i], grid[j-1])


def track(line, radius, classic):
    if classic:
        # Two separate reversing lanes, one boat per lane.
        path = line.offset_curve(radius)
    else:
        # Separate reciprocal traffic and give single-ended boats a proper
        # turning circle. In X/Z (south positive) this exterior is clockwise
        # in mathematical coordinates, giving starboard running.
        path = sh.LineString(line.buffer(radius, quad_segs=8).exterior.coords)
    path = path.simplify(.24, preserve_topology=False)
    assert path.is_simple and path.length > 200
    # Keep straight sections compact. Densify only the approaches and bends.
    p = sh.get_coordinates(path)
    if classic:
        s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]
        d = np.linspace(0, 60, 16)
        p = sh.get_coordinates(sh.line_interpolate_point(path, np.unique(np.r_[s, d, s[-1]-d])))
    ds = np.linalg.norm(np.diff(p, axis=0), axis=1)
    if classic:
        s = np.r_[0, ds.cumsum()]
        # Constant acceleration and braking over the first and last 60 m.
        def ease(d):
            return np.where(d < 60, 2*np.sqrt(60*np.maximum(0, d)), d+60)
        total = s[-1]+120
        t = np.where(s < s[-1]/2, ease(s), total-ease(s[-1]-s))
        t /= total
    else:
        v = np.diff(p, axis=0) / ds[:, None]
        angle = np.arccos(np.clip((v*np.roll(v, 1, axis=0)).sum(axis=1), -1, 1))
        dt = ds + .55*radius*(angle+np.roll(angle, -1))  # slow on turns
        t = np.r_[0, dt.cumsum()/dt.sum()]
    return np.column_stack((p, t)).astype('<f4')


def schedule(path, kind, cycles, preferred):
    # One common clock lets us resolve crossings offline. Reject passages
    # where the circumscribed hulls could touch between one-second samples.
    classic = kind == FERRY
    t = (clock*cycles % PERIOD)/PERIOD
    if classic:
        t = np.clip((np.minimum(t, 1-t)-.025)/.45, 0, 1)
    p = np.column_stack([np.interp(t, path[:, 2], col) for col in path[:, :2].T])
    speed = np.max(np.linalg.norm(np.diff(path[:, :2], axis=0), axis=1)/np.diff(path[:, 2]))
    speed *= cycles / (PERIOD * (.45 if classic else 1))
    assert speed < 17
    extent = RADIUS[kind] + speed/2 + 1
    relevant = [(other, (r+extent)**2) for other, r in samples
                if np.all(other.max(axis=0)+r+extent >= p.min(axis=0))
                and np.all(p.max(axis=0)+r+extent >= other.min(axis=0))]
    steps = np.arange(PERIOD // np.gcd(cycles, PERIOD))
    offsets = (steps+1)//2 * np.where(steps % 2, 1, -1)
    for phase in (preferred + offsets) % PERIOD:
        q = np.roll(p, -phase, axis=0)
        if all(np.min(((q-o)**2).sum(axis=1)) > rr for o, rr in relevant):
            samples.append((q, extent))
            data.append(struct.pack('<BBHH', kind, cycles, phase, len(path)) + path.tobytes())
            print(f'  {kind}  {len(path):3} knots  {speed:4.1f} m/s  +{phase:4}s  start {q[0].round(1)}')
            return
    raise ValueError(f'No clear slot for type {kind}')


def route(points, radius, *fleet):
    classic = fleet[0][0] == FERRY
    clearance = max(RADIUS[k] for k, _, _ in fleet) + 7
    line = longest(smooth(points), radius + clearance + (0 if classic else 10))
    print(f'{line.length:.0f} m centreline')
    for i, (kind, cycles, phase) in enumerate(fleet):
        path = track(line, -radius if classic and i else radius, classic)
        assert np.all(np.diff(path[:, 2]) > 0)
        assert path[0, 2] == 0 and path[-1, 2] == 1
        # Test the packed float chords again after offset and simplification.
        assert safe(sh.get_coordinates(sh.LineString(path[:, :2]).segmentize(5)), clearance).all()
        schedule(path, kind, cycles, phase)


def main():
    data.clear()
    samples.clear()
    w = ways()
    # Central and Wan Chai crossings to Tsim Sha Tsui.
    route(w[224759247], 25, (FERRY, 8, 166), (FERRY, 8, 391))
    route(w[4187007], 25, (FERRY, 8, 76), (FERRY, 8, 301))
    # Join the Central, Hung Hom and Eastern Fairways at their shared
    # gates. Opposite polygon edges supply mid-channel control points.
    c, h, e = (w[k] for k in (207927157, 207927155, 207927150))
    channel = np.array([(a+b)/2 for a, b in [
        (c[0], c[2]), (c[7], c[3]), (c[6], c[3]), (c[5], c[4]),
        (h[6], h[3]), (h[7], h[2]), (h[0], h[1]), (e[1], e[4]), (e[2], e[3])]])
    route(w[1068558871], 48, (JUNK, 4, 278))
    route(channel, 95, (LIGHTER, 1, 363), (TUG, 1, 3014), (TUG, 1, 650), (LIGHTER, 1, 2150))
    route(w[1068265205], 44, (LAUNCH, 8, 97))
    route(w[820333877], 56, (CAT, 4, 797))
    route(w[1448420601], 43, (LAUNCH, 8, 314))
    for way, cycles, phase in [(53204049, 9, 250), (53204050, 5, 10), (53204051, 2, 67),
                               (53204053, 8, 50), (458952808, 5, 88), (1245298227, 3, 281),
                               (306649136, 1, 1745), (306649135, 1, 1540), (790923346, 1, 1800),
                               (1092009490, 1, 1400), (36721495, 3, 620), (243861501, 3, 72),
                               (507577934, 3, 43), (54365881, 2, 190), (26518664, 2, 179)]:
        print(way)
        route(w[way], 54, (CAT, cycles, phase))
    for way, cycles in [(1083950392, 3), (1232328819, 6), (502386678, 1),
                        (180342420, 1), (258736911, 3), (164327642, 1)]:
        print(way)
        route(w[way], 34, (LAUNCH, cycles, way % PERIOD))
    out = b'HKM1' + struct.pack('<H', len(data)) + b''.join(data)
    tmp = Path('data/mobility.hk.tmp')
    tmp.write_bytes(out)
    tmp.replace('data/mobility.hk')
    print(len(data), 'vessels,', len(out), 'bytes')


if __name__ == '__main__':
    main()
