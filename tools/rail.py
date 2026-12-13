"""Reconcile OSM directed rail relations with the MTR sequence, platform
catalogue and mapped station track edges. Coordinates are metres in HK1980/HKPD.
Only station elevations are measured. Interstation grades are reconstructed.
"""
from inspect_tile import read
from geo import *
from collections import defaultdict, Counter
import networkx as nx,pickle,csv,re
from scipy.ndimage import gaussian_filter1d
from scipy.interpolate import PchipInterpolator
services=[
 ('TWL',269669,9736530),('KTL',272125,6452935),('ISL',4432665,4432666),
 ('TML',6102298,6102299),('SIL',6827212,6827211),('DRL',4709540,4709541),
 ('AEL',5317238,5317239),('TCL',5317704,5317706),('TKL',9736611,269672),
 ('TKS',13352938,13352937),('EAL',4248590,4248592),('LMC',4248589,4248591),
 ('RAC',4250433,4250435)]
relations,ways=pickle.load(open('raw/routes.pickle','rb'))
cat=json.load(open('raw/mtr_data_complete.json'))
stations={};numbers={};screens=defaultdict(list);points=defaultdict(list)
for i,l in enumerate(open('data/stations.txt')):
    s=l.split('\t');code=s[0];stations[code]=np.array(s[4:7],float);numbers[code]=i
    for k,t,flags,idx,a,b,n,p,extra in read('metro',i,0):
        if k==10 and t==8:
            ref=re.search(r'Platform\s*([0-9]+)',n,re.I)
            if ref:points[code].append((ref[1],p[0,[0,2]],p[0,1],n))
        if k!=8 or t!=1:continue
        ref=re.search(r'Platform\s*([0-9]+)',n,re.I) or re.search('([0-9]+)號月台',n)
        ref=ref[1] if ref else ''
        p=p.astype(float)
        a,b=p[:,[0,2]]
        if math.dist(a,b)<1.5:continue
        screens[code].append((ref,p[0,1],a,b,n))
seq=defaultdict(list)
for row in list(csv.reader(open('raw/mtr_lines_and_stations.csv',encoding='utf-8-sig')))[1:]:
    if len(row)>2 and row[1].endswith('DT'):
        seq[row[1].split('-')[0] if '-' in row[1] else row[0]].append(row[2])
seq['RAC']=['RAC' if v=='FOT' else v for v in seq['EAL']]
seq['TKS']+=seq['TKL'][4:]
def norm(v):return v/max(.0001,np.linalg.norm(v))
def linegeom(rid,first):
    graph=nx.Graph()
    for k,j,role in relations[rid][1]:
        if k!='w' or j not in ways or 'platform' in role:continue
        tags,p=ways[j]
        if tags.get('railway') not in ('rail','subway','light_rail'):continue
        graph.add_edge(tuple(p[0]),tuple(p[-1]),path=p,tunnel=tags.get('tunnel','no')!='no',bridge=tags.get('bridge','no')!='no')
    ends=sorted([p for p,d in graph.degree() if d==1],key=lambda p:math.dist(p,first))
    assert len(ends)==2 and nx.is_connected(graph)
    route=nx.shortest_path(graph,*ends)
    pts=[ends[0]];flags=[]
    for a,b in itertools.pairwise(route):
        t=graph[a][b];p=t['path']
        if tuple(p[0])!=a:p=p[::-1]
        pts.extend(p[1:]);flags.extend([1 if t['tunnel'] else 2 if t['bridge'] else 0]*(len(p)-1))
    return sh.LineString(pts),np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1)),np.array(flags)
def edge(code,line,direction,curve,end):
    options=[];items=[]
    if code in cat['stations']:
        for key in cat['stations'][code]['platforms']:
            u=cat['platforms'][key];q=u['coordinates']
            dirs=[v['direction'] for v in u['lines_and_directions'] if v['line_code']==line]
            if not dirs:continue
            compatible=any(d.endswith(direction) for d in dirs)
            c=np.array(xy(q['lon'],q['lat']))
            items.append((str(u['ref']),c,q['z'],compatible))
    if (code,line) in [('KOT','EAL'),('MEF','TWL'),('KOW','AEL')]:
        # These catalogue entries conflate two lines sharing a platform number.
        # Use the per-floor source amenities instead.
        items=[]
        for num,c,y,n in points[code]:
            if (code=='KOT' and y>10) or (code=='MEF' and y<0) or (code=='KOW' and y>-3):
                items.append((num,c,y,num==('2' if direction=='DT' else '1')))
    if not items:
        pos=stations[code]
        items=[(('2' if direction=='DT' else '1') if code=='RAC' else '',pos[[0,2]],pos[1],True)]
    for number,c,y,compatible in items:
        for ref,z,a,b,n in screens[code]:
            if abs(y-z)>2.35:continue
            u=norm(b-a);l=math.dist(a,b)
            near=a+np.clip((c-a)@u,0,l)*u
            d=curve.project(sh.Point(near));tangent=norm(np.array(curve.interpolate(d+11).coords[0])-curve.interpolate(max(0,d-11)).coords[0])
            outward=np.array([-u[1],u[0]])
            train=near+outward*1.72;pad=near-outward*1.25
            err=curve.distance(sh.Point(train))
            score=np.linalg.norm(near-c)+12*abs(y-z)+65*(1-abs(u@tangent))+.42*err+max(0,8-l)*.65
            if number and ref and ref!=number:score+=90
            if not compatible:score+=13 if end else 220
            if not ref and number:score+=3
            options.append((score,number or ref,train,pad,z,d,u*np.sign(tangent@u),err,ref,compatible))
    if not options:raise ValueError((code,line,direction,items,len(screens[code])))
    return min(options,key=lambda t:t[0])
