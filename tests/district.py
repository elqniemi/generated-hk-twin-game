"""Validate the sparse photo atlas, shared aprons and repeating GPU slots."""
import hashlib
import json
import math
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1] / 'data/district'
manifest = json.loads((root / 'sources.json').read_text())
grid = {}
for row in (root/'grid.txt').read_text().splitlines():
    x, z, pg = map(int, row.split())
    assert (x, z) not in grid and pg not in grid.values()
    grid[x, z] = pg
assert len(manifest) == len(grid) >= 71
assert set(str(i) for i in grid.values()) == set(manifest)
assert {p.stem for p in root.glob('*.jpg')} == set(manifest)
images = {}
for (x, z), pg in grid.items():
    source = manifest[str(pg)]
    assert (source['west'],source['north']) == (830000+3750*x,833000-3000*z)
    path = root / (str(pg)+'.jpg')
    assert hashlib.sha256(path.read_bytes()).hexdigest() == source['pageSha256']
    with Image.open(path) as im:
        assert im.size==(1536,1236) and im.mode=='RGB'
        images[x, z] = np.asarray(im)
errors = []
for (x, z), im in images.items():
    if (x-1, z) in grid:
        errors.append(np.abs(im[18:-18, :36].astype('i2')-images[x-1, z][18:-18, -36:]).mean())
    if (x, z-1) in grid:
        errors.append(np.abs(im[:36, 18:-18].astype('i2')-images[x, z-1][-36:, 18:-18]).mean())
assert len(errors) >= 45 and max(errors)<6, max(errors)
windows = {(x+a, z+b) for x, z in grid for a in range(-1, 2) for b in range(-1, 2)}
pages = [-1]*9
def slot(x,z):
    return x%3+3*(z%3)
for cx, cz in sorted(windows) + [(5, 6), (-9, -9), (0, 0), (1, 1), (-5, -4)]:
    mask = 0
    for (x,z),pg in grid.items():
        if abs(cx-x)>1 or abs(cz-z)>1:
            continue
        k = slot(x,z)
        assert not mask & (1<<k)
        mask |= 1<<k
        pages[k] = pg
    for x in range(cx-1, cx+2):
        for z in range(cz-1, cz+2):
            k = slot(x,z)
            assert (pages[k] if mask & (1<<k) else None) == grid.get((x,z))
stations = (root.parent/'stations.txt').read_text().splitlines()
for line in stations:
    p = line.split('\t')
    x,z = float(p[4]),float(p[6])
    for dx,dz in [(0,0),(370,0),(-370,0),(0,370),(0,-370)]:
        assert (math.floor((x+5000+dx)/3750),math.floor((z+13000+dz)/3000)) in grid, p[0]
print(f'{len(grid)} sheets, {len(stations)} station areas, {len(errors)} seams, '
      f'maximum mean JPEG difference {max(errors):.3f}/255, {len(windows)} valid page windows')
