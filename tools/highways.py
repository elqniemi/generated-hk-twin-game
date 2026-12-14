"""Fit flyover joins and find pier sites against the shipped street surveys.

Run at the repo root after city.py and streetscape.py. This produces a small
overlay keyed by (OSM way, original distance), leaving ground roads, walking
links and the source survey untouched. All distances are metres.
"""
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
import math
import struct
import zlib

import numpy as np
import shapely as sh

from inspect_tile import all_tiles, pack


@dataclass(eq=False)
class Deck:
    uid: int
    phase: float
    width: float
    flags: int
    p: np.ndarray
    changed: bool = False
    seam: tuple = ()
    gain: tuple = ()

    def width_at(self, i):
        return self.width + (abs(self.gain[i]) if self.gain else 0.)

    def replace(self, points):
        self.p = np.asarray(points, dtype='f8').reshape(-1, 3)
        self.changed = True


def lengths(p):
    return np.r_[0, np.cumsum(np.linalg.norm(np.diff(p[:, :2], axis=0), axis=1))]


def unit(v):
    return v / max(1e-8, np.linalg.norm(v))


def normal(v):
    return np.array([-v[1], v[0]])


def grade(decks):
    # The Gloucester Road turn over the eastbound carriageway was fitted
    # to the surface underneath. Its two ways share a seam. Keep both ties
    # to ground and ease the grade into a single crest over the crossing.
    a, b = [decks[uid, 0.] for uid in (866755189, 866755188)]
    assert np.array_equal(a.p[-1], b.p[0])
    path = np.vstack([a.p, b.p[1:]])
    s = lengths(path)
    path[:, 2] += 5.85 * np.sin(np.pi * s / s[-1]) ** 1.25
    a.replace(path[:len(a.p)])
    b.replace(path[len(a.p)-1:])


def valid_edges(path, end, seam, widths):
    # Test the two mitered edges and the two ends of each trapezoid.
    # A short inner bend next to a wide lane must never turn inside out.
    along = np.diff(path[:,:2],axis=0)
    axis = along/np.linalg.norm(along,axis=1)[:,None]
    right = axis[:,::-1]*[-1.,1.]
    dot = (axis[1:]*axis[:-1]).sum(axis=1)
    if np.any(dot < .42):
        return False
    inner = (right[:-1]+right[1:])/(1+dot)[:,None]
    across = np.vstack([right[0],inner,right[-1]])
    across[end] = seam*np.sign(across[end]@seam)
    rim = across*(.5*widths[:,None])
    for edge in (along-np.diff(rim,axis=0),along+np.diff(rim,axis=0)):
        for normal in (across[:-1],across[1:]):
            if np.any(edge[:,0]*normal[:,1]-edge[:,1]*normal[:,0] < .11):
                return False
    return True


