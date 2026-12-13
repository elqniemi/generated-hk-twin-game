"""Resample open LandsD 3D-BIT00 bare-ground triangles in HK1980 metres.
A cached .3ds is normally under 500 kB. Images in the published ZIP remain
on the origin server. Download priority follows the rapid transit network.
"""
from spatial import index, Sheet, ROOT
from pathlib import Path
import numpy as np
import struct,sys,math,io
import concurrent.futures as cf
import zlib,time,traceback
def load3ds(s):
    out=[]
    def walk(a,b,obj=None):
        while a+6<=b:
            k,n=struct.unpack_from('<HI',s,a)
            if n<6 or a+n>b:raise ValueError('Malformed chunk')
            if k in [0x4d4d,0x3d3d]:walk(a+6,a+n)
            if k==0x4000:
                p=s.index(b'\x00',a+6)
                walk(p+1,a+n)
            if k==0x4100:
                item={}
                walk(a+6,a+n,item)
                if 'v' in item and 'f' in item:out.append(item)
            if k in [0x4110,0x4120,0x4140] and obj is not None:
                count=struct.unpack_from('<H',s,a+6)[0]
                field,dt,cols={0x4110:('v','<f4',3),0x4120:('f','<u2',4),0x4140:('uv','<f4',2)}[k]
                obj[field]=np.frombuffer(s,dtype=dt,count=cols*count,offset=a+8).reshape(-1,cols)[:,:3].copy()
            a+=n
    walk(0,len(s))
    if not out:raise ValueError('Empty mesh')
    return out
def fetch(item):
    i,a=item
    ident=a['SHEETNO']
    sheet=Sheet(a,'3DS')
    try:
        if (sheet.cache/'full.json').is_file():sheet.read(full=True)
        else:sheet.read(suffix=12288)
        d=sheet.terrain()
        if d is None:return i,ident,'NO TERRAIN'
        parts=load3ds(d)
        return i,ident,len(d)
    except Exception as e:
        return i,ident,'ERROR '+str(e)[:90]
def priority():
    stops=[tuple(map(float,s.split('\t')[4:7:2])) for s in open('data/stations.txt')]
    stops+=[(-1817,5329),(3395,5200),(946,3170),(-800,3750),(-540,3850),(-319,4400),(-440,1740),(1260,4030)]
    def score(a):
        x=a['Min_x']+375-835000;z=820000-a['Min_y']-300
        d=min(math.hypot(x-p,z-q) for p,q in stops)
        return (d,math.hypot(x,z))
    return sorted(index().values(),key=score)
def run(lo,hi):
    seg=priority()[lo:hi]
    print('Retrieving bare terrain for',len(seg),'sheets',flush=True)
    total=0;bad=0;started=time.monotonic()
    with cf.ThreadPoolExecutor(3) as exe:
        # Keep requests small, limit concurrency and stop early on a general failure.
        for bucket in range(0,len(seg),30):
            errors=0
            for i,name,res in exe.map(fetch,enumerate(seg[bucket:bucket+30],bucket+lo)):
                if isinstance(res,int):total+=res
                elif 'ERROR' in res:errors+=1;bad+=1
                print(i,name,res,flush=True)
            print('progress',lo+bucket+30,'%.1f MB processed'%(total*1e-6),'failures',bad,'%.1f sec'%(time.monotonic()-started),flush=True)
            if errors>=20:raise RuntimeError('fetch paused due to failed transfers')
if __name__=='__main__':run(int(sys.argv[1]) if len(sys.argv)>1 else 0,int(sys.argv[2]) if len(sys.argv)>2 else 10000)
