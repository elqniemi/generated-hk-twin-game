"""Film a five-minute, 24 fps gameplay edit with Harbour's native renderer.
Use --proof to make a low-cost storyboard from the same input tracks.
"""
from pathlib import Path
import argparse
import concurrent.futures
import math
import os
import shlex
import subprocess as sp
import sys
import tempfile
from dataclasses import dataclass

import numpy as np
from scipy.interpolate import PchipInterpolator
from film import encoder

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'raw'/'showcase'
RATE=24

@dataclass
class Scene:
    name:str
    duration:float
    args:str
    look:tuple=()
    movement:tuple=()
    events:tuple=()
    path:tuple=()
    hud:bool=False
    quality:int=2
    driving:str=''


    @property
    def count(self):
        return round(self.duration*RATE)

    def inputs(self):
        """Pan and tilt are relative to the game's starting pose. A drone
        flight has absolute positions and angles. Only drone flights supply
        absolute positions, all foot and railway movement runs through play.
        """
        def sample(keys):
            a=np.asarray(keys,dtype=float)
            if len(a)==1:return np.repeat(a[:,1:],self.count,axis=0)
            return PchipInterpolator(a[:,0],a[:,1:])(np.linspace(0,self.duration,self.count))
        t=np.arange(self.count)/RATE
        controls=np.zeros((self.count,3))
        keys=['']*self.count
        for start,end,forward,strafe,buttons in self.movement:
            mask=(start<=t)&(t<end)
            controls[mask,0]=forward
            controls[mask,1]=strafe
            for i in np.flatnonzero(mask):keys[i]+=buttons
        for time,button in self.events:
            keys[round(time*RATE)]+=button
        if self.driving:
            # One key state per 100 ms. Resample on the 120 Hz physics
            # clock, preserving every steering and throttle transition.
            pulses=''.join(v*12 for v in self.driving)
            stride=120//RATE
            assert len(pulses)>=(self.count-1)*stride
            for i in range(1,self.count):
                keys[i]=(keys[i] or '-')+'/'+pulses[(i-1)*stride:i*stride]
        extra=None
        if self.path:
            position=sample(self.path)
            extra=position[:,:3]
            angles=position[:,3:]
            angles[:,:2]-=angles[:1,:2].copy()
        else:
            angles=sample(self.look or [(0,0,0,0)])
        turn=np.diff(angles[:,:2],axis=0,prepend=np.zeros((1,2)))
        assert np.isfinite(angles).all() and (abs(turn[1:])<.45).all(),self.name
        lines=[]
        for i,k in enumerate(keys):
            text=' '.join(f'{v:.9f}' for v in [*controls[i],*turn[i]])
            text+=' '+(k or '-')+f' {angles[i,2]:.5f}'
            if extra is not None:text+=' '+' '.join(f'{v:.7f}' for v in extra[i])
            lines.append(text)
        return '\n'.join(lines)+'\n'

    def options(self):
        args=shlex.split(self.args)
        # Camera exposure follows the edit. The cabin, character hand-offs
        # and tape footage keep the game's standard shutter.
        angles={'skyline':128,'harbour':109,'coda':95,'lugard':112,'homes':122,
                'run':121,'nightfall':119,'kerb':103,'retail':100,'courtyard':109,
                'entrance':97,'sham':92,'trail':95,'threshold':90,
                'machine':92,'detail':88,'coffee':87,'lounge':86,'speaker':91,
                'drive':105,'bonham':89,'tunnel':108}
        if self.name in angles:args+=['--shutter',str(angles[self.name])]
        if self.path:
            args+=['--at',*map(str,self.path[0][1:6]),'--drone']
        return args

def flight(name,weather,points,flags=''):
    return Scene(name,points[-1][0],f'--weather {weather} '+flags,path=points)

