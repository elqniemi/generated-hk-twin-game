"""One Frame Ahead. Shoot 120 seconds of the simulated city at 24 fps.

Build a native executable with -DHARBOUR_FILM_MASTER=ON. Run 'plates'
before recording the inserts, 'proof' to sample the exact track, 'shoot'
to expose full frames. 'finish' adds the score and photographic treatment.
All temporary takes, depth and sound are outside the game distribution.
Use tools/film_stock.py to compress or restore the editable takes losslessly.
"""
from argparse import ArgumentParser
from hashlib import sha256
import json
import os
from pathlib import Path
import shlex
import subprocess as sp
import time

import cv2
import numpy as np
import film_stock
from showcase import Scene, flight, RATE, ROOT

OUT = ROOT / 'raw/one-frame'
FILM = ROOT / 'dist/One-Frame-Ahead.mp4'
BINARY = ROOT / 'build-real-film/harbour'
SEVEN = '--place seven --enter --time 2.71 --weather 5'
DECK = '--surface ferry-star-1 --surface-ride --surface-time 229 --weather 5'
ESC = '--ground -1355.095 4300.315 -1.867 .132 --escalator up --weather 5 --fov 76 --time 2'
PIER = '--ground -343.4012 3656.0453 .39318 .207 --weather 5 --fov 42 --time 4732.5'
STAR = '--surface ferry-star-1 --surface-ride --surface-time 235 --car-view 2 --yaw -.864 --pitch -.322 --weather 5 --fov 47'
PLATES = dict(flight=ESC, clock=PIER, ferry=STAR, last=DECK)
GLASS = {'minibus', 'nathan', 'tram', 'island'}
ACTING = {'register', 'notice', 'crossing', 'portrait', 'reverse', 'strip', 'proof'}


def ride(name, line, departure, yaw, pitch, keys):
    return Scene(name, keys[-1][0], f'--surface {line} --surface-ride --surface-time {departure} '
                 f'--car-view {0 if name == "nathan" else 1} --yaw {yaw} --pitch {pitch} --weather 5', keys)


