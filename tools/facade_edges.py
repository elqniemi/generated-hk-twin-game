"""Coalesce coincident tower and podium frontages from the existing blocks pack.

The core building pack stays unchanged. Derived data is subject to the same
Lands Department and OpenStreetMap attribution and redistribution terms.
Run after a blocks.hk rebuild. No changes to the source shapes or heights.
"""
from pathlib import Path
import struct
import zlib
from feature_bytes import expand_page

import numpy as np
import shapely as sh


def fronts(path):
    # Scan the directory once instead of rereading it for every tile.
    with path.open("rb") as f:
        n, = struct.unpack("<I", f.read(4))
        for _, _, offset, size, _ in struct.iter_unpack("<hhIII", f.read(n * 16)):
            f.seek(offset)
            data = expand_page(zlib.decompress(f.read(size)))
            pos = 0

            def read(fmt):
                nonlocal pos
                result = struct.unpack_from("<" + fmt, data, pos)
                pos += struct.calcsize("<" + fmt)
                return result

            def label():
                nonlocal pos
                length, = read("H")
                pos += length
                return data[pos - length:pos]

            while pos < len(data):
                tag, style, _, fid, base, top, count = read("BBHIffH")
                if tag != 1:
                    raise ValueError("unexpected record in blocks.hk")
                label()
                p = np.frombuffer(data, dtype="<f4", count=count * 3, offset=pos).reshape(-1, 3)
                pos += 12 * count
                shops = [(*read("HfB"), label()) for _ in range(read("H")[0])]
                if style == 3 or style >= 10:
                    continue
                for i in np.flatnonzero(p[:, 1]):
                    x, _, z = p[i]
                    u, _, v = p[(i + 1) % count]
                    names = [s[1:] for s in shops if s[0] == i]
                    yield (fid, int(i)), base, top, names, (x, z), (u, v)


def build(records):
    a = np.array([r[4] for r in records], dtype="f8")
    b = np.array([r[5] for r in records], dtype="f8")
    tree = sh.STRtree(sh.linestrings(np.stack([a, b], axis=1)))
    i, j = tree.query(sh.points((a + b) * .5), predicate="dwithin", distance=.39)
    length = np.linalg.norm(b - a, axis=1)
    d = (b - a) / np.maximum(length[:, None], .001)
    normal = d[:, ::-1] * [1, -1]
    # The longest continuous frontage owns the display. Strict ordering on
    # (length, index) also makes multi-part coincidences acyclic.
    mask = ((d[i] * d[j]).sum(axis=1) > .998) & (
        (length[i] < length[j]) | ((i < j) & (length[i] == length[j])))
    i, j = i[mask], j[mask]
    start = ((a[i] - a[j]) * d[j]).sum(axis=1)
    end = ((b[i] - a[j]) * d[j]).sum(axis=1)
    ds = abs(((a[i] - a[j]) * normal[j]).sum(axis=1))
    de = abs(((b[i] - a[j]) * normal[j]).sum(axis=1))
    mask = (start > -.28) & (end < length[j] + .28) & (ds < .4) & (de < .4)
    owners = {}
    for src, dst in zip(i[mask], j[mask]):
        r, s = records[src], records[dst]
        if r[0][0] == s[0][0] or abs(r[1] - s[1]) > 1.2 or min(r[2], s[2]) - max(r[1], s[1]) < 3:
            continue
        old = owners.get(src, src)
        if (length[dst], dst) > (length[old], old):
            owners[src] = dst

    clips, labels = [], []
    for src, dst in sorted(owners.items()):
        r = records[src]
        height = records[dst][2]
        while dst in owners:
            dst = owners[dst]
            height = max(height, records[dst][2])
        clips.append(struct.pack("<IHf", *r[0], min(height, r[2])))
        # Move the observation to the surviving edge, preserving its projection
        # on the street and both name fields. t is measured a -> b, not b -> a.
        for t, kind, name in r[3]:
            p = a[src] + t * (b[src] - a[src])
            u = np.clip(np.dot(p - a[dst], d[dst]) / length[dst], 0, 1)
            labels.append(struct.pack("<IHfBH", *records[dst][0], u, kind, len(name)) + name)
    print(len(clips), "coincident fronts,", len(labels), "transferred labels")
    return struct.pack("<4sII", b"FEO1", len(clips), len(labels)) + b"".join(clips + labels)


if __name__ == "__main__":
    payload = build(list(fronts(Path("data/blocks.hk"))))
    Path("data/facade_edges.hk").write_bytes(payload)
    print(len(payload), "bytes")
