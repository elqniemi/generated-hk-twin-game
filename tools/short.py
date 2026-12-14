"""44-second cut with on-screen context for muted playback.

Edit directly from the native lossless shot masters, before the feature's
type, location slates or AAC encode. 48 video frames per musical bar.
"""
import argparse
from fractions import Fraction
from pathlib import Path
import subprocess as sp
import tempfile

import numpy as np
from scipy.io import wavfile

from master import (FF, FRAME, HZ, INTRO, OUT, RATE, ROOT, SCORE, db, edit,
                    finish, gain_limit, levels, probe, read_audio, timestamp, verify)

MOVIE=ROOT/'shots/Harbour-Hong-Kong-44s.mp4'
# (source shot, in-point, length). All cuts land on exact 24 Hz frames.
EDL=[
    ('kerb',0,2), ('lugard',2.25,4),
    ('run',4.75,4), ('courtyard',.25,2), ('retail',1.25,2),
    ('gateCEN',0,.5), ('gateADM',0,.5), ('gateWAC',0,.5), ('gateCAB',0,.5),
    ('network',.25,2.5), ('aboard',2.25,3.5), ('viaduct',2.5,2),
    ('food',1.5,2), ('offices',2.75,1), ('apartments',.75,1),
    ('machine',2.25,2.25), ('coffee',.75,1.25), ('drive',3.5,1.5),
    ('drive',6.25,1.5), ('trail',3.75,2), ('skyline',1,3), ('coda',9,4.5)]
N=44*RATE

def timeline():
    source={s.name:s for s in edit()}
    running=0
    for name,start,t in EDL:
        shot=source[name]
        a,n=round(start*RATE),round(t*RATE)
        assert a==start*RATE and n==t*RATE and 0<=a<a+n<=shot.count
        path=OUT/'clips'/(name+'.mp4')
        verify(path,shot.count)
        print(f'{running/RATE:04.1f}  {name:<16s}{a:4d} + {n} frames',flush=True)
        yield path,a,n
        running+=n
    assert running==N

def sound(cuts,dest):
    tracks=[]
    for path,a,n in cuts:
        track=read_audio(path)[a*FRAME:(a+n)*FRAME].copy()
        assert track.shape==(n*FRAME,2) and np.isfinite(track).all()
        f=1440
        ramp=np.sin(np.linspace(0,np.pi/2,f,dtype='f'))[:,None]
        track[:f]*=ramp
        track[-f:]*=ramp[::-1]
        if np.max(np.abs(track))>1.e-6:
            _,_,gain=gain_limit(track,-20 if path.stem=='aboard' else -23.5,9)
            track*=db(gain)
        tracks.append(track)
    native=np.concatenate(tracks)
    hz,score=wavfile.read(SCORE,mmap=True)
    assert hz==HZ and score.shape==(300*HZ,2)
    wave=native+score[-N*FRAME:].copy()
    wave[:900]*=np.linspace(0,1,900)[:,None]
    wave[-8640:]*=np.linspace(1,0,8640)[:,None]
    finish(wave,-15.8)
    wavfile.write(dest,HZ,wave)

def cards(path):
    events=[]
    def line(a,b,style,tags,text,layer=2):
        events.append(f'Dialogue: {layer},{timestamp(a)},{timestamp(b)},{style},,0,0,0,,{{{tags}}}{text}\n')
    def slug(a,b,label,title,x=97,y=819,width=940):
        # Let the same type survive the cut between exterior and interior.
        line(a,b,'Shape',rf'\pos({x-80},{y-42})\p1\fad(115,210)\blur60\c&H1D1309&\alpha&H5C&',
             f'm 0 0 l {width} 0 {width} 221 0 221',0)
        line(a,b,'Small',rf'\pos({x},{y})\fs34\fsp3\c&H46C3FF&\fad(130,205)',label)
        line(a+.05,b,'City',rf'\move({x-2},{y+51},{x-2},{y+43},0,230)\fs72\fad(125,190)',title)
    slug(.1,5.83,'IN-GAME FOOTAGE    /    SEED 852','Hong Kong at 1:1 scale',width=862)
    slug(10.03,13.89,'OPENSTREETMAP   +   HONG KONG SURVEYS','Procedural 3D streets',width=960)
    slug(22,23.98,'RIDE THE MTR','98 stations on 10 lines',width=910)
    slug(24.02,27.98,'WALKABLE INTERIORS','280,434 building parts',width=920)
    slug(28.06,31.38,'WAN CHAI    /    灣仔','Macchina',width=580)
    line(39.49,44,'Shape',r'\pos(0,0)\p1\fad(300,0)\c&H1D1008&\alpha&H55&',
         'm 0 0 l 1920 0 1920 1080 0 1080',0)
    line(39.55,44,'Title',r'\pos(967,414)\fs110\fsp18\fad(290,0)','HARBOUR')
    line(39.69,44,'Han',r'\an5\pos(970,524)\fs60\fsp16\bord0\shad0\fad(300,0)','香港')
    for y,t in [(674,'© OpenStreetMap contributors    ·    openstreetmap.org/copyright'),
                (722,'Lands, Highways and Transport Departments and LCSD, HKSAR Government'),
                (770,'MTR Corporation Limited     ·     Wheels Transit     ·     Poly Haven')]:
        line(39.8,44,'Small',rf'\an5\pos(960,{y})\fs33\fad(260,0)',t)
    path.write_text(INTRO+''.join(events),encoding='utf-8')

