"""Align the OSM circuits with public carriageways and junction markings.

The working buffers only cover an occupied 400 metre grid square plus a
border. The game's circuits retain their IDs and remain closed. Distance
along the packed line is the coordinate used for all speed controls.
"""
from pathlib import Path
from collections import defaultdict, Counter
import math
import pickle
import argparse
import cv2
import numpy as np
from scipy.ndimage import gaussian_filter1d
import shapely as sh
from shapely import LineString, STRtree
from geo import T, tile, pack, record
from streetscape import read

CACHE = Path("raw/motion")


def circuits(path):
    from inspect_tile import decode
    import struct, zlib
    loops = {}
    with path.open('rb') as f:
        n, = struct.unpack('<I', f.read(4))
        for _, _, o, s, _ in struct.iter_unpack('<hhIII', f.read(n*16)):
            f.seek(o)
            for k, _, _, ident, _, _, _, points, _ in decode(zlib.decompress(f.read(s))):
                assert k == 14
                if ident not in loops:
                    loops[ident] = LineString(points[:, ::2])
    return dict(sorted(loops.items()))


def road_polygons():
    a, geom = read('pavement', ['LVL', 'FEAT_TYPE'])
    mask = a.FEAT_TYPE.str.contains('Carriageway').values
    return geom[mask], geom[~mask]


def drive_mask(index, geos, origin, scale, size):
    # Rasterize each clipped polygon with its own holes so adjacent roads
    # sharing a boundary do not erase each other under an even/odd fill.
    dst = np.zeros((size, size), np.uint8)
    clip = sh.box(*origin, *(origin+size/scale))
    geometries = geos[index.query(clip)]
    if not len(geometries):
        return dst
    shapes = sh.get_parts(sh.clip_by_rect(geometries, *clip.bounds))
    for poly in shapes:
        if poly.geom_type != 'Polygon':
            continue
        paths = []
        for ring in [poly.exterior, *poly.interiors]:
            coords = np.rint((np.asarray(ring.coords) - origin)*scale).astype(np.int32)
            paths.append(coords)
        cv2.fillPoly(dst, paths, 1)
    return dst


