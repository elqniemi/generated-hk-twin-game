"""Small street vectors from CSDI surveys and TD Traffic Aids Drawings.

Compile after tools/survey.py. All layers share 160 m tiles and 2 cm integer
locations. The client triangulates and drapes pavement polygons on the actual
terrain. No building, road, foliage or furniture mesh is stored here.
"""
import argparse
from collections import Counter, defaultdict
from pathlib import Path
import pickle
import re
import struct
import time
import numpy as np
import pyogrio as ogr
import shapely as sh
from geo import T, hkshape, tile, xy, pack, string
from survey import ROOT

SCALE=50
QUANT=T*SCALE
AIDS=ROOT/'tad'/'dTAD_IRNP.gdb'
def read(name,cols=None):
    if name.startswith('DTAD_'):
        a=ogr.read_dataframe(AIDS,layer=name,columns=cols)
        if 'ELEVATION' in a.columns:a=a[a.ELEVATION.fillna('').str.strip()=='']
    else:
        a=ogr.read_dataframe(next((ROOT/name).glob('*.gpkg')),columns=cols)
        if 'LVL' in a.columns:a=a[a.LVL=='Ground level']
    assert a.crs.to_epsg()==2326
    g=hkshape(sh.force_2d(a.geometry.values.to_numpy()))
    return a,g

def groups(geometries):
    # Vectorized assignment to tiles, with clipping only on straddling
    # geometries. Use floor at the lower end and a half-open high bound.
    bounds=sh.bounds(geometries)
    starts=np.floor(bounds[:,:2]/T).astype(np.int32)
    ends=np.floor(bounds[:,2:]/T).astype(np.int32)
    count=ends-starts+1
    lengths=np.prod(count,axis=1)
    if np.any(lengths<0) or np.any(lengths>100000):raise ValueError('bad geometry bounds')
    owners=np.repeat(np.arange(len(geometries)),lengths)
    pos=np.arange(len(owners))-np.repeat(np.cumsum(lengths)-lengths,lengths)
    xs=starts[owners,0]+pos%count[owners,0]
    zs=starts[owners,1]+pos//count[owners,0]
    cells=(xs+256)*512+zs+256
    index=np.argsort(cells,kind='stable')
    for sl in np.split(index,np.flatnonzero(np.diff(cells[index]))+1):
        if not len(sl):continue
        origin=sl[0]
        key=(int(xs[origin]),int(zs[origin]))
        part=owners[sl]
        clip=lengths[part]>1
        g=geometries[part]
        if np.any(clip):
            x,z=np.array(key)*T
            g[clip]=sh.clip_by_rect(g[clip],x,z,x+T,z+T)
        yield key,part,g

def flatten(g,polygon):
    out,ids=sh.get_parts(g,return_index=True)
    mask=sh.get_type_id(out)==(3 if polygon else 1)
    mask&=(sh.area(out)>.046 if polygon else sh.length(out)>.04)
    return out[mask],ids[mask]

