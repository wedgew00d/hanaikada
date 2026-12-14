"""Produce a self-contained WebGL viewer. No model download, no external libraries."""
from pathlib import Path
import base64,gzip,numpy as np,re
def enc(data):return base64.b64encode(data).decode('ascii')
def compress(blob):
 a=np.frombuffer(blob,'u1').reshape(-1,16)
 out=a.copy()
 q=a[:,:6].copy().view('<i2')
 out[1:,:6]=np.diff(q,axis=0).view('u1')
 out[:,12]-=out[:,13]
 out[:,14]-=out[:,13]
 out[1:,12:15]=np.diff(out[:,12:15],axis=0)
 return gzip.compress(out.T.tobytes(),compresslevel=8,mtime=0)
html=Path('base.html').read_text()
water=Path('water.js').read_text().replace('/* SHARED_WATER */',re.sub(r'\bfloat\b','let',Path('water.inc').read_text()))
rail=Path('rail.js').read_text().replace('/* SHARED_RAIL */',Path('rail.inc').read_text().replace('float ','let '))
shader=Path('splats.js').read_text().replace('/* RAIL_SHADER */',Path('rail.glsl').read_text())
for token,txt in [('RAIL',rail),('WATER',water),('RENDER',shader),('CONTROL',Path('control.js').read_text()),('STILL',enc(Path('cover.webp').read_bytes())),('DATA',enc(compress(Path('river.bin').read_bytes())))]:
 html=html.replace('@'+token+'@',txt)
dest=Path('Hanaikada-v012.html')
dest.write_text(html)
print(dest,dest.stat().st_size)
