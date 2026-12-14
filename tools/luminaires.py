"""Match lamp serials to the fitted survey and compile a compact night index.

Run from the root after streetscape, highways, scenery, traffic and terrain.
The input order is also the order of the lamp marks in streetscape.hk.
"""
import argparse
import csv
from collections import defaultdict
from pathlib import Path
import struct
import subprocess
import zlib

import numpy as np
from geo import T, pack, xy


def serial(name):
    value = 0
    assert 1 <= len(name) <= 6
    for ch in name:
        value = value * 37 + 1 + int(ch, 36)
    return value


def inventory():
    with open("raw/surface/lamps.csv", encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    lon = np.array([float(r["Longitude"]) for r in rows])
    lat = np.array([float(r["Latitude"]) for r in rows])
    positions = np.rint(np.column_stack(xy(lon, lat)) * 50).astype(np.int32)
    groups = defaultdict(list)
    for (x, z), row in zip(positions, rows):
        # The inventory specifies the post number and location, not the
        # lamp model. Give a street one coherent, deterministic fitting.
        number = serial(row["Lamp Post Number"])
        street = (row["District"] + "|" + row["Location"]).encode()
        model = zlib.crc32(street) & 7
        u, v = divmod(int(x), T * 50)
        w, y = divmod(int(z), T * 50)
        groups[u, w].append((v, y, number, model))
    return groups


def coalesce(poses):
    # Some serials have coincident 2D coordinates. Keep both records and
    # their original location. Render just one support where the 28 cm
    # base plates would overlap, even across a survey tile seam.
    occupied = defaultdict(list)
    for i, (x, z, u, v, _, _, level) in enumerate(poses.tolist()):
        if level == 7:
            continue
        a, b = x * T * 50 + u, z * T * 50 + v
        cx, cz = a // 14, b // 14
        if any((p - a) ** 2 + (q - b) ** 2 < 14 ** 2
               for tx in range(cx - 1, cx + 2)
               for tz in range(cz - 1, cz + 2)
               for p, q in occupied.get((tx, tz), ())):
            poses[i, 6] = 6
        else:
            occupied[cx, cz].append((a, b))


def compile_lamps(poses):
    groups = inventory()
    count = sum(map(len, groups.values()))
    assert poses.shape == (count, 7)
    coalesce(poses)
    keys = bytearray()
    anchors = np.empty((2, count), dtype="<u2")
    labels = np.empty(count, dtype="<u4")
    aim = np.empty((2, count), dtype=np.uint8)
    i = 0
    for (x, z), lamps in sorted(groups.items()):
        keys += struct.pack("<hhI", x, z, i)
        for u, v, number, model in lamps:
            a, b, q, r, yaw, reach, level = poses[i].tolist()
            if (a, b, q, r) != (x, z, u, v):
                raise ValueError(f"serial and street surveys disagree at {(x, z, u, v)}")
            anchors[:, i] = (u, v)
            labels[i] = number
            aim[:, i] = (yaw, (level << 5) | (reach << 3) | model)
            i += 1
    assert len(set(labels)) == count
    # Compress columns as planes. Nearby serials share most significant
    # bytes. Separating them keeps the small night index cheap to unpack.
    pack("data/luminaires.hk", {
        (0, 0): keys,
        (0, 1): anchors.tobytes() + aim.tobytes(),
        (0, 2): labels.view(np.uint8).reshape(-1, 4).T.tobytes(),
    })
    live = poses[:, 6] < 5
    print(count, "lamp IDs,", live.sum(), "clear mounts, arms by reach",
          np.bincount(poses[live, 5]))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--fit", type=Path, default=Path("build/harbour_lamp_fit"))
    args = cli.parse_args()
    output = subprocess.check_output([args.fit])
    compile_lamps(np.loadtxt(output.splitlines(), dtype=np.int32))
