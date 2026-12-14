"""Compile OSM and local public IMDF observations for the streamed blocks.hk parts.

PYTHONPATH=tools .venv/bin/python tools/interiors.py
Use --cache for source-keyed intermediates and --manifest to pin local inputs.
"""
import argparse
from collections import Counter, defaultdict
import hashlib
from pathlib import Path
import pickle
import re
import struct
import zlib

import numpy as np
import osmium as osm
import shapely as sh
from geo import llshape, pack, record, xy
from feature_bytes import expand_page
from osm import label
from city import shoptype

# Shared with src/interior_plan.hpp
BUILDING, ROOM, TENANT, PATH, HALL, OPENING, LIFT, WALL, LEVEL = range(50,59)
HOME, OFFICE, MALL, HOTEL, SCHOOL, MEDICAL, INDUSTRY, STORE = range(1,9)
USES = {}
for k, types in enumerate((
        'apartments residential house semidetached_house terrace bungalow dormitory villa detached',
        'office commercial civic bank government public',
        'mall shopping_centre department_store',
        'hotel hostel guest_house',
        'school college university kindergarten',
        'hospital clinic',
        'industrial warehouse shed garage garages service workshop factory storage_tank hut',
        'retail supermarket kiosk'),1):
    USES.update(dict.fromkeys(types.split(),k))
SPACES = dict(office=9,classroom=10,conference=11,meeting=11,apartment=12,bedroom=13,
              toilet=14,toilets=14,elevator=15,stairs=16,library=17,reception=18,storage=19,
              kitchen=21,clinic=22,doctors=22,dentist=22,lounge=23,restaurant=5,kiosk=2,shop=7,store=1)
AMENITIES = set('restaurant cafe pub bar fast_food ice_cream food_court bank pharmacy clinic doctors dentist toilets library bureau_de_change post_office'.split())

def levels(s):
    out=set()
    for part in (s or '').upper().replace('/F','').split(';'):
        part=part.strip()
        if part in ('G','GF','GROUND'):out.add(0)
        elif part in ('B','LG'):out.add(-1)
        elif part in ('M','UG'):out.add(1)
        elif re.fullmatch(r'(?:B|LG)\d+',part):out.add(-int(part.lstrip('BLG')))
        elif re.fullmatch(r'L?-?\d+(?:\.0+)?F?',part):out.add(int(float(part.lstrip('L').rstrip('F'))))
        elif m:=re.fullmatch(r'(-?\d+)-(-?\d+)',part):
            a,b=map(int,m.groups())
            out.update(range(max(-15,min(a,b)),min(140,max(a,b))+1))
    return sorted(n for n in out if -15<=n<=140)

def number(s):
    return int(m[0]) if (m:=re.match(r'\d+',s or '')) else 0

