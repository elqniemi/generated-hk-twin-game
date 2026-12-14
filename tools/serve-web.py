"""Loopback-only host for a snapshot of the six Emscripten game files.

A different random URL path isolates each run. Possession of that URL grants
access, so use a separate authenticated proxy if access control is required.
No directory listings, dynamic filesystem traversal, cookies or telemetry.
"""
import argparse
import gzip
import hashlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import re
from pathlib import Path
import secrets

CHUNK=4*1024*1024
SCRIPT="""<script>
(async function(){
 const total=__LENGTH__,block=__BLOCK__,count=Math.ceil(total/block);
 const checksums=__CHECKSUMS__,build='__VERSION__';
 let bytes=new Uint8Array(total),loaded=0,next=0;
 async function work(){
  while(next<count){
   const i=next++,start=i*block;
   for(let attempt=0;;attempt++){
    const controller=new AbortController();
    const timer=setTimeout(()=>controller.abort(),60000);
    try{
     const r=await fetch('world-'+i+'.bin?data='+checksums[i].slice(0,16),{cache:attempt?'reload':'force-cache',signal:controller.signal});
     if(!r.ok)throw Error('HTTP '+r.status);
     const data=new Uint8Array(await r.arrayBuffer());
     if(data.length!==Math.min(total-start,block))throw Error('Incomplete file');
     if(globalThis.crypto&&crypto.subtle){
      const digest=new Uint8Array(await crypto.subtle.digest('SHA-256',data));
      const hex=Array.from(digest,b=>b.toString(16).padStart(2,'0')).join('');
      if(hex!==checksums[i])throw Error('World data failed its integrity check');
     }
     bytes.set(data,start);loaded+=data.length;break;
    }catch(error){
     if(attempt>=3)throw error;
     await new Promise(resolve=>setTimeout(resolve,500*2**attempt));
    }finally{clearTimeout(timer)}
   }
   if(!failed){
    progress(.94*loaded/total);
    statusText.textContent='Loading Hong Kong · '+Math.round(loaded/1e6)+' / '+Math.round(total/1e6)+' MB';
   }
  }
 }
 await Promise.all(Array.from({length:5},work));
 Module.getPreloadedPackage=function(){const result=bytes.buffer;bytes=null;return result};
 Module.locateFile=(path,base)=>base+path+'?build='+build;
 statusText.textContent='Starting WebGL 2…';
 const script=document.createElement('script');
 script.src='harbour.js?build='+build;script.onerror=()=>failure('Unable to load the game. Reload to try again.');
 document.body.appendChild(script);
})().catch(err=>failure('Download interrupted. Reload to resume. '+err.message));
</script>"""

def snapshot(root):
    data=(root/'harbour.data').read_bytes()
    html=(root/'harbour.html').read_text(encoding='utf-8')
    digest=lambda b:hashlib.sha256(b).hexdigest()
    sums=[digest(data[i:i+CHUNK]) for i in range(0,len(data),CHUNK)]
    version=digest((root/'harbour.js').read_bytes()+(root/'harbour.wasm').read_bytes())[:16]
    js=(SCRIPT.replace('__LENGTH__',str(len(data))).replace('__BLOCK__',str(CHUNK))
        .replace('__CHECKSUMS__',repr(sums)).replace('__VERSION__',version))
    html,n=re.subn(r'<script\s+[^>]*src="(?:\./)?harbour\.js"[^>]*>\s*</script>',lambda _:js,html)
    if n!=1:
        raise ValueError('Missing game loader')
    files={'':(html.encode(),'text/html; charset=utf-8',False)}
    for name,mime in [('cover.jpg','image/jpeg'),('icon.svg','image/svg+xml'),
                      ('harbour.js','application/javascript'),('harbour.wasm','application/wasm')]:
        blob=(root/name).read_bytes()
        files[name]=(blob,mime,False)
        if name.endswith(('.js','.wasm')):
            files[name+'.gz']=(gzip.compress(blob,compresslevel=3,mtime=0),mime,True)
    for i,offset in enumerate(range(0,len(data),CHUNK)):
        files[f'world-{i}.bin']=(data[offset:offset+CHUNK],'application/octet-stream',False)
    return files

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
