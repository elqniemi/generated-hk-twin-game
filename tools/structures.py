"""Find subway/footbridge approaches along shared 3-D pedestrian nodes.
Do not infer connections from plan-view crossings.
"""
from geo import *
from collections import defaultdict, Counter
import pyogrio as ogr, heapq
def build():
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
            if kind not in (2,4) and abs(pt[1]-ground(pt[0],pt[2]))<.68 and loc==1:continue
            for j in neighbours[pt]:
                if j in used:continue
                k,_,l,_,_,a,b,p=edges[j]
                q=b if pt==a else a
                delta=q[1]-ground(q[0],q[2])
                if k in (8,9,10,11,12,13) or (k in (1,5,23,25) and (l==2 or (delta if mode==2 else -delta)>1.3)):
                    heapq.heappush(todo,(length+math.dist(a,b),j,mode))
    print(Counter((mode,edges[i][0]) for i,mode in used.items()))
    for i,mode in sorted(used.items()):
        kind,idx,loc,weather,name,u,v,path=edges[i]
        flags=mode+8*(weather==1)
        for j,pt in enumerate((u,v)):
            if any(k not in used for k in neighbours[pt]):flags|=16<<j
        tiles[tile(u[0],u[2])]+=record(13,idx,path,kind,flags,0,0,name)
    pack('data/structures.hk',tiles)
if __name__=='__main__':build()