def collect():
    rows=[]
    factory=osm.geom.WKBFactory()
    class Extract(osm.SimpleHandler):
        def read(self,o,kind):
            t=o.tags
            typ=t.get('building:use') or t.get('building') or t.get('building:part')
            shop=t.get('shop')
            amen=t.get('amenity')
            room=t.get('room')
            indoor=t.get('indoor')
            hw=t.get('highway')
            use=USES.get(typ,0)
            if shop=='mall' or amen=='marketplace':use=MALL
            elif t.get('tourism') in ('hotel','hostel'):use=HOTEL
            elif amen in ('school','college','university','hospital'):use=USES[amen]
            top=number(t.get('building:levels'))
            below=number(t.get('building:levels:underground'))
            meta=(use or top or below) and indoor!='room' and typ not in ('roof','bridge','carport','construction')
            tag=None
            if indoor=='room' or room and kind!='n':tag=ROOM
            elif indoor=='level':tag=LEVEL
            elif indoor in ('wall','barrier'):tag=WALL
            elif hw=='elevator' and ('level' in t or indoor=='yes'):tag=LIFT
            elif indoor in ('corridor','area') or hw=='corridor' or (indoor=='yes' and hw in ('footway','pedestrian','path')):tag=HALL
            elif shop and shop not in ('mall','vacant','no') or amen in AMENITIES or 'office' in t and ('level' in t or 'name' in t):tag=TENANT
            elif kind=='n' and (t.get('door','no')!='no' or t.get('entrance','no') not in ('no','service','emergency')):tag=OPENING
            if not meta and not tag:return
            if kind=='n':
                if not o.location.valid():return
                g=sh.Point(xy(o.location.lon,o.location.lat))
            elif kind=='w':
                pts=[(n.lon,n.lat) for n in o.nodes if n.location.valid()]
                if len(pts)<2:return
                p=np.column_stack(xy(*map(np.array,zip(*pts))))
                g=sh.Polygon(p) if len(pts)>3 and o.is_closed() and tag!=WALL else sh.LineString(p)
            else:
                try:g=llshape(sh.from_wkb(factory.create_multipolygon(o)))
                except (RuntimeError,ValueError):return
            if not g.is_valid:g=sh.make_valid(g)
            if g.is_empty:return
            if g.geom_type in ('MultiPolygon','GeometryCollection'):g=max(g.geoms,key=lambda v:v.area)
            idx=o.orig_id() if kind=='r' else o.id
            if meta and (g.area>3 or use==MALL):
                rows.append((BUILDING,idx,use,top,below,label(t) if use in (MALL,HOTEL) else '',g))
            if not tag:return
            if tag==HALL and g.area==0:tag=PATH
            if tag==ROOM and g.area<.5:tag=TENANT
            if tag in (TENANT,LIFT):g=g.representative_point()
            if tag in (WALL,PATH) and g.length<.35 or tag in (HALL,LEVEL) and g.area<1:return
            typ=shop or amen
            sub=SPACES.get(typ,shoptype(typ)) if typ else SPACES.get(room,9 if 'office' in t else 20)
            if t.get('elevator')=='yes':sub=15
            name=label(t) or t.get('ref','')
            if tag==TENANT and not name and not (room or indoor or 'level' in t):return
            ls=levels(t.get('level') or t.get('level:ref') or t.get('floor'))
            if 'repeat_on' in t:ls=sorted(set(ls+levels(t['repeat_on'])))
            for level in ls or [0]:
                rows.append((tag,idx,sub,level,int(bool(ls)),name,g))
        def node(self,n):
            if len(n.tags):self.read(n,'n')
        def way(self,w):
            if len(w.tags):self.read(w,'w')
        def area(self,a):
            if not a.from_way() and len(a.tags):self.read(a,'r')
    Extract().apply_file('raw/hong-kong-latest.osm.pbf',locations=True)
    return rows

def buildings():
    # Streaming sequential read, avoiding one directory scan per tile.
    buf=Path('data/blocks.hk').read_bytes()
    n,=struct.unpack_from('<I',buf)
    info=[];polys=[]
    for x,z,off,size,_ in struct.iter_unpack('<hhIII',buf[4:4+16*n]):
        b=expand_page(zlib.decompress(buf[off:off+size]))
        i=0
        while i<len(b):
            k,style,storeys,idx,lo,hi,count,nb=struct.unpack_from('<BBHIffHH',b,i)
            assert k==1
            name=b[i+20:i+20+nb].decode()
            i+=20+nb
            p=np.frombuffer(b,dtype='<f4',count=3*count,offset=i).reshape(-1,3)
            i+=count*12
            shops,=struct.unpack_from('<H',b,i);i+=2
            for _ in range(shops):i+=9+struct.unpack_from('<H',b,i+7)[0]
            info.append(((x,z),idx,float(p[0,0]),float(p[0,2]),style,storeys,name,hi-lo))
            polys.append(sh.Polygon(p[:,::2]))
    return info,np.array(polys)

def assign(rows,info,polys):
    tree=sh.STRtree(polys)
    pts=sh.point_on_surface([r[-1] for r in rows])
    hits=defaultdict(list)
    for i,j in zip(*tree.query(pts,predicate='intersects')):hits[i].append(j)
    areas=sh.area(polys)
    # A tenant may sit in a podium below several distinct tower geometries.
    # A building outline, by comparison, wants the closest matching footprint.
    meta={}
    by_floor=defaultdict(lambda:defaultdict(list))
    for i,(tag,idx,use,top,below,name,g) in enumerate(rows):
        if tag!=BUILDING:continue
        options=hits[i]
        if not options:continue
        def score(j):
            return abs(np.log(max(1,g.area)/max(1,areas[j]))) + (0 if not use else -.1) - (1 if use==MALL and info[j][4]==2 else 0)
        j=min(options,key=lambda j:(score(j),j))
        s=score(j)-(4 if use==MALL else 0)
        if j not in meta or s<meta[j][0]:meta[j]=(s,use,top,below,name)
    for i,row in enumerate(rows):
        tag,idx,sub,level,explicit,name,g=row
        if tag==BUILDING:continue
        options=hits[i]
        if not options and tag not in (HALL,PATH,WALL,LEVEL):
            j=tree.nearest(pts[i])
            if polys[j].distance(pts[i])<(2.1 if explicit or tag==OPENING else 1.2):options=[j]
        if not options:continue
        def score(j):
            style,storeys,_,h=info[j][4:]
            mall=meta.get(j,(0,0))[1]==MALL
            return ((max(storeys,h/3.3)<level+.5)*3+ (areas[j]<g.area*.6)*4 -
                    mall*2 - (style==2 and level<=4)*1.25,areas[j],j)
        j=min(options,key=score)
        by_floor[j][level].append(row)
    return meta,by_floor

