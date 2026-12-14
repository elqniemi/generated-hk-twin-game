"""Coordinates are metres, east/up/south relative to HK1980 835000,820000."""
from pathlib import Path
import zlib, struct, math, collections, json, glob
import numpy as np
from pyproj import Transformer
import shapely as sh
T=160
proj=Transformer.from_crs(4326,2326,always_xy=True)
def xy(lon,lat):
    x,y=proj.transform(lon,lat)
    return x-835000,820000-y
def xyz(x,y,z):
    return x-835000,z,820000-y
def llshape(g):
    return sh.transform(g,xy,interleaved=False)
def hkshape(g):
    return sh.transform(g,lambda x,y:(x-835000,820000-y),interleaved=False)
def tile(x,z):
    return math.floor(x/T),math.floor(z/T)
def string(s):
    b=str(s or '').replace('\n',' ').strip().encode()
    return struct.pack('<H',len(b))+b
def record(k,idx,pts,sub=0,flags=0,a=0,b=0,name='',extra=b''):
    p=np.asarray(pts,dtype='<f4').reshape(-1,3)
    return struct.pack('<BBHIffH',k,sub,flags,int(idx)&0xffffffff,a,b,len(p))+string(name)+p.tobytes()+extra
def pack(path,tiles,*,features=False):
    if features:
        from feature_bytes import compress_page
    tmp=Path(str(path)+'.new.tmp')
    with open(tmp,'wb') as out:
        out.write(struct.pack('<I',len(tiles)))
        out.seek(4+16*len(tiles))
        directory=[]
        for (x,z),content in sorted(tiles.items()):
            if features:
                buf,size=compress_page(content)
            else:
                buf,size=zlib.compress(content,6),len(content)
            directory.append(struct.pack('<hhIII',x,z,out.tell(),len(buf),size))
            out.write(buf)
        out.seek(4);out.writelines(directory)
    tmp.replace(path)
    print(path,len(tiles),Path(path).stat().st_size,flush=True)
def terrain():
    f=Path('raw/city_ground.npy') if Path('raw/city_ground.npy').is_file() else Path('raw/terrain.npy')
    if not f.exists():
        import rasterio
        with rasterio.open('raw/Whole_HK_DTM_5m.asc') as src:
            dem=src.read(1).astype('f4')
        dem[dem<-10]=0
        np.save(f,dem)
    return np.load(f,mmap_mode='r')
def ground(x,z,grid=None):
    if grid is None:grid=dem
    return float(grid[max(0,min(9600,round(5600+z/5))),max(0,min(12750,round(7000+x/5)))])
dem=terrain()
def terrain_page(heights):
    """Interleave signed slope changes, then put the high bytes together."""
    d=np.array(heights,dtype='<i2',copy=True)
    if d.shape!=(32,32):
        raise ValueError('Expected a 32 by 32 tile')
    d[:,1:]-=d[:,:-1]
    d[1:,:]-=d[:-1,:]
    zigzag=((d<<1)^(d>>15)).view('<u2')
    return b'D'+zigzag.astype('u1').tobytes()+(zigzag>>8).astype('u1').tobytes()

def write_terrain(dem):
    tiles={}
    for i in range(-219,180):
        for j in range(-175,126):
            x,z=i*32+7000,j*32+5600
            s=dem[max(0,z):z+32,max(0,x):x+32]
            if not np.any(s):continue
            u=np.zeros((32,32),dtype='<i2')
            u[max(0,-z):max(0,-z)+len(s),max(0,-x):max(0,-x)+s.shape[1]]=np.rint(s*10)
            tiles[i,j]=terrain_page(u)
    pack('data/terrain.hk.tmp',tiles)
    Path('data/terrain.hk.tmp').replace('data/terrain.hk')
    write_horizon(dem)
def write_horizon(dem):
    h=np.rint(dem[::4,::4]*10).astype('<i2')
    h[:,1:]=h[:,1:]-h[:,:-1]
    Path('data/contours.hk.tmp').write_bytes(zlib.compress(h.tobytes(),6))
    Path('data/contours.hk.tmp').replace('data/contours.hk')
if __name__=='__main__':write_terrain(dem)
