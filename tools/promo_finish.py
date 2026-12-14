"""Grade and finish the 30-second gameplay spot from native picture/Z passes."""
import argparse
from functools import lru_cache
import subprocess as sp
import time

import cv2 as cv
import numpy as np
from scipy.interpolate import PchipInterpolator

from promo import CUTS, FEED_SIZE, RATE, ROOT, SIZE, WORK
from promo_titles import PLACES, closing, ease, location, opener

DEST = ROOT / 'captures'
NIGHT = {'harbour','gate','bazaar','central','square','taxi','tunnel'}
# Strength of the moving horizontal reflections, diffuse halation, roll-off
# and colour intensity vary by location. Components are in display RGB.
LENSES = {
    'crossing':(.07,.12,1.26),
    'rails':(.04,.09,1.18),
    'aboard':(.10,.09,1.13),
    'rainbow':(.06,.08,1.2),
    'paddock':(.11,.12,1.17),
    'tunnel':(.32,.23,1.15),
    'taxi':(.35,.25,1.26),
    'square':(.21,.21,1.17),
    'gate':(.16,.18,1.18),
    'bazaar':(.12,.16,1.15),
    'central':(.36,.26,1.19),
    'harbour':(.24,.23,1.16)
}


class Passes:
    def __init__(self,name,feed=False):
        root=WORK/('feed' if feed else 'takes')/name
        self.size=FEED_SIZE if feed else SIZE
        w,h=self.size
        n=CUTS[name]
        self.pixels=np.memmap(root.with_suffix('.rgba'),'u1','r',shape=(n,h,w,4))
        self.z=np.memmap(root.with_suffix('.depth'),'<f4','r',shape=(n,w*h+1))

    def read(self,index,size):
        # Both GL passes are bottom-up. Depth must not be averaged across
        # silhouettes when rendering a smaller proof.
        image=cv.cvtColor(self.pixels[index],cv.COLOR_RGBA2RGB)
        z=self.z[index,1:].reshape(self.size[1],self.size[0])
        if size!=self.size:
            image=cv.resize(image,size,interpolation=cv.INTER_AREA)
            z=cv.resize(z,size,interpolation=cv.INTER_NEAREST)
        return cv.flip(image,0),cv.flip(z,0),float(self.z[index,0])


@lru_cache(None)
def grade(name):
    x=[0,12,30,55,94,134,176,220,255]
    if name=='crossing':
        y=[3,7,13,27,64,126,185,231,255]
        cool=(0,8,15)
        warm=(5,-2,-9)
    elif name in NIGHT:
        y=[3,9,30,66,119,164,203,237,254]
        cool=(-1,3,7)
        warm=(6,0,-5)
    else:
        y=[4,8,23,49,96,152,199,236,254]
        cool=(-2,4,8)
        warm=(4,0,-6)
    if name=='rainbow':
        y=[4,9,26,56,107,159,205,238,254]
    if name=='aboard':
        y=[3,9,24,51,95,139,184,226,250]
    if name=='tunnel':
        y=[3,9,29,60,106,150,194,228,252]
    v=PchipInterpolator(x,y)(np.arange(256))
    t=(v/255.)[:,None]
    tint=(1-t)**2*cool+4*t*(1-t)*warm
    lut=np.clip(v[:,None]+tint,0,255).astype('f').reshape(256,1,3)
    sat=LENSES[name][2]
    matrix=sat*np.eye(3)+(1-sat)*np.array([.213,.715,.072])
    return lut,matrix.astype('f')


@lru_cache(4)
def glass(w,h):
    y,x=np.ogrid[-1:1:complex(h),-1:1:complex(w)]
    return (1-.056*(x*x+y*y)-.046*(x*x+y*y)**2).astype('f')


