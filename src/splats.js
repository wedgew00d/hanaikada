// 花筏 — Gaussian renderer. Coordinates are right handed, Y up, +Z toward the starting camera.
const quadVS=`#version 300 es
out vec2 uv;
void main(){
 vec2 v=vec2((gl_VertexID<<1)&2,gl_VertexID&2);uv=v;
 gl_Position=vec4(2.*v-1.,0.,1.);
}`;
const bgFS=`#version 300 es
precision highp float;
in vec2 uv;
uniform vec2 size;
out vec4 rgb;
float sq(float f){return f*f;}
void main(){
 vec2 p=(uv-.5)*size/min(size.x,size.y);
 float x=p.x,y=-p.y;
 float f=.78*exp(-sq((x+.217)*1.99)-sq((y+.193)*2.41))+.26*exp(-sq(x*1.82)-sq(y*1.73));
 float shade=exp(-sq(x*3.44)-sq((y-.293)*10.46));
 vec3 color=(vec3(4,10,18)+vec3(25,48,49)*f+vec3(8,13,13)*exp(-sq((y-.265)*6.01)-sq(x*2.31)))*(1.-shade*.879);
 rgb=vec4(color/255.,1.);
}`;
const vs=`#version 300 es
precision highp float;
precision highp int;
layout(location=0)in uint id;
uniform highp usampler2D cloud;
uniform highp sampler2D current;

vec4 motionAt(uint j){return texelFetch(current,ivec2(j&1023u,j>>10),0);}
uniform vec3 eye,rt,up,target;
uniform vec2 size;
uniform float focal,phase,radius,lens,volume,lod,glints;
uniform vec4 rail;
uniform vec3 spring;
uniform int mode;
flat out vec2 midpoint;
flat out vec3 inv;
flat out vec4 tint;
vec3 normalOf(vec2 v){
 vec3 n=vec3(v,1.-abs(v.x)-abs(v.y));
 if(n.z<0.)n.xy=(1.-abs(v.yx))*mix(vec2(-1.),vec2(1.),greaterThanEqual(v,vec2(0.)));
 return normalize(n);
}
float sq(float x){return x*x;}
void main(){
 uvec4 d=texelFetch(cloud,ivec2(id&1023u,id>>10),0);
 vec3 p=vec3(int(d.r<<16)>>16,int(d.r)>>16,int(d.g<<16)>>16)/2048.;
 int m=int((d.b>>24)&15u),part=int(d.b>>28);
 vec4 color=vec4(uvec4(d.a,d.a>>8,d.a>>16,d.a>>24)&255u)/255.;
 /* RAIL_SHADER */
 if(part==0&&m==2&&p.y>2.82){
   float bend=clamp((p.y-2.82)*.283,0.,1.);
   p.x+=.051*bend*sin(p.x*1.63+p.z+p.y+phase*2.);
   p.y+=.026*bend*sin(p.z*2.43+p.y+phase*3.);
 }
 if(m==7||m==6){
   float t=phase+float(id%2048u);float mag=m==7?1.:.42;
   p.x+=mag*(.66*sin(t)+.38*cos(2.*t));p.z+=mag*.47*cos(t*2.);
   if(m==7){p.y=mod(p.y+7.128-phase*7.128/6.2831853,7.128);color.a*=clamp((7.128-p.y)*1.9,0.,1.)*clamp((p.y-.19)*2.36,0.,1.)*(.812+.186*cos(t*6.));}
   else{p.y+=mag*.81*sin(t*2.);color.a*=.5+.496*sin(t*3.);}
 }
 bool fluid=(m==4||m==8||m>=10);
 vec4 shape=vec4(0.);float rotation=0.;
 if(fluid){
   uint idx=3u*d.r;
   vec4 xyza=motionAt(idx),rgbt=motionAt(idx+1u);
   p=xyza.xyz;color=vec4(rgbt.rgb,xyza.a);
   rotation=rgbt.a;shape=motionAt(idx+2u);
   if(color.a<.002){gl_Position=vec4(2.,2.,2.,1.);gl_PointSize=1.;return;}
 }
 if(m==5)color.a*=.949+.049*sin(phase*3.+p.x);
 vec3 delta=p-target;
 float along=dot(delta,eye),z=32.-along,f=focal/z;
 vec2 proj=vec2(dot(delta,rt),dot(delta,up))/z;
 vec2 center=2.*proj*focal/size;
 if(any(greaterThan(abs(center),vec2(1.2)))&&m!=5){gl_Position=vec4(2.,2.,2.,1.);gl_PointSize=1.;return;}
 midpoint=(.5+.5*center)*size;
 vec2 st=exp2(vec2((d.g>>16)&255u,d.g>>24)/22.-10.);
 if(shape.x>0.)st=shape.xy;
 float mult=(fluid||m==1||m==3||m==5||m==6||m==7||m==9)?1.:lod;
 st*=mult*radius;
 vec3 n=normalOf(vec2(d.b&255u,(d.b>>8)&255u)/127.5-1.);
 if(shape.x>0.)n=normalize(vec3(shape.z,1.,shape.w));
 // C2 = J R Sigma R^t J^t. Work in pixel units before computing a square root.
 vec3 T=normalize(cross(abs(n.y)<.95?vec3(0,1,0):vec3(0,0,1),n));
 float theta=float((d.b>>16)&255u)*6.283185307/255.-3.14159265;
 vec3 u=T*cos(theta)+cross(n,T)*sin(theta);
 float h=(m==2||m==7)?.66:((m==5||m==6)?1.:.32);
 if(shape.x>0.){
   u=normalize(vec3(cos(rotation),-shape.z*cos(rotation)-shape.w*sin(rotation),sin(rotation)));
   h=m==4?.32:(m==10?.55:.71);
 }else if(m==10){h=.66;}
 if(part>1){n.xy=Q*n.xy;u.xy=Q*u.xy;}
 if(mode==1)color.rgb=n*.5+.5;
 else if(mode==2)color.rgb=mix(vec3(.09,.14,.22),vec3(.98,.91,.78),clamp(.48+along*.083,0.,1.));
 else if(m==1){
   vec3 H=normalize(eye+normalize(vec3(.558,1.1,-.861)));
   float spec=max(0.,dot(n,H));
   color.rgb+=glints*vec3(38,34,31)/255.*sq(sq(sq(sq(sq(spec)))));
 }
 if((mode!=0&&m==5)||(glints==0.&&m==5))color.a=0.;
 if(mode==3){
   float size0=clamp(.019*f,1.65,4.); gl_PointSize=ceil(size0*2.);inv=vec3(1.,0.,1.)*sq(2.5/size0);
   tint=vec4(color.rgb,1.);
   gl_Position=vec4(center,0.,1.);return;
 }
 mat3 axes=mat3(u*st.x,cross(n,u)*st.y,n*min(st.x,st.y)*h*volume);
 vec3 ax=(rt+eye*proj.x)*axes*f,ay=(up+eye*proj.y)*axes*f;
 float A=dot(ax,ax),B=dot(ax,ay),C=dot(ay,ay);
 float blur=sq(.37)+sq(lens*max(0.,abs(along-.65)-2.92)*.144*min(size.x,size.y)/1080.);
 float det=max(.00001,A*C-B*B);
 A+=blur;C+=blur;
 color.a*=sqrt(det/max(.000001,A*C-B*B));
 // Bound the ellipse with a sprite. The conic is evaluated in pixel space.
 gl_PointSize=ceil(5.657*sqrt(max(A,C)));
 inv=vec3(C,-2.*B,A)/max(.000001,A*C-B*B);
 gl_Position=vec4(center,0.,1.);tint=color;
}`;
const fs=`#version 300 es
precision highp float;
flat in vec2 midpoint;
flat in vec3 inv;
flat in vec4 tint;
out vec4 pixel;
void main(){
 vec2 pt=gl_FragCoord.xy-midpoint; float q=dot(inv,pt.xxy*pt.xyy);
 if(q>8.)discard;
 float alpha=clamp(tint.a,0.,1.)*exp(-.5*q);
 pixel=vec4(tint.rgb*alpha,alpha);
}`;
const postFS=`#version 300 es
precision highp float;
uniform sampler2D scene;
uniform vec2 size;
uniform float bloom;
uniform int mode;
in vec2 uv;
out vec4 rgb;
float luma(vec3 c){return dot(c,vec3(.38,.51,.11));}
vec3 hot(vec2 uv,float d){
 vec3 c=textureLod(scene,uv,d).rgb;
 return c*clamp((luma(c)-.428)*2.45,0.,1.);
}
void main(){
 vec2 p=(uv-.5)*size/min(size.x,size.y);
 float v=1.-.694*max(0.,dot(p,p)-.131);
 vec3 base=textureLod(scene,uv,0.).rgb;
 if(mode!=0){rgb=vec4(base,1.);return;}
 float d=log2(min(size.x,size.y)/1080.);
 vec3 haze=hot(uv,d+3.)*.49+hot(uv,d+4.)*.32+hot(uv,d+5.)*.19;
 vec3 x=(base+bloom*haze*.314)*1.109-7./255.;
 vec3 hi=max(vec3(0.),x-181./255.);
 x=x-hi+(74./255.)*(1.-exp(-hi*(255./74.)));
 float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
 rgb=vec4(x*max(.395,v)+(vec3(2.,4.,6.)+(grain-.5)*1.11)/255.,1.);
}`;