def pieces(g):
    if g.geom_type in ('Polygon','LineString'):
        if not g.is_empty:yield g
    elif hasattr(g,'geoms'):
        for p in g.geoms:yield from pieces(p)

def front(poly,shell,obstacles,halls,doors):
    # Positive x/z orientation. Prefer a surveyed door, then a long edge
    # looking into a corridor instead of a common wall or outside the shell.
    c=poly.exterior.coords
    best=(-1e6,0,.5)
    for i,(a,b) in enumerate(zip(c,c[1:])):
        edge=sh.LineString([a,b])
        length=edge.length
        if length<.8:continue
        dx,dz=(b[1]-a[1])/length,(a[0]-b[0])/length
        choices=[(.5,False)]
        for door in doors:
            if edge.distance(door)<.3:choices.append((float(edge.project(door,normalized=True)),True))
        for t,explicit in choices:
            t=max(min(.5,.6/length),min(t,max(.5,1-.6/length)))
            p=edge.interpolate(t,normalized=True)
            test=sh.Point(p.x+dx*.7,p.y+dz*.7)
            free=shell.contains(test) and not len(obstacles.query(test,predicate='intersects'))
            near=halls.distance(test) if not halls.is_empty else 8
            score=free*100+explicit*25+min(length,5)-min(12,near)
            best=max(best,(score,i,t))
    return best[1:]

def compile_floor(rows,shell,level):
    obs=[]
    for tag,idx,sub,_,_,name,g in rows:
        if tag in (TENANT,OPENING,LIFT):obs.append([tag,idx,sub,name,g]);continue
        for p in pieces(g.intersection(shell)):
            if p.geom_type=='Polygon':
                if p.area<.65:continue
                p=sh.orient_polygons(p.simplify(.065))
            elif tag not in (PATH,WALL) or p.length<.35:continue
            obs.append([tag,idx,sub,name,p])
    rooms=[r for r in obs if r[0]==ROOM]
    obstacles=sh.STRtree([r[-1] for r in rooms])
    halls=sh.union_all([g for tag,_,_,_,g in obs if tag in (HALL,PATH)])
    doors=[g for tag,_,_,_,g in obs if tag==OPENING]
    for r in list(obs):
        if r[0]!=TENANT:continue
        for j in obstacles.query(r[-1],predicate='intersects'):
            unit=rooms[j]
            if unit[2]==20 or unit[2]==7:unit[2]=r[2]
            if not unit[3] or len(unit[3])<=5 and any(c.isdigit() for c in unit[3]):
                unit[3]=' '.join(filter(None,[unit[3],r[3]]))
            elif r[3] and r[3] not in unit[3]:continue
            obs.remove(r);break
    for tag,idx,sub,name,g in obs:
        a,b=front(g,shell,obstacles,halls,doors) if tag==ROOM else (0,0)
        p=g.exterior.coords[:-1] if g.geom_type=='Polygon' else g.coords
        yield tag,record(tag,idx,[(x,0,z) for x,z in p],sub,level+512,a,b,name)

def digest(paths):
    h = hashlib.sha256()
    for path in paths:
        with path.open('rb') as stream:
            h.update(hashlib.file_digest(stream, 'sha256').digest())
    return h.hexdigest()[:20]