import itertools
def compile():
    tracks=bytearray();tracks+=struct.pack('<I',2*len(services));log=[]
    for service,down,up in services:
        line={'TKS':'TKL','LMC':'EAL','RAC':'EAL'}.get(service,service)
        for reverse,rid in enumerate([down,up]):
            direction='UT' if reverse else 'DT'
            stops=seq[service][::-1] if reverse else seq[service]
            path,steps,flags=linegeom(rid,stations[stops[0]][[0,2]])
            matches=[edge(code,line,direction,path,i in (0,len(stops)-1)) for i,code in enumerate(stops)]
            ds=np.array([v[5] for v in matches])
            assert (np.diff(ds)>160).all(),(service,stops,ds)
            # Sample exact station centres and a continuous grade along the OSM centreline.
            samples=np.unique(np.r_[np.arange(ds[0]-125,ds[-1]+126,6),ds])
            xy0=sh.get_coordinates(sh.line_interpolate_point(path,np.clip(samples,0,path.length)))
            xy0=gaussian_filter1d(xy0,1.05,axis=0)
            elev=np.array([v[4] for v in matches])
            alt=PchipInterpolator(ds,elev)(np.clip(samples,ds[0],ds[-1]))
            tag=flags[np.minimum(np.searchsorted(steps,samples),len(flags)-1)]
            for j,(score,number,c,pad,y,d,tangent,err,ref,compatible) in enumerate(matches):
                off=samples-d;near=np.abs(off)
                mask=np.clip((near-78)/140,0,1);mask=(mask**2*(3-2*mask))[:,None]
                if j==0:mask[off<0]=0
                if j==len(ds)-1:mask[off>0]=0
                xy0=mask*xy0+(1-mask)*(c+off[:,None]*tangent)
                log.append([service,direction,rid,stops[j],number or '?',ref or '?',round(y,3),round(err,2),round(score,2),compatible,*np.round(pad,3)])
            dtm=np.array([ground(*p) for p in xy0])
            # Smooth station-to-station grades in physical distance. Endpoints
            # are level across the train doors even when OSM ends at a platform.
            arc=np.r_[0,np.cumsum(np.linalg.norm(np.diff(xy0,axis=0),axis=1))]
            anchors=arc[np.searchsorted(samples,ds)]
            h=np.full_like(samples,elev[0]);h[arc>=anchors[-1]]=elev[-1]
            for j,(aa,bb) in enumerate(itertools.pairwise(anchors)):
                ids=(arc>=aa)&(arc<=bb)
                y0,y1=elev[j:j+2]
                # Ease in and out over 42 m instead of introducing a step.
                pad=min(75.,(bb-aa)*.16)
                span=bb-aa-2*pad
                ramp=min(42.,span*.25)
                u=np.clip(arc[ids]-aa-pad,0.,span)
                eased=np.where(u<ramp,u*u/(2*ramp),np.where(u>span-ramp,span-ramp-(span-u)**2/(2*ramp),u-ramp*.5))
                h[ids]=y0+(y1-y0)*eased/(span-ramp)
            pts=np.column_stack([xy0[:,0],h,xy0[:,1]])
            t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))]
            gap=np.min(abs(samples[:,None]-ds),axis=1)
            tunnel=((tag==1)|(h<dtm-.4))&(gap>105)
            tracks+=string(line)+string(service)+string(direction)+struct.pack('<II',len(samples),len(stops))
            tracks+=np.column_stack([pts,t,tunnel]).astype('<f4').tobytes()
            for code,match in zip(stops,matches):
                score,number,c,pad,y,d,tangent,err,ref,compatible=match
                off=t[np.searchsorted(samples,d)]
                tracks+=struct.pack('<Iffff',numbers[code],off,pad[0],y,pad[1])+string(number)
            print(service,direction,len(stops),round(t[-1]),'m max grade',round(max(abs(np.diff(h)/np.maximum(.001,np.diff(t)))),3))
    with open('raw/rail_qa.csv','w') as f:csv.writer(f).writerows(log)
    Path('data/rail.hk').write_bytes(tracks)
    print('Stops',len(log),'matched numbers',sum(r[4]==r[5] and r[4]!='?' for r in log))
if __name__=='__main__':compile()
