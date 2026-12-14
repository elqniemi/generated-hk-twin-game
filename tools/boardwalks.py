"""Fit the surveyed outdoor pedestrian routes above open harbour water.

The pedestrian survey labels most promenades as surface footways, even
where they run on piles. Their elevations are in metres above HKPD. The
5 m terrain sample at the same plan position can be on the sea floor.
"""
from collections import defaultdict
from functools import lru_cache
import numpy as np
import shapely as sh
from geo import record,tile
from inspect_tile import all_tiles


def local(name, region):
    x0,z0,x1,z1=region.bounds
    for (i,j),rows in all_tiles(name):
        if x0-320<=i*160<=x1+160 and z0-320<=j*160<=z1+160:
            yield from rows


def shore_routes(land):
    from quays import focus,make_land
    coast=make_land(False)
    sh.prepare(land)
    sh.prepare(coast)
    occupied={uid:flags for _,_,flags,uid,*_ in local('structures',focus)}
    routes=[]
    for _,kind,flags,uid,_,_,_,p,_ in local('paths',focus):
        if flags&15!=1 or len(p)<2:continue
        if uid not in occupied and kind not in (1,11):continue
        if p[:,1].min()<1.6 or p[:,1].max()>11:continue
        routes.append((uid,kind,p))
    lines=sh.linestrings(np.vstack([p[:,::2] for _,_,p in routes]),
                         indices=np.repeat(np.arange(len(routes)),[len(p) for _,_,p in routes]))
    # A ferry pier counts as dry ground for the seawall. Include its
    # approaches only if they actually share a 3-D node with a public span.
    selected=set()
    pier=defaultdict(list)
    for i in np.flatnonzero(sh.contains(focus,lines)&~sh.contains(coast,lines)):
        if lines[i].difference(land).length>=.5:selected.add(i)
        # A pavement can finish a few decimetres beyond the mapped
        # seawall at a bridge landing. Keep that last stride as well.
        elif lines[i].difference(coast).length>=(.05 if lines[i].length<15 else .5):
            for q in routes[i][2][[0,-1]]:pier[tuple(q)].append(i)
    todo=list(selected)
    while todo:
        for q in routes[todo.pop()][2][[0,-1]]:
            for j in pier.get(tuple(q),()):
                if j not in selected:todo.append(j);selected.add(j)
    for i in sorted(selected):
        uid,kind,p=routes[i]
        if uid in occupied:
            half={2:1.85,8:.82,12:1.125}.get(kind,1.43)
        else:
            half=1.5 if kind==11 else 2.5
        yield uid,p[:,[0,2,1]].astype('f8'),half,occupied.get(uid,0)


def public_walks():
    """Yield (survey ID, XZY polyline, half width) for pier clearance.

    The bridge renderer already owns some complete links and staircases.
    Include them in clearance checks but never generate a second deck.
    """
    from quays import make_land
    for uid,p,half,_ in shore_routes(make_land()):
        yield uid,p,half


class Levels:
    """Interpolate along a surveyed segment, including at a clipped end."""
    def __init__(self, segments):
        self.p=segments
        self.tree=sh.STRtree(sh.linestrings(segments[:,:,:2]))

    def sample(self,x,z):
        a,b=self.p[self.tree.nearest(sh.Point(x,z))]
        d=b-a
        t=((x-a[0])*d[0]+(z-a[1])*d[1])/max(1e-10,d[0]**2+d[1]**2)
        return a[2]+d[2]*max(0.,min(1.,t))


