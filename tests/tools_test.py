from pathlib import Path
import struct
import sys
import unittest
import zlib

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'scripts'))
from colors import encode
from verify_xex import verify


class Tools(unittest.TestCase):
    def test_endian_and_integrity(self):
        palette = (root / 'assets/palette.json').read_text()
        big, little = [encode(palette, order) for order in ('big', 'little')]
        self.assertEqual(big[:4], b'BMP\x01')
        self.assertEqual(little, Path('assets/theme.bin').read_bytes())
        self.assertEqual(struct.unpack('>7I', big[:28]), struct.unpack('<7I', little[:28]))
        self.assertEqual(struct.unpack('>I', big[-4:])[0], zlib.crc32(big[:28]))

    def test_reject_renamed_elf_and_fake_header(self):
        for data in [b'\x7fELF' + bytes(8192), b'XEX2' + bytes(8192), b'XEX2']:
            with self.assertRaises((ValueError, struct.error)):
                verify(data)


if __name__ == '__main__':
    unittest.main()