def edit():
    # The cuts sit on a 120 bpm score. Keep the unbroken boarding and ride,
    # and linger longer on the neighbourhoods between the short transitions.
    return [
        flight('overture',1,[(0,753,14,2848,-2.681,.089,49),(5,597,21,2917,-2.763,.077,51),
                            (10,418,45,3030,-2.744,.069,54)]),
        Scene('kerb',2,'--place mong-kok --time 66.98 --weather 0',[(0,0,-.184,46),(2,-.074,.039,53)],
              [(0,2,1,0,'')]),
        Scene('flash',2,'--weather 1 --time 462.76831 --at -14600.89941 26.70232 -14258.28027 -1.37796 -.08966 --drone',
              [(0,0,0,48),(2,-.24,-.023,47)]),
        cafe('nose',[(0,10.48,.67,3.54,10.68,.37,1.51,42),
                     (2,11.77,1.173,3.82,12.54,.59,1.49,51)]),
        flight('harbour',4,[(0,-26,20,3602,-2.253,.121,52),(4,-88,28,3655,-2.276,.065,53),
                           (8,-167,38,3717,-2.14,-.014,54)]),
        Scene('run',14,'--ground 544.83 -104 2.98 .089 --time 68.38 --weather 0',[(0,.009,.047,63),(2.2,-.03,-.04,65),
              (6,-.012,-.15,66),(8.5,.04,-.107,67),(11,.031,.057,66),(14,.869,.058,57)],
              [(0,2.4,1,0,''),(2.4,4.6,1,0,'S'),(4.6,6.3,1,0,'Q'),(6.3,7.12,1,0,'SC'),
               (7.12,9.25,1,0,'S'),(9.25,12.35,.86,0,'')],[(3.19,'J'),(8.14,'J')],hud=True),
        Scene('retail',6,'--ground 542 -146 2.45 .147 --weather 1 --time 36',
              [(0,-.03,.22,57),(2.7,-.43,-.11,53),(6,-.89,-.128,48)],[(0,6,.22,.52,'')],quality=3),
        flight('courtyard',4,[(0,515,65,11,-1.68,-.5,53),(1.6,516,60,8,-1.6,-.259,53),
                             (6,522,50,-1,-1.459,.137,58)]),
        Scene('archive',8,'--ground 553.4 -94.83 -.176 .163 --weather 0 --camcorder --time 68.38',
              [(0,0,0,44),(3,.11,-.133,54),(6,-.69,-.118,49),(8,-.973,-.103,51)],[(0,4,.65,-.04,'')]),
        Scene('sham',3,'--ground -215 -1407 1.74 .29 --weather 1',
              [(0,-.33,.092,52),(2,.011,-.203,50),(3,.363,-.26,57)],[(0,3,0,.49,'')],quality=3),
        Scene('bonham',3,'--station SYP --exit C --weather 1',
              [(0,0,.135,66),(1,0,-.153,67),(2.3,.005,-.322,66),(3,.22,-.28,62)],
              [(0,3,.755,0,'')],quality=3),
        Scene('entrance',9,'--station MOK --exit A2 --guide --weather 1',
              [(0,0,.05,66),(1.32,0,-.19,64),(3.1,0,-.52,65),(4.5,0,-.17,66),(7,0,-.09,67),(9,.33,-.104,66)],
              [(0,8.74,.74,0,'')],hud=True),
        Scene('passage',7,'--at 467.82 -4.45 -128.965 2.949 -.04 --layer MOK',
              [(0,0,0,65),(1.8,-.012,.046,64),(3,.01,.095,61),(7,.296,.02,65)],[(0,7,.862,0,'')]),
        Scene('crossing',6,'--station NAC --line TCL --platform 4 --dwell 8',
              [(0,-.5,.11,61),(2.2,-.06,.02,61),(6,1.09,-.028,60)],[(0,2,.61,0,'')]),
        Scene('network',4,'--station MOK --line TWL --platform 2 --city-map --waypoint YMT --via-mtr --dwell 6.25',
              events=[(0.,'Z'),(3.21,'A')],hud=True),
        Scene('aboard',32,'--station MOK --line TWL --platform 2 --dwell 7',
              [(0,.028,-.02,65),(2,1.055,-.03,65),(3.095,1.425,-.05,67),(4.026,1.15,-.086,66),
               (5.36,-.448,.01,64),(8.27,-.452,.046,63),(10.7,-1.23,.035,62),
               (13,-1.02,-.075,65),(15.8,-.348,.064,65),(18,.62,.03,62),
               (21.4,-.342,-.078,63),(23,-.52,.012,64),(25,-.097,.064,63),
               (27,.97,.014,63),(28.54,1.115,-.04,65),(30.04,1.318,-.011,65),(32,1.862,.012,63)],
               [(5.43,8.11,.546,0,''),(29.7,31.8,.72,0,'')],[(3.125,'E'),(12.92,'T'),(28.56,'E')],hud=True),
        flight('viaduct',1,[(0,-14604,24,-14263,-1.42,-.128,51),(5,-14600,27,-14258,-1.31,-.16,55),
                            (10,-14596,37,-14246,-1.108,-.262,55)],'--time 459.84'),
        Scene('express',6,'--station TSY --line AEL --platform 1 --ride 194 --yaw 1.54 --weather 1',
              [(0,0,-.14,51),(6,-.33,.012,65)]),
        Scene('mall',8,'--place mikiki',[(0,0,.051,64),(4,-.342,-.026,65),(8,.32,-.13,61)],
              [(0,5.6,.47,0,'')],hud=True),
        Scene('food',6,'--place dragon',[(0,0,-.03,65),(3,.349,.017,65),(6,1.09,-.05,64)],
              [(0,4,.48,0,'')]),
        Scene('offices',7,'--place office',[(0,-.06,-.08,62),(4,-.085,-.009,64),(7,-.66,-.037,65)],
              [(0,5,.36,0,'')]),
        Scene('apartments',7,'--place home --room living',[(0,-.393,.012,65),(3,.044,-.035,67),(7,.833,-.08,63)],
              [(0,3.8,.167,0,'')]),
        *gallery(),
        drive(),
        Scene('park',3,'--ground 2525 4005 -.619 -.076 --weather 1',
              [(0,.2,-.02,54),(1.55,-.085,.03,57),(3,-.37,.1,61)],[(0,3,.77,.081,'')]),
        Scene('trail',8,'--place braemar',[(0,.045,-.081,66),(1.24,.13,-.19,67),(1.93,.77,-.026,68),(2.65,.71,.084,67),
                (3.45,.052,.059,66),(6.16,.093,.132,67),(8,-.01,.128,64)],
              [(0,4,1,0,''),(4,8,1,0,'S')],[(5.25,'J')]),
        Scene('peak',6,'--place peak',[(0,-.453,.017,65),(3,0,.04,64),(6,.94,.33,59)],[(0,1.2,.23,0,'')]),
        Scene('summit',6,'--place summit --camcorder',[(0,.311,.07,54),(3,-.069,-.01,44),(6,-.508,.046,47)]),
        flight('lugard',4,[(0,-1833.3,455,4522.2,.93,-.144,55),(4,-1800,467,4480,.984,-.266,52),
                           (8,-1732,495,4396,1.065,-.313,48)]),
        # One portal on each beat. Keep the signs level and let the last
        # camera carry the turn out onto Nathan Road.
        *(Scene('gate'+code,.5,'--station '+code+' --street --weather 2',
                [(0,0,0,56),(0.5,0,.026,56)],[(0,.5,.49,0,'')]) for code in ('CEN','ADM','WAC','CAB')),
        Scene('nightfall',5,'--station TST --street --weather 2 --time 41.5',
              [(0,0,0,56),(.62,-.13,.052,57),(2.6,-1.429,.168,62),(5,-1.59,.219,65)],
              [(1.26,4.92,.563,-.08,'')]),
        flight('monsoon',3,[(0,629,12,2968,-.65,.046,52),(7,576,16,2892,-.935,.137,57)]),
        tunnel(),
        Scene('windows',2,'--station MOK --line TWL --platform 2 --ride 7 --camcorder --yaw .19',
              [(0,-.52,.092,53),(2,-1.38,-.012,55)]),
        flight('clock',4,[(0,600,9,2847,-.824,.14,47),(6,520,14,2896,-.922,.097,47)]),
        flight('homes',1,[(0,-11947,31,-17724,2.95,-.47,55),(4,-11936,16,-17668,2.963,-.23,63)]),
        Scene('signal',6,'--ground -541.97 4143.6 1.52 .097 --weather 1',
              [(0,0,0,61),(3,.33,.312,57),(6,.91,.46,53)],[(0,4,.77,0,'')],[(2,'B')]),
        Scene('gondola',4,'--wheel 186 --weather 2 --yaw 2.337 --pitch .024',
              [(0,0,.03,66),(2,.115,.043,63),(4,.388,.16,60)],events=[(0,'T')],hud=True),
        flight('skyline',2,[(0,-78,22,3786,-1.899,.086,58),(2.8,-194,56,3685,-2.158,.085,57),
                            (6,-343,133,3430,-3.419,.011,51)]),
        flight('coda',4,[(0,-347,132,3420,2.868,.011,51),(6,-114,188,3067,3.126,-.021,52),
                         (12,159,248,2834,3.392,-.075,54),(16,306,278,2752,3.492,-.116,55)]),
    ]

