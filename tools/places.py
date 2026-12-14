"""Generate small destination thumbnails from the actual game at seed 852.
No Web or ImageGen concept art is used for the launcher or gameplay previews.
"""
import argparse
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
import subprocess as sp
import os,re
codes=re.findall(r'\{"([a-z\-]+)","',Path('src/places.hpp').read_text())
assert len(codes)==20, codes
def capture(code,program,reuse):
    path='shots/place-'+code+'.png'
    if reuse and Path(path).exists():return path
    quality='3' if code in ('lkf','temple-street','times-square','choi-hung') else '2'
    args=[program,'--mute','--place',code,'--quality',quality,'--samples','4','--size','1440','900','--seed','852','--no-hud','--capture',path]
    if code=='macchina':args.extend(['--enter','--yaw','-1.482','--pitch','-.259'])
    if not os.environ.get('DISPLAY'):args=['xvfb-run','-a']+args
    result=sp.run(args,capture_output=True,text=True)
    print(code, result.returncode,result.stderr.strip().splitlines()[-4:],flush=True)
    result.check_returncode()
    return path
def make():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('program',nargs='?',default='build/harbour')
    parser.add_argument('--reuse',action='store_true',help='Keep existing screenshots and capture only missing places.')
    args=parser.parse_args()
    Path('shots').mkdir(exist_ok=True)
    atlas=Image.new('RGB',(480*5,240*4))
    with ThreadPoolExecutor(2) as pool:
        for i,path in enumerate(pool.map(lambda code:capture(code,args.program,args.reuse),codes)):
            with Image.open(path) as im:
                pic=im.crop((0,90,1440,810)).convert("RGB")
            atlas.paste(pic.resize((480,240),Image.Resampling.LANCZOS),(i%5*480,i//5*240))
    tmp=Path('data/places.jpg.tmp')
    atlas.save(tmp,format='JPEG',quality=91,optimize=True)
    tmp.replace('data/places.jpg')
if __name__=='__main__':make()
