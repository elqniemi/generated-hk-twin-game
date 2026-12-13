"""Combine the station unit polygons with actual walks and vertical links.
Floor vertices and walk elevations remain in HKPD. Polygon operations use metres.
"""
from geo import *
from city import parts,valid
import pyogrio as ogr
import re,csv,itertools
from collections import defaultdict, Counter
def name(p):
    p=p or {}
    return '|'.join(filter(None,[p.get('zh'),p.get('en')]))
def position(c):
    x,z=xy(*c[:2]);return (x,c[2],z)
def lines(g):
    if g.geom_type in ('LineString','LinearRing'):
        if g.length>.15:yield g
    elif hasattr(g,'geoms'):
        for p in g.geoms:yield from lines(p)
def key(s):return re.sub('[^a-z]','',s.lower().replace("tseun","tsuen"))
def coords(g,y):
    return [(x,y,z) for x,z in g.coords]
def polydata(g,y):
    pts=[];out=[]
    for r in [g.exterior,*g.interiors]:
        pts+=coords(r,y)[:-1];out.append(len(pts))
    return pts,struct.pack('<H'+'H'*len(out),len(out),*out)
def make():
    records=json.load(open('raw/maps/manifest.json'))['resources']
    numbered=json.load(open('raw/mtr_data_complete.json'))
    bindings=list(csv.DictReader(open('raw/join/mtr_platform_join.csv')))
    df=ogr.read_dataframe('raw/station.gpkg',columns=['terminal_name_en','FeatureType','Location','AliasNameEN','PedestrianRouteID','TerminalID'])
    stationgroups={key(n):group for n,group in df.groupby('terminal_name_en')}
    tiles=defaultdict(bytearray)
    counts=Counter()
    network=defaultdict(list)
    for row in list(csv.reader(open('raw/mtr_lines_and_stations.csv',encoding='utf-8-sig')))[1:]:
        if len(row)>2 and row[1].endswith('DT'):network[row[0]+' '+row[1]].append(row[2])
    with open('data/lines.txt','w') as f:
        for route,stops in network.items():print(route.split()[0],*stops,file=f)
    out=open('data/stations.txt.tmp','w')
    for num,m in enumerate(records):
        folder=Path('raw')/m['extracted_to']
        folder=next(folder.rglob('unit.geojson')).parent
        def features(n):
            if not (folder/(n+'.geojson')).exists():return []
            return json.loads((folder/(n+'.geojson')).read_bytes().decode('utf-8-sig'))['features']
        joined=[r for r in bindings if r['venue_id']==m['venue_id']]
        info=joined[0];code=info['station_code']
        df=stationgroups[key(m['venue_name_en'])]
        yfloor=defaultdict(list);tracks=defaultdict(list);platforms=defaultdict(list);shops=defaultdict(list)
        entries=[];amen=[];numbered_points=[];walks=[];ramps=[];lifts=[];pads=[]
        units={u['id']:name(u['properties'].get('name')) for u in features('unit')}
        stores={u['properties'].get('unit_id'):name(u['properties'].get('name')) for u in features('occupant')}
        for u in features('unit'):
            p=u['properties']; c=p['category'];n=units[u['id']];geom=sh.geometry.shape(u['geometry'])
            if geom.is_empty:continue
            y=round(sh.get_coordinates(geom,include_z=True)[0,2],2)
            g=valid(llshape(geom).simplify(.035))
            if 'railway track' in n.lower() or 'track' in n.lower():tracks[y].append((g,name(p.get('alt_name'))))
            if c in ('platform','walkway','lobby','unenclosedarea','waitingarea','concourse','openarea') and p.get('restriction')!='restricted':
                yfloor[y].append(g)
                if c=='platform':platforms[y].append(g)
            if u['id'] in stores:shops[y].append((g,stores[u['id']]))
        for u in features('amenity'):
            p=u['properties'];c=p['category'];n=name(p.get('name'))
            if not u['geometry'] or len(u['geometry']['coordinates'])!=3:continue
            pos=position(u['geometry']['coordinates'])
            if c=='platform' and re.search(r'Platform\s*[0-9]',n,re.I):numbered_points.append((pos,n))
            if c=='entry' and 'Exit ' in n:entries.append((pos,n))
            if c in ('information','vendingmachine','faregate','defibrillator','elevator','mailbox'):amen.append((pos,c,n))
        for row in df.itertuples():
            for line in row.geometry.geoms:
                path=[xyz(*p) for p in line.coords]
                walks.append((path,row.FeatureType,row.Location,row.AliasNameEN))
                for p,q in zip(path,path[1:]):
                    h=abs(q[1]-p[1]);l=math.hypot(q[0]-p[0],q[2]-p[2])
                    if h>.26 and row.FeatureType==10:lifts.append((p,q));continue
                    if h>.24 and l>.2 and (row.FeatureType in (8,11,12) or h/l>.105):
                        ramps.append((p,q,row.FeatureType))
        # Fold nearly level route segments into room footprints. This also covers
        # corridors without a public unit polygon and short gaps at unit boundaries.
        levels=sorted(yfloor)
        def snap(y,dist=.65):
            t=min(levels,key=lambda s:abs(s-y),default=y)
            return t if abs(t-y)<dist else round(y*5)/5
        centres=defaultdict(list)
        for path,typ,loc,n in walks:
            for p,q in zip(path,path[1:]):
                if abs(q[1]-p[1])>.35:continue
                y=snap((q[1]+p[1])*.5)
                centres[y].append(sh.LineString([(p[0],p[2]),(q[0],q[2])]))
        for y,ls in centres.items():
            yfloor[y].append(sh.buffer(sh.MultiLineString(ls),1.12,quad_segs=3))
        # A platform arrival is a horizontal public route on the platform plane,
        # preferably well inside the mapped polygon, never the projected stair midpoint.
        options=[]
        for path,typ,loc,n in walks:
            if typ!=1:continue
            for p,q in zip(path,path[1:]):
                if abs(q[1]-p[1])>.18:continue
                x,y,z=np.mean([p,q],axis=0);pt=sh.Point(x,z)
                options.append((x,y,z,loc,n))
        if not platforms:
            for r in joined:
                y=round(float(r['platform_centroid_lat']),5)
                target=xy(float(r['platform_centroid_lon']),float(r['platform_centroid_lat']))
                preferred=[p for p in options if 'platform' in str(p[4]).lower()] or options
                pos=min(preferred,key=lambda p:math.hypot(target[0]-p[0],target[1]-p[2]))
                platforms[snap(pos[1])].append(sh.Point(pos[0],pos[2]).buffer(4))
        for y,pp in platforms.items():
            for pg in pp:
                centre=pg.centroid
                # Prefer a long view along a clear side aisle rather than facing a stair enclosure.
                rect=pg.minimum_rotated_rectangle
                e=max(itertools.pairwise(rect.exterior.coords),key=lambda ab:math.dist(*ab))
                direction=np.subtract(e[1],e[0]);direction/=np.linalg.norm(direction)
                ranked=[(abs(h-y)*25+math.hypot(x-centre.x,z-centre.y)*.035+pg.distance(sh.Point(x,z))*10- min(pg.boundary.distance(sh.Point(x,z)),3),x,h,z) for x,h,z,loc,n in options if abs(h-y)<2]
                if not ranked:continue
                def view_score(item):
                    score,x,h,z=item
                    if score>8:return score+100
                    ray=sh.LineString([np.array([x,z])+direction*d for d in (-8,22)])
                    return score+(.0 if pg.contains(ray) else 6.)
                _,x,h,z=min(ranked,key=view_score)
                rect=pg.minimum_rotated_rectangle
                e=max(itertools.pairwise(rect.exterior.coords),key=lambda ab:math.dist(*ab))
                heading=math.atan2(e[1][0]-e[0][0],e[0][1]-e[1][1])
                pads.append((x,y,z,heading,pg.area))
        if not pads:
            raise RuntimeError(code+' missing arrival')
        x,y,z,heading,_=max(pads,key=lambda p:p[-1])
        data=numbered['stations'].get(code)
        exits=[(position([e['coordinates'][k] for k in ('lon','lat','z')]),e['name_en']) for e in numbered['exits'].values() if e['venue_id']==m['venue_id']]
        # Named openings supply real widths and orientation, including Lok Ma
        # Chau's Exit A which has no matching point in the entrance catalogue.
        openings=[]
        for u in features('opening'):
            p=u['properties'];label=(p.get('name') or {}).get('en') or ''
            if not label.startswith('Exit ') or p.get('category')!='pedestrian.principal':continue
            if (u.get('geometry') or {}).get('type')!='LineString':continue
            pts=[position(c) for c in u['geometry']['coordinates'] if len(c)==3]
            if len(pts)<2 or math.dist(pts[0],pts[-1])<.5:continue
            openings.append((tuple(np.mean([pts[0],pts[-1]],axis=0)),label,pts[0],pts[-1]))
        entries=exits or entries
        for p,n,a,b in openings:
            if not any(n==nm and math.dist(q,p)<8 for q,nm in entries):entries.append((p,n))
        entries.sort(key=lambda en:en[1])
        dest=entries[0][0] if entries else (x,ground(x,z),z)
        print(code,info['station_name_zh'],info['station_name_en'],','.join(sorted({r['line_code'] for r in joined})),x,y,z,heading,*dest,sep='\t',file=out)
        def emit(k,pts,sub=0,flags=0,a=0,b=0,n='',extra=b''):
            if not len(pts):return
            counts[k]+=1
            tiles[num,0]+=record(k,num,pts,sub,flags,a,b,n,extra)
        # Keep the original route lines for navigation. Each level has separate floor
        # and ceiling openings so a staircase can be viewed continuously from either end.
        holes=defaultdict(list);above=defaultdict(list);doors=defaultdict(list)
        for p,q,typ in ramps:
            if p[1]>q[1]:p,q=q,p
            ln=sh.LineString([(p[0],p[2]),(q[0],q[2])]);w=1.6 if typ==8 else 2.26
            for fy in yfloor:
                if p[1]-.38<=fy<=q[1]+.38:
                    # Only remove walls near the landing on this floor.
                    dh=max(.01,q[1]-p[1])
                    def segment(start,end):
                        return sh.LineString([ln.interpolate(max(0,min(1,t)),normalized=True) for t in (start,end)])
                    u=(fy-p[1])/dh
                    doors[fy].append(segment(u-.58/dh,u+.58/dh).buffer(w*.5+.15))
                    if fy>p[1]+.38:holes[fy].append(segment(u-2.85/dh,u+.08/dh).buffer(w*.50,cap_style=2))
                    if fy<q[1]-.38:above[fy].append(segment(u+.28/dh,u+3.69/dh).buffer(w*.5+.04,cap_style=2))
            near=min([math.hypot(q[0]-ep[0],q[2]-ep[2])+abs(q[1]-ep[1])*3 for ep,_ in entries],default=1e6)
            emit(9,[p,q],typ,int(near<9 and abs(q[1]-ground(q[0],q[2]))<4),w)
        for p,q in lifts:emit(11,[p,q])
        for pos,n in entries:
            border=min((item for item in openings if item[1]==n and math.dist(pos,item[0])<8),
                       key=lambda item:math.dist(pos,item[0]),default=None)
            if border:
                pos,_,a,b=border
                emit(10,[pos,a,b],1,1,math.dist(a,b),0,n)
                gap=sh.LineString([(a[0],a[2]),(b[0],b[2])]).buffer(.45)
            else:
                emit(10,[pos],1,0,0,0,n)
                gap=sh.Point(pos[0],pos[2]).buffer(2.35)
            for fy in yfloor:
                if abs(fy-pos[1])<1.6:doors[fy].append(gap)
        for pos,c,n in amen:emit(10,[pos],['information','vendingmachine','faregate','defibrillator','elevator','mailbox'].index(c)+2,0,0,0,n)
        for pos,n in numbered_points:emit(10,[pos],8,0,0,0,n)
        for path,t,l,n in walks:emit(12,path,t,l,0,0,n)
        for y,pieces in yfloor.items():
            if not pieces:continue
            geom=sh.union_all(pieces,grid_size=.025).buffer(.07,quad_segs=2).buffer(-.07,quad_segs=2).simplify(.06)
            if geom.is_empty:continue
            platform=any(abs(y-f)<.45 for f in platforms)
            flags=int(platform)
            height=3.68 if platform else 3.25
            track_edges=[item for z,group in tracks.items() if abs(z-y)<1.55 for item in group]
            labels=[(sh.Point(pos[0],pos[2]),n) for pos,n in numbered_points if abs(pos[1]-y)<1.55]
            for part in parts(geom):
                for sub,cut in enumerate((holes[y],above[y])):
                    surface=part.difference(sh.union_all(cut)) if cut else part
                    for polygon in parts(surface):
                        pts,extra=polydata(polygon,y)
                        if len(pts)>=3:emit(7,pts,sub,flags,height,0,'',extra)
                wall=part.boundary
                if doors[y]:wall=wall.difference(sh.union_all(doors[y]))
                for line in lines(wall):
                    for a,b in itertools.pairwise(line.simplify(.12).coords):
                        if math.dist(a,b)<.06:continue
                        mid=sh.Point((a[0]+b[0])/2,(a[1]+b[1])/2)
                        sub=0;n=''
                        for g,nm in track_edges:
                            if g.distance(mid)<1.55:sub=1;n=re.sub(r'([0-9])(?=[A-Za-z])',r'\1 ',nm).replace('Lineto','Line to').replace('Platform1','Platform 1').replace('Platform2','Platform 2').replace('Platform3','Platform 3').replace('Platform4','Platform 4');break
                        # Nam Cheong's platform 4 amenity is on a boundary with
                        # no corresponding track polygon. Select its parallel edge.
                        if code=='NAC' and platform and not sub:
                            for q,nm in labels:
                                if '4號月台' not in nm:continue
                                v=np.subtract(b,a);delta=np.subtract(a,q.coords[0])
                                axis=np.array([.746,.666])
                                if v@axis < -1.6 and abs(np.dot(delta,[-.666,.746]))<4 and abs(delta@axis)<115:
                                    sub=1;n=nm
                        if sub and labels:
                            ln=sh.LineString([a,b])
                            q,nm=min(labels,key=lambda v:ln.distance(v[0]))
                            if ln.distance(q)<9:
                                n=re.sub(r'([0-9])(?=[A-Za-z])',r'\1 ',nm).replace('Lineto','Line to').replace('Platform1','Platform 1').replace('Platform2','Platform 2').replace('Platform3','Platform 3').replace('Platform4','Platform 4')
                        if not sub:
                            for g,nm in shops[y]:
                                if g.distance(mid)<.44:sub=2;n=nm;break
                        emit(8,[(a[0],y,a[1]),(b[0],y,b[1])],sub,flags,height,0,n)
        print(num,code,len(entries),len(pads),len(ramps),len(walks),round(y,1),flush=True)
    out.close();Path('data/stations.txt.tmp').replace('data/stations.txt')
    pack('data/metro.hk',tiles);print(counts)
if __name__=='__main__':make()
