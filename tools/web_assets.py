"""Create the same checked, resumable WebGL download for static and local hosting."""
import gzip
import hashlib
import re

CHUNK=4*1024*1024
SCRIPT="""<script>
(async function(){
 const total=__LENGTH__,block=__BLOCK__,count=Math.ceil(total/block);
 const checksums=__CHECKSUMS__;
 let bytes=new Uint8Array(total),loaded=0,next=0;
 async function work(){
  while(next<count){
   const i=next++,start=i*block;
   for(let attempt=0;;attempt++){
    const controller=new AbortController();
    const timer=setTimeout(()=>controller.abort(),60000);
    try{
     const r=await fetch(__BLOCK_URL__,{cache:attempt?'reload':'force-cache',signal:controller.signal});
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
 __LOCATE__
 statusText.textContent='Starting WebGL 2…';
 const script=document.createElement('script');
 script.src='__SCRIPT__';script.onerror=()=>failure('Unable to load the game. Reload to try again.');
 document.body.appendChild(script);
})().catch(err=>failure('Download interrupted. Reload to resume. '+err.message));
</script>"""

def snapshot(root, *, static=False):
    """Only these six build outputs are inputs. Do not copy the build tree."""
    data=(root/'harbour.data').read_bytes()
    html=(root/'harbour.html').read_text(encoding='utf-8')
    digest=lambda b:hashlib.sha256(b).hexdigest()
    sums=[digest(data[i:i+CHUNK]) for i in range(0,len(data),CHUNK)]
    program=(root/'harbour.js').read_bytes()
    wasm=(root/'harbour.wasm').read_bytes()
    if not data or not wasm.startswith(b'\x00asm') or b'getPreloadedPackage' not in program:
        raise ValueError('Expected a complete Harbour WebGL build')
    version=digest(program+wasm)
    # Group JS and Wasm in one content-addressed directory. Emscripten
    # resolves the companion Wasm file beside the script. With static hosting
    # unchanged blocks can stay cached even after a new client is deployed.
    if static:
        prefix=f'assets/{version}/'
        script=prefix+'harbour.js'
        locate=''
        chunk_url="'assets/world/'+checksums[i]+'.bin'"
    else:
        prefix=''
        script='harbour.js?build='+version[:16]
        locate=f"Module.locateFile=(path,base)=>base+path+'?build={version[:16]}';"
        chunk_url="'world-'+i+'.bin?data='+checksums[i].slice(0,16)"
    js=(SCRIPT.replace('__LENGTH__',str(len(data))).replace('__BLOCK__',str(CHUNK))
        .replace('__CHECKSUMS__',repr(sums)).replace('__BLOCK_URL__',chunk_url)
        .replace('__LOCATE__',locate).replace('__SCRIPT__',script))
    html,n=re.subn(r'<script\s+[^>]*src="(?:\./)?harbour\.js"[^>]*>\s*</script>',lambda _:js,html)
    if n!=1:
        raise ValueError('Missing game loader')
    files={
        'index.html' if static else '':(html.encode(),'text/html; charset=utf-8',False),
        'cover.jpg':((root/'cover.jpg').read_bytes(),'image/jpeg',False),
        'icon.svg':((root/'icon.svg').read_bytes(),'image/svg+xml',False),
    }
    for name,mime,blob in [('harbour.js','application/javascript',program),
                           ('harbour.wasm','application/wasm',wasm)]:
        files[prefix+name]=(blob,mime,False)
        if not static:
            files[name+'.gz']=(gzip.compress(blob,compresslevel=3,mtime=0),mime,True)
    for i,offset in enumerate(range(0,len(data),CHUNK)):
        name=f'assets/world/{sums[i]}.bin' if static else f'world-{i}.bin'
        files[name]=(data[offset:offset+CHUNK],'application/octet-stream',False)
    return files
