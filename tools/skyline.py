"""Generate the distant city directly from the packed, aligned blocks.

The low byte of flags holds surveyed storeys. Bits 8..11 locate the parent
160 m tile in its 480 m cell, bit 12 identifies low harbourfront massing and
bit 13 identifies a supporting podium. Every ring retains its source ID.
Point Y carries the number of skipped source edges since the last wall,
so the runtime can recover the street room address without a second pack.
"""
import argparse
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np
import shapely as sh

from geo import pack, record
from inspect_tile import all_tiles
from landmarks_catalog import SITES


def ring(g, detailed):
    # A rectangle around a Y-shaped housing block fills the spaces between
    # wings. Thin the original outline instead, stopping before a useful
    # setback would disappear. Do not square off a drum or triangular tower.
    target = 12 if detailed else 9
    tolerance = 2.0 if detailed else 3.05
    reduced = g.simplify(tolerance)
    while len(reduced.exterior.coords) > target + 1 and tolerance < 12:
        tolerance *= 1.4
        trial = g.simplify(tolerance)
        if abs(trial.area - g.area) > g.area * .14:
            break
        reduced = trial
    return np.asarray(reduced.exterior.coords)[:-1]


def source_edges(points, coords, counts):
    """Keep the original room address when simplification renumbers a wall.

    A retained segment uses its own source edge. A merged wall follows
    the source segment that covers most of its projected width. Zero
    means the next original edge and keeps long unchanged runs compact.
    """
    refs = np.zeros(len(coords), dtype=np.float32)
    if np.array_equal(points, coords):
        counts['exact'] += len(coords)
        return refs
    lookup = {tuple(p): j for j, p in enumerate(points)}
    indices = [lookup[tuple(c)] for c in coords]
    # The simplifier only removes vertices, preserving the ring winding.
    spans = [(b - a) % len(points) for a, b in zip(indices, indices[1:] + indices[:1])]
    assert all(spans) and sum(spans) == len(points), "ring changed winding or vertex order"
    previous = -1
    for j, start in enumerate(indices):
        source = start
        if spans[j] > 1:
            end = indices[(j + 1) % len(coords)]
            direction = points[end] - points[start]
            source = max(((start + k) % len(points) for k in range(spans[j])),
                         key=lambda k: (points[(k + 1) % len(points)] - points[k]) @ direction)
            counts['merged'] += 1
        else:
            counts['exact'] += 1
            if source != j:
                counts['reindexed'] += 1
        refs[j] = source - previous - 1
        previous = source
    return refs


def make(dest=Path('data')):
    tiles = defaultdict(bytearray)
    counts = Counter()
    models = {int(s.split('\t')[0]) for s in (dest / 'landmarks.txt').read_text().splitlines()}
    for key, features in all_tiles('blocks'):
        i, j = key
        origin = i % 3 + 3 * (j % 3)
        harbour = -18 <= i <= 33 and 6 <= j <= 29
        for kind, style, floors, idx, a, b, _, p, _ in features:
            if kind != 1:
                continue
            if idx in SITES:
                counts['sites'] += 1
                continue
            if idx in models:
                counts['models'] += 1
                continue
            h = b - a
            if h < 6 or h > 550:
                continue
            shore = harbour and a < 17
            support = style == 2 and h >= 9
            if h < 23.5 and not (shore or support):
                continue
            g = sh.Polygon(p[:, [0, 2]])
            if g.area < (60 if h >= 23.5 else 235 if shore else 900):
                continue
            if h < 23.5:
                counts['low'] += 1
            coords = ring(g, h > 100 or g.area > 1500)
            if len(coords) < 3:
                continue
            offset = source_edges(p[:, [0, 2]], coords, counts)
            pts = np.column_stack([coords[:, 0], offset, coords[:, 1]])
            flags = min(floors, 255) | origin << 8 | shore << 12 | support << 13
            tiles[i // 3, j // 3] += record(15, idx, pts, style, flags, a, b)
            counts['blocks'] += 1
            counts['points'] += len(pts)
    print(counts)
    pack(dest / 'skyline.hk', tiles)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=Path('data'))
    make(parser.parse_args().output)
