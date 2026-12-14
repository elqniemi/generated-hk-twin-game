"""Fit tram and Light Rail tracks, their supports and OSM footbridges.

Run from the root after city.py and streetscape.py. Source ways are split into
culled fragments. Fit the original joins together before exporting any piece.
Distances are metres. This tool uses X,Z,Y internally and writes game XYZ.
"""
from dataclasses import dataclass
import struct
import zlib

import numpy as np
from scipy import sparse
import shapely as sh

from highways import carriageways, lengths, normal, unit
from inspect_tile import all_tiles, pack
from profiles import bounds, ground


def track_heights():
    """Return each rendered rail path, keyed by source way and phase, for highways.py."""
    with open('data/rail_profiles.hk','rb') as f:
        n, = struct.unpack('<I',f.read(4))
        for x,z,pos,size,_ in struct.iter_unpack('<hhIII',f.read(16*n)):
            if (x,z)==(1000,1):
                f.seek(pos)
                data = zlib.decompress(f.read(size))
                break
        else:
            raise ValueError('Missing rail paths')
    paths = {}
    offset = 0
    while offset < len(data):
        uid,phase,count,piers,masts = struct.unpack_from('<IfHBB',data,offset)
        p = np.frombuffer(data,'<f4',count*3,offset+12).reshape(-1,3)
        paths[uid,phase] = p[:,[0,2,1]].astype('f8')
        offset += 12+count*12+(count-1)+4*(piers+masts)
    return paths


@dataclass
class Way:
    uid: int
    phase: float
    kind: int
    width: float
    bridge: bool
    p: np.ndarray

    @property
    def shape(self):
        return sh.LineString(self.p[:, :2])


def read():
    rails, walks, roads = [], [], []
    for _, rows in all_tiles('streets'):
        for k, kind, flags, uid, w, phase, _, p, _ in rows:
            if len(p) < 2:
                continue
            if k == 3 and kind <= 2:
                rails.append(Way(uid, phase, kind, 0, bool(flags), p[:, [0,2,1]].astype('f8')))
            elif k == 2 and flags & 96 == 32 and kind > 6:
                assert flags & 2048
                walks.append(Way(uid, phase, kind, w, True, p[:, [0,2,1]].astype('f8')))
            elif k == 2 and not flags & 96 and kind <= 6:
                roads.append(Way(uid, phase, kind, w, False, p[:, [0,2,1]].astype('f8')))
    return rails, walks, roads


class Graph:
    """A shared position in the source is a joint. A crossing in plan is not."""
    def __init__(self, ways, sample=False):
        points, paths = {}, []
        for way in ways:
            if sample:
                # Match original vertices, even when the preceding fragment
                # ends on a sharp bend. Keep enough samples for a grade break.
                p = way.p
                segments = np.maximum(1, np.ceil(np.diff(lengths(p))/2.4).astype(int))
                way.p = np.vstack([np.linspace(a, b, n, endpoint=False)
                                   for a,b,n in zip(p,p[1:],segments)]+[p[-1:]])
            paths.append(np.array([points.setdefault(tuple(p),len(points)) for p in way.p]))
        self.paths = paths
        self.p = np.array(list(points))
        self.xy = self.p[:,:2]
        self.ground = ground(self.xy)
        self.n = len(self.p)
        edges = np.vstack([np.column_stack([a[1:],a[:-1]]) for a in paths])
        edges = np.unique(np.sort(edges,axis=1),axis=0)
        self.a, self.b = edges[edges[:,0]!=edges[:,1]].T
        self.run = np.linalg.norm(self.xy[self.a]-self.xy[self.b],axis=1)
        w = 1/np.maximum(self.run,.05)
        links = sparse.csr_matrix((w,(self.a,self.b)),shape=(self.n,self.n))
        self.adjacent = links+links.T
        self.weight = np.maximum(.00001,self.adjacent.sum(axis=1).A1)

    def smooth(self, value, steps):
        for _ in range(steps):
            value = .5*(value+(self.adjacent@value)/self.weight)
        return value

    def propagate(self, slope):
        return bounds(self.a,self.b,slope,self.n)