def cafe(name,keys):
    # Local positions are at eye level. Use the same physical stationing as
    # the room, then express the smooth camera curve in the world frame.
    u,v=math.sin(.30005),math.cos(.30005)
    points=[]
    for t,x,y,z,tx,ty,tz,fov in keys:
        dx=(tx-x)*v+(tz-z)*u
        dz=-(tx-x)*u+(tz-z)*v
        yaw=math.atan2(dx,-dz)
        if points:yaw=points[-1][4]+math.remainder(yaw-points[-1][4],2*math.pi)
        pitch=math.atan2(ty-y,math.hypot(dx,dz))
        points.append((t,1448.89+v*(x-2.95)+z*u,4.15+y-1.66,
                       4319.4502-u*(x-2.95)+v*z,yaw,pitch,fov))
    return flight(name,1,points)

def gallery():
    return [
        Scene('threshold',10,'--place macchina',[(0,0,.048,67),(2.7,.006,.003,64),
              (6.78,0,-.018,66),(8.48,1.136,-.192,63),(10,1.96,-.227,55)],
              [(0,7.23,.222,0,'')],hud=True),
        cafe('machine',[(0,15.87,1.308,3.447,12.77,.758,1.474,50),
                          (3.9,13.42,1.635,3.975,12.444,.581,1.43,53),
                          (6,10.51,1.282,4.037,12.391,.644,1.458,57)]),
        cafe('lounge',[(0,17.74,1.423,2.547,15.48,1.125,2.42,45),
                         (1.7,17.45,1.532,3.94,14.01,1.046,4.21,52),
                         (3.5,17.23,1.568,6.17,13.7,1.205,6.199,58)]),
        cafe('coffee',[(0,13.8,1.599,2.981,13.68,1.459,8.885,46),
                         (3.5,13.444,1.526,4.12,13.593,1.572,8.949,47)]),
    ]

