"""Conform, mix and master the 24 fps gameplay footage from showcase.py.

The shot media are temporary lossless H.264 and ALAC in MP4. Only the final
encode subsamples the chroma or performs perceptual audio compression.
"""
import argparse
from dataclasses import dataclass
from fractions import Fraction
import json
import math
from pathlib import Path
import re
import subprocess as sp
import tempfile

import numpy as np
from scipy.io import wavfile

from showcase import RATE, ROOT, OUT, edit, encoder

HZ = 48000
FRAME = HZ // RATE
FF = [encoder(), '-nostdin', '-y', '-hide_banner', '-nostats', '-threads', '2']
MOVIE = ROOT / 'shots' / 'Harbour-Hong-Kong-1080p24.mp4'
SCORE = ROOT / 'raw' / 'score' / 'Harbour.wav'
CHAPTERS = [(0,'Victoria Harbour'), (24,'Mong Kok'), (64,'Below Nathan Road'),
            (122,'Above Yuen Long'), (138,'Inside the city'), (166,'Macchina'),
            (189,'Gloucester Road'), (207,'Island trails'), (238,'After dark'), (284,'The crossing')]
NAMES = {
    'overture':'Victoria Harbour   維多利亞港', 'kerb':'Mong Kok   旺角',
    'flash':'Long Ping   朗屏', 'nose':'Macchina   灣仔', 'harbour':'Central   中環',
    'run':'Mong Kok   旺角', 'retail':'Mong Kok   旺角', 'courtyard':'Mong Kok   旺角',
    'archive':'Mong Kok   旺角', 'sham':'Sham Shui Po   深水埗',
    'entrance':'Mong Kok Station   旺角站', 'passage':'Mong Kok Station   旺角站',
    'crossing':'Nam Cheong Station   南昌站', 'network':'MTR   港鐵',
    'aboard':'Mong Kok to Yau Ma Tei   旺角至油麻地', 'viaduct':'Long Ping   朗屏',
    'express':'Airport Express   機場快綫', 'mall':'Mikiki   新蒲崗', 'food':'Dragon Centre   西九龍中心',
    'offices':'Central Government Offices   政府總部', 'apartments':'Sincere House   先施大廈',
    'tunnel':'Western Harbour Crossing   西區海底隧道',
    'drive':'Wan Chai   灣仔    ·    Gloucester Road    /    Stewart Road',
    'bonham':'Sai Ying Pun   西營盤    ·    Bonham Road',
    'park':'Victoria Park   維多利亞公園','trail':'Braemar Hill   寶馬山',
    'peak':'Victoria Peak   太平山', 'summit':'Red Incense Burner Summit   紅香爐峰',
    'lugard':'Lugard Road   盧吉道', 'nightfall':'Tsim Sha Tsui   尖沙咀',
    'gateCEN':'Central   中環', 'gateADM':'Admiralty   金鐘',
    'gateWAC':'Wan Chai   灣仔', 'gateCAB':'Causeway Bay   銅鑼灣',
    'monsoon':'Tsim Sha Tsui   尖沙咀', 'windows':'Tsuen Wan Line   荃灣綫',
    'clock':'Clock Tower   尖沙咀鐘樓', 'homes':'Yuen Long   元朗',
    'gondola':'Hong Kong Observation Wheel   香港摩天輪',
    'signal':'Central   中環', 'skyline':'Central waterfront   中環海濱',
    'coda':'Victoria Harbour   維多利亞港',
    **{name:'Macchina    ·    Centre Point, Wan Chai   灣仔' for name in
       ('threshold','machine','detail','lounge','coffee','speaker')},
}

def probe(path):
    return json.loads(sp.check_output(['ffprobe','-v','error','-show_streams',
        '-show_format','-show_chapters','-of','json',str(path)]))

def verify(path, n, final=False):
    data = probe(path)
    video, *sound = [s for s in data['streams'] if s['codec_type'] in ('audio','video')]
    assert video['codec_name']=='h264' and int(video['nb_frames'])==n, path
    assert (video['width'],video['height'])==(1920,1080), path
    assert video['color_space']=='bt709' and video['color_range']=='tv',path
    for field in ('color_transfer','color_primaries'):
        assert video.get(field, None if final else 'bt709')=='bt709', path
    assert video['pix_fmt']==('yuv420p' if final else 'yuv444p'), path
    assert Fraction(video['avg_frame_rate'])==RATE and Fraction(video['r_frame_rate'])==RATE, path
    assert int(video['duration_ts'])*Fraction(video['time_base'])==Fraction(n,RATE), path
    assert len(sound)==(2 if final else 1)
    for s in sound:
        assert int(s['sample_rate'])==HZ and s['channels']==2, path
        assert s['codec_name']==('aac' if final else 'alac'), path
        assert abs(int(s['duration_ts'])*Fraction(s['time_base'])*HZ-n*FRAME)<=1, path
    if final:
        assert len(data['chapters'])==len(CHAPTERS), path
        assert any(s['codec_name']=='mov_text' for s in data['streams']), path
    return data

