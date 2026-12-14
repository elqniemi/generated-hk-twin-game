"""Compile map polygons and point observations. No scene meshes are persisted."""
from geo import *
from collections import defaultdict, Counter
import pyogrio as ogr, pickle, sys, re
from shapely import STRtree
def load(k):return pickle.load(open('raw/'+k+'.pickle','rb'))
def parts(g):
    if g.geom_type=='Polygon':
        if not g.is_empty and g.area>2:yield g
    elif hasattr(g,'geoms'):
        for p in g.geoms:yield from parts(p)
def valid(g):
    return g if g.is_valid else sh.make_valid(g)


def paired_lanes(roads,deck):
    """Detect a whole-bridge lane count attached to one of two directions.

    Keep both mapped axes. Infer a per-direction count only where the
    two bridges run side by side for the span and a connected deck of
    the same name confirms the exact number of continuing lanes.
    """
    ways = [w for w in roads if w[0] in deck and w[1]<=3 and w[2]&16 and w[4]]
    lines = STRtree([sh.LineString(w[-1]) for w in ways])
    ends = defaultdict(list)
    for uid,_,flags,width,name,p in ways:
        for pt in (p[0],p[-1]):
            ends[tuple(pt)].append((uid,name,flags&15))
    result = {}
    for i,(uid,_,flags,width,name,p) in enumerate(ways):
        count = flags&15
        line = lines.geometries[i]
        if count<3 or abs(width-3.45*count)>.01 or line.length<18:
            continue
        for j in lines.query(line,predicate='dwithin',distance=.5*width+.6):
            other,_,mask,w,label,q = ways[j]
            if label!=name or other==uid or (p[-1]-p[0])@(q[-1]-q[0])>=0:
                continue
            lanes = count-(mask&15)
            if lanes<1 or abs(w-3.45*(mask&15))>.01:
                continue
            if not any(len(ends[tuple(pt)])==2 and any(
                    a!=uid and b==name and c==lanes for a,b,c in ends[tuple(pt)])
                    for pt in (p[0],p[-1])):
                continue
            probes = sh.line_interpolate_point(line,np.linspace(.06,.94,10),normalized=True)
            gap = sh.distance(lines.geometries[j],probes)
            if np.all(abs(gap-.5*width)<.65):
                result[uid] = lanes
                break
    return result


