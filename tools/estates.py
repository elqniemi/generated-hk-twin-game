"""Conflate iB1000 walls and gate symbols with game footprints and walkways.

Run estates_source.py first. The yard polygons are inferred bounded spaces
between mapped lines, not land titles. Distances are in HK1980 metres.
"""
from collections import Counter, defaultdict
from pathlib import Path
import argparse
import math
import numpy as np
from scipy.spatial import cKDTree
import shapely as sh
import rasterio
from geo import dem, pack, record, tile, T
from inspect_tile import read, all_tiles
from streetscape import read as survey
from estates_source import SHEETS, ROOT, lines
import district_photo as photo

WALL, FENCE, GATE, PLOT, ENTRY, BED, WELL = range(1, 8)


def mapping(sheets):
    typ, uid, g = (np.concatenate(a) for a in zip(*(lines(s) for s in sheets)))
    g = sh.simplify(g, .025)
    # A double-leaf gate is a bow tie. Collapse the 1 m end strokes to
    # their hinge centres. Incomplete symbols at map seams stay open.
    gate = (typ == 'GA') & (sh.get_num_coordinates(g) == 7) & sh.is_closed(g)
    p = sh.get_coordinates(g[gate]).reshape(-1, 7, 2)
    span = sh.linestrings(np.stack(((p[:, 0]+p[:, 5])*.5, (p[:, 2]+p[:, 3])*.5), axis=1))
    ok = (np.linalg.norm(p[:, 1]-p[:, 4], axis=1) < .02) & (sh.length(span) > 1.15) & (sh.length(span) < 6.7)
    idx = np.flatnonzero(gate)[ok]
    g[idx] = span[ok]
    keep = (typ != 'GA')
    keep[idx] = True
    sub = np.where(typ == 'WL', WALL, np.where(typ == 'F', FENCE, GATE))
    return sub[keep], uid[keep], g[keep]


def neighbourhood(g):
    low = np.floor(sh.bounds(g)[:, :2]/T).astype(int)
    keys = sorted({(x+i, z+j) for x, z in set(map(tuple, low)) for i in (-1, 0, 1) for j in (-1, 0, 1)})
    buildings, homes, barriers, widths = [], [], [], []
    def avoid(obj, width):
        barriers.append(obj)
        widths.append(width)
    for k in keys:
        house = {f[3]: f[4] for f in read('roofs', *k) if f[2] & 128}
        for _, _, levels, uid, lo, hi, _, p, _ in read('blocks', *k):
            if len(p) < 3:
                continue
            poly = sh.Polygon(p[:, [0, 2]])
            if not poly.is_valid:
                poly = poly.buffer(0)
            if poly.is_empty:
                continue
            buildings.append(poly)
            if uid in house:
                h = hi-lo-house[uid]
                if not levels or not 2.39 <= h/levels <= 4.22:
                    levels = max(1, int(h/3.09+.5))
                homes.append((uid, p, poly, lo, lo+h/levels))
        for kind, sub, flags, _, w, _, _, p, _ in read('streets', *k):
            xy = p[:, [0, 2]]
            if kind == 2 and len(xy) > 1 and not flags & 96:
                avoid(sh.LineString(xy), max(1., w*.5+.52))
            elif kind == 4 and sub in (1, 4, 10, 11):
                avoid(sh.Point(xy[0]), 1.1 if sub != 10 else 4.)
            elif kind == 5 and len(xy) > 2:
                avoid(sh.Polygon(xy).buffer(0), .22)
        for _, sub, flags, _, _, _, _, p, _ in read('paths', *k):
            if len(p) > 1 and not flags & 8:
                avoid(sh.LineString(p[:, [0, 2]]), 1.01 if sub in (1, 23) else .71)
        for kind, _, _, _, w, h, _, p, _ in read('parks', *k):
            xy = p[:, [0, 2]]
            if kind == 70:
                avoid(sh.Point(xy[0]), .65)
            if kind == 71:
                avoid(sh.Point(xy[0]), math.hypot(w, h)*.5)
            if kind == 72:
                avoid(sh.LineString(xy), .6)
            if kind == 73:
                avoid(sh.Polygon(xy).buffer(0), .41)
        for kind, _, _, _, _, _, _, p, _ in read('indoor', *k):
            if kind == 55:
                avoid(sh.Point(p[0, [0, 2]]), 2.4)
    for _, rows in all_tiles('metro'):
        for kind, _, _, _, _, _, _, p, _ in rows:
            if kind == 10:
                avoid(sh.Point(p[0, [0, 2]]), 5.)
    return np.array(buildings), homes, np.array(barriers), np.array(widths)


