"""Develop the frame-indexed negatives of One Frame Ahead.

The real Z pass sets the thin-lens circle of confusion. The four moving
vehicle takes have an additional pass in saloon coordinates. All frames
are simulated and rendered by the native game. No interpolated pictures.
"""
import argparse
from concurrent.futures import ProcessPoolExecutor
from functools import lru_cache
import hashlib
import json
import math
import os
import shutil
import time
from pathlib import Path
import subprocess as sp
import tempfile

import cv2 as cv
import numpy as np
from scipy.interpolate import PchipInterpolator

from film import encoder
import film_stock
from film_window import Glass, ease
from one_frame import GLASS, OUT, ROOT, RATE, edit

W, H = 1280,720
HARB = {'near','ferry','aisle','portrait','window','proof','reverse','wake'}
SHOP = {'windows','register','strip','notice'}
MATCHES = {'flight','clock','ferry'}
# Focal distance in dioptres, then radius in pixels per dioptre at 720p.
# Optical focus on the raindrops is separate from the sensor's motion.
FOCUS = {
    'minibus': ([(0,2.52),(.9,2.31),(2.28,.074),(4,.063),(5,.12)],8.3),
    'windows': ([(0,.08),(1.54,.28),(2.53,.39),(3.8,.12)],14),
    'register': ([(0,2.24),(.89,2.21),(2.21,.96),(3.49,.91),(5,.86)],10.9),
    'notice': ([(0,1.52),(.4,1.56),(.8,1.67),(1.2,1.82),(1.6,2.03),
                (2.,2.26),(2.4,2.48),(2.8,2.56),(3,2.58)],13.2),
    'crossing': ([(0,.145),(1,.10),(3,.125),(5,.114)],39),
    'tail': ([(0,.94),(.77,.55),(2.32,.08),(5,.061)],20),
    'nathan': ([(0,.044),(.86,.06),(2.62,.965),(4.48,.966),(6.37,.07),(7,.025)],17.8),
    'rail': ([(0,.71),(1.21,.476),(2.5,.206)],11.4),
    'tram': ([(0,.16),(2,.036),(3.14,.051),(4.17,1.83),(5.7,.1)],8.5),
    'flight': ([(0,.201),(1,.252),(2.6,.444),(4,.334),(7,.137)],9.4),
    'island': ([(0,1.38),(1.52,.118),(3.16,.11),(5.44,.119),(7,.047)],12.6),
    'clock': ([(0,.029),(4,.034),(6,.023)],32.1),
    'hands': ([(0,.102),(.93,.145),(3,.173)],42),
    'gate': ([(0,.24),(1.2,.525),(2.2,.68),(3.25,.126),(4,.085)],7.3),
    'near': ([(0,.109),(.86,.016),(1.88,.0)],24),
    'ferry': ([(0,.036),(3,.037),(6,.045)],55),
    'aisle': ([(0,.144),(1,.071),(3,.31),(5,.106)],13.8),
    'portrait': ([(0,.005),(1.3,.049),(3.42,.482),(6,.492)],20.6),
    'window': ([(0,1.14),(.8,1.11),(2.5,.034),(4,.012)],11),
    'reverse': ([(0,.039),(1.1,.092),(2,.371),(3.8,.665),(7,.684)],12),
    'wake': ([(0,.05),(3.35,.04),(5,.233)],52),
}


def aperture(name, t, z):
    if name in ('proof','strip'):
        # The physical 14.3 cm photograph and 22.8 cm print need the
        # exact focus of the changing macro distance. Follow the emulsion.
        h,w=z.shape
        centre=float(np.median(z[int(.475*h):int(.524*h),int(.485*w):int(.515*w)]))
        if name=='proof':
            return centre*(.67+.33*ease((t-.85)/1.21)), 7./max(1.,centre*.87)
        return centre, 5.2/max(1.,centre*.63)
    points,strength=FOCUS[name]
    if t<points[0][0]:return points[0][1],strength
    for (a,start),(b,end) in zip(points,points[1:]):
        if t<=b:return start+(end-start)*ease((t-a)/(b-a)),strength
    return points[-1][1],strength


