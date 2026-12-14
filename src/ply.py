"""Make a static SH0 3DGS export, selecting the water and train simulation frame."""
from pathlib import Path
import argparse,subprocess
import numpy as np
from scipy.spatial.transform import Rotation
p=argparse.ArgumentParser()
p.add_argument('--frame',type=int,default=0,help='water and train pose in frames at 60 fps')
p.add_argument('--water-only',action='store_true')
p.add_argument('--y-down',action='store_true')
args=p.parse_args()
num=args.frame%720
r=np.frombuffer(subprocess.check_output(['./water_export',str(num)]+(['--water-only'] if args.water_only else [])),dtype='<f4').reshape((-1,17))
index=r[:,0].astype(int)
assert np.all(np.diff(index)>0) and np.all(r[:,10:13]>0)
if args.water_only:
 out=np.zeros((len(index),16),np.float32)
 index=np.arange(len(index))
else:
 raw=np.fromfile('river.bin','u1').reshape((-1,16))
 out=np.zeros((len(raw),16),np.float32)
 out[:,:3]=raw[:,:6].copy().view('<i2')/2048
 xy=raw[:,8:10]/127.5-1
 z=1-np.abs(xy).sum(axis=1)
 neg=z<0
 xy[neg]=(1-np.abs(xy[neg,::-1]))*np.where(xy[neg]<0,-1.,1.)
 def unit(x):return x/np.linalg.norm(x,axis=1,keepdims=True)
 N=unit(np.column_stack([xy,z]))
 T=unit(np.cross(np.where(abs(N[:,1:2])<.95,[0.,1.,0.],[0.,0.,1.]),N))
 th=raw[:,10:11]/255.*2*np.pi-np.pi
 out[:,3:6]=N
 out[:,6:9]=T*np.cos(th)+np.cross(N,T)*np.sin(th)
 out[:,9:11]=2**(raw[:,6:8]/22.-10)
 out[:,11]=out[:,9:11].min(1)*np.where(np.isin(raw[:,11]&15,[2,7]),.66,np.where(np.isin(raw[:,11]&15,[5,6]),1.,.32))
 out[:,12:15]=raw[:,12:15]
 out[:,15]=raw[:,15]/255
out[index]=r[:,1:]
if args.y_down:
 out[:,[1,2,4,5,7,8]]*=-1
N,U=out[:,3:6],out[:,6:9]
basis=np.stack([U,np.cross(N,U),N],axis=2)
quat=Rotation.from_matrix(basis).as_quat()[:,[3,0,1,2]]
alpha=out[:,15:16].clip(.00001,.99999)
dc=(out[:,12:15].clip(0,255)/255.-.5)/.28209479177387814
data=np.hstack([out[:,:6],dc,np.log(alpha/(1-alpha)),np.log(out[:,9:12]),quat]).astype('<f4')
fields='x y z nx ny nz f_dc_0 f_dc_1 f_dc_2 opacity scale_0 scale_1 scale_2 rot_0 rot_1 rot_2 rot_3'.split()
name='Water' if args.water_only else 'Hanaikada'
path=Path(f'{name}-v012-{num:04d}'+('-y-down' if args.y_down else '')+'.ply')
header=f'ply\nformat binary_little_endian 1.0\ncomment Hanaikada 0.1.2 SH degree 0\nelement vertex {len(data)}\n'+''.join(f'property float {k}\n' for k in fields)+'end_header\n'
with path.open('wb') as f:
 f.write(header.encode('ascii'))
 data.tofile(f)
a=np.memmap(path,dtype='<f4',mode='r',offset=len(header)).reshape(-1,17)
assert np.isfinite(a).all() and np.allclose(out[:,:3],a[:,:3])
assert np.allclose(np.exp(a[:,10:13]),out[:,9:12],atol=1.e-6)
assert np.allclose(a[:,6:9]*.28209479177387814+.5,out[:,12:15].clip(0,255)/255.,atol=1.e-6)
assert np.allclose(1/(1+np.exp(-a[:,9:10])),alpha,atol=1.e-6)
assert np.allclose(Rotation.from_quat(a[::53,[14,15,16,13]]).as_matrix(),basis[::53],atol=1.e-6)
print(path,len(a),path.stat().st_size)