def enclosed(g, buildings, homes):
    # Join short digitisation gaps where a wall meets the adjoining house.
    strokes = np.concatenate((g, sh.boundary(buildings)))
    c, which = sh.get_coordinates(strokes, return_index=True)
    first = np.r_[True, which[1:] != which[:-1]]
    ends = np.flatnonzero(first | np.roll(first, -1))
    pairs = cKDTree(c[ends]).query_pairs(.085, output_type='ndarray')
    for i, j in sorted(map(tuple, pairs)):
        c[ends[j]] = c[ends[i]]
    merged = sh.union_all(sh.set_coordinates(strokes, c), grid_size=.025)
    p = sh.get_parts(sh.polygonize(sh.get_parts(merged)))
    p = p[(sh.area(p) > 5) & (sh.area(p) < 490)]
    inside, _ = sh.STRtree(buildings).query(sh.point_on_surface(p), predicate='within')
    p = np.delete(p, np.unique(inside))
    i, j = homes.query(p, predicate='dwithin', distance=.19)
    return p[np.unique(i)]


def subtract(geo, obstacles):
    """Only take differences against the small set of intersected features."""
    a, b = sh.STRtree(obstacles).query(geo, predicate='intersects')
    if not len(a):
        return geo
    out = geo.copy()
    # Each vectorized pass clips one additional obstacle per affected shape.
    order = np.lexsort((b, a))
    a, b = a[order], b[order]
    shift = np.arange(len(a))
    rank = shift - np.maximum.accumulate(np.where(np.r_[True, a[1:] != a[:-1]], shift, 0))
    for k in range(rank.max()+1):
        m = rank == k
        out[a[m]] = sh.difference(out[a[m]], obstacles[b[m]])
    return out


def offset(g, barriers, widths):
    # A mapped walkway may hug a fence more closely than the animated
    # pedestrians do. Move shared endpoints together, then trim any remaining
    # intersections. Never move a building, a street or a public route.
    coords = sh.get_coordinates(g)
    pts = sh.points(coords)
    a, b = sh.STRtree(pts).query(barriers, predicate='dwithin', distance=widths+.12)
    shortest = sh.shortest_line(barriers[a], pts[b])
    p = sh.get_coordinates(shortest).reshape(-1, 2, 2)
    delta = p[:, 1]-p[:, 0]
    length = np.linalg.norm(delta, axis=1)
    amount = widths[a]+.12-length
    order = np.lexsort((a, -amount, b))
    selected = order[np.r_[True, np.diff(b[order]) != 0]]
    use = selected[(amount[selected] < 1.05) & (length[selected] > .05)]
    coords[b[use]] += delta[use]*(amount[use]/length[use])[:, None]
    return sh.set_coordinates(g.copy(), coords)


def vegetation(coords):
    strength = np.zeros(len(coords))
    for x, z, name, _ in photo.fetch_index():
        take = (coords[:, 0] >= x) & (coords[:, 0] < x+3750) & (coords[:, 1] >= z) & (coords[:, 1] < z+3000)
        if not take.any():
            continue
        with rasterio.open(photo.ROOT/(name+'.tif')) as raster:
            i, j = ((coords[take]-[x,z])*.5).astype(int).T
            r, g, b = raster.read((1, 2, 3))[:, j, i].astype(float)
        strength[take] = np.clip(np.minimum(g-r-1, g-b-3)*.10, 0, 1)*((g > 34) & (g < 167))
    return strength