def seat_landings(land,routes,heights,startx,startz):
    """Keep the last dry sample from pitching a public landing into the sea.

    Only raise low terrain on the immediate bank. A high through-deck or
    a lower path under a roadway cannot be used to change the street level.
    """
    apron=[]
    for _,p,_,covered in routes:
        if covered:
            # Only the open street end of a bridge is a landing. Do not
            # raise the terrain under its suspended middle or an upper end.
            for flag,a,b in [(16,p[0],p[1]),(32,p[-1],p[-2])]:
                if not covered&flag or a[2]>6.7 or land.distance(sh.Point(a[:2]))>.5:continue
                d=b-a
                apron.append((a,a+d*min(1.,.5/max(.01,np.linalg.norm(d[:2])))))
            continue
        line=sh.LineString(p[:,:2])
        if land.distance(line)>.5:continue
        apron.extend((a,b) for a,b in zip(p,p[1:]) if max(a[2],b[2])<6.7)
    if not apron:return set(),lambda x,z,y:y
    levels=Levels(np.asarray(apron))
    nodes=set()
    for line in levels.tree.geometries:
        for x,z in sh.get_coordinates(line.segmentize(3)):
            u,v=round(x/5),round(z/5)
            nodes.update((i,j) for i in range(u-1,u+2) for j in range(v-1,v+2))
    changed=set()
    rim=land.boundary
    for i,j in sorted(nodes):
        x,z=i*5,j*5
        point=sh.Point(x,z)
        h=heights[j-startz,i-startx]
        if not land.contains(point) or rim.distance(point)>4.8:continue
        nearest=levels.tree.geometries[levels.tree.nearest(point)]
        delta=levels.sample(x,z)-h
        if delta<.25 or (h>=1.2 and delta>=3.8):continue
        weight=min(1.,(6.-nearest.distance(point))/3.)
        if weight<=0:continue
        if h<1.2 and weight<1:continue
        heights[j-startz,i-startx]=round(float(h+delta*weight),1)
        # All four incident cells must share the adjusted node, including
        # a fully dry cell just inland of the first row of clipped faces.
        changed.update(((i-1,j-1),(i,j-1),(i-1,j),(i,j)))
    # A narrow landing can fall entirely between dry terrain nodes. Seat
    # the clipped seawall edge too, before triangulating either surface.
    zone=sh.union_all(sh.buffer(levels.tree.geometries,4.))
    sh.prepare(zone)
    def edge(x,z,y):
        if not sh.intersects_xy(zone,x,z):return y
        point=sh.Point(x,z)
        distance=levels.tree.geometries[levels.tree.nearest(point)].distance(point)
        target=levels.sample(x,z)
        if not .25<target-y<3.8:return y
        return y+(target-y)*min(1.,(4.-distance)*.5)
    return changed,edge


def overlaps(land,lines):
    """Replace co-located OSM footbridges and keep short shore spurs.

    Fragments of one bridge can live in several tiles. Decide once on its
    continuous centreline, then record the decision in each owning tile.
    """
    from quays import focus
    ways=defaultdict(list)
    nearby=sh.STRtree(lines)
    for k,kind,flags,uid,_,_,name,p,_ in local('streets',focus):
        if k!=2 or kind<7 or flags&64 or len(p)<2:continue
        line=sh.LineString(p[:,::2])
        if not len(nearby.query(line,predicate='dwithin',distance=24)):continue
        ways[uid].append((line,tile(*p[0,::2]),name,flags))
    spurs=[]
    replaced=[]
    for uid,parts in ways.items():
        line=sh.line_merge(sh.MultiLineString([r[0] for r in parts]))
        wet=line.difference(land)
        if wet.length<.5:continue
        _,_,name,flags=parts[0]
        # Parallel branches in different surveys need not share an axis.
        # Only suppress over-water paths inside the same walking corridor.
        within=nearby.query(wet,predicate='dwithin',distance=12 if name else 6)
        if not len(within):continue
        close=sh.union_all(sh.buffer(nearby.geometries[within],12 if name else 6))
        if wet.intersection(close).length<wet.length*.72:continue
        if flags&32:replaced.append((uid,sorted({r[1] for r in parts}),line if name else None))
        # A short connection from pavement to promenade can be mapped
        # only in OSM. Retain the water portion at the new deck's height.
        if wet.length<15 and wet.distance(land)<.05 and wet.distance(sh.union_all(nearby.geometries[within]))<2:
            spurs.append(wet.buffer(1.22,quad_segs=3))
    return spurs,replaced


def fit_kiosks(tiles,land,lines,survey):
    """Bevel a conflicting corner of a small offshore service hut."""
    near=sh.STRtree(lines)
    for key,rows in all_tiles('blocks'):
        x,z=np.array(key)*160
        if not len(near.query(sh.box(x-30,z-30,x+190,z+190))):continue
        for _,kind,_,uid,base,top,name,p,shops in rows:
            if kind!=3 or name or shops or np.any(p[:,1]) or top-base>4.5:continue
            footprint=sh.Polygon(p[:,::2])
            if footprint.area>80 or land.intersects(footprint):continue
            ids=near.query(footprint,predicate='dwithin',distance=.65)
            if not len(ids) or abs(base-survey.sample(*footprint.centroid.coords[0]))>1:continue
            cut=footprint.difference(sh.union_all(sh.buffer(near.geometries[ids],.75)))
            if cut.geom_type!='Polygon' or cut.area<footprint.area*.65:continue
            pts=sh.orient_polygons(cut).exterior.coords[:-1]
            tiles[key]+=record(91,uid,[(x,0,z) for x,z in pts])


