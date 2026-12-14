"""Pack LandsD pedestrian XYZ lines, keeping the HKPD coordinates and type."""
from geo import *
from collections import defaultdict, Counter
import pyogrio as ogr
def paths():
    tiles=defaultdict(bytearray)
    counts=Counter()
    for indoor,src in enumerate(('52265','78665')):
        df=ogr.read_dataframe(glob.glob('raw/'+src+'/*.gdb')[0],layer='PedestrianRoute',
            columns=['PedestrianRouteID','FeatureType','Location','AliasNameEN','WeatherProof','FloorID'])
        print(src,len(df),flush=True)
        for row in df.itertuples():
            for line in row.geometry.geoms:
                pts=[xyz(*p) for p in line.coords]
                if len(pts)<2:continue
                x,y,z=pts[0]
                subtype=int(row.FeatureType)
                name=row.AliasNameEN if indoor or subtype in (2,4,8,9,10,12) else ''
                tiles[tile(x,z)]+=record(6,row.PedestrianRouteID,pts,subtype,int(row.Location)+indoor*8+16*(row.WeatherProof==1),0,0,name)
                counts[indoor,subtype]+=1
    print(counts)
    pack('data/paths.hk',tiles,features=True)
if __name__=='__main__':paths()
