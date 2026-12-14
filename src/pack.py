"""Embed all data into the offline viewer, no CDNs or local server."""
import base64
from pathlib import Path
html=Path('base.html').read_text()
for token,name in [('RENDER','splats.js'),('CONTROL','control.js'),('STILL','cover.jpg'),('DATA','valley.bin')]:
 path=Path(name)
 raw=path.read_text() if path.suffix=='.js' else base64.b64encode(path.read_bytes()).decode('ascii')
 html=html.replace('@'+token+'@',raw)
Path('Hanaikada-v010.html').write_text(html)
