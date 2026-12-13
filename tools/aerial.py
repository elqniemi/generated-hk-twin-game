"""Small landscape colour layer. Source is the territory-wide DOPM100-L0,
not individual house ortho sheets. Reproject to the same fixed bounds as our DEM.
"""
from pathlib import Path
import re
import subprocess as sp
import zipfile

META='https://portal.csdi.gov.hk/csdi-webpage/metadata/landsd_rcd_1638158449007_88801'

def aerial():
    path=Path('raw/ortho.zip')
    if not path.exists():
        info=sp.check_output(['curl','-fsSL',META]).decode()
        url=re.search('https://static.csdi.gov.hk/csdi-webpage/download/common/[a-z0-9]+',info)[0]
        sp.run(['curl','-fsSL','--retry','2',url,'-o',str(path)],check=True)
    name=next(f for f in zipfile.ZipFile(path).namelist() if f.lower().endswith('.tif'))
    sp.run(['gdalwarp','-overwrite','-q','-r','cubic','-t_srs','EPSG:2326',
            '-te','800000','800000','864000','848000','-ts','3200','2400',
            f'/vsizip/{path}/{name}','raw/aerial.tif'],check=True)
    sp.run(['gdal_translate','-q','-of','JPEG','-co','QUALITY=89',
            'raw/aerial.tif','data/land.jpg'],check=True)
    Path('data/land.jpg.aux.xml').unlink(missing_ok=True)
if __name__=='__main__':aerial()
