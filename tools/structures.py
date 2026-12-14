"""Find subway/footbridge approaches along shared 3-D pedestrian nodes.
Do not infer connections from plan-view crossings.
"""
from geo import *
from collections import defaultdict, Counter
from functools import partial
import pyogrio as ogr, heapq

def subway_approaches(edges,neighbours,used,ground):
    """Keep the last descent when an outdoor footway reaches a subway.

    An ordinary footway is otherwise projected onto the pavement at both
    ends, even if its measured endpoint is several metres underground.
    Require a shared XYZ vertex and a continuous climb back to the street.
    """
    approaches={}
    for i,mode in used.items():
        if mode!=4:continue
        for pt in edges[i][5:7]:
            x,y,z=pt
            if ground(x,z)-y<1.6:continue
            for j in neighbours[pt]:
                kind,_,loc,_,_,a,b,path=edges[j]
                if j in used or kind!=1 or loc!=1:continue
                p=path if a==pt else path[::-1]
                u,h,v=p[-1]
                rise=h-y
                if rise<1.5 or abs(h-ground(u,v))>.72:continue
                run=0
                for start,end in zip(p,p[1:]):
                    length=math.hypot(end[0]-start[0],end[2]-start[2])
                    step=end[1]-start[1]
                    if step<-.14 or step>length*.82+.07:break
                    run+=length
                else:
                    if 2.4<=run<=45:
                        approaches[j]=12 if rise>.2*run else 11
    used.update(dict.fromkeys(approaches,4))
    return approaches

def pier_approaches(edges,neighbours,used,ground):
    """Continue a long footbridge across a pier to the actual street.

    On a waterfront the nearest dry sample can be a lower vehicle pier.
    Follow only measured, connected outdoor spans and their landing stairs.
    """
    from quays import focus,make_land
    pier=make_land().difference(make_land(False))
    sh.prepare(pier)
    starts=set()
    for i,mode in used.items():
        if mode!=2:continue
        for pt in edges[i][5:7]:
            x,y,z=pt
            if y-ground(x,z)<2.6 or not focus.contains(sh.Point(x,z)):continue
            if pier.contains(sh.Point(x,z)):starts.add(pt)
    for pt in starts:
        for i in neighbours[pt]:
            kind,_,loc,_,_,a,b,p=edges[i]
            if i in used or loc!=1 or kind not in (1,11):continue
            line=sh.LineString([(x,z) for x,y,z in p])
            if line.length<12 or line.intersection(pier).length<max(8.,line.length*.45):continue
            used[i]=2
            q=b if pt==a else a
            if q[1]-ground(q[0],q[2])<1.3:continue
            for landing in neighbours[q]:
                k,_,loc,_,_,u,v,_=edges[landing]
                if k!=1 or loc!=1 or math.dist(u,v)>6:continue
                head=v if q==u else u
                for stair in neighbours[head]:
                    k,_,loc,_,_,r,s,_=edges[stair]
                    if k not in (11,12) or loc!=1:continue
                    x,y,z=s if r==head else r
                    if abs(y-ground(x,z))<.8:used[landing]=used[stair]=2

def build():
    # Use the same survey datum on every rebuild. Classifying approaches
    # against the smoothed pavement can change which paths reach it, and
    # the urban grade solver itself uses the resulting arrival positions.
    from grade import clean,compile_native
    if not Path('raw/resample.so').is_file():compile_native()
    sample=partial(ground,grid=clean(np.load('raw/bare.npy'),survey=True))
    df=ogr.read_dataframe(glob.glob('raw/52265/*.gdb')[0],layer='PedestrianRoute',
         columns=['PedestrianRouteID','FeatureType','Location','AliasNameEN','WeatherProof'])
    def node(p):return tuple(round(x,3) for x in p)
    neighbours=defaultdict(list);edges=[];todo=[]
    for row in df.itertuples():
        kind=int(row.FeatureType)
        for line in row.geometry.geoms:
            path=[xyz(*p) for p in line.coords]
            if len(path)<2:continue
            i=len(edges);u=node(path[0]);v=node(path[-1])
            neighbours[u].append(i);neighbours[v].append(i)
            edges.append((kind,row.PedestrianRouteID,row.Location,row.WeatherProof,row.AliasNameEN,u,v,path))
            if kind in (2,4):heapq.heappush(todo,(0,i,kind))
    used={};tiles=defaultdict(bytearray)
    while todo:
        length,i,mode=heapq.heappop(todo)
        if i in used or length>140:continue
        kind,idx,loc,weather,name,u,v,path=edges[i]
        used[i]=mode
        for pt in (u,v):
            if kind not in (2,4) and abs(pt[1]-sample(pt[0],pt[2]))<.68 and loc==1:continue
            for j in neighbours[pt]:
                if j in used:continue
                k,_,l,_,_,a,b,p=edges[j]
                q=b if pt==a else a
                delta=q[1]-sample(q[0],q[2])
                if k in (8,9,10,11,12,13) or (k in (1,5,23,25) and (l==2 or (delta if mode==2 else -delta)>1.3)):
                    heapq.heappush(todo,(length+math.dist(a,b),j,mode))
    pier_approaches(edges,neighbours,used,sample)
    approaches=subway_approaches(edges,neighbours,used,sample)
    print(Counter((mode,approaches.get(i,edges[i][0])) for i,mode in used.items()))
    for i,mode in sorted(used.items()):
        kind,idx,loc,weather,name,u,v,path=edges[i]
        kind=approaches.get(i,kind)
        flags=mode+8*(weather==1)
        for j,pt in enumerate((u,v)):
            if any(k not in used for k in neighbours[pt]):flags|=16<<j
        tiles[tile(u[0],u[2])]+=record(13,idx,path,kind,flags,0,0,name)
    pack('data/structures.hk',tiles)
if __name__=='__main__':build()
