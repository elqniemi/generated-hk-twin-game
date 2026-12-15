"""Run with python3 tests/film_negative.py in the optional film environment."""
import json
from pathlib import Path
import sys
import tempfile
from zipfile import ZipFile, BadZipFile

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
import film_stock as stock


def rejects(fn):
    try:
        fn()
    except (ValueError, KeyError, BadZipFile, stock.codec().ZstdError):
        return
    raise AssertionError('Accepted an incomplete or mismatched exposure')


def test(root):
    # Include alpha, near clipping distances, both signs of zero, infinities
    # and NaN payloads. A lossy float conversion would change their bits.
    meta = dict(width=91, height=57, indices=[0, 7, 11, 12], sig='proof')
    (root/'take.json').write_text(json.dumps(meta))
    rgba, z = stock.shapes(meta)
    rng = np.random.default_rng(7461)
    colour = rng.integers(0, 256, size=rgba, dtype='u1')
    bits = rng.integers(0, 2**32, size=z, dtype='<u4')
    bits[:, 0] = np.array([.101, .207, .063, 1.0], '<f4').view('<u4')
    bits[:, 1:6] = [0, 0x80000000, 0xff800000, 0x7f800000, 0x7fa75001]
    originals = [colour, bits]
    for name, array in zip(stock.RAW, originals):
        array.tofile(root/name)
    source = stock.Frames(root, meta)
    assert source.read(2, 0).tobytes() == colour[2].tobytes()
    del source
    stock.process(root, 'pack')
    assert stock.inputs(root) == stock.RAW
    archive = root/stock.PACK
    backup = archive.read_bytes()
    # Do not let a stale archive erase even one modified raw file.
    (root/stock.RAW[1]).write_bytes(b'changed')
    rejects(lambda: stock.process(root, 'pack', True))
    assert (root/stock.RAW[0]).exists() and (root/stock.RAW[1]).read_bytes() == b'changed'
    assert archive.read_bytes() == backup
    bits.tofile(root/stock.RAW[1])
    stock.process(root, 'pack', True)
    assert all(not (root/f).exists() for f in stock.RAW)
    assert stock.complete(root, meta) and stock.inputs(root) == (stock.PACK,)
    source = stock.Frames(root, meta)
    with source.archive:
        for i in [3, 0, 2, 2, 1]:
            for p in (1, 0):
                assert source.read(i, p).tobytes() == originals[p][i].tobytes()
    # Refuse to restore corrupt frames, even after writing the first plane.
    with ZipFile(archive) as file:
        block = file.read('00002.1.zst')
    pos = backup.index(block) + len(block)//2
    archive.write_bytes(backup[:pos]+bytes([backup[pos]^0x40])+backup[pos+1:])
    rejects(lambda: stock.process(root, 'unpack'))
    assert all(not (root/f).exists() for f in stock.RAW)
    archive.write_bytes(backup)
    (root/'take.json').write_text(json.dumps(dict(meta, sig='different')))
    rejects(lambda: stock.process(root, 'verify'))
    (root/'take.json').write_text(json.dumps(meta))
    stock.process(root, 'verify')
    # Interrupted trimming leaves just one raw stream. Retain the intact
    # partner and recover only the missing file.
    bits.tofile(root/stock.RAW[1])
    assert stock.complete(root, meta)
    stock.process(root, 'unpack')
    for name, array in zip(stock.RAW, originals):
        assert (root/name).read_bytes() == array.tobytes()
    print('Lossless colour, alpha, depth, camera near planes, seeking, trim, restore and corruption checks passed')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as folder:
        test(Path(folder))
