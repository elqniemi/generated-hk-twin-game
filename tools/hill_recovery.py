"""Recover isolated artificial cliffs near measured hillside paths.

The optional GIS step writes sparse, checked control vertices for the native
grade fitter. It never writes the original terrain or contours. Run in the
source tree after baking the road ties and updating the terrain surveys.
"""

from pathlib import Path
import pickle
import struct
import zlib

import cv2
import numpy as np
from scipy.spatial import cKDTree

from inspect_tile import all_tiles, decode


# The paired footbridges and the level walk between them belong to the
# Shek O catchwater. Both landings connect to measured outdoor footways.
SPANS = {290009676, 290009678}
CONTOUR = {290000116, 290009677, 290000115}
# 3DPN levels on the steep descent are independent of the OSM plan.
# At the upper bend the 5 m terrain sample lands on the bank above it.
DESCENT = {270009494, 270009495, 270014463}
# The bases of these three small buildings on the Violet Hill approach,
# the adjoining stairs and the two terrain surveys all agree. The previous
# road envelope lowered the ground under them by about forty metres.
HILLTOP = {1103139075, 1103139087, 1103139091}
ORIGIN = np.array([7000, 5600])


def tiles(name):
    with open(f'data/{name}.hk', 'rb') as f:
        n, = struct.unpack('<I', f.read(4))
        for x, z, offset, size, _ in struct.iter_unpack('<hhIII', f.read(16*n)):
            f.seek(offset)
            yield (x, z), zlib.decompress(f.read(size))


def line(mask, p):
    cv2.polylines(mask, [np.rint(p*.2 + ORIGIN).astype('i4')], False, 1)


def dilate(mask, radius):
    return cv2.dilate(mask, np.ones((2*radius+1, 2*radius+1), 'u1'))


def bridge_seats(p, seats):
    # Rebuild the four controls at each end from the landing plane. Keep
    # the 197 mm pavement allowance used by walkway::Network::resolve.
    a, b = p[[0, -1]]
    axis = (b-a)[::2]
    for end in (a, b):
        corner = np.floor(end[::2]/5).astype(int)
        for offset in ((0, 0), (1, 0), (0, 1), (1, 1)):
            q = corner + offset
            t = np.dot(q*5-a[::2], axis)/np.dot(axis, axis)
            seats[tuple(q + ORIGIN)] = a[1]-.197 + (b[1]-a[1])*t


def coverage(model):
    keep = np.zeros(model.shape, 'u1')
    trail = np.zeros_like(keep)
    occupied = np.zeros_like(keep)
    # Use only the original signed 5 m road layer. Re-running after a
    # hillside bake therefore yields exactly the same controls.
    for (x, z), raw in tiles('grade'):
        if abs(x) > 350:
            continue
        i, j = np.array([x, z])*32 + ORIGIN
        if i < 0 or j < 0 or i+32 > model.shape[1] or j+32 > model.shape[0]:
            continue
        keep[j:j+32, i:i+32] |= np.frombuffer(raw, 'i1').reshape(32, 32) != 0

    seats = {}
    for _, features in all_tiles('structures'):
        for _, _, _, uid, _, _, _, p, _ in features:
            if uid in SPANS:
                bridge_seats(p, seats)
            else:
                line(keep, p[:, ::2])
    if len(seats) != 12:
        raise ValueError('Missing Shek O bridge controls')
    for x, z in seats:
        if not keep[z, x]:
            raise ValueError('Shek O landing is no longer pinned')
        keep[z, x] = 0

    keep |= np.load('raw/roadmask.npy', mmap_mode='r')
    for _, _, _, p in pickle.loads(Path('raw/rails.pickle').read_bytes()):
        line(keep, p)
    for _, features in all_tiles('blocks'):
        for kind, _, _, uid, base, _, _, p, _ in features:
            if kind != 1:
                line(keep, p[:, ::2])
            elif uid in HILLTOP:
                if not 280 < base < 284:
                    raise ValueError('Changed hilltop building datum')
            elif len(p):
                poly = np.rint(p[:, ::2]*.2 + ORIGIN).astype('i4')
                cv2.fillPoly(occupied, [poly], 1)

    ways, lugard = set(), set()
    for (x, z), raw in tiles('nature'):
        if (x, z) == (-32768, -32768):
            for uid, kind in struct.iter_unpack('<IB', raw):
                ways.add(uid)
                if kind == 3:
                    lugard.add(uid)
        elif (x, z) == (-32768, -32763):
            n = len(raw)//5
            ids = np.frombuffer(raw, '<u4', n)
            ways.update(int(i) for i, t in zip(ids, raw[n*4:]) if t >> 4)
        elif x != -32768:
            for _, kind, _, _, _, _, _, p, _ in decode(raw[33*33:]):
                if kind == 1:
                    line(trail, p[:, ::2])
    for uid, kind, flags, _, _, p in pickle.loads(Path('raw/roads.pickle').read_bytes()):
        if uid in lugard or (kind <= 6 and flags & 96):
            line(keep, p)
        elif 7 <= kind <= 8 and uid in ways and not flags & 96:
            line(trail, p)
    return dilate(keep, 3) | dilate(occupied, 2), trail, seats