def street():
    import junctions,profiles
    tiles=defaultdict(bytearray)
    counts=Counter()
    roads=load('roads');points=load('points')
    cache='--cached-profiles' in sys.argv
    trim,devices=load('controls') if cache else junctions.layout(roads,points)
    deck,suppressed=load('profiles') if cache else profiles.run(roads)
    paired = paired_lanes(roads,deck)
    def line(k,idx,sub,flags,a,b,n,p):
        # Split very long OSM ways into independently culled pieces. Keep
        # metric arclength for dash spacing and interpolate surveyed deck Z.
        pp=[p[0]];phase=b
        for pt in p[1:]:
            prev=pp[-1]
            steps=1+int(math.dist(pt[:2],prev[:2])//90)
            for i in range(1,steps+1):
                q=pt if i==steps else prev+(pt-prev)*(i/steps)
                b+=math.dist(pp[-1][:2],q[:2])
                pp.append(q)
                if math.dist(q[:2],pp[0][:2])>=100:
                    emit(k,idx,sub,flags,a,phase,n,pp);pp=[q];phase=b
        if len(pp)>1:emit(k,idx,sub,flags,a,phase,n,pp)
    def emit(k,idx,sub,flags,a,b,n,p):
        pts=[(x,y,z) for x,z,y in p] if flags&2048 else [(x,0,z) for x,z in p]
        tiles[tile(*p[0][:2])]+=record(k,idx,pts,sub,flags,a,b,n)
        counts[k]+=1
    for idx,cls,flags,width,name,p in roads:
        if idx in suppressed:continue
        if idx in deck:
            if idx in paired:
                flags = (flags & ~15) | paired[idx]
                width = 3.45*paired[idx]
            line(2,idx,cls,flags|2048,width,0,name,deck[idx])
            continue
        for phase,quiet,path in junctions.sections(p,trim.get(idx)):
            line(2,idx,cls,flags|int(quiet)*256,width,phase,name,path)
    for idx,kind,bridge,p in load('rails'):
        line(3,idx,{'tram':1,'light_rail':2}.get(kind,3),bridge,0,0,'',p)
    for idx,typ,name,(x,z) in points:
        if typ not in (1,2,12):emit(4,idx,typ,0,0,0,name,[(x,z)])
    for idx,typ,width,name,points in devices:
        emit(4,idx,typ,0,width,0,name,points)
    for idx,typ,name,g in load('parks'):
        for pg in parts(valid(g.simplify(.35))):
            a,b,c,d=pg.bounds
            for i in range(math.floor(a/T),math.floor(c/T)+1):
                for j in range(math.floor(b/T),math.floor(d/T)+1):
                    for piece in parts(sh.clip_by_rect(pg,i*T,j*T,(i+1)*T,(j+1)*T)):
                        pts=[(x,0,z) for x,z in piece.exterior.coords[:-1]]
                        if len(pts)>=3:tiles[i,j]+=record(5,idx,pts,typ,0,0,0,name);counts[5]+=1
    print(counts);pack('data/streets.hk.tmp',tiles,features=True)
    Path('data/streets.hk.tmp').replace('data/streets.hk')
def shoptype(s):
    if s in ('chemist','pharmacy','cosmetics','clinic','dentist','doctors','beauty'):return 0
    if s in ('convenience','supermarket','newsagent','alcohol','beverages','variety_store'):return 1
    if s in ('fast_food','butcher','deli'):return 2
    if s in ('jewelry','jewellery','watches','bank','optician','gold','bureau_de_change'):return 3
    if s in ('computer','mobile_phone','electronics','camera','hardware','appliance','toys'):return 4
    if s in ('restaurant','cafe','bar','pub','ice_cream'):return 5
    if s in ('greengrocer','seafood','florist','fruit'):return 6
    if s in ('bakery','pastry','confectionery'):return 8
    return 7
def buildings():
    d=ogr.read_dataframe(glob.glob('raw/buildings/*.gpkg')[0],layer='Building',
      columns=['BuildingID','BuildingBlockType','BuildingNameEN','BuildingNameTC','TopHeight','BaseHeight','Storeys','Shape_Area'])
    d=d[(d.Shape_Area>5)&(d.BuildingBlockType!='Open-sided Structure')&((d.BuildingBlockType!='Temporary Structure')|(d.Shape_Area>20))]
    geoms=hkshape(d.geometry.values.to_numpy())
    geoms=sh.simplify(geoms,.22,preserve_topology=True)
    tree=STRtree(geoms)
    osm=load('buildings')
    om=defaultdict(list)
    for i,j in zip(*tree.query(sh.point_on_surface([b[-1] for b in osm]),predicate='intersects')):
        om[j].append(i)
    used={i for ids in om.values() for i in ids}
    rows=[]
    for i,r in enumerate(d.itertuples()):
        typ='';name='';h=0
        if i in om:
            k=max(om[i],key=lambda j:osm[j][-1].area);_,typ,h,name,_=osm[k]
        if not name:name='|'.join(t for t in (r.BuildingNameTC,r.BuildingNameEN) if isinstance(t,str))
        for g in parts(geoms[i]):
            rows.append((int(r.BuildingID),g,typ,h,name,r.BuildingBlockType,r.BaseHeight,r.TopHeight,r.Storeys))
    print(len(rows),'LandsD parts',len(used),'OSM matched',flush=True)
    for i,(idx,typ,h,name,g) in enumerate(osm):
        if i in used or typ in ('roof','bridge','carport','construction','no','entrance') or g.area<8:continue
        if not len(tree.query(g,predicate='intersects')):
            rows.append((idx,g.simplify(.24),typ,h,name,'OSM',np.nan,np.nan,np.nan))
    # Positive x/z signed area. Outward normal of edge (dx,dz) is (dz,-dx).
    gs=sh.orient_polygons(np.array([r[1] for r in rows]))
    tree=STRtree(gs)
    road=[r for r in load('roads') if r[1]<=7 and not r[2]&96]
    lines=np.array([sh.LineString(r[-1]) for r in road]);rt=STRtree(lines)
    print(len(rows),'total buildings',len(lines),'surface roads',flush=True)
    edges=sh.get_exterior_ring(gs)
    p,owner=sh.get_coordinates(edges,return_index=True)
    validIdx=np.nonzero(owner[:-1]==owner[1:])[0]
    starts=np.searchsorted(owner,np.arange(len(rows)))
    a=p[validIdx];b=p[validIdx+1];owner=owner[validIdx]
    local=validIdx-starts[owner];mid=(a+b)*.5
    length=np.linalg.norm(b-a,axis=1)
    normal=(b-a)[:,::-1]*[1,-1]/np.maximum(.001,length[:,None])
    pt=sh.points(mid+normal*1.35)
    near=np.zeros(len(a),dtype=np.uint8)
    eligible=np.where(length>2.6)[0]
    (ii,jj),dist=rt.query_nearest(pt[eligible],max_distance=25,all_matches=False,return_distance=True)
    ii=eligible[ii]
    close=sh.get_coordinates(sh.get_point(sh.shortest_line(pt[ii],lines[jj]),1))
    dot=((close-mid[ii])*normal[ii]).sum(axis=1)
    face=(dot>.25*dist)&(dot>.1)
    ii,jj=ii[face],jj[face]
    near[ii]=[road[j][1] for j in jj]
    # Remove party walls and entrances looking into another structure.
    ci,cj=tree.query(pt[ii],predicate='within')
    blocked=ci[owner[ii[ci]]!=cj]
    near[ii[blocked]]=0
    print(len(ii),'fronts',np.count_nonzero(near),'exposed',flush=True)
    front=np.flatnonzero(near)
    ft=STRtree(sh.linestrings(np.stack([a[front],b[front]],axis=1)))
    shops=load('shops'); mapped=defaultdict(list)
    (si,fi),dist=ft.query_nearest(sh.points([s[3] for s in shops]),max_distance=16,return_distance=True,all_matches=False)
    for i,j,dis in zip(si,front[fi],dist):
        idx,t,n,pos=shops[i]
        fraction=np.clip(np.dot(np.array(pos)-a[j],b[j]-a[j])/length[j]**2,0,1)
        mapped[owner[j]].append((local[j],fraction,shoptype(t),n))
    print(len(si),'assigned named storefronts of',len(shops),flush=True)
    tiles=defaultdict(bytearray);stats=Counter();landmarks=[]
    for i,(idx,_,typ,h,name,kind,base,top,stories) in enumerate(rows):
        g=gs[i]; x,z=g.centroid.coords[0]
        if not np.isfinite(x+z) or g.area<3:continue
        if not np.isfinite(base):base=ground(x,z)
        if not np.isfinite(top) or top<base+1.5:
            top=base+(h or (stories*3.15 if np.isfinite(stories) else 4 if kind=='Temporary Structure' else 9.5 if g.area<150 else 16))
            stats['estimated']+=1
        else:stats['measured']+=1
        if not np.isfinite(stories):stories=0
        low=name.lower()
        style=0
        if kind=='Temporary Structure' or typ in ('warehouse','industrial','shed','garage','garages','hut','school','church') or top-base<5:style=3
        elif kind=='Podium' or typ in ('retail','supermarket','mall'):style=2
        elif typ in ('office','commercial','hotel','civic') or any(t in low for t in ('plaza','centre','center','bank','commercial','office','hotel','financial','exchange')) or top-base>190:style=1
        if top-base>260:
            for k,keyword in enumerate(['bank of china tower','two international finance centre','international commerce centre','central plaza']):
                if keyword in low:style=10+k;landmarks.append([name,x,z,base,top]);break
        start=starts[i]-i;end=start+len(g.exterior.coords)-1
        pts=[(px,int(c),pz) for (px,pz),c in zip(a[start:end],near[start:end])]
        if len(pts)<3:continue
        shops=mapped[i]
        extra=struct.pack('<H',len(shops))+b''.join(struct.pack('<HfB',j,f,t)+string(n) for j,f,t,n in shops)
        tiles[tile(x,z)]+=record(1,idx,pts,style,int(stories),base,top,name,extra)
    print(stats,landmarks)
    pack('data/blocks.hk',tiles,features=True)
if __name__=='__main__':
    if 'street' in sys.argv:street()
    else:buildings()
