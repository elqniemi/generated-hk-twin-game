"""Fit gaps in the city terrain without extending a street into the hills.

All calculations use the same five-metre grid as Database::ground. This is
the last stage of grade.py, after bridge, station and rail adjustments.
"""
from pathlib import Path
import pickle

import cv2
import numpy as np
import pyogrio
from rasterio import Affine
from rasterio.features import rasterize
import shapely as sh

from geo import hkshape
from inspect_tile import read
from profiles import ground


def expand(mask, size):
    return cv2.dilate(mask, np.ones((size, size), 'u1'))


def density(mask, size):
    return cv2.boxFilter(mask, cv2.CV_16U, (size, size), normalize=False)


def pin(mask, points):
    # Protect all four vertices of a touched cell, regardless of which
    # side of the diagonal the original observation falls on.
    xz = np.asarray(points) * .2 + [7000, 5600]
    x, z = np.floor(xz).astype('i4').T
    keep = (x >= 0) & (z >= 0) & (x+1 < mask.shape[1]) & (z+1 < mask.shape[0])
    x, z = x[keep], z[keep]
    for i, j in ((0, 0), (0, 1), (1, 0), (1, 1)):
        mask[z+i, x+j] = 1


def cover(mask, paths, spacing):
    for start in range(0, len(paths), 8000):
        batch = paths[start:start+8000]
        ids = np.repeat(np.arange(len(batch)), list(map(len, batch)))
        lines = sh.linestrings(np.vstack(batch), indices=ids)
        pin(mask, sh.get_coordinates(sh.segmentize(lines, spacing)))


def controls(grid):
    from road_tunnels import BORES
    from surface_transit import GREEN, chain, extract, patterns, service_lanes, stop_data

    # These heights are shared with other geometry. Preserve both ends
    # of each bridge and the open portions of modelled road tunnels.
    bores = {entry[0] if isinstance(entry, tuple) else entry
             for chain in BORES for section in chain for entry in section}
    roads = pickle.loads(Path('raw/roads.pickle').read_bytes())
    rails = pickle.loads(Path('raw/rails.pickle').read_bytes())
    fixed = np.zeros(grid.shape, 'u1')
    cover(fixed, [p for i,k,f,_,_,p in roads if k <= 6 and (f & 96 or i in bores)], 2.)
    fixed = expand(fixed, 3)
    cover(fixed, [p for _,kind,_,p in rails if kind in ('tram', 'light_rail')], 2.)
    fixed = expand(fixed, 3)
    # Allow for fitted bus lanes (including outward swings at tight turns)
    # and their supporting triangles. A square buffer can pin the next
    # building's frontage, particularly on diagonal streets.
    relations, ways, nodes = extract(True)
    lines = [sh.LineString(xy) for _,xy in ways.values()]
    fixed |= rasterize(sh.buffer(lines, 10., quad_segs=4), out_shape=grid.shape,
                       transform=Affine(5, 0, -35002.5, 0, 5, -28002.5), dtype='uint8')
    paths = {}
    for kind, _, _, relation, *_ in patterns():
        if kind >= GREEN:
            stops = stop_data(kind, relation, relations[relation], nodes, [])
            paths[relation] = chain(relations[relation], ways, stops[0][-1])
    lanes = service_lanes(paths, True)
    cover(fixed, [sh.get_coordinates(line) for line in lanes.values()], 1.)
    doors = np.zeros_like(fixed)
    count = len(Path('data/stations.txt').read_text().splitlines())
    gates = [p[:,::2] for i in range(count) for k,t,_,_,_,_,_,p,_ in read('metro',i,0)
             if k == 10 and t == 1]
    pin(doors, np.vstack(gates))
    thresholds = np.array([p[0] for p in gates])
    for row in Path('data/exits.txt').read_text().splitlines():
        # Long arrival walks can fan out to either side of the entrance.
        # Protect the entire arrival cross-section so that shifting the
        # spawn sideways does not also shift the grade controls.
        door, arrival = np.asarray(row.split()[-6:], float).reshape(2, 3)[:,::2]
        pin(doors, [door, arrival])
        distances = np.linalg.norm(thresholds-door, axis=1)
        p = gates[distances.argmin()]
        if len(p) < 3 or distances.min() > .15:
            continue
        tangent = p[2]-p[1]
        tangent /= max(.01, np.linalg.norm(tangent))
        offset = arrival-door
        front = arrival - np.dot(tangent, offset)*tangent
        reach = np.linalg.norm(front-door)
        if reach > 10:
            pin(doors, front+np.linspace(-reach, reach, 17)[:,None]*tangent)
    # Leave quays and low coastal banks in place. Reserve the outer two
    # rings so every stencil and its neighbouring triangle stays in range.
    fixed |= doors | expand((grid <= 1.36).astype('u1'), 7)
    fixed[:2] = fixed[-2:] = 1
    fixed[:,:2] = fixed[:,-2:] = 1
    # After the grade pass, do not move any triangle on a vehicle route.
    centre = np.zeros_like(fixed)
    cover(centre, [p for _,k,_,_,_,p in roads if k <= 6], 1.)
    return fixed.astype(bool), centre.astype(bool), expand(doors, 13).astype(bool)