def edit():
    # The cuts on the three images begin at the exact lens, boat pose and
    # position of the physical prints. The return to the first window on
    # the ferry uses an empty seat in the actual ship's lower gallery.
    return [
        ride('minibus', 'gmb-27m-1', 14.5, -.945, -.015,
             [(0, 0, 0, 48), (2.65, -.095, -.065, 49), (5, .198, .083, 53)]),
        Scene('windows', 4, '--place seven --weather 5 --walk --time 38.2',
              [(0, .13, .1, 47), (1.75, .018, -.067, 55), (4, -.288, -.206, 57)],
              [(0, 4, .67, .1, '')]),
        Scene('register', 5, SEVEN),
        Scene('strip', 6, SEVEN),
        Scene('notice', 3, SEVEN),
        Scene('crossing', 5, '--place seven --weather 5 --time 38.2'),
        flight('tail', 5, [(0, 549.78, 3.78, -104.04, 3.012, -.121, 41),
                           (2.66, 549.67, 4.12, -107.83, 2.995, .033, 47),
                           (4.39, 549.31, 4.77, -110.27, 2.952, .144, 52),
                           (5, 549.11, 4.9, -111., 2.63, .21, 54)], '--time 66.98'),
        ride('nathan', 'bus-2-2', 450, -.258, -.119,
             [(0, 0, 0, 49), (2.36, .12, .028, 48),
              (5.4, .221, .103, 44), (7, .163, .166, 42)]),
        Scene('rail', 3, '--station MOK --line TWL --platform 2 --ride 3 --yaw 1.24 --weather 5',
              [(0, 0, .21, 41), (1.9, -.31, .092, 44), (3, -.762, -.012, 51)]),
        ride('tram', 'tram-kt-skw-1', 625, -.465, -.115,
             [(0, 0, 0, 51), (3, -.433, .024, 48), (5, -.818, .073, 52), (6, -.834, .138, 50)]),
        Scene('flight', 7, ESC+' --walk',
              [(0, 0, 0, 76), (.64, 0, 0, 76), (2.3, .021, -.412, 67),
               (5.03, .028, .129, 58), (7, .134, .223, 57)], [(.56, 1.78, 1, 0, '')]),
        ride('island', 'bus-5b-1', 714, -1.158, -.151,
             [(0, 0, 0, 49), (2.2, -.096, .075, 47), (5, .28, .04, 51), (7, .707, .12, 57)]),
        Scene('clock', 6, PIER+' --walk', [(0, 0, 0, 42), (.62, 0, 0, 42),
              (3, .012, .061, 39), (6, -.012, .234, 35)], [(.64, 2.36, .34, -.22, '')]),
        flight('hands', 5, [(0, -331.32, 21.41, 3625.72, .454, .19, 40),
                            (1.78, -330.69, 21.982, 3625.72, .377, .197, 37),
                            (3, -329.87, 22.69, 3624.9, .3, .157, 36)], '--time 4738.5'),
        Scene('gate', 4, '--ground -377.4 3577.28 -.031 -.084 --time 4778.5 --weather 5 --walk',
              [(0, 0, .05, 54), (1.75, -.061, -.122, 59), (4, .073, .208, 54)],
              [(0, 4, 1, 0, '')]),
        flight('near', 5, [(0, 374, 11., 2916, -2.71, .076, 40),
                            (2, 347, 11.74, 2930, -2.761, .06, 41),
                            (4, 310, 12.26, 2949, -2.879, .029, 42)], '--time 230'),
        Scene('ferry', 6, STAR, [(0, 0, 0, 47), (.7, 0, 0, 47), (3.4, .207, .047, 49),
                                 (6, .519, .147, 53)]),
        Scene('aisle', 5, DECK+' --walk', [(0, 0, 0, 55), (.9, .025, 0, 54),
              (2.16, -1.186, .047, 59), (5, -1.135, -.021, 54)], [(.2, 5, 1, 0, '')]),
        Scene('portrait', 6, DECK),
        Scene('window', 4, DECK+' --car-view 1 --yaw 2.23 --pitch -.015',
              [(0, 0, 0, 42), (1.7, .161, -.041, 41), (4, .5, -.154, 43)]),
        Scene('proof', 7, DECK),
        Scene('reverse', 7, DECK),
        Scene('wake', 5, DECK+' --car-view 2 --yaw -.295 --pitch -.143',
              [(0, 0, 0, 39), (2, .156, -.038, 47), (5, .247, -.11, 55)]),
    ]


def frame_indices(count, step):
    return sorted(set(range(0, count, step)) | {count-1})


def plates(dest, names, binary):
    dest.mkdir(exist_ok=True, parents=True)
    for name in names:
        tmp = dest/f'{name}-pending.png'
        size = ('1920', '1080') if name=='last' else ('1280','720')
        args = [binary, '--size', *size, '--quality', '3', '--samples', '6',
                '--mute', '--no-hud', *shlex.split(PLATES[name]), '--capture', tmp]
        env = dict(os.environ, HARBOUR_TAKE='portrait' if name == 'last' else '')
        sp.run(args, cwd=ROOT, env=env, check=True)
        tmp.replace(dest/(name+'.png'))


