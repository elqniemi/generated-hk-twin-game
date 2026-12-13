"""Estimate small private gardens from TDOP greenness around surveyed blocks.

No inferred plant is added to the observed tree inventory. Work in Hong
Kong metres. Reject overlapping streets, pavements, observed trees, park
facilities, entrances and buildings, then sample a sparse canopy skeleton.
"""
import argparse
from collections import defaultdict, Counter
import math
from pathlib import Path
import zlib
import numpy as np
import rasterio
from scipy.ndimage import uniform_filter, maximum_filter
from scipy.spatial import cKDTree
import shapely as sh
import district_photo as photo
from geo import dem, record, pack, tile
from inspect_tile import all_tiles
from streetscape import read


def patches(sheet):
    x,z,name,_=sheet
    with rasterio.open(photo.ROOT/(name+'.tif')) as raster:
        r,g,b=raster.read((1,2,3)).astype(np.float32)
    # Relative chroma tolerates variations in the lighting of each flight.
    # A two-sided threshold rejects water, cyan glass, ochre and concrete.
    hue = np.minimum((g-r-1.)*.105,(g-b-3.)*.126)
    leaf = np.clip(hue,0,1)*((g>34)&(g<167))
    strength = .55*leaf+.31*uniform_filter(leaf,3)+.14*uniform_filter(leaf,5)
    # Generate a stable corner tiebreaker for flat patches, independent of
    # the number of neighbouring sheets currently resident.
    row,col=np.indices(leaf.shape,dtype=np.uint32)
    h=((col*2654435761)^(row*201008819)^(zlib.crc32(name.encode())))&0xffff
    score=strength+.028*(h.astype('f4')/65536)
    dz,dx=np.where((score>.301)&(maximum_filter(score,size=3)==score))
    local=strength[dz,dx]
    density=uniform_filter(leaf,5)[dz,dx]
    return np.column_stack((x+1+2*dx,z+1+2*dz,local,density))


def reduce(items,objects,radius):
    points=sh.points(items[:,:2])
    if not len(objects):return items
    mask=np.ones(len(points),bool)
    # Query the point index so that an individual way's measured width can
    # determine the setback. No full-territory buffer unions are needed.
    index=sh.STRtree(points)
    _,j=index.query(objects,predicate="dwithin",distance=radius)
    mask[j]=False
    return items[mask]


def build(out,partial=False):
    lots=[]
    for k,features in all_tiles('roofs'):
        for kind,_,flags,idx,_,_,_,p,_ in features:
            if kind==80 and flags&128:lots.append(p[1,[0,2]])
    homes=cKDTree(np.asarray(lots))
    shapes,centres=[],[]
    for _,features in all_tiles('blocks'):
        for _,t,_,idx,lo,hi,name,p,_ in features:
            if len(p)<3:continue
            shape=sh.Polygon(p[:,[0,2]])
            shapes.append(shape)
            if t<10 and hi-lo>3.1 and lo<96:centres.append(p[:,[0,2]].mean(axis=0))
    near=cKDTree(np.asarray(centres))
    selected=[]
    for sheet in photo.fetch_index():
        if partial and not (photo.ROOT/(sheet[2]+'.tif')).exists():continue
        samples=patches(sheet)
        if not len(samples):continue
        pts=samples[:,:2]
        garden=homes.query(pts,distance_upper_bound=22)[0]<22
        urban=(near.query(pts,distance_upper_bound=27)[0]<27)&(samples[:,2]>.601)&(samples[:,3]>.167)
        selected.append(np.c_[samples[garden|urban],garden[garden|urban]])
    pts=np.concatenate(selected)
    before=len(pts)
    def log(stage):
        print(stage,len(pts),int(pts[:,4].sum()),'near housing',flush=True)
    log('image peaks')
    iy=np.clip(np.rint(5600+pts[:,1]/5).astype(int),1,dem.shape[0]-2)
    ix=np.clip(np.rint(7000+pts[:,0]/5).astype(int),1,dem.shape[1]-2)
    grade=np.maximum(abs(dem[iy+1,ix]-dem[iy-1,ix]),abs(dem[iy,ix+1]-dem[iy,ix-1]))
    pts=pts[(dem[iy,ix]>1.31)&(grade<3.7)]
    pts=reduce(pts,sh.make_valid(shapes),1.46)
    log('clear of buildings')
    del shapes,centres
    ways,width=[],[]
    for _,features in all_tiles('streets'):
        for kind,typ,flags,idx,w,h,name,p,_ in features:
            if kind==4 and typ==10:ways.append(sh.Point(*p[0,[0,2]]));width.append(3.9)
            if kind==2 and len(p)>1 and not flags & 64:
                ways.append(sh.LineString(p[:,[0,2]]));width.append(max(1.47,w*.5+1.02))
            if kind==5 and len(p)>2:
                ways.append(sh.Polygon(p[:,[0,2]]));width.append(1.)
    pts=reduce(pts,ways,width)
    log('off streets and parks')
    del ways,width
    paths=[]
    for _,features in all_tiles('paths'):
        for _,_,_,_,_,_,_,p,_ in features:
            if len(p)>1:paths.append(sh.LineString(p[:,[0,2]]))
    pts=reduce(pts,paths,1.51)
    del paths
    for dataset,codes,gap in [('pavement',['LVL'],.91),('trees',[],3.9)]:
        table,parts=read(dataset,codes)
        pts=reduce(pts,parts,gap)
        log(dataset)
        del table,parts
    fixed=[]
    for _,features in all_tiles('parks'):
        for kind,_,_,idx,_,_,_,p,_ in features:
            if kind==70:fixed.append(sh.Point(*p[0,[0,2]]))
            elif len(p)>2:fixed.append(sh.Polygon(p[:,[0,2]]))
    for _,features in all_tiles('metro'):
        for kind,_,_,_,_,_,_,p,_ in features:
            if kind==10:fixed.append(sh.Point(*p[0,[0,2]]))
    pts=reduce(pts,fixed,4.38)
    # Prefer broad, strong patches. Discard doubled peaks at sheet boundaries.
    index=cKDTree(pts[:,:2]);unused=np.ones(len(pts),bool)
    tiles=defaultdict(bytearray)
    counts=Counter()
    for i in np.argsort(-pts[:,2]-pts[:,3]*.71,kind='stable'):
        if not unused[i]:continue
        x,z,strength,density,garden=pts[i]
        key=tile(x,z)
        uid=zlib.crc32(f'gardens/{x:.0f}/{z:.0f}'.encode())
        height=round(float(min(9.,2.55+5.27*density+2.35*strength)),2)
        shrub=bool(density<.113 or strength<.53)
        if shrub:height=round(.67+1.55*density+.71*strength,2)
        span=round(min(height*1.14,1.26+5.97*density),2)
        if not shrub:span=max(2.1,span)
        unused[index.query_ball_point([x,z],2.65 if shrub else max(3.87,span*1.02))]=False
        tiles[key]+=record(83,uid,[(x,0,z)],int(shrub),int(garden),height,span)
        counts['shrubs' if shrub else 'trees']+=1
        counts['beside homes']+=int(garden)
    print(before,'raw peaks',dict(counts),flush=True)
    pack(out,tiles)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--partial',action='store_true',help='write a local study from currently cached sheets')
    opts=parser.parse_args()
    build(Path('raw/gardens-test.hk') if opts.partial else Path('data/gardens.hk'),opts.partial)