def ffargs(target):
    return ['-f','f32le','-ac','2','-ar',str(HZ),str(target)]

def levels(pcm):
    p = sp.run([*FF,'-filter_threads','1','-f','f32le','-ac','2','-ar',str(HZ),
        '-i','pipe:0','-af','ebur128=peak=true:framelog=verbose','-f','null','-'],
        input=pcm.astype('<f4',copy=False).tobytes(),stderr=sp.PIPE,check=True)
    data = p.stderr.decode()
    return tuple(float(re.findall(k+r':\s+([-\d.inf]+)',data)[-1]) for k in ('I','Peak'))

def db(value):
    return 10**(value/20.)

def gain_limit(wave,aim,cap):
    # Apply one gain to the entire section, keeping all stereo/level dynamics.
    loudness, peak = levels(wave)
    gain = min(aim-loudness,cap, -2.0-peak)
    return loudness,peak,gain

def finish(wave,aim):
    # Smoothly round loud transients and check 4x oversampled inter-sample peaks.
    loudness,peak = levels(wave)
    wave *= db(aim-loudness)
    a = np.abs(wave)
    mask = a>.706
    wave[mask] = np.sign(wave[mask])*(.706+.142*np.tanh((a[mask]-.706)/.142))
    lu,pk = levels(wave)
    if pk>-1.25:
        wave *= db(-1.25-pk)
        lu,pk = levels(wave)
    print(f'  {lu:.1f} LUFS, {pk:.1f} dBTP, {mask.sum()/(wave.size)*100:.4f}% of samples limited',flush=True)

def read_audio(path):
    return np.frombuffer(sp.check_output([*FF,'-loglevel','error','-i',str(path),
                         '-map','0:a:0','-vn',*ffargs('pipe:1')]),'<f4').copy().reshape(-1,2)

def audio(scenes, out, score, full):
    tracks = []
    for s in scenes:
        path=out/'clips'/(s.name+'.mp4')
        x=read_audio(path)
        assert x.shape==(FRAME*s.count,2) and np.isfinite(x).all(),path
        head,tail = 840,2064
        x[:head] *= np.sin(np.linspace(0,math.pi/2,head))[:,None]
        x[-tail:] *= np.cos(np.linspace(0,math.pi/2,tail))[:,None]
        target = (-18.8 if s.name=='aboard' else -21.2 if s.hud else
                  -24.0 if s.path else -22.)
        lu,peak,gain = gain_limit(x,target,10.)
        if lu <= -69 and s.name!='network':
            raise ValueError(f'No sound in {s.name}')
        print(f'{s.name:14s} {lu:5.1f} LUFS {peak:5.1f} dBTP {gain:+4.1f} dB',flush=True)
        tracks.append(x*db(gain))
    native=np.concatenate(tracks)
    del tracks
    rate,music=wavfile.read(score,mmap=True)
    assert rate==HZ and music.dtype==np.float32 and music.shape==(300*HZ,2)
    if full:
        assert native.shape==music.shape
    combined=native+music[:len(native)]*db(-.55)
    print('Game audio and original score',flush=True)
    finish(combined,-16.3)
    print('Isolated gameplay',flush=True)
    finish(native,-18.5)
    for name,wave in (('main',combined),('game',native)):
        wavfile.write(out/(name+'.wav'),HZ,wave)

def timestamp(value, sub=False):
    n=1000 if sub else 100
    t=round(value*n)
    h,t=divmod(t,n*3600)
    m,t=divmod(t,n*60)
    s,r=divmod(t,n)
    return f'{h:02}:{m:02}:{s:02},{r:03}' if sub else f'{h}:{m:02}:{s:02}.{r:02}'

def metadata(scenes,out):
    info=[';FFMETADATA1','title=Harbour   香港','comment=In-game capture    ·    Hong Kong    ·    Seed 852',
          'album=Harbour','genre=Gameplay']
    for (a,name),(b,_) in zip(CHAPTERS,CHAPTERS[1:]+[(300,'')]):
        info+=['[CHAPTER]','TIMEBASE=1/24',f'START={a*RATE}',f'END={b*RATE}',f'title={name}']
    (out/'chapters.ffmeta').write_text('\n'.join(info)+'\n')
    i=0
    captions=[]
    for s in scenes:
        label=NAMES[s.name]
        if captions and captions[-1][2]==label:captions[-1][1]+=s.count
        else:captions.append([i,i+s.count,label])
        i+=s.count
    (out/'locations.srt').write_text('\n'.join(f'{j+1}\n{timestamp(a/RATE,True)} --> {timestamp(b/RATE,True)}\n{name}\n'
                                    for j,(a,b,name) in enumerate(captions))+'\n')