def add_decks(tiles,land,walls,routes):
    from quays import triangles
    walks=[(uid,p,h) for uid,p,h,covered in routes if not covered]
    if not walks:return
    # Give the detailed atlas and minimap the same centreline and width
    # for the whole walk, including links on existing bridge structures.
    for uid,p,half,covered in routes:
        tiles[tile(*p[0,:2])]+=record(92,uid,p[:,[0,2,1]],flags=covered,a=half*2)
    lines=[sh.LineString(p[:,:2]) for _,p,_ in walks]
    segments=np.concatenate([np.stack((p[:-1],p[1:]),axis=1) for _,p,_ in walks])
    survey=Levels(segments)
    bank=Levels(walls)
    pieces=[line.buffer(half,quad_segs=3) for line,(_,p,half) in zip(lines,walks)]
    # A small pier under a through-deck is not a landing. Preserve the
    # measured level when both ends continue onto a public span.
    nodes=defaultdict(set)
    for uid,p,_,_ in routes:
        for a in p[[0,-1]]:nodes[tuple(a)].add(uid)
    high=sh.union_all([piece for piece,line,(_,p,_) in zip(pieces,lines,walks)
                       if p[:,2].max()>6.7 and all(len(nodes[tuple(q)])>1 for q in p[[0,-1]])
                       and line.intersection(land).length<12])
    spurs,replaced=overlaps(land,[sh.LineString(p[:,:2]) for _,p,_,_ in routes])
    pieces.extend(spurs)
    fit_kiosks(tiles,land,lines,survey)
    deck=sh.union_all(pieces).difference(land.difference(high))
    # An existing footbridge may continue the walk over open water. Leave
    # its mouth clear, using the exact same width as the bridge renderer.
    bridges=[sh.LineString(p[:,:2]).buffer(half+.22,quad_segs=3)
             for _,p,half,covered in routes if covered]
    joins=sh.union_all(bridges)
    # A ramp can graze an unrelated lower pier along one side. Only
    # open the guard and tie levels where a route actually crosses shore.
    toes=[sh.Point(p[i,:2]) for _,p,_ in walks for i in [0,-1] if p[i,2]<6.7]
    mouths=sh.union_all([sh.union_all(lines).intersection(land.boundary).buffer(4.),
                         *(toe.buffer(3.) for toe in toes if land.distance(toe)<.5),*spurs])
    contact=deck.boundary.intersection(land.boundary.buffer(.002)).intersection(mouths).difference(high.buffer(.05))
    edges=deck.boundary.difference(contact.buffer(.125)).difference(joins)

    @lru_cache(maxsize=None)
    def height(x,z):
        y=survey.sample(x,z)
        # Match the interpolated rim of the actual bank triangle. Feather
        # the correction back to the measured deck, never to the seabed.
        p=sh.Point(x,z)
        d=contact.distance(p)
        if d<10.:
            tie=sh.shortest_line(p,contact).coords[-1]
            y+=(bank.sample(*tie)-y)*(1-d/10.)**2
        return round(y,3)

    # Street labels use the midpoint of the OSM line. It may fall over
    # water beside the corrected deck. Store a safe point on a surveyed
    # centreline, in reach of the same named span and clear of the rail.
    safe=sh.union_all(lines).intersection(deck.buffer(-1.25))
    for uid,keys,line in replaced:
        anchor=[]
        if line is not None and not safe.is_empty:
            p=line.interpolate(.5,normalized=True)
            x,z=sh.shortest_line(p,safe).coords[-1]
            if line.distance(sh.Point(x,z))<18:
                anchor=[(x,height(x,z),z)]
        for key in keys:tiles[key]+=record(90,uid,anchor)

    # Intersect the union, not the individual paths. Junctions have one
    # top surface, and railings exist only around its exposed perimeter.
    cells=set()
    for part in sh.get_parts(deck):
        x0,z0,x1,z1=np.floor(np.array(part.bounds)/5).astype(int)
        cells.update((i,j) for i in range(x0,x1+1) for j in range(z0,z1+1))
    sh.prepare(deck)
    count=0
    for i,j in sorted(cells):
        square=sh.box(i*5,j*5,i*5+5,j*5+5)
        if not deck.intersects(square):continue
        key=(i//32,j//32)
        offset=(i%32)*32+j%32
        face=triangles(deck.intersection(square),height)
        if face:
            tiles[key]+=record(87,offset,face)
            count+=len(face)//3
        for edge in sh.get_parts(edges.intersection(square)):
            if edge.length>.01:
                tiles[key]+=record(88,offset,[(x,height(x,z),z) for x,z in sh.get_coordinates(edge)])
    for line in lines:
        for p in sh.line_interpolate_point(line,np.arange(7,line.length,14)):
            if deck.contains(p) and land.distance(p)>2:
                tiles[tile(p.x,p.y)]+=record(89,0,[(p.x,height(p.x,p.y),p.y)])
    print('Boardwalks',len(walks),'routes,',round(deck.area),'m²,',count,'triangles,',
          round(edges.length),'m of railing',flush=True)
