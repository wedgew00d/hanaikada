const $=id=>document.getElementById(id);
const canvas=$('view'),mobile=matchMedia('(pointer:coarse)').matches;
const params=new URLSearchParams(location.search);
const defaults={train:true,water:1,mode:0,scale:1,level:mobile?1:0,bloom:true,thick:true,focus:true,shine:true,wind:true};
const toggleKeys=['train','thick','focus','bloom','shine','wind'];
const shots=[
 {yaw:.604,tilt:.387,span:14.56,at:[0,3.401,0],arc:.22},
 {yaw:.685,tilt:.28,span:6.18,at:[.923,4.153,-.3],arc:.21},
 {yaw:.22,tilt:.52,span:5.42,at:[-.09,1.24,1.67],arc:.164},
 {yaw:.74,tilt:.294,span:6.59,at:[-2.579,5.439,.618],arc:.39}
];
const cfg={...defaults};
if(params.get('train')==='0')cfg.train=false;
if(['0','1','2'].includes(params.get('water')))cfg.water=Number(params.get('water'));
const a11y=matchMedia('(prefers-reduced-motion:reduce)').matches;
let play=!params.has('frame')&&!a11y,auto=true,sel=0,t=Number(params.get('frame')||0)%720/60;
if(params.get('view')==='train')sel=1;
if(params.get('view')==='water')sel=2;
let cam,cached,gl,render,bytes,changed=true,last=0,fence=null,loaded=false;
const clamp=(a,l,h)=>Math.min(h,Math.max(l,a));
const push=(button,on)=>button.setAttribute('aria-pressed',String(on));
function sync(){
 $('symbol').setAttribute('d',play?'M6 5h4v14H6zM14 5h4v14h-4z':'M7 4l13 8-13 8z');
 $('play').setAttribute('aria-label',play?'一時停止':'再生');
 push($('auto'),auto);
 $('auto').querySelector('span').textContent=sel===1?'自動追走':'自動旋回';
 for(const key of toggleKeys)$(key).checked=cfg[key];
 $('scale').value=Math.round(cfg.scale*100);
 $('scaleval').textContent=cfg.scale.toFixed(2)+' ×';
 $('scale').style.setProperty('--p',(cfg.scale-.2)/1.5*100+'%');
 $('level').value=cfg.level;$('water').value=cfg.water;
 for(const id of ['views','modes'])Array.from($(id).children,(btn,i)=>push(btn,i===(id==='modes'?cfg.mode:sel)));
 changed=true;
}
function tickLabel(){
 $('timeline').value=Math.min(719,Math.floor(60*t+.0001));
 $('timeline').style.setProperty('--p',t/12*100+'%');
 $('time').textContent=t.toFixed(2).padStart(5,'0');
}
function shot(i,sec){
 const v=shots[i],p=sec*Math.PI/6;
 const at=v.at.slice();
 if(i===1&&auto)at[0]+=trainPose(sec,cfg.train).shift;
 return {at,yaw:v.yaw+v.arc*Math.sin(p),tilt:v.tilt-.072*Math.sin(p-.351),span:v.span*(1+.032*Math.sin(p+.57))};
}
function current(){return auto?shot(sel,t):cam}
function manual(){if(auto){cam=current();auto=false;sync()}}
function choose(i){
 sel=i;if(i===1)auto=true;cam=shot(i,auto?t:0);sync();
}
function showPanel(active){$('panel').hidden=!active;$('gear').setAttribute('aria-expanded',active)}
function hide(){
 showPanel(false);$('stage').hidden=!$('stage').hidden;
 $('wake').hidden=!$('stage').hidden;
 if(!$('wake').hidden)wake();
}
let timer;
function wake(){
 if(!$('wake').hidden){$('wake').classList.add('visible');clearTimeout(timer);timer=setTimeout(()=>$('wake').classList.remove('visible'),1800)}
}
let noteTimer;
function waterSwitch(v){
 cfg.water=v;sync();
 notify(['旧版の水面','水流あり','水だけ静止'][v]);
}
function notify(s){
 $('note').textContent=s;
 $('note').hidden=false;clearTimeout(noteTimer);
 noteTimer=setTimeout(()=>$('note').hidden=true,1250);
}
function initUI(){
 if(mobile)$('zoomtip').textContent='ピンチで拡大';
 if(!document.fullscreenEnabled)$('full').hidden=true;
 $('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen();
 $('gear').onclick=()=>showPanel($('panel').hidden);
 $('play').onclick=()=>{play=!play;last=0;sync()};
 $('auto').onclick=()=>{if(auto)manual();else{auto=true;sync()}};
 $('hide').onclick=$('wake').onclick=hide;
 $('timeline').oninput=e=>{play=false;t=e.target.valueAsNumber/60;tickLabel();sync()};
 for(const k of toggleKeys)$(k).onchange=()=>{cfg[k]=$(k).checked;changed=true};
 $('water').onchange=()=>waterSwitch(+$('water').value);
 $('level').onchange=()=>{cfg.level=+$('level').value;resize()};
 $('scale').oninput=()=>{cfg.scale=+$('scale').value*.01;sync()};
 Array.from($('modes').children,(btn,i)=>btn.onclick=()=>{cfg.mode=i;sync()});
 Array.from($('views').children,(btn,i)=>btn.onclick=()=>choose(i));
 $('reset').onclick=()=>{Object.assign(cfg,defaults);resize();sync()};
 $('save').onclick=()=>{
  if(!render)return;
  paint();
  canvas.toBlob(b=>{if(!b)return;const a=document.createElement('a');a.href=URL.createObjectURL(b);
   a.download='Hanaikada-'+Math.floor(t*60)+'.png';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),30000)});
 };
 const points=new Map();
 function midpoint(){
  const arr=Array.from(points.values());
  if(arr.length===1)return arr[0];
  if(arr.length>1){const [[x,y],[a,b]]=arr;return [(x+a)*.5,(y+b)*.5,Math.max(2,Math.hypot(x-a,y-b))]}
 }
 let previousTap=0,dragged=0,move=false;
 canvas.oncontextmenu=e=>e.preventDefault();
 canvas.onpointerdown=e=>{
  canvas.setPointerCapture(e.pointerId);points.set(e.pointerId,[e.clientX,e.clientY]);
  move=(e.button===2||e.shiftKey);dragged=points.size>1?20:0;wake();
  if(innerWidth<650)showPanel(false);
 };
 function pan(x,y){
   const d=cam.span/Math.min(innerWidth,innerHeight);
   const a=cam.yaw,b=cam.tilt;
   const v=[-x*Math.cos(a)-y*Math.sin(a)*Math.sin(b),y*Math.cos(b),x*Math.sin(a)-y*Math.cos(a)*Math.sin(b)];
   cam.at=cam.at.map((p,i)=>clamp(p+d*v[i],i===1?0:-5.7,i===1?8:5.7));
 }
 canvas.onpointermove=e=>{
  wake();if(!points.has(e.pointerId))return;
  const old=midpoint();points.set(e.pointerId,[e.clientX,e.clientY]);
  const pos=midpoint(),x=pos[0]-old[0],y=pos[1]-old[1];dragged+=Math.abs(x)+Math.abs(y);
  if(dragged<2)return;
  manual();
  if(points.size>1){cam.span=clamp(cam.span*old[2]/pos[2],2.2,22);pan(x,y)}
  else if(move)pan(x,y);
  else {cam.yaw-=x*.007;cam.tilt=clamp(cam.tilt+y*.006,.035,1.43)}
  changed=true;
 };
 canvas.onpointerup=e=>{
  points.delete(e.pointerId);
  if(dragged<6&&points.size===0){
   const now=performance.now();
   if(now-previousTap<315){choose(0);previousTap=0}
   else previousTap=now;
  }
 };
 canvas.onlostpointercapture=canvas.onpointercancel=e=>points.delete(e.pointerId);
 canvas.addEventListener('wheel',e=>{e.preventDefault();manual();cam.span=clamp(cam.span*Math.exp(clamp(e.deltaY*(e.deltaMode?.022:.001),-.28,.28)),2.2,22);changed=true},{passive:false});
 addEventListener('keydown',e=>{
  if(e.metaKey||e.ctrlKey||e.altKey||e.repeat||e.target.tagName==='SELECT')return;
  if(e.code==='Space'){e.preventDefault();$('play').click();return}
  if(e.key==='Escape'){if($('stage').hidden)hide();else showPanel(false);return}
  const k=e.key.toLowerCase();
  if(k==='h')hide();
  if(k==='t'){$('train').click();sync();notify(cfg.train?'電車を走らせる':'電車を中央に停車')}
  if(k==='w')waterSwitch(cfg.water===1?0:1);
  if(k==='a')$('auto').click();
  if(k==='f'&&document.fullscreenEnabled)$('full').click();
  if(k==='s')$('save').click();
  if(k>='1'&&k<='4')choose(Number(k)-1);
  if(k==='m'){cfg.mode=(cfg.mode+1)%4;sync()}
  if(k==='r'){t=0;auto=true;choose(0);tickLabel()}
  if((e.key==='ArrowLeft'||e.key==='ArrowRight')&&e.target.tagName!=='INPUT'){
   play=false;t=((Math.round(t*60)+(e.key==='ArrowRight'?1:719))%720)/60;tickLabel();sync();
  }
 });
 addEventListener('resize',resize);
 document.addEventListener('visibilitychange',()=>{last=0});
 sync();tickLabel();
}
// Defer allocating new drawing buffers until the last GPU submission
// has completed. Merge repeated orientation notifications into one resize.
let needsResize=true;
function resize(){needsResize=true;changed=true}
function fitCanvas(){
 needsResize=false;
 const cap=[2048,1536,992][cfg.level];
 const dpr=Math.min(devicePixelRatio||1,cap/Math.max(1,innerWidth,innerHeight));
 const w=Math.max(2,Math.round(innerWidth*dpr)),h=Math.max(2,Math.round(innerHeight*dpr));
 if(canvas.width!==w)canvas.width=w;
 if(canvas.height!==h)canvas.height=h;
}
let frameTimes=[],lastPaint=0,serial=0;
function paint(){
 const v=current(),stats=render(v,cfg,t),now=performance.now();
 if(play&&lastPaint&&now-lastPaint<4000){
  frameTimes.push(now-lastPaint);if(frameTimes.length>35)frameTimes.shift();
 }
 lastPaint=now;serial++;
 const avg=frameTimes.reduce((x,y)=>x+y,0)/frameTimes.length;
 if(!$('panel').hidden||changed)$('stats').textContent=stats.count.toLocaleString('ja-JP')+' 粒   /   '+canvas.width+' × '+canvas.height+(play&&avg?'   /   '+(1000/avg).toFixed(1)+' fps':'');
 cached={...stats,serial,t,frameTimes:frameTimes.slice(),camera:v,train:trainPose(t,cfg.train),quality:cfg.level};
 tickLabel();changed=false;
}
function loop(now){
 if(gl.isContextLost())return;
 requestAnimationFrame(loop);
 if(fence){
  const s=gl.clientWaitSync(fence,0,0);
  if(s===gl.TIMEOUT_EXPIRED)return;
  gl.deleteSync(fence);fence=null;
  if(!loaded){loaded=true;$('poster').hidden=true;$('hint').hidden=true}
 }
 if(needsResize)fitCanvas();
 if(play&&last)t=(t+(now-last)/1000)%12;
 last=now;
 if(play||changed){
  paint();fence=gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE,0);gl.flush();
 }
}
function errorPage(err){
 $('poster').hidden=false;$('hint').hidden=false;$('hint').textContent='静止画を表示中です。WebGL 2 と gzip 展開に対応したブラウザで開いてください。';
 document.querySelector('nav').hidden=true;document.querySelector('footer').hidden=true;
 document.querySelector('.tip').hidden=true;
 console.error(err);
}
// Unshuffle the gzip-compressed attribute planes, then invert the predictors.
async function unpack(src){
 const packed=Uint8Array.fromBase64?Uint8Array.fromBase64(src):Uint8Array.from(atob(src),s=>s.charCodeAt(0));
 const stream=new Blob([packed]).stream().pipeThrough(new DecompressionStream('gzip'));
 const a=new Uint8Array(await new Response(stream).arrayBuffer());
 if(a.length%16)throw Error('Size mismatch');
 const b=new Uint8Array(a.length),n=a.length/16;
 for(let j=0;j<16;j++)for(let i=0;i<n;i++)b[i*16+j]=a[j*n+i];
 const q=new Int16Array(b.buffer);
 for(let i=1;i<n;i++){
  const k=i*8,h=k*2;
  q[k]+=q[k-8];q[k+1]+=q[k-7];q[k+2]+=q[k-6];
  b[h+12]+=b[h-4];b[h+13]+=b[h-3];b[h+14]+=b[h-2];
 }
 for(let i=0;i<b.length;i+=16){b[i+12]+=b[i+13];b[i+14]+=b[i+13]}
 return b.buffer;
}
async function start(){
 try{
  gl=canvas.getContext('webgl2',{antialias:false,alpha:false,depth:false,stencil:false,powerPreference:'high-performance',preserveDrawingBuffer:true});
  if(!gl)throw Error('WebGL2');
  const asset=$('asset');
  bytes=await unpack(asset.textContent);
  asset.remove();
  initUI();resize();
  if(params.has('fixed')){auto=false;cam={...shots[sel],at:shots[sel].at.slice()};sync()}
  function boot(){
   render=setupRenderer(gl,bytes);changed=true;fence=null;last=0;
   requestAnimationFrame(loop);
  }
  canvas.onwebglcontextlost=e=>{e.preventDefault();$('poster').hidden=false;loaded=false};
  canvas.onwebglcontextrestored=boot;
  boot();
 }catch(e){errorPage(e)}
}
window.Hanaikada={
 sample:()=>cached,
 frame(index){play=false;t=((index%720+720)%720)/60;sync();tickLabel()},
 mode(index){cfg.mode=clamp(index|0,0,3);sync()}
};
