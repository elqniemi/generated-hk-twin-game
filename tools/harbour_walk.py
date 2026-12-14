"""Record an in-engine walk from Mong Kok to Victoria Harbour and Ozone.

Run with xvfb-run -a on a headless Linux machine. The --proof option draws
only a few sample frames per shot but simulates every input at 120 Hz.
Full recording uses the native renderer and its 48 kHz stereo mix throughout.
"""
from argparse import ArgumentParser
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

import film


@dataclass(frozen=True)
class Shot:
    name: str
    seconds: float
    start: str
    # Forward movement in seconds. Negative end for a stationary view.
    walk: tuple = (0, -1)
    # Start, end, change in yaw and pitch, in radians.
    moves: tuple = ()

    def pose(self, t):
        yaw = pitch = 0
        for start, end, pan, tilt in self.moves:
            x = max(0., min(1., (t-start)/(end-start)))
            frame = x*x*x*(10+x*(6*x-15))
            yaw += pan*frame
            pitch += tilt*frame
        return yaw, pitch

    def track(self, fps):
        for frame in range(round(fps*self.seconds)):
            t = frame/fps
            before, after = self.pose(t-1/fps), self.pose(t)
            forward = int(self.walk[0] <= t < self.walk[1])
            yield f"{forward} 0 0 {after[0]-before[0]:.10f} {after[1]-before[1]:.10f} -\n"


SHOTS = (
    Shot("street", 5, "--place mong-kok --weather 5 --bodycam --walk", (0, 5),
         ((0, 2.4, .064, .06), (2.1, 5.3, -.213, -.21))),
    Shot("shop", 8.5, "--place seven --weather 5 --walk --bodycam", (.37, 5.96),
         ((.4, 3.8, 0, -.192), (5.75, 7.85, -1.46, 0),
          (5.5, 7.1, 0, -.10), (6.6, 8.35, 0, .174))),
    Shot("stairs", 4, "--ground 4293.8 4148.2 1.57 .1 --weather 1 --walk --bodycam", (0, 4),
         ((-.25, 1.85, 0, -.49), (1.84, 4.46, 0, .45))),
    Shot("mid-levels", 5.5, "--ground -1355.095 4300.315 -1.867 .132 --escalator up --weather 5 "
         "--walk --bodycam", (0, 1.23),
         ((-.06, 1.4, 0, -.497), (1.4, 4.65, 0, .655), (3.3, 5.73, .134, .028))),
    Shot("pier", 4, "--ground -377.4 3577.28 -.031 -.084 --time 17 --weather 0 --walk --bodycam",
         (0, 4), ((0, 1.7, 0, -.084), (1.71, 4.4, .08, .206))),
    Shot("harbour", 5, "--at 842 13.7 3086 -2.972 .114 --weather 0 --fov 49 --drone",
         moves=((-1.4, 6.4, .417, -.052),)),
    Shot("deck", 5.5, "--surface ferry-star-1 --surface-ride --surface-time 229 --weather 0 --bodycam --walk",
         (.2, 5.5), ((.96, 2.2, -1.19159, .037), (3.67, 5.76, .073, -.04))),
    Shot("wake", 4.5, "--surface ferry-star-1 --surface-ride --surface-time 235 --car-view 2 "
         "--yaw -.864 --pitch -.322 --weather 0 --fov 58",
         moves=((-1.65, 6.3, .5, .108),)),
    Shot("lounge", 4, "--place ozone --walk --bodycam", (.12, 3.56),
         ((.07, 2.39, -.16, .131), (2.26, 4.28, .96, -.238))),
    Shot("terrace", 5.5, "--at -445.62 490 1765.25 -3.417 -.191 --weather 0 --fov 48",
         moves=((-1.63, 6.6, .59, .039),)),
)