def height(q):
    # Reconstruct the quantised game terrain on the same pair of triangles
    # as Atlas::ground. A short uphill wall may have no room below the lintel.
    x, z = q*.2
    i, j = math.floor(x), math.floor(z)
    x, z = x-i, z-j
    samples = dem[j+5600:j+5602, i+7000:i+7002].flatten()
    a, b, c, d = np.rint(samples*10)*.1
    if x+z < 1:
        return a+(b-a)*x+(c-a)*z
    return d+(c-d)*(1-x)+(b-d)*(1-z)


def shared_edges(p, buildings):
    # Test three points across each wall. Suppress projections into the
    # other half of a duplex, including the fascia along a common gable.
    a = p[:16, [0, 2]].astype(float)
    b = np.roll(p[:, [0, 2]], -1, axis=0)[:16]
    normal = (a-b)[:, ::-1]*[-1, 1]
    normal /= np.maximum(.001, np.linalg.norm(normal, axis=1))[:, None]
    mid = (a+b)*.5+normal*.16
    mask = np.ones(len(a), bool)
    for t in (-.34, 0., .34):
        covered, _ = buildings.query(sh.points(mid+(a-b)*t), predicate='within')
        mask &= np.isin(np.arange(len(a)), covered)
    return sum(1 << int(i) for i in np.flatnonzero(mask))


def gate_links(gates, homes, index, solid, road, walls):
    """Match a visible doorway to one gate. Keep a clear walk to the door."""
    possible = []
    # Account for the thickness of coping, posts and a pedestrian on each
    # side of the centreline. Retest after quantisation in tests/estates.cpp.
    posts = sh.points(sh.get_coordinates(gates))
    masonry = sh.STRtree(np.concatenate((walls, posts)))
    center = sh.get_coordinates(sh.centroid(gates))
    axes = np.diff(sh.get_coordinates(gates).reshape(-1, 2, 2), axis=1)[:, 0]
    axes /= np.linalg.norm(axes, axis=1)[:, None]
    i, j = index.query(sh.centroid(gates), predicate='dwithin', distance=13.)
    for a, b in zip(i, j):
        _, p, _, base, lintel = homes[b]
        v = p[:, [0, 2]].astype(float)
        u = np.roll(v, -1, axis=0)
        r = v-u
        w = np.linalg.norm(r, axis=1)
        r /= np.maximum(w, .001)[:, None]
        n = r[:, ::-1]*[-1, 1]
        mid = (v+u)*.5
        side = np.where(((center[a]-mid)*r).sum(1) > 0, 1, -1)
        door = mid + r*(side*np.maximum(0., w*.5-1.13))[:, None]
        d = center[a]-door
        length = np.maximum(.001, np.linalg.norm(d, axis=1))
        face = (d*n).sum(1)/length
        align = np.abs(r@axes[a])
        score = length+2.7*(1-face)+2*(1-align)+1.2*(p[:, 1] == 0)
        ok = (w >= 2.2) & (face > .17) & (length > 1.28) & (length < 13.2)
        if not ok.any():
            continue
        for edge in np.argsort(score, kind='stable'):
            if not ok[edge]:
                continue
            y = height(mid[edge])
            if lintel-y < 2.2 or abs(base-y) > 2.68:
                continue
            walk = sh.LineString([door[edge], center[a]])
            if len(masonry.query(walk, predicate='dwithin', distance=.62)):
                continue
            if len(road.query(walk, predicate='intersects')):
                continue
            # Start past the footprint buffer, following the same diagonal
            # as the finished path, so other buildings still occlude it.
            start = door[edge]+d[edge]*(.16/face[edge]/length[edge])
            if len(solid.query(sh.LineString([start, center[a]]), predicate='intersects')):
                continue
            possible.append((score[edge], a, b, int(edge), int(side[edge] > 0), door[edge]))
            break
    taken = set()
    links = {}
    for _, a, b, edge, flip, door in sorted(possible, key=lambda x:x[:3]):
        if b not in taken and a not in links:
            links[a] = (b, edge, flip, door)
            taken.add(b)
    return links