def shapes(tiles,layer,codes,geo,polygon=True,tolerance=.088):
    start=time.monotonic()
    codes=np.asarray(codes,dtype=np.uint8)
    valid=~(sh.is_empty(geo)|sh.is_missing(geo))&(codes>0)
    geo=sh.simplify(geo[valid],tolerance,preserve_topology=polygon);codes=codes[valid]
    if polygon:
        bad=~sh.is_valid(geo);geo[bad]=sh.make_valid(geo[bad])
    geo,at=flatten(geo,polygon)
    codes=codes[at]
    if layer==1:
        # A slab joint must meet itself across a tile seam. Use the
        # longest exterior edge of the original lane, before clipping.
        bearings={}
        for i in np.flatnonzero(codes>15):
            d=np.diff(sh.get_coordinates(sh.get_exterior_ring(geo[i])),axis=0)
            dx,dz=d[np.argmax(np.sum(d*d,axis=1))]
            bearings[i]=round(np.arctan2(dz,dx)*7200/np.pi)%7200
    total=Counter()
    for key,owners,g in groups(geo):
        g,which=flatten(g,polygon)
        if not len(g):continue
        types=codes[owners[which]]
        if polygon:
            g=sh.orient_polygons(g)
            rings,what=sh.get_rings(g,return_index=True)
            sizes=sh.get_num_coordinates(rings)
            p=sh.get_coordinates(rings)
            ringEnd=np.cumsum(sizes)-1
            keep=np.ones(len(p),dtype=bool)
            keep[ringEnd]=False
            counts=np.bincount(what,sizes-1).astype(int)
            p=p[keep]
        else:
            p=sh.get_coordinates(g);counts=sh.get_num_coordinates(g)
        loc=np.rint((p-np.array(key)*T)*SCALE)
        assert loc.min()>=-.1 and loc.max()<=QUANT+.1
        loc=loc.astype('<u2')
        if polygon:loc[ringEnd-np.arange(len(ringEnd))-1,0]|=0x8000
        data=loc.tobytes()
        buf=tiles[key];j=0
        phases=np.zeros(len(types),dtype=int)
        if layer in (16,22) and np.any(owners.size):
            chain=sh.line_locate_point(geo[owners[which]],sh.get_point(g,0))
            if layer==16:phases=np.rint(chain*50).astype(np.int64)%65536
            # Millimetre-scale start phase within one 500 mm grating.
            else:types=np.rint(chain*500).astype(np.int64)%250+1
        finish=bytearray()
        for i,(count,sub,phase) in enumerate(zip(counts,types,phases)):
            n=int(count)
            if layer==1 and sub>15:
                # Optional fixed-size extension after the Land block.
                # Keep the original geometry, support and class intact.
                finish+=struct.pack('<BBHH',38,int(sub)>>4,i,bearings[owners[which[i]]])
                sub=int(sub)&15
            buf+=struct.pack('<BBH',layer,sub,n)
            if layer==16:buf+=struct.pack('<H',int(phase))
            buf+=data[j:j+n*4]
            total[int(sub)]+=1
            j+=n*4
        buf+=finish
    print(layer,'shapes',sum(total.values()),'types',dict(sorted(total.items())[:25]),round(time.monotonic()-start,1),'s',flush=True)

def paving(tiles):
    a,g=read('pavement',['LVL','FEAT_TYPE','SUR_TYPE_1','PAVER_TYPE'])
    def code(t,s,p):
        if 'Carriageway' in t:return 2 if s.startswith('Rigid') else 1
        if 'Island' in t:return 7
        if t=='Cycle Track':return 8
        if t=='Run-in':return 9
        if t=='Side/Back Lane':
            finish=2 if s.startswith('Rigid') else 1 if s.startswith('Flexible') else 0
            if s=='Pavers':finish=6 if 'Granite' in str(p) else 4 if p=='Clay' else 5
            return 10|(finish<<4)
        if s=='Pavers':
            if 'Granite' in str(p):return 6
            return 4 if p=='Clay' else 5
        return 3
    shapes(tiles,1,[code(t,s,p) for t,s,p in zip(a.FEAT_TYPE,a.SUR_TYPE_1,a.PAVER_TYPE)],g)

def channels(tiles):
    a,g=read('channels',['LVL'])
    shapes(tiles,22,np.ones(len(g)),g,False,.025)

