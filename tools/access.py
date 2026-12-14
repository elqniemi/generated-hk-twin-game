"""Associate elevated and enclosed station entrances with pedestrian routes.

A linkway is an inferred short landing, never an elevation change applied
to the street. Preserve the measured station opening. Use the horizontal
alignment and level of the adjoining walkway to fit the far end. Distinguish
reconstructed terminal spaces where a matching public link was unavailable.
"""
from collections import Counter, defaultdict
from functools import lru_cache
import argparse
from inspect_tile import read, tile, record, pack, ground
from pathlib import Path
import numpy as np
from math import hypot

# A real entrance can be inside the podium footprint. Approaching directly
# from the nearest road in these cases gave the player a wall at eye level.
PODIUM=set('AIR AWE HUH KOB KOW LHP LAT LOW LMC MOS MKK RAC SHT TSH TWO TIK TSY WKS QUB SIH POA WCH KWT'.split())

def norm(p):
    return float(np.linalg.norm(p))

def horizontal(q):
    n=q.copy()
    n[1]=0.
    return n/max(norm(n),.0001)

@lru_cache(maxsize=64)
def links(x,z):
    result=[]
    for _,kind,flags,uid,_,_,name,p,_ in read('paths',x,z):
        if kind not in (1,2,4,5,9,23,25) or len(p)<2:continue
        if flags&8 and 'station' in name.lower():continue
        p=p.astype(float)
        for a,b in zip(p,p[1:]):
            if abs(a[1]-b[1])>1.55:continue
            u=b-a
            l=norm(u)
            if l<.32 or abs(u[1])>.18*l:continue
            count=max(1,int(np.ceil(l/1.94)))
            result.extend((kind,flags,uid,a+u*(j/count)) for j in range(count+1))
    return result

def candidate(code,door,walks,actual,roots):
    _,_,_,_,_,_,label,src,_=door
    p=src[0].astype(float)
    clearance=p[1]-ground(p[0],p[2])
    if len(src)>=3:
        width=norm(src[1]-src[2])
        r=horizontal(src[1]-src[2])
        axis=np.array([-r[2],0,r[0]])
    else:
        width=2.74
        axis=None
    # The indoor network approaches the edge from the station side.
    inward=np.zeros(3)
    for a,b in walks:
        if norm(a-p)<norm(b-p):a,b=b,a
        gap=norm(b-p)
        if gap<2.8 and norm(a-b)>.16:
            inward+=horizontal(a-b)/(.23+gap*gap)
    outward=-horizontal(inward)
    if axis is not None and axis@outward<0:axis=-axis
    def at_end(c):
        kind,flags,uid,q=c
        diff=q-p
        dist=hypot(diff[0],diff[2])
        if not (3.13 if kind in (2,4) else 4.68)<=dist<=16.7 or abs(diff[1])>min(1.11,dist*.105):return
        d=horizontal(diff)
        alignment=abs(axis@d) if axis is not None else .961
        if alignment<(.74 if kind in (2,4) else .84):return
        if axis is not None:face=axis if axis@d>0 else -axis
        else:face=d
        # A lateral displacement of up to a metre is resolved by a little
        # flare in the vestibule. Do not bend the long edge of the survey.
        side=norm(horizontal(np.cross(face,[0.,1.,0.]))@diff)
        width_clipped=np.clip(width,2.38,6.1)
        if side>max(2.42 if kind in (2,4) else 1.88,width_clipped*.52):return
        score=abs(dist-8.5)*.24+abs(diff[1])*1.9+side*.68+1.35*(1.-d@outward)
        score+=(axis is None)*1.5+(kind not in (2,4))*2.24
        if (flags&3)==1 and abs(clearance)>4:score+=2.6
        if kind==4 and clearance>2 or kind==2 and clearance<-2:score+=8
        if dist>11:score+=.6
        score+=.19*abs(width-3.85)
        if width<1.46:score+=1.2
        # Reject choices that turn back into the paid area.
        for point in roots:
            if abs(point[1]-q[1])<.4 and norm(q-point)<1.9:score+=2.7
        return score,(p,q,face,width_clipped,kind,flags,uid,label,clearance,side)
    best=None
    for v in actual:
        if abs(v[3][0]-p[0])>15 or abs(v[3][2]-p[2])>15:continue
        res=at_end(v)
        if res and (best is None or res[0]<best[0]):best=res
    if best is not None:return best
    if axis is None:axis=outward if norm(outward)>.5 else np.array([0.,0.,1.])
    q=p+axis*7.54
    return 17+.23*abs(width-4),(p,q,axis,np.clip(width,2.38,6.1),0,0,0,label,clearance,0)

def build(verbose=False):
    from scipy.spatial import cKDTree
    tiles=defaultdict(bytearray)
    counts=Counter()
    for i,line in enumerate(Path('data/stations.txt').read_text().splitlines()):
        code=line.split('\t')[0]
        features=list(read('metro',i,0))
        doors=[f for f in features if f[0]==10 and f[1]==1]
        assert doors,code
        walks=[(a,b) for k,sub,flags,_,_,_,_,p,_ in features if k==12 for a,b in zip(p,p[1:])]
        keys={tile(p[0,0],p[0,2]) for *_,p,_ in doors}
        keys=sorted({(x+j,z+k) for x,z in keys for j in range(-1,2) for k in range(-1,2)})
        actual=[item for key in keys for item in links(*key)]
        tree=cKDTree([item[3] for item in actual]) if actual else None
        inside=np.asarray([a for a,b in walks])
        options=[]
        for door in doors:
            p=door[7][0]
            roots=inside[np.linalg.norm(inside-p,axis=1)<15.8]
            local=[actual[j] for j in sorted(tree.query_ball_point(p,17.1))] if tree else []
            options.append(candidate(code,door,walks,local,roots))

        def emit(opt,extra=False):
            score,(p,q,n,width,kind,flags,uid,label,delta,offset)=opt
            # Include the observed connection point and source route id in
            # the pack, even if the constructed floor uses the opening axis.
            typ=4 if delta<-2.9 or kind==4 else 2 if kind==2 else 1
            counts[typ]+=1
            counts['anchored' if kind else 'inferred']+=1
            tiles[i,0]+=record(17,uid,[p,q,p+n],typ,kind|(flags<<8)|(int(extra)<<15),width,delta,label)
            if verbose:print(code,label,'type',typ,'route',kind,'dh',round(delta,1),'span',round(norm(p-q),2),'offset',round(offset,2),'score',round(score,2))

        # Preserve the preferred landing of a station reached by an indoor
        # concourse. Also carry one fitted alternative for *each* named
        # exit. Metro::load chooses the survey edge at ground level first.
        if code in PODIUM:
            emit(min(options,key=lambda r:r[0]))
        for label in sorted({door[6] for door in doors}):
            variants=[j for j,door in enumerate(doors) if door[6]==label]
            def cost(j):
                score,(_,_,_,_,_,_,_,_,delta,_)=options[j]
                return score+(len(doors[j][7])<3)*7+.018*abs(delta)
            choice=min(variants,key=cost)
            emit(options[choice],True)
    assert len(tiles)==98
    print(counts)
    pack('data/access.hk',tiles)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('-v','--verbose',action='store_true')
    build(p.parse_args().verbose)
