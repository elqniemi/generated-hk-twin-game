"""Read CSDI 3D-BIT00 assets on demand. Only request the compact mesh
members via public HTTP range requests, never whole multi-GB districts.
The sheet index provides revocable download URLs and HK1980 sheet bounds.
"""
from pathlib import Path
import struct,zlib,json,sys,subprocess,re,math,io
import os
ROOT=Path('raw/bit')
ROOT.mkdir(exist_ok=True,parents=True)
BASE='https://portal.csdi.gov.hk/server/rest/services/common/landsd_rcd_1637306559892_42396/FeatureServer/0/query'
def index():
    path=ROOT/'sheets.json'
    if path.exists():return json.loads(path.read_text())
    sheets={}
    while True:
        params='?where=1%3D1&outFields=*&returnGeometry=false&f=json&orderByFields=OBJECTID&resultOffset='+str(len(sheets))
        page=json.loads(subprocess.check_output(['curl','-fsSL','--retry','2',BASE+params]))
        n=len(sheets)
        for item in page['features']:
            attrs=item['attributes']
            sheets[attrs['SHEETNO']]=attrs
        if not page.get('exceededTransferLimit'):break
        assert n<len(sheets)
    path.write_text(json.dumps(sheets))
    return sheets
def at(x,z):
    return next(v for v in index().values() if v['Min_x']<=835000+x<v['Max_x'] and v['Min_y']<=820000-z<v['Max_y'])
def download(url,r):
    cmd=['curl','-sSL','--max-time','130','--connect-timeout','9','--range',r,'--max-filesize','20000000','-w','\n%{http_code} %{header_json}',url]
    proc=subprocess.run(cmd,capture_output=True)
    if proc.returncode:raise RuntimeError('range transfer failed, curl '+str(proc.returncode))
    raw=proc.stdout
    sep=raw.rfind(b'\n206 {')
    if sep<0:
        sep=raw.rfind(b'\n200 {')
        if sep<0:raise RuntimeError('HTTP '+str(raw[-800:].split(b' {')[0][-3:]))
        return 0,len(raw[:sep]),raw[:sep]
    h=json.loads(raw[sep+5:])
    low,end,size=map(int,re.findall('[0-9]+',h['content-range'][0]))
    assert end-low+1==sep
    return low,size,raw[:sep]
class Sheet:
    def __init__(self,a,fmt='VRML'):
        self.a=a;self.name=a['SHEETNO'];self.fmt=fmt
        self.url=a['Format_'+fmt]
        self.cache=ROOT/fmt/self.name;self.cache.mkdir(parents=True,exist_ok=True)
        self.records={};self.buf=b'';self.start=0
    def read(self,suffix=16384,full=False):
        cache=self.cache/('full.json' if full else 'end.json')
        if cache.exists():self.records=json.loads(cache.read_text());return
        for size in (suffix,262144,2097152):
            try:
                lo,n,raw=download(self.url,'-'+str(size))
            except RuntimeError as err:
                if '502' not in str(err) and '503' not in str(err):raise
                # A partially cached range can fail independently of the archive.
                lo,n,raw=download(self.url,'-'+str(size+9216))
            self.start,self.buf=lo,raw
            end=raw.rfind(b'PK\x05\x06')
            if end<0:raise ValueError('ZIP footer')
            begin=struct.unpack_from('<I',raw,end+16)[0]
            if full and lo>begin:continue
            for m in re.finditer(rb'PK\x01\x02',raw[max(0,begin-lo):]):
                i=max(0,begin-lo)+m.start()
                crc,l,rawlen,k=struct.unpack_from('<IIIH',raw,i+16)
                pos=struct.unpack_from('<I',raw,i+42)[0]
                file=raw[i+46:i+46+k].decode('ascii','replace').replace('\\','/').rsplit('/',1)[-1]
                if not re.fullmatch(r'[A-Za-z0-9_-]+\.[a-zA-Z0-9]+',file):continue
                self.records[file]=[pos,l,rawlen,crc]
            if self.records:break
        if not self.records:raise ValueError('empty directory')
        cache.write_text(json.dumps(self.records))
    def range(self,lo,hi):
        if self.start<=lo and self.start+len(self.buf)>=hi:return self.buf[lo-self.start:hi-self.start]
        start,n,buf=download(self.url,str(lo)+'-'+str(hi-1))
        self.start,self.buf=start,buf
        return buf[lo-start:hi-start]
    def get(self,file):
        p=self.cache/file
        if p.is_file():return p.read_bytes()
        pos,l,rawlen,crc=self.records[file]
        try:
            buf=self.range(pos,pos+l+192)
        except RuntimeError as err:
            if '502' not in str(err) and '503' not in str(err):raise
            lo=max(0,pos-256)
            buf=self.range(lo,pos+l+280)[pos-lo:]
        if buf[:4]!=b'PK\x03\x04':raise ValueError('missing ZIP member')
        n,extra=struct.unpack_from('<HH',buf,26)
        offset=30+n+extra
        c=buf[offset:offset+l]
        r=zlib.decompress(c,-15) if struct.unpack_from('<H',buf,8)[0]==8 else c
        assert len(r)==rawlen and zlib.crc32(r)==crc
        tmp=p.with_suffix(p.suffix+'.'+str(os.getpid())+'.tmp')
        tmp.write_bytes(r);tmp.replace(p)
        return r
    def terrain(self):
        ext='wrl' if self.fmt=='VRML' else self.fmt.lower()
        for name in self.records:
            if name[0]=='T' and name.lower().endswith('.'+ext):return self.get(name)
        return None
if __name__=='__main__':
    data=index();print(len(data),'published sheets',flush=True)
    a=at(float(sys.argv[1]),float(sys.argv[2]))
    sheet=Sheet(a,sys.argv[3] if len(sys.argv)>3 else 'VRML')
    sheet.read(full=True)
    print(sheet.name,len(sheet.records),'assets',list(sheet.records)[-4:],flush=True)
    d=sheet.terrain()
    if d:print(len(d),'bytes',d[:66])