def osm_base(cache):
    # This is a trusted, local development cache. Include both inputs and
    # extraction code in the key. An older osm.pickle cannot be mistaken
    # for the current snapshot, even after a block or PBF replacement.
    if cache:
        tools = Path(__file__).parent
        fingerprint = digest([Path('data/blocks.hk'), Path('raw/hong-kong-latest.osm.pbf'),
                              *(tools / name for name in ('interiors.py', 'osm.py', 'geo.py', 'city.py'))])
        target = cache / ('osm-' + fingerprint + '.pickle')
        if target.is_file():
            with target.open('rb') as stream:
                return pickle.load(stream)
    rows = collect()
    print('Observed', Counter(r[0] for r in rows), flush=True)
    info, polys = buildings()
    meta, floors = assign(rows, info, polys)
    base = info, polys, meta, {j: dict(levels) for j, levels in floors.items()}
    if cache:
        cache.mkdir(exist_ok=True, parents=True)
        tmp = target.with_suffix('.tmp')
        with tmp.open('wb') as stream:
            pickle.dump(base, stream, protocol=5)
        tmp.replace(target)
    return base


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache', action='store_true', help='reuse source-keyed local intermediates')
    parser.add_argument('--osm-only', action='store_true', help='omit all IMDF observations')
    parser.add_argument('--output', type=Path, default=Path('data/indoor.hk'))
    parser.add_argument('--report', type=Path, help='local JSON coverage and per-venue diagnostics')
    parser.add_argument('--manifest', type=Path, help='record the exact offline inputs and pack digest')
    parser.add_argument('--replay', type=Path, help='use just the verified archives in this manifest')
    parser.add_argument('--verbose', action='store_true')
    args = parser.parse_args()
    cache = Path('raw/venue-layout/cache') if args.cache else None
    if args.osm_only and (args.replay or args.manifest or args.report):
        parser.error('Venue reports and snapshots require IMDF observations')
    info, polys, meta, floors = osm_base(cache)
    print(len(info), 'parts', flush=True)
    additions = {}
    if not args.osm_only:
        from venue_import import compile_venue_floor, import_venues, report, write_manifest
        inputs = [Path(__file__).with_name(name) for name in ('venue_import_imdf.py', 'geo.py', 'venues.py')]
        extraction = cache / digest(inputs) if cache else None
        result = import_venues(info, polys, meta, floors, extraction, args.replay)
        additions = result[0]
    tiles = defaultdict(bytearray)
    stats, uses = Counter(), Counter()
    room_floors = total_floors = venue_room_floors = 0
    for j in sorted(set(meta) | set(floors)):
        key, idx, x, z, style, storeys, label, h = info[j]
        _, use, top, below, name = meta.get(j, (0, 0, 0, 0, ''))
        observed = floors.get(j, {})
        extra = additions.get(j, {})
        if use == STORE and polys[j].area > 650:
            use = MALL
        if observed and not use and sum(r[0] == ROOM and r[2] < 9 for fl in observed.values() for r in fl) > 4:
            use = MALL
        if not (use or below or top or observed or extra):
            continue
        uses[use] += 1
        tiles[key] += record(BUILDING, idx, [(x,0,z)], use, min(140,top), min(15,below), 0, name if name != label else '')
        if not observed and not extra:
            continue
        shell = polys[j]
        if not shell.is_valid:
            shell = sh.make_valid(shell)
        for level in sorted(set(observed) | set(extra)):
            items = observed.get(level, [])
            more = []
            if level in extra:
                items, more = compile_venue_floor(extra[level], shell, level, items)
                venue_room_floors += any(tag == ROOM for tag, _ in more)
                if not more:
                    for source, _, _ in extra[level].outlines:
                        source.levels.pop((j, level), None)
            before = stats[ROOM]
            packed = list(compile_floor(items, shell, level)) if items else []
            for tag, b in packed + more:
                tiles[key] += b
                stats[tag] += 1
            total_floors += bool(packed or more)
            room_floors += stats[ROOM] > before
            if args.verbose and stats[ROOM] > before:
                print('Units', stats[ROOM]-before, key, idx, level, label, name, use, flush=True)
    print('Uses', uses, 'retained', stats, 'observed floors', total_floors, 'room floors', room_floors)
    if not args.osm_only:
        result[-1]['merged'] = dict(block_parts=len(info), observed_floors=total_floors,
                                    room_floors=room_floors, rooms=stats[ROOM],
                                    venue_room_floors=venue_room_floors, features=stats)
        report(result, info, args.report)
    args.output.parent.mkdir(exist_ok=True, parents=True)
    pack(args.output, tiles)
    if args.manifest:
        write_manifest(result[-1], args.output, args.manifest)


if __name__ == '__main__':
    main()
