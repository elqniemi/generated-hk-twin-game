"""Small woodland masks and hiking metadata. Run from the repository root.
Requires the same PBF and raw roads/buildings pickles as tools/city.py.
Does not modify the source packs. All coordinates use the game's HK1980 grid.
"""
from collections import Counter, defaultdict
from pathlib import Path
import pickle
import re
import struct
import numpy as np
import osmium as osm
import shapely as sh
from rasterio.features import rasterize
from rasterio.transform import Affine
from geo import T, xy, llshape, dem, ground, tile, record, pack

SOURCE = Path('raw/hong-kong-latest.osm.pbf')
# A reproducible cache of the source observations, never needed by the game.
CACHE = Path('raw/nature-observations.pickle')
LAND = {'wood':1, 'forest':1, 'orchard':1, 'scrub':2, 'heath':2,
        'grassland':3, 'meadow':3, 'bare_rock':4, 'sand':0, 'water':0, 'wetland':0}
TRAILS = ('path', 'footway', 'pedestrian', 'track', 'steps')
WALKS = ('Lugard Road', 'Harlech Road')
BEACON = (3337.851, 4066.028)  # LandsD trig station 144
# This stairway reaches the catchwater from a low coastal village. Its
# lower flight and both footway links miss the upland habitat threshold.
SHEK_O_STEPS = 406191507
SHEK_O_LINKS = {1307021992, 658206232}

def observations():
    if CACHE.exists() and CACHE.stat().st_mtime > SOURCE.stat().st_mtime:
        with CACHE.open('rb') as f:
            return pickle.load(f)
    factory = osm.geom.WKBFactory()
    areas, nodes, ways = [], [], []
    invalid = 0
    for o in osm.FileProcessor(str(SOURCE)).with_locations().with_areas():
        t = o.tags
        if o.is_node():
            if not t:
                continue
            if (t.get('tourism') == 'viewpoint' or t.get('natural') in ('peak','rock','saddle','stone')
                or t.get('information') in ('guidepost','route_marker','board','map','trail_blaze')
                or t.get('highway') in ('milestone','trailhead')
                or t.get('man_made') in ('survey_point','cairn')):
                nodes.append((o.id, xy(o.location.lon, o.location.lat), dict(t)))
        elif o.is_way():
            if (t.get('highway') in TRAILS
                or t.get('barrier') in ('handrail','railing','guard_rail','fence','retaining_wall')
                or t.get('natural') == 'cliff' or t.get('waterway') in ('stream','drain')):
                pts = [(n.lon, n.lat) for n in o.nodes if n.location.valid()]
                if len(pts) >= 2:
                    ways.append((o.id, np.column_stack(xy(*map(np.array, zip(*pts)))), dict(t)))
        elif o.is_area():
            tag = t.get('natural') or t.get('landuse') or t.get('leisure')
            if tag in LAND:
                # Some OSM outer rings in the extract are incomplete. libosmium
                # reports them here, before Shapely can attempt any repairs.
                try:
                    wkb = factory.create_multipolygon(o)
                except RuntimeError as err:
                    if "invalid area" not in str(err):
                        raise
                    invalid += 1
                    continue
                poly = llshape(sh.from_wkb(wkb))
                areas.append((o.orig_id(), poly, tag))
    print('Skipped incomplete OSM areas:', invalid, flush=True)
    tmp = CACHE.with_suffix('.tmp')
    with tmp.open('wb') as f:
        pickle.dump((areas,nodes,ways), f, protocol=5)
    tmp.replace(CACHE)
    return areas,nodes,ways

def raw(name):
    with open('raw/'+name+'.pickle', 'rb') as f:
        return pickle.load(f)

