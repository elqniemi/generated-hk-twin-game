"""Small offline street atlas for Harbour's full-city map.

The overview is a 15.625 m shaded relief with actual coast, land use,
survey footprints and roads. At walking scales the game draws the source
polygons and labels on top. All geometry is in the shared HK1980 frame.
"""
from pathlib import Path
import math
import pickle
import sys
import cv2 as cv
import numpy as np
from PIL import Image
import osmium as osm
from scipy import ndimage as nd
from geo import dem, record, pack, xy
from inspect_tile import all_tiles
from osm import label

W, H = 4096, 3072
origin = np.array([-35000., -28000.])
spacing = 64000. / W
cv.setNumThreads(3)


def pixel(p):
    return np.int32(np.rint((p-origin)/spacing-.5))


def overview(roads, parks):
    def sampled(field, order):
        xs = (np.arange(W, dtype='f4')+.5)*(spacing*.2)
        ys = (np.arange(H, dtype='f4')+.5)*(spacing*.2)
        return cv.remap(np.asarray(field, dtype='u1' if field.dtype==bool else field.dtype),
                        *np.meshgrid(xs,ys),order,borderMode=cv.BORDER_CONSTANT,
                        borderValue=1 if order==cv.INTER_NEAREST else 0)

    height = sampled(dem,cv.INTER_LINEAR)
    sea = sampled(np.load('raw/sea.npy',mmap_mode='r'),cv.INTER_NEAREST)
    # Include the observed reservoirs, sports grounds, beaches and parks.
    land = np.zeros((H,W),np.uint8)
    for _,kind,_,geom in parks:
        if geom.area<200:continue
        cv.fillPoly(land,[pixel(np.asarray(geom.exterior.coords))],int(kind))
    sea[land==2]=1
    mask = np.zeros((H,W),np.uint8)
    for _,items in all_tiles('blocks'):
        for *_,p,_extra in items:
            if len(p)>=3:
                cv.fillPoly(mask,[pixel(p[:,[0,2]])],255)
    mass = cv.GaussianBlur(mask,(0,0),3.7).astype('f4') / 122.
    ink = np.zeros((H,W),np.uint8)
    for _,kind,flags,_width,_,pts in roads:
        if kind<=6 and not flags&64:
            cv.polylines(ink,[pixel(pts)],False,255,1,cv.LINE_AA)
    network = cv.GaussianBlur(ink,(0,0),4.3).astype('f4') / 90.
    urban = np.clip(np.maximum(mass, network*1.27),0.,1.)
    urban = np.maximum(urban,mask.astype('f4')*.0039)
    urban[(land==1)|(land==4)]*=.23
    height = cv.GaussianBlur(height,(0,0),.66)
    z,x = np.gradient(height,spacing)
    normal = np.clip((x+z+.5)/np.sqrt(1+x*x+z*z)-.5,-1.,1.)
    terrain = np.clip(height / 280.,0.,1.)
    ticks = np.clip(1.-abs((height+25)%50-25)/2.9,0.,1.)*(height>35)
    depth = cv.distanceTransform(sea, cv.DIST_L2, 5)
    shore = np.exp(-depth/9.)
    shelf = np.maximum(0.,1.-abs((depth+6.)%12.-6.)*.87)*np.exp(-depth/68.)
    out = np.empty((H,W,3),np.uint8)
    for c in range(3):
        value = (24,55,51)[c]+terrain*(12,17,13)[c]+normal*(27,43,33)[c]+ticks*(6,9,7)[c]
        value = value*(1-urban) + urban*((35,50,62)[c] + normal*12)
        value += mask.astype('f4')*(9,11,13)[c]/255.
        value[(land==3)]=(100,96,75)[c]
        water = (8,28,44)[c]+shore*(6,16,20)[c]+shelf*(5,8,9)[c]
        out[:,:,c]=np.uint8(np.clip(np.where(sea,water,value),0,255))
    # Draw sub-pixel road casings at 2x before downsampling. These are
    # context only. Detailed junctions come from the live vector tiles.
    image=cv.resize(out,(W*2,H*2),interpolation=cv.INTER_CUBIC)
    bands=[[] for _ in range(7)]
    for _,kind,flags,width,_,pts in roads:
        if kind<=6 and not flags&64:
            bands[kind].append(np.int32(np.rint((pts-origin)*(2/spacing)-.5)))
    for kind in range(6,0,-1):
        col=[(),(119,134,140),(97,114,124),(79,99,112),(63,82,94),(55,73,83),(48,66,79)][kind]
        if kind<=2:cv.polylines(image,bands[kind],False,(23,37,48),3,cv.LINE_AA)
        cv.polylines(image,bands[kind],False,col,1,cv.LINE_AA)
    image=cv.resize(image,(W,H),interpolation=cv.INTER_AREA)
    target=Path('data/atlas.jpg')
    Image.fromarray(image).save('raw/atlas.jpg',quality=93,subsampling=0,optimize=True)
    Path('raw/atlas.jpg').replace(target)
    print(target,target.stat().st_size,flush=True)


