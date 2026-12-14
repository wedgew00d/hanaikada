"""Export static, pre-animation Gaussian attributes in binary little endian PLY.
Use --y-down to rotate by pi about X for CV viewers. Requires NumPy, SciPy.
"""
from pathlib import Path
import sys
import numpy as np
from scipy.spatial.transform import Rotation
src=np.fromfile('valley.bin',dtype='u1').reshape((-1,16))
n=len(src)
xyz=src[:,:6].copy().view('<i2').reshape(n,3)/2048
scales=2**(src[:,6:8]/22.-10)
tags=src[:,11]
width=np.where(np.isin(tags,[2,7]),.66,np.where(np.isin(tags,[5,6]),1.,.32))
scales=np.column_stack([scales,scales.min(1)*width])
def unit(x):return x/np.linalg.norm(x,axis=1,keepdims=True)
xy=src[:,8:10]/127.5-1.
z=1.-np.abs(xy).sum(axis=1)
mask=z<0
xy[mask]=(1.-np.abs(xy[mask,::-1]))*np.where(xy[mask]<0,-1.,1.)
N=unit(np.column_stack([xy,z]))
T=unit(np.cross(np.where(abs(N[:,1:2])<.95,[0.,1.,0.],[0.,0.,1.]),N))
theta=src[:,10:11]/255.*2*np.pi-np.pi
U=T*np.cos(theta)+np.cross(N,T)*np.sin(theta)
V=np.cross(N,U)
if '--y-down' in sys.argv:
 for a in [xyz,U,V,N]:a[:,1:]*=-1
basis=np.stack([U,V,N],axis=2)
rot=Rotation.from_matrix(basis).as_quat()
alpha=(src[:,15:16]/255.).clip(.00001,.99999)
sh0=(src[:,12:15]/255.-.5)/0.28209479177387814
attr=np.concatenate((xyz,N,sh0,np.log(alpha/(1-alpha)),np.log(scales),rot[:,[3,0,1,2]]),axis=1).astype('<f4')
fields='x y z nx ny nz f_dc_0 f_dc_1 f_dc_2 opacity scale_0 scale_1 scale_2 rot_0 rot_1 rot_2 rot_3'.split()
path=Path('Hanaikada-v010'+('-y-down' if '--y-down' in sys.argv else '')+'.ply')
with path.open('wb') as dest:
 head='ply\nformat binary_little_endian 1.0\ncomment Hanaikada 0.1.0, static Gaussian splats, SH degree 0\nelement vertex '+str(n)+'\n'
 head+=''.join('property float '+k+'\n' for k in fields)+'end_header\n'
 dest.write(head.encode('ascii'))
 attr.tofile(dest)
read=np.memmap(path,dtype='<f4',mode='r',offset=len(head)).reshape(n,17)
assert np.isfinite(read).all()
assert np.allclose(read[:,0:3],xyz,atol=1e-5)
assert np.allclose(np.linalg.norm(read[:,13:17],axis=1),1,atol=2e-6)
assert np.allclose(np.exp(read[:,10:13]),scales,atol=1.e-6)
assert np.allclose(read[:,6:9]*.28209479177387814+.5,src[:,12:15]/255.,atol=1e-6)
assert np.allclose(1/(1+np.exp(-read[:,9:10])),alpha,atol=1.e-6)
recovered=Rotation.from_quat(read[::101,[14,15,16,13]]).as_matrix()
assert np.allclose(recovered,basis[::101],atol=1.e-6)
print(path,n,path.stat().st_size)
