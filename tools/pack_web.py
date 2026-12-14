"""Combine an Emscripten output into one file that also works over file://.

Runtime assets are split at base64 boundaries, then consumed and released one
block at a time. No HTTP, local server, browser extensions or service worker.
"""
from pathlib import Path
import base64
import re
import sys


def uri(path, mime):
    return 'data:'+mime+';base64,'+base64.b64encode(path.read_bytes()).decode('ascii')


def combine(source, dest):
    html=(source/'harbour.html').read_text(encoding='utf-8')
    js=(source/'harbour.js').read_text(encoding='utf-8')
    html=html.replace('url(cover.jpg)','url('+uri(source/'cover.jpg','image/jpeg')+')')
    html=html.replace('"icon.svg"','"'+uri(source/'icon.svg','image/svg+xml')+'"')
    if 'getPreloadedPackage' not in js or 'wasmBinary' not in js:
        raise ValueError('This Emscripten build did not expose package loading hooks')
    loader=r'<script\s+[^>]*src="(?:\./)?harbour\.js"[^>]*>\s*</script>'
    intro,outro=re.split(loader,html,maxsplit=1)
    dest.parent.mkdir(parents=True,exist_ok=True)
    tmp=dest.with_suffix('.tmp')
    with tmp.open('w',encoding='utf-8') as out:
        out.write(intro)
        # Decode while the browser is still parsing. Holding a NodeList of
        # all Base64 tags keeps the entire encoded world alive until the last
        # byte has been copied. Each short script consumes only its sibling.
        out.write('''<script>
function harbourPacket(size,tag){
 const bytes=new Uint8Array(size);
 let ptr=0;
 return {
  read(block){
   const text=block.textContent;
   block.remove();
   if(bytes.setFromBase64){
    const part=bytes.subarray(ptr).setFromBase64(text);
    if(part.read!==text.length)throw Error('World block exceeds advertised size');
    ptr+=part.written;
   }else if(Uint8Array.fromBase64){
    const part=Uint8Array.fromBase64(text);
    bytes.set(part,ptr);ptr+=part.length;
   }else{
    const part=atob(text);
    for(let i=0;i<part.length;++i)bytes[ptr++]=part.charCodeAt(i);
   }
   if(tag==='data'&&!failed){
    progress(.94*ptr/size);
    statusText.textContent='Loading Hong Kong · '+Math.round(ptr/1e6)+' / '+Math.round(size/1e6)+' MB';
   }
  },
  finish(){
   if(ptr!==size)throw Error('Incomplete '+tag+' file');
   return bytes;
  }
 };
}
let harbourInput,harbourData;
</script>
''')
        for tag in ('data','wasm'):
            filename=source/('harbour.'+tag)
            size=filename.stat().st_size
            out.write(f"<script>harbourInput=harbourPacket({size},'{tag}')</script>\n")
            with filename.open('rb') as binary:
                while data:=binary.read(3*1024*1024):
                    out.write('<script type="application/octet-stream" class="pack-'+tag+'">')
                    out.write(base64.b64encode(data).decode('ascii'))
                    out.write('</script><script>harbourInput.read(document.currentScript.previousElementSibling)</script>\n')
            target='harbourData' if tag=='data' else 'Module.wasmBinary'
            out.write(f'<script>{target}=harbourInput.finish();harbourInput=null</script>\n')
        out.write('''<script>
Module.getPreloadedPackage=function(name,size){
 if(harbourData.byteLength!==size)throw Error('World size mismatch');
 const result=harbourData.buffer;
 harbourData=null;
 return result;
};
''')
        out.write('</script>\n<script>')
        out.write(js.replace('</script','<\\/script'))
        out.write('</script>\n')
        out.write(outro)
    tmp.replace(dest)
    print(dest,format(dest.stat().st_size/1048576,'.2f'),'MiB')


if __name__=='__main__':
    combine(Path(sys.argv[1] if len(sys.argv)>1 else 'build-web'),
            Path(sys.argv[2] if len(sys.argv)>2 else 'dist/Harbour.html'))
