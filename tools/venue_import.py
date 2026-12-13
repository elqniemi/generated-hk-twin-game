"""Attach public IMDF observations to exact streamed building parts.

Keep geometry separate from OSM until clipping and name resolution. The spatial
index is shared by all archives, each archive is read and projected just once.
"""
from collections import Counter, defaultdict
from dataclasses import dataclass, field
import hashlib
import json
from pathlib import Path
import pickle
import re
from tempfile import NamedTemporaryFile
from zipfile import BadZipFile
import zlib

import numpy as np
import shapely as sh

from geo import record
from interiors import (HALL, HOTEL, INDUSTRY, LEVEL, LIFT, MALL, MEDICAL, OFFICE, OPENING,
                       PATH, ROOM, SCHOOL, TENANT, WALL, digest, pieces)
from venue_import_imdf import english, extract, generic, label
import venues


@dataclass
class Source:
    name: str
    category: str
    stats: Counter
    levels: dict = field(default_factory=dict)

    def visit(self, part, number, title):
        self.levels[part, number] = title


@dataclass
class Floor:
    rooms: list = field(default_factory=list)
    halls: list = field(default_factory=list)
    doors: list = field(default_factory=list)
    lifts: list = field(default_factory=list)
    outlines: list = field(default_factory=list)
    compiled: tuple = None

    def extend(self, other):
        # A newly downloaded wing changes the obstacle and door sets.
        # Never replay a standalone result for a shared floor.
        self.compiled = None
        self.rooms.extend(other.rooms)
        self.halls.extend(other.halls)
        self.doors.extend(other.doors)
        self.lifts.extend(other.lifts)
        self.outlines.extend(other.outlines)


def polygons(g):
    return [p for p in pieces(g) if p.geom_type == 'Polygon' and p.area > .1]


def largest(g):
    return max(polygons(g), key=lambda p: p.area, default=None)


def game_ring(p):
    """Validate at the precision the game will read, before numbering edges."""
    g = sh.Polygon(np.asarray(p.exterior.coords, dtype='<f4'))
    if not g.is_valid:
        # A clipped corner can round onto a non-adjacent segment. Discard
        # slivers and retry the exterior once. Never salvage a partial room.
        fixed = largest(sh.make_valid(g))
        if fixed is None or fixed.area < .98 * p.area or fixed.interiors:
            return None
        g = sh.Polygon(np.asarray(fixed.exterior.coords, dtype='<f4'))
        if not g.is_valid:
            return None
    return sh.orient_polygons(g) if g.area > .1 else None


