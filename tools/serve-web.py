"""Loopback-only host for a snapshot of the six Emscripten game files.

A different random URL path isolates each run. Possession of that URL grants
access, so use a separate authenticated proxy if access control is required.
No directory listings, dynamic filesystem traversal, cookies or telemetry.
"""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import re
from pathlib import Path
import secrets

from web_assets import snapshot

def serve(root,path,port):
    if not re.fullmatch('[a-zA-Z0-9_-]{20,128}',path):
        raise ValueError('Use a random path with at least 20 safe characters')
    files=snapshot(root)
    prefix='/'+path+'/'
    class Game(BaseHTTPRequestHandler):
        protocol_version='HTTP/1.1'
        def log_message(self,*args):pass
        def do_HEAD(self):self.reply(False)
        def do_GET(self):self.reply(True)
        def reply(self,send):
            request=self.path.partition('?')[0]
            key=request[len(prefix):]
            if not request.startswith(prefix) or key not in files or key.endswith('.gz'):
                self.send_error(404);return
            compressed=key+'.gz' in files and 'gzip' in self.headers.get('Accept-Encoding','')
            blob,mime,zipped=files[key+'.gz' if compressed else key]
            self.send_response(200)
            self.send_header('Content-Type',mime)
            self.send_header('Content-Length',str(len(blob)))
            self.send_header('Cache-Control','private, max-age=86400, immutable' if key else 'no-store')
            if zipped:self.send_header('Content-Encoding','gzip')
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
    server=ThreadingHTTPServer(('127.0.0.1',port),Game)
    print(f'http://127.0.0.1:{server.server_port}{prefix}',flush=True)
    server.serve_forever()

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build',type=Path)
    parser.add_argument('--port',type=int,default=0)
    parser.add_argument('--path-file',type=Path)
    args=parser.parse_args()
    serve(args.build,args.path_file.read_text().strip() if args.path_file else secrets.token_urlsafe(24),args.port)
