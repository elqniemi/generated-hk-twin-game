"""Loopback-only host for a snapshot of the Emscripten game files.

A different random URL path isolates each run. Possession of that URL grants
access, so use a separate authenticated proxy if access control is required.
No directory listings, dynamic filesystem traversal, cookies or telemetry.
With --live, send SIGHUP after verifying a build to replace the snapshot.
"""
import argparse
import gzip
import zlib
from hashlib import sha256
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import re
from pathlib import Path
import secrets
import signal
import sys
import threading

from web_assets import snapshot


def accepts_gzip(header):
    wildcard=False
    for part in header.lower().split(','):
        token,*params=part.split(';')
        token=token.strip()
        if token not in ('gzip','*'):
            continue
        enabled=True
        for param in params:
            key,_,value=param.strip().partition('=')
            if key.strip()=='q':
                try:
                    enabled=0<float(value)<=1
                except ValueError:
                    enabled=False
        if token=='gzip':
            return enabled
        wildcard=enabled
    return wildcard


def packed_variant(blob):
    # Most surfaces are JPEGs and most map tiles already have their own
    # zlib stream. Probe the start, interior and end of mixed blocks. A
    # packet is worth keeping only if it saves at least 2% on the wire.
    n=len(blob)
    k=12288
    if n>5*k:
        test=b''.join(blob[i:i+k] for i in (0,n//4,n//2,n*3//4,n-k))
        if len(zlib.compress(test,1))>=.996*len(test):
            return None
    data=gzip.compress(blob,compresslevel=5,mtime=0)
    return data if len(data)<n*.98 else None


class Release:
    def __init__(self, root, live, guide=None, previous=None):
        self.files=snapshot(root)
        version=re.search(rb'harbour\.js\?build=([0-9a-f]{16})',self.files[''][0])[1].decode()
        self.version=version
        self.tags={}
        for key,(blob,mime,_) in list(self.files.items()):
            if key.startswith('world-') and key.endswith('.bin'):
                self.tags[key]='data='+sha256(blob).hexdigest()[:16]
                if previous and self.tags[key]==previous.tags.get(key):
                    self.files[key]=previous.files[key]
                    if key+'.gz' in previous.files:
                        self.files[key+'.gz']=previous.files[key+'.gz']
                    continue
                small=packed_variant(blob)
                if small is not None:
                    self.files[key+'.gz']=(small,mime,True)
            elif key in ('harbour.js','harbour.wasm'):
                self.tags[key]='build='+version
        if live:
            html,mime,zipped=self.files['']
            label=' <small>Build '+version[:8]+'</small>'
            if guide and guide.is_file() and not guide.is_symlink():
                data=guide.read_bytes()
                self.files['Harbour-Walks.html']=(data,mime,False)
                self.files['Harbour-Walks.html.gz']=(gzip.compress(data,compresslevel=2,mtime=0),mime,True)
                label+=' <a href="Harbour-Walks.html" style="color:var(--amber)">Walks</a>'
            self.files['']=(html.replace(b'</header>',label.encode()+b'</header>',1),mime,zipped)
        self.files['.gz']=(gzip.compress(self.files[''][0],compresslevel=5,mtime=0),self.files[''][1],True)


def serve(root,path,port,live=False,guide=None):
    if not re.fullmatch('[a-zA-Z0-9_-]{20,128}',path):
        raise ValueError('Use a random path with at least 20 safe characters')
    releases=(Release(root,live,guide),)
    prefix='/'+path+'/'
    pending=threading.Event()
    worker=None

    def refresh():
        nonlocal releases
        try:
            current=releases[0]
            # Share the exact immutable world and compressed byte strings.
            # An in-flight download keeps its old JS, Wasm and checksums.
            update=Release(root,live,guide,current)
            releases=update,current
            print('Serving build '+update.version,flush=True)
        except Exception as error:
            print('Keeping previous build after reload failed:',error,file=sys.stderr,flush=True)

    class Server(ThreadingHTTPServer):
        def service_actions(self):
            nonlocal worker
            if pending.is_set() and not (worker and worker.is_alive()):
                pending.clear()
                worker=threading.Thread(target=refresh,daemon=True)
                worker.start()

    class Game(BaseHTTPRequestHandler):
        protocol_version='HTTP/1.1'
        def log_message(self,*args):pass
        def do_HEAD(self):self.reply(False)
        def do_GET(self):self.reply(True)
        def reply(self,send):
            request,_,query=self.path.partition('?')
            key=request[len(prefix):]
            available=releases
            if not request.startswith(prefix) or key.endswith('.gz'):
                self.send_error(404);return
            if live and key=='Harbour.html':
                key=''
            release=available[0]
            tagged=key and re.fullmatch(r'(?:build|data)=[0-9a-f]{16}',query)
            if live and tagged:
                release=next((v for v in available if v.tags.get(key)==query),None)
            if not release or key not in release.files:
                self.send_error(404);return
            files=release.files
            compressed=key+'.gz' in files and accepts_gzip(self.headers.get('Accept-Encoding',''))
            blob,mime,zipped=files[key+'.gz' if compressed else key]
            self.send_response(200)
            self.send_header('Content-Type',mime)
            self.send_header('Content-Length',str(len(blob)))
            self.send_header('Cache-Control','private, max-age=86400, immutable' if tagged else 'no-store')
            if zipped:self.send_header('Content-Encoding','gzip')
            if live:self.send_header('X-Harbour-Build',release.version)
            self.send_header('Vary','Accept-Encoding')
            self.send_header('X-Robots-Tag','noindex, nofollow')
            self.send_header('Referrer-Policy','no-referrer')
            self.send_header('X-Content-Type-Options','nosniff')
            self.send_header('X-Frame-Options','DENY')
            self.send_header('Cross-Origin-Resource-Policy','same-origin')
            self.end_headers()
            if send:
                try:self.wfile.write(blob)
                except (ConnectionError,TimeoutError):pass
    if live:
        signal.signal(signal.SIGHUP,lambda *_: pending.set())
    server=Server(('127.0.0.1',port),Game)
    print(f'http://127.0.0.1:{server.server_port}{prefix}',flush=True)
    server.serve_forever()

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build',type=Path)
    parser.add_argument('--port',type=int,default=0)
    parser.add_argument('--path-file',type=Path)
    parser.add_argument('--live',action='store_true',help='Use SIGHUP to activate a new build')
    parser.add_argument('--guide',type=Path,help='Serve a compiled route guide with the live build')
    args=parser.parse_args()
    if args.live and not hasattr(signal,'SIGHUP'):
        parser.error('This platform has no SIGHUP. Omit --live for a fixed snapshot.')
    if args.guide and not args.live:parser.error('--guide requires --live')
    serve(args.build,args.path_file.read_text().strip() if args.path_file else secrets.token_urlsafe(24),
          args.port,args.live,args.guide)
