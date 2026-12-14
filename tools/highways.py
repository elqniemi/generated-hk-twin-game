"""Fit flyover joins and find pier sites against the shipped street surveys.

Run at the repo root after the street, structure, block and rail profile
surveys. The overlay is keyed by (OSM way, original distance). It includes
split approaches, deck elevations and shared edge geometry. Units are metres.
"""
from collections import defaultdict, Counter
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
    joint: tuple = ()
    gain: tuple = ()
    cls: int = 0

    def width_at(self, i):
        return self.width + (abs(self.gain[i]) if self.gain else 0.)

    def replace(self, points):
        self.p = np.asarray(points, dtype='f8').reshape(-1, 3)
        self.changed = True

    def graph_nodes(self):
        # A fitted fork has three different centre points along its common
        # cross section. Keep its three arms connected for every graph pass.
        keys = list(map(tuple, self.p))
        if self.seam:
            keys[self.seam[0]] = self.joint
        return keys


def lengths(p):
    return np.r_[0, np.cumsum(np.linalg.norm(np.diff(p[:, :2], axis=0), axis=1))]


def unit(v):
    return v / max(1e-8, np.linalg.norm(v))


def normal(v):
    return np.array([-v[1], v[0]])


def approaches(roads, decks, seeds, height):
    """Continue short bridge tags onto their own road, up to actual junctions."""
    from heapq import heappop, heappush
    # Junctions can fall inside an OSM way. Follow the actual road
    # distance in either direction, without treating a chord crossing as
    # a turn. Stop as soon as the approach can return to ground level.
    neighbours = defaultdict(list)
    arms = roads+decks
    for i,way in enumerate(arms):
        for j,p in enumerate(way.p):
            neighbours[tuple(p[:2])].append((i,j))
    queue = [(0.,p) for p in sorted(seeds)]
    visited = set()
    settled = set()
    while queue:
        distance,node = heappop(queue)
        if distance >= 155:
            break
        if node in settled:
            continue
        settled.add(node)
        for i,j in neighbours.get(node,()):
            if i<len(roads):
                visited.add(i)
            p = arms[i].p
            for k in (j-1,j+1):
                if 0<=k<len(p):
                    end = tuple(p[k,:2])
                    if end not in settled:
                        heappush(queue,(distance+math.dist(node,end),end))
    for i in sorted(visited):
        way = roads[i]
        p = sh.get_coordinates(sh.segmentize(sh.LineString(way.p[:,:2]),5.))
        way.p = np.column_stack((p,height(p)))
    return [roads[i] for i in sorted(visited)]


def bridge_layers():
    """OSM layers order a multi-level interchange even where the DEM is flat."""
    import osmium
    layers = {}
    ways = osmium.FileProcessor('raw/hong-kong-latest.osm.pbf',osmium.osm.WAY)
    for way in ways.with_filter(osmium.filter.KeyFilter('layer')):
        if 'highway' in way.tags:
            try:
                layers[way.id] = int(way.tags.get('layer','0'))
            except ValueError:
                continue
    return layers


def low_roofs():
    # A viaduct sometimes passes over a short shed, including where the
    # building survey extends under a single lane. Preserve the buildings.
    roofs, polygons = [], []
    for _,rows in all_tiles('blocks'):
        for _,_,_,_,base,top,_,p,_ in rows:
            if len(p)>=3 and top-base<=11.:
                roofs.append(top)
                polygons.append(sh.Polygon(p[:,::2]))
    return sh.STRtree(polygons),np.asarray(roofs)


def fork_ties(ways, paths, xyz, original):
    """Keep the adjoining lanes level until their edges physically diverge.

    A ground junction lifted onto a new approach can have several arms,
    unequal lane counts or two-way traffic. A common elevation at the
    centre node still allows one branch to form a step across the other.
    Follow the two arms out over fragment boundaries, pairing transverse
    sections only while their widths overlap.
    """
    from itertools import combinations
    links = defaultdict(list)
    for i,ids in enumerate(paths):
        for a,b in zip(ids,ids[1:]):
            if a!=b:
                links[a].append((b,i))
                links[b].append((a,i))

    def arm(root,node):
        chain = []
        prev = root
        run = 0.
        while run<48:
            run += math.dist(xyz[prev,:2],xyz[node,:2])
            chain.append((run,node))
            if len(links[node])!=2 or node==root:
                break
            u,v = links[node]
            prev,node = node, (u if u[0]!=prev else v)[0]
        return chain

    left,right,budget = [],[],[]
    for root,arms in links.items():
        if len(arms)<3:
            continue
        for (a,i),(b,j) in combinations(arms,2):
            if a==b or max(i,j)<original or ways[i].seam or ways[j].seam:
                continue
            axis = [unit(xyz[k,:2]-xyz[root,:2]) for k in (a,b)]
            if axis[0]@axis[1]<.35:
                continue
            reach = (ways[i].width+ways[j].width)*.5
            first,second = arm(root,a),arm(root,b)
            for s,u in first:
                for t,v in second:
                    if abs(s-t)>3.6 or u==v:
                        continue
                    d = math.dist(xyz[u,:2],xyz[v,:2])
                    if d>math.hypot(reach+.4,s-t):
                        continue
                    left.append(u)
                    right.append(v)
                    # Allow for differences in distance along each arm,
                    # and a small crossfall across the common asphalt.
                    budget.append(.025+.011*d+.09*abs(s-t))
    return np.array(left,int),np.array(right,int),np.array(budget)