def joins(decks, taper=False):
    # A Y in the centreline graph is not a Y in the asphalt. Start the
    # full-width deck at the physical nose of the divider. Continue the
    # two branches only up to the lanes they actually meet.
    nodes = defaultdict(list)
    for way in decks.values():
        if not len(way.p):
            continue
        for end in (0, -1):
            nodes[tuple(way.p[end])].append((way, end))

    def branch(way, end):
        # A tile cut or OSM name change can precede the end of the gore.
        chain = []
        distance = 0.
        while not way.changed and distance < 55 and way not in chain:
            chain.append(way)
            p = way.p if end == 0 else way.p[::-1]
            distance += lengths(p)[-1]
            next_ways = nodes[tuple(p[-1])]
            if len(next_ways) != 2:
                break
            nxt, edge = next(x for x in next_ways if x != (way, -1-end))
            if edge != end or abs(way.width-nxt.width) > .02 or not nxt.flags & 16:
                break
            way = nxt
        return chain

    count = 0
    for node, links in sorted(nodes.items()):
        if len(links) != 3 or any(not way.flags & 16 or way.changed for way, _ in links):
            continue
        # Direction identifies the trunk even where the entry lane
        # ends and the two arms together are wider than the main road.
        (trunk, start), (a, end), (b, other) = sorted(links,
            key=lambda x: (sum(end == x[1] for _, end in links), -x[0].width))
        full = a.width+b.width
        extra = full-trunk.width
        if end != other or end == start:
            continue
        if not (2.65 <= extra <= 3.95 if taper else abs(extra) < .03):
            continue
        if (a.flags & 15)+(b.flags & 15) != (trunk.flags & 15)+int(taper):
            continue
        root = np.array(node)
        main = trunk.p if start == 0 else trunk.p[::-1]
        axis = unit(root[:2]-main[1, :2])
        arms = [branch(way, end) for way in (a, b)]
        if set(arms[0]) & set(arms[1]):
            continue
        paths = []
        for chain in arms:
            parts = [way.p if end == 0 else way.p[::-1] for way in chain]
            paths.append(np.vstack([root, *(part[1:] for part in parts)]))
        if min(unit(p[1,:2]-root[:2]) @ axis for p in paths) < .56:
            continue
        # The projection bisects the turn. Intersect both approaches with
        # successive planes perpendicular to this common section.
        axis = unit(axis + sum(unit(p[1,:2]-root[:2]) for p in paths))
        side = normal(axis)
        along = [(p[:,:2]-root[:2]) @ axis for p in paths]
        # A slip road can loop back after it clears the fork. Fit only
        # the outward stretch, retaining the rest of each loop untouched.
        for i,t in enumerate(along):
            back = np.flatnonzero(np.diff(t) < .1)
            if len(back):
                along[i] = t[:back[0]+1]
                paths[i] = paths[i][:len(along[i])]
        cut = None
        for distance in np.arange(2., min(49., *(t[-1]-1.8 for t in along)), .25):
            ends = np.array([[np.interp(distance, t, x) for x in p.T] for t,p in zip(along,paths)])
            separation = (ends[1,:2]-ends[0,:2]) @ side
            if abs(separation) >= .5*full:
                cut = distance
                break
        if cut is None or abs(ends[0,2]-ends[1,2]) > .78:
            continue
        # Reject steep or hairpin transitions. Never weld a crossing on
        # a different level merely because its projected footprint overlaps.
        mid = np.average(ends, axis=0, weights=[a.width,b.width])
        if abs(mid[2]-root[2]) > .19*cut or abs((mid[:2]-root[:2])@side) > .4*cut:
            continue
        side *= np.sign(separation)
        replacements = {}
        for chain, shift in zip(arms, (-.5*b.width, .5*a.width)):
            tip = mid.copy()
            tip[:2] += side * shift
            for way in chain:
                path = way.p if end == 0 else way.p[::-1]
                pos = (path[:,:2]-root[:2]) @ axis
                # Avoid leaving a sliver of bridge next to a tile seam.
                if not np.any(pos >= cut+1.6):
                    replacements[way] = []
                    continue
                rest = path[np.argmax(pos >= cut+1.6):]
                shortened = np.vstack([tip,rest])
                replacements[way] = shortened if end == 0 else shortened[::-1]
                break
        # A Hermite transition maintains both the original trunk heading
        # and a common normal where the three deck cross sections meet.
        points = []
        tangent = unit(root[:2]-main[1,:2])
        for t in np.linspace(0,1,max(3,math.ceil(cut/4)+1))[1:-1]:
            q = root + (mid-root)*t
            q[:2] = (root[:2] + (mid[:2]-root[:2])*t*t*(3-2*t)
                     + cut*(t*(1-t)**2*tangent - t*t*(1-t)*axis))
            points.append(q)
        joined = np.vstack([main[::-1], *points, mid])
        replacements[trunk] = joined[::-1] if start == 0 else joined
        if any(len(p) and np.any(np.abs(np.diff(p[:,2])) > .23*np.diff(lengths(p))) for p in replacements.values()):
            continue
        gain = ()
        if taper:
            # Add the lane on the smaller branch's side. Ease it in over
            # one approach length, extending into the trunk when needed.
            s = lengths(joined)
            if s[-1] < 13.5:
                continue
            t = np.maximum(0.,1.-(s[-1]-s)/min(27.,s[-1]))
            gain = extra*np.sign(separation)*(1 if start == -1 else -1)*t*t*(3.-2.*t)
            gain = tuple(gain if start == -1 else gain[::-1])
        def safe(way,p):
            if not len(p):
                return True
            widths = np.full(len(p),way.width)
            if way is trunk and gain:
                widths += np.abs(gain)
            return valid_edges(p,start if way is trunk else end,normal(axis),widths)
        if not all(safe(w,p) for w,p in replacements.items()):
            continue
        trunk.gain = gain
        for way, new in replacements.items():
            way.replace(new)
            if len(new):
                # Share the cross section, not just the centre point. A
                # tiny tangent segment would fold back the inside kerb.
                edge = start if way is trunk else end
                way.seam = (edge, *normal(axis))
        count += 1
    print(count, 'joined forks and merges', 'with a lane taper' if taper else 'with continuous lanes')


