"""Small curated set of real 3D-BIT00 assets. Coordinates in each source
mesh (not a bounding-box guess) are checked against the selected tower ID.
"""
from spatial import index,Sheet,at
from bit_terrain import load3ds
import numpy as np
from pathlib import Path
import math,concurrent.futures as cf,sys,re
LANDMARKS=[
 (1103127344,-309.1,4398.8,'Bank of China Tower'),
 (1103122766,-545.4,3732.1,'Two International Finance Centre'),
 (1108242547,-447.7,1730.1,'International Commerce Centre'),
 (1103126797,923.3,4314.2,'Central Plaza'),
 (1103123390,-1014.3,3808,'The Center'),
 (1103127201,-415.6,4369.5,'Cheung Kong Center'),
 (1103122150,5030.6,3643.6,'One Island East'),
 (1103126706,-517.9,4286,'HSBC Main Building'),
 (1103124531,-558.1,3986.2,'Jardine House'),
 (1108244403,512,2813.7,'Former Kowloon-Canton Railway Clock Tower'),
 (1103124251,873.9,3985.8,'Hong Kong Convention and Exhibition Centre'),
 (1108235214,404.8,18.8,'Langham Place'),
 (1108244290,741.1,2615,'The Peninsula'),
 (1103122978,-785.2,3752.5,'One International Finance Centre'),
 (1108244397,785.7,2821.5,'Hong Kong Museum of Art'),
 (1108244354,729.2,2747.2,'Hong Kong Space Museum'),
 (1103130383,723,4909.1,'Hopewell Centre'),
 (1103127742,-506.7,4453.4,"St. John's Cathedral"),
 (1810178835,92.3,1654.6,'Hong Kong West Kowloon Station'),
 (1103127459,-90.9,4407,'Lippo Centre 1'),(1103127279,-129.3,4375.4,'Lippo Centre 2'),
 (1103131449,-1505.5,5289.1,'The Peak Tower'),
 (1103124226,-640.1,3937.7,'One Exchange Square'),
 (1103123897,-652.4,3887.7,'Two Exchange Square')]
def candidates(sheet,x,z):
    for name,m in sheet.records.items():
        if not re.match(r'B[0-9]+.*\.3ds$',name,re.I):continue
        tx,tz=int(name[1:6])-35000,20000-int(name[6:11])
        tex=name[:-4]+'.jpg'
        if tex not in sheet.records:continue
        d=math.hypot(tx-x,tz-z)
        if d<125:yield (d,name,tex)
def getv(item,texture=False):
    key,x,z,title=item
    try:
        sheet=Sheet(at(x,z),'3DS');sheet.read(full=True)
        choices=sorted(candidates(sheet,x,z))
        if not choices:print(title,'-- no file',flush=True);return
        d,name,tex=choices[0]
        if d>27:
            print(title,round(d,1),name,'-- verify coordinates',flush=True);return
        out=load3ds(sheet.get(name))
        v=np.vstack([o['v'] for o in out]);v[:,0]-=835000;v[:,1]=820000-v[:,1]
        height=v[:,2].max()
        print(title,sheet.name,name,len(v),'vertices',np.round(np.nanmin(v,0),1),np.round(np.nanmax(v,0),1),'UV',all('uv'in o for o in out),'texture',sheet.records[tex][1],flush=True)
        if texture:sheet.get(tex)
        return key,name,sheet,out
    except Exception as e:
        print(title,'error',str(e),flush=True)

def simplify(v,f,triangles,err):
    """Preserve UV seams and use the original vertex attributes on the LOD."""
    import ctypes as c
    lib=c.CDLL('libmeshoptimizer.so')
    fn=lib.meshopt_simplify
    fn.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t,c.c_size_t,
                 c.c_size_t,c.c_float,c.c_uint,c.c_void_p]
    fn.restype=c.c_size_t
    vv=np.ascontiguousarray(v,'<f4')
    ff=np.ascontiguousarray(f,'<u4')
    out=np.empty_like(ff)
    count=fn(out.ctypes.data,ff.ctypes.data,ff.size,vv.ctypes.data,len(vv),vv.strides[0],
             triangles*3,err,0,None)
    return out.reshape(-1)[:count].reshape(-1,3)
def build():
    import struct
    from PIL import Image
    from geo import pack,string
    tiles={};meta=[]
    folder=Path('data/landmarks');folder.mkdir(exist_ok=True)
    for num,item in enumerate(LANDMARKS):
        ident,x,z,title=item
        if ident in (1108244397,1103127742,1810178835):continue # neighbouring parts only
        res=getv(item,True)
        if not res:raise RuntimeError('missing '+title)
        key,name,sheet,parts=res
        assert ident==key
        v,uv,f=[],[],[]
        for o in parts:
            f.extend(np.asarray(o['f'],dtype='<u4')+len(v))
            v.extend(o['v']);uv.extend(o['uv'])
        v=np.asarray(v,dtype='<f4');uv=np.asarray(uv,dtype='<f4');f=np.asarray(f,dtype='<u4')
        v=v[:,[0,2,1]];v[:,0]-=835000;v[:,2]=820000-v[:,2]
        ok=np.all(np.isfinite(v),1)
        f=f[ok[f].all(1)]
        uv[:,1]=1-uv[:,1]
        uv[np.abs(uv)>8]=.5
        uv[~np.isfinite(uv)]=.5
        poly=v[f]
        face=np.cross(poly[:,1]-poly[:,0],poly[:,2]-poly[:,0])
        f=f[np.linalg.norm(face,axis=1)>.0001]
        used,rev=np.unique(f,return_inverse=True)
        v,uv,f=v[used],uv[used],rev.reshape(-1,3)
        assert np.isfinite(v).all() and len(v)<65535
        assert np.linalg.norm(np.mean(v[:,[0,2]],0)-[x,z])<160
        near=simplify(v,f,min(len(f),13000),.001)
        far=simplify(v,f,min(len(f),350),.012)
        print('  tris',len(f),len(near),len(far),flush=True)
        content=struct.pack('<III',len(v),len(near),len(far))
        content+=v.astype('<f4').tobytes()+uv.astype('<f4').tobytes()
        content+=near.astype('<u2').tobytes()+far.astype('<u2').tobytes()
        tiles[num,0]=content
        lo=v.min(0);hi=v.max(0)
        meta.append('\t'.join(map(str,[ident,num,title,name,sheet.name,*lo,*hi])))
        im=Image.open(sheet.cache/(name[:-4]+'.jpg')).convert('RGB')
        for n,s in [(1,1536),(0,384)]:
            im.resize((s,s),Image.Resampling.LANCZOS).save(folder/(str(num)+'-'+str(n)+'.jpg'),quality=91 if n else 87)
    Path('data/landmarks.txt').write_text('\n'.join(meta)+'\n')
    pack('data/landmarks.hk',tiles)
if __name__=='__main__':
    if 'build' in sys.argv:build()
    else:
        with cf.ThreadPoolExecutor(2) as ex:list(ex.map(lambda item:getv(item,'textures' in sys.argv),LANDMARKS))
