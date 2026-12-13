"""Resample HK Lands Department 2025 TDOP for mid-distance terrain.

The index supplies sheet outlines and the public download URLs. The installed
texture is a filtered mosaic. Original archives stay out of version control.
"""
import argparse
from collections import Counter
import math
import struct
import concurrent.futures
import hashlib
import json
from pathlib import Path
import ssl
import subprocess as sp
from urllib.parse import urlparse
import zipfile

ROOT = Path("raw/imagery")
INDEX = ROOT / "1701762716904_4826.index"
CATALOG = "https://portal.csdi.gov.hk/server/rest/services/common/landsd_rcd_1701762716904_4826/MapServer/0/query"
BOUNDS = (-5000, -13000, 10000, 8000)
WIDTH, HEIGHT = 1875, 1500


def selection(base=Path("data")):
    # Include the 315 km² core, every station and its immediate surroundings,
    # then the densest remaining clusters of surveyed building geometry.
    heat = Counter()
    b = (base / "blocks.hk").read_bytes()
    for i in range(struct.unpack_from("<I", b, 0)[0]):
        x, z, _, _, size = struct.unpack_from("<hhIII", b, 4+16*i)
        heat[(x*160+80+5000)//3750, (z*160+80+13000)//3000] += size
    cells = {(x, z) for x in range(4) for z in range(7)}
    cells.update(k for k, count in heat.items() if count >= 223000)
    stations = set()
    for line in (base / "stations.txt").read_text().splitlines():
        p = line.split('\t')
        x, z = float(p[4]), float(p[6])
        for dx, dz in [(0, 0), (370, 0), (-370, 0), (0, 370), (0, -370)]:
            stations.add((math.floor((x+5000+dx)/3750), math.floor((z+13000+dz)/3000)))
    return cells | stations, stations


def address(x, z):
    return (x - BOUNDS[0]) // 3750, (z - BOUNDS[1]) // 3000


def fetch_index():
    ROOT.mkdir(exist_ok=True, parents=True)
    if not INDEX.exists():
        data = sp.check_output(["curl", "-fsSL", "--retry", "2", CATALOG +
                               "?where=1%3D1&outFields=*&outSR=2326&returnGeometry=true&f=json"])
        assert len(json.loads(data)["features"]) >= 100
        INDEX.write_bytes(data)
    cells, stations = selection()
    sheets = []
    for record in json.loads(INDEX.read_bytes())["features"]:
        x, y = zip(*record["geometry"]["rings"][0])
        left, top = round(min(x) - 835000), round(820000 - max(y))
        if address(left, top) not in cells:
            continue
        attributes = record["attributes"]
        assert round(max(x)-min(x)) == 3750 and round(max(y)-min(y)) == 3000
        assert str(attributes["YEAR_OF_RELEASE"]) == "2025"
        url = attributes["DOWNLOAD_LINK"]
        addr = urlparse(url)
        assert addr.scheme == "https" and addr.hostname == "open.hkmapservice.gov.hk"
        name = attributes["SHEETNO"]
        assert name.replace("-", "").isalnum()
        sheets.append((left, top, name, url))
    available = {address(x, z) for x, z, _, _ in sheets}
    assert len(available) == len(sheets) and stations <= available
    return sorted(sheets, key=lambda a: (abs(a[0]+1563)+abs(a[1]-2100), a[2]))


def tls_args():
    # The file server can omit its Hongkong Post intermediate. Validate it
    # against the OS trust store before adding it to this download only.
    response = sp.run(["curl", "-sSI", "https://open.hkmapservice.gov.hk/"],
                      capture_output=True)
    if response.returncode != 60:
        return []
    pem = ROOT / "intermediate.pem"
    if not pem.exists():
        cert = sp.check_output(["curl", "-fsSL", "https://www1.ecert.gov.hk/root/ecert_ssl_ca_3-17.crt"])
        pem.write_text(ssl.DER_cert_to_PEM_cert(cert))
    sp.run(["openssl", "verify", str(pem)], check=True)
    chain = ROOT / "chain.pem"
    chain.write_bytes(Path(ssl.get_default_verify_paths().cafile).read_bytes() + pem.read_bytes())
    return ["--cacert", str(chain)]


def acquire(sheet, tls, keep):
    import rasterio
    left, top, name, url = sheet
    result = ROOT / (name + ".tif")
    if result.exists():
        return result
    archive = ROOT / (name + ".zip")
    if not archive.exists():
        tmp = archive.with_suffix(".part")
        print("Request", name, left, top, flush=True)
        sp.run(["curl", "-fsSL", *tls, "--connect-timeout", "18", "--max-time", "1800",
                "--retry", "4", "--retry-all-errors", "--max-filesize", "2800000000", "-o", str(tmp), url], check=True)
        with zipfile.ZipFile(tmp) as z:
            assert any(n.lower().endswith(".tif") for n in z.namelist())
        tmp.replace(archive)
    rasters = []
    with zipfile.ZipFile(archive) as z:
        for i, member in enumerate(m for m in z.namelist() if m.lower().endswith(".tif")):
            # Sequentially decode the deflated GeoTIFF. Strip the source path.
            import shutil
            source = ROOT / (name + "-" + str(i) + ".raw.tif")
            with z.open(member) as f, source.open("wb") as target:
                shutil.copyfileobj(f, target, 4 << 20)
            with rasterio.open(source) as image:
                assert image.count >= 3 and abs(image.res[0]) <= 1
            rasters.append(source)
    assert rasters
    work = result.with_suffix(".tmp.tif")
    sp.run(["gdalwarp", "-q", "-overwrite", "-multi", "-wo", "NUM_THREADS=2", "-wm", "128",
            "-s_srs", "EPSG:2326", "-t_srs", "EPSG:2326", "-r", "average", "-te",
            str(left+835000), str(820000-top-3000), str(left+838750), str(820000-top),
            "-ts", str(WIDTH), str(HEIGHT), "-co", "COMPRESS=DEFLATE",
            *map(str, rasters), str(work)], check=True)
    with rasterio.open(work) as image:
        a = image.read((1,2,3))
        assert a.shape == (3, HEIGHT, WIDTH) and a.max() > 5
    with archive.open('rb') as f:
        digest = hashlib.file_digest(f, 'sha256').hexdigest()
    result.with_suffix(".sha256").write_text(digest + "\n")
    work.replace(result)
    print("Decoded", name, len(rasters), round(archive.stat().st_size/1e6, 2),
          "MB", round(a.mean(), 2), digest[:10], flush=True)
    for source in rasters:
        source.unlink()
    if not keep:
        archive.unlink()
    return result


def collect(sheets, keep=False):
    tls = tls_args()
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        futures = {pool.submit(acquire, s, tls, keep): s for s in sheets}
        errors = []
        for f in concurrent.futures.as_completed(futures):
            try:
                f.result()
            except Exception as e:
                errors.append(futures[f][2])
                print("Error", futures[f][2], type(e).__name__, flush=True)
        if errors:
            raise RuntimeError("Could not compile sheets " + " ".join(errors))


# 2.5 m ground sampling and an 18 texel apron shared with the adjacent
# photo. This keeps linear and trilinear filtering inside each texture.
PAGE_WIDTH, PAGE_HEIGHT, APRON = 1500, 1200, 18


def make_pages(sheets, out=Path('data/district')):
    import numpy as np
    import rasterio
    from PIL import Image
    out.mkdir(exist_ok=True, parents=True)
    pixels, grid = {}, {}
    manifest = {}
    for x, z, name, url in sheets:
        col, row = address(x, z)
        assert -12 <= col < 20 and -8 <= row < 24
        pg = col + 4 * row if 0 <= col < 4 and 0 <= row < 7 else 32+(col+12)+32*(row+8)
        grid[col, row] = pg
        source = ROOT / (name + ".tif")
        with rasterio.open(source) as image:
            assert image.crs.to_epsg() == 2326
            assert np.allclose(image.bounds, (835000+x, 817000-z, 838750+x, 820000-z),
                               atol=0.01, rtol=0)
            raw = image.read((1, 2, 3)).transpose(1, 2, 0)
        assert raw.shape == (HEIGHT, WIDTH, 3)
        page = Image.fromarray(raw).resize((PAGE_WIDTH, PAGE_HEIGHT), Image.Resampling.LANCZOS)
        pixels[col, row] = np.asarray(page)
        manifest[pg] = dict(sheet=name, year=2025, west=835000+x, north=820000-z,
                            url=url, archiveSha256=source.with_suffix(".sha256").read_text().strip())
    total = 0
    # Copy only the touching strips. Holes, corners and negative grid
    # coordinates are valid. At a missing page the shader fades to DOPM100.
    def spans(n):
        return [(-1, slice(0, APRON), slice(-APRON, None)),
                (0, slice(APRON, -APRON), slice(None)),
                (1, slice(n+APRON, None), slice(0, APRON))]
    for (x, z), pg in sorted(grid.items()):
        tile = np.pad(pixels[x, z], ((APRON, APRON), (APRON, APRON), (0, 0)), mode='edge')
        for dx, col, src_col in spans(PAGE_WIDTH):
            for dz, row, src_row in spans(PAGE_HEIGHT):
                if (dx or dz) and (x+dx, z+dz) in pixels:
                    tile[row, col] = pixels[x+dx, z+dz][src_row, src_col]
        path = out / (str(pg)+'.jpg')
        tmp = path.with_suffix('.tmp')
        Image.fromarray(tile).save(tmp, 'JPEG', quality=89, subsampling=2, optimize=True)
        tmp.replace(path)
        total += path.stat().st_size
        manifest[pg]['pageSha256'] = hashlib.sha256(path.read_bytes()).hexdigest()
    (out / 'grid.txt').write_text(''.join(f'{x} {z} {pg}\n' for (x, z), pg in sorted(grid.items())))
    (out / 'sources.json').write_text(json.dumps(manifest, indent=1, sort_keys=True) + '\n')
    print(f'{len(manifest)} district photographs, {total:,} bytes at {3750/PAGE_WIDTH} m per texel')


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--keep-archives", action="store_true")
    parser.add_argument("--cache", action="store_true", help="rebuild only from the resampled GeoTIFFs")
    args = parser.parse_args()
    pages = fetch_index()
    if not args.cache:
        collect(pages, args.keep_archives)
    make_pages(pages)