def garden_details(plots, walls, gates, links, building, road, emit):
    # Leave a clear strip across the full width of every gate and the
    # mapped-to-inferred connection from gate to door. Respect occupied
    # planting centres from the aerial garden pack as well.
    walks = [sh.LineString([gates[i].centroid, p]) for i, (_, _, _, p) in links.items()]
    avoid = np.concatenate((building, walls, gates, road, sh.buffer(walks, .82, quad_segs=2)))
    eligible = sh.STRtree(avoid)
    tree = sh.STRtree(plots)
    seen = []
    for k, rows in all_tiles('gardens'):
        x, z = np.multiply(k, T)
        if not len(tree.query(sh.box(x, z, x+T, z+T))):
            continue
        for _, sub, _, uid, _, _, _, p, _ in rows:
            xy = p[0, [0, 2]]
            pt = sh.Point(xy)
            seen.append(pt)
            if sub or not len(tree.query(pt, predicate='within')):
                continue
            if len(eligible.query(pt, predicate='dwithin', distance=.67)):
                continue
            emit(WELL, uid, xy[None, :])
    # Candidate corners of the inset are naturally distributed along the
    # boundary. Prefer green pixels, then the end furthest from a gate.
    inset = sh.buffer(plots, -1.11, join_style='mitre', mitre_limit=1.6)
    coords, owner = sh.get_coordinates(inset, return_index=True)
    pts = sh.points(coords)
    bad, _ = eligible.query(pts, predicate='dwithin', distance=1.02)
    other, _ = sh.STRtree(seen).query(pts, predicate='dwithin', distance=2.26)
    good = np.ones(len(pts), bool)
    good[bad] = good[other] = False
    pt, pos, parcel = pts[good], coords[good], owner[good]
    if not len(pt):
        return
    strength = vegetation(pos)
    dist = sh.distance(pt, gates[sh.STRtree(gates).nearest(pt)])
    rank = strength+.18*np.minimum(1., dist/12.)
    area = sh.area(plots)
    selected = {}
    for j in np.argsort(-rank, kind='stable'):
        i = parcel[j]
        if i in selected and (area[i] < 115 or np.linalg.norm(selected[i]-pos[j]) < 6.7):
            continue
        if i in selected and not np.isfinite(selected[i][0]):
            continue
        center = pos[j]
        uid = int(round(center[0]*50))*673 ^ int(round(center[1]*50))*19441
        emit(BED, uid, center[None, :], int(strength[j]*255))
        selected[i] = np.full(2, np.inf) if i in selected else center


def approach_edges(gates, links, walls, road):
    # A skew opening can turn a tapered walk inside out or send a corner
    # through a wall. Keep the actual hinges, narrowing just the paving
    # at these openings to fit the tested centreline clearance.
    endpoints = sh.get_coordinates(gates[list(links)]).reshape(-1, 2, 2)
    centers = endpoints.mean(axis=1)
    doors = np.array([info[3] for info in links.values()])
    side = (doors-centers)[:, ::-1]*[-1, 1]
    side /= np.linalg.norm(side, axis=1)[:, None]
    across = (endpoints[:, 1]-endpoints[:, 0])*.46
    side[(side*across).sum(axis=1) < 0] *= -1
    head = side*np.minimum(.79, np.linalg.norm(across, axis=1))[:, None]
    paving = sh.polygons(np.stack((centers-across, centers+across, doors+head, doors-head), axis=1))
    bad = ~sh.is_valid(paving) | (sh.area(sh.convex_hull(paving))-sh.area(paving) > .001)
    obstacles = sh.STRtree(np.concatenate((walls, road)))
    ix, _ = obstacles.query(paving, predicate='dwithin', distance=.035)
    bad[ix] = True
    endpoints[bad, 0] = centers[bad]-side[bad]*.5
    endpoints[bad, 1] = centers[bad]+side[bad]*.5
    return dict(zip(links, endpoints))