def hall_rings(p):
    """Partition a loop of public circulation without paving its courtyard.

    The pack stores only exterior rings. Split through the median island
    on the long axis so even a market with many islands stays inexpensive.
    """
    pending = [p]
    while pending:
        g = pending.pop()
        if not g.interiors:
            ring = game_ring(g)
            if ring is not None:
                yield ring
            continue
        x0, z0, x1, z1 = g.bounds
        split_x = x1 - x0 > z1 - z0
        centres = [sh.Polygon(r).representative_point() for r in g.interiors]
        mid = sorted(q.x if split_x else q.y for q in centres)[len(centres)//2]
        boxes = ((x0, z0, mid, z1), (mid, z0, x1, z1)) if split_x else (
                 (x0, z0, x1, mid), (x0, mid, x1, z1))
        for box in boxes:
            for piece in polygons(g.intersection(sh.box(*box))):
                if len(piece.interiors) < len(g.interiors):
                    pending.append(piece)


def stable_id(key):
    return zlib.crc32(('IMDF/' + key).encode())


def normalized(text):
    return re.sub('[^0-9A-Z]', '', text.split('|')[-1].upper())


def public_parts(deck, source, info, polys, tree):
    """Choose one owner for overlapping podiums, retaining adjacent wings.

    Rank by overlap with this level, not just the footprint under each shop.
    A small tower inside a mall is usually a much worse match than the podium.
    """
    ranked = []
    area = deck.outline.area
    name = normalized(source.name)
    for j in sorted(map(int, tree.query(deck.outline))):
        g = polys[j]
        if not g.is_valid:
            g = sh.make_valid(g)
        if g.area < 24:
            continue
        overlap = deck.outline.intersection(g)
        a = overlap.area
        if a < 18 or (a < .14 * g.area and a < .15 * area):
            continue
        _, _, _, _, style, _, title, _ = info[j]
        if re.search(r'\bMTR\b.*\bSTATION\b', title.upper()):
            continue
        same = name and name == normalized(title)
        score = a / area + .18 * a / g.area + .12 * bool(same)
        if style == 2 and source.category == 'shoppingcenter' and deck.number <= 5:
            score += .08
        ranked.append((-score, j, g, overlap))
    covered = sh.Polygon()
    for _, j, shell, overlap in sorted(ranked):
        # Never duplicate an overlapping floor on a second tower. Parts on
        # opposite sides of a concourse can still receive their own units.
        extra = overlap.difference(covered)
        if extra.area < max(14, .32 * overlap.area):
            continue
        sh.prepare(overlap)
        yield j, shell, overlap
        covered = covered.union(overlap)


def connect_cores(p, deck):
    """Make a single-ring bay around a *public* interior lift or hall.

    Cut short, walkable links rather than sealing the core inside a shop.
    Retain one tenant identity. Reject unobserved voids and major changes.
    """
    rings = [sh.Polygon(r) for r in p.interiors if sh.Polygon(r).area >= 2]
    if not rings or len(rings) > 10:
        return None
    circulation = sh.STRtree([g for _, g in deck.halls] + [q for _, _, q in deck.lifts])
    for ring in rings:
        if not len(circulation.query(ring.buffer(-.05), predicate='intersects')):
            return None
    # Prefer the part of the outside edge facing an observed concourse.
    hall = [g for _, g in deck.halls if g.distance(p.exterior) < .35]
    contact = p.exterior.intersection(sh.union_all(hall).buffer(.35)) if hall else None
    bay = sh.Polygon(p.exterior, [r.exterior for r in rings])
    for _ in rings:
        if not bay.interiors:
            break
        gap = min((sh.shortest_line(bay.exterior, r) for r in bay.interiors), key=lambda g: g.length)
        if contact is not None and not contact.is_empty:
            link = min((sh.shortest_line(contact, r) for r in bay.interiors), key=lambda g: g.length)
            if link.length < gap.length + 3 and bay.buffer(.01).covers(link):
                gap = link
        cut = bay.difference(gap.buffer(.84, quad_segs=2))
        if (cut.geom_type != 'Polygon' or cut.area < .92*p.area
                or len(cut.interiors) >= len(bay.interiors)):
            return None
        bay = cut
    return bay if not bay.interiors else None


def attach(deck, source, info, polys, tree, additions):
    # In this catalogue "resort" includes ordinary residential towers.
    # Keep a surveyed shopping podium without importing a private lobby
    # or the circulation of a guest or residential floor.
    if source.category in ('resort', 'hotel'):
        # Hotel plans also categorise the back-of-house laundry, food
        # production and guest amenities as retail or leisure units.
        private = {'BUTCHER', 'LAUNDRY', 'LAUNDARY', 'SPA', 'MASSAGE', 'FITNESS ROOM',
                   'GYM', 'GYMNASIUM', 'GYMNASIUM AREA', 'EXERCISE ROOM', 'PRIVATE DINING'}
        keep = [r for r in deck.rooms if english(r[2]).rstrip('.') not in private]
        if source.category == 'resort':
            # A residential reception or function room can belong to a
            # residents' clubhouse, even on a level shared with a shop.
            keep = [r for r in keep if r[1] <= 8 or r[1] in (17, 22)]
        source.stats['private_units'] += len(deck.rooms) - len(keep)
        deck.rooms = keep
        if ((source.category == 'resort' and not keep)
                or (source.category == 'hotel' and deck.number and not any(r[1] != 14 for r in keep))):
            source.stats['private_decks'] += 1
            return
    parts = list(public_parts(deck, source, info, polys, tree))
    if not parts:
        source.stats['unmatched_decks'] += 1
        return
    by_part = defaultdict(list)
    # A room split by a block seam gets one identity and the largest usable
    # intersection. Never stamp the tenant onto both sides of the seam.
    for key, space, name, g in deck.rooms:
        candidates = []
        for j, shell, overlap in parts:
            if not overlap.intersects(g):
                continue
            p = largest(g.intersection(overlap))
            if p is not None:
                candidates.append((p.area, j, p, overlap))
        if not candidates:
            source.stats['outside'] += 1
            continue
        a, j, p, clip = max(candidates, key=lambda x: x[0])
        # Wet-market stalls are commonly around 1.5 x 1.8 m. Test depth
        # and frontage independently below, before accepting these small bays.
        if a < max(1.8 if space <= 8 else 3.2, .30 * g.area):
            source.stats['fragment'] += 1
            continue
        # Room records have just one exterior ring. Never wall off a public
        # court or fill a corridor that runs through an anchor shop.
        if sum(sh.Polygon(r).area for r in p.interiors) > min(16, a * .10):
            p = connect_cores(p, deck)
            if p is None:
                source.stats['courtyard'] += 1
                continue
            source.stats['linked_cores'] += 1
        # Simplifying *after* intersection can cut across concave corners.
        # Re-clip the exterior before calculating its final edge numbering.
        simple = sh.Polygon(p.exterior).simplify(.08)
        if not clip.covers(simple):
            simple = largest(simple.intersection(clip))
            if simple is None or simple.area < .9 * a:
                source.stats['fragment'] += 1
                continue
        p = game_ring(simple)
        if p is None:
            source.stats['fragment'] += 1
            continue
        if space == 7 and source.category == 'governmentfacility' and generic(name):
            space = 1
        by_part[j].append((source, stable_id(key), space, name, p))
    for j, shell, overlap in parts:
        if j not in by_part and overlap.area < max(35, .18 * deck.outline.area):
            continue
        hall_parts = []
        for key, g in deck.halls:
            for p in polygons(g.intersection(overlap)):
                if p.area >= 1.2:
                    hall_parts.extend((stable_id(key), ring) for ring in hall_rings(p))
        if not by_part[j] and not hall_parts:
            continue
        f = additions[j][deck.number]
        source.visit(j, deck.number, deck.title)
        f.rooms.extend(by_part[j])
        f.halls.extend(hall_parts)
        f.lifts.extend((stable_id(key), space, p) for key, space, p in deck.lifts if shell.contains(p))
        f.doors.extend((stable_id(key), p, length, principal)
                       for key, p, length, principal in deck.doors if shell.covers(p))
        f.outlines.append((source, deck.title, overlap))


def free_space(shell):
    # Narrow necks can split circulation at walker width. Only accept doors
    # reachable from the principal component of the unfurnished shell.
    inner = largest(shell.buffer(-.49, quad_segs=2))
    if inner is not None:
        sh.prepare(inner)
    return inner


def frontage(g, inner, rooms, halls, doors, points, widths, stall=False, require_hall=False):
    """Score only nearby openings and viable edge spans. Return oriented
    edge index, fraction, and the index of the selected surveyed door.
    """
    if inner is None:
        return None
    xy = np.asarray(g.exterior.coords)
    a = xy[:-1]
    delta = np.diff(xy, axis=0)
    lengths = np.hypot(*delta.T)
    edges = np.flatnonzero(lengths >= (1.12 if stall else 1.32))
    if not len(edges):
        return None
    choices = [(i, .5, -1) for i in edges]
    for i in edges[lengths[edges] > 4]:
        choices.extend(((i, .22, -1), (i, .78, -1)))
    for k in sorted(doors.query(g.exterior, predicate='dwithin', distance=.35)):
        q = points[k]
        t = np.clip(np.einsum('ij,ij->i', q-a[edges], delta[edges]) / lengths[edges]**2, 0, 1)
        dist = np.hypot(*(a[edges] + t[:, None]*delta[edges] - q).T)
        j = dist.argmin()
        if dist[j] < .35:
            # Try the measured centre first. A small shift along the
            # same opening may keep the jamb clear of a nearby return wall.
            for shift in (0, -.24, .24):
                choices.append((edges[j], t[j] + shift/lengths[edges[j]], k))
    edge, frac, opening = map(np.array, zip(*choices))
    size = lengths[edge]
    frac = np.clip(frac, .69/size, 1-.69/size)
    frac[size < 1.38] = .5
    pos = a[edge] + delta[edge] * frac[:, None]
    normal = delta[edge, ::-1] * [1, -1] / size[:, None]
    outside = sh.points(pos + normal*.77)
    inside = sh.points(pos - normal*.58)
    valid = sh.contains(inner, outside) & sh.contains(g, inside) & sh.contains(inner, sh.points(pos))
    valid &= sh.distance(g.exterior, inside) > .45
    # Leave space for the first furnishing bay and a full step outside.
    # Otherwise a salvaged fitting in a shallow bay can block the threshold.
    valid &= sh.contains(g, sh.points(pos - normal*(1.07 if stall else 1.35)))
    valid &= sh.contains(inner, sh.points(pos + normal*1.16))
    blocked, _ = rooms.query(outside, predicate='dwithin', distance=.44)
    valid[blocked] = False
    # A large tenant can extend from facade to facade, splitting the
    # playable shell. Its entrance needs to face the main remaining aisle.
    if g.area > .38 * inner.area:
        aisle = largest(inner.difference(g.buffer(.45, quad_segs=2)))
        if aisle is None:
            return None
        valid &= sh.contains(aisle, outside)
    if not valid.any():
        return None
    score = np.minimum(6, size) + np.minimum(2, np.minimum(frac, 1-frac)*size)
    near, _ = halls.query(outside, predicate='dwithin', distance=.28)
    if require_hall:
        common = np.zeros(len(valid), dtype=bool)
        common[near] = True
        valid &= common
        if not valid.any():
            return None
    score[near] += 15
    far = sh.points(pos + normal*1.60)
    open_ahead = sh.contains(inner, far)
    blocked, _ = rooms.query(far, predicate='dwithin', distance=.48)
    open_ahead[blocked] = False
    score[open_ahead] += 4
    explicit = opening >= 0
    error = np.hypot(*(pos[explicit] - points[opening[explicit]]).T)
    score[explicit] += 30 + np.minimum(5, widths[opening[explicit]]) - error*6
    score[~valid] = -1
    # In a short or irregular unit the fallback counter sits 411 mm
    # inside a side wall. A nominally free doorway can graze its corner.
    # Check the swept approach against nearby possible bays only.
    bays = np.flatnonzero(lengths >= 1.17)
    axis = delta[bays] / lengths[bays, None]
    inward = axis[:, ::-1] * [-1, 1]
    center = a[bays] + delta[bays]*.5 + inward*.411
    extent = np.minimum(.74, (lengths[bays]-.399)*.5)
    while True:
        best = score.argmax()
        if score[best] < 0:
            return None
        # A nearby partition can cross the jamb even if both endpoints
        # are free. Check the short swept line against other units only.
        walk = sh.LineString(pos[best] + np.array([[-.52], [.52]])*normal[best])
        if any(rooms.geometries[i] is not g for i in
               rooms.query(walk, predicate='dwithin', distance=.42)):
            score[best] = -1
            continue
        offset = pos[best] - center
        d2 = np.einsum('ij,ij->i', offset, offset)
        near = (bays != edge[best]) & (d2 >= 1.17**2) & (d2 <= 1.67**2)
        if near.any():
            q = offset[near] - normal[best]*.52
            x = np.maximum(0, abs(np.einsum('ij,ij->i', q, axis[near])) - extent[near])
            z = np.maximum(0, abs(np.einsum('ij,ij->i', q, inward[near])) - .212)
            if np.any(x*x + z*z < .26**2):
                score[best] = -1
                continue
        return int(edge[best]), float(frac[best]), int(opening[best])


def osm_conflicts(rows):
    obstacles = []
    for tag, _, _, _, _, _, geom in rows:
        if tag in (ROOM, WALL, PATH, HALL):
            obstacles.append(geom.buffer(.25) if tag in (WALL, PATH) else geom)
    return sh.STRtree(obstacles)


def overlaps(g, tree):
    for i in tree.query(g, predicate='intersects'):
        other = tree.geometries[i]
        if g.intersection(other).area > max(.35, min(g.area, other.area)*.035):
            return True
    return False


def add_record(tag, idx, space, level, g, name='', edge=0, frac=0):
    points = g.exterior.coords[:-1] if g.geom_type == 'Polygon' else g.coords
    return tag, record(tag, idx, [(x, 0, z) for x, z in points], space, level+512, edge, frac, name)


def compile_venue_floor(f, shell, level, rows):
    """Return original OSM rows minus bound POIs, and new packed features."""
    if f.compiled is not None:
        consumed, output, stats = f.compiled
        f.outlines[0][0].stats.update(stats)
        return [r for i, r in enumerate(rows) if i not in consumed], output
    original = osm_conflicts(rows)
    candidates = []
    by_area = sh.STRtree([r[-1] for r in f.rooms])
    accepted = set()
    for j, r in enumerate(f.rooms):
        source, _, _, _, g = r
        if overlaps(g, original):
            source.stats['osm_precedence'] += 1
            continue
        if any(i in accepted and g.intersection(by_area.geometries[i]).area >
               max(.35, min(g.area, by_area.geometries[i].area)*.035)
               for i in by_area.query(g, predicate='intersects')):
            source.stats['duplicate'] += 1
            continue
        accepted.add(j)
        candidates.append(r)
    obstacles = sh.STRtree([r[-1] for r in candidates] + [r[-1] for r in rows if r[0] == ROOM])
    halls = sh.STRtree([p for _, p in f.halls] + [r[-1] for r in rows if r[0] in (HALL, PATH)])
    # Keep OSM doors first for tie-breaking and for the original floor pass.
    osm = [(idx, p, 6., False) for tag, idx, _, _, _, _, p in rows if tag == OPENING and p.geom_type == 'Point']
    opening = osm + f.doors
    doors = sh.STRtree([entry[1] for entry in opening])
    points = sh.get_coordinates(doors.geometries)
    widths = np.array([entry[2] for entry in opening])
    tenants = [i for i, r in enumerate(rows) if r[0] == TENANT and r[5]]
    poi = sh.STRtree([rows[i][-1] for i in tenants])
    consumed = set()
    kept = set()
    output = []
    effective = shell
    outlines = []
    # Do not let a single wing or an outline with a courtyard replace the
    # whole playable footprint. Smaller fragments are informational only.
    if not any(r[0] == LEVEL for r in rows):
        parts = [(title, p) for _, title, geom in f.outlines for p in polygons(geom) if p.area > 12]
        for title, p in parts:
            # The reader measures the serialized exterior, without holes.
            # A large ring surrounding an atrium can otherwise clip a wing.
            g = game_ring(p)
            if g is None:
                continue
            if g.area > .54*shell.area and (len(parts) != 1 or p.interiors or rows or
                                             p.area < .88*shell.area or len(polygons(p.buffer(-.5))) != 1):
                continue
            if g.area > .55*shell.area:
                effective = g
            outlines.append(add_record(LEVEL, stable_id(g.wkb_hex), 0, level, g, title))
    inner = free_space(effective)
    for source, idx, space, name, g in candidates:
        stall = source.category == 'governmentfacility' and space <= 8 and g.area < 6
        front = frontage(g, inner, obstacles, halls, doors, points, widths, stall, require_hall=space == 14)
        if front is None:
            source.stats['no_front'] += 1
            continue
        edge, fraction, selected = front
        # Mixed residential blocks often have independent street shops on
        # either side of private cores. Guessing inward entrances on these
        # footprints can wall one lobby off from the others. Require a
        # surveyed, viable pedestrian opening for every such unit.
        if source.category == 'resort' and selected < 0:
            source.stats['unverified_frontage'] += 1
            continue
        if selected >= 0:
            kept.add(selected)
            source.stats['surveyed_doors'] += 1
        # Only a contained POI is evidence for a particular shop. Never
        # assign a neighbouring brand by nearest centre or cross-floor order.
        if space <= 8:
            matches = [tenants[i] for i in poi.query(g, predicate='contains')
                       if tenants[i] not in consumed and rows[tenants[i]][2] <= 8]
            if matches:
                best = min(matches, key=lambda i: (not rows[i][4], g.centroid.distance(rows[i][-1]), i))
                tenant = rows[best]
                if generic(name) or tenant[4] or normalized(name) == normalized(tenant[5]):
                    name, space = tenant[5], tenant[2]
                    consumed.add(best)
                    source.stats['osm_names'] += 1
        output.append(add_record(ROOM, idx, space, level, g, name, edge, fraction))
        source.stats['rooms'] += 1
        if space <= 8:
            source.stats['shops'] += 1
            if not generic(name):
                source.stats['named_shops'] += 1
    for i, (idx, p, _, principal) in enumerate(opening):
        if i < len(osm):
            continue
        if i in kept or (principal and shell.boundary.distance(p) < 3 and
                         len(halls.query(p, predicate='dwithin', distance=1.2))):
            output.append(add_record(OPENING, idx, 0, level, p))
    for idx, p in f.halls:
        output.append(add_record(HALL, idx, 0, level, p))
    for idx, space, p in f.lifts:
        output.append(add_record(LIFT, idx, space, level, p))
    output.extend(outlines)
    return [r for i, r in enumerate(rows) if i not in consumed], output


def sha256(filename):
    with filename.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def read_cache(key, fingerprint):
    try:
        with key.open('rb') as stream:
            if stream.readline().strip() == fingerprint.encode():
                return pickle.load(stream)
    except (FileNotFoundError, EOFError, pickle.UnpicklingError):
        pass
    return None


def save_cache(key, fingerprint, result):
    with NamedTemporaryFile(dir=key.parent, suffix='.tmp', delete=False) as stream:
        stream.write(fingerprint.encode() + b'\n')
        pickle.dump(result, stream, protocol=5)
    Path(stream.name).replace(key)


def cache_floor(f, shell, level, rows):
    # Store only the index of a bound OSM POI, never another copy of the
    # original survey. Apply the per-floor counters once at final assembly.
    source = f.outlines[0][0]
    original = source.stats.copy()
    keep, records = compile_venue_floor(f, shell, level, rows)
    retained = {id(r) for r in keep}
    consumed = frozenset(i for i, r in enumerate(rows) if id(r) not in retained)
    f.compiled = consumed, records, source.stats - original
    source.stats = original


def prepare_venue(filename, identity, info, polys, tree, osm_floors, cache, prepared):
    name, category, checksum = identity
    if cache is not None:
        key = filename.stem + '.pickle'
        fingerprint = hashlib.sha256(json.dumps(identity).encode()).hexdigest()
        ready = read_cache(prepared / key, fingerprint)
        if ready is not None:
            return ready
        projected = read_cache(cache / key, checksum)
        if projected is None:
            projected = extract(filename)
            save_cache(cache / key, checksum, projected)
    else:
        projected = extract(filename)
    decks, stats = projected
    source = Source(name, category, stats)
    local = defaultdict(lambda: defaultdict(Floor))
    for deck in decks.values():
        attach(deck, source, info, polys, tree, local)
    attached = {(j, l): f for j, floors in local.items() for l, f in floors.items()}
    if cache is not None:
        for (j, level), f in attached.items():
            shell = polys[j]
            cache_floor(f, shell if shell.is_valid else sh.make_valid(shell),
                        level, osm_floors.get(j, {}).get(level, []))
        save_cache(prepared / key, fingerprint, (source, attached))
    return source, attached


def import_venues(info, polys, meta, osm_floors, cache=None, replay=None):
    if not venues.INDEX.is_file():
        raise FileNotFoundError('Offline venue import needs raw/index.json. Use --osm-only to omit venues.')
    catalogue = sorted((i for i in venues.catalogue() if i['Type'] != 'trainstation'),
                       key=lambda i: i['Venue_ID'])
    # Snapshot complete ZIPs before processing. Ignore the downloader's .tmp
    # files and never include signed download links in reports or manifests.
    available = [i for i in catalogue if venues.path(i).is_file()]
    files = {'blocks': sha256(Path('data/blocks.hk')), 'osm': sha256(Path('raw/hong-kong-latest.osm.pbf'))}
    expected = None
    if replay:
        expected = json.loads(replay.read_text())
        if expected['inputs'] != files:
            raise ValueError('Snapshot does not match local blocks or OSM extract')
        available = [i for i in available if venues.path(i).stem in expected['archives']]
        if len(available) != len(expected['archives']):
            raise ValueError('Missing local venue archive(s) required by snapshot')
    print('Local non-station archives', len(available), '/', len(catalogue), flush=True)
    if not available:
        raise FileNotFoundError('No local venue archives. Use --osm-only to omit venues.')
    prepared = None
    if cache is not None:
        # The outer directory identifies the IMDF decoder and projection.
        # A new OSM extract or block atlas must also invalidate assignments.
        code = digest([Path(__file__).with_name(s) for s in
                       ('venue_import.py', 'interiors.py', 'osm.py', 'city.py')])
        token = hashlib.sha256((code + files['blocks'] + files['osm']).encode()).hexdigest()
        prepared = cache / ('merged-' + token[:20])
        prepared.mkdir(exist_ok=True, parents=True)
    tree = sh.STRtree(polys)
    additions = defaultdict(dict)
    sources = []
    archives = {}
    for pos, item in enumerate(available, 1):
        filename = venues.path(item)
        name = label({'en': item['Venue_Eng_name'], 'zh': item['Venue_Chi_name']})
        checksum = sha256(filename)
        identity = [name, item['Type'], checksum]
        if expected and identity != expected['archives'][filename.stem]:
            raise ValueError('Input changed for ' + name)
        try:
            source, attached = prepare_venue(filename, identity, info, polys, tree, osm_floors, cache, prepared)
        except (BadZipFile, json.JSONDecodeError, UnicodeDecodeError, OSError) as exc:
            if replay:
                raise
            print('Rejected', name, type(exc).__name__, flush=True)
            continue
        archives[filename.stem] = identity
        sources.append(source)
        for (j, level), f in attached.items():
            if level in additions[j]:
                additions[j][level].extend(f)
            else:
                additions[j][level] = f
        if pos % 25 == 0:
            print('Projected', pos, '/', len(available), flush=True)
    for j, floors in additions.items():
        dominant = Counter((s.name, s.category) for f in floors.values() for s, _, _ in f.outlines)
        (name, category), _ = dominant.most_common(1)[0]
        score, use, top, below, title = meta.get(j, (0, 0, 0, 0, ''))
        inferred = {'shoppingcenter': MALL, 'hotel': HOTEL, 'healthcarefacility': MEDICAL}.get(category, OFFICE)
        # The catalogue groups factories and commercial podia with office
        # complexes. Keep the programme appropriate to this particular part.
        if category == 'businesscampus' and re.search(r'\b(?:INDUSTRIAL|FACTORY|WAREHOUSE)\b', name.upper()):
            inferred = INDUSTRY
        elif re.search(r'\b(?:SCHOOL|COLLEGE|UNIVERSITY)\b', name.upper()):
            inferred = SCHOOL
        elif category == 'businesscampus' and info[j][4] == 2 and any(
                sum(r[2] <= 8 for r in f.rooms) >= 5 for f in floors.values()):
            inferred = MALL
        # Keep OSM's type and surveyed height when present. A labelled
        # shopping podium can sit under a separately modelled tower.
        mapped = any(row[0] == ROOM for rows in osm_floors.get(j, {}).values() for row in rows)
        if not use or (category == 'shoppingcenter' and info[j][4] == 2 and not mapped):
            use = inferred
        meta[j] = score, use, top, below, title or name
    if not additions:
        raise ValueError('No usable public observations in selected IMDF archives')
    return additions, sources, catalogue, available, dict(inputs=files, archives=archives)


def report(result, info, filename):
    additions, sources, catalogue, available, snapshot = result
    stats = Counter()
    for source in sources:
        stats.update(source.stats)
    retained = [s for s in sources if s.levels]
    mapped = {key for source in retained for key in source.levels}
    totals = dict(catalogue=len(catalogue), local=len(available), processed=len(sources),
                  venues=len(retained), venues_with_rooms=sum(s.stats['rooms'] > 0 for s in sources),
                  parts=len({j for j, _ in mapped}), floors=len(mapped), **stats)
    print('Venue totals', totals, flush=True)
    snapshot['coverage'] = totals
    snapshot['categories'] = dict(eligible=Counter(i['Type'] for i in catalogue),
                                  local=Counter(i['Type'] for i in available),
                                  attached=Counter(s.category for s in retained))
    if filename:
        data = dict(totals=totals, merged=snapshot['merged'], **snapshot['categories'],
                    venues=[dict(name=s.name, category=s.category, stats=s.stats,
                                 levels=[[info[j][1], l, title] for (j, l), title in sorted(s.levels.items())])
                            for s in sources])
        filename.parent.mkdir(parents=True, exist_ok=True)
        filename.write_text(json.dumps(data, ensure_ascii=False, indent=2, sort_keys=True) + '\n')


def write_manifest(snapshot, output, filename):
    snapshot['indoor_sha256'] = sha256(output)
    filename.parent.mkdir(parents=True, exist_ok=True)
    tmp = filename.with_suffix('.tmp')
    tmp.write_text(json.dumps(snapshot, ensure_ascii=False, sort_keys=True, indent=1) + '\n')
    tmp.replace(filename)
