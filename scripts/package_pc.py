"""Portable directory for Linux x86_64 with dynamic SDL2 + GL."""
from pathlib import Path
import zipfile
import hashlib
root=Path(__file__).resolve().parents[1]
src=root/'build/pc'
out=root/'dist/BlackMeridian-J3-Temoin-PC-Linux.zip'
out.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(out,'w',compression=zipfile.ZIP_DEFLATED) as z:
    for name in ('meridian','assets/theme.bin','assets/field.bin'):
        z.write(src/name,'BlackMeridian/'+name)
    for name in ('README.md','CREDITS.md','QA-J3.md'):
        z.write(root/name,'BlackMeridian/'+name)
    entry=zipfile.ZipInfo('BlackMeridian/jouer.sh')
    entry.external_attr=0o100755<<16
    z.writestr(entry,'#!/bin/sh\nset -eu\ncd "$(dirname "$0")"\nexec ./meridian "$@"\n')
with zipfile.ZipFile(out) as z:
    if z.testzip() is not None:raise ValueError('bad PC archive')
print(hashlib.sha256(out.read_bytes()).hexdigest(),out.name)