def masks(areas, nodes, ways):
    # Align one 5 m cell with each DTM sample. Rasterize larger polygons first
    # so smaller, more specific clearings and bare outcrops take priority.
    transform = Affine(5,0,-35000,0,5,-28000)
    mask = np.zeros((9600,12736), dtype='uint8')
    ordered = sorted(((p,LAND[t]) for _,p,t in areas if t in LAND), key=lambda v:-v[0].area)
    rasterize(ordered, out=mask, transform=transform)
    print('Land cover km²', np.bincount(mask.ravel())*25e-6, flush=True)
    mask[dem[:9600,:12736] < 2] = 0

    reserved = np.zeros_like(mask)
    def clear(shapes, value=8):
        rasterize(shapes, out=reserved, transform=transform, default_value=value)

    # Enough clearance for maximum jitter, trunk radius and pedestrian space.
    def reserve(lines, margin):
        for start in range(0,len(lines),25000):
            batch = lines[start:start+25000]
            clear(sh.buffer([sh.LineString(p) for p,w in batch],
                            [w*.5+margin for p,w in batch], quad_segs=2))

    roads = [(p,w,cls) for _,cls,flags,w,_,p in raw('roads') if not flags & 64]
    reserve([(p,w) for p,w,cls in roads if cls<=6],5.7)
    buildings = [g for *_,g in raw('buildings')]
    for start in range(0,len(buildings),25000):
        clear(sh.buffer(buildings[start:start+25000], 3.2, quad_segs=2))
    # Keep verge shrubs off adjacent lanes and outside building footprints.
    transport = reserved.copy()
    del buildings
    paths = [(p,w) for p,w,cls in roads if cls>6]
    paths.extend((p,1.8) for _,p,t in ways if t.get('highway')=='steps' or 'waterway' in t)
    reserve(paths,2.4)
    del roads,paths
    # Prevent trees from screening a mapped view. Place low plants only where
    # original vegetation exists, including the rock ledges at Braemar Hill.
    points = [p for _,p,t in nodes if t.get('tourism')=='viewpoint'
              or t.get('man_made')=='survey_point' or t.get('natural')=='peak']
    paths_and_blocks = reserved.copy()
    clear(sh.buffer(sh.points(points), 13),16)
    clear(sh.buffer(sh.points([BEACON, (3331,4061), (3531,4427),
                               (-1830,4521), (-1812,4507)]), 25),16)
    mask |= np.where(mask>0, np.where(paths_and_blocks,8,reserved), 0).astype('uint8')
    return mask,transport

# Preserve actual surface observations separately from the route class.
# The same reference can be a contour walk geometrically and have a
# specific stone, asphalt or concrete finish. See nature_data.hpp.
PATH_FINISHES = {
    'concrete': 1, 'concrete:lanes': 1, 'concrete:plates': 2,
    'paving_stones': 3, 'paving_stones:30': 3, 'stone': 4, 'rock': 4,
    'sett': 5, 'cobblestone': 5, 'unhewn_cobblestone': 5,
    'asphalt': 6, 'earth': 7, 'dirt': 7, 'ground': 7, 'mud': 7,
    'compacted': 7, 'sand': 7, 'gravel': 8, 'fine_gravel': 8,
    'pebblestone': 8, 'shingle': 8, 'wood': 9, 'wooden': 9,
}

def lookup(items):
    # Split the sorted ID and value columns so the compact lookup is
    # directly searchable without allocating a hash node per path.
    items = sorted(items)
    return np.asarray([idx for idx,_ in items],dtype='<u4').tobytes()+bytes(v for _,v in items)

def path_finishes(ways):
    return lookup((idx, PATH_FINISHES[t['surface']]) for idx,_,t in ways
                  if t.get('highway') in TRAILS and t.get('surface') in PATH_FINISHES)

# Root relations in bit order, including their numbered stage relations.
# Resolve members instead of matching names. Shared paths carry both bits.
ROUTES = (1281208, 2919237, 3938721, 3971061)  # MacLehose, Hong Kong, Wilson, Lantau

