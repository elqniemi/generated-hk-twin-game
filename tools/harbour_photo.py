"""One closer, verified TDOP crop for the water and central promenades."""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess as sp
import zipfile
import numpy as np
import rasterio
from rasterio.enums import Resampling
from rasterio.windows import Window
from PIL import Image
import district_photo as photo

FOLDER=Path("raw/basin")
NAME="T11-SW-B"

def build():
    FOLDER.mkdir(parents=True,exist_ok=True)
    photo.ROOT.mkdir(parents=True,exist_ok=True)
    f=FOLDER/(NAME+".zip")
    sheet=next(s for s in photo.fetch_index() if s[2]==NAME)
    if not f.exists():
        tmp=f.with_suffix(".part")
        sp.run(["curl","-fsSL",*photo.tls_args(),"--retry","4","--max-time","1600","-o",str(tmp),sheet[3]],check=True)
        tmp.replace(f)
    catalog=json.loads(Path("data/district/sources.json").read_text())
    digest=next(v["archiveSha256"] for v in catalog.values() if v["sheet"]==NAME)
    with f.open("rb") as stream:
        assert hashlib.file_digest(stream,"sha256").hexdigest()==digest
    with zipfile.ZipFile(f) as z:
        tif=next(k for k in z.namelist() if k.lower().endswith(".tif"))
        with z.open(tif) as stream,(FOLDER/"source.tif").open("wb") as out:
            shutil.copyfileobj(stream,out)
    with rasterio.open(FOLDER/"source.tif") as src:
        assert src.width==15000 and src.height==12000
        assert abs(src.bounds.left-833750)<.5 and abs(src.bounds.top-818000)<.5
        # Two half-metre windows in one atlas. On the north shore the
        # important buildings lie farther east than on the south shore.
        def band(x,z):
            return src.read((1,2,3),window=Window(4*(x+1250),4*(z-2000),8192,4096),
                            out_shape=(3,2048,4096),resampling=Resampling.average)
        data=np.concatenate((band(-362,2088),band(-944,3096)),axis=1)
    # Whole MCU boundaries retain the continuous JPEG quantisation. Keep
    # one MCU row beyond each internal seam for the chroma upsampler.
    rgb=data.transpose(1,2,0)
    dest=Path("data/basin")
    dest.mkdir(exist_ok=True)
    for i in range(8):
        target=dest/f"{i}.jpg"
        Image.fromarray(rgb[max(0,i*512-16):(i+1)*512+16]).save(
            target,quality=89,optimize=True,subsampling=2)
        print(NAME,target,target.stat().st_size,hashlib.sha256(target.read_bytes()).hexdigest())

if __name__=="__main__":build()