class Corridors:
    def __init__(self, ways):
        self.shapes = np.array([w.shape for w in ways])
        self.widths = np.array([w.width*.5 for w in ways])
        self.tree = sh.STRtree(self.shapes)

    def near(self, points, extra):
        i,j = self.tree.query(points,predicate='dwithin',distance=self.widths.max()+extra)
        close = sh.distance(points[i],self.shapes[j]) <= self.widths[j]+extra
        return i[close],j[close]

    def occupied(self, site, margin):
        return bool(len(self.near(np.array([site]),margin)[0]))


def fit_tracks(rails, roads, pavement):
    g = Graph(rails,sample=True)
    light, bridge = np.zeros((2,g.n),bool)
    for way,ids in zip(rails,g.paths):
        light[ids] = way.kind==2
        if way.bridge:
            bridge[ids] = True
    grade = np.where(light[g.a],.064,.078)
    envelope = g.propagate(g.run*grade)
    points = sh.points(g.xy)
    on_road = np.zeros(g.n,bool)
    on_road[roads.near(points,1.55)[0]] = True
    on_road[pavement.query(points,predicate='dwithin',distance=.75)[0]] = True

    # Short crossings over a nullah share the level of the streets at both
    # ends, e.g. Castle Peak Road in Yuen Long. A bridge tag on a short
    # fragment of a long viaduct still belongs to the elevated component.
    elevated = bridge.copy()
    _,parts = sparse.csgraph.connected_components(g.adjacent[bridge][:,bridge],directed=False)
    edge = bridge[g.a] & bridge[g.b]
    length = np.bincount(g.a[edge],weights=g.run[edge],minlength=g.n)
    span = np.bincount(parts,weights=length[bridge])
    elevated[bridge] = span[parts] >= 60
    # A level crossing is paved around the rail head. The higher, exposed
    # sleepers only appear on reserved track.
    crossing = light & ~elevated & on_road
    base = g.ground+np.where(light & ~crossing,.21,.103)
    minimum = base.copy()
    for way,ids in zip(rails,g.paths):
        if not way.bridge or not elevated[ids].any():
            continue
        # Include the rail deck section to both edges of the lower carriageway.
        # Test all five strips of terrain below the slab on a crossfall.
        d = np.gradient(way.p[:,:2],axis=0)
        across = d[:,::-1]*[-1,1]/np.maximum(.001,np.linalg.norm(d,axis=1)[:,None])
        sites = g.xy[ids,None,:]+across[:,None,:]*np.linspace(-1.6,1.6,5)[None,:,None]
        high = ground(sites.reshape(-1,2)).reshape(-1,5).max(axis=1)
        below = on_road[ids]
        np.maximum.at(minimum,ids[below],high[below]+5.68)
    preferred = g.smooth(base+5.4*elevated, 28)
    # Anchor the at-grade streets at either end of a bridge. A short ramp
    # may require some rise before the abutment to clear the road below.
    ceiling = envelope(np.where(crossing,base,np.inf))
    target = np.where(elevated,np.minimum(preferred,ceiling),base)
    height = -envelope(-np.maximum(target,minimum))

    # A viaduct can also pass over another rail line. Reserve the pantograph
    # and contact wire, as well as the concrete section of the upper span.
    hi,lo = np.flatnonzero(elevated),np.flatnonzero(~elevated)
    i,j = sh.STRtree(points[lo]).query(points[hi],predicate='dwithin',distance=4.2)
    u,v = hi[i],lo[j]
    different = height[u]-height[v] > 3.65
    np.maximum.at(minimum,u[different],height[v[different]]+6.85)
    height = -envelope(-np.maximum(minimum,height))

    # A shallow default gradient can carry a hillside across a level
    # crossing. Use the steeper permitted approach only as far as necessary
    # to meet the street, without moving a grade-separated bridge below
    # its minimum clearance or pushing track into the terrain.
    steep = on_road & ~elevated & (height>base+.14)
    approach = g.propagate(g.run*.0875)
    street = approach(np.where(steep,base,np.inf))
    height = -approach(-np.maximum(minimum,np.minimum(height,street)))
    assert np.isfinite(height).all()
    for way,ids in zip(rails,g.paths):
        way.p[:,2] = height[ids]
    return [crossing[ids] for ids in g.paths]


def position(way,chain,s):
    j = max(1,np.searchsorted(chain,s))
    a,b = way.p[j-1:j+1]
    return a+(b-a)*((s-chain[j-1])/(chain[j]-chain[j-1])),normal(unit((b-a)[:2]))