def sample(shot, binary, track, output, fps):
    here = output/shot.name
    here.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        cmd = [binary, '--no-hud', '--quality', '3', '--film', track, Path(tmp)/'sound.f32',
               '--film-fps', str(fps), '--film-trace', '--film-stride', str(fps//2),
               '--size', '800', '450', *shlex.split(shot.start)]
        with subprocess.Popen(cmd, cwd=film.ROOT, stdout=subprocess.PIPE) as run:
            try:
                subprocess.run([film.encoder(), '-loglevel', 'error', '-nostdin', '-y',
                                '-f', 'rawvideo', '-pix_fmt', 'rgba', '-video_size', '800x450',
                                '-i', 'pipe:0', '-vf', 'vflip', '-threads', '2', here/'%03d.png'],
                               stdin=run.stdout, check=True)
            finally:
                run.stdout.close()
            if run.wait():
                raise SystemExit(f'Error recording {shot.name}')


def encode(clips, output):
    # Short audio ramps at the picture cuts prevent transients between
    # unrelated locations. Every video frame comes directly from the game.
    args = [film.encoder(), '-y', '-nostdin', '-loglevel', 'error']
    filters, streams = [], []
    for i, (movie, seconds) in enumerate(clips):
        args.extend(('-i', movie))
        filters.append(f'[{i}:a]afade=in:d=0.07,afade=out:st={seconds-.09}:d=0.09[a{i}]')
        streams.append(f'[{i}:v][a{i}]')
    filters.append(''.join(streams)+f'concat=n={len(clips)}:v=1:a=1[v][audio]')
    args.extend(['-filter_complex', ';'.join(filters), '-map', '[v]', '-map', '[audio]',
                 '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709',
                 '-threads', '5', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-preset', 'medium',
                 '-crf', '16', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart',
                 '-metadata', 'title=Harbour 香港 · Mong Kok to Victoria Harbour', output])
    subprocess.run(args, check=True)


def digest(paths):
    stamp = sha256()
    for path in paths:
        stamp.update(path.name.encode())
        with path.open('rb') as data:
            for chunk in iter(lambda: data.read(1024 * 1024), b''):
                stamp.update(chunk)
    return stamp


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=film.ROOT/'build/harbour')
    parser.add_argument('--fps', type=int, choices=(24, 30, 60), default=30)
    parser.add_argument('--size', type=int, nargs=2, default=(1920, 1080))
    parser.add_argument('--clips', type=Path,
                        help='Keep lossless intermediates here and resume matching takes after interruption')
    parser.add_argument('--proof', action='store_true', help='Sample each shot into an output directory')
    parser.add_argument('--only', type=str, choices=[s.name for s in SHOTS], action='append')
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    output = args.output.resolve()
    output.parent.mkdir(exist_ok=True, parents=True)
    if args.clips and not args.proof:
        args.clips.mkdir(exist_ok=True, parents=True)
        world = sorted(p for p in (film.ROOT/'data').rglob('*') if p.is_file())
        inputs = digest([args.binary, Path(film.__file__), *world])
    with tempfile.TemporaryDirectory(dir=output.parent, prefix='.walk-') as tmp:
        clips = []
        for shot in SHOTS:
            if args.only and shot.name not in args.only:
                continue
            print(f'Rendering {shot.name} · {shot.seconds:g} s', flush=True)
            track = Path(tmp)/(shot.name+'.txt')
            track.write_text(''.join(shot.track(args.fps)), encoding='ascii')
            if args.proof:
                sample(shot, args.binary.resolve(), track, output, args.fps)
                continue
            movie = Path(tmp)/(shot.name+'.mp4')
            if args.clips:
                key = inputs.copy()
                key.update(repr((shot.start, tuple(args.size), args.fps)).encode())
                key.update(track.read_bytes())
                movie = args.clips/(shot.name+'-'+key.hexdigest()[:16]+'.mp4')
                stamp = movie.with_suffix('.sha256')
                if movie.is_file() and stamp.is_file() and digest([movie]).hexdigest() == stamp.read_text():
                    print(f'Reusing {movie}', flush=True)
                    clips.append((movie, shot.seconds))
                    continue
            subprocess.run([sys.executable, Path(film.__file__).resolve(), '--intermediate', '--trace',
                            '--binary', args.binary.resolve(), '--size', *map(str, args.size),
                            '--fps', str(args.fps), '--track', track, movie, '--', '--quality', '3',
                            *shlex.split(shot.start)], check=True)
            if args.clips:
                stamp.write_text(digest([movie]).hexdigest())
            clips.append((movie, shot.seconds))
        if clips:
            encode(clips, Path(tmp)/'walk.mp4')
            (Path(tmp)/'walk.mp4').replace(output)


if __name__ == '__main__':
    main()
