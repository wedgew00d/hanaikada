"""Identify the existing particles and attach deterministic foam and ripple seeds."""
import numpy as np
from pathlib import Path
raw=np.fromfile('valley.bin',dtype='u1').reshape(-1,16)
xyz=raw[:,:6].copy().view('<i2')/2048
x,y,z=xyz.T
m=raw[:,11]
# The low pink splats in front of the fall were stationary in 0.1.0.
mask=(m==2)&(abs(y-.168)<.0003)&(z>=2)&(abs(x)<1.28)&(raw[:,6]==round((np.log2(.022)+10)*22))
m[mask]=10
base=raw[m==10]
print('petals:',len(base))
assert len(base)>60 and (m==8).sum()==194*32
# The extra rows have no baked positions. Only a tag and an ordinal are required.
extra=np.zeros((1536+30*60,16),dtype='u1')
extra[:1536,11]=11
extra[1536:,11]=12
stage=np.vstack([raw,extra])
Path('river.bin').write_bytes(stage.tobytes())
print(len(stage),np.bincount(stage[:,11]&15),np.bincount(stage[:,11]>>4))
