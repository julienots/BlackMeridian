"""Package an explicit set of files and check the archive after writing."""
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import zipfile

from colors import encode
from verify_xex import verify, require


ROOT = Path(__file__).resolve().parents[1]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def package(sdk):
    build = ROOT / 'build/xbox'
    lock = (ROOT / 'versions.env').read_bytes()
    versions = dict(line.split('=') for line in lock.decode().splitlines())
    rev = subprocess.check_output(['git', '-C', sdk, 'rev-parse', 'HEAD'], text=True).strip()
    require(rev == versions['XSDK_REV'], 'wrong xsdk checkout')
    xex = (build / 'meridian.xex').read_bytes()
    print(verify(xex))
    for corrupt in (xex[:-1], xex[:100] + bytes([xex[100] ^ 1]) + xex[101:],
                    xex[:-1] + bytes([xex[-1] ^ 1])):
        try:
            verify(corrupt)
        except (ValueError, KeyError, struct.error):
            continue
        raise ValueError('damaged XEX accepted')
    print('Rejected truncation and damaged header/payload')
    theme = (build / 'assets/theme.bin').read_bytes()
    require(theme == encode((ROOT / 'assets/palette.json').read_text(), 'big'), 'console asset mismatch')
    files = {'default.xex': xex, 'assets/theme.bin': theme, 'assets/field.bin': (build/'assets/field.bin').read_bytes(), 'versions.env': lock,
             'licenses/xsdk.txt': (sdk / 'LICENSE').read_bytes(),
             'licenses/THIRD_PARTY_NOTICES.md': (sdk / 'THIRD_PARTY_NOTICES.md').read_bytes()}
    for name in ['README.md', 'QA-J3.md', 'CREDITS.md', 'licenses/COPYING3', 'licenses/COPYING.RUNTIME',
                 'licenses/COPYING.NEWLIB']:
        files[name] = (ROOT / name).read_bytes()
    commit = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', 'HEAD'], text=True).strip()
    manifest = {'source': commit, 'xsdk': rev, 'sha256': {k: sha(v) for k, v in files.items()}}
    files['manifest.json'] = (json.dumps(manifest, indent=2, sort_keys=True) + '\n').encode()
    archive = ROOT / 'dist/BlackMeridian-J3-Temoin.zip'
    archive.parent.mkdir(exist_ok=True)
    with zipfile.ZipFile(archive, 'w') as stream:
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo('BlackMeridian/' + name)
            info.external_attr = 0o100644 << 16
            stream.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(archive) as stream:
        require(stream.testzip() is None and len(stream.namelist()) == len(files), 'invalid ZIP')
        for name, data in files.items():
            require(stream.read('BlackMeridian/' + name) == data, f'ZIP entry mismatch: {name}')
    print(f'{sha(xex)}  BlackMeridian/default.xex')
    print(f'{sha(archive.read_bytes())}  {archive.name}')


if __name__ == '__main__':
    package(Path(sys.argv[1]))
