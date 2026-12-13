"""Fetch the Highways Department's public layers for the street compiler.

All source material stays in raw/surface. The game reads the derived, tiled,
quantized archive only. Public catalogue revisions can change the download URL.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
import subprocess
import xml.etree.ElementTree as ET
import zipfile

ROOT=Path("raw/surface")
LAYERS={
    'names': 'landsd_rcd_1637310758814_80061',
    'plates': 'hyd_rcd_1632211119955_31211',
    'trees': 'hyd_rcd_1632210213867_60179',
    'channels': 'hyd_rcd_1632359687762_99131',
    'drains': 'hyd_rcd_1632358819546_92952',
    'manholes': 'hyd_rcd_1632359119873_42112',
    'plants': 'hyd_rcd_1632210079220_19018',
    'railings': 'hyd_rcd_1632210391486_52565',
    'planters': 'hyd_rcd_1632211024666_47455',
    'covers': 'hyd_rcd_1632360364210_72608',
    'pavement': 'hyd_rcd_1632210918434_60749',
    'barriers': 'hyd_rcd_1632360656336_40750',
    'gantries': 'hyd_rcd_1632361137205_47283',
}
LAMPS='https://plis.hyd.gov.hk/datagovhk/plis/lamppost_en.csv'

def download(url,target):
    if target.exists():return
    target.parent.mkdir(parents=True,exist_ok=True)
    tmp=target.with_suffix('.tmp')
    subprocess.run(['curl','-fsSL','--connect-timeout','20','--max-time','420','--retry','3',
                    '--proto','=https','--max-filesize','700000000','-o',str(tmp),url],check=True)
    tmp.replace(target)

def resources(meta):
    for elem in ET.parse(meta).iter():
        if elem.tag.endswith('CI_OnlineResource'):
            text=[t.strip() for t in elem.itertext() if t.strip()]
            if len(text)>=2:yield text[1].upper(),text[0]

def extract(name,code,root=ROOT,fmt='GEOPACKAGE'):
    meta=root/(name+'.meta')
    download('https://portal.csdi.gov.hk/csdi-webpage/metadata/'+code,meta)
    files=dict(resources(meta))
    url=files.get(fmt) or files['FGDB']
    if not url.startswith('https://static.csdi.gov.hk/'):raise ValueError('Unexpected catalogue location')
    archive=root/(name+'.zip')
    download(url,archive)
    out=root/name
    out.mkdir(exist_ok=True,parents=True)
    with zipfile.ZipFile(archive) as files:
        for info in files.infolist():
            if info.is_dir():continue
            path=out/Path(info.filename.replace(chr(92),'/'))
            if not path.resolve().is_relative_to(out.resolve()):raise ValueError("Invalid path")
            if path.exists() and path.stat().st_size==info.file_size:continue
            path.parent.mkdir(parents=True,exist_ok=True)
            temp=path.with_suffix('.tmp')
            with files.open(info) as inp,temp.open('wb') as f:shutil.copyfileobj(inp,f)
            temp.replace(path)
    print(name,round(archive.stat().st_size/1e6,2),'MB',flush=True)

def fetch(name):
    if name=='aids':
        url='https://static.data.gov.hk/td/traffic-aids-drawings-v2/dTAD_IRNP.gdb.zip'
        archive=ROOT/'tad.zip'
        download(url,archive)
        with zipfile.ZipFile(archive) as files:
            files.extractall(ROOT/'tad')
        return
    if name=='lamps':
        download(LAMPS,ROOT/'lamps.csv')
        return
    extract(name,LAYERS[name])

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('layers',nargs='*')
    args=p.parse_args()
    with ThreadPoolExecutor(2) as pool:
        list(pool.map(fetch,args.layers or ['lamps','aids',*LAYERS]))
