"""Reproject the Highways Department lamp inventory and match landmark storeys.

Use the same inputs as tools/streetscape.py and tools/skyline.py. These are
estimates of pools of light, independent of the close model of each lamp.
"""
from pathlib import Path
import csv
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from geo import xy
from inspect_tile import all_tiles
from survey import ROOT

def pool(points,cx,cz,pitch):
    size=2048
    raw=np.zeros((size,size),dtype='f4')
    p=(points-[cx,cz])/pitch+(size-1)/2.
    p=p[np.isfinite(p).all(axis=1)&(p.min(axis=1)>=0)&(p.max(axis=1)<size-1)]
    corner=np.floor(p).astype(int)
    a,b=(p-corner).T
    x,z=corner.T
    for i,dx in enumerate((1-a,a)):
        for j,dz in enumerate((1-b,b)):
            np.add.at(raw,(z+j,x+i),dx*dz)
    assert abs(raw.sum()-len(p))<.2
    # A small luminous base, direct pool, reflected fill from the street.
    # Limit large concentrations around junctions before JPEG compression.
    field=np.zeros_like(raw)
    for radius,weight in [(1.48,.5),(6.1,.68),(16.,.088)]:
        sigma=max(radius/pitch,.47)
        spread=gaussian_filter(raw,sigma=sigma)
        field+=spread*(weight*2.*np.pi*(radius/pitch)**2)
    print(f'{pitch} m samples, {len(p)} lamp centres')
    return np.rint(255*(1-np.exp(-field*1.54))).astype('uint8')

def build():
    with (ROOT/'lamps.csv').open(encoding='utf-8-sig') as f:
        ll=np.array([(float(r['Longitude']),float(r['Latitude'])) for r in csv.DictReader(f)])
    points=np.column_stack(xy(*ll.T))
    levels=[pool(points,0,0,32),pool(points,960,960,6),pool(points,256,2992,2)]
    Image.fromarray(np.vstack(levels)).save('data/lamps.jpg',quality=91,optimize=True)
    table={int(v.split('\t',1)[0]) for v in Path('data/landmarks.txt').read_text().splitlines()}
    matched={}
    for _,features in all_tiles('blocks'):
        for k,sub,n,uid,base,top,label,ring,_ in features:
            if k!=1 or uid not in table or n==0:continue
            if uid in matched and top-base<=matched[uid][1]-matched[uid][0]:continue
            matched[uid]=base,top,n,sub
    with Path('data/storeys.txt').open('w') as f:
        for uid,(base,top,n,sub) in sorted(matched.items()):
            print(uid,f'{base:.3f}',f'{top:.3f}',n,sub,file=f)
    print(len(matched),'matched survey counts,',sum(2.62<(y-x)/n<5.12 for x,y,n,_ in matched.values()),'plausible pitches')
if __name__=='__main__':build()