def finish_flags(g, sub, plots, green, walks, road):
    # Prefer the garden side for hedge growth. Neighbouring gate symbols
    # often share a single hinge post, so emit that post only once.
    flags = (green*255).astype(int)
    a = sh.get_coordinates(sh.get_point(g, 0))
    b = sh.get_coordinates(sh.get_point(g, -1))
    normal = (b-a)[:, ::-1]*[-1, 1]
    normal /= np.maximum(.001, np.linalg.norm(normal, axis=1))[:, None]
    mid = sh.get_coordinates(sh.line_interpolate_point(g, .5, normalized=True))
    garden = sh.STRtree(plots)
    # Keep foliage on the plot side and out of public and private walks.
    p, owner = sh.get_coordinates(g, return_index=True)
    keep = owner[1:] == owner[:-1]
    a0, b0 = p[:-1][keep], p[1:][keep]
    n = (b0-a0)[:, ::-1]*[-1, 1]
    n /= np.maximum(.001, np.linalg.norm(n, axis=1))[:, None]
    segments = np.stack((a0, b0), axis=1)
    exclude = sh.STRtree(np.concatenate((road, sh.buffer(walks, .68, quad_segs=4))))
    for sign, bit in ((1, 256), (-1, 512)):
        i, _ = garden.query(sh.points(mid+normal*(.64*sign)), predicate='within')
        flags[i] |= bit
        shifted = sh.linestrings(segments+n[:, None, :]*(sign*.46))
        clash, _ = exclude.query(shifted, predicate='intersects')
        flags[owner[:-1][keep][clash]] &= ~bit
    gate = np.flatnonzero(sub == GATE)
    centers = np.stack((a[gate], b[gate]), axis=1).reshape(-1, 2)
    for _, j in cKDTree(centers).query_pairs(.24, output_type='ndarray'):
        flags[gate[j//2]] |= 1024 << int(j%2)
    return flags


def build(sheets, out):
    sub, uid, g = mapping(sheets)
    buildings, homes, barriers, widths = neighbourhood(g)
    index = sh.STRtree([p[2] for p in homes])
    def local(items, radius):
        i, _ = index.query(items, predicate='dwithin', distance=radius)
        return np.unique(i)
    ix = local(g, 14)
    g, sub, uid = g[ix], sub[ix], uid[ix]
    buildings = buildings[local(buildings, 61)]
    ix = np.unique(sh.STRtree(g).query(barriers, predicate="dwithin", distance=widths+18.)[0])
    barriers, widths = barriers[ix], widths[ix]
    for table, columns, clearance in [('pavement', ['LVL'], .28), ('trees', [], .52)]:
        frame, objects = survey(table, columns)
        near = np.unique(sh.STRtree(objects).query(index.geometries, predicate='dwithin', distance=19.)[1])
        barriers = np.concatenate((barriers, sh.make_valid(objects[near])))
        widths = np.r_[widths, np.full(len(near), clearance)]
        del frame, objects
    print('Local', len(g), 'strokes', len(buildings), 'buildings', len(barriers), 'exclusions', flush=True)
    plots = enclosed(g, buildings, index)
    print('Enclosed', len(plots), flush=True)
    road = sh.buffer(barriers, widths, quad_segs=8)
    building = sh.buffer(buildings, .135, quad_segs=2)
    safe = offset(g, barriers, widths)
    safe = subtract(safe, road)
    safe = subtract(safe, building)
    safe, parent = sh.get_parts(safe, return_index=True)
    keep = (sh.get_type_id(safe) == 1) & (sh.length(safe) >= np.where(sub[parent] == GATE, 1.35, .63))
    g = sh.simplify(safe[keep], .04)
    sub, uid = sub[parent[keep]], uid[parent[keep]]
    # Ground polygons are clipped to the same corridors. Only fill a hole
    # wholly beneath a building, never an intervening street.
    plots = sh.get_parts(subtract(plots, road))
    plots = plots[(sh.get_type_id(plots) == 3) & (sh.area(plots) > 4.)]
    filled = sh.polygons(sh.get_exterior_ring(plots))
    i, _ = sh.STRtree(road).query(sh.difference(filled, plots), predicate='intersects')
    plots = np.delete(filled, np.unique(i))
    plots = sh.simplify(plots, .095)
    # A U shaped yard often wraps around the house. It can be drawn as one
    # convex patch where the entire fill is hidden by the footprint.
    hull = sh.convex_hull(plots)
    gap = subtract(sh.difference(hull, plots), sh.buffer(buildings, .045, quad_segs=2))
    merge = (sh.area(gap) < .02) & (sh.get_num_coordinates(hull) <= 11)
    plots[merge] = hull[merge]
    plots = plots[sh.get_num_coordinates(plots) <= 49]
    gates = g[sub == GATE]
    walls = g[sub != GATE]
    solid = sh.STRtree(building)
    links = gate_links(gates, homes, index, solid, sh.STRtree(road), walls)
    print('Door links', len(links), 'of', len(gates), flush=True)
    tiles = defaultdict(bytearray)
    counts = Counter()
    def emit(kind, ident, xy, flags=0, owner=None, shared=0):
        pts = np.round(xy*50.)*.02
        if owner is None:
            owner = tile(*pts.mean(axis=0))
        data = np.column_stack((pts[:,0], np.zeros(len(pts)), pts[:,1]))
        tiles[owner] += record(84, ident, data, kind, flags, shared)
        counts[kind] += 1
    # Reuse the house identity and anchor tile for doorway selection.
    blocks = sh.STRtree(buildings)
    paving = approach_edges(gates, links, walls, road)
    for a, (b, edge, flip, door) in sorted(links.items()):
        ident, p = homes[b][:2]
        emit(ENTRY, ident, np.vstack((paving[a], door)),
             edge*2+flip, tile(*p[0, [0, 2]]), shared_edges(p, blocks))
    sample = sh.get_coordinates(sh.line_interpolate_point(g, .5, normalized=True))
    green = vegetation(sample)
    q = sh.get_coordinates(sh.point_on_surface(plots))
    cover = vegetation(q)
    plots = sh.set_precision(plots, .02, mode="pointwise")
    for k, shape in enumerate(plots):
        xy = sh.get_coordinates(shape)[:-1]
        xy = xy[np.any(xy != np.roll(xy, 1, axis=0), axis=1)]
        if 3 <= len(xy) <= 48:
            h = int(round(q[k, 0]*50))*73856093 ^ int(round(q[k, 1]*50))*19349663
            emit(PLOT, h, xy, int(cover[k]*255))
    garden_details(plots, walls, gates, links, building, road, emit)
    walks = [sh.LineString([gates[i].centroid, p]) for i, (_, _, _, p) in links.items()]
    flags = finish_flags(g, sub, plots, green, walks, road)
    for k, shape in enumerate(g):
        if shape.length > 42:
            continue
        xy = sh.get_coordinates(shape)
        if sub[k] == GATE and len(xy) != 2:
            continue
        emit(int(sub[k]), uid[k], xy, int(flags[k]))
    print('Counts', dict(counts), flush=True)
    pack(out, tiles)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--study', action='store_true', help='build a two-sheet test pack in raw/')
    args = parser.parse_args()
    build(SHEETS[:2] if args.study else SHEETS, ROOT/'study.hk' if args.study else Path('data/estates.hk'))
