"""Directed in-engine shots for Harbour's 30-second short.

The master is always 720 simulation frames at 24 fps. Each take records
the native full-resolution RGBA, depth and game audio without resampling.
Use --proof for a fast contact sheet from the same camera and physics.
"""
import argparse
import math
import os
import copy
import subprocess
import time
from pathlib import Path
from types import SimpleNamespace

import numpy as np
from scipy.interpolate import CubicSpline
from showcase import RATE, ROOT, Scene, cafe, flight, make, tunnel

WORK = ROOT / 'raw' / 'promo'
SIZE = (3840, 2160)
FEED_SIZE = (1728, 2160)
# Adjust the vertical angle of view in projection space. The feed cut is
# rendered independently to keep moving trains, signs and architecture in
# frame where a centre crop would slice across them.
FEED_LENS = dict(crossing=1.94, rails=1.57, aboard=1.36, rainbow=1.45,
                 paddock=1.43, tunnel=1.24, taxi=1.44, square=1.54,
                 gate=1.49, bazaar=1.37, central=1.55, harbour=1.42)
# 16 bars at 128 bpm. Each bar is exactly 45 frames.
CUTS = dict(crossing=90, rails=45, aboard=33, rainbow=57, paddock=34,
            tunnel=56, taxi=45, square=79, gate=67, bazaar=34, central=90,
            harbour=90)
assert sum(CUTS.values()) == 30 * RATE


def aerial(name, weather, clock, *points):
    """Normalized take time, camera base XYZ, yaw, pitch and vertical FOV."""
    return flight(name, weather, [(t*CUTS[name]/RATE, *p) for t, *p in points],
                  f'--time {clock}')


def deck(x, h, z):
    r = np.array([47.36, 71.29])
    r /= np.linalg.norm(r)
    a, b = [4396.49, -1727.14] + x*r + z*np.array([-r[1], r[0]])
    return a, 11.46 + h - 1.66, b


def market(gate):
    # Both moves follow the surveyed market axis. Carry the simulation
    # clock over the cut so the pedestrians continue their walk.
    name='gate' if gate else 'bazaar'
    def pose(u):
        if gate:
            t=u-.055*math.sin(math.pi*u)
            side=-2.51+2.74*t
            depth=13.45-4.19*t
            angle=math.atan2(1.79,6.426)
            x=532.618+side*math.cos(angle)-depth*math.sin(angle)
            z=1492.95+side*math.sin(angle)+depth*math.cos(angle)
            return u,x,6.95-1.10*t,z,angle+math.atan2(-side,depth),.127+.144*t,51-1.4*t
        t=u+.04*math.sin(math.pi*u)
        d=3.36+6.436*t
        side=-.075+.424*t
        x=533.09+.96706*side+.25455*d
        z=1487.31+.25455*side-.96706*d
        return u,x,6.265+.193*t,z,.254-.014*t,.148-.013*t,46+1.75*t
    return aerial(name,2,8-CUTS['gate']/RATE if gate else 8,
                  *(pose(t) for t in np.linspace(0,1,CUTS[name])))


def junction():
    # Keep the first 3.5 seconds in real time for the passing taxi.
    key=np.array([
        [0,-926.24994,30.23612,4192.63808,-2.262,.273,64],
        [1,-929.71976,30.94808,4196.18482,-2.219,.226,64],
        [1.65,-931.94086,31.48068,4198.39377,-2.13,.205,64.5],
        [2.25,-934.13844,32.17832,4200.29883,-1.882,.295,66],
        [2.87,-936.40754,33.23732,4202.10753,-1.43,.52,68],
        [3.5,-938.60230,34.5414,4203.84860,-1.058,.746,70],
        [3.75,-939.37,35.04,4204.5,-.949,.812,69]])
    curve=CubicSpline(key[:,0],key[:,1:],bc_type='natural')
    return aerial('central',2,158.28,*[(u,*curve(u*3.75)) for u in np.linspace(0,1,90)])


def scenes():
    drive = tunnel()
    drive.duration = CUTS['tunnel']/RATE
    drive.look = [(0,-.045,.017,59),(.69,-.027,-.02,66),(drive.duration,.046,-.034,61)]
    return [
        aerial('crossing',4,2,
               (0,546,2.1,3250,-2.16,.121,39),
               (.4,551,6.83,3275,-2.144,.168,41),
               (1,552,22,3318,-2.118,.182,44)),
        aerial('rails',1,462.61,
               (0,-14602.2,24.5,-14259.7,-1.365,-.049,46),
               (1,-14598.2,25.3,-14256.45,-1.534,-.094,54)),
        Scene('aboard',33/RATE,'--station MOK --line TWL --platform 2 --ride 13 --yaw .26',
              [(0,0,-.074,49),(33/RATE,-.343,.062,57)],[(0,33/RATE,.68,0,'')]),
        aerial('rainbow',1,28.14,
               (0,*deck(2.42,1.131,-5.69),.438,-.059,55),
               (.23,*deck(1.7,1.02,-3.28),.776,.001,54),
               (.68,*deck(-.93,1.47,5.2),.961,.129,48),
               (1,*deck(-1.6,1.9,8.24),.984,.177,46)),
        cafe('paddock',[(0,10.5,1.026,3.24,10.81,.49,1.45,42),
                       (34/RATE,12.41,1.24,3.58,12.97,.65,1.49,47)]),
        drive,
        aerial('taxi',0,66.98,
               (0,549.77,3.93,-104,3.001,-.034,46),
               (.43,549.72,4.47,-107,2.978,.021,49),
               (1,549.25,4.89,-110,2.933,.151,57)),
        aerial('square',2,2,
               (0,1871.88733,9.94,4435.65053,-2.83442,.156595,55),
               (.49,1869.51023,11.94,4437.73604,-2.7742,.11592,51),
               (1,1863.30058,12.94,4443.60463,-2.67476,.098361,44)),
        market(True),market(False),junction(),
        aerial('harbour',2,24,
               (0,-221,43,3674,-2.182,.215,64),
               (.48,-88,44,3583,-2.256,.203,58),
               (1,10,39,3493,-2.305,.198,55)),
    ]


