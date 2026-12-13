"""CC0 photographic cloud domes, cropped above the horizon."""
import json,subprocess,hashlib
from pathlib import Path
from PIL import Image
from concurrent.futures import ThreadPoolExecutor
DOMES=['kloppenheim_07_puresky','kloofendal_48d_partly_cloudy_puresky','qwantani_night_puresky',
       'kloofendal_overcast_puresky','qwantani_sunset_puresky']
def fetch(path,url):
    if not path.exists():
        subprocess.run(['curl','-fsSL','--max-time','210','--retry','2',url,'-o',str(path)],check=True)
    return path
def sky(i):
    name=DOMES[i]
    meta=json.loads(fetch(Path('raw/'+name+'.json'),'https://api.polyhaven.com/files/'+name).read_text())
    resource=meta['tonemapped']
    path=fetch(Path('raw/'+name+'.jpg'),resource['url'])
    if hashlib.md5(path.read_bytes()).hexdigest()!=resource['md5']:raise ValueError('checksum '+name)
    Image.MAX_IMAGE_PIXELS=300000000
    im=Image.open(path)
    im.draft('RGB',(3100,1550))
    im=im.crop((0,0,im.width,im.height//2))
    im=im.resize((3584,896),Image.Resampling.LANCZOS)
    im.save('data/sky'+str(i)+'.jpg',quality=92,optimize=True)
    print(i,name,flush=True)
if __name__=='__main__':
    with ThreadPoolExecutor(2) as pool:list(pool.map(sky,range(5)))