@lru_cache(maxsize=24)
def iris(r):
    # Slightly rounded seven-blade aperture with greater edge irradiance.
    dim=2*int(math.ceil(r))+1
    y,x=np.ogrid[-dim//2+1:dim//2+1,-dim//2+1:dim//2+1]
    theta=np.arctan2(y,x)+.24
    q=np.hypot(y,x)/r
    extent=.983+.022*np.cos(7*theta)
    shape=np.clip((extent-q)*r+0.5,0.,1.)*(.92+.19*q*q)
    return (shape/shape.sum()).astype('f')


def blur(negative, inverse, focus, strength, width):
    # Each radius convolves scene-linear light. Weight the near-field
    # coverage separately to soften the edge of a defocused foreground
    # pole instead of allowing distant bright signs to erase its outline.
    signed=(inverse-focus)*strength*(width/W)
    circle=np.minimum(np.abs(signed),23*width/W)
    amount=float(np.max(circle))
    if amount<.53:return negative
    h,w=circle.shape
    light=negative*negative
    hot=np.maximum(0.,light-.44)
    linear=light+hot*hot*7.65
    result=linear.copy()
    # Full resolution for the in-focus image. Larger circles are smooth
    # enough to integrate on a half- or quarter-resolution aperture grid.
    last=.32
    for step in (1.55,3.8,7.8,14.4,23.):
        if amount<=last:break
        r=step*width/W
        if r<=last:continue
        factor=1 if r<2.1 else 2 if r<7.9 else 3
        ires=(w//factor,h//factor)
        src=linear if factor==1 else cv.resize(linear,ires,interpolation=cv.INTER_AREA)
        kernel=iris(round(r/factor,2))
        blurred=cv.filter2D(src,-1,kernel)
        if factor>1:blurred=cv.resize(blurred,(w,h))
        # Near silhouettes bloom outwards. Far layers never expand
        # in front of an in-focus face or the lettering on a print.
        alpha=np.clip((circle-last)/(r-last),0,1)
        if step>=3.8:
            fg=np.clip((signed-last)/(r-last),0,1)
            if np.max(fg)>.015:
                coverage=cv.resize(fg,ires,interpolation=cv.INTER_AREA)
                coverage=cv.resize(cv.filter2D(coverage,-1,kernel),(w,h))
                alpha=np.maximum(alpha,coverage*.91)
        result+=alpha[...,None]*(blurred-result)
        last=r
    # Invert the emulsion expansion only after integrating the aperture.
    excess=np.maximum(0.,result-.44)
    result-=excess-(np.sqrt(1.+30.6*excess)-1.)/15.3
    return cv.sqrt(np.maximum(0.,result))


@lru_cache(maxsize=12)
def grade(style):
    # Sensitometric density curves in scanner RGB. Cool greens linger in
    # the toe. Reds and yellows roll off more slowly in the shoulder.
    knots=[0,24,46,74,103,143,182,214,238,255]
    if style=='store':
        rgb=[[2,6,9],[6,14,17],[16,34,37],[40,68,67],[74,107,96],
             [125,151,131],[185,196,169],[225,227,207],[246,247,233],[253,254,244]]
    elif style=='sea':
        rgb=[[2,5,8],[4,13,16],[14,34,35],[43,73,78],[89,113,114],
             [148,154,141],[205,197,173],[240,225,199],[255,244,222],[255,252,239]]
    elif style=='train':
        rgb=[[1,4,8],[6,16,24],[24,38,53],[51,77,82],[78,112,109],
             [131,165,148],[185,212,182],[221,234,203],[242,249,224],[255,254,246]]
    else:
        rgb=[[3,6,8],[4,13,16],[16,38,40],[50,76,71],[101,113,89],
             [169,157,120],[226,196,149],[249,224,184],[255,244,215],[255,252,239]]
    y=PchipInterpolator(knots,np.array(rgb))(np.arange(256))
    return np.clip(y/255.,0,1).astype('f').reshape(256,1,3)


@lru_cache(maxsize=6)
def falloff(w,h):
    y,x=np.ogrid[-1:1:complex(h),-1:1:complex(w)]
    r=(x*x+.814*y*y)
    return (1.042-.126*r-.058*r*r).astype('f')[...,None]


def diffusion(linear):
    # Anti-halation backing and a weak internal reflection of bright
    # apertures. Work with a soft knee to keep small signs legible.
    h,w=linear.shape[:2]
    half=cv.resize(linear,(w//2,h//2),interpolation=cv.INTER_AREA)
    pin=np.clip(half-.449,0.,1.)
    strongest=cv.transform(pin,np.array([[.37,.51,.12]],'f'))
    quarter=cv.resize(pin,(w//4,h//4),interpolation=cv.INTER_AREA)
    r=max(.8,w/W)
    aura=cv.GaussianBlur(quarter,(0,0),6.2*r)
    short=cv.GaussianBlur(pin,(0,0),2.06*r)
    border=cv.GaussianBlur(strongest,(0,0),1.01*r)
    red=np.maximum(0.,cv.GaussianBlur(strongest,(0,0),5.5*r)-border*.37)
    flare=cv.GaussianBlur(aura,(0,0),17.1*r,sigmaY=1.45*r)
    scatter=short*.17+red[...,None]*np.array([.518,.088,.034],'f')
    scatter+=cv.resize(aura*.47+flare*.12,(w//2,h//2))
    return cv.sqrt(np.maximum(0.,linear*linear+cv.resize(scatter,(w,h))*(1.09-.76*linear)))


def scan(raw,name,index,t,start):
    h,w=raw.shape[:2]
    style='store' if name in SHOP else 'sea' if name in HARB else 'train' if name=='rail' else 'street'
    sat=.978 if style=='sea' else 1.125 if style=='street' else 1.065
    if name in ('clock','hands'):sat=.964
    # Light seals catch a single pulse as a prediction becomes the real
    # street. Cut back to the wider field on the final mechanical snap.
    pulse=0.
    if name in MATCHES:pulse=.59*math.exp(-t*15.)
    if name=='proof':pulse=.442*math.exp(-abs(t-5.0)*16)
    bias={'notice':-.032,'register':-.023,'hands':-.127,'clock':-.051,'crossing':-.02,
          'window':-.046,'ferry':-.056,'aisle':-.058,'near':.011,'portrait':-.072}.get(name,0.)
    exposure=1.+bias+.0043*math.sin(4.327*t+start)+.0023*math.sin(8.33*t)
    raw=raw*exposure
    if pulse>.001:raw+=pulse*np.array([1.,.876,.63],'f')
    image=cv.LUT(np.clip(raw*255.+.5,0,255).astype('uint8'),grade(style))
    mat=(sat*np.eye(3)+(1.-sat)*np.array([.258,.624,.118])).astype('f')
    image=cv.transform(image,mat)
    image=diffusion(image) if style=='street' else image*.34+diffusion(image)*.66
    # Aberration and scatter are mild enough to keep the fine textures
    # of the paper and the clerk's eyes. No fixed video scan lines.
    image*=falloff(w,h)
    rng=np.random.default_rng(4334+index+int(start*RATE))
    noise=rng.standard_normal((h,w),dtype='f')
    dye=rng.standard_normal((h//2,w//2,3),dtype='f')
    grain=cv.GaussianBlur(noise,(3,3),.473)
    mid=np.minimum(1.,image[:,:,1]*2.)
    energy=.0108+.0119*mid-.009*np.maximum(0.,image[:,:,1]-.52)
    image+=(grain*energy)[...,None]+cv.resize(dye,(w,h))*.0078
    whole=t+start
    image*=ease(whole/.74)*ease((120.-whole)/1.89)
    return np.clip(image*255.+.5,0.,255.).astype('uint8')


class Take:
    def __init__(self, base, shot):
        root=base/shot.name
        meta=json.loads((root/'take.json').read_text())
        self.w,self.h=w,h=meta['width'],meta['height']
        self.frames=meta['indices']
        self.exposures=film_stock.Frames(root,meta)
        self.name=shot.name
        self.window=Glass(shot.name,(w,h),root/'take.rays') if shot.name in GLASS else None

    def read(self,i):
        rgb=cv.cvtColor(self.exposures.read(i,0),cv.COLOR_RGBA2RGB)
        return cv.flip(rgb,0).astype('f')*(1/255.)

    def print_frame(self,i,start):
        idx=self.frames[i]
        t=idx/RATE
        image=self.read(i)
        depth=self.exposures.read(i,1)
        z=depth[1:].reshape(self.h,self.w)[::-1]
        inv=(1.-z)/float(depth[0])+z/18000.
        f,strength=aperture(self.name,t,inv)
        if self.name in ('crossing','tail','gate','tram','rail','reverse') and i and self.frames[i-1]==idx-1:
            # Drag a few actual exposures through the gate on sudden moves.
            speed=1. if self.name!='reverse' else ease((t-.57)/.5)*ease((3.-t)/.54)
            amount=(.253 if self.name in ('crossing','rail','reverse') else .19)*speed
            # For three short bursts mimic a double print. Anchor each
            # exposure pair to its first negative, retaining some of the
            # second exposure and an independent grain pass on each frame.
            span={'rail':(1.59,2.9),'crossing':(1.21,3.54),'reverse':(.93,2.01)}.get(self.name)
            if span and i%2:
                hold=ease((t-span[0])/.22)*ease((span[1]-t)/.23)
                amount+=(.78-amount)*hold
            image=image*(1.-amount)+amount*(self.read(i-1)*.7+self.read(max(0,i-2))*.3)
        scene=blur(image,inv,f,strength,self.w)
        if self.window:
            scene=self.window.composite(i,t,inv,image,scene,f,strength*self.w/W)
        return scan(scene,self.name,idx,t,start)


def proof(folder, selected):
    cv.setNumThreads(1)
    elapsed=0
    for shot in edit():
        if (not selected or shot.name in selected) and (folder/shot.name/'take.json').is_file():
            negative=Take(folder,shot)
            for i,frame in enumerate(negative.frames):
                rgb=negative.print_frame(i,elapsed)
                cv.imwrite(str(folder/shot.name/f'scan-{frame:03d}.jpg'),cv.cvtColor(rgb,cv.COLOR_RGB2BGR),
                           [cv.IMWRITE_JPEG_QUALITY,96])
            print(shot.name,flush=True)
        elapsed+=shot.duration


def process(shot, elapsed, folder, out, force):
    """Schedule across takes so every worker reuses its pane and iris caches."""
    cv.setNumThreads(1)
    target=out/(shot.name+'.rgb')
    stamp=target.with_suffix('.sha256')
    source=folder/shot.name
    key=hashlib.sha256(str((shot.count, elapsed, RATE)).encode())
    for module in (Path(__file__),Path(__file__).with_name('film_window.py'),
                   Path(film_stock.__file__),source/'take.json'):
        key.update(module.read_bytes())
    # Invalidate a developed take after any pick-up, including a change
    # to the shaders, meshes or printed photos with an identical track.
    paths=film_stock.inputs(source)
    if shot.name in GLASS:
        paths+=('take.rays',)
    for name in paths:
        info=(source/name).stat()
        key.update(str((name,info.st_size,info.st_mtime_ns)).encode())
    size=shot.count*W*H*3
    if not force and stamp.is_file() and target.is_file() and stamp.read_text()==key.hexdigest():
        if target.stat().st_size==size:
            print('Kept',shot.name,flush=True)
            return
    take=Take(folder,shot)
    if take.frames!=list(range(shot.count)) or (take.w,take.h)!=(W,H):
        raise ValueError(f'{shot.name} requires every full-resolution exposure')
    start=time.monotonic()
    stamp.unlink(missing_ok=True)
    with tempfile.TemporaryDirectory(dir=out) as temp:
        path=Path(temp)/target.name
        with path.open('wb') as fp:
            for i in take.frames:
                fp.write(memoryview(take.print_frame(i,elapsed)))
        if path.stat().st_size!=size:
            raise OSError('Incomplete RGB master for '+shot.name)
        path.replace(target)
        stamp.write_text(key.hexdigest())
    print(f'{shot.name} {shot.count} prints in {time.monotonic()-start:.1f} s',flush=True)


def grade_takes(timeline, folder, selected=(), force=False, workers=4):
    out=folder.parent/'graded'
    out.mkdir(exist_ok=True,parents=True)
    elapsed=0
    tasks=[]
    if set(selected)-{s.name for s in timeline}:
        raise ValueError('Unknown shot in selection')
    for shot in timeline:
        if not selected or shot.name in selected:
            tasks.append((shot,elapsed,folder,out,force))
        elapsed+=shot.duration
    # Start the expensive refraction takes first so the last worker can
    # finish while other workers develop two or three of the shorter ones.
    tasks.sort(key=lambda t:(t[0].name in GLASS,t[0].count),reverse=True)
    with ProcessPoolExecutor(max_workers=max(1,min(len(tasks),workers))) as pool:
        for job in [pool.submit(process,*task) for task in tasks]:
            job.result()
    return out


def develop(timeline, folder, movie, workers=4, force=False):
    from night_score import mix
    movie.parent.mkdir(parents=True,exist_ok=True)
    out=grade_takes(timeline,folder,workers=workers,force=force)
    audio=mix(timeline,folder,movie.with_name(movie.stem+'-Score.flac'))
    print_movie(timeline,out,audio,movie)


def print_movie(timeline, out, audio, movie, compact=False):
    """Make either release from the same uncompressed prints and stereo mix."""
    assert sum(shot.count for shot in timeline)==120*RATE
    for shot in timeline:
        image=out/(shot.name+'.rgb')
        if not image.is_file() or image.stat().st_size != shot.count*W*H*3:
            raise RuntimeError(f'Run finish first. Incomplete RGB master for {shot.name}')
    movie.parent.mkdir(parents=True,exist_ok=True)
    compression=['-crf','21','-maxrate','10M','-bufsize','20M'] if compact else ['-crf','15','-tune','film']
    with tempfile.TemporaryDirectory(dir=movie.parent) as temp:
        target=Path(temp)/movie.name
        cmd=[encoder(),'-hide_banner','-loglevel','warning','-stats','-f','rawvideo',
             '-pix_fmt','rgb24','-s',f'{W}x{H}','-framerate',str(RATE),'-i','pipe:0','-i',str(audio),
             '-vf','scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p',
             '-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-color_range','tv',
             '-c:v','libx264','-preset','slow',*compression,'-threads','6',
             '-c:a','aac','-b:a','192k' if compact else '256k','-movflags','+faststart',
             '-metadata','title=One Frame Ahead',target]
        with sp.Popen(cmd,stdin=sp.PIPE) as proc:
            for shot in timeline:
                with (out/(shot.name+'.rgb')).open('rb') as fp:
                    shutil.copyfileobj(fp,proc.stdin,1024*1024)
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError('Film encode failed')
        target.replace(movie)
    print(movie,flush=True)


if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('scenes',nargs='*')
    args.add_argument('--proof',type=Path,default=OUT/'proof')
    args.add_argument('--develop',action='store_true',help='develop full-resolution takes into the cache')
    args.add_argument('--shoot',type=Path,default=OUT/'shoot')
    args.add_argument('--workers',type=int,default=4)
    args.add_argument('--force',action='store_true')
    flags=args.parse_args()
    if flags.develop:
        grade_takes(edit(),flags.shoot,flags.scenes,flags.force,flags.workers)
    else:
        proof(flags.proof,flags.scenes)
