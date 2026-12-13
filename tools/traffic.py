"""Small closed, left-driving traffic paths on the OSM road graph.
Only use streets for which a directed return path exists; no guessed links."""
from geo import *
from collections import defaultdict, Counter
import networkx as nx,pickle
def compile():
    G=nx.DiGraph()
    for idx,cls,flags,width,street,p in pickle.load(open('raw/roads.pickle','rb')):
        if cls>5 or flags&96 or width<2.8:continue
        for sign in ([1] if flags&16 else [1,-1]):
            r=p[::sign]
            for a,b in zip(r,r[1:]):
                u=tuple(a.round(3));v=tuple(b.round(3))
                if u==v:continue
                l=math.dist(u,v)
                # Positive offset here is to the left of the direction of travel.
                offset=width*.5-width/(2*(flags&15)) if flags&16 else width*.25
                G.add_edge(u,v,length=l,offset=min(2.5,offset),idx=idx,cls=cls)
    print(len(G),len(G.edges),flush=True)
    tiles=defaultdict(bytearray);taken=set();count=0
    dead={frozenset(b) for b in nx.bridges(G.to_undirected(as_view=True))}
    for component in nx.strongly_connected_components(G):
        if len(component)<4:continue
        # Find compact directed cycles covering previously unused major streets.
        keys=sorted(component)
        for u in keys:
            if u in taken or (G.out_degree(u)==1 and G.in_degree(u)==1):continue
            for v in G[u]:
                if v not in component or v in taken or frozenset((u,v)) in dead:continue
                def cost(a,b,t):
                    if a==v and b==u:return None
                    return t['length']*(1.9 if a in taken else 1)
                try:r=nx.single_source_dijkstra(G,v,u,weight=cost,cutoff=2300)[1]
                except nx.NetworkXNoPath:continue
                if len(r)<3 or len(r)>360:continue
                p=np.array([u]+r);diff=np.diff(p,axis=0);lens=np.linalg.norm(diff,axis=1)
                if lens.sum()<155 or lens.sum()>2300:continue
                vec=diff/lens[:,None]
                normals=np.column_stack([vec[:,1],-vec[:,0]])
                ofs=np.array([G[a][b]['offset'] for a,b in zip([u]+r,r)])[:,None]
                shift=normals*ofs
                lane=p[:-1]+(shift+np.roll(shift,1,axis=0))*.5
                smooth=[]
                for j,q in enumerate(lane):
                    a=lane[j-1];b=lane[(j+1)%len(lane)]
                    d1=q-a;d2=b-q
                    start=q-d1*min(.32,4/max(.001,np.linalg.norm(d1)))
                    end=q+d2*min(.32,4/max(.001,np.linalg.norm(d2)))
                    if np.linalg.norm(d1)+np.linalg.norm(d2)>8:
                        smooth.extend([start,.25*start+.5*q+.25*end,end])
                    else:smooth.append(q)
                line=sh.LineString(smooth+[smooth[0]]).simplify(.22)
                length=line.length
                pts=[(x,0,z) for x,z in line.coords];count+=1
                buf=record(14,count,pts,0,0,length)
                for k in set(tile(x,z) for x,_,z in pts):tiles[k]+=buf
                taken.update(r)
                break
    print(count,len(taken))
    import roadflow
    roadflow.CACHE.mkdir(parents=True,exist_ok=True)
    source=roadflow.CACHE/'osm.hk'
    pack(source,tiles)
    roadflow.build(source,Path('data'))
    roadflow.check_widths()
if __name__=='__main__':compile()
