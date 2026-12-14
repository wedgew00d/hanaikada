"""Offline UI and rendering smoke tests with Playwright, using software WebGL 2."""
from pathlib import Path
from playwright.sync_api import sync_playwright
from time import perf_counter
import os, sys, json
P=Path('Hanaikada-v011.html').resolve().as_uri()
p=sync_playwright().start()
browser=p.chromium.launch(executable_path=os.environ.get('CHROME'),args=['--enable-unsafe-swiftshader','--use-angle=swiftshader','--disable-dev-shm-usage'])
err=[]
def openview(tag,w,h,mobile=False):
 page=browser.new_page(viewport=dict(width=w,height=h),has_touch=mobile,is_mobile=mobile,device_scale_factor=1.8 if mobile else 1)
 page.on('console',lambda s:err.append(s.text[:300]) if s.type=='error' else None)
 page.on('pageerror',lambda e:err.append(str(e)))
 page.set_default_timeout(90000)
 t0=perf_counter()
 page.goto(P+'?frame=0')
 try:page.wait_for_function('window.Hanaikada && Hanaikada.sample() && document.getElementById("poster").hidden')
 except: print(err);raise
 print(tag,'first',round((perf_counter()-t0)*1000),page.evaluate('Hanaikada.sample()'))
 page.screenshot(path=tag+'.jpg',quality=92)
 return page
def run(page,cmd='',tag=''):
 idx=page.evaluate('Hanaikada.sample().serial')
 page.evaluate('()=>{'+cmd+'}')
 page.wait_for_function('Hanaikada.sample().serial>'+str(idx))
 page.wait_for_function('fence===null')
 assert page.evaluate('gl.getError()')==0
 if tag:page.screenshot(path=tag+'.jpg',quality=91)
 print(tag,page.evaluate('Hanaikada.sample()'))
def css(page,id):return page.locator(id)
if 'desktop' in sys.argv:
 a=openview('desktop',1440,900)
 for i in [1,2,3]:run(a,f'choose({i})',f'cam{i}')
 run(a,'choose(0);showPanel(true);Hanaikada.mode(1)','normal')
 run(a,'Hanaikada.mode(2);Hanaikada.frame(180)','depth')
 run(a,'Hanaikada.mode(3);Hanaikada.frame(540)','points')
 run(a,"$('reset').click();showPanel(false);Hanaikada.frame(0);hide()",'again')
 a.keyboard.press('h')
 a.mouse.move(741,443)
 a.mouse.down()
 a.mouse.move(311,453)
 a.mouse.up()
 a.mouse.wheel(0,-130)
 a.wait_for_function('!auto && current().span<14.2')
 a.wait_for_function('fence===null')
 a.screenshot(path='back.jpg')
 a.keyboard.press('r')
 a.wait_for_function('auto && !changed && fence===null')
 with a.expect_download() as dl:a.locator('#save').click()
 print('png bytes',dl.value.path().stat().st_size)
 a.close()
if 'mobile' in sys.argv:
 a=openview('mobile',390,844,True)
 a.locator('#gear').tap()
 a.locator('#thick').tap()
 a.locator('#level').select_option('2')
 a.wait_for_function('cfg.level===2 && !changed && !cfg.thick && fence===null')
 a.screenshot(path='mobile2.jpg',quality=90)
 a.locator('#gear').tap()
 ctx=a.context.new_cdp_session(a)
 for tp,xx in [('touchStart',[135,205]),('touchMove',[75,272]),('touchEnd',[])]:
  ctx.send('Input.dispatchTouchEvent',dict(type=tp,touchPoints=[dict(x=x,y=319,id=j+1) for j,x in enumerate(xx)]))
 a.wait_for_function('!auto && current().span<12 && !changed && fence===null')
 print('pinch OK')
 a.locator('#play').tap()
 a.wait_for_function('play && t>0.1')
 a.locator('#play').tap()
 assert not a.evaluate('play')
 a.set_viewport_size(dict(width=844,height=390))
 a.wait_for_function('!changed && fence===null')
 a.screenshot(path='landscape.jpg')
 a.close()
print('errors',err)
browser.close()
p.stop()
assert not err
