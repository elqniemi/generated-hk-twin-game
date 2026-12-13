"""Generate small destination thumbnails from the actual game at seed 852.
No Web or ImageGen concept art is used for the launcher or gameplay previews.
"""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
import subprocess as sp
import sys,os,re
codes=re.findall(r'\{"([a-z\-]+)","',Path('src/places.hpp').read_text())
assert len(codes)==16, codes
program=sys.argv[1] if len(sys.argv)>1 else 'build/harbour'
def capture(code):
    path='shots/place-'+code+'.png'
    args=[program,'--mute','--place',code,'--quality','2','--size','1440','900','--seed','852','--no-hud','--capture',path]
    if code=='macchina':args.extend(['--enter','--yaw','-1.482','--pitch','-.259'])
    if not os.environ.get('DISPLAY'):args=['xvfb-run','-a']+args
    result=sp.run(args,capture_output=True,text=True)
    print(code, result.returncode,result.stderr.strip().splitlines()[-4:],flush=True)
    result.check_returncode()
    return path
def make():
    Path('shots').mkdir(exist_ok=True)
    atlas=Image.new('RGB',(512*4,264*4))
    with ThreadPoolExecutor(2) as pool:
        for i,path in enumerate(pool.map(capture,codes)):
            im=Image.open(path)
            pic=im.crop((0,79,1440,821)).convert("RGB")
            atlas.paste(pic.resize((512,264),Image.Resampling.LANCZOS),(i%4*512,i//4*264))
    atlas.save('data/places.jpg',quality=89,optimize=True)
if __name__=='__main__':make()