def built_up(grid, roads, walks):
    # A short gap in a block is quite different from the remote side of
    # a mountain road. Require buildings, public walks and streets in a
    # 75 m neighbourhood. Exclude high trails above the urban fringe.
    houses = pyogrio.read_dataframe(next(Path('raw/buildings').glob('*.gpkg')),
                                    layer='Building', columns=['Storeys','Shape_Area'])
    houses = houses[(houses.Shape_Area > 12) & (houses.Storeys > 0)]
    parts = sh.get_parts(hkshape(houses.geometry.values.to_numpy()))
    rings = sh.get_exterior_ring(parts[sh.get_type_id(parts) == 3])
    xy, ids = sh.get_coordinates(rings, return_index=True)
    pixels = np.rint(xy * .2 + [7000, 5600]).astype('i4')
    blocks = np.zeros(grid.shape, 'u1')
    for ring in np.split(pixels, np.flatnonzero(np.diff(ids))+1):
        cv2.fillPoly(blocks, [ring], 1)
    w, r = density(walks, 15), density(roads, 15)
    occupied = ((w >= 12) & (r >= 30)) | ((w >= 25) & (r >= 10))
    nearby = (expand(walks, 7) > 0) & (density(blocks, 15) >= 20)
    return occupied & nearby & (grid < 155), blocks


def recover_streets(grid, bare, area, fixed, x, z, observed, trusted, residual):
    # A distant mountain can bias the entire bounded street profile. Only
    # correct a road where several distinct pedestrian observations agree
    # with the bare survey and disagree with the reconstructed grade.
    n = grid.shape[1]
    h = grid.ravel()
    for sign in (1, -1):
        bad = trusted & (residual*sign > 1.3) & (observed*sign > 1.)
        seeds = np.zeros(grid.shape, 'u1')
        seeds[z[bad], x[bad]] = 1
        seeds &= area
        p = np.flatnonzero((density(seeds, 19) >= 3) & ~fixed).astype('i4')
        p = p[(h[p] - bare.ravel()[p])*sign > .07]
        if not len(p):
            continue
        # Propagate a 14% grade along the axes and diagonals, without
        # forcing a flat approach onto the far side of a retaining wall.
        # Lifting and lowering are separate, monotone solves.
        original = h[p]
        edges = [(d, np.maximum(abs(original - h[p+d]), .70 if abs(d) in (1,n) else 1.))
                 for d in (-1, 1, -n, n, -n-1, -n+1, n-1, n+1)]
        h[p] = bare.ravel()[p]
        while True:
            level = h[p]*sign
            for d, cost in edges:
                np.maximum(level, h[p+d]*sign - cost, out=level)
            changed = (level > h[p]*sign + 1.e-5).any()
            h[p] = level*sign
            if not changed:
                break


def grade_at(grid, p):
    # The two faces of a cell may have different slopes, even at the
    # same street location. Measure the final decimetre heights.
    n = grid.shape[1]
    a,b,c,d = [np.rint(grid.ravel()[p+i] * 10) for i in (0, 1, n, n+1)]
    return np.maximum(np.hypot(a-b, a-c), np.hypot(d-b, d-c)) / 50