# All graphics are editable vector text and strokes composited at source
# resolution. The optional place-name track is independent of these few slates.
INTRO = """[Script Info]
Title: Harbour
ScriptType: v4.00+
PlayResX: 1920
PlayResY: 1080
WrapStyle: 2
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: City,Lato Heavy,64,&H00FCFBF4,&H00FFFFFF,&HF021160F,&H90110702,0,0,0,0,100,100,0,0,1,1,2,7,0,0,0,1
Style: Small,Lato Semibold,26,&H00FFFCFA,&H00FFFFFF,&HC0110702,&H90110702,0,0,0,0,100,100,0,0,1,0.8,1,7,0,0,0,1
Style: Han,Noto Sans CJK HK,42,&H0046C3FF,&H00FFFFFF,&HC0110702,&H90110702,-1,0,0,0,100,100,0,0,1,0.8,1,7,0,0,0,1
Style: Title,Lato Black,165,&H00F0FAFF,&H00FFFFFF,&HE01E1009,&H90110702,0,0,0,0,100,100,0,0,1,0.7,2,5,0,0,0,1
Style: Shape,Lato,22,&H0046C3FF,&H00000000,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""

def titles(path):
    events=[]
    def line(a,b,style,tags,text,layer=2):
        events.append(f'Dialogue: {layer},{timestamp(a)},{timestamp(b)},{style},,0,0,0,,{{{tags}}}{text}\n')
    def shape(a,b,x,y,w,h,tags,layer=1):
        line(a,b,'Shape',rf'\pos({x},{y})\p1'+tags,f'm 0 0 l {w} 0 {w} {h} 0 {h}',layer)
    def shade(a,b,amount=118):
        shape(a,b,0,0,1920,1080,rf'\fad(610,660)\c&H1D1008&\alpha&H{255-amount:02X}&',0)
    def card(a,b,en,zh,x=102,y=853):
        # A soft optical backing helps on bright pavements and at the sea.
        shape(a,b,x-66,y-25,570,164,r'\fad(420,490)\blur60\c&H1C1308&\alpha&H8A&',0)
        shape(a,b,x,y+11,5,98,r'\fad(240,420)')
        line(a+.07,b,'Han',rf'\move({x+29},{y+9},{x+29},{y},0,490)\fsp5\fad(275,404)\blur.42',zh)
        line(a+.14,b,'City',rf'\move({x+27},{y+54},{x+27},{y+45},0,490)\fad(280,404)\blur.32',en)
    shade(15.98,22.64,104)
    line(16,22.48,'Title',r'\move(970,535,970,517)\fscx94\fscy94\fsp23\t(0,6480,\fscx103\fscy103)\blur.46\fad(345,484)','HARBOUR')
    line(16.34,22.48,'Han',r'\an5\pos(968,652)\fs74\fsp16\bord0\shad0\blur.55\fad(440,464)','香港')
    for x in (688,1074):
        shape(16.48,22.41,x,651,158,3,r'\fad(500,429)\alpha&H26&')
    card(38.26,43.53,'Mong Kok','旺角')
    card(73.23,78.34,'Mong Kok Station','旺角站')
    card(80.31,85.04,'Nam Cheong','南昌')
    card(122.43,128.18,'Long Ping','朗屏')
    card(146.2,151.48,'Dragon Centre','西九龍中心')
    card(176.15,181.16,'Macchina','灣仔',104,855)
    card(210.14,215.28,'Braemar Hill','寶馬山')
    card(218.21,223.35,'Victoria Peak','太平山')
    card(258.11,263.44,'Tsim Sha Tsui','尖沙咀')
    shade(291.5,300,143)
    line(292,299.98,'Title',r'\pos(968,406)\fs90\fsp17\fad(540,10)\blur.36','HARBOUR')
    line(292.22,299.98,'Han',r'\an5\pos(967,500)\fs55\fsp12\bord0\shad0\fad(550,10)','香港')
    for y,copy,size in [
        (620,'Game capture    /    Seed 852                 Original score    /    Harbour Light',34),
        (718,'© OpenStreetMap contributors     ·     openstreetmap.org/copyright',29),
        (763,'Lands Department, Highways Department, Transport Department and LCSD, HKSAR Government',27),
        (806,'MTR Corporation Limited     ·     Wheels Transit     ·     Poly Haven',27)]:
        line(292.63+(y-620)*.0014,300,'Small',rf'\an5\pos(960,{y})\fs{size}\fad(550,10)\blur.24',copy)
    path.write_text(INTRO+''.join(events))


def master(scenes,out,target,full=True,preview=False):
    count=sum(s.count for s in scenes)
    out=out.resolve()
    target=target.resolve()
    target.parent.mkdir(exist_ok=True,parents=True)
    titles(out/'type.ass')
    metadata(scenes,out)
    (out/'edit.ffconcat').write_text('ffconcat version 1.0\n'+''.join(
        f"file 'clips/{s.name}.mp4'\nduration {s.count/RATE:.9f}\n" for s in scenes))
    filters=['settb=1/24','setpts=N']
    if full:
        filters+=['fade=t=in:s=0:n=15','ass=type.ass',f'fade=t=out:s={count-32}:n=31']
    elif preview:
        filters+=['ass=type.ass']
    filters+=['scale=in_color_matrix=bt709:out_color_matrix=bt709:in_range=tv:out_range=tv:flags=lanczos+accurate_rnd+full_chroma_int','format=yuv420p','setparams=range=tv:color_primaries=bt709:color_trc=bt709:colorspace=bt709']
    with tempfile.TemporaryDirectory(prefix='.master-',dir=target.parent) as tmp:
        result=Path(tmp)/'render.mp4'
        command=[*FF,'-loglevel','warning','-stats','-stats_period','10','-filter_threads','4',
            '-f','concat','-safe','1','-i','edit.ffconcat',
            '-i','main.wav','-i','game.wav','-i','locations.srt']
        if full:command+=['-i','chapters.ffmeta','-map_metadata','4','-map_chapters','4']
        command+=['-map','0:v:0','-map','1:a:0','-map','2:a:0','-map','3:s:0',
            '-vf',','.join(filters),'-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
            '-c:v','libx264','-x264-params','colorprim=bt709:transfer=bt709:colormatrix=bt709','-preset','fast' if full else 'veryfast','-crf','15','-threads:v','11',
            '-fps_mode:v','passthrough','-video_track_timescale','24000','-pix_fmt','yuv420p',
            '-c:a','aac','-b:a','320k','-ar','48000','-threads:a','1',
            '-metadata:s:a:0','handler_name=Original score + game audio','-disposition:a:0','default',
            '-metadata:s:a:1','handler_name=Game audio only','-disposition:a:1','0',
            '-c:s','mov_text','-metadata:s:s:0','handler_name=Places  /  English + 中文',
            '-metadata:s:s:0','language=eng','-disposition:s:0','0',
            '-movflags','+faststart',str(result)]
        sp.run(command,check=True,cwd=out)
        if full:
            try:verify(result,count,True)
            except Exception:
                # Preserve the expensive encode for inspection without
                # overwriting an earlier verified release.
                result.replace(out/'pending.mp4')
                raise
        result.replace(target)
    print(f'{target}   {count} frames, {count/RATE:.2f} seconds, {target.stat().st_size/1e6:.2f} MB',flush=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,default=OUT)
    parser.add_argument('--output',type=Path,default=MOVIE)
    parser.add_argument('--score',type=Path,default=SCORE)
    parser.add_argument('--audit',action='store_true')
    parser.add_argument('--check',action='store_true',help='check final file and exit')
    parser.add_argument('--sound-only',action='store_true')
    parser.add_argument('--skip-audio',action='store_true')
    parser.add_argument('--proof',nargs='+',metavar='CLIP',help='make a test encode of the specified clips')
    opts=parser.parse_args()
    scenes=edit()
    assert sum(s.count for s in scenes)==RATE*300
    if opts.check:
        data=verify(opts.output,RATE*300,True)
        print(opts.output,data['format']['duration'],len(data['chapters']),'chapters')
        return
    if opts.proof:
        scenes=[next(s for s in scenes if s.name==name) for name in opts.proof]
        if opts.output==MOVIE:opts.output=opts.source/'encode-proof.mp4'
    missing=[]
    complete=0
    for s in scenes:
        path=opts.source/'clips'/(s.name+'.mp4')
        if not path.exists():
            missing.append(s.name)
            continue
        verify(path,s.count)
        assert s.inputs()==path.with_suffix('.txt').read_text(), 'Outdated track for '+s.name
        complete+=s.count
    print(f'{len(scenes)-len(missing)}/{len(scenes)} shots verified, {complete} frames, {complete/RATE:g} seconds',flush=True)
    if missing:print('Missing',*missing)
    if opts.audit:return
    if missing:raise SystemExit('Render remaining clips with tools/showcase.py first.')
    if not opts.skip_audio:audio(scenes,opts.source,opts.score,not opts.proof)
    if opts.sound_only:return
    master(scenes,opts.source,opts.output,not opts.proof,bool(opts.proof))

if __name__=='__main__':main()