def points(tiles,layer,coords,types,extra=None):
    sizes=0
    position=np.rint(np.asarray(coords)*SCALE).astype(np.int32)
    cells=(position//QUANT).tolist()
    local=(position%QUANT).tolist()
    for i,((x,z),(u,v),sub) in enumerate(zip(cells,local,types)):
        if not (-220<=x<=181 and -176<=z<=127):continue
        buf=tiles[x,z]
        buf+=struct.pack('<BBHH',layer,int(sub),u,v)
        if extra is not None:buf+=extra[i]
        sizes+=1
    print(layer,'points',sizes,flush=True)

def plates(tiles):
    a,p=read('plates',['LVL','ROAD_NAME'])
    roads,g=read('names',['ENGLISHSTREETNAME','CHINESESTREETNAME'])
    lines=sh.get_parts(g,return_index=True)
    g,idx=lines
    own=roads.iloc[idx]
    def norm(s):return re.sub(r'[^A-Z0-9]','',str(s).upper())
    names=np.array([norm(r) for r in own.ENGLISHSTREETNAME])
    code=np.array([norm(r) for r in a.ROAD_NAME])
    tree=sh.STRtree(g)
    i,j=tree.query(p,predicate='dwithin',distance=53)
    same=(names[j]==code[i])&(code[i]!='')
    i=i[same];j=j[same]
    cost=sh.distance(p[i],g[j])
    order=np.lexsort((j,cost,i))
    by,ix=np.unique(i[order],return_index=True)
    road=j[order[ix]]
    start=sh.line_locate_point(g[road],sh.centroid(p[by]))
    left=sh.line_interpolate_point(g[road],np.maximum(0,start-1.6))
    right=sh.line_interpolate_point(g[road],start+1.6)
    d=sh.get_coordinates(right)-sh.get_coordinates(left)
    bearing=np.rint(np.arctan2(d[:,1],d[:,0])*256/(2*np.pi)).astype(np.int32)%256
    coords=sh.get_coordinates(sh.centroid(p[by]))
    zh=own.iloc[road].CHINESESTREETNAME.to_numpy()
    en=own.iloc[road].ENGLISHSTREETNAME.to_numpy()
    def pretty(name):
        s=name.title().replace("'S ","'s ")
        s=re.sub(r'(?<=\d)(St|Nd|Rd|Th)\b',lambda m:m.group(0).lower(),s)
        return re.sub(r'\b(Mtr|Hku|Hk|Ii|Iii|Iv)\b',lambda m:m.group(0).upper(),s)
    words=['|'.join(' '.join(t.split()) for t in (ch,pretty(eng)) if t) for ch,eng in zip(zh,en)]
    print('matched',len(words),'of',len(a),'plates, bilingual',sum('|' in t for t in words),flush=True)
    (ROOT/'names.txt').write_text('\n'.join(sorted(set(words))))
    points(tiles,35,coords,bearing,[string(w) for w in words])

def flora(tiles):
    a,p=read('trees',['DBH','HEIGHT','SPREAD','TR_LEVEL','SPEC_TYPE'])
    p=sh.get_coordinates(sh.centroid(p))
    h=np.clip(np.rint(a.HEIGHT.fillna(5).values*4),5,128)
    spread=np.clip(np.rint(a.SPREAD.fillna(3).values*4),4,112)
    trunk=np.clip(np.rint(a.DBH.fillna(160).values/6),6,248)
    species=a.SPEC_TYPE.fillna('').str.lower()
    kind=np.zeros(len(a),dtype=int)
    for i,test in enumerate(['ficus|delonix|albizia','phoenix|roystonea|livistona|cocos|archontophoenix|palm',
                             'bombax|bauhinia|tabebuia|lagerstroemia','casuarina|eucalyptus|pinus'],1):
        kind[species.str.contains(test).values]=i
    points(tiles,37,p,h,[bytes((int(s),int(r),k)) for s,r,k in zip(spread,trunk,kind)])

def fixtures(tiles):
    import pandas as pd
    lamps=pd.read_csv(ROOT/'lamps.csv',low_memory=False)
    coords=xy(lamps.Longitude.to_numpy(),lamps.Latitude.to_numpy())
    points(tiles,34,np.column_stack(coords),np.zeros(len(lamps),np.uint8))
    for k,name in enumerate(['drains','manholes']):
        a,p=read(name,['LVL'])
        points(tiles,36,sh.get_coordinates(sh.centroid(p)),np.full(len(a),k))
    a,g=read('DTAD_RAILING_LINE',['LINETYPE','ELEVATION'])
    codes=np.where(a.LINETYPE.str.contains('BARRIER|CRASH',case=False,na=False),2,1)
    shapes(tiles,18,codes,g,False,.112)
    a,g=read('planters',[])
    shapes(tiles,21,np.ones(len(g)),g,False,.15)
    a,g=read('DTAD_TRAFFIC_LIGHT_PT',['REFNAME','ANGLE','ELEVATION'])
    ref=a.REFNAME.fillna('').str.upper()
    valid=ref.str.match(r'^[PS]\d')&a.ANGLE.notna()
    angle=np.rint(a.ANGLE.fillna(0).to_numpy()*65536/360).astype(np.int32)%65536
    mask=valid.to_numpy()
    kind=np.where(ref.str.match(r'^P2[1-7]').values,2,1)
    points(tiles,33,sh.get_coordinates(g[mask]),kind[mask],[struct.pack('<H',k) for k in angle[mask]])

def paint(tiles):
    for name in ['RD_MARK_LINE','RD_MARK_LINE_C','RST_ZONE_LINE']:
        a,g=read('DTAD_'+name,['LINETYPE','ELEVATION'])
        kind=a.LINETYPE.str.upper().str.extract(r'^RM1(\d{3})$')[0].fillna('0').astype(int).to_numpy(copy=True)
        if name=='RST_ZONE_LINE':kind[~np.isin(kind,[40,41])]=0
        # Avoid depicting guide points, studs, sign leader lines and other
        # CAD conventions as if they were paint on the ground.
        kind[~np.isin(kind,[1,2,3,4,7,9,10,11,12,13,14,15,35,36,37,40,41,43,
                            47,48,51,52,53,54,55,56,57,58,59,61,65,101,102,103,
                            104,105,106,107,108,109,161,162,178])]=0
        shapes(tiles,16,kind,g,False,.071)
    a,g=read('DTAD_YL_BOX_LINE',['ELEVATION'])
    shapes(tiles,17,np.ones(len(a)),g,False,.061)
    for layer,name in [(2,'CROSSING_LINE'),(3,'TW_STRIP_LINE')]:
        a,g=read('DTAD_'+name,['ELEVATION'])
        lines=sh.get_parts(g)
        closed=sh.is_closed(lines)&(sh.get_num_coordinates(lines)>=4)
        coord,which=sh.get_coordinates(lines[closed],return_index=True)
        polys=sh.polygons(sh.linearrings(coord,indices=which))
        area=sh.area(polys)
        polys=polys[(area>.08)&(area<46)]
        shapes(tiles,layer,np.ones(len(polys)),polys,True,.024)
    a,g=read('DTAD_RD_MARK_SYM_PT',['REFNAME','ELEVATION','ANGLE'])
    which=a.REFNAME.str.extract(r'^1(\d{3})[A-Z]?$')[0].fillna('0').astype(int).to_numpy(copy=True)
    ok=np.isin(which,[*range(17,31),33,34,47,49,115,117,119,135,136,141]) & a.ANGLE.notna().values
    angle=np.rint(a.ANGLE.values[ok]*65536/360).astype(np.int32)%65536
    points(tiles,32,sh.get_coordinates(g[ok]),which[ok],[struct.pack('<H',k) for k in angle])

def compile_layers(sections,selected):
    result=defaultdict(bytearray)
    for name,fn in sections.items():
        path=ROOT/(name+'.cache')
        if name in selected or not path.is_file():
            scope=defaultdict(bytearray)
            fn(scope)
            tmp=path.with_suffix('.partial')
            with tmp.open('wb') as f:pickle.dump(dict(scope),f,protocol=5)
            tmp.replace(path)
        else:
            with path.open('rb') as f:scope=pickle.load(f)
        print(name,len(scope),'tiles',round(sum(map(len,scope.values()))/1e6,2),'MB before compression',flush=True)
        for k,b in scope.items():result[k]+=b
    return result

if __name__=='__main__':
    sections={'paving':paving,'plates':plates,'flora':flora,'fixtures':fixtures,'paint':paint,'channels':channels}
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--refresh',nargs='*')
    p.add_argument('--output',type=Path,default=Path('data/streetscape.hk'))
    opts=p.parse_args()
    tiles=compile_layers(sections,sections if opts.refresh is None else opts.refresh)
    pack(opts.output,tiles)