def track_data(rails, crossings, roads, pavement):
    tracks = Corridors(rails)
    payload = bytearray()
    for way,cover in zip(rails,crossings):
        chain = lengths(way.p)
        piers, masts = [], []
        for pitch,sites in ((24,piers),(31,masts)):
            if way.kind!=2:
                continue
            for mark in np.arange(pitch-way.phase%pitch,chain[-1],pitch):
                mast = sites is masts
                # A pole beside a turnout can lie on the adjacent track. Try
                # the other side or a nearby site before leaving a span open.
                for shift in [0,*[a*i for i in range(1,9) for a in (-1,1)]]:
                    s = mark+shift
                    if s<.01 or s>chain[-1] or (sites and s-abs(sites[-1])<pitch*.5):
                        continue
                    p,r = position(way,chain,s)
                    base = ground(p[None,:2])[0]
                    if not mast and p[2]-base < 2.42:
                        break
                    if mast and p[2]-base<2.5:
                        j = np.searchsorted(chain,s)
                        if cover[j-1] or cover[j] or len(pavement.query(
                                sh.Point(p[:2]),predicate='dwithin',distance=2.2)):
                            continue
                    for side in ((1,-1) if mast else (0,)):
                        q = sh.Point(p[:2]+r*(1.72*side))
                        margin = .31 if mast else .78
                        if (not mast or p[2]-base < 2.5) and (
                                roads.occupied(q,margin) or len(pavement.query(q,predicate='dwithin',distance=margin))):
                            continue
                        if mast:
                            if len(tracks.tree.query(q,predicate='dwithin',distance=1.58)):
                                continue
                        else:
                            if any(not rails[i].bridge for i in tracks.tree.query(q,predicate='dwithin',distance=2.24)):
                                continue
                        sites.append(s*(side or 1))
                        break
                    else:
                        continue
                    break
        payload += struct.pack('<IfHBB',way.uid,way.phase,len(way.p),len(piers),len(masts))
        payload += way.p[:,[0,2,1]].astype('<f4').tobytes()
        flags = (cover[:-1] | cover[1:]).astype('u1') | (2 if way.kind==2 else 0)
        payload += flags.tobytes()
        payload += np.array(piers+masts,dtype='<f4').tobytes()
    return payload


