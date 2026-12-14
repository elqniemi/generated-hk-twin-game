"""Street and walking graph for on-device guidance.

All positions use the game HK1980 frame. Surveyed pedestrian polylines
connect only at shared XYZ endpoints, so a bridge cannot join a crosswalk
below it. Vehicle arcs observe OSM direction, the retained bridge deck
profile and the same motor road classes as driving_world.hpp.
"""
from collections import defaultdict
from pathlib import Path
import math
import pickle
import struct
import numpy as np
import shapely as sh
from scipy import sparse
from geo import pack, string, dem
from highways import route_decks, lengths
from inspect_tile import all_tiles
from road_tunnels import profiles as tunnel_profiles


def flatten(values, dtype):
    a=np.asarray(values,dtype=dtype)
    return a.view(np.uint8).reshape(len(a),-1).T.copy().tobytes()


def project_distance(p,a,b):
    x,y,z=p[0]-a[0],p[1]-a[1],p[2]-a[2]
    dx,dy,dz=b[0]-a[0],b[1]-a[1],b[2]-a[2]
    t=max(0.,min(1.,(x*dx+y*dy+z*dz)/max(.000001,dx*dx+dy*dy+dz*dz)))
    return math.hypot(x-dx*t,y-dy*t,z-dz*t)


def simplify(path,lo,hi,out):
    if hi==lo+1:return
    best,split=.34,None
    for j in range(lo+1,hi):
        d=project_distance(path[j],path[lo],path[hi])
        if d>best:split,best=j,d
    if split is not None:
        simplify(path,lo,split,out)
        out.append(path[split])
        simplify(path,split,hi,out)


class Graph:
    def __init__(self):
        self.vertices={}
        self.nodes=[]
        self.edges=[]
        self.names={'':0}

    def vertex(self,p,key=None):
        if key is not None:
            v=self.vertices.get(key)
            if v is not None:return v
            self.vertices[key]=len(self.nodes)
        self.nodes.append(p)
        return len(self.nodes)-1

    def segment(self,src,dst,kind,name=0,oneway=False):
        if src==dst:return
        a=self.nodes[src]
        b=self.nodes[dst]
        # Include clear turns in the source line and sample long straights
        # often enough for fast starts in the middle of a street.
        n=math.ceil(math.dist(a,b)/20.)
        if not n:return
        for i in range(1,n+1):
            v=dst if i==n else self.vertex(tuple(x+(y-x)*(i/n) for x,y in zip(a,b)))
            self.edges.append((src,v,kind,name))
            if not oneway:self.edges.append((v,src,kind,name))
            src=v

    def output(self,motor):
        p=np.asarray(self.nodes)
        # Sort by spatial cell, retaining reproducible source order inside
        # the cell. Deinterleaved coordinate deltas compress particularly well.
        q=np.floor(p[:,[0,2]]/64).astype(np.int32)
        order=np.lexsort((q[:,0],q[:,1]))
        inv=np.empty(len(p),dtype=np.int32)
        inv[order]=np.arange(len(p))
        a,b,kind,name=np.asarray(self.edges,dtype=np.int32).T
        a=inv[a]
        b=inv[b]
        ix=np.argsort(a,kind='stable')
        deg=np.bincount(a,minlength=len(p))
        # Measure connected components independently of the C++ A*.
        network=sparse.csr_matrix((np.ones(len(a),dtype='u1'),(a,b)),shape=(len(p),len(p)))
        _,labels=sparse.csgraph.connected_components(network,connection='strong')
        components=np.bincount(labels)
        print('Drive' if motor else 'Walk',len(p),'vertices',len(a),'arcs',len(self.names),'names',
              len(components),'components',sorted(components,reverse=True)[:8],flush=True)
        assert len(self.names)<65536 and deg.max()<256
        payload=bytearray(struct.pack('<4sIII',b'HKR2',len(p),len(a),len(self.names)))
        payload.extend(b''.join(string(s) for s in self.names))
        pos=np.rint(p[order]*50).astype('<i4')
        for d in range(3):
            values=pos[:,d].copy()
            values[1:]-=values[:-1]
            payload+=flatten(values,'<i4')
        payload+=deg.astype('u1').tobytes()
        payload+=flatten((b-a)[ix],'<i4')
        payload+=kind[ix].astype('u1').tobytes()
        # Older walking packs have only the empty string and omit this
        # column. A nontrivial dictionary always has one index per arc.
        if motor or len(self.names)>1:payload+=flatten(name[ix],'<u2')
        return payload


def street_names():
    """Keep the supplied pedestrian route IDs and both scripts.

    In estates and parks the street field is often blank. Only retain a
    named facility in those cases. An anonymous footway has no label.
    """
    import pyogrio
    source=next(Path('raw/52265').glob('*.gdb'))
    table=pyogrio.read_dataframe(source,layer='PedestrianRoute',read_geometry=False,
        columns=['PedestrianRouteID','StreetNameEN','StreetNameTC','AliasNameEN','AliasNameTC']).fillna('')
    suffixes=tuple(' '+s for s in ('park','garden','gardens','estate','road','street','lane',
        'avenue','walk','trail','path','plaza','square','promenade','footbridge','centre','pier',
        'court','place','ride','village','podium','beach','terrace','playground','drive','stadium'))
    result={}
    for row in table.itertuples():
        en,zh=row.StreetNameEN.strip(),row.StreetNameTC.strip()
        if not en:
            en,zh=row.AliasNameEN.strip(),row.AliasNameTC.strip()
            if not en.lower().endswith(suffixes) or en.startswith(('Lane beside','Lane between')):continue
        if len(en)<2 or len(en)>52 or '  ' in en or '|' in en+zh:continue
        if en.isupper():en=en.title()
        result[row.PedestrianRouteID]=(zh+'|' if zh else '')+en
    return result


