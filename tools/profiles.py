"""Reconstruct continuous bridge deck profiles on the connected road graph.

Positions are local east / south in metres. Only vertices on the same road
graph are welded. Triangles over an unrelated road give no constraint on the
road below. Use the same split cells and decimetre samples as the game when
pinning the approach to a surface street.
"""
from pathlib import Path
import math
import pickle
import numpy as np
from scipy import sparse
from scipy.sparse.csgraph import dijkstra
from scipy.sparse.linalg import spsolve
import shapely as sh
from geo import dem
from junctions import key
from bit_terrain import load3ds, ROOT


def ground(xz, field=dem):
    uv=xz*.2+[7000,5600]
    i,j=np.floor(uv).astype(np.int32).T
    i=np.clip(i,0,field.shape[1]-2);j=np.clip(j,0,field.shape[0]-2)
    x,z=uv[:,0]-i,uv[:,1]-j
    a,b,c,d=[np.rint(field[j+dz,i+dx]*10)*.1 for dx,dz in ((0,0),(1,0),(0,1),(1,1))]
    return np.where(x+z<1,a+(b-a)*x+(c-a)*z,d+(c-d)*(1-x)+(b-d)*(1-z))


def surfaces():
    tris=[]
    files=sorted(ROOT.glob('3DS/*/I*01?.3ds'))
    for f in files:
        for obj in load3ds(f.read_bytes()):
            xyz=obj['v'][obj['f']].astype('f8')
            xyz=(xyz-[835000,820000,0])*[1,-1,1]
            xyz=xyz[np.all(np.isfinite(xyz)&(abs(xyz)<48000),axis=(1,2))]
            n=np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0])
            nz=abs(n[:,2])
            good=(nz>.01)&(np.linalg.norm(n[:,:2],axis=1)<nz*.27)
            tris.append(xyz[good])
    if not tris:return np.empty((0,3,3))
    tri=np.concatenate(tris)
    print(len(files),'infrastructure meshes,',len(tri),'deck triangles')
    return tri


def observations(xz,tri,height,hint):
    out=np.full(len(xz),np.nan)
    if not len(tri):return out
    # True intersection, barycentric interpolation even when the mesh is
    # sparse. At a stack interchange the best level is the one consistent
    # with adjacent observed samples in the rolling fit.
    area=sh.STRtree(sh.polygons(tri[:,:,:2]))
    i,j=area.query(sh.points(xz),predicate='intersects')
    a=tri[j,0];b=tri[j,1];c=tri[j,2]
    n=np.cross(b-a,c-a)
    z=a[:,2]-np.sum(n[:,:2]*(xz[i]-a[:,:2]),axis=1)/n[:,2]
    ok=(z>=height[i]-1.5)&(z<height[i]+105)&(z>.6)
    i,z=i[ok],z[ok]
    order=np.lexsort((np.abs(z-hint[i]),i))
    ii,first=np.unique(i[order],return_index=True)
    out[ii]=z[order[first]]
    return out


def bounds(left,right,cost,n):
    # Shortest paths from an extra virtual node compute the envelope
    # min_k(height[k] + max_grade * road_distance(k,x)).
    match=np.arange(n)
    def envelope(v):
        here=match[np.isfinite(v)]
        a=np.r_[left,right,np.full(len(here),n)]
        b=np.r_[right,left,here]
        w=np.r_[cost,cost,v[here]+2048]
        graph=sparse.csr_matrix((w,(a,b)),shape=(n+1,n+1))
        return dijkstra(graph,indices=n)[:n]-2048
    return envelope


def surveyed_walks():
    # The game's public pedestrian network already provides ground, walls
    # and collision for these bridges. Don't add a duplicate OSM surface.
    from inspect_tile import all_tiles
    paths=[]
    for _,rows in all_tiles('structures'):
        for k,t,flags,fid,x,y,n,p,_ in rows:
            if flags&7==2 and len(p)>1:paths.append(sh.LineString(p[:,::2]))
    return sh.STRtree(paths)


