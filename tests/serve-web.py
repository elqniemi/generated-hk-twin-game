"""Check the loopback host against the exact compiled assets. No browser needed."""
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from http.client import HTTPConnection
from pathlib import Path
import gzip
import re
import subprocess as sp
import sys
import urllib.parse

root=Path(__file__).resolve().parents[1]
build=Path(sys.argv[1]) if len(sys.argv)>1 else root/'build-web'
server=sp.Popen([sys.executable,str(root/'tools/serve-web.py'),str(build)],stdout=sp.PIPE,text=True)
try:
    url=urllib.parse.urlsplit(server.stdout.readline().strip())
    assert url.hostname=='127.0.0.1' and len(url.path)>20
    def load(name,status=200,method='GET',absolute=False):
        conn=HTTPConnection(url.hostname,url.port,timeout=10)
        try:
            conn.request(method,('' if absolute else url.path)+name,headers={'Accept-Encoding':'gzip'})
            response=conn.getresponse()
            assert response.status==status,(name,status,response.status)
            data=response.read()
            if status==200:
                assert response.getheader('Referrer-Policy')=='no-referrer'
                assert 'noindex' in response.getheader('X-Robots-Tag')
                if method=='GET':assert len(data)==int(response.getheader('Content-Length'))
            return gzip.decompress(data) if response.getheader('Content-Encoding')=='gzip' else data
        finally:
            conn.close()
    html=load('?quality=0&place=macchina&enter')
    assert b'Module.getPreloadedPackage' in html and b'Loading Hong Kong' in html
    assert not any(key in html for key in (b'__VERSION__',b'__LENGTH__',b'__CHECKSUMS__',b'__BLOCK__'))
    assert load('harbour.js?build=123')==(build/'harbour.js').read_bytes()
    assert b'WASD' in html and not load('harbour.wasm',method='HEAD')
    for name in ['cover.jpg','icon.svg','harbour.wasm','harbour.js']:
        assert load(name)==(build/name).read_bytes(),name
    data=build/'harbour.data'
    count=len(re.findall(rb"'[a-f0-9]{64}'",html))
    assert count>1
    h=sha256()
    with ThreadPoolExecutor(max_workers=5) as pool:
        for chunk in pool.map(load,[f'world-{i}.bin' for i in range(count)]):
            assert 0<len(chunk)<=4194304
            assert sha256(chunk).hexdigest().encode() in html
            h.update(chunk)
    assert h.hexdigest()==sha256(data.read_bytes()).hexdigest()
    for bad in ['../README.md','%2e%2e/README.md','.git/config','src/main.cpp','harbour.data',
                'harbour.js.gz','world--1.bin',f'world-{count}.bin','path','/']:
        load(bad,404)
    load('/',404,absolute=True)
    load('/harbour.wasm',404,absolute=True)
    load('harbour.js',501,'POST')
    print(f'{count} blocks, {data.stat().st_size} bytes, matched {h.hexdigest()}. Restricted path tests passed.')
finally:
    server.terminate()
    server.wait(timeout=10)
