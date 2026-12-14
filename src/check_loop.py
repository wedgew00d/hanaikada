import numpy as np,os
import subprocess as sp
from pathlib import Path
def raw(i,j):
 return np.frombuffer(sp.check_output(['./frame','1080',str(i),str(j),'.22','.52','5.42','-.09','1.24','1.67'],env=dict(os.environ,FIXED='1')),dtype=np.uint8).reshape(-1,1080,1080,3)
initial=raw(0,1)
wrap=raw(718,720)
assert np.array_equal(initial[0],wrap[2])
print("endpoint identical, abs diff/frame", np.abs(np.diff(np.concatenate([wrap[:2],initial]).astype('f'),axis=0)).mean(axis=(1,2,3)))
cmd=['ffmpeg','-v','error','-i','Hanaikada-Water-v011.mp4','-f','rawvideo','-vf','scale=270:270','-pix_fmt','gray','-']
frames=np.frombuffer(sp.check_output(cmd),np.uint8).reshape(-1,270,270).astype(np.float32)
assert len(frames)==720
Z=frames-np.roll(frames,1,0)
d=np.abs(Z).mean(axis=(1,2))
light=abs(Z.mean(axis=(1,2)))
print('encoded gray p0,50,95,100',np.percentile(d,[0,50,95,100]),'718-719 / 719-0 / 0-1', d[[-1,0,1]])
print('max mean exposure step',light.max(),'loop join',light[0])
assert d[0]<np.percentile(d,95)*1.5 and light.max()<2 and d.min()>.1