// One immutable splat texture, one 32-bit instance ID per visible sample.
function setupRenderer(gl,buf){
 const n=buf.byteLength/16,texH=Math.ceil(n/1024);
 function program(v,f){
  const p=gl.createProgram();
  function add(type,src){
   const s=gl.createShader(type);gl.shaderSource(s,src);gl.compileShader(s);
   if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));
   gl.attachShader(p,s);gl.deleteShader(s);
  }
  add(gl.VERTEX_SHADER,v);add(gl.FRAGMENT_SHADER,f);gl.linkProgram(p);
  if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(p));
  const uniforms={};
  for(let i=0;i<gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);i++){
   const {name}=gl.getActiveUniform(p,i);uniforms[name]=gl.getUniformLocation(p,name);
  }
  return [p,uniforms];
 }
 const [main,u]=program(vs,fs),[bg,b]=program(quadVS,bgFS),[finish,z]=program(quadVS,postFS);
 const cloud=gl.createTexture(),tex=gl.createTexture(),fb=gl.createFramebuffer();
 const vao=gl.createVertexArray(),ids=gl.createBuffer();
 gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,ids);
 gl.bufferData(gl.ARRAY_BUFFER,4*n,gl.DYNAMIC_DRAW);
 gl.vertexAttribIPointer(0,1,gl.UNSIGNED_INT,4,0);gl.enableVertexAttribArray(0);
 gl.bindVertexArray(null);
 gl.bindTexture(gl.TEXTURE_2D,cloud);
 const store=new Uint32Array(1024*texH*4);store.set(new Uint32Array(buf));
 const water=waterField(buf,store);
 gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA32UI,1024,texH,0,gl.RGBA_INTEGER,gl.UNSIGNED_INT,store);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
 gl.bindTexture(gl.TEXTURE_2D,tex);
 for(const s of [gl.TEXTURE_WRAP_S,gl.TEXTURE_WRAP_T])gl.texParameteri(gl.TEXTURE_2D,s,gl.CLAMP_TO_EDGE);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);
 gl.disable(gl.DEPTH_TEST);gl.disable(gl.CULL_FACE);gl.blendFunc(gl.ONE,gl.ONE_MINUS_SRC_ALPHA);
 let oldW=0,oldH=0;
 const riverTex=gl.createTexture();
 gl.activeTexture(gl.TEXTURE1);gl.bindTexture(gl.TEXTURE_2D,riverTex);
 gl.texStorage2D(gl.TEXTURE_2D,1,gl.RGBA32F,1024,water.height);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
 gl.activeTexture(gl.TEXTURE0);gl.useProgram(main);gl.uniform1i(u.current,1);
 const sort=sorter(buf,water);
 return function draw(cam,cfg,t){
  const w=gl.canvas.width,h=gl.canvas.height;
  const {yaw,tilt,span,at}=cam;
  const sx=Math.sin(yaw),cx=Math.cos(yaw),sy=Math.sin(tilt),cy=Math.cos(tilt);
  const eye=[sx*cy,sy,cx*cy],rt=[cx,0,-sx],up=[-sx*sy,cy,-cx*sy];
  const p=cfg.wind?t*2*Math.PI/12:0;
  const before=performance.now();
  const pose=trainPose(t,cfg.train);
  const list=sort(eye,p,cfg.level,t/12,cfg.water,pose);
  const sorted=performance.now();
  gl.activeTexture(gl.TEXTURE1);
  gl.texSubImage2D(gl.TEXTURE_2D,0,0,0,1024,water.height,gl.RGBA,gl.FLOAT,water.out);
  gl.activeTexture(gl.TEXTURE0);
  gl.bindBuffer(gl.ARRAY_BUFFER,ids);gl.bufferSubData(gl.ARRAY_BUFFER,0,list);
  const sent=performance.now();
  gl.viewport(0,0,w,h);
  gl.bindFramebuffer(gl.FRAMEBUFFER,fb);
  if(w!==oldW||h!==oldH){
   gl.bindTexture(gl.TEXTURE_2D,tex);
   gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA8,w,h,0,gl.RGBA,gl.UNSIGNED_BYTE,null);
   gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0,gl.TEXTURE_2D,tex,0);
   if(gl.checkFramebufferStatus(gl.FRAMEBUFFER)!==gl.FRAMEBUFFER_COMPLETE)throw Error('Framebuffer');
   oldW=w;oldH=h;
  }
  gl.useProgram(bg);gl.uniform2f(b.size,w,h);gl.drawArrays(gl.TRIANGLES,0,3);
  gl.bindTexture(gl.TEXTURE_2D,cloud);gl.useProgram(main);
  gl.uniform3fv(u.eye,eye);gl.uniform3fv(u.rt,rt);gl.uniform3fv(u.up,up);gl.uniform3fv(u.target,at);
  gl.uniform2f(u.size,w,h);gl.uniform1f(u.focal,Math.min(w,h)*32/span);
  gl.uniform1f(u.radius,cfg.scale);gl.uniform1f(u.volume,+cfg.thick);
  gl.uniform1f(u.lens,+cfg.focus);gl.uniform1f(u.glints,+cfg.shine);
  gl.uniform1f(u.lod,[1,1.52,2.13][cfg.level]);
  gl.uniform4f(u.rail,pose.shift,pose.forward,pose.co,pose.si);
  gl.uniform3f(u.spring,pose.lift,pose.cp,pose.sp);
  gl.uniform1f(u.phase,p);gl.uniform1i(u.mode,cfg.mode);
  gl.enable(gl.BLEND);gl.bindVertexArray(vao);
  gl.drawArrays(gl.POINTS,0,list.length);
  gl.bindVertexArray(null);gl.disable(gl.BLEND);
  gl.bindFramebuffer(gl.FRAMEBUFFER,null);
  gl.bindTexture(gl.TEXTURE_2D,tex);gl.generateMipmap(gl.TEXTURE_2D);
  gl.useProgram(finish);gl.uniform2f(z.size,w,h);gl.uniform1f(z.bloom,+cfg.bloom);
  gl.uniform1i(z.mode,cfg.mode);gl.drawArrays(gl.TRIANGLES,0,3);
  return {count:list.length,sort:sorted-before,send:sent-sorted};
 };
}
// Stable linear depth sort, far to near. Animated centers contribute to the keys.
function sorter(buffer,water){
 const i16=new Int16Array(buffer),u8=new Uint8Array(buffer),N=buffer.byteLength/16;
 const x=new Float32Array(N),y=new Float32Array(N),z=new Float32Array(N);
 const ca=new Float32Array(N),sa=new Float32Array(N),cb=new Float32Array(N),sb=new Float32Array(N);
 const lookup=new Uint32Array(N),keys=new Uint16Array(N),bins=new Int32Array(32768);
 const layers=[[],[],[]],leaves=[],drift=[],car=[];
 for(let i=0;i<N;i++){
  const part=u8[16*i+11]>>>4,m=u8[16*i+11]&15,a=x[i]=i16[i*8]/2048,b=y[i]=i16[i*8+1]/2048,c=z[i]=i16[i*8+2]/2048;
  const priority=(Math.imul(i^(i>>>7),0x9e3779b9)>>>0)/4294967296;
  const fine=m===4||m===8||m>=10||m===1||m===3||m===5||m===6||m===7||m===9;
  layers[0].push(i);
  if(fine||priority<.473)layers[1].push(i);
  if(fine||priority<.237)layers[2].push(i);
  if(part)car.push(i);
  else if(m===2&&b>2.82){
   const k=Math.min(1,(b-2.82)*.283);
   ca[i]=.051*k*Math.cos(a*1.63+c+b);sa[i]=.051*k*Math.sin(a*1.63+c+b);
   cb[i]=.026*k*Math.cos(c*2.43+b);sb[i]=.026*k*Math.sin(c*2.43+b);leaves.push(i);
  }else if(m===6||m===7)drift.push(i);
 }
 const moving=new Uint32Array(car);
 const lists=layers.map(l=>new Uint32Array(l));
 const dx=x.slice(),dy=y.slice(),dz=z.slice();
 let last='',result;
 return (eye,t,quality,turn,waterMode,pose)=>{
  const signature=[...eye,t,quality,turn,waterMode,pose.shift,pose.forward,pose.sp].join('/');
  if(last===signature)return result;
  last=signature;
  const s2=Math.sin(2*t),c2=Math.cos(2*t),s3=Math.sin(3*t),c3=Math.cos(3*t);
  for(let j=0;j<leaves.length;j++){
   const i=leaves[j];
   dx[i]=x[i]+ca[i]*s2+sa[i]*c2;dy[i]=y[i]+cb[i]*s3+sb[i]*c3;
  }
  railCenters(moving,u8,x,y,dx,dy,pose);
  water.update(turn,eye,waterMode,dx,dy,dz);
  for(const i of drift){
   const a=t+i%2048,petal=u8[i*16+11]===7,k=petal?1:.42;
   dx[i]=x[i]+k*(.66*Math.sin(a)+.38*Math.cos(2*a));
   dz[i]=z[i]+k*.47*Math.cos(a*2);
   dy[i]=petal?(y[i]+7.128-t*7.128/(Math.PI*2))%7.128:y[i]+k*.81*Math.sin(a*2);
  }
  bins.fill(0);
  const l=lists[quality],n=l.length,r=eye[0]*1400,s=eye[1]*1400,b=eye[2]*1400;
  for(let j=0;j<n;j++){
   const i=l[j],key=(16384+dx[i]*r+dy[i]*s+dz[i]*b)|0;
   keys[j]=key;bins[key]++;
  }
  for(let j=1;j<32768;j++)bins[j]+=bins[j-1];
  for(let j=n-1;j>=0;j--)lookup[--bins[keys[j]]]=l[j];
  return result=lookup.subarray(0,n);
 };
}