def solve(roads,walk):
    surface=set()
    for idx,cls,flags,w,name,p in roads:
        if flags&96 or (cls>=7)!=walk:continue
        surface.update(map(key,p))
    if walk:network=surveyed_walks()
    coords=[];ids={};parts={};edges=[];suppressed=set()
    for idx,cls,flags,w,name,p in roads:
        if not flags&32 or flags&64 or (cls>=7)!=walk:continue
        chain=[]
        def vertex(pt):
            k=key(pt)
            if k not in ids:
                ids[k]=len(coords);coords.append(pt.copy())
            if not chain or chain[-1]!=ids[k]:chain.append(ids[k])
        vertex(p[0])
        for a,b in zip(p,p[1:]):
            div=max(1,int(math.ceil(math.dist(a,b)/7)))
            for step in range(1,div):vertex(a+(b-a)*(step/div))
            vertex(b)
        if len(chain)<2:continue
        parts[idx]=chain
        edges.extend(zip(chain,chain[1:]))
    if not coords:return {},set()
    xz=np.asarray(coords);N=len(xz)
    if walk:
        inside=np.zeros(N,dtype=bool)
        inside[network.query(sh.points(xz),predicate='dwithin',distance=3.35)[0]]=True
        suppressed={idx for idx,ch in parts.items() if np.mean(inside[ch])>.64}
    left,right=np.unique(np.sort(np.asarray(edges),axis=1),axis=0).T
    length=np.linalg.norm(xz[left]-xz[right],axis=1)
    true=ground(xz)
    raw=ground(xz,np.load('raw/terrain.npy',mmap_mode='r'))
    # The source surface raster sometimes includes the bridge. Its heights
    # are a weak prior only, never a hard constraint or a per-vertex offset.
    estimated=true+np.clip(raw-true,3.8,16.)
    estimated=np.maximum(estimated,np.where(true<1.1,7.2,true+2.35))
    anchors=np.asarray([k in surface for k in ids])
    # Smooth along the road, not across neighbouring lanes.
    cost=np.maximum(.00001,length*(.255 if walk else .112))
    env=bounds(left,right,cost,N)
    lo=-env(np.where(anchors,-true,np.inf))
    hi=env(np.where(anchors,true,np.inf))
    conflict=lo>hi
    if np.any(conflict):
        mid=(hi[conflict]+lo[conflict])*.5
        lo[conflict]=hi[conflict]=mid
    stiffness=42./np.maximum(.05,length)
    links=sparse.csr_matrix((np.r_[stiffness,stiffness],(np.r_[left,right],np.r_[right,left])),shape=(N,N))
    lap=sparse.diags(np.asarray(links.sum(axis=1)).ravel())-links
    tris=np.empty((0,3,3)) if walk else surfaces()
    z=estimated
    for attempt in range(4):
        physical=observations(xz,tris,true,z)
        trust=np.isfinite(physical)
        amount=np.where(trust,3.55,.026)
        if attempt>0:
            amount[trust]/=np.maximum(1.,np.abs(physical[trust]-z[trust])*.61)
        value=np.where(trust,physical,estimated)
        amount[anchors]=20000
        value[anchors]=true[anchors]
        solution=spsolve(lap+sparse.diags(amount),amount*value)
        z=np.clip(solution,lo,hi)
    # Symmetric upper/lower projection removes an isolated spike without
    # flattening a legitimate grade. Blending preserves the slope bound.
    z=.5*(env(z)-env(-z))
    z=np.clip(z,lo,hi)
    # Resolve infeasible grade limits per connected component. A short
    # historic footbridge on a hillside may itself be a staircase. In that
    # case a least-energy ramp gives an even rise over the whole run instead
    # of hiding all the difference in a jump at one of its ends.
    if np.any(conflict):
        _,comp=sparse.csgraph.connected_components(links,directed=False)
        todo=np.isin(comp,np.unique(comp[conflict]))
        limit=.46 if walk else .225
        constraint=bounds(left,right,np.maximum(.00001,length*limit),N)
        l=-constraint(np.where(anchors,-true,np.inf))
        h=constraint(np.where(anchors,true,np.inf))
        z[todo]=np.clip(solution[todo],l[todo],h[todo])
        z[todo]=.5*(constraint(z)-constraint(-z))[todo]
        bad=np.isin(comp,np.unique(comp[l>h+1e-5]))
        if bad.any():
            tie=anchors.astype(float)*1.e7
            harmonic=spsolve(lap+sparse.diags(tie+.00001),true*tie+.00001*estimated)
            z[bad]=harmonic[bad]
    # The TIN may include a fill embankment under a road. Raise the deck
    # where possible, propagating each small rise along its own graph only.
    bound=.49 if walk else .225
    clearance=bounds(left,right,np.maximum(.00001,length*bound),N)
    ceiling=clearance(np.where(anchors,true,np.inf))
    z=np.maximum(z,np.minimum(ceiling,-clearance(-true)))
    z[anchors]=true[anchors]
    slopes=abs(z[left]-z[right])/length
    observed=np.isfinite(physical)
    print('pedestrian' if walk else 'vehicle',len(parts),'ways',len(suppressed),'duplicates suppressed',len(z),'samples',anchors.sum(),'ground ties',observed.sum(),'surveyed',flush=True)
    print('slope median, p95, p99, max',np.round(np.percentile(slopes,[50,95,99,100]),5),'over .32 and 1m',int(((slopes>.32)&(length*slopes>1)).sum()))
    assert np.isfinite(z).all()
    xyz=np.column_stack([xz,z])
    return {k:xyz[ch] for k,ch in parts.items()},suppressed


def run(roads):
    data,suppressed=solve(roads,False)
    foot,hidden=solve(roads,True)
    data.update(foot)
    return data,suppressed|hidden


if __name__=='__main__':
    result=run(pickle.load(open('raw/roads.pickle','rb')))
    with open('raw/profiles.pickle','wb') as out:pickle.dump(result,out,protocol=5)
