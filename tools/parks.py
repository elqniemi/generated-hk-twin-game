"""Small public park tree and OSM ball-court pack for Harbour."""
from collections import Counter, defaultdict
from pathlib import Path
import math
import pickle
import re
import hashlib
import numpy as np
import osmium as osm
import pyogrio as ogr
import shapely as sh
from scipy.spatial import cKDTree
from survey import ROOT, extract
from geo import T, xy, llshape, dem, ground, tile, record, pack, hkshape

SOURCE = Path('raw/hong-kong-latest.osm.pbf')
CACHE = Path('raw/park-observations.pickle')
TREES = 'lcsd_rcd_1730101435734_98947'
SPORTS = {'tennis':1, 'basketball':2, 'soccer':3, 'football':3, 'futsal':3,
          'volleyball':4, 'badminton':5, 'netball':6, 'handball':7, 'hockey':8,
          'field_hockey':8, 'pickleball':9}

def observations():
    digest = hashlib.file_digest(SOURCE.open('rb'), 'sha256').hexdigest()
    if CACHE.exists():
        with CACHE.open('rb') as f:
            if pickle.load(f) == digest:
                return pickle.load(f)
    courts, trees, fences, other = [], [], [], []
    factory = osm.geom.WKBFactory()
    for o in osm.FileProcessor(str(SOURCE)).with_locations().with_areas():
        tags = o.tags
        if not tags:
            continue
        if tags.get('level','0') not in ('0','0.0','G') or tags.get('layer','0') != '0':
            continue
        if tags.get('indoor') == 'yes' or tags.get('location') in ('roof','rooftop','underground'):
            continue
        if o.is_area() and tags.get('leisure') in ('pitch','playground','swimming_pool','track'):
            try:
                shape = llshape(sh.from_wkb(factory.create_multipolygon(o)))
            except RuntimeError:
                continue
            if not sh.is_valid(shape):
                shape = sh.make_valid(shape)
            for pg in sh.get_parts(shape):
                if pg.geom_type != 'Polygon' or pg.area < 6:
                    continue
                dest = courts if tags.get('leisure') == 'pitch' else other
                dest.append((o.orig_id(),pg,dict(tags)))
        elif o.is_way() and tags.get('barrier') in ('fence','hedge','railing'):
            pts = [(n.lon,n.lat) for n in o.nodes if n.location.valid()]
            if len(pts) >= 2:
                line = sh.LineString(np.column_stack(xy(*map(np.array,zip(*pts)))))
                fences.append((o.id,line,dict(tags)))
        elif o.is_node() and tags.get('natural') == 'tree':
            trees.append((o.id,xy(o.location.lon,o.location.lat),dict(tags)))
    results = (courts, trees, fences, other)
    with CACHE.open('wb') as f:
        pickle.dump(digest,f)
        pickle.dump(results,f)
    return results

def category(name):
    g = name.casefold().split()[0] if name.strip() else ''
    if g in ('ficus','albizia','terminalia','cinnamomum','delonix','bischofia'):return 1
    if g in ('livistona','cocos','phoenix','roystonea','archontophoenix','areca','veitchia',
             'trachycarpus','syagrus','chrysalidocarpus','wodyetia','caryota','washingtonia',
             'hyophorbe','dypsis','ptychosperma','rhapis','ravenala','bismarckia'):return 2
    if g in ('bauhinia','lagerstroemia','tabebuia','bombax','spathodea','callistemon'):return 3
    if g in ('juniperus','araucaria','pinus','casuarina','cupressus','podocarpus'):return 4
    if g in ('melaleuca','eucalyptus','acacia'):return 5
    return 0


def plant(tiles):
    # LCSD's tree points have original grid coordinates and scientific
    # names, but no dimensions. Learn a joint distribution from measured
    # Hong Kong trees. Never replace a measured tree with its estimate.
    if not (ROOT/'parktrees'/'Trees_Major_Parks.gpkg').exists():
        extract('parktrees', TREES)
    tree = ogr.read_dataframe(next((ROOT/'parktrees').glob('*.gpkg')),read_geometry=False)
    ref = ogr.read_dataframe(next((ROOT/'trees').glob('*.gpkg')),
                             columns=['HEIGHT','SPREAD','DBH','SPEC_TYPE'])
    xyref = sh.get_coordinates(sh.centroid(hkshape(ref.geometry.to_numpy())))
    assert ref.crs.to_epsg()==2326 and len(xyref)==len(ref)
    nearest = cKDTree(xyref)
    groups=defaultdict(list)
    for h,w,d,name in zip(ref.HEIGHT,ref.SPREAD,ref.DBH,ref.SPEC_TYPE):
        if not (2 <= h <= 28 and 1 <= w <= 24 and 85 <= d <= 1400):continue
        genus = str(name).strip().lower().partition(' ')[0]
        for key in (genus,category(str(name))):
            groups[key].append((float(h),float(w),int(d)))
    for group in groups.values():group.sort()
    points=np.column_stack((tree.X.to_numpy(float)-835000,820000-tree.Y.to_numpy(float)))
    near = nearest.query(points)[0]
    seen=set()
    counts=Counter()
    for (x,z),distance,species in zip(points,near,tree.Scientific_Name):
        key=round(x,2),round(z,2)
        if key in seen or distance < 1.1:continue
        seen.add(key)
        name=' '.join(species.split())
        genus=name.partition(' ')[0].lower()
        kind=category(name)
        raw=f"{key[0]:.2f}/{key[1]:.2f}/{name}".encode()
        ident=int.from_bytes(hashlib.sha256(raw).digest()[:4],'little')
        use=genus if len(groups[genus])>=15 else kind
        group=groups[use]
        h,w,d=group[ident%len(group)]
        # Avoid impossibly squat or wide palms on sparse empirical samples.
        if kind==2:
            h=max(3.2,h)
            w=min(max(2.4,w),min(8.2,h*.85))
        counts[kind]+=1
        tiles[tile(x,z)]+=record(70,ident,[(x,0,z)],kind,d,h,w,name)
    print('Park trees',sum(counts.values()),'of',len(points),'areas',
          tree.Location_in_English.str.strip().nunique(),dict(counts),flush=True)


