"""UI, round trip compression, motion, pause and comparison regression tests."""
import os,hashlib
from pathlib import Path
import numpy as np
from playwright.sync_api import sync_playwright
import base64
from io import BytesIO
from PIL import Image
errors=[]
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.getenv('CHROME'),args=['--enable-unsafe-swiftshader','--use-angle=swiftshader'])
 a=b.new_page(viewport={'width':768,'height':768})
 a.on('console',lambda msg:print('browser',msg.text[:430]))
 a.on('pageerror',lambda e:errors.append(str(e)))
 a.set_default_timeout(75000)
 a.goto(Path('Hanaikada-v012.html').resolve().as_uri()+'?frame=65&fixed&view=water&train=0')
 a.wait_for_function('loaded || document.querySelector("nav").hidden')
 print(a.evaluate('Hanaikada.sample()'),errors)
 assert a.evaluate('loaded')
 sha=a.evaluate('''async()=>Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",bytes)),c=>c.toString(16).padStart(2,'0')).join('')''')
 assert sha==hashlib.sha256(Path('river.bin').read_bytes()).hexdigest()
 print('Unpacked file matches',sha)
 def shot(name,cmd=''):
  if cmd:a.evaluate('()=>{'+cmd+'}')
  a.wait_for_function('fence===null && !changed')
  assert a.evaluate('gl.getError()')==0
  png=base64.b64decode(a.evaluate("canvas.toDataURL().split(',')[1]"))
  img=Image.open(BytesIO(png)).convert('RGB')
  img.save(name+'.png')
  print(name,a.evaluate('Hanaikada.sample()'))
  return np.asarray(img,dtype=np.float32)
 first=shot('w0')
 a.keyboard.press('w')
 old=shot('old65')
 a.keyboard.press('w')
 new=shot('on65')
 assert np.array_equal(first,new)
 assert np.abs(old-new).mean()>.5
 plus=shot('w1','Hanaikada.frame(95);')
 print('30f MAE',np.abs(first-plus)[350:670,245:475].mean())
 still=shot('still1','cfg.water=2;cfg.wind=false;sync();')
 still2=shot('still2','Hanaikada.frame(125);')
 assert np.array_equal(still,still2)
 flow=shot('flow','cfg.water=1;sync();')
 flow2=shot('flow2','Hanaikada.frame(155);')
 delta=np.abs(flow-flow2)
 print('water-only delta',delta[350:670,245:475].mean(),delta[:100,:].mean())
 assert delta[350:670,245:475].mean()>3 and delta[:100,:].mean()<.1
 assert not errors
 b.close()