def nudge(loops, *, open_paths=False):
    cv2.setNumThreads(1)
    sources = road_polygons()
    indices = [STRtree(g) for g in sources]
    points = []
    normals = []
    cuts = [0]
    for line in loops.values():
        n = math.ceil(line.length / 1.65)
        pts = sh.get_coordinates(sh.line_interpolate_point(line, np.arange(n+int(open_paths))*line.length/n))
        tangent = np.roll(pts, -1, axis=0) - np.roll(pts, 1, axis=0)
        if open_paths:
            tangent[0], tangent[-1] = pts[1]-pts[0], pts[-1]-pts[-2]
        tangent /= np.maximum(.001, np.linalg.norm(tangent, axis=1, keepdims=True))
        points.append(pts)
        normals.append(np.stack((tangent[:, 1], -tangent[:, 0]), axis=1))
        cuts.append(cuts[-1]+len(pts))
    p = np.concatenate(points)
    normal = np.concatenate(normals)
    cell = 400
    scale = 3
    border = 8
    side = (cell+2*border)*scale
    keys = np.floor(p/cell).astype(int)
    groups = defaultdict(list)
    for i, k in enumerate(keys):
        groups[tuple(k)].append(i)
    print("Probe", len(p), "lane positions in", len(groups), "sectors", flush=True)
    offsets = np.arange(-12, 13, dtype=float)*.25
    distance = np.zeros((len(p), len(offsets)), np.float32)
    footway = np.zeros_like(distance, np.uint8)
    for n, (k, rows) in enumerate(groups.items()):
        origin = np.asarray(k)*cell-border
        road, other = (drive_mask(idx, data, origin, scale, side)
                       for idx, data in zip(indices, sources))
        space = cv2.distanceTransform(road, cv2.DIST_L2, 5)
        coords = p[rows,None,:] - origin + normal[rows,None,:]*offsets[None,:,None]
        x, z = np.rint(coords*scale).astype(int).transpose(2,0,1)
        distance[rows] = space[z,x]/scale
        footway[rows] = other[z,x] & (1-road[z,x])
        if n%320 == 0:
            print("  sector",n,flush=True)
    # First favour the OSM lane. Pay for a lateral adjustment only when a
    # measured edge is near. Do not shift across a raised median.
    cost = offsets**2*.63 + np.minimum(2., np.maximum(0., 1.78-distance))**2*5.7
    cost += footway*9.
    barrier = np.cumsum(footway,axis=1,dtype=np.int16)
    cost += np.maximum(0.,np.abs(barrier-barrier[:,12:13])-1)*2.8
    delta = offsets[cost.argmin(1)]
    delta[distance.max(1)<1.] = 0
    delta[distance[:,12]>1.68] = 0
    adjusted = {}
    for j, ident in enumerate(loops):
        k = slice(cuts[j],cuts[j+1])
        # A transit line has two distinct termini, even on a return loop.
        mode = 'nearest' if open_paths else 'wrap'
        drift = gaussian_filter1d(delta[k],1.39,mode=mode)
        delta[k] = drift
        pos = p[k] + drift[:,None]*normal[k]
        pos = gaussian_filter1d(pos,.566,axis=0,mode=mode)
        adjusted[ident] = LineString(pos if open_paths else np.vstack((pos,pos[0]))).simplify(.116)
    nearest = np.clip(np.rint(delta*4).astype(int)+12,0,24)
    rows = np.arange(len(p))
    print("Lateral adjustment over 25 cm", np.count_nonzero(abs(delta)>.25),
          "footway probes before/after",int(footway[:,12].sum()),int(footway[rows,nearest].sum()),flush=True)
    if footway[rows, nearest].sum() >= .75*footway[:, 12].sum():
        raise ValueError("lane adjustment did not improve surveyed sidewalk clearance")
    return adjusted


def controls():
    markings = ([], [])
    for name in ['RD_MARK_LINE', 'RD_MARK_LINE_C']:
        a, geometry = read('DTAD_'+name, ['LINETYPE','ELEVATION'])
        for i, label in enumerate(('RM1011', 'RM1012')):
            markings[i].extend(geometry[a.LINETYPE.str.upper() == label])
    a, g = read('DTAD_TRAFFIC_LIGHT_PT', ['REFNAME','ANGLE','ELEVATION'])
    ref = a.REFNAME.fillna('').str.upper()
    valid = ref.str.match(r'^[PS]\d') & a.ANGLE.notna() & ~ref.str.match(r'^P2[1-7]')
    heads = sh.get_coordinates(g[valid])
    angles = -np.radians(a.ANGLE[valid].values)
    facing = np.stack((np.cos(angles),np.sin(angles)), axis=1)
    a, g = read('DTAD_CROSSING_LINE',['ELEVATION'])
    crossing = sh.get_parts(g)
    crossing = crossing[sh.is_closed(crossing) & (sh.get_num_coordinates(crossing) >= 4)]
    xy, which = sh.get_coordinates(crossing, return_index=True)
    stripes = sh.polygons(sh.linearrings(xy,indices=which))
    stripes = stripes[(sh.area(stripes)>.08) & (sh.area(stripes)<46.) & sh.is_valid(stripes)]
    return [STRtree(g) for g in (*markings,stripes)], STRtree(sh.points(heads)), heads, facing


