"""Check this title's unencrypted, basic-compression XEX2 profile against xsdk/elf2xex.py."""
import hashlib
from pathlib import Path
import struct
import sys


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def verify(file):
    magic, flags, offset, reserved, sec, count = struct.unpack_from('>4s5I', file)
    require(magic == b'XEX2' and flags == 1 and not reserved, 'not a title XEX2')
    require(0 < offset < len(file) and offset % 4096 == 0, 'header size')
    header = file[:offset]
    require(24 + 8 * count <= sec <= offset - 0x184, 'optional header bounds')
    fields = dict(struct.iter_unpack('>II', header[24:24 + 8 * count]))
    require(len(fields) == count, 'duplicate optional headers')
    size, length = struct.unpack_from('>II', header, sec)
    pages, = struct.unpack_from('>I', header, sec + 0x180)
    require(size == 0x184 + 24 * pages and sec + size <= offset, 'page table')
    require(0 < length == pages * 65536 <= 350 * 1024**2, 'image length')
    digest = hashlib.sha1(header[sec + 0x17c:] + header[:sec + 8]).digest()
    require(digest == header[sec + 0x164:sec + 0x178], 'header checksum')
    base = fields[0x10201]
    entry = fields[0x10100]
    require(base == 0x82000000 and base + 4096 <= entry < base + length and entry % 4 == 0,
            'entry point')
    title, = struct.unpack_from('>I', header, fields[0x40006] + 12)
    require(title == 0x424d3030, 'unexpected title ID')
    imp = fields[0x103ff]
    total, names, libraries = struct.unpack_from('>III', header, imp)
    require(imp + total == offset and names < total and libraries == 2, 'import layout')
    names = header[imp + 12:imp + 12 + names].split(b'\0')
    require(b'xboxkrnl.exe' in names and b'xam.xex' in names, 'missing imports')
    fmt = fields[0x3ff]
    n, encryption, compression = struct.unpack_from('>IHH', header, fmt)
    require(encryption == 0 and compression == 1 and 16 <= n <= offset - fmt and n % 8 == 0,
            'unsupported file format')
    image = bytearray(length)
    src, dst = offset, 0
    for data, zeros in struct.iter_unpack('>II', header[fmt + 8:fmt + n]):
        require(data and (data | zeros) % 4096 == 0 and src + data <= len(file)
                and dst + data + zeros <= length, 'compressed block bounds')
        image[dst:dst + data] = file[src:src + data]
        src += data
        dst += data + zeros
    require(src == len(file), 'trailing bytes')
    expected = header[sec + 0x114:sec + 0x128]
    for i in range(pages):
        desc = sec + 0x184 + 24 * i
        page = image[i * 65536:(i + 1) * 65536]
        require(hashlib.sha1(page + header[desc:desc + 24]).digest() == expected,
                f'page {i} checksum')
        expected = header[desc + 4:desc + 24]
    require(expected == bytes(20), 'last page link')
    pe, = struct.unpack_from('<I', image, 0x3c)
    require(image[:4] == b'MZ\x90\0' and image[pe:pe + 6] == b'PE\0\0\xf2\x01', 'PowerPC PE')
    rva, = struct.unpack_from('<I', image, pe + 40)
    require(base + rva == entry, 'PE entry mismatch')
    return f'XEX2 PowerPC BE, title={title:08X}, entry={entry:08X}, {pages} pages verified'


if __name__ == '__main__':
    try:
        print(verify(Path(sys.argv[1]).read_bytes()))
    except (ValueError, KeyError, struct.error) as error:
        sys.exit(f'Invalid BLACK MERIDIAN title: {error}')