def memberships(ways):
    class Stages(osm.SimpleHandler):
        def relation(self, rel):
            if rel.tags.get('type') in ('route','superroute','route_master'):
                stages[rel.id] = [(m.type,m.ref) for m in rel.members if m.type in ('r','w')]
    stages = {}
    Stages().apply_file(str(SOURCE))
    flags = defaultdict(int)
    for bit,root in enumerate(ROUTES):
        todo,seen = [root],set()
        while todo:
            stage = todo.pop()
            if stage in seen:
                continue
            seen.add(stage)
            for kind,idx in stages[stage]:
                if kind=='r':
                    todo.append(idx)
                else:
                    flags[idx] |= 1<<bit
    # The high nibble fills in missing terrain classes for mapped outdoor
    # paths. Leave roads, decks, sheltered pavement and stairs to their
    # own geometry systems. A named trail can use all of these surfaces.
    for idx,_,t in ways:
        hw = t.get('highway')
        if (idx not in flags or hw not in ('path','footway','pedestrian','track')
            or t.get('area')=='yes' or t.get('indoor')=='yes' or t.get('covered')=='yes'
            or t.get('bridge','no')!='no' or t.get('tunnel','no')!='no'
            or t.get('footway')=='sidewalk' or idx==85201030):
            continue
        surface = t.get('surface','')
        earth = (surface in ('unpaved','dirt','earth','ground','fine_gravel','gravel','sand','compacted')
                 or (not surface and hw!='pedestrian'))
        flags[idx] |= (1 if earth else 2)<<4
    return lookup(flags.items())

