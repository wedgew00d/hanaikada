"""Measure the WebGL draw including the fence, and separately time JS sort/upload submission."""
from playwright.sync_api import sync_playwright
import numpy as np, os
from pathlib import Path
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get('CHROME'),args=['--enable-unsafe-swiftshader','--use-angle=swiftshader'])
 page=b.new_page(viewport=dict(width=1080,height=1080))
 page.set_default_timeout(110000)
 page.goto(Path('Hanaikada-v010.html').resolve().as_uri()+'?frame=0')
 page.wait_for_function('loaded')
 print(page.evaluate('gl.getParameter(gl.getExtension("WEBGL_debug_renderer_info").UNMASKED_RENDERER_WEBGL)'))
 for level in [0,1,2]:
  result=page.evaluate('''async (level)=>{
    const out=[];cfg.level=level;resize();showPanel(false);
    for(let j=0;j<15;j++){
     let k=performance.now();
     Hanaikada.frame(j*48);
     do {await new Promise(f=>requestAnimationFrame(f))} while(changed||fence!==null);
     out.push([performance.now()-k,cached.sort,cached.send]);
    }
    return {count:cached.count,width:canvas.width,height:canvas.height,m:out.slice(2)}
  }''',level)
  print(level,result['count'],result['width'],result['height'],'p50/p95',np.percentile(result['m'],[50,95],axis=0).round(2).tolist())
 b.close()
