"""Exercise the track limits, the 720-step motion curve and the WebGL comparison controls."""
import io,os,base64
from pathlib import Path
import numpy as np
from PIL import Image
from playwright.sync_api import sync_playwright
raw=np.fromfile('river.bin','u1').reshape(-1,16)
part=raw[:,11]>>4
mat=raw[:,11]&15
x,y,z=(raw[:,:6].copy().view('<i2')/2048).T
print('vehicle samples',np.count_nonzero(part),'wheel sizes',np.bincount(part)[4:12])
assert np.all(np.bincount(part)[4:12]==304)
assert np.count_nonzero(part)==123190
assert abs(x[part!=0]-.22).max()+1.57<5.16
# Include the tree sway margin. Exclude isolated drifting petals and motes.
scenery=(part==0)&(mat<3)
assert not (scenery&(abs(x)<4.84)&(y>3.08)&(y<5.29)&(abs(z+.45)<.80)).any()
assert not (scenery&(x>-.98)&(x<3.42)&(y>=5.29)&(y<5.86)&(abs(z+.45)<.46)).any()
for k in range(4,12):
 x0=.22+(-1.975 if k<8 else 1.975)+(.405 if k%2 else -.405)
 assert abs(np.hypot(x[part==k]-x0,y[part==k]-3.175).max()-.195)<.002
print('clearance and wheel centers OK')
err=[]
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get('CHROME'),args=['--enable-unsafe-swiftshader','--use-angle=swiftshader','--disable-dev-shm-usage'])
 a=b.new_page(viewport={'width':960,'height':760})
 a.set_default_timeout(110000)
 a.on('pageerror',lambda e:err.append(str(e)))
 a.goto(Path('Hanaikada-v012.html').resolve().as_uri()+'?frame=0&fixed')
 a.wait_for_function('loaded')
 rows=a.evaluate('Array.from({length:721},(_,k)=>Object.values(trainPose(k/60)))')
 arr=np.array(rows)
 assert np.allclose(arr[0],arr[-1],atol=1.e-9)
 shift,head,co,si,lift,cp,sp=arr.T
 pos=shift+.22
 assert np.allclose(pos[:360],-pos[360:720])
 assert np.isclose(pos.max(),1.56) and np.isclose(pos.min(),-1.56)
 assert np.allclose(np.unwrap(np.arctan2(si,co)),-shift/.195)
 assert np.allclose(head[:360],1-head[360:720])
 assert np.allclose(pos[129:201],1.56) and np.allclose(pos[489:561],-1.56)
 assert np.all(abs(np.diff(pos)[np.abs(np.diff(head))>1e-6])<1.e-6)
 assert abs(lift).max()<.012 and abs(sp).max()<.007
 print('motion curve OK. Peak speed',abs(np.diff(pos)).max()*60,'max pitch',np.degrees(np.arcsin(abs(sp).max())))
 def shot(name,js=''):
  if js:a.evaluate('()=>{'+js+'}')
  a.wait_for_function('!changed && fence===null')
  assert a.evaluate('gl.getError()')==0
  png=base64.b64decode(a.evaluate("canvas.toDataURL().split(',')[1]"))
  Path(name+'.png').write_bytes(png)
  return np.asarray(Image.open(io.BytesIO(png)).convert('RGB'),dtype=np.float32)
 right=shot('right','cfg.wind=false;cfg.water=2;Hanaikada.frame(140)')
 left=shot('left','Hanaikada.frame(500)')
 assert np.abs(left-right).mean()>3
 assert np.array_equal(left[590:],right[590:])
 a.keyboard.press('t')
 still=shot('parked')
 assert a.evaluate('!cfg.train && !document.getElementById("train").checked')
 again=shot('parked2','Hanaikada.frame(140)')
 assert np.array_equal(still,again)
 a.keyboard.press('t')
 assert np.array_equal(right,shot('right_again'))
 print('T comparison and original pose OK. Mean diff',abs(right-left).mean())
 a.keyboard.press('2')
 shot('follow_right')
 assert a.evaluate('sel===1 && auto && Math.abs(current().at[0]-2.263)<1.e-5')
 shot('follow_left','Hanaikada.frame(500)')
 assert a.evaluate('Math.abs(current().at[0]+.857)<1.e-5')
 a.keyboard.press('a')
 shot('locked_left','Hanaikada.frame(140)')
 assert a.evaluate('!auto && Math.abs(current().at[0]+.857)<1.e-5')
 assert not err
 print('follow, freeze camera, WebGL OK')
 b.close()
