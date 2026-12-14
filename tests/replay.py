"""Frame reproducibility on one renderer. Run under Xvfb for headless GL.

A station street arrival loads and populates an adjoining neighbourhood.
Then --ground replaces the camera before capture. The resulting frame must
agree with the direct arrival, even if the cached tiles and LODs differ.
"""
import argparse
import hashlib
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

ROOT=Path(__file__).resolve().parents[1]
def capture(path,exe,base,args):
    result=subprocess.run([exe,*base,*args,"--mute","--no-hud","--capture",path],
        cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    if result.returncode or ' GL 0,' not in result.stdout or not path.is_file():
        raise RuntimeError(result.stdout)
    return hashlib.sha256(path.read_bytes()).hexdigest()

def verify(root,exe,quality):
    base=['--quality',str(quality),'--weather','1','--time','2','--size','1280','720']
    ground=['--ground','549.8','-104','3','.089']
    visits=[('fresh',ground),('repeat',ground),('via-exit',['--station','MOK','--street',*ground]),
            ('new-seed',[*ground,'--seed','853'])]
    digests={}
    for name,args in visits:
        digest=capture(root/f'q{quality}-{name}.png',exe,base,args)
        digests[name]=digest
        print(f'quality {quality} {name:10s} {digest[:16]}',flush=True)
    if len({digests[k] for k in ('fresh','repeat','via-exit')})!=1:
        raise AssertionError('The scene depends on visit order or an unstable input')
    if digests['fresh']==digests['new-seed']:
        raise AssertionError('The new seed did not regenerate visible scenery')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('binary',type=Path,nargs='?',default=ROOT/'build/harbour')
    p.add_argument('--quality',type=int,choices=[0,1,2,3],action='append')
    p.add_argument('--keep',type=Path,help='retain frames in this folder')
    args=p.parse_args()
    with TemporaryDirectory() as tmp:
        folder=(args.keep or Path(tmp)).resolve()
        folder.mkdir(parents=True,exist_ok=True)
        for q in args.quality or [0,1,2,3]:verify(folder,args.binary.resolve(),q)