def tunnel():
    # The northbound approach is played from a standstill. The edit picks it
    # up 4.2 seconds later and carries one unbroken take into the lit tube.
    # Rehearse again with tools/drive_takes.cpp 32 and select west-n.
    keys="8888888888888788888888888888888888785757584575848558575584585584855755848548558458"
    return Scene('tunnel',4,'--place macchina --enter --drive-route west-n --car-view 0 --weather 2 --time 2 --drive-lead '+keys[:42],
        [(0,-.086,.034,62),(1.2,-.038,-.023,65),(4,.076,.01,64)],
        quality=3,driving=keys[42:])

def drive():
    # The same recorded Wan Chai run as the driving regression. Start
    # inside Macchina, press E, switch through all three views, then follow the
    # left turn from Gloucester Road onto Stewart Road in chase view.
    keys=("888888888888888888888756585558555855558554865585555855855558555584595555"
          "855855558556575585555855855555865755585552253222285558545444777777778989"
          "895868545222252128658544447447777777789899986554855485558555955585455855"
          "685557555856585458555855549555855585555855855555855855558556755558558555"
          "585555855585567555522522225285585444474777777878899889552252215238554554"
          "754477877777878888955855558555855558555855585555855585558555252225222585"
          "5855465")
    return Scene('drive',18,'--place macchina --enter --seed 852 --time 2 --weather 1 --pin 1256 4425',
        [(0,-.154,.02,59),(1.6,-.206,-.048,63),(4.5,0,.03,65),(6,0,.03,65),
         (10,0,.03,64),(12,0,.03,64),(15.6,0,.056,66),(18,.165,.075,63)],
        events=[(0,'E'),(5.5,'C'),(10,'C'),(12,'C')],hud=True,quality=3,driving=keys)