def walk_data(walks, rails, roads, pavement):
    # This layer complements the public stair and passage survey. It includes
    # OSM-only pedestrian and cycle bridges, often just a single short span.
    tracks = Corridors(rails)
    original = [way.p for way in walks]
    g = Graph(walks,sample=True)
    level = g.p[:,2]
    tied = (np.diff(g.adjacent.indptr)==1) & (abs(level-g.ground)<.045)
    want, limit = level.copy(), np.full(g.n,np.inf)
    limit[tied] = level[tied]
    grade = np.maximum(abs(level[g.a]-level[g.b]),.6*g.run)
    allowed = g.propagate(grade)
    ceiling = allowed(limit)
    open_edges,intersections = [],[]
    nearest = np.full(g.n,np.inf)
    for way,ids in zip(walks,g.paths):
        shape = way.shape
        cuts = np.zeros(len(ids)-1,bool)
        edges = sh.linestrings(np.stack([way.p[:-1,:2],way.p[1:,:2]],axis=1))
        open_edges.append(cuts)
        def local(line,radius):
            near = sh.dwithin(edges,line,radius)
            index = ids[np.r_[near,False] | np.r_[False,near]]
            return near,index
        for i in tracks.tree.query(shape,predicate='intersects'):
            rail = rails[i]
            line = tracks.shapes[i]
            # At Pui To and Chung Fu the pedestrian route shares explicit
            # crossing vertices with elevated tracks. Preserve that level.
            shared = not set(map(tuple,way.p[:,:2])).isdisjoint(map(tuple,rail.p[:,:2]))
            near,idx = local(line,way.width*.5+1.67)
            at = sh.line_locate_point(line,sh.points(g.xy[idx]))
            y = np.interp(at,lengths(rail.p),rail.p[:,2])
            if shared:
                gap = sh.distance(sh.points(g.xy[idx]),line)
                use = gap<nearest[idx]
                ix = idx[use]
                nearest[ix] = gap[use]
                want[ix] = limit[ix] = y[use]-.11
                cuts |= near
            elif (level[idx]-g.ground[idx]).max()<.8 and (ceiling[idx]<y+6.6).any():
                # A shallow sidewalk over a depot siding has a ground tie
                # inside the crossing. Open its edges instead of a steep hump.
                want[idx] = limit[idx] = g.ground[idx]
                cuts |= near
            else:
                np.maximum.at(want,idx,y+6.78)
        for i in roads.tree.query(shape,predicate='crosses'):
            line = roads.shapes[i]
            near,idx = local(line,roads.widths[i]+way.width*.5)
            intersections.append((cuts,near,idx))
    # A bridge crossing a street near an abutment may actually end on that
    # street. Avoid an impossible ramp in the carriageway. Seat the terminal
    # apron on the pavement and open the railings around the junction. Any
    # approach to the same fixed landing must respect the new grade limit.
    while True:
        ceiling = allowed(limit)
        remain = []
        for cuts,near,idx in intersections:
            if ((ceiling[idx]-g.ground[idx]).min()<5.25 or
                    (level[idx]-g.ground[idx]).max()<.7):
                if (want[idx]>level[idx]+4.).any():
                    continue
                want[idx] = limit[idx] = g.ground[idx]
                cuts |= near
            else:
                remain.append((cuts,near,idx))
        if len(remain)==len(intersections):
            break
        intersections = remain
    for _,_,idx in intersections:
        np.maximum.at(want,idx,g.ground[idx]+5.32)
    # Keep a shallow ramp where possible and a stair-like grade at short
    # approaches. A footway crossing the track at grade is a fixed tie too.
    gradual = g.propagate(np.maximum(abs(level[g.a]-level[g.b]),.265*g.run))
    desired = np.minimum(want,ceiling)
    height = np.minimum(ceiling,-gradual(-desired))
    height = np.clip(g.smooth(height-level,3)+level,desired,ceiling)
    height = -allowed(-height)
    assert np.isfinite(height).all()
    height[abs(height-level)<.005] = level[abs(height-level)<.005]

    plans, openings = bytearray(),bytearray()
    moved = omitted = 0
    for way,ids,before,cuts in zip(walks,g.paths,original,open_edges):
        changed = np.any(height[ids]!=level[ids]) or np.any(cuts)
        if changed:
            way.p[:,2] = height[ids]
        else:
            way.p = before
        if cuts.any():
            openings += struct.pack('<IfH',way.uid,way.phase,len(cuts))+cuts.astype('u1').tobytes()
        chain = lengths(way.p)
        piers = []
        for mark in np.arange(18-way.phase%18,chain[-1],18.):
            for shift in [0,*[a*i for i in range(1,8) for a in (-1,1)]]:
                s = mark+shift
                if s<.01 or s>chain[-1] or (piers and s-piers[-1]<9):
                    continue
                q,_ = position(way,chain,s)
                if q[2]-ground(q[None,:2])[0]<1.91:
                    if not shift:
                        break
                    continue
                site = sh.Point(q[:2])
                if (roads.occupied(site,.86) or len(pavement.query(site,predicate='dwithin',distance=.86))
                        or len(tracks.tree.query(site,predicate='dwithin',distance=2.3))):
                    continue
                piers.append(s)
                if shift:
                    moved += 1
                    changed = True
                break
            else:
                omitted += 1
                changed = True
        if changed:
            plans += struct.pack('<IfhB',way.uid,way.phase,len(way.p),len(piers))
            plans += way.p[:,[0,2,1]].astype('<f4').tobytes()
            plans += np.asarray(piers,dtype='<f4').tobytes()
    print('Pedestrian decks:',np.sum(height>level+.005),'samples raised,',moved,'piers moved,',
          omitted,'piers over open spans')
    return plans,openings


def compile_profiles():
    rails,walks,streets = read()
    roads = Corridors(streets)
    pavement = carriageways()
    crossings = fit_tracks(rails,roads,pavement)
    print(len(rails),'rail spans,',sum(c.sum() for c in crossings),'street samples')
    plans,openings = walk_data(walks,rails,roads,pavement)
    paths = track_data(rails,crossings,roads,pavement)
    pack('data/rail_profiles.hk',{(1000,0):plans,(1000,1):paths,(1000,2):openings})


if __name__=='__main__':
    compile_profiles()
