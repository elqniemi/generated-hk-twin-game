"""Decode and check the two film prints, stereo score and real-time walk.

This opt-in release test needs NumPy, FFmpeg and ffprobe. The films are not
source assets. Use --walk to test the separate gameplay recording instead.
"""
from argparse import ArgumentParser
from fractions import Fraction
import json
from pathlib import Path
import subprocess as sp
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))


def streams(path):
    out = sp.check_output(['ffprobe', '-v', 'error', '-show_streams', '-of', 'json', path])
    return json.loads(out)['streams']


def decode(path, *args):
    return sp.check_output(['ffmpeg', '-xerror', '-v', 'error', '-nostdin', '-threads', '3',
                            '-i', path, *args, '-'])


def audio(path, stream, seconds, codec):
    assert stream['codec_name'] == codec
    assert (int(stream['sample_rate']), stream['channels']) == (48000, 2)
    assert abs(float(stream.get('start_time', 0))) < .001
    assert abs(float(stream['duration'])-seconds) < .001
    samples = np.frombuffer(decode(path, '-map', '0:a:0', '-f', 'f32le'), '<f4').reshape(-1, 2)
    n = round(seconds*48000)
    # The final AAC access unit can carry trailing padding.
    assert n <= len(samples) < n+1024 and np.isfinite(samples).all()
    samples = samples[:n]
    peak = float(np.abs(samples).max())
    rms = np.sqrt(np.mean(np.square(samples, dtype='f8'), axis=0))
    assert .03 < peak < 1 and np.all(rms > .002)
    assert np.abs(samples[:, 0]-samples[:, 1]).mean() > 1e-4
    assert np.abs(samples[-48000:]).max() > .001
    print(f'  {n:,} stereo sample pairs, peak {peak:.3f}, RMS {20*np.log10(rms).round(3)} dBFS')
    return samples


def movie(path, size, fps, seconds):
    print(path, flush=True)
    video, sound = streams(path)
    n = round(seconds*fps)
    assert (video['codec_name'], video['pix_fmt']) == ('h264', 'yuv420p')
    assert (video['width'], video['height']) == size
    assert int(video['nb_frames']) == n and Fraction(video['avg_frame_rate']) == fps
    assert float(video['duration']) == seconds
    # AVC decode order can differ from display order. Inspect the complete
    # presentation sequence, including packet boundaries at every edit.
    packet_pts = sp.check_output(['ffprobe', '-v', 'error', '-select_streams', 'v:0',
                                  '-show_entries', 'packet=pts', '-of', 'csv=p=0', path])
    times = sorted(map(int, packet_pts.splitlines()))
    step = Fraction(1, fps)/Fraction(video['time_base'])
    assert len(times) == n and all(timestamp == i*step for i, timestamp in enumerate(times))
    pixels = decode(path, '-map', '0:v:0', '-vf', 'scale=160:90:flags=area,format=gray',
                    '-fps_mode', 'passthrough', '-f', 'rawvideo')
    luma = np.frombuffer(pixels, 'u1').reshape(n, 160*90)
    dark = np.where(luma.mean(axis=1) < 5)[0]
    # The short fades in and out. No unlit shots in the middle or the walk.
    assert not len(dark) or (fps == 24 and np.all((dark < fps) | (dark >= n-fps))), dark
    difference = np.abs(np.diff(luma.astype('i2'), axis=0)).mean(axis=1)
    moving = np.flatnonzero(difference > .10)
    longest = np.diff(np.r_[-1, moving, n-1]).max()-1
    assert longest < fps//2, longest
    print(f'  {n:,} frames, {len(dark)} dark, longest still run {longest}')
    return luma, audio(path, sound, seconds, 'aac')


def verify(directory, walk):
    if walk:
        from harbour_walk import SHOTS
        assert sum(shot.seconds for shot in SHOTS) == 51.5
        movie(directory/'Harbour-Walk.mp4', (1920, 1080), 30, 51.5)
        return
    from one_frame import edit
    assert sum(shot.count for shot in edit()) == 2880
    score = directory/'One-Frame-Ahead-Score.flac'
    print(score)
    track, = streams(score)
    score_pcm = audio(score, track, 120, 'flac')
    prints = [movie(directory/f'One-Frame-Ahead{suffix}.mp4', (1280, 720), 24, 120)
              for suffix in ('', '-Lite')]
    (primary, mix), (compact, second) = prints
    # Both deliverables must contain precisely the same cut and mix.
    error = np.abs(primary.astype('i2')-compact).mean(axis=1)
    assert error.max() < 5, (error.argmax(), error.max())
    assert np.sqrt(np.mean((mix-second)**2)) < .018
    assert np.sqrt(np.mean((mix-score_pcm)**2)) > .005
    print(f'  maximum frame mean luma difference {error.max():.2f}/255')


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('directory', nargs='?', type=Path, default=ROOT/'dist')
    parser.add_argument('--walk', action='store_true')
    args = parser.parse_args()
    verify(args.directory, args.walk)
