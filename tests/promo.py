"""Audit Harbour's short edit without a display or a GL context.

Pass finished MP4 paths to also verify their metadata, decode every frame
and check sound, picture continuity, key cut positions and the MP4 index.
"""
import json
from pathlib import Path
import struct
import subprocess as sp
import sys

import numpy as np
from PIL import Image
from scipy.signal import resample_poly

ROOT=Path(__file__).resolve().parents[1]
# This test has the same basename as tools/promo.py.
sys.path.insert(0,str(ROOT/'tools'))
from promo import CUTS, RATE, scenes, reframe
from score import loudness


def check_tracks():
    edit=scenes()
    assert [(s.name,s.count) for s in edit]==list(CUTS.items())
    assert sum(CUTS.values())==720 and RATE==24
    for scene in edit:
        tracks=[s.inputs().splitlines() for s in (scene,reframe(scene))]
        for track in tracks:
            assert len(track)==CUTS[scene.name]
            for row in track:
                v=row.split()
                assert len(v)==(10 if scene.path else 7)
                assert np.isfinite(np.array(v[:5]+v[6:],float)).all()
                assert 35<=float(v[6])<=108
                assert abs(float(v[3]))<.5 and abs(float(v[4]))<.5
            if scene.path:
                ps=np.array([row.split()[7:] for row in track],float)
                assert np.linalg.norm(np.diff(ps,axis=0),axis=1).max()<8
        for a,b in zip(*tracks):
            assert a.split()[:6]==b.split()[:6] or scene.name=='crossing'
            assert a.split()[7:]==b.split()[7:]
    print('Camera, steering and edit checks passed')


def probe(path,*args):
    return json.loads(sp.check_output(['ffprobe','-v','error','-of','json',*args,path]))


def check(path):
    meta=probe(path,'-show_streams','-show_format')
    assert abs(float(meta['format']['duration'])-30)<.001
    v,a=meta['streams']
    assert v['codec_name']=='h264' and v['pix_fmt']=='yuv420p'
    assert v['avg_frame_rate']=='24/1' and int(v['nb_frames'])==720
    assert all(v.get(k)=='bt709' for k in ('color_space','color_transfer','color_primaries')), 'missing BT.709 colour tags'
    assert (v['width'],v['height']) in ((3840,2160),(1920,1080),(1080,1350),(608,760),(960,540))
    if path.name.startswith('Harbour-LinkedIn-'):
        # Audit the upload copy and its matching thumbnail together.
        ratio=path.stem.rsplit('-',1)[1]
        size={'4x5':(1080,1350),'16x9':(1920,1080),'4K':(3840,2160)}[ratio]
        assert size==(v['width'],v['height'])
        assert 192000<=int(meta['format']['bit_rate'])<=30000000
        assert 75000<=path.stat().st_size<=5000000000
        thumbnail='Harbour-cover-16x9.png' if ratio=='4K' else 'Harbour-cover-'+ratio+'.jpg'
        with Image.open(path.with_name(thumbnail)) as cover:
            assert cover.size==size and cover.format==('PNG' if ratio=='4K' else 'JPEG')
            cover.load()
    assert a['codec_name']=='aac' and a['channels']==2 and int(a['sample_rate'])==48000
    assert abs(float(a['duration'])-30)<.001
    with path.open('rb') as f:
        while True:
            size,tag=struct.unpack('>I4s',f.read(8))
            if tag==b'moov':
                break
            assert size>=8 and tag!=b'mdat','streaming index missing'
            f.seek(size-8,1)
    packets=probe(path,'-select_streams','v','-show_entries','packet=pts_time')['packets']
    pts=sorted(float(p['pts_time']) for p in packets)
    assert np.allclose(pts,np.arange(720)/24,atol=.00001)
    cmd=['ffmpeg','-v','error','-xerror','-threads','4','-i',path,'-filter_threads','2']
    raw=sp.check_output(cmd+['-an','-vf','scale=192:108:flags=area,format=gray','-f','rawvideo','-'])
    frames=np.frombuffer(raw,'u1').reshape(720,108,192).astype('f')
    delta=np.abs(np.diff(frames,axis=0)).mean(axis=(1,2))
    brightness=frames.mean(axis=(1,2))
    assert brightness.min()>9 and brightness.max()<235
    assert np.all(delta>.035),'duplicate or near-frozen frame'
    offset=0
    for name,length in CUTS.items():
        if offset:
            assert delta[offset-1]>8,f'missing cut at {name}'
        offset+=length
    samples=sp.check_output(cmd+['-vn','-f','f32le','-'])
    sound=np.frombuffer(samples,'<f4').reshape(-1,2)
    assert 1440000<=len(sound)<1441024 and np.isfinite(sound).all()
    sound=sound[:1440000]
    level=loudness(sound)
    peak=20*np.log10(abs(resample_poly(sound,4,1,axis=0)).max())
    rms=np.sqrt((sound.reshape(300,4800,2)**2).mean(axis=(1,2)))
    assert np.all(rms[1:-6]>.001)
    assert -17<level<-12 and peak<-.5
    print(f'{path.name}  {v["width"]}x{v["height"]}  {len(pts)} frames  {level:.1f} LUFS  '
          f'{peak:.2f} dBTP  min frame change {delta.min():.3f}  luma {brightness.min():.1f}–{brightness.max():.1f}')


if __name__=='__main__':
    check_tracks()
    for arg in sys.argv[1:]:
        check(Path(arg))
