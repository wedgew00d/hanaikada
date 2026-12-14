"""Assemble the offline viewer and optionally verify it against the reference release."""
from pathlib import Path
from hashlib import sha256
import argparse
import lzma
import subprocess
import sys

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--check',action='store_true',help='compare with the archived SHA-256 without writing index.html')
args=parser.parse_args()
root=Path(__file__).resolve().parent
src=root/'src'
# The GitHub snapshots store the reference asset with lossless XZ compression.
# Refresh known stock data when switching versions. Protect a locally edited valley.
valley=src/'valley.bin'
known_sha256=('0df58c4dc84505c86e683c40cbe649cf53f706f7c5cd2e283a905b088e3bbb5c', 'f30273456451e37a71a177355c6983b225f9d91f349e37bed5583da546e9dc00')
raw=lzma.decompress((src/'valley.bin.xz').read_bytes())
reference=sha256(raw).hexdigest()
if reference not in known_sha256:
    raise SystemExit('Unrecognized reference data in src/valley.bin.xz')
current=sha256(valley.read_bytes()).hexdigest() if valley.exists() else None
if current is None or (current in known_sha256 and current!=reference):
    valley.write_bytes(raw)
elif current!=reference:
    print('Using custom src/valley.bin. Move it aside to restore the reference file.')
del raw
expected,name=(root/'release.sha256').read_text().strip().split()
for stage in ['water_data.py','pack.py']:
    if (src/stage).is_file():
        subprocess.run([sys.executable,stage],cwd=src,check=True)
data=(src/name).read_bytes()
# Keep the generated standalone byte-identical on Windows.
if b'\r\n' in data:
    data=data.replace(b'\r\n',b'\n')
    (src/name).write_bytes(data)
actual=sha256(data).hexdigest()
print(f'{name}: {len(data):,} B, SHA-256 {actual}')
if args.check:
    if actual!=expected:
        raise SystemExit('Different build. Check sources, Python, zlib, line endings and valley.bin.')
    if (root/'index.html').is_file() and data!=(root/'index.html').read_bytes():
        raise SystemExit('index.html differs from the reference build.')
    print('Reference build matched.')
else:
    (root/'index.html').write_bytes(data)
    print('Wrote index.html')