def footways():
    structures={uid:(flags&7,t) for _,rows in all_tiles('structures') for _,t,flags,uid,*_ in rows}
    labels=street_names()
    g=Graph()
    for _,rows in all_tiles('paths'):
        for k,kind,flags,uid,_,_,_,pts,_ in rows:
            mode,fitted=structures.get(uid,(0,kind))
            if flags&8 or (flags&7)!=1 and not mode or kind in (10,14) or len(pts)<2:continue
            if mode==2:kind|=64
            if mode==4:
                # The last measured descent is sometimes tagged as an
                # outdoor footway in the source. Keep its generated stairs
                # or ramp in both the directions and the 3-D route profile.
                if kind==1 and fitted in (11,12):kind=fitted
                kind|=128
            ref=g.names.setdefault(labels.get(uid,''),len(g.names))
            original=pts.tolist()
            a,b=original[0],original[-1]
            u=g.vertex(a,tuple(a))
            v=g.vertex(b,tuple(b))
            middle=[]
            if len(pts)>2:simplify(original,0,len(original)-1,middle)
            for p in middle:
                w=g.vertex(p)
                g.segment(u,w,kind,ref)
                u=w
            g.segment(u,v,kind,ref)
    return g.output(False)


def fit_road(path,parts,bridge):
    """Sample the final decks without disconnecting the original road graph.

    At a tapered fork the physical lane noses can be metres apart. Keep the
    shared OSM vertex and project its height onto the closest lane. At a new
    ramp insert the fitted grade changes, including both ends of a partial
    approach. Inserted vertices are private to the way, even at a crossing.
    """
    path=np.asarray(path)
    if bridge:
        xy=path[:,:2]
        chain=lengths(xy)
        original=np.ones(len(path),bool)
    else:
        axis=sh.LineString(path[:,:2])
        s=lengths(path)
        extra=sh.line_locate_point(axis,sh.points(np.vstack(parts)[:,:2]))
        j=np.searchsorted(s,extra).clip(1,len(s)-1)
        keep=np.minimum(extra-s[j-1],s[j]-extra)>.01
        chain=np.union1d(s,extra[keep])
        original=np.isin(chain,s)
        xy=np.column_stack([np.interp(chain,s,column) for column in path[:,:2].T])
    p=sh.points(xy)
    y=np.full(len(p),np.nan)
    closest=np.full(len(p),np.inf)
    for part in parts:
        line=sh.LineString(part[:,:2])
        distance=sh.distance(line,p)
        match=distance<closest
        if not bridge:match&=distance<.01
        at=sh.line_locate_point(line,p[match])
        y[match]=np.interp(at,lengths(part),part[:,2])
        closest[match]=distance[match]
    return np.column_stack((xy,y)),original


def roadways():
    g=Graph()
    with Path('raw/profiles.pickle').open('rb') as f:deck,suppressed=pickle.load(f)
    with Path('raw/roads.pickle').open('rb') as f:roads=pickle.load(f)
    # Only the six driven harbour bores have a modelled floor. Include
    # their open approaches and reuse the graph's shared OSM endpoints.
    _,tunnels=tunnel_profiles(roads)
    fitted=route_decks()
    for uid,kind,flags,width,name,path in roads:
        if uid in suppressed or kind>6 or (flags&64 and uid not in tunnels) or width<2.1:continue
        bridge=uid in deck
        original=None
        if uid in tunnels:path=tunnels[uid]
        else:
            if bridge:path=deck[uid]
            if uid in fitted:path,original=fit_road(path,fitted[uid],bridge)
        ref=g.names.setdefault(name or '',len(g.names))
        prev=None
        last_profiled=False
        last_deck=False
        for index,p in enumerate(path):
            x,z=float(p[0]),float(p[2] if uid in tunnels else p[1])
            profiled=uid in tunnels and p[1] is not None
            raised=bridge or (original is not None and math.isfinite(p[2]))
            if profiled:
                y=p[1]
            elif raised:
                y=float(p[2])
            else:
                i=max(0,min(dem.shape[0]-1,round(5600+.2*z)))
                j=max(0,min(dem.shape[1]-1,round(7000+.2*x)))
                y=float(dem[i,j])+(5.4 if flags&32 else 0.)
            key=(round(x*1000),round(z*1000)) if original is None or original[index] else None
            v=g.vertex((x,y,z),key)
            if profiled or raised:g.nodes[v]=(x,y,z)
            if prev is not None:
                # The upper bits preserve the level in Network::plan.
                level=128 if profiled and last_profiled else 64 if flags&32 or (raised and last_deck) else 0
                g.segment(prev,v,kind|level,ref,bool(flags&16))
            prev,last_profiled=v,profiled
            last_deck=raised
    return g.output(True)


if __name__=='__main__':
    pack('data/routes.hk',{(0,0):footways(),(1,0):roadways()})
