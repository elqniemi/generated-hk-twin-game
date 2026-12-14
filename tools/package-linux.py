#!/usr/bin/env python3
"""Stage and verify the portable Linux archive, never bundling host drivers."""
from pathlib import Path
import argparse
import gzip
import hashlib
import io
import re
import subprocess as sp
import tarfile
import tempfile

OUT=Path('dist/Harbour-Linux-x64.tar.gz')
BUILD=Path('build-linux')
DEPS=Path('raw/linux')
RUN=b'''#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
exec ./harbour "$@"
'''
ALLOWED={'ld-linux-x86-64.so.2','libm.so.6','libc.so.6','libGL.so.1'}

def contents():
    program=BUILD/'harbour'
    elf=sp.check_output(['objdump','-p',program],text=True)
    needed=set(re.findall(r'NEEDED\s+(\S+)',elf))
    assert needed and needed<=ALLOWED and 'elf64-x86-64' in elf,needed
    versions=sp.check_output(['objdump','-T',program],text=True)
    highest=max(tuple(map(int,s.split('.'))) for s in re.findall(r'GLIBC_([.\d]+)',versions))
    assert highest<=(2,34),highest
    print('Runtime',sorted(needed),'glibc',highest)
    files={
        'Play':RUN,'harbour':program,'PLAY.txt':Path('docs/linux.md').read_bytes().split(b'## Build')[0],
        'licenses/GCC.txt':BUILD/'GCC.txt','licenses/GPL-3.txt':BUILD/'GPL-3.txt',
        'licenses/GLM.txt':DEPS/'glm-1.0.1/copying.txt',
        'licenses/GLEW.txt':DEPS/'glew-2.2.0/LICENSE.txt',
        'licenses/GLFW.txt':DEPS/'glfw-3.4/LICENSE.md',
        'licenses/SDL2.txt':DEPS/'SDL2-2.32.10/LICENSE.txt',
        'third_party/earcut.LICENSE':Path('third_party/earcut.LICENSE'),
    }
    for name in ('stb_image','stb_image_write'):
        text=Path(f'third_party/{name}.h').read_bytes()
        files[f'licenses/{name}.txt']=text[text.index(b'ALTERNATIVE A - MIT License'):].split(b'*/')[0]
    for pattern in ('data/**/*','docs/*.md','licenses/*.txt','LICENSE*'):
        for p in Path().glob(pattern):
            if p.is_symlink():raise RuntimeError('Unexpected symlink '+str(p))
            if not p.is_file():continue
            if p.parts[0]=='data' and p.suffix not in {'.txt','.hk','.json','.jpg','.png','.frag','.vert','.glsl'}:
                raise RuntimeError(f'Unexpected runtime file {p}')
            files[p.as_posix()]=p
    for path in (*(f'data/basin/{i}.jpg' for i in range(8)),
                 'data/metro.hk','data/landmarks.hk','data/blocks.hk','data/rail.hk','data/shaders/world.frag',
                 'data/exits.txt','data/atlas.hk','data/atlas.jpg','data/routes.hk',
                 'data/indoor.hk','data/lamps.jpg','data/storeys.txt','data/sound.hk','docs/sources.md'):
        if path not in files:raise RuntimeError(f'Missing {path}')
    manifest=''.join(f'{digest(blob(f))}  {k}\n' for k,f in sorted(files.items()))
    return dict(files,SHA256SUMS=manifest.encode())

def blob(f):
    return f if isinstance(f,bytes) else f.read_bytes()

def digest(b):
    return hashlib.sha256(b).hexdigest()

def write(path,files):
    with path.open('wb') as f,gzip.GzipFile('',mode='wb',fileobj=f,compresslevel=3,mtime=0) as compressed, \
            tarfile.open(fileobj=compressed,mode='w|',format=tarfile.USTAR_FORMAT) as archive:
        for name,f in sorted(files.items()):
            data=blob(f)
            info=tarfile.TarInfo('Harbour/'+name)
            info.size=len(data)
            info.mtime=946684800
            info.mode=0o755 if name in ('Play','harbour') else 0o644
            archive.addfile(info,io.BytesIO(data))

def verify(path,files):
    pending={'Harbour/'+k:v for k,v in files.items()}
    with tarfile.open(path,'r|gz') as archive:
        for entry in archive:
            if not entry.isfile() or entry.name not in pending:raise RuntimeError(entry.name)
            expected=blob(pending.pop(entry.name))
            assert entry.size==len(expected)
            assert bool(entry.mode&0o111)==(entry.name in ('Harbour/Play','Harbour/harbour'))
            assert archive.extractfile(entry).read()==expected,entry.name
    assert not pending,list(pending)
    print(f'{len(files)} verified files, {path.stat().st_size} bytes')
    print(digest(path.read_bytes()),OUT)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify',action='store_true')
    files=contents()
    if parser.parse_args().verify:verify(OUT,files)
    else:
        OUT.parent.mkdir(exist_ok=True,parents=True)
        with tempfile.TemporaryDirectory(dir=OUT.parent) as tmp:
            candidate=Path(tmp)/OUT.name
            write(candidate,files)
            verify(candidate,files)
            candidate.replace(OUT)