def reframe(original):
    shot=copy.deepcopy(original)
    def frame(key):
        *pose,fov=key
        field=2*math.degrees(math.atan(math.tan(math.radians(fov/2))*FEED_LENS[shot.name]))
        if shot.name=='crossing':
            pose[-1]+=.06
            pose[-2]-=.038*max(0.,1-pose[0]/1.5)
        return (*pose,field)
    if shot.path:
        shot.path=[frame(k) for k in shot.path]
    else:
        shot.look=[frame(k) for k in shot.look]
    return shot


def proof_feed(s,binary):
    folder=WORK/'feed-proof'
    folder.mkdir(exist_ok=True,parents=True)
    file=folder/(s.name+'.txt')
    file.write_text(s.inputs())
    step=math.ceil((s.count-1)/4)
    cmd=[binary,'--size','448','560','--film-fps',str(RATE),'--film-stride',str(step),
         '--film',file,os.devnull,'--quality','3','--mute','--no-hud',*s.options()]
    print('Proof',s.name,flush=True)
    with (folder/(s.name+'.log')).open('wb') as log:
        with subprocess.Popen(cmd,cwd=ROOT,stdout=subprocess.PIPE,stderr=log) as run:
            subprocess.run(['ffmpeg','-nostdin','-v','error','-y','-threads','2','-f','rawvideo',
                            '-pix_fmt','rgba','-video_size','448x560','-i','pipe:0','-filter_threads','1',
                            '-vf','vflip,scale=256:320,tile=5x1','-frames:v','1','-q:v','2',
                            str(folder/(s.name+'.jpg'))],stdin=run.stdout,stderr=log,check=True)
            if run.wait():
                raise RuntimeError(f'Feed proof failed for {s.name}')


def record(scene, binary, redo, feed=False):
    size=FEED_SIZE if feed else SIZE
    folder=WORK/('feed' if feed else 'takes')
    folder.mkdir(parents=True, exist_ok=True)
    name = scene.name
    assert scene.count == CUTS[name]
    base = folder/name
    track, log, rgba, z, pcm = (base.with_suffix('.'+ext) for ext in
                              ('txt','log','rgba','depth','f32'))
    args = scene.options()
    if '--shutter' not in args:
        args += ['--shutter', '145' if name in ('rails','paddock','taxi') else '115']
    if '--shutter' in args and name == 'harbour':
        args[args.index('--shutter')+1] = '136'
    cmd = [binary, '--size', *map(str,size), '--film-fps', str(RATE),
           '--no-hud','--quality','3','--scale','1','--seed','852',
           '--film',track,pcm,'--film-trace',*args]
    controls = scene.inputs()
    signature = '# '+' '.join(str(x) for x in cmd[1:])+'\n'+controls
    area = size[0]*size[1]
    def ready():
        return all(f.exists() and f.stat().st_size == scene.count*stride
                   for f,stride in ((rgba,area*4),(z,(area+1)*4),(pcm,48000//RATE*8)))
    if not redo and ready() and track.is_file() and track.read_text()==signature:
        return
    print('Capturing',name,scene.count,flush=True)
    start = time.monotonic()
    track.write_text(signature)
    with rgba.open('wb') as pixels, log.open('wb') as diagnostics:
        subprocess.run(cmd,cwd=ROOT,check=True,stdout=pixels,stderr=diagnostics,
                       env={**os.environ,'HARBOUR_FILM_DEPTH':str(z)})
    if not ready():
        raise RuntimeError(f'{name} has incomplete passes. Check {log} and rebuild the native game.')
    print('Ready',name,round(time.monotonic()-start,1),'s',flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary',type=Path,default=ROOT/'build/harbour')
    parser.add_argument('--redo',action='store_true')
    parser.add_argument('--feed',action='store_true')
    parser.add_argument('--proof',action='store_true')
    parser.add_argument('shots',nargs='*')
    args=parser.parse_args()
    binary=args.binary.resolve()
    seq=scenes()
    assert {s.name:s.count for s in seq}==CUTS
    if set(args.shots)-set(CUTS):
        parser.error('Choose from '+', '.join(CUTS))
    for s in seq:
        if args.shots and s.name not in args.shots:
            continue
        if args.feed:
            s=reframe(s)
        if args.proof and args.feed:
            proof_feed(s,binary)
        elif args.proof:
            make(s,SimpleNamespace(proof=True,output=WORK,binary=binary,
                                   samples=5,preview_quality=3,redo=True))
        else:
            record(s,binary,args.redo,args.feed)


if __name__ == '__main__':
    main()
