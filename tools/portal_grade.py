"""Reconcile hillside station doors and the regularised street surface.

The upper cone of a distant summit can dominate an entire street in the
unweighted grade solve. Pin observed street entrances *after* that solve,
then enforce the same grade bound going away from them. Never use a bridge
or a tunnel entrance as a terrain observation.
"""
import heapq
from pathlib import Path

import numpy as np
from scipy import ndimage
from scipy.spatial import cKDTree


def anchor_streets(grid, road, bare, walks, verbose=False):
    from inspect_tile import read
    from profiles import ground

    tree = cKDTree(walks[:2].T)
    road = ndimage.maximum_filter(road, size=3)
    controls = []
    for i, line in enumerate(Path('data/stations.txt').read_text().splitlines()):
        code = line.split('\t', 1)[0]
        for k, kind, _, _, _, _, label, pts, _ in read('metro', i, 0):
            # At Bonham Road the address line sits on the upper landing.
            # Eight surveyed stair runs end on the same sloping pavement.
            # Respect those lower endpoints and independent TIN samples.
            if code == 'SYP' and k == 9 and kind in (1, 12):
                low, high = sorted(pts[:2], key=lambda q:q[1])
                x, y, z = low.astype(float)
                if abs(high[1]-62.75)<.05 and 59.5<y<61 and -2196<x<-2177 and 3828<z<3831:
                    u, v = 7000+x*.2, 5600+z*.2
                    ref = bare[round(v), round(u)]
                    if np.isfinite(ref) and abs(y-ref)<.74:
                        street = ground(np.array([[x,z]]),grid)[0]
                        controls.append((code, 'C apron', u, v, float(ref), street))
                continue
            if k != 10 or kind != 1 or len(pts) < 3:
                continue
            x, y, z = pts[0].astype(float)
            u, v = 7000+x*.2, 5600+z*.2
            h = ground(np.array([[x, z]]), grid)[0]
            if abs(h-y) < 2.45:
                continue
            ref = bare[round(v), round(u)]
            if not np.isfinite(ref):
                continue
            # Street-level walking routes on steep streets can be one
            # short staircase away from the floor. Require both the TIN
            # and an independent path when the difference exceeds a step.
            dist, idx = tree.query((u, v), k=24)
            score = dist*5 + 1.3*np.abs(walks[2, idx]-y)
            j = score.argmin()
            path = walks[2, idx[j]]
            if abs(y-ref) > 1.63 and not (
                abs(y-ref) < 5.26 and score[j] < 4.65 and abs(y-path) < 2.08
                and abs(path-ref) < 3.65):
                continue
            if score[j] > 9.0 and abs(ref-y) > .84:
                continue
            # A small kerb and a step down from the threshold are normal.
            target = np.clip(path if score[j] < 5.1 else ref, y-.72, y+.14)
            controls.append((code, label, u, v, target, h))

    # Project upper and lower bounds only where the correction is active.
    # Adjoining footpath samples on the same level carry the constraint
    # along the street, avoiding a cone-shaped dip around a point door.
    changes = set()
    for sign in (1, -1):
        work = []
        def push(r, c, level):
            if grid[r,c]*sign > level+.0001 and grid[r,c] > .2:
                grid[r,c] = level*sign
                changes.add((r, c))
                heapq.heappush(work, (level, r, c))

        for code, label, u, v, target, h in controls:
            if (h-target)*sign <= 0:
                continue
            anchors = [(u, v, target)]
            for idx in tree.query_ball_point((u,v), 4.4):
                a, b, level = walks[:,idx]
                if abs(level-target) > .61+.54*np.hypot(a-u,b-v):
                    continue
                if abs(level-bare[round(b),round(a)]) < 1.58:
                    anchors.append((a, b, level))
            for a, b, level in anchors:
                for r in (int(b), int(b)+1):
                    for c in (int(a), int(a)+1):
                        push(r, c, sign*level+.21*np.hypot(r-b,c-a))
        while work:
            level, r, c = heapq.heappop(work)
            if grid[r,c]*sign < level-.0001:
                continue
            for dr,dc in ((-1,0),(1,0),(0,1),(0,-1),(-1,1),(1,1),(-1,-1),(1,-1)):
                a, b = r+dr, c+dc
                # Limit grade on all road triangles. Allow a retaining
                # slope to rise away from the street on unmapped land.
                bound = .92 if road[a,b] and road[r,c] else 2.55
                push(a,b,level+(1.414214 if dr and dc else 1.)*bound)
    if verbose:
        for code, label, u, v, target, h in controls:
            result = ground(np.array([[(u-7000)*5, (v-5600)*5]]), grid)[0]
            print(code, label, *(round(float(q), 2) for q in (target, h, result)))
    print(len(controls), 'street entrance anchors,', len(changes), 'terrain vertices corrected', flush=True)
    return grid
