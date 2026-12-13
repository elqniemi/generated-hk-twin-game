"""Walk production venue interiors under one renderer, with deterministic inputs.

xvfb-run -a .venv/bin/python tests/venues_walk.py build/harbour
"""
import argparse
import hashlib
import math
import os
from pathlib import Path
import re
import subprocess
import tempfile

# Street approach x, z, yaw, simulation level. These include the busiest
# market basement and a level with an observed bilingual retail frontage.
SITES = {
    'peak': (-1463.8387, 5321.7822, -2.8034, 1),
    'market': (-636.5641, -2106.2832, -.8764, -1),
    'eslite': (2003.7686, 4321.0811, -2.1810, 9),
    'peiho': (-404.9780, -1169.4393, 2.2659, 0),
    'cos': (6015.6211, 900.5557, -.6912, 0),
    'gallery': (-263.7729, 4018.8474, -2.8594, 1),
    'youth': (7411.0186, 6184.6196, 1.6820, -1),
    'salisbury': (642.1985, 2647.2385, 1.4979, 0),
    'mostown': (6925.1143, -11689.7383, 2.8404, 2),
}


def capture(exe, directory, site, seed):
    x, z, yaw, floor = SITES[site]
    image = directory / f'{site}-{seed}.png'
    args = [exe, '--mute', '--no-hud', '--quality', '0', '--size', '1280', '720',
            '--time', '2', '--weather', '1', '--ground', str(x), str(z), str(yaw), '0',
            '--floor', str(floor), '--seed', str(seed), '--benchmark-walk', '55', '--capture', image]
    image.unlink(missing_ok=True)
    proc = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                          env={**os.environ, 'SDL_AUDIODRIVER': 'dummy'}, timeout=120)
    log = proc.stdout
    if proc.returncode or ' GL 0,' not in log or not image.exists():
        raise RuntimeError(log)
    def position(prefix):
        match = re.search(r'^' + prefix + r' ([-.0-9]+) ([-.0-9]+) ([-.0-9]+)', log, flags=re.MULTILINE)
        if not match:
            raise RuntimeError(log)
        return tuple(map(float, match.groups()))
    start, end = position('Player'), position('Final position')
    if math.dist(start, end) < .25 or abs(start[1]-end[1]) > .01:
        raise AssertionError(f'No clear walk on {site} floor {floor}\n{log}')
    digest = hashlib.sha256(image.read_bytes()).hexdigest()
    print(site, seed, f'{math.dist(start, end):.2f} m', digest[:16], log.splitlines()[-1], flush=True)
    return digest


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    args = parser.parse_args()
    exe = args.binary.resolve()
    with tempfile.TemporaryDirectory(prefix='venues-walk-') as folder:
        root = Path(folder)
        for site in SITES:
            if site != 'mostown':
                capture(exe, root, site, 852)
        first = capture(exe, root, 'mostown', 852)
        if first != capture(exe, root, 'mostown', 852):
            raise AssertionError('The same walk changed on a repeated seed')
        if first == capture(exe, root, 'mostown', 853):
            raise AssertionError('No seed-dependent detail in the walked view')
