"""Create the same checked, resumable WebGL download for static and local hosting."""
import gzip
import hashlib
import re

CHUNK=4*1024*1024
SCRIPT="""<script>
(async function(){
 const total=__LENGTH__,ends=__ENDS__,count=ends.length;
 const checksums=__CHECKSUMS__;
 let bytes=new Uint8Array(total),loaded=0,next=0;
 async function work(){
  while(next<count){
   const i=next++,start=i?ends[i-1]:0;
   for(let attempt=0;;attempt++){
    const controller=new AbortController();
    const timer=setTimeout(()=>controller.abort(),60000);
    try{
     const r=await fetch(__BLOCK_URL__,{cache:attempt?'reload':'force-cache',signal:controller.signal});
     if(!r.ok)throw Error('HTTP '+r.status);
     const data=new Uint8Array(await r.arrayBuffer());
     if(data.length!==ends[i]-start)throw Error('Incomplete file');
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

def block_ends(data, program):
    """Restart 4 MiB blocks after shader groups.

    Emscripten concatenates files. A one-byte change in GLSL would otherwise
    invalidate every subsequent block, including whole terrain and street
    packs. Respect the byte positions in the generated metadata. Other
    metadata formats can safely fall back to uniform blocks.
    """
    marks = []
    entries = re.finditer(rb'"?filename"?\s*:\s*"([^"]+)"\s*,\s*"?start"?\s*:\s*(\d+)\s*,\s*"?end"?\s*:\s*(\d+)', program)
    for entry in entries:
        name, start, end = entry.groups()
        if not name.endswith((b'.glsl', b'.frag', b'.vert')):
            continue
        start, end = int(start), int(end)
        if not 0 <= start < end <= len(data):
            continue
        if marks and marks[-1] == start:
            marks[-1] = end
        elif not marks or marks[-1] < start:
            marks.append(end)
    cuts = [0]
    for end in [*marks, len(data)]:
        cuts.extend(range(cuts[-1]+CHUNK, end, CHUNK))
        if cuts[-1] != end:
            cuts.append(end)
    return cuts[1:]


def snapshot(root, *, static=False):
    """Only these six build outputs are inputs. Do not copy the build tree."""
    data=(root/'harbour.data').read_bytes()
    html=(root/'harbour.html').read_text(encoding='utf-8')
    digest=lambda b:hashlib.sha256(b).hexdigest()

    program=(root/'harbour.js').read_bytes()
    wasm=(root/'harbour.wasm').read_bytes()
    if not data or not wasm.startswith(b'\x00asm') or b'getPreloadedPackage' not in program:
        raise ValueError('Expected a complete Harbour WebGL build')
    ends=block_ends(data,program)
    parts=[data[start:end] for start,end in zip([0]+ends,ends)]
    sums=[digest(part) for part in parts]
    version=digest(program+wasm)
    if not static:
        # A rebuild can change only a shader byte or a launcher control.
        # The reload notice must catch these even when linker output,
        # lengths, offsets and Wasm bytes are all unchanged.
        version=digest((version+digest(html.encode())+''.join(sums)).encode())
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
    js=(SCRIPT.replace('__LENGTH__',str(len(data))).replace('__ENDS__',str(ends))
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
    for i,part in enumerate(parts):
        name=f'assets/world/{sums[i]}.bin' if static else f'world-{i}.bin'
        files[name]=(part,'application/octet-stream',False)
    return files
