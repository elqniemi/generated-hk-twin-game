"""Store the offline film's colour and depth losslessly, one frame per block.

Run from the root with NumPy and the optional zstandard module installed.
    python3 tools/film_stock.py pack raw/one-frame/shoot
    python3 tools/film_stock.py verify raw/one-frame/shoot
    python3 tools/film_stock.py pack raw/one-frame/shoot nathan --trim-raw
    python3 tools/film_stock.py unpack raw/one-frame/shoot nathan

The lab reads the compact takes directly. Unpack only when another tool
needs the original two streams. PCM, camera poses and input tracks stay in
place. The ZIP is an internal working format, separate from the game.
"""
from argparse import ArgumentParser, RawDescriptionHelpFormatter
from concurrent.futures import ProcessPoolExecutor
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

import numpy as np


PACK = 'take.stock.zip'
RAW = ('take.rgba', 'take.z')


def codec():
    try:
        import zstandard
    except ModuleNotFoundError as e:
        raise RuntimeError('Install the Python zstandard package to use packed exposures') from e
    return zstandard


def inputs(root):
    # The two original files take precedence after a new exposure. A prior
    # archive can still supply both streams if trimming was interrupted.
    if (root/PACK).is_file() and not all((root/f).is_file() for f in RAW):
        return (PACK,)
    return RAW


def shapes(meta):
    w, h, n = meta['width'], meta['height'], len(meta['indices'])
    if min(w, h, n) < 1:
        raise ValueError('Empty exposure')
    return ((n, h, w, 4), (n, 1+w*h))


def layout(meta):
    return tuple(int(np.prod(shape))*size for shape, size in zip(shapes(meta), (1, 4)))


def header(file, root):
    index = json.loads(file.read('index.json'))
    if index['version'] != 1 or index['source'] != sha256((root/'take.json').read_bytes()).hexdigest():
        raise ValueError(f'Stale exposure archive in {root}')
    return index


def complete(root, meta):
    if inputs(root) == RAW:
        return all((root/f).is_file() and (root/f).stat().st_size == size
                   for f, size in zip(RAW, layout(meta)))
    with ZipFile(root/PACK) as file:
        header(file, root)
        expected = {f'{i:05d}.{p}.zst' for i in range(len(meta['indices'])) for p in (0, 1)}
        return set(file.namelist()) == expected | {'index.json'}


def predict(frame, plane):
    if plane == 0:
        # G, R-G and B-G correlate strongly in street scenes. Keep alpha,
        # including any values other than 255. Differencing wraps mod 256.
        a = frame.reshape(-1, 4).copy()
        a[:, 0] -= a[:, 1]
        a[:, 2] -= a[:, 1]
        a[1:] = a[1:]-a[:-1]
        return np.ascontiguousarray(a.T)
    # This includes the near plane. Never do arithmetic on the floats.
    v = frame.view('<u4')
    delta = np.empty_like(v)
    delta[0] = v[0]
    np.subtract(v[1:], v[:-1], out=delta[1:])
    return delta


def recover(data, plane, shape):
    if plane == 0:
        a = np.frombuffer(data, 'u1').reshape(4, -1).cumsum(axis=1, dtype='u1')
        a[0] += a[1]
        a[2] += a[1]
        return np.ascontiguousarray(a.T).reshape(shape)
    return np.frombuffer(data, '<u4').cumsum(dtype='<u4').view('<f4').reshape(shape)


class Frames:
    def __init__(self, root, meta, archive=None):
        self.shape = shapes(meta)
        self.archive = None
        if archive is None and inputs(root) == RAW:
            if not complete(root, meta):
                raise ValueError(f'Incomplete exposure in {root}')
            self.maps = tuple(np.memmap(root/f, dtype, 'r', shape=shape)
                              for f, dtype, shape in zip(RAW, ('u1', '<f4'), self.shape))
        else:
            self.zstd = codec()
            self.decoder = self.zstd.ZstdDecompressor()
            self.archive = ZipFile(archive or root/PACK)
            self.index = header(self.archive, root)

    def read(self, i, plane):
        if self.archive is None:
            return self.maps[plane][i]
        block = self.archive.read(f'{i:05d}.{plane}.zst')
        shape = self.shape[plane][1:]
        size = int(np.prod(shape)) * (4 if plane else 1)
        if self.zstd.frame_content_size(block) != size:
            raise ValueError(f'Unexpected exposure size at frame {i}')
        return recover(self.decoder.decompress(block, allow_extra_data=False), plane, shape)


