"""Build the surveyed landmark pack. See docs/landmarks.md for sources.

    python tools/landmarks.py build

Use a curated correspondence between published parts and blocks. Choosing
the nearest 3DS filename is unreliable at a shared podium or a sheet seam.
"""
import argparse
import io
import json
from pathlib import Path
import struct
import subprocess
import time
import zlib

import numpy as np
from PIL import Image

import spatial
from bit_terrain import load3ds
from geo import pack, record
from inspect_tile import all_tiles
from landmarks_catalog import MODELS, SITES
from landmarks_lod import compact, dilate, normals, reproject, simplify


CACHE = Path('raw/landmark4-cache')
ORIGINAL = spatial.ROOT


class Survey(spatial.Sheet):
    """Reuse the terrain pass's local files without writing into its cache."""

    def range(self, lo, hi):
        # The largest skins can take longer than a terrain member. One
        # bounded request per member. Sheet.get also checks size and CRC.
        if self.start <= lo and self.start + len(self.buf) >= hi:
            return self.buf[lo - self.start:hi - self.start]
        time.sleep(.65)
        # Let Sheet.get retry a transient 502 or 503 once with adjusted
        # bounds, as in the shared spatial reader.
        proc = subprocess.run([
            'curl', '-fsSL', '--connect-timeout', '12', '--max-time', '480',
            '--max-filesize', '20000000', '--range', f'{lo}-{hi - 1}', self.url],
            capture_output=True)
        if proc.returncode:
            raise RuntimeError(proc.stderr.decode('utf-8', 'replace').strip())
        return proc.stdout

    def directory(self):
        table = ORIGINAL / '3DS' / self.name / 'full.json'
        if table.exists():
            self.records = json.loads(table.read_text())
        else:
            self.read(full=True)


def source(sheet, member, crc, assets, offline):
    if crc in assets:
        path = assets[crc]
    else:
        path = CACHE / '3DS' / sheet / member
        if not path.exists():
            if offline:
                raise FileNotFoundError(path)
            s = Survey(spatial.index()[sheet], '3DS')
            s.directory()
            if member not in s.records or s.records[member][-1] != crc:
                raise ValueError(f'{sheet}/{member} changed since the catalog was made')
            s.get(member)
        assets[crc] = path
    raw = path.read_bytes()
    if zlib.crc32(raw) != crc:
        raise ValueError(f'Bad source CRC {path}')
    return raw


def local_sources():
    # One atlas can be published several times under adjacent part names.
    # Only reuse a member of this catalog, verified against its ZIP checksum.
    assets = {}
    for _, _, sheet, stem, _, mesh, photo, _ in MODELS:
        for root in (ORIGINAL, CACHE):
            for ext, crc in (('.3ds', mesh), ('.jpg', photo)):
                path = root / '3DS' / sheet / (stem + ext)
                if path.exists():
                    assets.setdefault(crc, path)
    return assets


def surveyed(raw, stem):
    parts = load3ds(raw)
    offsets = np.cumsum([0] + [len(p['v']) for p in parts])
    f = np.vstack([p['f'].astype(np.int32) + start for p, start in zip(parts, offsets)])
    v = np.vstack([p['v'] for p in parts])[:, [0, 2, 1]]
    v[:, 0] -= 835000
    v[:, 2] = 820000 - v[:, 2]
    uv = np.vstack([p['uv'] for p in parts])
    uv[:, 1] = 1 - uv[:, 1]
    # Some 3DS objects contain sentinel coordinates, including *finite*
    # 3.69e19 values. Discard incident faces instead of inflating the bounds.
    center = (int(stem[1:6]) - 35000, 0, 20000 - int(stem[6:11]))
    ok = (abs(v - center) < [450, 700, 450]).all(axis=1)
    f = f[ok[f].all(1)]
    f = f[np.linalg.norm(normals(v, f), axis=1) > .0001]
    v, uv, f = compact(v, uv, f)
    # A single bad corner can smear an entire wall across the atlas. Split
    # off every unmapped face so each can sample one neutral texel throughout.
    bad = ~np.isfinite(uv).all(1) | (uv < -.01).any(1) | (uv > 1.01).any(1)
    invalid = bad[f].any(1)
    if invalid.any():
        ids, remap = np.unique(f[invalid], return_inverse=True)
        f[invalid] = len(v) + remap.reshape(-1, 3)
        v = np.vstack((v, v[ids]))
        uv = np.vstack((uv, np.full((len(ids), 2), -1, 'f4')))
        v, uv, f = compact(v, uv, f)
    return v, uv, f