def carriageways():
    # Land is the first layer in each streetscape tile. Respect holes such
    # as medians and refuge islands when checking the whole column base.
    polygons = []
    with Path('data/streetscape.hk').open('rb') as f:
        n, = struct.unpack('<I', f.read(4))
        for x,z,pos,size,_ in struct.iter_unpack('<hhIII', f.read(n*16)):
            f.seek(pos)
            data = zlib.decompress(f.read(size))
            offset = 0
            while offset < len(data) and data[offset] == 1:
                _,kind,count = struct.unpack_from('<BBH', data, offset)
                offset += 4
                if kind in (1,2,10):
                    points = np.frombuffer(data,'<u2',count*2,offset).reshape(-1,2)
                    ends, = np.where(points[:,0] & 32768)
                    rings = np.split((points & 32767)*.02 + [x*160,z*160],ends[:-1]+1)
                    polygons.append(sh.Polygon(rings[0],rings[1:]))
                offset += 4*count
    return sh.STRtree(polygons)


def lamps():
    """Surveyed lamp coordinates, independent of tile loading order."""
    with Path('data/streetscape.hk').open('rb') as f:
        n, = struct.unpack('<I', f.read(4))
        for x,z,pos,size,_ in struct.iter_unpack('<hhIII', f.read(n*16)):
            f.seek(pos)
            data = zlib.decompress(f.read(size))
            offset = 0
            while offset < len(data):
                layer,_,a = struct.unpack_from('<BBH', data, offset)
                if layer < 32:
                    offset += 4 + 4*a + 2*(layer==16)
                    continue
                b, = struct.unpack_from('<H',data,offset+4)
                offset += 6
                if layer == 34:
                    yield x*16000+a*2, z*16000+b*2
                elif layer == 35:
                    size, = struct.unpack_from('<H',data,offset)
                    offset += 2+size
                elif layer in (32,33):
                    offset += 2
                elif layer == 37:
                    offset += 3


def lamp_clearance(elevated, flyovers, height):
    # A two-dimensional lamp record under a low flyover must not project
    # a bright fitting through the upper lane. Include the outreach arm.
    xy = np.array(list(lamps()))*.01
    assert len(xy) == 144995, "unexpected lamp survey"
    sites = sh.points(xy)
    floor = height(xy)
    headroom = np.full(len(xy), 6.3)
    left,right = elevated.query(sites, predicate='dwithin', distance=15)
    for i,j in zip(left,right):
        line = elevated.geometries[j]
        way = flyovers[j]
        if line.distance(sites[i]) > max(way.width_at(0),way.width_at(-1))*.5+2.18:
            continue
        level = np.interp(line.project(sites[i]), lengths(way.p), way.p[:,2])
        # Include the structural slab, raised paving and the crossfall.
        gap = level-floor[i]-1.32
        if gap < headroom[i]:
            headroom[i] = gap if gap > 3.65 else 0
    return b''.join(struct.pack('<iif',round(x*100),round(z*100),h)
                    for (x,z),h in zip(xy,headroom) if h < 6.3)


def landings(flyovers,height):
    # Store only the ends that meet grade, indexed by every pavement tile
    # touched. The street fragment owner can be a full tile away.
    tiles = defaultdict(bytearray)
    for way in flyovers:
        h = way.p[:,2]-height(way.p[:,:2])
        for j,(a,b,lo,hi) in enumerate(zip(way.p,way.p[1:],h,h[1:])):
            if min(lo,hi) > 1.65 or math.dist(a[:2],b[:2]) < .05:
                continue
            half = max(way.width_at(j),way.width_at(j+1))*.5
            first = np.floor((np.minimum(a,b)[:2]-half-2.)/160).astype(int)
            last = np.floor((np.maximum(a,b)[:2]+half+2.)/160).astype(int)
            for x in range(first[0],last[0]+1):
                for z in range(first[1],last[1]+1):
                    tiles[x,z] += struct.pack('<7f', *a[[0,2,1]], *b[[0,2,1]], half)
    return tiles


