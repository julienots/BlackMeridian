"""Build the native-endian, opaque ARGB diagnostic palette."""
import json
from pathlib import Path
import struct
import sys
import zlib


def encode(source, order):
    colors = json.loads(source)
    keys = ('background', 'primary', 'muted', 'accent', 'live', 'line')
    if set(colors) != set(keys) or any(len(c) != 6 for c in colors.values()):
        raise ValueError('invalid palette')
    fmt = {'big': '>', 'little': '<'}[order]
    data = struct.pack(fmt + '7I', 0x424D5001, *(int('ff' + colors[key], 16) for key in keys))
    return data + struct.pack(fmt + 'I', zlib.crc32(data))


if __name__ == '__main__':
    source, output, endian = sys.argv[1:]
    path = Path(output)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(encode(Path(source).read_text(), endian))
    print(f'{path.name}: {endian}-endian ARGB, {path.stat().st_size} bytes')