def fill_gaps(grid, bare, area, fixed, road, walk, observed, blocks):
    h = grid.ravel()
    n = grid.shape[1]
    p = np.flatnonzero(area).astype('i4')
    rough = np.zeros(grid.shape, 'u1')
    grades = grade_at(grid, p)
    rough.ravel()[p[grades > .28]] = 1
    # The first dilation selects all four corners, the second feathers
    # changes over the adjacent four cells, across tile boundaries.
    q = np.flatnonzero((expand(expand(rough, 2), 9) > 0) & ~fixed).astype('i4')
    # Allow more room to transition into an existing retaining bank.
    # Each step here is a maximum rise in metres per five-metre edge.
    cliff = np.zeros_like(rough)
    cliff.ravel()[p[grades > .6]] = 1
    bank = expand(cliff, 4)
    near_path = expand(walk, 3)
    step = np.where(near_path, np.where(bank, 1.1, .80), np.where(bank, 2.2, 1.53))
    step = np.where(road, .80, step).astype('f4').ravel()
    known = (fixed | (walk > 0)) & area
    samples = cv2.boxFilter(grid*known, -1, (7,7), normalize=False).ravel()
    count = density(known.astype('u1'), 7).ravel()
    groups = []
    # Red-black updates: each vertex can move within the intersection of
    # its four neighbours' grade bounds. Tighten this envelope on public
    # paths. Preserve existing steeper edges as upper bounds.
    for parity in (0, 1):
        i = q[(q // n + q % n) % 2 == parity]
        old = h[i]
        guide = np.where(np.isfinite(bare.ravel()[i]), bare.ravel()[i], old)
        path = walk.ravel()[i] > 0
        street = road.ravel()[i] > 0
        local = np.where(count[i] > 2, samples[i] / np.maximum(count[i], 1), old)
        floor = np.where(np.isfinite(observed[i]), observed[i], old)
        control = np.where(path, floor, np.where(street, old, local))
        # Give a covered foundation more freedom to take up a change in
        # level than the exposed pavement beside it. Allow the smallest
        # departure from the measured heights on normal footpaths.
        free = np.where(blocks.ravel()[i], 8.5, 4.9)
        slack = np.where(path, .28+bank.ravel()[i]*.56, np.where(street, 2., free)).astype('f4')
        low = np.maximum(old-14., np.minimum(np.minimum(guide, old)-slack, control))
        high = np.minimum(old+14., np.maximum(np.maximum(guide, old)+slack, control))
        budget = [np.maximum(np.minimum(step[i],step[i+d]),abs(h[i+d]-old))
                  for d in (-1, 1, -n, n)]
        groups.append((i, guide, low, high, *budget))
    for _ in range(32):
        for i,guide,low,high,west,east,north,south in groups:
            a,b,c,d = [h[i+s] for s in (-1, 1, -n, n)]
            hi = np.minimum(np.minimum(a+west,b+east),np.minimum(c+north,d+south))
            lo = np.maximum(np.maximum(a-west,b-east),np.maximum(c-north,d-south))
            bottom = np.minimum(np.minimum(a,b),np.minimum(c,d))
            top = np.maximum(np.maximum(a,b),np.maximum(c,d))
            avg = (a+b+c+d)*.25
            target = avg + .13*np.clip(guide-avg, -5., 5.)
            limit = np.maximum((top-bottom)*.5, .80)
            fit = np.clip(target, top-limit, bottom+limit)
            h[i] = np.clip(.24*h[i]+.76*fit, np.maximum(lo,low), np.minimum(hi,high))


def check_edges(grid, original, centre):
    # A bound on a single edge cannot guarantee a bound on the triangle.
    # Check every changed cell, including the outer edge of the blend.
    # Undo a newly steep cell and recheck all cells sharing its corners.
    # Each iteration restores at least one vertex permanently.
    n = grid.shape[1]
    h, base = grid.ravel(), original.ravel()
    corners = (0, 1, n, n+1)
    changed = np.flatnonzero(h != base).astype('i4')
    while len(changed):
        ids = np.unique(np.concatenate([changed-d for d in corners]))
        before, after = grade_at(original, ids), grade_at(grid, ids)
        route = np.logical_and.reduce([centre.ravel()[ids+d] for d in corners])
        reject = ((after >= 1.) & (before < 1.)) | (route & (after > .26) & (after > before))
        if not reject.any():
            return
        bad = ids[reject]
        changed = np.unique(np.concatenate([bad+d for d in corners]))
        h[changed] = base[changed]


def urban_grade(grid, bare, roads, walks):
    cv2.setNumThreads(1)
    y = walks[2]
    points = 5*(walks[:2].T - [7000,5600])
    initial = ground(points, grid)
    survey = ground(points, bare)
    x,z = np.rint(walks[:2]).astype('i4')
    valid = (x >= 0) & (z >= 0) & (x < grid.shape[1]) & (z < grid.shape[0])
    trusted = valid & (abs(y-survey) < 1.2)
    walk = np.zeros(grid.shape, 'u1')
    walk[z[valid],x[valid]] = 1
    fixed, centre, stations = controls(grid)
    area, blocks = built_up(grid, roads, walk)
    area |= stations
    area[[0,-1]] = area[:,[0,-1]] = False
    fixed |= grid > 165
    p = np.flatnonzero(area).astype('i4')
    original = grid.copy()
    recover_streets(grid, bare, area, fixed, x, z, initial-y, trusted, initial-survey)
    observed = np.full(grid.size, np.nan, 'f4')
    ids, inv = np.unique(z[trusted]*grid.shape[1]+x[trusted], return_inverse=True)
    observed[ids] = np.bincount(inv, weights=y[trusted]) / np.bincount(inv)
    fill_gaps(grid, bare, area, fixed | centre, roads, walk, observed, blocks)
    check_edges(grid, original, centre)
    print(len(p), 'urban cells,', np.count_nonzero(grade_at(original, p) >= 1),
          'to', np.count_nonzero(grade_at(grid, p) >= 1),
          'with a face at or above 45 degrees', flush=True)
