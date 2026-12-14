"""Reproject the three scheduled OSM ferry ways and reserve passing lanes.

Run from the root with the same PBF as tools/mobility.py. The release
ships the resulting small waypoint arrays and has no GIS dependency.
"""
from pathlib import Path

import numpy as np
import osmium as osm

from geo import xy


WAYS = (306649135, 306649158, 224759247)


def fairway(p, sign):
    # Both services use the Western Fairway. Separate their routes until
    # the Peng Chau track branches west, keeping each original berth.
    tangents = np.gradient(p, axis=0)
    normals = tangents[:, ::-1]*[-1, 1]/np.linalg.norm(tangents, axis=1)[:, None]
    x, z = p.T
    start = np.clip((3350-z)/195, 0, 1)
    finish = np.clip((4900+x)/1000, 0, 1)
    weight = start*start*(3-2*start)*finish*finish*(3-2*finish)
    return p + normals*(sign*24*weight[:, None])


def controls(uid, p):
    # Replace the centreline endpoints with the physical berth axes and
    # clear approach lengths in src/ferry_routes.hpp. Cat ways start at
    # the island in this extract. The crossing to Kowloon runs outbound.
    if uid == WAYS[0]:
        p = fairway(p[::-1], -1)[4:62].copy()
        # Clear the breakwater and retain at least a full beam of water
        # on the island side of the final turn into Cheung Chau harbour.
        p[-8:-1] += [-7, 18]
        p[-5:-2] += [-8, 20]
        p[-1] += [-6, 11]
    elif uid == WAYS[1]:
        p = fairway(p[::-1], 1)
        # Lead into the southern face of Peng Chau pier from open water.
        p = np.vstack((p[6:49], [-13248, 4076], [-13275, 3960], [-13267, 3900]))
    else:
        p = p[4:11]
    return p


def main():
    source = osm.FileProcessor('raw/hong-kong-latest.osm.pbf').with_locations()
    source = source.with_filter(osm.filter.EntityFilter(osm.osm.WAY))
    source = source.with_filter(osm.filter.TagFilter(('route', 'ferry')))
    paths = {w.id: np.column_stack(xy(*np.array([(n.lon, n.lat) for n in w.nodes]).T))
             for w in source if w.id in WAYS}
    if [len(paths[i]) for i in WAYS] != [63, 54, 16]:
        raise ValueError('Survey has changed. Check the berth and harbour joins.')
    lines = ['#pragma once', '// Ferry centrelines in HK1980 metres relative to 835000 E, 820000 N.',
             '// Derived from OpenStreetMap ways 306649135, 306649158, 224759247.',
             'namespace ferry { namespace course {']
    for uid in WAYS:
        p = controls(uid, paths[uid])
        lines.append('inline constexpr vec2 way'+str(uid)+'[]={')
        for j in range(0, len(p), 4):
            lines.append(' '+''.join('{%.2ff,%.2ff},' % (x, z) for x, z in p[j:j+4]))
        lines.append('};')
    lines.append('}}')
    Path('src/ferry_courses.hpp').write_text('\n'.join(lines)+'\n')


if __name__ == '__main__':
    main()
