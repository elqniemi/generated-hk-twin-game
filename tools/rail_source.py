"""Extract the OSM rail relations and their complete way geometry.

The pickle is a local build intermediate. Only pass trusted files generated
here to rail.py. The release database is data/rail.hk, not the raw PBF.
"""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
from pathlib import Path
import pickle
import time
from urllib.error import HTTPError
from urllib.parse import urlencode
from urllib.request import urlopen

import numpy as np
import osmium as osm

class Relations(osm.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.relations = {}
        self.want = set()

    def relation(self, r):
        if r.tags.get('route') in ('train', 'subway', 'light_rail', 'railway', 'monorail', 'tram'):
            members = [(m.type, m.ref, m.role) for m in r.members]
            self.relations[r.id] = (dict(r.tags), members)
            self.want.update(ref for kind, ref, role in members if kind == 'w')


class Geometry(osm.SimpleHandler):
    def __init__(self, want):
        super().__init__()
        # geo also loads terrain for the city compiler. A departure-board
        # comparison should work without any raw city data.
        from geo import xy
        self.project = xy
        self.ways = {}
        self.want = want
        self.incomplete = set()

    def way(self, w):
        if w.id not in self.want and w.tags.get('railway') not in ('rail', 'subway', 'light_rail'):
            return
        if len(w.nodes) < 2 or not all(n.location.valid() for n in w.nodes):
            # Joining just the valid nodes can create a fictitious chord
            # across a clipped extract. Leave the gap for the graph check.
            self.incomplete.add(w.id)
            return
        pts = [(n.lon, n.lat) for n in w.nodes]
        x, z = self.project(*map(np.array, zip(*pts)))
        self.ways[w.id] = (dict(w.tags), np.column_stack([x, z]))


def extract(source, output):
    with osm.io.Reader(str(source), osm.osm.osm_entity_bits.NOTHING) as f:
        timestamp = f.header().get('osmosis_replication_timestamp')
    with source.open('rb') as f:
        digest = hashlib.file_digest(f, 'sha256').hexdigest()
    print(source, timestamp, 'sha256', digest, flush=True)
    relations = Relations()
    relations.apply_file(str(source))
    for i, (t, m) in relations.relations.items():
        if t.get('route') not in ('tram', 'light_rail'):
            print(i, t.get('ref'), t.get('name:en', t.get('name')), t.get('from'), t.get('to'), len(m))
    geometry = Geometry(relations.want)
    geometry.apply_file(str(source), locations=True)
    if geometry.incomplete:
        print('Skipped incomplete ways', sorted(geometry.incomplete))
    pending = output.with_suffix(output.suffix + '.tmp')
    with pending.open('wb') as f:
        pickle.dump((relations.relations, geometry.ways), f)
    pending.replace(output)
    print(output, len(relations.relations), 'relations,', len(geometry.ways), 'ways')


def predictions(line, station):
    # One request per line and station, including both directions. The normal
    # offline build never calls this API. A point-in-time departure board
    # cannot establish all possible terminal or event-day assignments.
    url = 'https://rt.data.gov.hk/v1/transport/mtr/getSchedule.php?'
    endpoint = url + urlencode(dict(line=line, sta=station))
    for attempt in range(3):
        time.sleep(3.2)
        try:
            with urlopen(endpoint, timeout=15) as response:
                return json.load(response)
        except HTTPError as error:
            if error.code != 429 or attempt == 2:
                raise
            delay = error.headers.get('Retry-After', '')
            time.sleep(max(60 * (attempt + 1), int(delay) if delay.isdigit() else 0))


def audit_platforms(qa, output, fetch=predictions):
    """Compare stop references to public Next Train observations. No pack edits."""
    routes = defaultdict(list)
    with qa.open(newline='') as f:
        for branch, direction, _, code, number, *_ in csv.reader(f):
            routes[branch, direction].append((code, number))
    departures = defaultdict(lambda: defaultdict(set))
    for (branch, direction), stops in routes.items():
        line = {'TKS': 'TKL', 'LMC': 'EAL', 'RAC': 'EAL'}.get(branch, branch)
        for code, number in stops[:-1]:
            departures[line, code]['UP' if direction == 'UT' else 'DOWN'].add(number)
    totals = defaultdict(int)
    with output.open('w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['line', 'station', 'direction', 'model', 'observed', 'source_time_hkt', 'result'])
        for (line, code), directions in sorted(departures.items()):
            try:
                body = fetch(line, code)
            except (OSError, ValueError) as error:
                print(line, code, error, flush=True)
                body = {}
            records = (body.get('data') or {}).get(line + '-' + code, {})
            for direction, model in sorted(directions.items()):
                observed = {p for train in records.get(direction, []) if train.get('valid') == 'Y'
                            for p in str(train.get('plat', '')).split('/') if p}
                result = 'unknown' if not observed else 'seen' if model <= observed else 'review'
                writer.writerow([line, code, direction, '/'.join(sorted(model)), '/'.join(sorted(observed)),
                                 body.get('sys_time', ''), result])
                totals[result] += 1
            f.flush()
    print(output, len(departures), 'line/station pairs', dict(totals))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, default=Path('raw/hong-kong-latest.osm.pbf'))
    parser.add_argument('--output', type=Path)
    parser.add_argument('--audit-platforms', type=Path, metavar='QA_CSV',
                        help='query MTR Next Train for a platform comparison instead of extracting OSM')
    args = parser.parse_args()
    if args.audit_platforms:
        audit_platforms(args.audit_platforms, args.output or Path('raw/rail_platform_check.csv'))
    else:
        extract(args.source, args.output or Path('raw/routes.pickle'))