def names(roads,parks):
    # Smaller type means a larger label in the overview.
    result={}
    def add(kind,idx,name,p,size=0.):
        if not name or len(name.encode())>156:return
        x,z=map(float,p)
        if not (-34800<x<28500 and -27800<z<19700):return
        key=(kind,name,int(x//240),int(z//240))
        if key in result and result[key][0]>=size:return
        result[key]=(size,record(94,idx,[(x,0,z)],kind,0,size,0,name))
    class Labels(osm.SimpleHandler):
        def node(self,n):
            t=n.tags
            typ={'city':1,'town':2,'borough':2,'suburb':3,'neighbourhood':4,
                 'quarter':4,'village':5,'island':5}.get(t.get('place'))
            if not typ:
                typ={'peak':6,'beach':7,'bay':8,'cape':8}.get(t.get('natural'))
            if not typ and t.get('tourism') in ('viewpoint','attraction','museum'):typ=9
            if not typ and t.get('amenity')=='ferry_terminal':typ=10
            if not typ:return
            size=0.
            try:size=float(t.get('ele') or 0)
            except ValueError:pass
            add(typ,n.id,label(t),xy(n.location.lon,n.location.lat),min(1000,max(0,size)))
    Labels().apply_file('raw/hong-kong-latest.osm.pbf')
    for idx,kind,name,geom in parks:
        if name and geom.area>900:
            add({1:11,2:8,3:7,4:11}[kind],idx,name,geom.representative_point().coords[0],math.sqrt(geom.area))
    longest={}
    for idx,kind,flags,width,name,pts in roads:
        if not name or flags&64 or kind>8:continue
        length=np.linalg.norm(np.diff(pts,axis=0),axis=1)
        if not len(length):continue
        d=length.sum()*.5
        a=np.cumsum(length)
        i=min(len(length)-1,int(np.searchsorted(a,d)))
        p=pts[i+1]+(pts[i]-pts[i+1])*((a[i]-d)/max(length[i],.001))
        key=(name,int(p[0]//1400),int(p[1]//1400))
        if key not in longest or longest[key][0]<d:longest[key]=(d,idx,p)
    for (name,_,_),(d,idx,p) in longest.items():
        add(12,idx,name,p,d*2)
    rows=sorted(result.items(),key=lambda item:(item[0][0],-item[1][0],item[0][1:]))
    with open('raw/atlas-names.txt','w') as f:
        for (k,name,_,_),_ in rows:print(k,name,file=f)
    print('Labels',len(rows),flush=True)
    # At district scale load only the visible road centrelines. Store
    # compact, quantised strokes in kilometre cells. At street scale the
    # high precision source packs take over for addresses and shops.
    import struct
    from collections import defaultdict
    tiles=defaultdict(bytearray)
    for idx,kind,flags,width,street,pts in roads:
        if kind>6 or flags&64 or len(pts)<2:continue
        points=cv.approxPolyDP(np.asarray(pts,dtype='f4'),.8 if kind<4 else 1.4,False).reshape(-1,2)
        groups=defaultdict(list)
        for a,b in zip(points[:-1],points[1:]):
            if abs(a[0]-b[0])+abs(a[1]-b[1])<.24:continue
            u,v=map(math.floor,(a+b)/2048)
            groups[u,v].append((a,b))
        for (u,v),lines in groups.items():
            local=np.asarray(lines)-[u*1024,v*1024]
            values=np.rint(local*8)
            assert values.min()>=-32768 and values.max()<32768
            tiles[u,v]+=struct.pack('<BBH',kind|(flags&32),int(min(255,round(width*4))),len(lines))
            tiles[u,v]+=values.astype('<i2').tobytes()
    tiles[1000,1000]=b''.join(r[1][1] for r in rows)
    pack('data/atlas.hk',tiles)


if __name__=='__main__':
    roads=pickle.load(open('raw/roads.pickle','rb'))
    parks=pickle.load(open('raw/parks.pickle','rb'))
    if '--labels-only' not in sys.argv:overview(roads,parks)
    if '--relief-only' not in sys.argv:names(roads,parks)