def fit_clearance(flyovers, roads, ground_tree, rail_tree, rail_level, height, layers, ramps=None, buildings=None):
    """Constrain crossing decks, keeping fixed streets and forks watertight."""
    from profiles import bounds
    from scipy import sparse
    original = len(flyovers)
    ramps = ramps or []
    flyovers = flyovers+ramps
    shapes = [sh.LineString(d.p[:,:2]) for d in flyovers]
    # All surface streets count here, including service roads and
    # junctions inside a way. Only through arms can lengthen a climb.
    on_grade = Counter()
    for way in roads:
        on_grade.update(map(tuple,way.p[:,:2]))
        on_grade.update(map(tuple,way.p[1:-1,:2]))
    ties = {tuple(p[:2]):p[2] for way in flyovers[:original] for p in way.p
            if tuple(p[:2]) in on_grade}
    for way in ramps:
        for p in way.p:
            p[2] = ties.get(tuple(p[:2]),p[2])
    # A vertex on an adjoining fragment must get exactly the same new height.
    nodes = {}
    paths = []
    for way in flyovers:
        paths.append(np.array([nodes.setdefault(k, len(nodes)) for k in way.graph_nodes()]))
    xyz = np.array(list(nodes))
    level = xyz[:, 2]
    edges = np.vstack([np.column_stack([p[1:],p[:-1]]) for p in paths])
    # Length comes from each actual lane, not the lateral jump to a fork key.
    length = np.concatenate([np.diff(lengths(w.p)) for w in flyovers])
    pairs, inverse = np.unique(np.sort(edges,axis=1),axis=0,return_inverse=True)
    left, right = pairs.T
    run = np.full(len(pairs),np.inf)
    np.minimum.at(run,inverse.ravel(),np.maximum(.01,length))
    # Fit long approaches at 8.1% where possible. Short uphill streets
    # and parking ramps may need their steeper existing grade envelope.
    slope = np.array([(.205 if w.cls==6 else .17 if w.cls>=3 or w.flags&128 else .135)
                      for w in flyovers])
    grade = np.full(len(pairs),np.inf)
    np.minimum.at(grade,inverse.ravel(),np.repeat(slope,[len(p)-1 for p in paths]))
    cost = np.maximum(grade*run, abs(level[left]-level[right]))
    envelope = bounds(left,right,cost,len(level))
    limits = level+20.
    degree = np.bincount(edges.ravel(),minlength=len(level))
    retained = on_grade.copy()
    for way in ramps:
        retained.subtract(map(tuple,way.p[:,:2]))
        retained.subtract(map(tuple,way.p[1:-1,:2]))
    ends = np.fromiter((retained[k[:2]]>0 or
                        (k[:2] in on_grade and (degree[i]==1 or degree[i]>4))
                        for k,i in nodes.items()),dtype=bool)
    limits[ends] = level[ends]
    want = level.copy()

    # Start with true crossings, not every parallel slip road within a lane
    # width. Include the whole width of both carriageways around each one.
    # A crossing at a tile cut is an intersection of endpoints. Exclude
    # actual landings by the common survey node, not by the fragment end.
    road, lower = ground_tree.query(shapes[:original], predicate='intersects')
    count = 0
    rail, track = rail_tree.query(shapes[:original], predicate='intersects')
    def overlap(i,line,half):
        way = flyovers[i]
        p = way.p
        radius = half+max(way.width_at(0),way.width_at(-1))*.5
        spans = sh.linestrings(np.stack([p[:-1,:2],p[1:,:2]],axis=1))
        touching, = np.where(sh.dwithin(spans,line,radius))
        return np.unique(np.r_[touching,touching+1])

    def require(i,line,half,gap):
        way = flyovers[i]
        p = way.p
        points = overlap(i,line,half)
        ids = paths[i][points]
        # Include the 71 cm slab, street finish and some margin above the
        # tallest vehicles. The road surface can slope across a wide deck.
        across = np.gradient(p[:,:2],axis=0)[points,::-1]*[-1,1]
        across /= np.maximum(1e-6,np.linalg.norm(across,axis=1))[:,None]
        across *= np.array([way.width_at(k)*.5 for k in points])[:,None]
        probes = p[points,None,:2]+across[:,None,:]*np.linspace(-1,1,5)[None,:,None]
        flat = probes.reshape(-1,2)
        floor = height(flat).reshape(-1,5).max(axis=1)
        # A long span may first touch the street halfway along a
        # segment. Avoid demanding full clearance over the uphill
        # bank at the *opposite* end. Keep the whole lane width and
        # allow the approach to descend outside the crossing.
        margin = sh.distance(line,sh.points(flat)).reshape(-1,5).min(axis=1)-half-.35
        bank = (margin>3.) & (abs(p[points,2]-height(p[points,:2]))<.15)
        if np.any(bank) and np.any(margin<=0):
            # For sparse deck segments find the grade at the last
            # actual overlap instead of using a high abutment.
            nearest = sh.get_coordinates(sh.line_interpolate_point(
                line,sh.line_locate_point(line,sh.points(flat))))
            v = flat-nearest
            shoulder = nearest + v*np.minimum(1.,(half+.35)/np.maximum(.001,np.linalg.norm(v,axis=1)))[:,None]
            road = height(shoulder).reshape(-1,5).max(axis=1)
            outside = bank & (floor-road>.7)
            floor[outside] = np.minimum(floor,road-.16*margin)[outside]
        np.maximum.at(want,ids,floor+gap)

    for i,j in zip(road,lower):
        if set(map(tuple,flyovers[i].p[:,:2])).isdisjoint(map(tuple,roads[j].p[:,:2])):
            require(i,ground_tree.geometries[j],roads[j].width*.5,6.)
            count += 1
    # Parallel streets can pass underneath the outer lane of a viaduct
    # without intersecting its centreline. Use the actual occupied width
    # and keep the existing centre-line landing at a shared junction.
    widths = [.5*max(w.width_at(0),w.width_at(-1)) for w in flyovers[:original]]
    adjacent = []
    for i,j in zip(*ground_tree.query(shapes[:original],predicate='dwithin',
                                      distance=np.asarray(widths)+.82)):
        deck,street = flyovers[i],roads[j]
        if street.cls==6 or deck.cls==6 or deck.uid==street.uid:
            continue
        line = ground_tree.geometries[j]
        if shapes[i].intersects(line):
            continue
        p = deck.p
        reach = widths[i]+.82
        points = overlap(i,line,.82)
        ids = paths[i][points]
        rise = p[points,2]-height(p[points,:2])
        separate_lane = rise>2.65
        sites = sh.points(p[points,:2])
        target = sh.get_coordinates(sh.line_interpolate_point(line,sh.line_locate_point(line,sites)))
        nearby = sh.distance(line,sites)<reach+1.
        floor = height(target)
        active = separate_lane & nearby
        np.maximum.at(want,ids[active],floor[active]+6.)
        if ramps and layers.get(deck.uid,0)>layers.get(street.uid,0):
            adjacent.append((j,ids[nearby],target[nearby],floor[nearby]))

    # A newly elevated approach can itself cross another street. Respect
    # explicit layers on covered drives and bus terminals. Two ordinary
    # surface roads without an ordering still meet at street level.
    for k,j in zip(*ground_tree.query(np.asarray(shapes[original:],dtype=object),predicate='crosses')):
        i = k+original
        upper,lower_road = flyovers[i],roads[j]
        if upper.uid==lower_road.uid or not set(map(tuple,upper.p[:,:2])).isdisjoint(map(tuple,lower_road.p[:,:2])):
            continue
        a = layers.get(upper.uid,0)
        b = layers.get(lower_road.uid,0)
        line = ground_tree.geometries[j]
        if a>b:
            require(i,line,lower_road.width*.5,6.)
        elif a==b:
            ids = paths[i][overlap(i,line,lower_road.width*.5)]
            limits[ids] = level[ids]
    for i,j in zip(rail,track):
        line = rail_tree.geometries[j]
        p = rail_level[j]
        points = overlap(i,line,1.8)
        along = sh.line_locate_point(line,sh.points(flyovers[i].p[points,:2]))
        above = np.interp(along,lengths(p),p[:,2])
        np.maximum.at(want,paths[i][points],above+7.25)

    if buildings is None:
        buildings = low_roofs()
    blocks,roof = buildings
    for i,j in zip(*blocks.query(shapes[:original],predicate='dwithin',distance=widths)):
        if flyovers[i].cls==6:
            continue
        points = overlap(i,blocks.geometries[j],0.)
        ids = paths[i][points]
        # A low roof close to the fitted upper surface needs the same
        # deck thickness as a road below. Ignore entrances through or
        # beneath buildings and the ground-level ends of an approach.
        p = flyovers[i].p[points,:2]
        high = want[ids]-height(p)>1.1
        if np.any(high & (want[ids]>roof[j]-2.)):
            np.maximum.at(want,ids[high],roof[j]+1.32)

    # For two independently moving decks the constraint is relative,
    # including a ramp that itself passes below an existing flyover.
    elevated = sh.STRtree(shapes)
    top, bottom = [], []
    for i,j in zip(*elevated.query(shapes,predicate='intersects')):
        if j<=i or not set(paths[i]).isdisjoint(paths[j]):
            continue
        if j<original or i>=original:
            a = layers.get(flyovers[i].uid,0)
            b = layers.get(flyovers[j].uid,0)
            if a==b:
                continue
            if a<b:
                i,j = j,i
        hi = paths[i][overlap(i,shapes[j],.5*flyovers[j].width)]
        lo = paths[j][overlap(j,shapes[i],.5*flyovers[i].width)]
        top.extend(np.repeat(hi,len(lo)))
        bottom.extend(np.tile(lo,len(hi)))
    top,bottom = np.asarray(top,int),np.asarray(bottom,int)

    # Propagate the available rise from each landing and the required rise
    # from each crossing in opposite directions along the deck graph. Only
    # lift as far as the nearest fixed tie permits. Round the transitions by
    # averaging the correction, retaining the original surveyed camber.
    u,v,slack = np.array([],int),np.array([],int),np.array([])
    def separate(base, ceiling):
        floor = np.minimum(base,ceiling)
        for _ in range(8):
            raised = floor.copy()
            np.maximum.at(raised,top,floor[bottom]+6.)
            np.maximum.at(raised,u,floor[v]-slack)
            np.maximum.at(raised,v,floor[u]-slack)
            raised = np.minimum(-envelope(-raised),ceiling)
            if np.max(raised-floor)<.001:
                break
            floor = raised
        return raised

    minimum = separate(want,level+20.)
    available = envelope(limits)

    def overhead(i, other, profile, width, flags):
        # A covered footbridge needs room for its roof below a road or
        # for a tall vehicle below its floor. Where the walkway already
        # lies within a storey of grade, pass over its roof instead.
        way = flyovers[i]
        points = overlap(i,other,width)
        ids = paths[i][points]
        p = way.p[points,:2]
        along = sh.line_locate_point(other,sh.points(p))
        above = np.interp(along,lengths(profile),profile[:,2])
        need = minimum[ids]
        clear_under = np.min(above-need)
        over = np.median(above-level[ids])<0
        # Both ends open at grade can describe a shared street crossing.
        # A high shopping podium can also leave insufficient room for a
        # road over its roof. Keep the existing vertical order there.
        rise = above-level[ids]
        shared = flags&48==48 and np.max(np.abs(rise))<1.3
        high = bool(ramps) and np.min(rise)>6 and np.min(available[ids]-above)<3.
        climbing = np.max(need-level[ids])>.05
        if not shared and not high and ((i<original and over) or (climbing and clear_under<5.4)):
            np.maximum.at(want,ids,above+(4.25 if flags&8 else 3.25))
        else:
            np.minimum.at(limits,ids,np.maximum(level[ids],above-(5.05 if high else 5.9)))

    for _,rows in all_tiles('structures'):
        for _,cls,flags,uid,_,_,_,p,_ in rows:
            if flags&7!=2 or cls==10 or len(p)<2:
                continue
            line = sh.LineString(p[:,::2])
            for i in elevated.query(line,predicate='crosses'):
                overhead(i,line,p[:,[0,2,1]],2.3,flags)

    if not ramps:
        # Activate optional approach spans only where even the steepest
        # admissible grade would still leave an obstructed crossing.
        approach = bounds(left,right,np.maximum(.13*run,abs(level[left]-level[right])),len(level))
        extra = -approach(-separate(want,level+20.))-level
        seeds = {k[:2] for k,i in nodes.items() if ends[i] and extra[i]>.18}
        extension = approaches(roads,flyovers,seeds,height)
        if extension:
            return fit_clearance(flyovers,roads,ground_tree,rail_tree,rail_level,height,layers,extension,buildings)
    ceiling = np.maximum(level,envelope(limits))
    for _ in range(8):
        bound = ceiling.copy()
        np.minimum.at(bound,bottom,ceiling[top]-6.)
        bound = envelope(np.maximum(level,bound))
        if np.max(ceiling-bound)<.001:
            break
        ceiling = bound
    required = separate(want,ceiling)
    # Prefer gradual rises. Use the full grade budget only near fixed
    # constraints where the long approach cannot fit.
    gradual = bounds(left,right,np.maximum(.081*run,abs(level[left]-level[right])),len(level))
    lift = np.minimum(ceiling,-gradual(-required))-level
    # Constrain only lanes next to a lifted approach. Existing
    # at-grade streets retain their measured crossfall.
    if ramps:
        ties = fork_ties(flyovers,paths,xyz,original)
        u,v,slack = ties
        active = np.maximum(lift[u],lift[v])>.12
        u,v,slack = u[active],v[active],slack[active]
        # Follow a low fixed approach with the opposite branch before
        # asking either to climb. Preserve the clearance already needed
        # over other roads, then spread the rise along the slip lane.
        for _ in range(3):
            cap = ceiling.copy()
            np.minimum.at(cap,bottom,ceiling[top]-6.)
            np.minimum.at(cap,u,ceiling[v]+slack)
            np.minimum.at(cap,v,ceiling[u]+slack)
            ceiling = np.maximum(required,envelope(np.maximum(level,cap)))
        required = separate(want,ceiling)
        lift = np.minimum(ceiling,-gradual(-required))-level
    weight = 1/run
    graph = sparse.csr_matrix((np.r_[weight,weight],(np.r_[left,right],np.r_[right,left])),
                              shape=(len(level),len(level)))
    norm = graph.sum(axis=1).A1
    # A formerly low end can itself become a viaduct over a parallel
    # lane. Check again against the actual elevation of the lower lane,
    # including a slip road raised in this same pass.
    if adjacent:
        promoted = {id(w):original+i for i,w in enumerate(ramps)}
        chosen = level+lift
        for j,ids,xy,floor in adjacent:
            other = promoted.get(id(roads[j]))
            if other is not None:
                low = sh.line_locate_point(shapes[other],sh.points(xy))
                floor = np.maximum(floor,np.interp(low,lengths(roads[j].p),chosen[paths[other]]))
            exposed = chosen[ids]-floor>2.65
            np.maximum.at(want,ids[exposed],floor[exposed]+6.)
        required = separate(want,ceiling)
        lift = np.minimum(ceiling,-gradual(-required))-level
    # Fade the correction out beyond the landing, then smooth the
    # actual driving surface on the raised interior. Only averaging
    # the lift would carry old dips in the survey onto the new deck.
    for _ in range(24):
        lift = np.clip(.5*(lift+(graph@lift)/norm),required-level,ceiling-level)
    active = np.clip(lift*2,0.,1.)
    for _ in range(64):
        mean = (graph@(level+lift))/norm
        lift = np.clip(lift+.5*active*(mean-level-lift),required-level,ceiling-level)
    # Suppress the tiny changes at the very ends of the smoothing window.
    lift[lift<.005] = 0
    fitted = separate(np.maximum(required,level+lift),ceiling)
    if ramps:
        # The fairing pass can extend a rise past an initially level
        # fork. Resolve those newly active transverse ties before
        # cutting the approach into elevated and surface fragments.
        u,v,slack = ties
        active = np.maximum(fitted[u]-level[u],fitted[v]-level[v])>.12
        u,v,slack = u[active],v[active],slack[active]
        fitted = separate(fitted,ceiling)
    assert np.isfinite(fitted).all() and (abs(fitted[left]-fitted[right])<=cost+1e-6).all()
    assert np.allclose(level[ends],fitted[ends],atol=1e-7,rtol=0)
    for way,ids in zip(flyovers,paths):
        if np.any(level[ids].astype('f4')!=fitted[ids].astype('f4')):
            way.p[:,2] = fitted[ids]
            way.changed = True
    print(count,'road crossings,',len(rail),'rail crossings,',
          np.sum(fitted-level>.01),'deck vertices raised,',sum(w.changed for w in ramps),'approach pieces')
    return [w for w in ramps if w.changed]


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
                way.joint = tuple(mid)
        count += 1
    print(count, 'joined forks and merges', 'with a lane taper' if taper else 'with continuous lanes')