def compile_map():
    areas,nodes,ways = observations()
    mask,transport = masks(areas,nodes,ways)
    tiles = defaultdict(bytearray)
    counts = Counter()
    # Full chunks are mostly 1 or 2 and compress well. Keep the 5 m grid
    # aligned to game tiles, including west of the HK1980 origin.
    # A one-sample halo keeps shared vertex shading identical across tile edges.
    aligned = np.pad(mask[:,24:-8],((0,1),(0,1)))
    for j in range(mask.shape[0]//32):
        row = aligned[j*32:j*32+33]
        for i in np.flatnonzero(row[:,:-1].reshape(33,-1,32).any(axis=(0,2))):
            tiles[i-218,j-175] += row[:,i*32:i*32+33].tobytes()

    def emit(idx, kind, p, a=0, b=0, text=''):
        k = tile(*p[0])
        if not tiles[k]:
            tiles[k] += bytes(1089)
        tiles[k] += record(6, idx, [(x,0,z) for x,z in p], kind, a=a, b=b, name=text)
        counts[kind] += 1

    def wild(x,z):
        i,j = int((35000+x)/5), int((28000+z)/5)
        return 5<=i<12731 and 5<=j<9595 and (mask[j-5:j+6,i-5:i+6]&7).any()

    # Refer back to streets.hk for original polylines. Only steps are absent
    # there. The small ID dictionary is independent of the street tile cuts.
    main = {}
    near = []
    junctions = Counter()
    for idx,p,t in ways:
        hw = t.get('highway')
        if (hw not in TRAILS or t.get('indoor')=='yes' or t.get('area')=='yes'
            or t.get('tunnel','no')!='no' or t.get('access')=='private'):
            continue
        name = t.get('name:en','')
        special = name in WALKS
        if idx in SHEK_O_LINKS or idx == SHEK_O_STEPS:
            continue  # Applied as a unit below, including in an incremental bake.
        if not special and not any(ground(*v)>20 and wild(*v) for v in p[::max(1,len(p)//8)]):
            continue
        if t.get('bridge','no')!='no' and not special and name!="Sir Cecil's Ride":
            continue
        if idx==85201030:  # paved Findlay Path through the Lions Pavilion
            continue
        if hw=='steps':
            if t.get('level','0') not in ('','0','G') or 'covered' in t:
                continue
            width = re.match(r'[0-9]+(?:\.[0-9]+)?',t.get('width',''))
            width = min(3.2,max(.85,float(width[0]))) if width else 1.65
            start = 0
            for i,v in enumerate(p[1:],1):
                if i==len(p)-1 or np.linalg.norm(v-p[start])>=65:
                    emit(idx,1,p[start:i+1],width,1 if t.get('handrail')=='yes' else 0)
                    start = i
        else:
            surface = t.get('surface','')
            unpaved = surface in ('unpaved','dirt','earth','ground','fine_gravel','gravel','rock','sand','compacted')
            if special:
                main[idx] = 3
            elif unpaved or (not surface and (hw in ('path','track') or name=="Sir Cecil's Ride"
                               or idx in (123533051,895736951))):
                main[idx] = 1
            elif hw=='footway' and (name=="Sir Cecil's Ride" or (
                    ground(*p[0])>110 and not t.get('footway') and wild(*p[0]))):
                main[idx] = 2
            else:
                continue
        junctions.update((tuple(p[0]),tuple(p[-1])))
        near.append((sh.LineString(p), name, 1.69 if special else .875))
    print('Trails',Counter(main.values()),flush=True)
    # Store only cells visited by mountain ways. Sampling intermediate points
    # covers long ways without retaining a second set of map coordinates.
    dense = sh.get_coordinates(sh.segmentize([line for line,_,_ in near], 1.65))
    cells = np.floor(dense/5).astype('i4')
    i,j = cells.T
    valid = (i>=-7000)&(i<5736)&(j>=-5600)&(j<4000)
    i,j = i[valid],j[valid]
    blocked = transport[j+5600,i+7000]!=0
    code = (i[blocked].astype('u4')<<16)|(j[blocked].astype('u4')&65535)
    tiles[-32768,-32766] = np.unique(code).astype('<u4').tobytes()
    paths = sh.STRtree([p[0] for p in near])
    protected = [p for p,n in junctions.items() if n>1]
    for idx,pos,t in nodes:
        if ground(*pos)<15 or idx in (2131730508,14356246401):
            continue
        if t.get('man_made')=='survey_point' and t.get('survey_point:structure')=='pillar':
            emit(idx,2,[BEACON if idx==9871508651 else pos],text=t.get('ref',''))
            continue
        if t.get('natural') in ('rock','stone'):
            emit(idx,3,[pos])
            continue
        marker = t.get('information')=='route_marker' and re.fullmatch('[A-Z][0-9]{3}',t.get('ref',''))
        guide = t.get('information')=='guidepost'
        lookout = t.get('tourism')=='viewpoint'
        if not (marker or guide or lookout):
            continue
        road, name, w = near[paths.nearest(sh.Point(pos))]
        along = road.project(sh.Point(pos))
        anchor = np.array(road.interpolate(along).coords[0])
        if np.linalg.norm(pos-anchor)>10:
            continue
        tangent = np.array(road.interpolate(min(road.length,along+.65)).coords[0])-road.interpolate(max(0,along-.65)).coords[0]
        tangent /= max(.001,np.linalg.norm(tangent))
        right = tangent[::-1]*[-1,1]
        if np.dot(pos-anchor,right)<0:
            right *= -1
        p = anchor + right*max(w+.32,np.linalg.norm(pos-anchor))
        label = t.get('ref') if marker else t.get('name:en') or name
        if not label or len(label)>40:
            continue
        zh = t.get('name:zh','')
        if name=="Sir Cecil's Ride" and label==name:
            zh = '金督馳馬徑'
        if name=='Lugard Road' and label==name:
            zh = '盧吉道'
        emit(idx,4 if marker else 5,[p],*tangent,text=(zh+'|'+label if zh else label))
        protected.append(p)
    # Reserve low planting at trail junctions, signs and viewpoints. Keep
    # a compact sorted grid, avoiding a world-wide high-resolution raster.
    protected.extend([BEACON,(3331,4061),(3532,4427),(-1830,4521)])
    cells = set()
    for x,z in protected:
        for i in range(int(np.floor((x-2.8)/4)),int(np.floor((x+2.8)/4))+1):
            for j in range(int(np.floor((z-2.8)/4)),int(np.floor((z+2.8)/4))+1):
                cells.add(((i&65535)<<16)|(j&65535))
    tiles[-32768,-32767] = np.asarray(sorted(cells),dtype='<u4').tobytes()
    # streets.hk also contains some natural polygons as untyped green parks.
    # Skip those generic overlays where the habitat already supplies cover.
    parks = {idx for idx,kind,_,_ in raw('parks') if kind==1}
    cover = sorted({idx for idx,_,tag in areas if idx in parks and LAND.get(tag)})
    tiles[-32768,-32765] = np.asarray(cover,dtype='<u4').tobytes()
    tiles[-32768,-32768] = b''.join(struct.pack('<IB',idx,kind) for idx,kind in sorted(main.items()))
    tiles[-32768,-32764] = path_finishes(ways)
    tiles[-32768,-32763] = memberships(ways)
    shek_o_links(ways,tiles)
    print('Steps, beacons, rocks, posts, signs',counts,flush=True)
    pack('data/nature.hk.tmp',tiles)
    Path('data/nature.hk.tmp').replace('data/nature.hk')

def shek_o_links(ways,tiles):
    from inspect_tile import decode
    names = {idx:(p,t) for idx,p,t in ways if idx == SHEK_O_STEPS or idx in SHEK_O_LINKS}
    p,t = names[SHEK_O_STEPS]
    if t['highway'] != 'steps' or len(p) < 70:
        raise ValueError('Changed Shek O approach')
    # Keep one shared mitre across the tight bends. The grade bake
    # indexes every occupied tile, including the upper flight.
    k = tile(*p[0])
    raw = tiles.get(k) or bytes(1089)
    steps = record(6,SHEK_O_STEPS,[(x,0,z) for x,z in p],1,a=1.65)
    if steps not in raw:
        if any(f[3] == SHEK_O_STEPS for f in decode(raw[1089:])):
            raise ValueError('Changed Shek O steps, rebuild the nature layer')
        tiles[k] = raw + steps
    key = -32768,-32768
    main = dict(struct.iter_unpack('<IB',tiles[key]))
    for idx in SHEK_O_LINKS:
        q,t = names[idx]
        if t['highway'] != 'footway' or np.min(np.linalg.norm(p-q[0],axis=1)) > .2:
            raise ValueError('Disconnected Shek O footway')
        main[idx] = 2
    tiles[key] = b''.join(struct.pack('<IB',idx,kind) for idx,kind in sorted(main.items()))

def update_metadata(finishes,routes,shek_o):
    # Keep every terrain and route record of an existing release intact.
    # A full rebuild would also apply any local changes to the input DEM.
    import zlib
    source = Path('data/nature.hk').read_bytes()
    tiles = {}
    for j in range(struct.unpack_from('<I',source)[0]):
        x,z,start,size,raw = struct.unpack_from('<hhIII',source,4+16*j)
        tile = zlib.decompress(source[start:start+size])
        if len(tile)!=raw:
            raise ValueError(f'Corrupt nature tile {(x,z)}')
        tiles[x,z] = tile
    ways = observations()[2]
    if finishes:
        tiles[-32768,-32764] = path_finishes(ways)
    if routes:
        tiles[-32768,-32763] = memberships(ways)
    if shek_o:
        shek_o_links(ways,tiles)
    pack('data/nature.hk',tiles)

if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--finishes', action='store_true', help='Refresh only mapped path finishes')
    parser.add_argument('--routes', action='store_true', help='Refresh only long-distance trail membership')
    parser.add_argument('--shek-o', action='store_true', help='Include the surveyed Shek O stairway and approaches')
    args = parser.parse_args()
    if args.finishes or args.routes or args.shek_o:
        update_metadata(args.finishes,args.routes,args.shek_o)
    else:
        compile_map()
