"""Replay the route guide with the native player's controls and real street tiles.

Run under Xvfb on headless Linux. The binary can also be the portable Play
launcher. By default Fast and Ultra must agree to within 3 cm at every sample.

    xvfb-run -a python3 tests/scene_walks.py build/harbour
    xvfb-run -a python3 tests/scene_walks.py build/harbour --quality 0 --quality 2 --quality 3
"""
from argparse import ArgumentParser
import math
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
FPS = 30


def aisle(seconds):
    # Allow time for the entrance to close before backing out again.
    return [(1, seconds), (0, 1.3), (-1, seconds), (0, .7)]


# Scene, real controls (forward, seconds), minimum forward distance and
# the expected range of vertical travel between the start and end.
ROUTES = {
    'street': ([(1, 8)], 30, (-1, 1)),
    'uphill': ([(1, 29)], 46, (6.4, 7.3)),
    'lane': ([(1, 9)], 14, (-.5, .5)),
    'seven': (aisle(5.3), 8, (-.08, .08)),
    'grocery': (aisle(5.3), 8, (-.08, .08)),
    'shop': (aisle(4.5), 7, (-.08, .08)),
    'steps': ([(1, 5)], 7.5, (.95, 1.45)),
    'gate': ([(1, 4.4)], 6.7, (-.45, .05)),
    'kowloon': ([(1, 4.4)], 6.7, (-.3, .3)),
    # Pass the comb, then stand still. The last part of the 19E test is
    # spent at the upper landing, after the steps have released the player.
    'flight': ([(1, 1.23), (0, 76)], 34.5, (13.3, 14)),
    'market': ([(1, 2.7), (0, 9)], 10, (.85, 1.4)),
    'descent': ([(1, 1.8), (0, 7)], 6.3, (-.75, -.25)),
}


def walk(binary, name, quality):
    controls, reach, (low, high) = ROUTES[name]
    label = f'{name} quality {quality}'
    with tempfile.TemporaryDirectory() as work:
        track = Path(work)/'input'
        frames = ['0 0 0 0 0 -']
        for direction, seconds in controls:
            frames.extend([f'{direction} 0 0 0 0 -']*round(seconds*FPS))
        track.write_text('\n'.join(frames)+'\n')
        # Render only the first, last and alternate seconds. Every 120 Hz
        # integration step and each complete second of trace is preserved.
        cmd = [binary, '--scene', name, '--quality', str(quality), '--mute',
               '--no-hud', '--size', '800', '450', '--film', track, Path(work)/'pcm',
               '--film-fps', str(FPS), '--film-stride', str(2*FPS), '--film-trace']
        result = subprocess.run(cmd, cwd=ROOT, stdout=subprocess.DEVNULL,
                                stderr=subprocess.PIPE, text=True)
    if result.returncode or ' GL 0,' not in result.stderr:
        raise RuntimeError(f'{label}\n{result.stderr}')
    rows = [list(map(float, s.split()[1:])) for s in result.stderr.splitlines() if s.startswith('trace ')]
    expected = sorted(set(range(0, len(frames), FPS)) | {len(frames)-1})
    assert [r[0] for r in rows] == expected, label
    xyz = [r[1:4] for r in rows]
    x, y, z = xyz[0]
    yaw = rows[0][4]
    progress = [(a-x)*math.sin(yaw)-(c-z)*math.cos(yaw) for a, _, c in xyz]
    rise = xyz[-1][1]-y
    assert max(progress) > reach and low < rise < high, (label, progress, rise)
    if name in ('seven', 'grocery', 'shop'):
        assert math.dist(xyz[0], xyz[-1]) < .08, (label, 'missed return through glass')
    elif name in ('flight', 'market', 'descent'):
        assert rows[-1][6] == -3 and progress[-1]-progress[3] > 2.6, (label, 'stationary belt')
        if name == 'flight':
            assert math.dist(xyz[-5], xyz[-1]) < .02, (label, 'did not release on landing')
    else:
        pace = 3.4 if name == 'street' else 1.4
        for i in range(1, len(rows)):
            dt = (rows[i][0]-rows[i-1][0])/FPS
            assert pace*dt < progress[i]-progress[i-1] < (pace+.55)*dt, (label, i)
    print(f'{label}   {max(progress):.2f} m forward   {rise:+.2f} m elevation', flush=True)
    return xyz


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('--quality', type=int, choices=range(4), action='append')
    parser.add_argument('--scene', choices=ROUTES, action='append')
    args = parser.parse_args()
    for name in args.scene or ROUTES:
        baseline = None
        for quality in args.quality or [0, 3]:
            trajectory = walk(args.binary.resolve(), name, quality)
            if baseline is None:
                baseline = trajectory
            assert all(math.dist(a, b) < .03 for a, b in zip(baseline, trajectory)), (name, quality)
