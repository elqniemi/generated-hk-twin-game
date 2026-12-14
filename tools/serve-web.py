"""Loopback-only host for a snapshot of the Emscripten game files.

A different random URL path isolates each run. Possession of that URL grants
access, so use a separate authenticated proxy if access control is required.
No directory listings, dynamic filesystem traversal, cookies or telemetry.
With --live, send SIGHUP after verifying a build to replace the snapshot.
"""
import argparse
from hashlib import sha256
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import re
from pathlib import Path
import secrets
import signal
import sys
import threading

from web_assets import snapshot


class Release:
    def __init__(self, root, live, guide=None):
        self.files=snapshot(root)
        version=sha256(self.files['harbour.js'][0]+self.files['harbour.wasm'][0]).hexdigest()[:16]
        self.version=version
        self.tags={}
        for key,(blob,_,_) in self.files.items():
            if key.startswith('world-'):
                self.tags[key]='data='+sha256(blob).hexdigest()[:16]
            elif key in ('harbour.js','harbour.wasm'):
                self.tags[key]='build='+version
        if live:
            html,mime,zipped=self.files['']
            label=' <small>Build '+version[:8]+'</small>'
            if guide and guide.is_file() and not guide.is_symlink():
                self.files['Harbour-Walks.html']=(guide.read_bytes(),mime,False)
                label+=' <a href="Harbour-Walks.html" style="color:var(--amber)">Walks</a>'
            self.files['']=(html.replace(b'</header>',label.encode()+b'</header>',1),mime,zipped)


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
            update=Release(root,live,guide)
            current=releases[0]
            # Share the actual immutable byte strings for unchanged files.
            # A browser already downloading the previous version can finish
            # that version with its original checksums, JS and Wasm.
            for key,tag in update.tags.items():
                if tag==current.tags.get(key):
                    update.files[key]=current.files[key]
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
            compressed=key+'.gz' in files and 'gzip' in self.headers.get('Accept-Encoding','')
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