def gate_list(line, sets, lights, heads, facing):
    """Match transverse markings. Several adjacent yellow stripes, poles
    and a white line can all belong to one approach. Prefer the actual line.
    """
    def tangent(at):
        s = np.asarray(sh.line_interpolate_point(line, [(at-1.6)%length, (at+1.6)%length]))
        d = np.diff(sh.get_coordinates(s),axis=0)[0]
        return d/max(.001,np.linalg.norm(d))
    candidates = []
    length = line.length
    for kind,idx in enumerate(sets):
        for i in sorted(idx.query(line,predicate='intersects')):
            marking = idx.geometries[i]
            hits = sh.get_coordinates(sh.intersection(line,marking))
            for q in hits[:1]:
                point = sh.Point(q)
                s = line.project(point)
                d = tangent(s)
                if kind < 2:
                    coords = sh.get_coordinates(marking)
                    lateral = coords[-1]-coords[0]
                    if abs(np.dot(lateral,d))>np.linalg.norm(lateral)*.63:
                        continue
                if kind == 1: # Double stop line independent of signal timing.
                    candidates.append((s,-1.,3))
                    continue
                rows = lights.query(point,predicate='dwithin',distance=16 if kind==0 else 10)
                if not rows.size:
                    continue
                relative = heads[rows]-q
                facing_dot = facing[rows]@d
                dist = np.linalg.norm(relative,axis=1)
                # CAD heads can face the opposing approach or be rotated on
                # a skewed crossing. Their horizontal axis drives the renderer.
                scores = dist + 7*(1.-abs(facing_dot)) + np.maximum(0.,facing_dot)*2.
                best = scores.argmin()
                if kind==2 and (abs(facing_dot[best])<.77 or dist[best]>8.7):
                    continue
                n = facing[rows[best]]
                if abs(facing_dot[best]) < .66:
                    n = d
                offset = 27. if abs(n[0]) > abs(n[1]) else 0.
                candidates.append(((s - (1.85 if kind==2 else 0.))%length,offset,1 if kind==0 else 2))
    accepted = []
    for mark in sorted(candidates,key=lambda x:(x[2], x[0])):
        if all(min(abs(mark[0]-m[0]),length-abs(mark[0]-m[0])) >= 22. for m in accepted):
            accepted.append(mark)
    return sorted(accepted)


def write(loops, destination):
    observed = controls()
    tiles, compact = defaultdict(bytearray), bytearray()
    summary = Counter()
    for ident, line in loops.items():
        # Quantize once before projecting signals and integrating motion.
        line = LineString(sh.get_coordinates(line).astype(np.float32))
        assert line.is_closed and line.length>80
        gates = gate_list(line, *observed)
        for _, _, kind in gates:
            summary[kind]+=1
        if gates:
            summary[0]+=1
            compact += record(15,ident,gates,a=line.length)
        pos = np.asarray(line.coords)
        pts = [(x,0,z) for x,z in pos]
        buf = record(14,ident,pts,a=line.length)
        touched = set(tile(x,z) for x,_,z in pts)
        for k in sorted(touched):
            tiles[k] += buf
        if ident==777:
            print("Sai Yeung Choi Street",round(line.length),gates,flush=True)
    print("Controlled loops",summary[0],"single lines",summary[1],"signal crossings",summary[2],
          "double stop lines",summary[3],flush=True)
    pack(destination/'traffic.hk',tiles)
    pack(destination/'traffic_controls.hk',{(0,0):compact})


def build(source, destination, cache=False):
    CACHE.mkdir(exist_ok=True,parents=True)
    fitted = CACHE/'fitted.pkl'
    if cache and fitted.is_file():
        with fitted.open('rb') as f:
            lanes = pickle.load(f)
    else:
        lanes = nudge(circuits(source))
        with fitted.open('wb') as f:
            pickle.dump(lanes,f)
    write(lanes,destination)


def check_widths():
    import subprocess as sp
    tool = CACHE/'road_clearance'
    sp.run(['g++','-std=c++17','-O3','-Isrc','-Ithird_party','tools/road_clearance.cpp',
            'src/images.cpp','-o',str(tool)],check=True)
    sp.run([str(tool), 'data/vehicles.hk'],check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache',action='store_true',help='Use local latest trusted fitted.pkl')
    parser.add_argument('--destination',default=Path('data'),type=Path)
    args = parser.parse_args()
    build(CACHE/'osm.hk',args.destination,args.cache)
    if args.destination==Path("data"):
        check_widths()
