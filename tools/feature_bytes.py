"""Lossless byte filter for the city compiler's feature pages.

The directory and zlib streams are unchanged. Each page can use the original
records or a metadata stream followed by twelve planes of vertex bytes.
Vertex differences act on the three uint32 bit patterns, including signed
zero. No coordinate conversion, rounding or point reordering takes place.
"""
from pathlib import Path
import struct
import zlib

TAG = b'\xffXY1'
HEADER = struct.Struct('<HH')
U16 = struct.Struct('<H')
U32 = struct.Struct('<I')
XYZ = struct.Struct('<III')
MASK = 0xffffffff


def _records(data, inline):
    """Split records without interpreting names, measurements or floats."""
    pos = 0
    while pos < len(data):
        start = pos
        kind = data[pos]
        count, name = HEADER.unpack_from(data, pos+16)
        pos += 20+name
        first = pos
        if inline:
            pos += XYZ.size*count
        tail = pos
        if kind == 1:                       # building shop list
            shops, = U16.unpack_from(data, pos)
            pos += 2
            for _ in range(shops):
                pos += 9+U16.unpack_from(data, pos+7)[0]
        elif kind == 7:                     # polygon ring ends
            pos += 2+2*U16.unpack_from(data, pos)[0]
        if pos > len(data):
            raise ValueError('Truncated feature metadata')
        yield start, first, tail, pos, count


def filter_page(data):
    meta, coords = bytearray(), bytearray()
    for start, first, tail, end, _ in _records(data, True):
        meta += data[start:first]
        coords += data[first:tail]
        meta += data[tail:end]
    count = len(coords)//XYZ.size
    last = [0, 0, 0]
    for i, point in enumerate(XYZ.iter_unpack(coords)):
        delta = []
        for axis, word in enumerate(point):
            v = (word-last[axis]) & MASK
            last[axis] = word
            delta.append(((v << 1) ^ -(v >> 31)) & MASK)
        XYZ.pack_into(coords, i*12, *delta)
    return TAG+U32.pack(count)+meta+b''.join(coords[i::12] for i in range(12))


def expand_page(data):
    """Python tools consume the same original records on both formats."""
    if not data.startswith(TAG):
        return data
    count, = U32.unpack_from(data, 4)
    offset = len(data)-12*count
    if offset < 8:
        raise ValueError('Truncated feature vertices')
    coords = bytearray(12*count)
    for i in range(12):
        coords[i::12] = data[offset+i*count:offset+(i+1)*count]
    last = [0, 0, 0]
    for i, delta in enumerate(XYZ.iter_unpack(coords)):
        for axis, v in enumerate(delta):
            last[axis] = (last[axis]+((v >> 1) ^ -(v & 1))) & MASK
        XYZ.pack_into(coords, i*12, *last)
    out = bytearray()
    meta = data[8:offset]
    pos = 0
    for start, first, tail, end, n in _records(meta, False):
        out += meta[start:first]
        out += coords[pos:pos+n*12]
        pos += n*12
        out += meta[tail:end]
    if pos != len(coords):
        raise ValueError('Incorrect vertex count in feature page')
    return bytes(out)


def compress_page(data):
    """Select per page. Short pages often compress best unmodified."""
    baseline = zlib.compress(data, 6)
    if len(data) >= 128:
        packed = filter_page(data)
        candidate = zlib.compress(packed, 6)
        if len(candidate) < len(baseline):
            return candidate, len(packed)
    return baseline, len(data)


def repack(source, output):
    """Re-encode a survey without rerunning its original GIS import."""
    directory = struct.Struct('<hhIII')
    source, output = Path(source), Path(output)
    if source.resolve() == output.resolve():
        raise ValueError('Choose a separate output for the verification pass')
    tiles = filtered = vertices = 0
    with source.open('rb') as src, output.open('wb') as dest:
        size, = U32.unpack(src.read(4))
        entries = list(directory.iter_unpack(src.read(directory.size*size)))
        dest.write(U32.pack(size))
        dest.seek(4+directory.size*size)
        headers = []
        for x,z,pos,n,raw in entries:
            src.seek(pos)
            original = zlib.decompress(src.read(n))
            if len(original) != raw:
                raise ValueError(f'Bad source length at {x},{z}')
            original = expand_page(original)
            payload, length = compress_page(original)
            page = zlib.decompress(payload)
            if len(page) != length or expand_page(page) != original:
                raise ValueError(f'Round trip failed at {x},{z}')
            tiles += 1
            if page.startswith(TAG):
                filtered += 1
                vertices += U32.unpack_from(page, 4)[0]
            headers.append(directory.pack(x,z,dest.tell(),len(payload),length))
            dest.write(payload)
        dest.seek(4)
        dest.writelines(headers)
    print(source.name, tiles, 'pages verified,', filtered, 'filtered,', vertices, 'predicted vertices,',
          source.stat().st_size, 'to', output.stat().st_size, 'bytes', flush=True)


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    options = parser.parse_args()
    repack(options.source, options.output)
