"""Decode the complete 24p deliverable and check presentation times and sound."""
import argparse
from fractions import Fraction
import hashlib
from pathlib import Path
import subprocess as sp
import sys
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from master import CHAPTERS, HZ, MOVIE, RATE, edit, levels, verify

def check(movie):
    n=300*RATE
    meta=verify(movie,n,True)
    with movie.open('rb') as f:
        print(hashlib.file_digest(f,'sha256').hexdigest(),movie,flush=True)
    timebase=Fraction(meta['streams'][0]['time_base'])
    pts=sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries',
        'packet=pts','-of','csv=p=0',movie],text=True)
    assert sorted(int(t)*timebase*RATE for t in pts.split())==list(range(n))
    assert [(float(c['start_time']),c['tags']['title']) for c in meta['chapters']]==CHAPTERS
    print(f'{n} equally spaced timestamps. All {len(CHAPTERS)} chapter marks verified.',flush=True)
    command=['ffmpeg','-nostdin','-v','error','-xerror','-threads','5','-filter_threads','1','-i',movie]
    w,h=320,180
    sigma=[]
    lum=[]
    change=[]
    previous=None
    with sp.Popen([*command,'-map','0:v:0','-vf',f'scale={w}:{h}:flags=area,format=gray',
            '-fps_mode:v','passthrough','-f','rawvideo','-threads','1','pipe:1'],stdout=sp.PIPE) as run:
        for i in range(n):
            pixels=np.frombuffer(run.stdout.read(w*h),np.uint8).astype(np.float32)
            assert pixels.size==w*h, f'Incomplete frame {i}'
            lum.append(pixels.mean())
            sigma.append(pixels.std())
            change.append(0 if previous is None else np.abs(pixels-previous).mean())
            previous=pixels
        assert run.stdout.read(1)==b'' and run.wait()==0
    assert min(sigma[15:-32])>1,'Flat frame outside opening and closing fades'
    print(f'Decoded all {n} frames, luminance range outside fades {min(lum[15:-32]):.2f} to {max(lum[15:-32]):.2f}')
    i=0
    map_seconds=set()
    for shot in edit():
        end=i+shot.count
        cut=change[i+1:end]
        assert max(cut)>.05, f'Static shot at {i/RATE} s'
        # Flag flat sections for review. The title cards and explicit map
        # interaction can have several intentional paused frames.
        tight=np.where(np.asarray(cut)>.025)[0]
        still=int(max(np.diff(np.r_[-1,tight,len(cut)])))-1
        if set(shot.args.split()) & {'--map','--city-map'}:
            # The in-game map pauses physics and sound. Only complete
            # seconds under that overlay should be silent in the clean mix.
            close=next(t for t,key in shot.events if key in ('M','A'))
            map_seconds.update(range(int(np.ceil(i/RATE)),int(i/RATE+close)))
            assert still<=round(close*RATE)
        else:
            assert still<=4,f'Unexpected hold in {shot.name}'
        print(f'{i/RATE:6.1f} {shot.name:13s} {shot.count:3d} frames  '
              f'mean change {np.mean(cut):6.3f}   longest hold {still:3d} frames',flush=True)
        i=end
    assert i==n
    for j in (0,1):
        pcm=sp.check_output([*command,'-map',f'0:a:{j}','-f','f32le','pipe:1'])
        audio=np.frombuffer(pcm,'<f4').reshape(-1,2)
        assert 0<=len(audio)-300*HZ<1024, 'Audio duration mismatch'
        assert np.isfinite(audio).all()
        assert np.mean(np.abs(audio[:,0]-audio[:,1]))>.0001,'Dual mono'
        # Leave a 100 ms margin at changes of shot. The AAC transform
        # can spread a little energy across a hard boundary into silence.
        core=audio[:300*HZ].reshape(300,HZ,2)[:,HZ//10:-HZ//10]
        rms=np.sqrt(np.mean(np.square(core),axis=(1,2)))
        quiet=set(np.where(rms<1e-5)[0].tolist())-{0,299}
        assert quiet==(map_seconds if j else set()),f'Unexpected silent seconds {quiet}'
        loudness,peak=levels(audio)
        assert peak<0,'Audio clip'
        print(f'Track {j+1}: {loudness} LUFS, {peak} dBTP, {len(audio)} stereo frames including AAC padding',flush=True)
    cues=sp.check_output([*command,'-map','0:s:0','-f','srt','pipe:1'],text=True)
    for name in ('Macchina','旺角','Lugard Road','維多利亞港'):
        assert name in cues, name
    print(cues.count('-->'),'optional bilingual place captions decoded')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('movie',nargs='?',type=Path,default=MOVIE)
    check(parser.parse_args().movie)