def pitch_features(tiles,courts,fences,other):
    from inspect_tile import all_tiles
    # Reject podium, indoor and rooftop observations which would intersect
    # a real building at grade. The most detailed building shapes are split
    # spatially in blocks.hk so this also catches non-OSM footprints.
    candidates=np.asarray([pt for _,pt,_ in courts+other],dtype=object)
    query=sh.STRtree(candidates)
    blocked=np.zeros(len(candidates),dtype=bool)
    for key,parts in all_tiles('blocks'):
        for k,t,fl,idx,a,b,name,pts,extra in parts:
            if k!=1 or len(pts)<3 or t>=10 or b-a<2.1:continue
            g=sh.Polygon(pts[:,[0,2]])
            for j in query.query(g):
                if blocked[j]:continue
                if not g.is_valid:g=g.buffer(0)
                c=candidates[j]
                if g.intersection(c).area>c.area*.11 or g.contains(c.centroid):
                    blocked[j]=True
    accepted=[]; rejected=Counter();stats=Counter()
    for j,(idx,g,t) in enumerate(courts):
        sports=re.split(r'[;,]',(t.get('sport') or '').strip().lower())
        kind=next((SPORTS[s.strip()] for s in sports if s.strip() in SPORTS),0)
        if not kind:rejected['no markings known']+=1;continue
        if blocked[j]:rejected['building']+=1;continue
        rect=g.minimum_rotated_rectangle
        if rect.area<=25 or g.area/rect.area<.825:rejected['shape']+=1;continue
        corners=sh.get_coordinates(rect)[:4]
        edges=np.roll(corners,-1,axis=0)-corners
        dims=np.linalg.norm(edges,axis=1)
        w,l=min(dims),max(dims)
        if l>136 or w>93 or w<3.75 or l<7.6:rejected['size']+=1;continue
        x,z=corners.mean(0)
        heights=[ground(xx,zz) for xx,zz in [*corners,(x,z)]]
        if max(heights)-min(heights)>min(4.5,max(1.8,l*.073)) or min(heights)<.8:
            rejected['grade']+=1;continue
        vec=edges[np.argmax(dims)]/l
        if vec[0]<0 or (abs(vec[0])<1e-4 and vec[1]<0):vec=-vec
        surface=t.get('surface','')
        paint={'grass':1,'artificial_turf':2,'sand':3,'clay':4,'concrete':5,
               'asphalt':6,'rubbercrumb':7,'acrylic':8}.get(surface,0)
        flags=paint | (16 if t.get('lit')=='yes' else 0)
        pts=[(x,0,z),(x+vec[0]*10,0,z+vec[1]*10)]
        tiles[tile(x,z)]+=record(71,idx,pts,kind,flags,w,l)
        accepted.append(g);stats[kind]+=1
    print('Courts',sum(stats.values()),dict(stats),'omitted',dict(rejected),flush=True)
    # OSM fences and hedges around sports and play areas. Retain the
    # surveyed alignment and openings. Use conventional heights if untagged.
    sports=sh.STRtree(accepted)
    seen=set();length=0
    for idx,line,t in fences:
        if idx in seen or line.length>650 or line.length<.4:continue
        if not len(sports.query(line,predicate='dwithin',distance=5)):continue
        seen.add(idx)
        kind={'hedge':1,'railing':2}.get(t.get('barrier'),3)
        if t.get('fence_type') in ('bars','railing','metal_bars'):kind=2
        height={1:1.04,2:1.11,3:3.72}[kind]
        tag=t.get('height','')
        if re.fullmatch(r'\d+\.?\d*\s*m?',tag):height=float(tag.rstrip('m '))
        height=float(np.clip(height,.42,7))
        points=sh.get_coordinates(line.simplify(.11))
        for (x,z),(u,v) in zip(points,points[1:]):
            if math.hypot(u-x,v-z)<.15:continue
            length+=math.hypot(u-x,v-z)
            tiles[tile((x+u)*.5,(z+v)*.5)]+=record(72,idx,[(x,0,z),(u,0,v)],kind,0,height)
    print(len(seen),'mapped barriers,',round(length),'metres',flush=True)
    # These are the labelled facilities at ground level. Preserve the OSM
    # polygon, not an axis aligned substitute for an irregular pool.
    pools=0
    for j,(idx,g,t) in enumerate(other,len(courts)):
        if blocked[j] or t.get('leisure')!='swimming_pool' or not 27<g.area<12500:continue
        xy=sh.get_coordinates(g.simplify(.11).exterior)[:-1]
        if not 3<=len(xy)<240:continue
        y=[ground(x,z) for x,z in xy]
        if max(y)-min(y)>.95 or min(y)<.8:continue
        if g.interiors:continue
        x,z=g.centroid.coords[0]
        tiles[tile(x,z)]+=record(73,idx,[(a,0,b) for a,b in xy],0,0,float(g.area))
        pools+=1
    print('Outdoor pools',pools,flush=True)


if __name__=='__main__':
    tiles=defaultdict(bytearray)
    courts, trees, fences, other=observations()
    plant(tiles)
    pitch_features(tiles,courts,fences,other)
    pack('data/parks.hk',tiles)