def check(root, meta, archive, dest=None):
    """Check all decoded bytes against the original stream hashes."""
    frames = Frames(root, meta, archive)
    with frames.archive:
        for plane, name in enumerate(RAW):
            digest = sha256()
            target = (dest/name).open('wb') if dest else None
            try:
                for i in range(len(meta['indices'])):
                    frame = frames.read(i, plane)
                    digest.update(frame)
                    if target:
                        target.write(frame)
            finally:
                if target:
                    target.close()
            if digest.hexdigest() != frames.index[name]:
                raise ValueError(f'Corrupt archive for {root/name}')
            if (root/name).exists():
                original = sha256()
                with (root/name).open('rb') as raw:
                    for part in iter(lambda: raw.read(1024*1024), b''):
                        original.update(part)
                if original.digest() != digest.digest():
                    raise ValueError(f'Different raw take at {root/name}')


def write(root, meta, path):
    frames = Frames(root, meta)
    encoder = codec().ZstdCompressor(level=2, write_checksum=True)
    index = dict(version=1, source=sha256((root/'take.json').read_bytes()).hexdigest())
    with ZipFile(path, 'x') as out:
        for plane, name in enumerate(RAW):
            digest = sha256()
            for i in range(len(meta['indices'])):
                frame = frames.read(i, plane)
                digest.update(frame)
                out.writestr(f'{i:05d}.{plane}.zst', encoder.compress(predict(frame, plane)))
            index[name] = digest.hexdigest()
        out.writestr('index.json', json.dumps(index))


def process(root, action, trim=False):
    meta = json.loads((root/'take.json').read_text())
    archive = root/PACK
    with TemporaryDirectory(dir=root) as staging:
        tmp = Path(staging)
        # A second pass with --trim-raw can verify a previously written
        # archive without repacking. Never replace a different take when
        # also releasing the source streams.
        if action == 'pack' and inputs(root) == RAW and not (trim and archive.exists()):
            write(root, meta, tmp/PACK)
            check(root, meta, tmp/PACK)
            (tmp/PACK).replace(archive)
        else:
            check(root, meta, archive, tmp if action == 'unpack' else None)
        for f in RAW:
            if action == 'unpack' and not (root/f).exists():
                (tmp/f).replace(root/f)
            elif action == 'pack' and trim:
                (root/f).unlink(missing_ok=True)
    return sum(layout(meta)), archive.stat().st_size


def main():
    parser = ArgumentParser(description=__doc__, formatter_class=RawDescriptionHelpFormatter)
    parser.add_argument('action', choices=('pack', 'verify', 'unpack'))
    parser.add_argument('folder', type=Path)
    parser.add_argument('names', nargs='*')
    parser.add_argument('--trim-raw', action='store_true',
                        help='Remove only the verified raw colour and depth after packing')
    parser.add_argument('--workers', type=int, default=3)
    args = parser.parse_args()
    if args.trim_raw and args.action != 'pack':
        parser.error('--trim-raw requires pack')
    names = sorted(set(args.names) or {p.parent.name for p in args.folder.glob('*/take.json')})
    if not names or any(Path(n).name != n or n in ('.', '..', '') for n in names):
        parser.error('Supply a take directory and valid take names')
    raw = packed = 0
    with ProcessPoolExecutor(max_workers=max(1, min(len(names), args.workers))) as pool:
        jobs = {n:pool.submit(process, args.folder/n, args.action, args.trim_raw) for n in names}
        for name, result in jobs.items():
            a, b = result.result()
            print(name, a, b, flush=True)
            raw += a
            packed += b
    print(f'{len(names)} verified takes, {raw} raw bytes, {packed} packed bytes')


if __name__ == '__main__':
    main()
