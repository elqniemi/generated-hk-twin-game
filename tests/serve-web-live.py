"""Small two-version reload, cache isolation and partial-update checks."""
import gzip
from pathlib import Path
import os
import re
import signal
import subprocess
import sys
import tempfile
from urllib.request import Request, urlopen
from urllib.error import HTTPError

root = Path(__file__).resolve().parents[1]


def stage(folder,n):
    # A growing shader, an unchanged large pack and a different client.
    size=1024*n
    (folder/'harbour.data').write_bytes(b'f'*size+b'streets'*800000)
    (folder/'harbour.js').write_bytes(b'getPreloadedPackage {filename:"/data/shaders/a.frag",start:0,end:'+str(size).encode()+b'}')
    (folder/'harbour.wasm').write_bytes(b'\x00asm'+bytes([n])*512)
    (folder/'harbour.html').write_bytes(b'<header></header><script src="harbour.js"></script>')
    (folder/'cover.jpg').write_bytes(b'jpeg')
    (folder/'icon.svg').write_bytes(b'icon')


def exercise(folder):
    stage(folder,1)
    guide=folder/'guide.html'
    server=subprocess.Popen([sys.executable,str(root/'tools/serve-web.py'),str(folder),'--live','--guide',str(guide)],
                            stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
    try:
        base=server.stdout.readline().strip()
        assert base.startswith('http://127.0.0.1:')
        def fetch(path,code=200):
            try:
                response=urlopen(base+path,timeout=10)
            except HTTPError as e:
                response=e
            with response:
                assert response.status==code,(path,response.status)
                return response.read()
        def info(html):
            assert b'Build ' in html and b'__ENDS__' not in html
            tag=re.search(rb'harbour.js\?build=([0-9a-f]{16})',html)[1].decode()
            return tag,[x.decode()[:16] for x in re.findall(rb"'([0-9a-f]{64})'",html)]
        old,blocks=info(fetch(''))
        assert len(blocks)==3
        fetch('Harbour-Walks.html',404)
        def reload():
            os.kill(server.pid,signal.SIGHUP)
            assert server.stdout.readline().startswith('Serving build ')
        guide.write_bytes(b'walk here')
        stage(folder,2);reload()
        new,nextblocks=info(fetch('Harbour.html?place=ozone'))
        assert old!=new and blocks[0]!=nextblocks[0]
        assert blocks[1:]==nextblocks[1:]
        assert fetch('Harbour-Walks.html')==b'walk here'
        for i,(tag,sums) in enumerate(((old,blocks),(new,nextblocks)),1):
            js=fetch('harbour.js?build='+tag)
            wasm=fetch('harbour.wasm?build='+tag)
            assert b'getPreloadedPackage' in js and wasm.startswith(b'\x00asm')
            assert wasm[-1]==i and fetch('world-0.bin?data='+sums[0])==b'f'*(i*1024)
            url=base+'world-1.bin?data='+sums[1]
            for encoding,expect in [('br, GZip',True), ('gzip;q=0, *',False), ('notgzip',False), ('identity',False)]:
                with urlopen(Request(url,headers={'Accept-Encoding':encoding}),timeout=10) as response:
                    assert (response.headers.get('Content-Encoding')=='gzip')==expect
                    assert response.headers['Vary']=='Accept-Encoding'
                    raw=response.read()
                    assert len(raw)==int(response.headers['Content-Length'])
                    if expect:
                        assert len(raw)<102400
                        raw=gzip.decompress(raw)
                    assert raw==(b'streets'*800000)[:4*1024*1024]
        fetch('world-1.bin.gz',404)
        fetch('.gz',404)
        fetch('world-0.bin?data='+'0'*16,404)
        (folder/'harbour.wasm').write_bytes(b'')
        os.kill(server.pid,signal.SIGHUP)
        assert server.stderr.readline().startswith('Keeping previous build')
        assert info(fetch(''))==(new,nextblocks)
        stage(folder,3);reload()
        fetch('harbour.wasm?build='+old,404)
        assert fetch('harbour.wasm?build='+new)[-1]==2
        # Changing a byte at a constant length must still offer a reload.
        tag,original=info(fetch(''))
        data=folder/'harbour.data'
        data.write_bytes(b'x'+data.read_bytes()[1:])
        reload()
        nexttag,newblocks=info(fetch(''))
        assert nexttag!=tag and newblocks[0]!=original[0] and newblocks[1:]==original[1:]
        launcher=folder/'harbour.html'
        launcher.write_bytes(launcher.read_bytes()+b'<!-- controls -->')
        reload()
        changed,unchanged=info(fetch(''))
        assert changed!=nexttag and unchanged==newblocks
        print('Live snapshots retain in-flight downloads, reject a broken client and reuse unchanged world blocks.')
    finally:
        server.terminate()
        server.wait(timeout=10)


if __name__=='__main__' and hasattr(signal,'SIGHUP'):
    with tempfile.TemporaryDirectory() as temp:
        exercise(Path(temp))