def skin(image, uv, size):
    # Crop dead atlas margins and preserve the original aspect ratio. Leave
    # a neutral swatch for untextured triangles with out-of-range mapping.
    bad = ~np.isfinite(uv).all(1) | (uv < -.01).any(1) | (uv > 1.01).any(1)
    good = uv[~bad].clip(0, 1)
    dims = np.array(image.size)
    lo = np.maximum(0, np.floor(good.min(0) * dims).astype(int) - 5)
    hi = np.minimum(dims, np.ceil(good.max(0) * dims).astype(int) + 5)
    image = image.crop((*lo, *hi))
    uv = (uv.clip(0, 1) * dims - lo) / (hi - lo)
    width, height = np.maximum(16, 4 * np.rint((hi - lo) * min(1., size / max(hi - lo)) / 4).astype(int))
    image = image.resize((width, height), Image.Resampling.LANCZOS)
    if bad.any():
        extended = Image.new('RGB', (width + 16, height), (105, 117, 129))
        extended.paste(image)
        image = extended
        uv[:, 0] *= width / (width + 16)
        uv[bad] = ((width + 8) / (width + 16), .5)
    return image, uv.astype('f4')


def encode(item, assets, offline):
    layer, ident, sheet, stem, size, mesh_crc, jpg_crc, title = item
    v, uv, f = surveyed(source(sheet, stem + '.3ds', mesh_crc, assets, offline), stem)
    photo = source(sheet, stem + '.jpg', jpg_crc, assets, offline)
    image = Image.open(io.BytesIO(photo))
    image.draft('RGB', (size, size))
    image, uv = skin(image.convert('RGB'), uv, size)
    # The walking mesh preserves explicit UV seams, even on a split façade.
    near = simplify(v, f, 10500, min(.001, .14 / np.ptp(v, axis=0).max()))
    nv, nuv, near = compact(v, uv, near)
    image = dilate(image, uv, f)
    # Preserve the multiple translucent-looking tiers of IFC's silver
    # crown. A single projected elevation smears the recesses between fins.
    if len(f) > 370 and layer not in (0, 1, 3, 4):
        fv, fuv, far, small = reproject(v, uv, f, image, 1.55 if layer <= 23 else 1.12)
        far = far + len(nv)
        pos, tex = np.vstack((nv, fv)), np.vstack((nuv, fuv))
    else:
        pos, tex, far = nv, nuv, near
        small = image.copy()
        limit = 768 if layer == 1 else 640 if layer in (0, 3, 4, 5) else 320
        small.thumbnail((limit, limit), Image.Resampling.LANCZOS)
        small = small.resize(tuple((n + 3) // 4 * 4 for n in small.size))
    assert len(pos) < 65535 and len(near) and len(far)
    assert np.isfinite(pos).all() and np.isfinite(tex).all()
    content = struct.pack('<III', len(pos), len(near), len(far))
    content += pos.astype('<f4').tobytes() + tex.astype('<f4').tobytes()
    content += near.astype('<u2').tobytes() + far.astype('<u2').tobytes()
    row = [ident, layer, title, stem + '.3ds', sheet, *pos.min(0), *pos.max(0)]
    jpgs = []
    for im, quality in [(small, 83), (image, 86 if layer <= 23 else 78)]:
        buf = io.BytesIO()
        im.save(buf, 'JPEG', quality=quality, optimize=True)
        jpgs.append(buf.getvalue())
    return '\t'.join(map(str, row)), content, jpgs


def foundations(rows):
    # The 3DS skin of a pier typically starts at the deck, four metres above
    # the water. Use the actual split footprint, not its bounding rectangle.
    # Other gaps are at grade or at the junction of two surveyed levels.
    piers = {24, 56, 57, 58, 59, 60, 61, 63, 64, 109, 136, 137}
    # Absolute lower levels of the adjoining slabs, allowing a small overlap.
    joints = {13: 33.65, 43: 23.3, 44: 23.3, 118: 46.4, 144: 18.8}
    grade = {0, 3, 4, 5, 6, 8, 9, 25, 26, 27, 28, 31, 35, 36, 62, 68,
             70, 72, 73, 75, 76, 78, 82, 83, 89, 93, 96, 99, 102, 123, 135, 145}
    selected = {}
    for row in rows:
        fields = row.split('\t')
        layer = int(fields[1])
        if layer in piers | grade | joints.keys():
            selected[int(fields[0])] = (layer, float(fields[6]))
    out, sites = {}, {}
    for key, features in all_tiles('blocks'):
        if not (-14 <= key[0] <= 33 and 0 <= key[1] <= 34):
            continue
        for kind, _, floors, ident, base, cap, _, p, _ in features:
            if kind == 1 and ident in SITES:
                code, title = SITES[ident]
                sites[ident] = record(17, ident, p, code, floors, base, cap, title)
            if kind != 1 or ident not in selected:
                continue
            layer, top = selected[ident]
            pier = layer in piers
            if pier:
                top = min(base, top) if top > 2.5 else base
            bottom = -.9 if pier else joints.get(layer, top - (7 if layer == 68 else 3.5))
            pts = p.copy()
            pts[:, 1] = top
            out[layer, 1] = record(16, ident, pts, int(pier), 0, bottom, top)
    if len(out) != len(selected):
        raise ValueError(f'Missing support footprints: {set(selected.values()) - {(k, v) for k, v in selected.values() if (k, 1) in out}}')
    if sites.keys() != SITES.keys():
        raise ValueError(f'Missing sites: {SITES.keys() - sites.keys()}')
    out[-1, 2] = b''.join(sites[i] for i in sorted(sites))
    return out


def build(dest, offline=False):
    assets = local_sources()
    folder = dest / 'landmarks'
    folder.mkdir(exist_ok=True, parents=True)
    tiles, metadata = {}, []
    for item in MODELS:
        row, content, jpgs = encode(item, assets, offline)
        layer = item[0]
        if (layer, 0) in tiles:
            raise ValueError(f'Duplicate layer {layer}')
        tiles[layer, 0] = content
        metadata.append(row)
        for level, raw in enumerate(jpgs):
            (folder / f'{layer}-{level}.jpg').write_bytes(raw)
        print(layer, item[-1], struct.unpack_from('<III', content), flush=True)
    if len(set(item[1] for item in MODELS)) != len(tiles):
        raise ValueError('Repeated block')
    tiles.update(foundations(metadata))
    pack(dest / 'landmarks.hk', tiles)
    (dest / 'landmarks.txt').write_text('\n'.join(metadata) + '\n', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=['build'])
    parser.add_argument('--output', type=Path, default=Path('data'))
    parser.add_argument('--offline', action='store_true')
    args = parser.parse_args()
    CACHE.mkdir(parents=True, exist_ok=True)
    if not (CACHE / 'sheets.json').exists() and (ORIGINAL / 'sheets.json').exists():
        (CACHE / 'sheets.json').write_bytes((ORIGINAL / 'sheets.json').read_bytes())
    spatial.ROOT = CACHE
    build(args.output, args.offline)
