"""Vertex prediction must preserve the original little-endian records."""
from pathlib import Path
import struct
import sys
import unittest
import zlib

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from feature_bytes import TAG, compress_page, filter_page, expand_page


def record(kind, identifier, points, extra=b''):
    label = '巴士站'.encode()
    header = struct.pack('<BBHIffHH',kind,3,240,identifier,-12.5,23.25,len(points),len(label))
    return header+label+b''.join(struct.pack('<III',*p) for p in points)+extra


class Geometry(unittest.TestCase):
    def test_roundtrip(self):
        shop = struct.pack('<HHfBH',1,5,0.375,4,4)+b'Shop'
        rings = struct.pack('<HHH',2,3,6)
        pts = [(0x80000000,0x3f800000,0), (0x478cdcff,0x3f800001,0x80000000),
               (0xc1210101,0x44890000,0x41401111)]
        data = (record(1,1,pts,shop)+record(3,2,[])+record(7,3,pts+pts,rings)
                +record(6,4,pts[::-1])+record(4,5,pts[:1]))
        self.assertEqual(expand_page(filter_page(data)),data)
        self.assertEqual(expand_page(data),data)
        compressed,count = compress_page(data)
        self.assertLessEqual(len(compressed),len(zlib.compress(data,6)))
        payload = zlib.decompress(compressed)
        self.assertEqual(count,len(payload))
        self.assertEqual(expand_page(payload),data)
        self.assertEqual(expand_page(filter_page(b'')),b'')

    def test_projection(self):
        # The same predictor spans two records. Verify the actual wire bytes.
        a = record(6,1,[(1,0,0xffffffff)])
        b = record(6,2,[(0,0x80000000,1)])
        wire = filter_page(a+b)
        self.assertEqual(wire[:8],TAG+struct.pack('<I',2))
        self.assertEqual(wire[8:-24],a[:-12]+b[:-12])
        self.assertEqual(wire[-24:],bytes([2,1,0,0,0,0,0,0,0,255,0,255,0,255,0,255,1,4,0,0,0,0,0,0]))

    def test_truncation(self):
        data = record(4,1,[(0,0,0)])
        for page in [TAG+struct.pack('<I',1),TAG+struct.pack('<I',0)+data[:-12],
                     TAG+struct.pack('<I',1)+data[-12:], filter_page(data)[:-1]]:
            with self.assertRaises((ValueError,struct.error)):
                expand_page(page)


if __name__ == '__main__':
    unittest.main()