def focus(img,z,near,name,t):
    # Approximate the circle of confusion in dioptres. Macro footage pulls
    # focus from the tyre to the cockpit. Most distant shots stay deep.
    if name=='crossing':
        m=1-ease((t-.05)/.36)
        if not m:
            return img
        target=1./28
        strength=23*m
    elif name=='paddock':
        target=.60-.17*ease(t)
        strength=2.28
    elif name=='aboard':
        target=.26
        strength=1.15
    elif name=='rainbow':
        target=1./np.interp(t,[0,.23,.68,1],[2.,3.94,12.45,15.52])
        strength=1.92
    elif name=='taxi':
        target=.108
        strength=3.65
    elif name in ('central','bazaar'):
        target=.125
        strength=1.83
    else:
        return img
    h,w=z.shape
    d=cv.resize(z,(w//2,h//2),interpolation=cv.INTER_NEAREST)
    inverse=(1-d)/near+d/12800
    mask=np.minimum(1,np.maximum(0,(np.abs(inverse-target)-.013)*strength))
    mask=cv.GaussianBlur(mask.astype("f"),(0,0),max(.55,h/1450))
    small=cv.resize(img,(w//2,h//2),interpolation=cv.INTER_AREA)
    radius=(.004 if name=='paddock' else .0026)*h
    disk=cv.getStructuringElement(cv.MORPH_ELLIPSE,(2*round(radius)+1,)*2).astype('f')
    soft=cv.filter2D(small,-1,disk/disk.sum())
    # Let bright points expand into the defocused highlights.
    soft=cv.addWeighted(soft,.83,cv.dilate(small,disk.astype("uint8")),.17,0.)
    return cv.blendLinear(img,cv.resize(soft,(w,h)),
                          cv.resize(1-mask,(w,h)),cv.resize(mask,(w,h)))


def optics(img,name,t):
    h,w=img.shape[:2]
    streak,glow,_=LENSES[name]
    lut,matrix=grade(name)
    fine=cv.transform(cv.LUT(img,lut),matrix)
    small=cv.resize(fine,(w//4,h//4),interpolation=cv.INTER_AREA)
    # Highlight extraction in a soft knee, coloured by the emitter. Use a
    # narrow streak and a broad glow at two different physical scales.
    key=np.maximum(0,(small.max(axis=2)-151)/105)
    lamps=small*(key*key)[...,None]
    narrow=cv.GaussianBlur(lamps,(0,0),max(.6,h/540))
    wide=cv.GaussianBlur(cv.resize(lamps,(w//12,h//12)),(0,0),max(.9,h/260))
    halo=narrow*.74+cv.resize(wide,(w//4,h//4))*.56
    source=cv.resize(lamps,(w//16,h//4),interpolation=cv.INTER_AREA)
    lines=cv.GaussianBlur(source,(0,0),w/133,sigmaY=max(.5,h/2250))
    flare=cv.resize(lines,(w//4,h//4))*np.array([.68,.87,1.23],'f')
    scatter=halo*glow+flare*streak
    if name=='crossing':
        # The sunset is visible camera-right. Use its projected position to
        # place a soft amber veil and two faint ghosts on the optical axis.
        y,x=np.mgrid[0:1:complex(h//4),0:1:complex(w//4)].astype('f')
        sx,sy=(.972-.142*t,.554+.027*ease(t*2)) if w<h else (.882-.091*t,.504+.063*ease(t*2))
        falloff=((x-sx)*(w/h))**2+(y-sy)**2
        scatter+=np.exp(-falloff[...,None]*8)*np.array([24,10,1],'f')
        for k,r,power in [(1.31,.04,5),(1.58,.075,4)]:
            radius=np.hypot((x-sx+k*(sx-.5))*(w/h),y-sy+k*(sy-.5))
            scatter+=np.exp(-((radius-r)*48)**2)[...,None]*np.array([.24,.7,1],'f')*power
    # Left-to-right light passing over the lens as the cut lands, in sync
    # with a short stereo sweep. Protect the whites of the signage.
    if name in ('paddock','tunnel','rails','rainbow','taxi','central','square'):
        u={'paddock':1-t,'rails':1-t,'rainbow':1-t,'central':1-t}.get(name,t)
        if u<.135:
            x=np.linspace(0,1,w//4,dtype='f')
            a=ease(1-u/.135)
            band=np.exp(-((x-(u*7))/.25)**2)
            scatter+=(.36+band)[None,:,None]*np.array([67,41,20],'f')*a
    fine+=cv.resize(scatter,(w,h))
    fine=cv.multiply(fine,cv.merge([glass(w,h)]*3))
    # Smooth highlight shoulder for illuminated letters and neon tubes.
    over=np.maximum(fine-217.,0.)
    fine-=over*over/(38+over)
    return cv.convertScaleAbs(cv.max(fine,0.))


def finish(take,name,i,size):
    img,z,near=take.read(i,size)
    t=i/(CUTS[name]-1)
    img=focus(img,z,near,name,t)
    img=optics(img,name,t)
    if name=='crossing':
        opener(img,z,near,i)
    if name in PLACES:
        location(img,name,i,CUTS[name])
    if name=='harbour':
        closing(img,i)
    return img


def proofs(names,feed=False):
    target=WORK/('feed-grade' if feed else 'grade')
    target.mkdir(parents=True,exist_ok=True)
    for name in names:
        take=Passes(name,feed)
        for t in (0,.28,.59,.9):
            i=round((CUTS[name]-1)*t)
            rgb=finish(take,name,i,(720,900) if feed else (1280,720))
            cv.imwrite(str(target/f'{name}-{int(t*100)}.jpg'),rgb[:,:,::-1],[cv.IMWRITE_JPEG_QUALITY,96])


def cover(rgb,feed):
    dest=DEST/('Harbour-cover-4x5.png' if feed else 'Harbour-cover-16x9.png')
    bgr=cv.cvtColor(rgb,cv.COLOR_RGB2BGR)
    if not cv.imwrite(str(dest),bgr):
        raise RuntimeError(f'Could not write {dest}')
    card=cv.resize(bgr,(1080,1350) if feed else (1920,1080),interpolation=cv.INTER_AREA)
    if not cv.imwrite(str(dest.with_suffix('.jpg')),card,
                      [cv.IMWRITE_JPEG_QUALITY,96,cv.IMWRITE_JPEG_OPTIMIZE,1]):
        raise RuntimeError('Could not write upload thumbnail')


def encode_shot(name,size,outputs,files,feed,draft):
    """Encode a closed GOP at each cut. A stopped render loses at most one shot."""
    w,h=size
    command=['ffmpeg','-hide_banner','-loglevel','error','-y','-threads','2',
             '-f','rawvideo','-pix_fmt','rgb24','-video_size',f'{w}x{h}',
             '-framerate',str(RATE),'-i','pipe:0','-filter_threads','2']
    for (dest,width,height,crf,cap),path in zip(outputs,files):
        uhd_upload=dest.name=='Harbour-LinkedIn-4K.mp4'
        # The fast move under the lanterns has the highest spatial detail
        # and a short GOP. Give the HD encoder more search time and avoid
        # spending a long clip's buffer in the first second of the market.
        tight=uhd_upload or (width==1920 and name=='bazaar')
        preset='veryfast' if draft else 'medium' if tight else 'fast'
        threads=9 if uhd_upload else 5 if width>2000 else 3
        # A small buffer allows a detailed keyframe on each cut while
        # keeping the 4K feed's one-second windows below the upload limit.
        buffer=5 if tight else cap*2
        rescale=(f'scale={width}:{height}:flags=lanczos+accurate_rnd:in_range=pc:'
                 'out_range=tv:out_color_matrix=bt709,format=yuv420p')
        command+=['-map','0:v','-an','-vf',rescale,'-c:v','libx264','-preset',
                  preset,'-threads',str(threads),
                  '-profile:v','high','-level:v','5.1' if width>2000 else '4.1',
                  '-crf',str(crf),'-maxrate',f'{cap}M','-bufsize',f'{buffer}M','-g','48',
                  '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
                  '-color_range','tv','-video_track_timescale','24000',
                  str(path.with_suffix('.partial.mp4'))]
    take=Passes(name,feed)
    with sp.Popen(command,stdin=sp.PIPE) as encoder:
        try:
            for i in range(CUTS[name]):
                rgb=finish(take,name,i,size)
                if not draft and name=='crossing' and i==57:
                    cover(rgb,feed)
                encoder.stdin.write(memoryview(rgb))
        finally:
            encoder.stdin.close()
        if encoder.wait():
            raise RuntimeError(f'Could not encode {name}')
    for path in files:
        path.with_suffix('.partial.mp4').replace(path)


def mux(dest,folder):
    # Explicit durations keep the cuts on the 24 Hz grid even when the MP4
    # container rounds its reported movie duration to whole milliseconds.
    listing=folder/(dest.stem+'.ffconcat')
    listing.write_text('ffconcat version 1.0\n'+''.join(
        f"file '{dest.stem}-{name}.mp4'\nduration {length/RATE:.9f}\n"
        for name,length in CUTS.items()))
    temp=dest.with_suffix('.partial.mp4')
    # Some FFmpeg versions carry the raw RGB input's unspecified transfer
    # into the H.264 SPS. Set both the bitstream and MP4 colour tags.
    colour=('h264_metadata=colour_primaries=1:transfer_characteristics=1:'
            'matrix_coefficients=1:video_full_range_flag=0')
    sp.run(['ffmpeg','-nostdin','-v','error','-y','-f','concat','-safe','0',
            '-i',listing,'-i',WORK/'mix.wav','-map','0:v','-map','1:a',
            '-c:v','copy','-bsf:v',colour,'-video_track_timescale','24000',
            '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv',
            '-c:a','aac','-b:a','256k','-ar','48000','-movflags','+faststart',
            '-metadata','title=Harbour 香港 | Hong Kong',
            '-metadata','comment=In-game footage at Ultra quality. Original score: Crossing. '
            '© OpenStreetMap contributors · openstreetmap.org/copyright. '
            'Lands, Highways, Transport and Leisure and Cultural Services Departments, '
            'HKSAR Government · MTR Corporation Limited · Wheels Transit · Poly Haven.',
            temp],check=True)
    temp.replace(dest)
    print(dest,round(dest.stat().st_size/1e6,2),'MB',flush=True)


def export(feed=False,draft=False,remux=False,upload_4k=False):
    """Cache one final-quality encode per shot, then join without recompression."""
    DEST.mkdir(exist_ok=True,parents=True)
    master=DEST/'Harbour-Hong-Kong-4K.mp4'
    wide=DEST/'Harbour-LinkedIn-16x9.mp4'
    mobile=DEST/'Harbour-LinkedIn-4x5.mp4'
    size=FEED_SIZE if feed else SIZE
    outputs=[(master,3840,2160,15,70),(wide,1920,1080,15,23)]
    if feed:
        outputs=[(mobile,1080,1350,15,20)]
    if upload_4k:
        outputs=[(DEST/'Harbour-LinkedIn-4K.mp4',3840,2160,16,24)]
    if draft:
        size=(608,760) if feed else (960,540)
        outputs=[(WORK/('feed-draft.mp4' if feed else 'draft.mp4'),*size,18,8)]
    folder=WORK/'encoded'
    folder.mkdir(exist_ok=True)
    if remux:
        for dest,*_ in outputs:
            mux(dest,folder)
        return
    start=time.monotonic()
    sources=[ROOT/'tools'/f for f in ('promo.py','promo_finish.py','promo_titles.py')]
    for name in CUTS:
        files=[folder/f'{dest.stem}-{name}.mp4' for dest,*_ in outputs]
        inputs=[WORK/('feed' if feed else 'takes')/f'{name}.{ext}' for ext in ('rgba','depth','txt')]
        latest=max(p.stat().st_mtime_ns for p in inputs+sources)
        if all(p.is_file() and p.stat().st_mtime_ns>latest for p in files):
            if not draft and name=='crossing':
                cover(finish(Passes(name,feed),name,57,size),feed)
            continue
        print(name,round(time.monotonic()-start,1),'s',flush=True)
        encode_shot(name,size,outputs,files,feed,draft)
    for dest,*_ in outputs:
        mux(dest,folder)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    action=parser.add_mutually_exclusive_group()
    action.add_argument('--proof',action='store_true')
    action.add_argument('--remux',action='store_true',help='Use existing encoded shots with the current audio and metadata.')
    framing=parser.add_mutually_exclusive_group()
    framing.add_argument('--feed',action='store_true')
    framing.add_argument('--upload-4k',action='store_true',help='Render a bitrate-limited 4K upload from the original landscape passes.')
    parser.add_argument('--draft',action='store_true')
    parser.add_argument('shots',nargs='*')
    args=parser.parse_args()
    cv.setNumThreads(3)
    if args.proof:
        proofs(args.shots or CUTS,args.feed)
    else:
        if args.shots:
            parser.error('A list of shots requires --proof')
        if args.draft and args.upload_4k:
            parser.error('A draft uses the standard landscape or feed framing.')
        export(args.feed,args.draft,args.remux,args.upload_4k)


if __name__=='__main__':
    main()