def shoot(dest, binary, scene, proof=False, force=False):
    name = scene.name
    folder = dest/name
    folder.mkdir(exist_ok=True, parents=True)
    def path(ext):
        return folder / ('take.'+ext)
    w, h = (768, 432) if proof else (1280, 720)
    stride = max(1, round(scene.count/5)) if proof else 1
    indices = frame_indices(scene.count, stride)
    n = len(indices)
    sizes = dict(rgba=n*w*h*4, z=n*(1+w*h)*4, pcm=n*(48000//RATE)*2*4)
    if name in GLASS:
        sizes['rays'] = 60*n
    track = scene.inputs()
    shutter = 265 if name in GLASS or name in ('tail', 'rail', 'gate') else 186
    args = [*scene.options(), '--shutter', str(shutter), '--softness', '9']
    # Select one or several takes for pick-ups. Never silently accept a
    # partial file, or re-expose unrelated negatives when changing a lens.
    sig = sha256((track+repr((w, h, stride, RATE, args, name))).encode()).hexdigest()
    def complete(archived=False):
        return all(path(ext).is_file() and path(ext).stat().st_size == size for ext, size in sizes.items()
                   if not archived or ext not in ('rgba','z'))
    if not force and path('json').is_file():
        meta = json.loads(path('json').read_text())
        if (meta['sig'] == sig and (meta['width'],meta['height'],meta['indices']) == (w,h,indices)
                and complete(archived=True) and film_stock.complete(folder,meta)):
            print('Kept', name, flush=True)
            return
    path('json').unlink(missing_ok=True)
    path('track').write_text(track)
    cmd = [binary, '--size', str(w), str(h), '--quality', '3', '--no-hud', '--film',
           path('track'), path('pcm'), '--film-fps', str(RATE), '--film-trace',
           '--film-stride', str(stride), *args]
    env = dict(os.environ, HARBOUR_FILM_DEPTH=str(path('z')), HARBOUR_TAKE=name)
    if name in GLASS:
        env['HARBOUR_FILM_PANES'] = str(path('rays'))
    start = time.monotonic()
    print(time.strftime('%H:%M:%S'), name, n, 'frames', flush=True)
    with path('rgba').open('wb') as fp, path('log').open('w') as log:
        proc = sp.run(cmd, stdout=fp, stderr=log, cwd=ROOT, env=env)
    if proc.returncode or not complete() or 'GL 0,' not in path('log').read_text():
        raise RuntimeError(f'{name} failed ({proc.returncode})\n'+path('log').read_text()[-1100:])
    if proof:
        for i, rgb in zip(indices, np.memmap(path('rgba'), 'u1', 'r', shape=(n,h,w,4))):
            assert cv2.imwrite(str(folder/f'{i:03}.png'), rgb[::-1,:,2::-1])
    path('json').write_text(json.dumps(dict(width=w, height=h, indices=indices, sig=sig,
                            args=args, binary=sha256(binary.read_bytes()).hexdigest())))
    print(f'{name} exposed in {time.monotonic()-start:.1f} s', flush=True)


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('stage', choices=['plates', 'proof', 'shoot', 'finish', 'compact', 'list'])
    parser.add_argument('only', nargs='*')
    parser.add_argument('--binary', type=Path, default=BINARY)
    parser.add_argument('--out', type=Path, default=OUT)
    parser.add_argument('--movie', type=Path)
    parser.add_argument('--workers', type=int, default=4)
    parser.add_argument('--force', action='store_true')
    a = parser.parse_args()
    timeline = edit()
    shots = {s.name:s for s in timeline}
    assert len(shots)==len(timeline) and sum(s.count for s in timeline)==120*RATE
    dest = a.out.resolve()
    binary = a.binary.resolve()
    if a.stage == 'plates':
        plates(dest/'plates', a.only or list(PLATES), binary)
    elif a.stage == 'finish':
        from one_frame_lab import develop
        develop(timeline, dest/'shoot', (a.movie or FILM).resolve(), a.workers, a.force)
    elif a.stage == 'compact':
        from one_frame_lab import print_movie
        out = a.movie or FILM.with_name(FILM.stem+'-Lite.mp4')
        print_movie(timeline, dest/'graded', dest/'score.wav', out.resolve(), compact=True)
    else:
        pos = 0
        for scene in timeline:
            if a.stage=='list':
                print(f'{pos/RATE:5.1f}  {scene.name:<12} {len(scene.inputs().splitlines())}')
            pos += scene.count
        if a.stage != 'list':
            for name in a.only or shots:
                shoot(dest/a.stage, binary, shots[name], a.stage=='proof', a.force)


if __name__ == '__main__':
    main()
