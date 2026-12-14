// Build an index to the animated splats. Each one has three vec4 texels.
// The sort uses the very same position uploaded to the vertex shader.
function waterField(buffer,packed){
 const b=new Uint8Array(buffer),i16=new Int16Array(buffer),counts=new Uint32Array(16);
 const index=[],seeds=[];
 function seed(j,k){
  let h=(Math.imul(j+1,2654435769)+1013904223*k)>>>0;
  h=Math.imul(h^(h>>>16),2246822519);
  h=Math.imul(h^(h>>>13),3266489917);
  return ((h^(h>>>16))>>>8)/16777216;
 }
 for(let i=0;i<b.length/16;i++){
  const m=b[16*i+11]&15;
  if(m!==4&&m!==8&&m<10)continue;
  const j=counts[m]++,g=Math.floor(j/(m===8?32:m===11?8:m===12?60:1));
  packed[i*4]=index.length; // store a slot in place of the static xy
  index.push(i);seeds.push(j,seed(j,1),seed(j,2),seed(j,3),seed(g,4),seed(g,5),seed(g,6));
 }
 const ids=new Uint32Array(index),attrs=new Float32Array(seeds);
 const height=Math.ceil(3*ids.length/1024),out=new Float32Array(height*4096);
 const {sin,cos,floor:fl,abs:ab}=Math;
 function cl(v){return Math.min(1,Math.max(0,v))}
 function fr(v){return v-Math.floor(v)}
 function bell(v){return 1/(1+v*(1+.51*v))}
 function evalWater(l,t,ex,ez,enabled){
  const i=ids[l],k=16*i,f=7*l;
  let x=i16[8*i]/2048,y=i16[8*i+1]/2048,z=i16[8*i+2]/2048;
  const mat=b[k+11],op=b[k+15]/255,cr=b[k+12],cg=b[k+13],cb0=b[k+14],
        j=attrs[f],r1=attrs[f+1],r2=attrs[f+2],r3=attrs[f+3],grp=attrs[f+4],grp2=attrs[f+5],phase0=attrs[f+6];
  /* SHARED_WATER */
  const o=l*12;
  out[o]=x;out[o+1]=y;out[o+2]=z;out[o+3]=a;
  out[o+4]=ca/255;out[o+5]=cb/255;out[o+6]=cc/255;out[o+7]=theta;
  out[o+8]=u;out[o+9]=v;out[o+10]=gx;out[o+11]=gz;
 }
 function update(t,eye,setting,x,y,z){
  for(let l=0;l<ids.length;l++){
   evalWater(l,setting===2?0:t,eye[0],eye[2],setting);
   const i=ids[l],o=l*12;
   x[i]=out[o];y[i]=out[o+1];z[i]=out[o+2];
  }
 }
 return {height,out,ids,update};
}