def damaged(model, bare, dtm, keep, trail):
    # A bad level alone can indicate a real change since the older DTM.
    # Require both sources to disagree with it in the same direction,
    # and a local break absent from the newer bare-earth survey.
    visits, focus = dilate(trail, 10), dilate(trail, 2)
    candidates, active = np.zeros_like(keep), np.zeros_like(keep)
    for i in range(0, len(model), 128):
        j = slice(i, i+128)
        h, b, d = model[j], bare[j], dtm[j]
        free = ((visits[j] != 0) & (keep[j] == 0) & (np.minimum(np.minimum(h, b), d) > 7)
                & (np.maximum(h, b) < 645))
        diff = abs(b-h)
        candidates[j] = free & (diff > 2.65) & (abs(d-b) < 9)
        active[j] = free & (diff > 6.5) & (abs(d-b) < 4.5) & (abs(d-h) > 6.5) & (focus[j] != 0)
    z, x = np.nonzero(active)
    gap = np.zeros_like(z, dtype='f4')
    for i, j in ((0, 1), (0, -1), (-1, 0), (1, 0)):
        gap = np.maximum(gap, abs((model[z+i, x+j]-model[z, x]) - (bare[z+i, x+j]-bare[z, x])))
    active[z[gap < 4], x[gap < 4]] = 0
    # Complete each damaged patch including its hillside shoulder.
    for _ in range(60):
        update = dilate(active, 1) & candidates
        if np.array_equal(update, active):
            break
        active = update
    return active


def catchwater(active, keep, seats):
    samples = []
    for _, features in all_tiles('paths'):
        for _, _, _, uid, _, _, _, p, _ in features:
            if uid not in CONTOUR and uid not in SPANS and uid not in DESCENT:
                continue
            if uid in SPANS:
                p = p[[0, -1]]
            for a, b in zip(p, p[1:]):
                n = int(np.ceil(np.linalg.norm((a-b)[::2])*4))
                if n:
                    samples.extend(np.linspace(a, b, n+1))
    # Carry the contour profile across a broken transition into the cut.
    # Include the neighbouring vertex where a 5 m triangle straddles it.
    points = np.array(samples)
    z, x = np.nonzero(dilate(active, 1) & (keep == 0))
    distance, index = cKDTree(points[:, ::2]).query((np.stack((x, z), 1)-ORIGIN)*5)
    near = distance < 6.2
    pos = z[near], x[near]
    active[pos] = 1
    t = np.clip((6.2-distance[near])/3.5, 0, 1)
    for i, j in seats:
        if keep[j, i] or not active[j, i]:
            raise ValueError('Conflicting Shek O bridge approach')
    return pos, t*t*(3-2*t), points[index[near], 1]-.16


def repair(model, bare, active, keep, seats):
    profile, weight, level = catchwater(active, keep, seats)
    z, x = np.nonzero(active)
    original = model[z, x]
    d = original-bare[z, x]
    t = np.clip((abs(d)-2.65)/3.45, 0, 1)
    corrected = np.array(model)
    corrected[z, x] -= d*t*t*(3-2*t)
    corrected[profile] += weight*(level-corrected[profile])
    # Feather the uphill side where one control at an abutment also
    # belongs to the top of a steep cut.
    for (i, j), h in seats.items():
        corrected[j, i] = h
        for dx in range(-3, 4):
            for dz in range(-3, 4):
                q = j+dz, i+dx
                if (i+dx, j+dz) not in seats and active[q]:
                    corrected[q] = min(corrected[q], h+2.9*np.hypot(dx, dz))

    # Do not project the cliff onto the boundary of the restored area.
    # Check all six edges in the triangle lattice, including diagonals.
    edges = []
    for i, j in ((0, 1), (0, -1), (-1, 0), (1, 0), (-1, 1), (1, -1)):
        q = z+i, x+j
        slope = np.hypot(i, j)
        bound = np.maximum(abs(model[q]-original), np.maximum(2.9*slope, abs(bare[q]-bare[z, x])+.45*slope))
        edges.append((q, bound))
    for _ in range(64):
        prev = corrected[z, x]
        h = prev
        for q, bound in edges:
            neighbour = corrected[q]
            h = np.clip(h, np.minimum(original, neighbour-bound), np.maximum(original, neighbour+bound))
        corrected[z, x] = h
        for (i, j), value in seats.items():
            corrected[j, i] = value
        if np.array_equal(prev, corrected[z, x]):
            break
    else:
        raise ValueError('Unstable hillside fit')
    use = abs(corrected[z, x]-original) > .15
    corrected[z[~use], x[~use]] = original[~use]
    for q, bound in edges:
        if np.any(abs(corrected[q]-corrected[z, x]) > bound+.151):
            raise ValueError('Steep new edge in hillside fit')
    h = np.rint(corrected[z[use], x[use]]*100)
    if not np.all((h > 0) & (h <= 65535)):
        raise ValueError('Hillside level outside packed range')
    return np.stack((x[use]-ORIGIN[0], z[use]-ORIGIN[1], h, np.rint(original[use]*10)), 1).astype('<i2')


def main():
    model, bare, dtm = (np.load(f'raw/{name}.npy', mmap_mode='r')
                        for name in ('city_ground', 'bare', 'terrain'))
    keep, trail, seats = coverage(model)
    active = damaged(model, bare, dtm, keep, trail)
    data = repair(model, bare, active, keep, seats)
    target = Path('tools/hill_recovery.bin')
    target.write_bytes(data.tobytes())
    print(target, len(data), 'levels including', len(seats), 'bridge controls')


if __name__ == '__main__':
    main()
