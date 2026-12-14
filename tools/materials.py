"""Small repeatable CC0 surface library, stored in GL array order."""
import json, hashlib, concurrent.futures as cf, urllib.request as req
from pathlib import Path
from PIL import Image
import time
MATERIALS='asphalt_02 brick_pavement_03 plastered_wall_03 painted_concrete_02 rectangular_facade_tiles large_grey_tiles terrazzo_tiles square_tiled_wall painted_metal_shutter metal_plate_02 leafy_grass worn_asphalt concrete_floor_02 worn_plaster_wall brick_wall_07 rough_concrete herringbone_pavement concrete_pavement concrete_tiles_02 clean_asphalt asphalt_06 rocky_trail rocky_trail_02 gravel_concrete_04 grey_stone_path cobblestone_floor_05'.split()
def fetch(p,url):
    if not p.exists():
        for i in range(4):
            try:
                b=req.urlopen(req.Request(url,headers={'User-Agent':'HKCityExplorer/1.0 asset preparation'}),timeout=45).read()
                p.write_bytes(b);break
            except Exception:
                if i==3:raise
                time.sleep(2**i)
    return p
def material(t):
    name=MATERIALS[t]
    d=json.loads(fetch(Path(f'raw/{name}.json'),'https://api.polyhaven.com/files/'+name).read_bytes())
    for k,key in enumerate(['Diffuse','nor_gl','Rough']):
        f=d[key]['1k']['jpg']
        p=fetch(Path(f'raw/{name}-{key}.jpg'),f['url'])
        assert hashlib.md5(p.read_bytes()).hexdigest()==f['md5']
        im=Image.open(p).convert("RGB")
        if k==0:
            im.resize((768,768),Image.Resampling.LANCZOS).save(f'data/materials/{t}.jpg',quality=90)
        if k==1: norm=im
        if k==2:
            Image.merge('RGB',(*norm.split()[:2],im.convert("L"))).resize((512,512),Image.Resampling.LANCZOS).save(f'data/materials/n{t}.jpg',quality=90,subsampling=0)
    print(t,name,flush=True)
if __name__=='__main__':
    Path('data/materials').mkdir(exist_ok=True,parents=True)
    with cf.ThreadPoolExecutor(4) as exe:list(exe.map(material,range(len(MATERIALS))))