def check(path):
    info=probe(path)
    v,a=info['streams']
    assert v['codec_name']=='h264' and a['codec_name']=='aac'
    assert int(v['nb_frames'])==N and Fraction(v['avg_frame_rate'])==RATE
    assert (v['width'],v['height'],v['pix_fmt'])==(1920,1080,'yuv420p')
    assert all(v[f]=='bt709' for f in ('color_space','color_transfer','color_primaries'))
    assert a['channels']==2 and int(a['sample_rate'])==HZ
    for s in (v,a):
        assert int(s['duration_ts'])*Fraction(s['time_base'])==44
    sp.run([*FF,'-v','error','-xerror','-i',str(path),'-map','0:v','-f','null','-'],check=True)
    pcm=read_audio(path)
    lu,pk=levels(pcm)
    assert -20<lu<-13 and pk<=-.6 and np.isfinite(pcm).all()
    print(f'{N} frames, {lu:.1f} LUFS, {pk:.1f} dBTP, {path.stat().st_size/1e6:.2f} MB')

def render():
    cuts=list(timeline())
    MOVIE.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=MOVIE.parent) as temp:
        dest=Path(temp).resolve()
        result=dest/'short.mp4'
        sound(cuts,dest/'short.wav')
        cards(dest/'short.ass')
        filters=('ass=short.ass,fade=t=out:s=1039:n=16,'
                 'scale=in_color_matrix=bt709:out_color_matrix=bt709:in_range=tv:out_range=tv:'
                 'flags=lanczos+accurate_rnd+full_chroma_int,format=yuv420p,'
                 'setparams=range=tv:color_primaries=bt709:color_trc=bt709:colorspace=bt709')
        cmd=[*FF,'-v','warning','-xerror','-filter_threads','2','-f','rawvideo','-pix_fmt','yuv444p',
             '-video_size','1920x1080','-framerate',str(RATE),'-i','pipe:0','-i','short.wav',
             '-map','0:v','-map','1:a','-vf',filters,'-fps_mode','passthrough',
             '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv',
             '-c:v','libx264','-x264-params','colorprim=bt709:transfer=bt709:colormatrix=bt709',
             '-preset','fast','-crf','16','-maxrate','22M','-bufsize','33M',
             '-threads:v','6','-pix_fmt','yuv420p','-c:a','aac','-b:a','256k','-ar',str(HZ),
             '-metadata','title=Harbour 香港   /   Hong Kong at 1:1 scale',
             '-metadata','comment=Gameplay footage. Seed 852. Original score Harbour Light.',
             '-movflags','+faststart',str(result)]
        with sp.Popen(cmd,cwd=dest,stdin=sp.PIPE) as encoder:
            try:
                for path,a,n in cuts:
                    sp.run([*FF,'-v','error','-xerror','-ss',str(a/RATE),'-i',str(path),
                            '-map','0:v:0','-frames:v',str(n),'-threads:v','1','-pix_fmt','yuv444p',
                            '-c:v','rawvideo','-f','rawvideo','pipe:1'],stdout=encoder.stdin,check=True)
                    print('Cut',path.stem,flush=True)
            finally:
                encoder.stdin.close()
            if encoder.wait():raise RuntimeError('Short film encode failed')
        check(result)
        result.replace(MOVIE)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    if parser.parse_args().check:check(MOVIE)
    else:render()
