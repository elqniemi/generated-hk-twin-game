"""Read only existing wall, fence and gate strokes from iB1000 FGDB sheets.

The compressed line cache, TLS chain and downloaded archives stay in raw/.
See docs/estates.md for Lands Department attribution and data terms.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import ssl
import subprocess as sp
import zipfile
import numpy as np
import pyogrio as ogr
import shapely as sh
from geo import hkshape

ROOT = Path('raw/estatebuild')
# Sheets with clusters of pitched houses plus dense adjoining neighbourhoods.
SHEETS = """2-SE-16C 3-SW-23D 2-SE-16A 7-NW-3B 2-SE-21A 2-SE-16B 2-SE-16D
2-SE-11C 2-SE-11D 2-SW-20D 2-SW-20B 7-NW-4A 3-SW-24C 2-SW-25B
2-SE-12C 3-SW-7C 7-NE-2A 6-NW-16D 7-NW-3D 6-NE-18B 11-NE-10D""".split()
HOST = 'https://open.hkmapservice.gov.hk'
URL = HOST+'/OpenData/directDownload?productName=iB1000&sheetName=T{}&productFormat=FGDB'


def tls():
    # The server sometimes omits the intermediate. Verify its issuer first.
    if sp.run(['curl', '-sSI', '--max-time', '20', HOST], capture_output=True).returncode != 60:
        return []
    ca = ROOT/'intermediate.pem'
    cert = sp.check_output(['curl', '-fsSL', '--max-time', '30',
                            'https://www1.ecert.gov.hk/root/ecert_ssl_ca_3-17.crt'])
    ca.write_text(ssl.DER_cert_to_PEM_cert(cert))
    sp.run(['openssl', 'verify', str(ca)], check=True)
    chain = ROOT/'chain.pem'
    chain.write_bytes(Path(ssl.get_default_verify_paths().cafile).read_bytes() + ca.read_bytes())
    return ['--cacert', str(chain)]


def fetch(sheet, args):
    cache = ROOT/(sheet+'.npz')
    if cache.exists():
        return
    archive = ROOT/(sheet+'.zip')
    if not archive.exists():
        tmp = archive.with_suffix('.part')
        sp.run(['curl', '-fsSL', *args, '--connect-timeout', '20', '--max-time', '300',
                '--retry', '3', '--max-filesize', '120000000', '-o', str(tmp),
                URL.format(sheet)], check=True)
        tmp.replace(archive)
    with archive.open('rb') as f:
        digest = hashlib.file_digest(f, 'sha256').hexdigest()
    with zipfile.ZipFile(archive) as source:
        db = next(n.split('.gdb/')[0]+'.gdb' for n in source.namelist() if '.gdb/' in n)
    cols = ['BUILDINGLINETYPE', 'CARTOBUILDINGLINEID', 'BUILDINGLINESTATUS']
    data = ogr.read_dataframe('/vsizip/'+str(archive.resolve())+'/'+db,
                              layer='CartoBuildingLine', columns=cols)
    assert data.crs.to_epsg() == 2326
    rows = data[(data.BUILDINGLINESTATUS == 'E') & data.BUILDINGLINETYPE.isin(['WL', 'F', 'GA'])]
    lines = hkshape(sh.force_2d(rows.geometry.to_numpy()))
    # WKB bytes can contain terminal zeros. Store offsets and a single blob.
    raw = sh.to_wkb(lines)
    temp = cache.with_suffix('.tmp.npz')
    np.savez_compressed(temp, typ=rows.BUILDINGLINETYPE.to_numpy(dtype='U2'),
                        uid=rows.CARTOBUILDINGLINEID.to_numpy(dtype='u4'),
                        lengths=np.array(list(map(len, raw)), dtype='u4'),
                        blob=np.frombuffer(b''.join(raw), dtype='u1'), sha=digest)
    temp.replace(cache)
    archive.unlink()
    print(sheet, len(lines), digest, flush=True)


def lines(sheet):
    with np.load(ROOT/(sheet+'.npz')) as data:
        raw = data['blob'].tobytes()
        end = np.cumsum(data['lengths'])
        parts = sh.from_wkb([raw[a:b] for a, b in zip([0, *end[:-1]], end)])
        g, parent = sh.get_parts(parts, return_index=True)
        return data['typ'][parent], data['uid'][parent], g


if __name__ == '__main__':
    ROOT.mkdir(exist_ok=True, parents=True)
    pending = [s for s in SHEETS if not (ROOT/(s+'.npz')).exists()]
    if pending:
        args = tls()
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(lambda s: fetch(s, args), pending))