def guard_openings(flyovers,height,landings):
    """Clip the parapet and edge stripe at actual lane entrances.

    Two ribbons close in plan might be completely independent. Restrict
    clipping to arms of a shared fork or junction at the same elevation.
    Work on the whole road graph before splitting the result into tiles.
    """
    from heapq import heappop, heappush
    # The common vertex can be a few metres beyond the end of one
    # lifted arm. Include those ground links for junction topology,
    # and emit openings only on the actual elevated segments.
    decks = len(flyovers)
    flyovers = flyovers+landings
    neighbours = defaultdict(list)
    for i,way in enumerate(flyovers):
        nodes = way.graph_nodes()
        for j,(a,b) in enumerate(zip(nodes,nodes[1:])):
            run = math.dist(way.p[j,:2],way.p[j+1,:2])
            neighbours[a].append((b,run,i,j))
            neighbours[b].append((a,run,i,j))
    # Carry the junction across short tile cuts and changes in way ID.
    junctions = defaultdict(set)
    for origin,arms in neighbours.items():
        if len(arms)<3:
            continue
        queue = [(0.,origin)]
        settled = set()
        while queue:
            s,node = heappop(queue)
            if s>=38 or node in settled:
                continue
            settled.add(node)
            for end,run,i,j in neighbours[node]:
                junctions[i,j].add(origin)
                if end not in settled:
                    heappush(queue,(s+run,end))
    sections = {}
    for i,j in junctions:
        if i in sections:
            continue
        way = flyovers[i]
        p = way.p
        axis = np.diff(p[:,:2],axis=0)
        axis /= np.maximum(1e-6,np.linalg.norm(axis,axis=1))[:,None]
        side = axis[:,::-1]*[-1,1]
        miter = side[:-1]+side[1:]
        miter /= np.maximum(1e-6,np.linalg.norm(miter,axis=1))[:,None]
        miter /= np.maximum(.67,(miter*side[1:]).sum(axis=1))[:,None]
        across = np.vstack([side[0],miter,side[-1]])
        if way.seam:
            end,x,z = way.seam
            across[end] = np.array([x,z])*np.sign(across[end]@[x,z])
        widths = np.array([way.width_at(k) for k in range(len(p))])
        sections[i] = across*widths[:,None]*.5

    lanes = []
    rims = []
    keys = sorted(junctions)
    for i,j in keys:
        a,b = flyovers[i].p[j:j+2,:2]
        x,y = sections[i][j:j+2]
        rims.extend([[(a-x),(b-y)],[(a+x),(b+y)]])
        lanes.append([a-x,a+x,b+y,b-y])
    tree = sh.STRtree(sh.polygons(lanes))
    edges = sh.linestrings(rims)
    conflicts = defaultdict(list)
    for n,m in zip(*tree.query(edges,predicate='intersects')):
        i,j = keys[n//2]
        other,k = keys[m]
        if i>=decks or i==other or junctions[i,j].isdisjoint(junctions[other,k]):
            continue
        if not tree.geometries[m].is_valid:
            continue
        edge = edges[n]
        length = edge.length
        if length<.05:
            continue
        part = edge.intersection(tree.geometries[m])
        if part.length<.05:
            continue
        mid = part.centroid
        a,b = flyovers[i].p[j:j+2]
        u,v = flyovers[other].p[k:k+2]
        t = edge.project(mid,normalized=True)
        s = sh.LineString([u[:2],v[:2]]).project(mid,normalized=True)
        gap = abs(a[2]+t*(b[2]-a[2])-u[2]-s*(v[2]-u[2]))
        if gap>1.1:
            continue
        along = sh.line_locate_point(edge,sh.points(sh.get_coordinates(part)))
        conflicts[i,j*2+(n%2)].append((max(0,(min(along)-.24)/length),min(1,(max(along)+.24)/length)))
    # End the guard where the abutment meets the street. Otherwise a
    # centimetre-high tail of a ramp can fence off a surface junction.
    for i,way in enumerate(flyovers[:decks]):
        rise = way.p[:,2]-height(way.p[:,:2])
        for j in np.flatnonzero(np.minimum(rise[:-1],rise[1:])<.45):
            a,b = rise[j:j+2]
            lo,hi = 0.,1.
            if max(a,b)>.45:
                cut = (.45-a)/(b-a)
                if a>b:
                    lo = cut
                else:
                    hi = cut
            for side in (0,1):
                conflicts[i,j*2+side].append((lo,hi))
    result = bytearray()
    for (i,key),ranges in sorted(conflicts.items()):
        way = flyovers[i]
        merged = []
        for lo,hi in sorted(ranges):
            if merged and merged[-1][1]+.025>=lo:
                merged[-1][1] = max(merged[-1][1],hi)
            else:
                merged.append([lo,hi])
        for lo,hi in merged:
            result += struct.pack('<IfHHH',way.uid,way.phase,key,round(lo*65535),round(hi*65535))
    print(len(result)//14,'parapet openings')
    return result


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


def street_fixtures():
    """Surveyed lamp coordinates and crash barriers from the same drawing."""
    lamps,barriers = [],[]
    with Path('data/streetscape.hk').open('rb') as f:
        n, = struct.unpack('<I', f.read(4))
        for x,z,pos,size,_ in struct.iter_unpack('<hhIII', f.read(n*16)):
            f.seek(pos)
            data = zlib.decompress(f.read(size))
            offset = 0
            while offset < len(data):
                layer,kind,a = struct.unpack_from('<BBH', data, offset)
                if layer < 32:
                    if layer==18 and kind==2 and a>=2:
                        points = np.frombuffer(data,'<u2',a*2,offset+4).reshape(-1,2)
                        barriers.append(sh.LineString((points & 32767)*.02+[x*160,z*160]))
                    offset += 4 + 4*a + 2*(layer==16)
                    continue
                b, = struct.unpack_from('<H',data,offset+4)
                offset += 6
                if layer == 34:
                    lamps.append((x*16000+a*2,z*16000+b*2))
                elif layer == 35:
                    size, = struct.unpack_from('<H',data,offset)
                    offset += 2+size
                elif layer in (32,33):
                    offset += 2
                elif layer == 37:
                    offset += 3
    return np.array(lamps)*.01,barriers


def lamp_clearance(elevated, flyovers, height, xy, roads, ground_tree, survey):
    # A two-dimensional lamp record under a low flyover must not project
    # a bright fitting through the upper lane. Include the outreach arm.
    assert len(xy) == 144995, "unexpected lamp survey"
    sites = sh.points(xy)
    floor = height(xy)
    headroom = np.full(len(xy), 6.3)
    # A lamp surveyed on an elevated structure can be projected into
    # the traffic lane below. Require agreement with both the road axis
    # and the interior of a surveyed carriageway. Keep refuges and kerbs.
    for i,j in zip(*ground_tree.query(sites,predicate='dwithin',distance=.97)):
        if roads[j].cls==6:
            continue
        if any(survey.geometries[k].boundary.distance(sites[i])>.45
               for k in survey.query(sites[i],predicate='within')):
            headroom[i] = 0
    print(np.count_nonzero(headroom==0),'lamps in surveyed traffic lanes')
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


def landings(flyovers,height,barriers,roads,ground_tree,survey):
    # Store only the ends that meet grade, indexed by every pavement tile
    # touched. The street fragment owner can be a full tile away.
    tiles = defaultdict(bytearray)
    def reserve(a,b,half):
        first = np.floor((np.minimum(a,b)[:2]-half-2.)/160).astype(int)
        last = np.floor((np.maximum(a,b)[:2]+half+2.)/160).astype(int)
        for x in range(first[0],last[0]+1):
            for z in range(first[1],last[1]+1):
                tiles[x,z] += struct.pack('<7f', *a[[0,2,1]], *b[[0,2,1]], half)
    for way in flyovers:
        h = way.p[:,2]-height(way.p[:,:2])
        for j,(a,b,lo,hi) in enumerate(zip(way.p,way.p[1:],h,h[1:])):
            if min(lo,hi) > 1.65 or math.dist(a[:2],b[:2]) < .05:
                continue
            half = max(way.width_at(j),way.width_at(j+1))*.5
            reserve(a,b,half)

    # Some flyover barriers have no level in the traffic drawing and
    # would close the lanes beneath them. Only open a transverse crossing
    # inside surveyed asphalt. Leave parallel medians and kerbs alone.
    def tangent(line,point):
        s = line.project(point)
        ends = sh.get_coordinates(sh.line_interpolate_point(line,[max(0,s-1),s+1]))
        return unit(ends[1]-ends[0])
    count = 0
    for i,j in zip(*ground_tree.query(barriers,predicate='crosses')):
        if roads[j].cls==6:
            continue
        line = ground_tree.geometries[j]
        for point in sh.get_parts(line.intersection(barriers[i])):
            if point.geom_type!='Point':
                continue
            d = tangent(line,point)
            if abs(d@tangent(barriers[i],point))>.75:
                continue
            if not any(survey.geometries[k].boundary.distance(point)>.65
                       for k in survey.query(point,predicate='within')):
                continue
            half = roads[j].width*.5
            ends = np.array(point.coords)+d*np.array([[-1.],[1.]])*(half+1.)
            a,b = np.column_stack((ends,height(ends)))
            reserve(a,b,half)
            count += 1
    print(count,'ground lanes through mislevelled barrier drawings')
    return tiles


def extend_decks(ramps,decks,height,landings=None):
    """Split only the lifted part out of each source surface street.

    The keys in this table are original way + phase. Each run either
    supplies its remaining ground vertices or refers to the same deck
    record used for the asphalt, piers, collision and vehicle suspension.
    """
    result = bytearray()
    for way in ramps:
        p = way.p
        raised = p[:,2]-height(p[:,:2])>.085
        spans = raised[:-1] | raised[1:]
        if not spans.any():
            if landings is not None:
                landings.append(way)
            continue
        s = lengths(p)
        changes = np.r_[0,np.flatnonzero(spans[1:]!=spans[:-1])+1,len(spans)]
        result += struct.pack('<IfH',way.uid,way.phase,len(changes)-1)
        for a,b in zip(changes,changes[1:]):
            phase = float(np.float32(way.phase+s[a]))
            q = p[a:b+1].copy()
            if spans[a]:
                result += struct.pack('<fH',phase,0)
                assert (way.uid,phase) not in decks
                decks[way.uid,phase] = Deck(way.uid,phase,way.width,way.flags|32|2048,q,True,cls=way.cls)
            else:
                if landings is not None:
                    landings.append(Deck(way.uid,phase,way.width,way.flags,q,cls=way.cls))
                result += struct.pack('<fH',phase,len(q))
                result += q[:,:2].astype('<f4').tobytes()
    return result


def network():
    decks = {}
    roads = []
    for _,rows in all_tiles('streets'):
        for kind,cls,flags,uid,w,phase,_,p,_ in rows:
            if kind != 2 or cls > 6 or flags & 64 or len(p) < 2:
                continue
            way = Deck(uid,phase,w,flags,p[:,[0,2,1]].astype('f8'),cls=cls)
            if flags & 32:
                decks[uid,phase] = way
            else:
                roads.append(way)
    joins(decks)
    joins(decks, taper=True)
    return decks,roads


def route_decks(way_ids=None):
    """Read the packed deck and approach profiles in road travel order."""
    with Path('data/highways.hk').open('rb') as f:
        n, = struct.unpack('<I',f.read(4))
        for x,z,pos,size,_ in struct.iter_unpack('<hhIII',f.read(n*16)):
            if (x,z)==(1000,0):
                f.seek(pos)
                data = zlib.decompress(f.read(size))
                break
        else:
            raise ValueError('Missing deck profiles')
    paths = {}
    offset = 0
    while offset<len(data):
        uid,phase,count,piers = struct.unpack_from('<IfhB',data,offset)
        offset += 11
        if (way_ids is None or uid in way_ids) and count!=0:
            paths[uid,phase] = None if count<0 else np.frombuffer(
                data,'<f4',count*3,offset).reshape(-1,3)
        offset += max(0,count)*12+piers*4
    if any(p is None for p in paths.values()):
        for _,rows in all_tiles('streets'):
            for k,_,flags,uid,_,phase,_,p,_ in rows:
                if k==2 and flags&32 and (uid,phase) in paths and paths[uid,phase] is None:
                    paths[uid,phase] = p
    decks = defaultdict(list)
    for (uid,_),p in paths.items():
        decks[uid].append(p[:,[0,2,1]].astype('f8'))
    return decks


def audit_crossings(flyovers,roads,ramps,ground_tree,height):
    """Sweep the left, middle and right lanes under each public through road crossing.

    This checks the fitted result independently of the vertex constraints.
    Use the original lower-road alignment to catch approaches that became
    elevated in this pass. Shared junction vertices have no clearance test.
    """
    approaches = {(w.uid,w.phase):w for w in ramps}
    shapes = [sh.LineString(w.p[:,:2]) for w in flyovers]
    failures = []
    count = probes = 0
    worst = np.inf
    def through(a,b,crossing):
        return crossing.geom_type=='Point' and (
            np.min(sh.distance(sh.points(a.p[:,:2]),crossing))>=.002 or
            np.min(sh.distance(sh.points(b.p[:,:2]),crossing))>=.002)

    def sample_lanes(span,top,road,lower,crossing,fitted):
        nonlocal count,probes,worst
        here = lower.project(crossing)
        start,end = max(0,here-22.),min(lower.length,here+22.)
        sample = np.linspace(start,end,1+max(1,math.ceil((end-start)/.75)))
        xy = sh.get_coordinates(sh.line_interpolate_point(lower,sample))
        across = np.gradient(xy,axis=0)[:,::-1]*[-1,1]
        across /= np.maximum(1e-6,np.linalg.norm(across,axis=1))[:,None]
        width = np.interp(sample,lengths(road.p),[road.width_at(k) for k in range(len(road.p))])
        offsets = np.maximum(.1,width*.5-1.08)[:,None]*np.array([-1,0,1])
        pts = sh.points((xy[:,None]+across[:,None]*offsets[:,:,None]).reshape(-1,2))
        t = sh.line_locate_point(top,pts)
        along = lengths(span.p)
        half = np.interp(t,along,[span.width_at(k) for k in range(len(along))])*.5
        within = (sh.distance(top,pts)<=half)&(t>.001)&(t<top.length-.001)
        if not within.any():
            return
        positions = sh.get_coordinates(pts[within])
        y = height(positions)
        if fitted is not None:
            low = sh.line_locate_point(lower,pts[within])
            y = np.maximum(y,np.interp(low,lengths(fitted.p),fitted.p[:,2]))
        gap = np.interp(t[within],along,span.p[:,2])-y
        worst = min(worst,gap.min())
        count += 1
        probes += len(gap)
        if gap.min()<5.45:
            x,z = positions[gap.argmin()]
            failures.append(f'{span.uid} above {road.uid} at ({x:.2f},{z:.2f}), gap {gap.min():.2f} m')

    for i,j in zip(*ground_tree.query(shapes,predicate='intersects')):
        span,road = flyovers[i],roads[j]
        if road.cls==6 or span.uid==road.uid:
            continue
        top = shapes[i]
        lower = ground_tree.geometries[j]
        fitted = approaches.get((road.uid,road.phase))
        for crossing in sh.get_parts(top.intersection(lower)):
            if through(span,road,crossing):
                sample_lanes(span,top,road,lower,crossing,fitted)
    print(count,'through-road crossings,',probes,'lane samples, minimum surface gap',round(float(worst),3))

    # An upper bridge clearing the ground is insufficient on an interchange
    # with a second viaduct beneath it. Repeat the sweep on the lower deck.
    count = probes = 0
    worst = np.inf
    for i,j in zip(*sh.STRtree(shapes).query(shapes,predicate='intersects')):
        if j<=i or flyovers[i].cls==6 or flyovers[j].cls==6:
            continue
        for crossing in sh.get_parts(shapes[i].intersection(shapes[j])):
            if not through(flyovers[i],flyovers[j],crossing):
                continue
            def level(k):
                p = flyovers[k].p
                return np.interp(shapes[k].project(crossing),lengths(p),p[:,2])
            hi,lo = (i,j) if level(i)>level(j) else (j,i)
            sample_lanes(flyovers[hi],shapes[hi],flyovers[lo],shapes[lo],crossing,flyovers[lo])
    print(count,'stacked crossings,',probes,'lane samples, minimum surface gap',round(float(worst),3))
    if failures:
        raise ValueError('Insufficient flyover clearance\n'+'\n'.join(failures))


def compile_decks():
    from profiles import ground as height
    from rail_profiles import track_heights
    decks,roads = network()
    rail_level = list(track_heights().values())
    rails = [sh.LineString(p[:,:2]) for p in rail_level]
    ground = [(sh.LineString(w.p[:,:2]),w.width*.5) for w in roads]
    ground_tree = sh.STRtree([g for g,w in ground])
    rail_tree = sh.STRtree(rails)
    flyovers = [way for way in decks.values() if len(way.p)]
    buildings = low_roofs()
    ramps = fit_clearance(flyovers,roads,ground_tree,rail_tree,rail_level,height,
                          bridge_layers(),buildings=buildings)
    surface_ends = []
    replacements = extend_decks(ramps,decks,height,surface_ends)
    flyovers = [way for way in decks.values() if len(way.p)]
    audit_crossings(flyovers,roads,ramps,ground_tree,height)
    shapes = [sh.LineString(d.p[:,:2]) for d in flyovers]
    elevated = sh.STRtree(shapes)
    survey = carriageways()
    from boardwalks import public_walks
    quays = sh.STRtree([sh.LineString(p[:,:2]).buffer(half) for _,p,half in public_walks()])

    def clear(way,point,across):
        half = min(3.12,max(way.width_at(0),way.width_at(-1))*.38)*.5
        a = across*half
        b = normal(across)*.785
        base = sh.Polygon(point[:2]+np.array([a+b,a-b,-a-b,-a+b]))
        if len(quays.query(base,predicate='dwithin',distance=.2)):
            return False
        if len(rail_tree.query(base,predicate='dwithin',distance=1.8)):
            return False
        if len(survey.query(base,predicate='dwithin',distance=.24)):
            return False
        if len(buildings[0].query(base,predicate='dwithin',distance=.3)):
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
    lamps,barriers = street_fixtures()
    lights = lamp_clearance(elevated, flyovers, height, lamps, roads, ground_tree, survey)
    print(len(lights)//12, 'lamp height limits')
    tiles = landings(flyovers,height,barriers,roads,ground_tree,survey)
    tiles[1000,0] = payload
    tiles[1000,1] = lights
    tiles[1000,4] = replacements
    tiles[1000,5] = guard_openings(flyovers,height,surface_ends)
    tiles[1000,2] = b''.join(struct.pack('<Ifbff',w.uid,w.phase,*w.seam)
                          for w in flyovers if w.seam)
    tiles[1000,3] = b''.join(struct.pack('<If',w.uid,w.phase) + np.asarray(w.gain,'<f4').tobytes()
                          for w in flyovers if w.gain)
    pack('data/highways.hk',tiles)


if __name__ == '__main__':
    compile_decks()
