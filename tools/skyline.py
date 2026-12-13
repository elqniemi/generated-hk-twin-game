"""Small mip level for the skyline beyond the fully-modelled streets.
Keep the actual tower location, orientation, roof and podium heights.
"""
from inspect_tile import *
from collections import defaultdict, Counter
def make():
    tiles=defaultdict(bytearray);counts=Counter()
    models=set(int(s.split('\t')[0]) for s in open('data/landmarks.txt'))
    for key,features in all_tiles('blocks'):
        for k,t,flags,idx,a,b,n,p,extra in features:
            if k!=1:continue
            if idx in models:counts['models']+=1;continue
            if b-a<23.5 or b-a>550:continue
            g=sh.Polygon(p[:,[0,2]])
            if g.area<60:continue
            g=g.simplify(2.85,preserve_topology=True)
            if g.area<50:continue
            coords=sh.get_coordinates(g)[:-1]
            if len(coords)>9:
                coords=sh.get_coordinates(g.minimum_rotated_rectangle)[:-1]
            if len(coords)<3:continue
            pts=np.column_stack([coords[:,0],np.zeros(len(coords)),coords[:,1]])
            tiles[key[0]//3,key[1]//3]+=record(15,idx,pts,t,flags,a,b)
            counts['blocks']+=1;counts['points']+=len(pts)
    print(counts);pack('data/skyline.hk',tiles)
if __name__=='__main__':make()
