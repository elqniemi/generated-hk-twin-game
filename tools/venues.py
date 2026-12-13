"""Read the public CSDI indoor map index. Retain the GeoJSON archives as
build inputs only. Each archive is verified before it replaces its cache.
"""
import concurrent.futures
import json
from pathlib import Path
import subprocess
import sys
import urllib.parse
import uuid
from zipfile import ZipFile

ROOT=Path("raw/venues")
INDEX=Path("raw/index.json")
QUERY="https://portal.csdi.gov.hk/server/rest/services/common/landsd_rcd_1671437329821_60808/MapServer/0/query"

def catalogue():
    if not INDEX.is_file():
        payload=subprocess.check_output(['curl','-fsSL','--retry','2',QUERY+'?where=1%3D1&outFields=*&returnGeometry=false&f=json'])
        assert 'features' in json.loads(payload)
        INDEX.write_bytes(payload)
    return [f['attributes'] for f in json.loads(INDEX.read_bytes())['features']]

def path(item):
    return ROOT/(str(uuid.UUID(item["Venue_ID"]))+".zip")

def get(item):
    fname=path(item)
    if fname.exists():return fname.stat().st_size
    url=item['GeoJSON']
    parts=urllib.parse.urlparse(url)
    if parts.scheme!='https' or parts.hostname!='download.map.gov.hk':raise ValueError("unexpected data host")
    tmp=fname.with_suffix(".tmp")
    try:
        # The public link can contain an expiring access parameter. Keep its
        # value in the local catalogue and out of logs and packaged data.
        args=['curl','-fsS','--max-time','540','--connect-timeout','20','--retry','2','--max-filesize','175000000','-o',str(tmp),url]
        p=subprocess.run([*args[:2],'-C','-',*args[2:]],capture_output=True)
        if p.returncode==33:  # Older mirrors lack support for byte ranges.
            p=subprocess.run(args,capture_output=True)
        if p.returncode:raise ValueError("download error "+str(p.returncode))
        with ZipFile(tmp) as z:
            if z.testzip() or not any(n.lower().endswith("unit.geojson") for n in z.namelist()):
                raise ValueError("invalid indoor map")
        tmp.replace(fname)
        return fname.stat().st_size
    except Exception as e:
        print(item['Venue_Eng_name'],str(e),flush=True)
        return 0

def fetch(types):
    ROOT.mkdir(exist_ok=True,parents=True)
    records=[f for f in catalogue() if f["Type"]!="trainstation" and (not types or f["Type"] in types)]
    records.sort(key=lambda f:(f["Type"]!="shoppingcenter",f["Type"]!="governmentfacility",f["Type"],f["Venue_ID"]))
    total=done=0
    # The largest complexes can take minutes. Keep a fixed number of
    # requests in flight without making the whole queue wait for one.
    with concurrent.futures.ThreadPoolExecutor(3) as pool:
        jobs=[pool.submit(get,record) for record in records]
        for i,job in enumerate(concurrent.futures.as_completed(jobs),1):
            n=job.result()
            total+=n
            if n>0:done+=1
            if i%10==0 or i==len(jobs):
                print(done,'/',len(records),'archives',round(total/1e6,2),'MB',flush=True)

def features(archive,layer):
    name=layer.lower()+'.geojson'
    for f in archive.namelist():
        if f.lower().replace(chr(92),'/').split('/')[-1]==name:
            return json.loads(archive.read(f).decode('utf-8-sig'))['features']
    return []

if __name__=='__main__':fetch(set(sys.argv[1:]))
