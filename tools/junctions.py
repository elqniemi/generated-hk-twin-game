"""Plan road marking breaks, actual crossing controls and street-name plates.

The OSM source linework is shared by the road surface, traffic, and the
nearby furniture. A cut at a map tile boundary must not start a new lane
dash, split a street name, put a lamp in a crossing or restart a pavement.
"""
from collections import defaultdict, Counter
import glob, math
import numpy as np
import shapely as sh
import pyogrio as ogr
from geo import hkshape


def key(p):
    # OSM projection is deterministic and node resolution is ~1 cm.
    return (round(float(p[0])*100),round(float(p[1])*100))


def along(p,s,t):
    j=min(len(s)-2,max(0,int(np.searchsorted(s,t,side='right'))-1))
    u=(t-s[j])/max(.0001,s[j+1]-s[j])
    return p[j]*(1-u)+p[j+1]*u


def sections(p, zones):
    """Emit the arc offset, paint status and original vertices of each piece."""
    if not zones:
        yield 0.,False,p
        return
    s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p[:,:2],axis=0),axis=1))]
    a=0
    def piece(start,end):
        return np.vstack([along(p,s,start),p[(s>start+.005)&(s<end-.005)],along(p,s,end)])
    for lo,hi in zones:
        if lo>a+.01:yield a,False,piece(a,lo)
        if hi>lo+.01:yield lo,True,piece(lo,hi)
        a=hi
    if a<s[-1]-.01:yield a,False,piece(a,s[-1])


def layout(roads,points):
    drive=[r for r in roads if r[1]<=6 and not r[2]&96]
    # Number of entering road arms at a vertex. Shared ends of consecutive
    # OSM ways with degree two are ordinary through roads.
    count=Counter()
    for idx,cls,flags,w,name,p in drive:
        for i,v in enumerate(p):
            count[key(v)]+=1+int(i!=0 and i+1<len(p))
    control={key(p):(idx,kind,name,p) for idx,kind,name,p in points if kind in (1,2,12)}
    links=defaultdict(list)
    for idx,cls,flags,w,name,p in drive:
        for i,v in enumerate(p):
            k=key(v)
            if count[k]<3 and k not in control:continue
            u=p[min(i+1,len(p)-1)]-p[max(i-1,0)]
            h=math.hypot(*u)
            if h>.02:links[k].append((idx,w,u/h,name,cls))
    # A traffic_signals junction is not automatically a pedestrian crossing.
    # Retain signal heads for vehicle stops. Render separate tagged crossings.
    devices=[]
    for k,(idx,kind,name,v) in control.items():
        if not links[k]:continue
        row=max(links[k],key=lambda t:(-t[-1],t[1],t[0]))
        width=row[1];direction=row[2]
        if kind==2 and count[k]>=3:continue
        devices.append((idx,kind,width,name,np.array([v,v+direction])))
    trim={}
    candidates=[]
    for idx,cls,flags,w,name,p in drive:
        cuts=[];s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
        for i,v in enumerate(p):
            k=key(v)
            if k not in links:continue
            extent=2.45 if k in control else 0
            others=False
            main=p[min(i+1,len(p)-1)]-p[max(i-1,0)]
            main/=max(.001,math.hypot(*main))
            for oid,width,heading,other,kind in links[k]:
                if oid==idx:continue
                sine=abs(main[0]*heading[1]-main[1]*heading[0])
                if sine<.21 and other==name:continue
                if kind==6 and cls<6 and width<4 and not other:continue
                extent=max(extent,min(14.,(width*.5+1.25)/max(.55,sine)))
                others|=bool(other and other!=name)
            if extent<=0:continue
            lo=max(0.,s[i]-extent);hi=min(s[-1],s[i]+extent)
            if cuts and lo<=cuts[-1][1]+1.5:cuts[-1]=(cuts[-1][0],max(hi,cuts[-1][1]))
            else:cuts.append((lo,hi))
            if not (others and name and cls in (2,3,4,5) and not flags&128):continue
            for sign in (-1,1):
                t=s[i]+sign*(extent+2.2)
                if t<1.6 or t>s[-1]-1.6:continue
                mid=along(p,s,t)
                d=along(p,s,t+1.25)-along(p,s,t-1.25)
                mag=math.hypot(*d)
                if mag<1.9:continue
                d/=mag
                for side in (-1,1):
                    q=mid+np.array([-d[1],d[0]])*side*(.5*w+.77)
                    candidates.append((idx,name,q,-side*d))
        if cuts:trim[idx]=cuts
    print(len(trim),'roads with junctions,',len(devices),'crossing and signal controls,',len(candidates),'potential sign locations',flush=True)
    if not candidates:return trim,devices
    # Enforce physical clearance on the entire panel, on both sides of the
    # street. A sign may not occupy a building, another road or a bus shelter.
    a=np.asarray([v[2] for v in candidates]);b=np.asarray([v[3] for v in candidates])
    plates=sh.linestrings(np.stack([a-1.25*b,a+1.25*b],axis=1))
    rejected=np.zeros(len(a),dtype=bool)
    buildings=ogr.read_dataframe(glob.glob('raw/buildings/*.gpkg')[0],layer='Building',columns=[])
    tree=sh.STRtree(hkshape(buildings.geometry.values.to_numpy()))
    rejected[tree.query(plates,predicate='dwithin',distance=.32)[0]]=True
    roads=sh.linestrings(np.concatenate([r[-1] for r in drive]),indices=np.repeat(np.arange(len(drive)),[len(r[-1]) for r in drive]))
    carriage=sh.STRtree(sh.buffer(roads,[.5*r[3]+.28 for r in drive],quad_segs=2))
    rejected[carriage.query(plates,predicate='intersects')[0]]=True
    other=sh.STRtree(sh.points([p for idx,t,name,p in points if t in (3,4,8,10)]))
    rejected[other.query(plates,predicate='dwithin',distance=1.25)[0]]=True
    placed=defaultdict(list)
    for j,(idx,n,q,d) in enumerate(candidates):
        if rejected[j]:continue
        grid=(int(q[0]//40),int(q[1]//40))
        def conflict():
            for i in range(-1,2):
                for h in range(-1,2):
                    for prev,where in placed.get((grid[0]+i,grid[1]+h),()):
                        if math.dist(q,where)<(38 if prev==n else 3.4):return True
            return False
        if conflict():continue
        devices.append((idx,11,0.,n,np.array([q,q+d])))
        placed[grid].append((n,q))
    print('street signs',sum(map(len,placed.values())),flush=True)
    return trim,devices
