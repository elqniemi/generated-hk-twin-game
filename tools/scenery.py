"""Index distant owners of outdoor paths, streets, buildings and trail furniture.

Most scenery checks need only the nine neighbouring tiles. Several long
hiking trails are stored under their first point, kilometres from the other
end. Retain the extra tile references, without another copy of the geometry.
Run with Python 3 from the project root after regenerating the source packs.
"""
from collections import defaultdict
from pathlib import Path
import math
import struct
import zlib
from feature_bytes import expand_page


TILE = 160
HALO = 40  # Includes the widest carriageway and the largest crown search.
DIRECTORY = struct.Struct("<hhIII")
FEATURE = struct.Struct("<BBHIffHH")


def routes(pack):
    with open(f"data/{pack}.hk", "rb") as source:
        count, = struct.unpack("<I", source.read(4))
        for x, z, offset, size, _ in DIRECTORY.iter_unpack(source.read(DIRECTORY.size * count)):
            if x == -32768:
                continue  # Nature metadata.
            source.seek(offset)
            raw = zlib.decompress(source.read(size))
            if pack != "nature":
                raw = expand_page(raw)
            i = 1089 if pack == "nature" else 0
            while i < len(raw):
                kind, _, flags, _, _, _, n, label = FEATURE.unpack_from(raw, i)
                i += FEATURE.size + label
                assert kind != 7
                if (pack != "streets" or (kind == 2 and not flags & 64) or kind == 4):
                    yield x, z, struct.iter_unpack("<f4xf", raw[i:i+12*n])
                i += n * 12
                if kind == 1:
                    shops, = struct.unpack_from("<H", raw, i)
                    i += 2
                    for _ in range(shops):
                        length, = struct.unpack_from("<H", raw, i+7)
                        i += 9 + length


def owners():
    extra = defaultdict(set)
    for name in ("paths", "streets", "nature", "blocks"):
        for x, z, points in routes(name):
            # Reject the common case without rounded tile division.
            x0, x1 = (x-1)*TILE+HALO, (x+2)*TILE-HALO
            z0, z1 = (z-1)*TILE+HALO, (z+2)*TILE-HALO
            if name == "blocks":
                # For a large polygon the interior can be outside the owner
                # neighbourhood, too. Index its complete bounding rectangle.
                vertices = list(points)
                if not vertices:
                    continue
                u, v = zip(*vertices)
                points = [(min(u), min(v)), (max(u), max(v))]
            previous = None
            for point in points:
                a, b = previous or point
                c, d = point
                previous = point
                if x0 < a < x1 and z0 < b < z1 and x0 < c < x1 and z0 < d < z1:
                    continue
                for u in range(math.floor((min(a,c)-HALO)/TILE), math.floor((max(a,c)+HALO)/TILE)+1):
                    for v in range(math.floor((min(b,d)-HALO)/TILE), math.floor((max(b,d)+HALO)/TILE)+1):
                        if abs(x-u) > 1 or abs(z-v) > 1:
                            extra[u,v].add((x,z))
    return extra


def write(links):
    # Same random-access directory as the source packs.
    directory, chunks = [], []
    offset = 4 + len(links) * DIRECTORY.size
    for (x,z), keys in sorted(links.items()):
        raw = b"".join(struct.pack("<hh", *key) for key in sorted(keys))
        data = zlib.compress(raw)
        directory.append(DIRECTORY.pack(x,z,offset,len(data),len(raw)))
        offset += len(data)
        chunks.append(data)
    path = Path("data/scenery.hk")
    temporary = path.with_suffix(".tmp")
    with temporary.open("wb") as target:
        target.write(struct.pack("<I", len(links)))
        target.writelines(directory)
        target.writelines(chunks)
    temporary.replace(path)
    print(len(links), "destination tiles,", sum(map(len, links.values())), "remote owners,", offset, "bytes")


if __name__ == "__main__":
    write(owners())
