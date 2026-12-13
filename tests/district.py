"""Validate the atlas, match image gutters and exercise circular slot addressing."""
import hashlib
import json
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1] / 'data/district'
manifest = json.loads((root / 'sources.json').read_text())
assert len(manifest) == 28
images = {}
for pg in range(28):
    source = manifest[str(pg)]
    x,z = pg%4,pg//4
    assert (source['west'],source['north']) == (830000+3750*x,833000-3000*z)
    path = root / (str(pg)+'.jpg')
    assert hashlib.sha256(path.read_bytes()).hexdigest() == source['pageSha256']
    with Image.open(path) as im:
        assert im.size==(1536,1236) and im.mode=='RGB'
        images[pg]=np.asarray(im)
errors=[]
for pg,im in images.items():
    if pg%4:
        errors.append(np.abs(im[:,:36].astype('i2')-images[pg-1][:,-36:]).mean())
    if pg>=4:
        errors.append(np.abs(im[:36].astype('i2')-images[pg-4][-36:]).mean())
assert len(errors)==45 and max(errors)<6, max(errors)
for cx in range(-1,5):
    for cz in range(-1,8):
        slots=[x%3+3*(z%3) for x in range(4) for z in range(7)
               if abs(cx-x)<=1 and abs(cz-z)<=1]
        assert len(slots)==len(set(slots))<=9
print(f'28 indexed sheets, 45 matched seams, maximum mean JPEG difference {max(errors):.3f}/255, 54 valid page windows')