def make(s,opts):
    mode='proof' if opts.proof else 'clips'
    root=opts.output/mode
    root.mkdir(exist_ok=True,parents=True)
    name=s.name
    dest=root/(name+('.jpg' if opts.proof else '.mp4'))
    if dest.exists() and not opts.redo:
        return
    print('Starting',name,flush=True)
    args=s.options()
    steps=root/(name+'.txt')
    steps.write_text(s.inputs())
    log=root/(name+'.log')
    with log.open('wb') as out:
        if opts.proof:
            # Traverse all simulation steps even for sparse storyboard images.
            # These proofs never enter the encoded master.
            samples=opts.samples
            step=math.ceil((s.count-1)/(samples-1))
            game=[opts.binary,'--size','640','360','--film-fps',str(RATE),'--film-stride',str(step),
                  '--film-trace','--film',steps,os.devnull,'--quality',str(opts.preview_quality),
                  '--scale','.86','--mute',*args]
            if not s.hud:game.append('--no-hud')
            ff=[encoder(),'-nostdin','-v','error','-y','-threads','2','-f','rawvideo','-pix_fmt','rgba',
                '-video_size','640x360','-i','pipe:0','-filter_threads','1','-vf',
                f'vflip,scale=384:216,tile={samples}x1','-q:v','2','-threads','1','-frames:v','1',str(dest)]
            with sp.Popen(game,stdout=sp.PIPE,stderr=out) as run:
                result=sp.run(ff,stdin=run.stdout,stderr=out)
                if run.wait() or result.returncode or not dest.exists():
                    raise RuntimeError(f'Storyboard failed for {s.name}, see {log}')
        else:
            command=[sys.executable,ROOT/'tools/film.py','--binary',opts.binary,'--size','1920','1080',
                     '--fps',str(RATE),'--trace','--intermediate','--track',steps]
            if s.hud:command+=['--hud']
            command+=[dest,'--','--quality',str(s.quality),'--scale','1',*args]
            sp.run(command,check=True,stdout=out,stderr=out)
    print('Ready',name,dest.stat().st_size,flush=True)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary',type=Path,default=ROOT/'build/harbour')
    parser.add_argument('--output',type=Path,default=OUT)
    parser.add_argument('--proof',action='store_true')
    parser.add_argument('--preview-quality',type=int,default=1)
    parser.add_argument('--samples',type=int,default=5)
    parser.add_argument('--jobs',type=int,default=2)
    parser.add_argument('--redo',action='store_true')
    parser.add_argument('--skip',default='',help='comma-separated names to omit')
    parser.add_argument('scenes',nargs='*')
    opts=parser.parse_args()
    opts.binary=opts.binary.resolve()
    os.environ.setdefault('SDL_AUDIODRIVER','dummy')
    os.environ.setdefault('LP_NUM_THREADS','5')
    scenes=edit()
    assert sum(s.count for s in scenes)==300*RATE
    names={s.name:s for s in scenes}
    assert len(names)==len(scenes)
    if opts.scenes:scenes=[names[n] for n in opts.scenes]
    scenes=[s for s in scenes if s.name not in opts.skip.split(',')]
    with concurrent.futures.ThreadPoolExecutor(opts.jobs) as pool:
        jobs=[pool.submit(make,s,opts) for s in scenes]
        for j in concurrent.futures.as_completed(jobs):
            j.result()
if __name__=='__main__':main()
