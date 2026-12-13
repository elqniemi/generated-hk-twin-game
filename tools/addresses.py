"""Compile iG1000 building/site names and street numbers for offline search.

Join only through a public BuildingID present in both products. A site name
is a search alias, not a street designation or the building's own name.
"""
import argparse
from collections import defaultdict, Counter
from pathlib import Path
import subprocess as sp
import zipfile
import pyogrio as ogr
from geo import pack, record
from inspect_tile import all_tiles

ROOT=Path("raw/address")
URL="https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iG1000&sheetName=Fullset_Seamless&productFormat=FGDB"

def fetch():
    from district_photo import tls_args, ROOT as imagery
    imagery.mkdir(parents=True,exist_ok=True)
    ROOT.mkdir(parents=True,exist_ok=True)
    archive=ROOT/"full.zip"
    if not archive.exists():
        temp=archive.with_suffix(".zip.part")
        sp.run(["curl","-fsSL",*tls_args(),"--proto","=https","--max-time","700","--retry","3","-o",str(temp),URL],check=True)
        with zipfile.ZipFile(temp) as f:
            if f.testzip():raise ValueError("Bad iG1000 archive")
        temp.replace(archive)
    with zipfile.ZipFile(archive) as f:
        target=ROOT/"full"
        for info in f.infolist():
            if not (target/info.filename).resolve().is_relative_to(target.resolve()):raise ValueError(info.filename)
        f.extractall(target)

def read(folder,layer,columns=None):
    f=next((ROOT/"full").rglob(folder+".gdb"))
    return ogr.read_dataframe(f,layer=layer,columns=columns,read_geometry=False)

def bilingual(zh,en):
    return "|".join(t for t in (zh.strip(),en.strip()) if t)

def address(a):
    s,e=a.STARTHOUSENUMBER,a.ENDHOUSENUMBER
    if not (0<s<32000 and 0<e<32000):return ""
    left=f'{a.STARTPREFIXENG}{s}{a.STARTSUFFIXENG}'
    right=f'{a.ENDPREFIXENG}{e}{a.ENDSUFFIXENG}'
    number=left if left==right else left+"-"+right
    en,zh=a.ENGLISHSTREETNAME,a.CHINESESTREETNAME
    return bilingual(zh+number+"號" if zh else "",number+" "+en.title() if en else "")

def build():
    source=read("iBG1000","BuildingAndBuildingAddress")
    # Keep alternatives. One front of Centre Point faces Gloucester Road,
    # another faces Jaffe Road. Both lead to the same physical part.
    fields=defaultdict(list)
    for a in source.fillna({c:"" for c in source.select_dtypes("string").columns}).itertuples():
        label=address(a)
        if label:fields[a.BUILDINGID].append((0,"SOE".find(a.ADDRESSTYPE),label))
    sites=read("iSG1000","SitePolygonAndSiteName",["SITECODE","ENGLISHSITENAME","CHINESESITENAME"])
    sites=sites[sites.SITECODE.notna()].fillna({"CHINESESITENAME":"","ENGLISHSITENAME":""})
    places={a.SITECODE:bilingual(a.CHINESESITENAME,a.ENGLISHSITENAME) for a in sites.itertuples() if a.SITECODE}
    names=read("iBG1000","BuildingAndBuildingName",["BUILDINGID","ENGLISHBUILDINGNAME","CHINESEBUILDINGNAME","SITECODE"])
    names=names.fillna({"CHINESEBUILDINGNAME":"","ENGLISHBUILDINGNAME":""})
    for a in names.itertuples():
        label=bilingual(a.CHINESEBUILDINGNAME,a.ENGLISHBUILDINGNAME)
        if label:fields[a.BUILDINGID].append((1,0,label))
        if a.SITECODE in places and places[a.SITECODE]:fields[a.BUILDINGID].append((2,0,places[a.SITECODE]))
    tiles=defaultdict(bytearray)
    counts=Counter()
    for tile,parts in all_tiles("blocks"):
        for i,(_,_,_,idx,lo,hi,title,points,shops) in enumerate(parts):
            seen={title.upper()}
            direct=0
            for kind,rank,label in sorted(fields.get(idx,())):
                if label.upper() in seen:continue
                seen.add(label.upper())
                tiles[tile]+=record(84,idx,[],kind,i,name=label)
                counts[("addresses","name aliases","site aliases")[kind]]+=1
                if kind==0:direct+=1
                if idx==1103127069:print("Centre Point",kind,label,flush=True)
            if direct:counts["addressed parts"]+=1
            if direct>1:counts["multiple addresses"]+=1
    print(len(source),"source addresses",dict(counts))
    pack("data/addresses.hk",tiles)

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--cache",action="store_true",help="use a previously extracted iG1000 FGDB")
    if not p.parse_args().cache:fetch()
    build()
