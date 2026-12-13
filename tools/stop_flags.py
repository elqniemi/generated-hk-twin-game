"""Pack stop furniture, route tags and destinations from the street PBF.

Only explicit stop memberships become route labels. There is no live
schedule. The station name itself already travels with each street point.
"""
from collections import Counter, defaultdict
from pathlib import Path
import pickle
import re
import sys

import osmium as osm

from geo import xy, record, tile, pack

PBF = Path('raw/hong-kong-latest.osm.pbf')
CACHE = Path('raw/osm-stops.pickle')


class Extract(osm.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.stops = {}
        self.lines = defaultdict(set)
        self.destinations = defaultdict(set)
        self.relations = Counter()

    def node(self, n):
        if len(n.tags) and n.tags.get('highway') == 'bus_stop':
            self.stops[n.id] = (dict(n.tags), xy(n.location.lon, n.location.lat))

    def relation(self, r):
        t = r.tags
        if t.get('route') not in ('bus', 'minibus', 'coach', 'trolleybus'):
            return
        ref = t.get('ref')
        self.relations[t.get('route'), t.get('operator:en', t.get('operator'))] += 1
        if not ref:
            return
        for m in r.members:
            if m.type == 'n' and m.ref in self.stops:
                self.lines[m.ref].add(ref)
                self.destinations[m.ref].add((ref, t.get('to:en'), t.get('to:zh'), t.get('to')))


def operator(t):
    line = (t.get('network') or t.get('operator:en') or t.get('operator') or '').upper()
    if 'KMB' in line or '九巴' in line: return 1
    if 'CTB' in line or 'CITY' in line or '城巴' in line: return 2
    if 'LWB' in line or 'LONG WIN' in line: return 3
    if 'MTR' in line or '港鐵' in line: return 4
    if 'NLB' in line or 'LANTAO' in line: return 5
    if 'GMB' in line or 'LIGHT BUS' in line or '小巴' in line: return 6
    return 0


def text(s):
    return ' '.join((s or '').replace('|',' ').replace('~',' ').replace(';',' / ').split())


def destination(en, zh, fallback):
    en, zh, fallback = map(text, (en, zh, fallback))
    if not (en or zh) and fallback:
        both = re.fullmatch(r'(.+?)[ ]+([A-Za-z].+)', fallback)
        if both and re.search(r'[一-鿿]', both[1]):
            zh, en = both.groups()
        elif re.search(r'[一-鿿]', fallback): zh = fallback
        else: en = fallback
    return (zh+'|'+en).strip('|')


def build():
    if '--cache' not in sys.argv or not CACHE.exists():
        r = Extract()
        r.apply_file(str(PBF))
        pickle.dump((r.stops, r.lines, r.destinations, r.relations), CACHE.open('wb'))
    stops, lines, dest, relations = pickle.load(CACHE.open('rb'))
    assert len({i & 0xffffffff for i in stops}) == len(stops)
    tiles = defaultdict(bytearray)
    counts = Counter()
    # Standing on a platform at a terminus does not mean the adjacent
    # service has its own canopy. Merge overlapping shelter observations.
    roofs = defaultdict(list)
    for idx, (t,(x,z)) in sorted(stops.items()):
        counts['stops'] += 1
        route = [text(s) for s in re.split('[;,]', t.get('route_ref',''))]
        route += sorted(lines.get(idx, ()))
        route = list(dict.fromkeys(r for r in route if re.fullmatch(r'[A-Za-z0-9+()/ -]{1,10}',r)))
        byline = defaultdict(set)
        for ref,en,zh,to in dest.get(idx, ()):
            if name := destination(en,zh,to): byline[ref].add(name)
        # Multiple termini on a branch have no single destination. In
        # that case the sign displays only the verified route number.
        notice = []
        for ref in route:
            names = byline[ref]
            caption = next(iter(names)) if len(names) == 1 else ''
            notice.append(ref+'~'+caption)
            if caption: counts['destinations'] += 1
        if notice: counts['route flags'] += 1
        counts['memberships'] += len(notice)
        stop_id = text(t.get('ref') or t.get('ref:ctb') or t.get('ref:kmb') or t.get('local_ref'))
        i,j = int(x//5),int(z//5)
        roof = t.get('shelter')=='yes'
        if roof:
            near = any((x-a)**2+(z-b)**2 < 4.12**2
                       for u in range(i-1,i+2) for v in range(j-1,j+2)
                       for a,b in roofs[u,v])
            if not near:
                roofs[i,j].append((x,z))
                counts['shelters'] += 1
            else:
                counts['shared'] += 1
                roof=False
        bench = t.get('bench') in ('yes','seats')
        flag = int(roof) | (int(bench)<<1) | (int(t.get('tactile_paving')=='yes')<<2)
        label = ';'.join([stop_id,*notice])
        tiles[tile(x,z)] += record(19, idx, [(x,0,z)], operator(t), flag, name=label)
    print(dict(counts), 'OSM route relations', sum(relations.values()))
    pack('data/stops.hk', tiles)


if __name__ == '__main__':
    build()