def compile_decks():
    decks = {}
    ground = []
    for _,rows in all_tiles('streets'):
        for kind,cls,flags,uid,w,phase,_,p,_ in rows:
            if kind != 2 or cls > 6 or flags & 64 or len(p) < 2:
                continue
            if flags & 32:
                decks[uid,phase] = Deck(uid,phase,w,flags,p[:,[0,2,1]].astype('f8'))
            elif cls <= 5:
                ground.append((sh.LineString(p[:,::2]),w*.5))
    grade(decks)
    joins(decks)
    joins(decks, taper=True)
    survey = carriageways()
    ground_tree = sh.STRtree([g for g,w in ground])
    flyovers = [way for way in decks.values() if len(way.p)]
    shapes = [sh.LineString(d.p[:,:2]) for d in flyovers]
    elevated = sh.STRtree(shapes)
    from profiles import ground as height

    def clear(way,point,across):
        half = min(3.12,max(way.width_at(0),way.width_at(-1))*.38)*.5
        a = across*half
        b = normal(across)*.785
        base = sh.Polygon(point[:2]+np.array([a+b,a-b,-a-b,-a+b]))
        if len(survey.query(base,predicate='dwithin',distance=.24)):
            return False
        for i in ground_tree.query(base,predicate='dwithin',distance=13):
            line,w = ground[i]
            if line.distance(base) < w+.12:
                return False
        # A pier descending from an upper bridge must not pierce a lower one.
        for i in elevated.query(base,predicate='dwithin',distance=13):
            other = flyovers[i]
            if other is way or shapes[i].distance(base) > .5*max(other.width_at(0),other.width_at(-1))+.16:
                continue
            y = np.interp(shapes[i].project(sh.Point(point[:2])),lengths(other.p),other.p[:,2])
            if y+1.2 < point[2]:
                return False
        return True

    payload = bytearray()
    moved = omitted = total = 0
    for way in sorted(decks.values(), key=lambda d:(d.uid,d.phase)):
        p = way.p
        s = lengths(p)
        piers = []
        for nominal in np.arange(27.-way.phase%27.,s[-1],27.):
            def site(t):
                j = np.searchsorted(s,t)
                d = p[j]-p[j-1]
                q = p[j-1]+d*((t-s[j-1])/(s[j]-s[j-1]))
                return q,normal(unit(d[:2]))
            q,r = site(nominal)
            if q[2]-height(q[None,:2])[0] < 2.31:
                continue
            total += 1
            for delta in [0, *[sign*i for i in range(1,11) for sign in (-1,1)]]:
                t = nominal+delta
                if t < .1 or t > s[-1]-.1 or (piers and t-piers[-1]<12):
                    continue
                q,r = site(t)
                if clear(way,q,r) and q[2]-height(q[None,:2])[0] >= 2.31:
                    piers.append(t)
                    moved += int(delta!=0)
                    break
            else:
                omitted += 1
        n = len(p) if way.changed else -1
        payload += struct.pack('<IfhB',way.uid,way.phase,n,len(piers))
        if n>0:
            payload += p[:,[0,2,1]].astype('<f4').tobytes()
        payload += np.asarray(piers,dtype='<f4').tobytes()
    print(total,'pier sites,',moved,'relocated,',omitted,'over open spans')
    lights = lamp_clearance(elevated, flyovers, height)
    print(len(lights)//12, 'underpass light clearances')
    tiles = landings(flyovers,height)
    tiles[1000,0] = payload
    tiles[1000,1] = lights
    tiles[1000,2] = b''.join(struct.pack('<Ifbff',w.uid,w.phase,*w.seam)
                          for w in flyovers if w.seam)
    tiles[1000,3] = b''.join(struct.pack('<If',w.uid,w.phase) + np.asarray(w.gain,'<f4').tobytes()
                          for w in flyovers if w.gain)
    pack('data/highways.hk',tiles)


if __name__ == '__main__':
    compile_decks()
