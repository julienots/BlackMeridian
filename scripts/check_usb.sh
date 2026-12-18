#!/usr/bin/env bash
# Copy to a disposable FAT32 file and verify every file after the round trip.
set -euo pipefail
cd "$(dirname "$0")/.."
archive=${1:-dist/BlackMeridian-J3-Temoin.zip}
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
img=$work/usb.img
python3 -m zipfile -e "$archive" "$work/Games"
truncate -s 128M "$img"
mkfs.fat -F 32 -n BMTEST "$img"
mcopy -i "$img" -s "$work/Games" ::/
mkdir "$work/readback"
mcopy -i "$img" -s ::/Games "$work/readback/"
diff -qr "$work/Games" "$work/readback/Games"
dir=$work/readback/Games/BlackMeridian
python3 scripts/verify_xex.py "$dir/default.xex"
python3 - "$dir" <<'PY'
import hashlib
import json
from pathlib import Path
import sys

root = Path(sys.argv[1])
manifest = json.loads((root / 'manifest.json').read_text())
hashes = manifest['sha256']
names = {str(f.relative_to(root)) for f in root.rglob('*') if f.is_file()}
if names != set(hashes) | {'manifest.json'} or 'xenia.txt' in names:
    raise SystemExit('Unexpected files on console volume')
for name, digest in hashes.items():
    if hashlib.sha256((root / name).read_bytes()).hexdigest() != digest:
        raise SystemExit(f'Bad digest: {name}')
if (root / 'assets/theme.bin').stat().st_size != 32:
    raise SystemExit('Invalid theme')
with (root / 'assets/field.bin').open('rb') as field:
    if field.read(4) != bytes.fromhex('424d3305'):
        raise SystemExit('Wrong field format or endianness')
print(f'FAT32: {len(names)} files identical, Games/BlackMeridian, source {manifest["source"]}')
PY
fsck.fat -n "$img"
